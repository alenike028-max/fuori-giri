#include "AspirazioneGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Meta = Vento::Larghezza / 2.f;
	constexpr float Alto = 900.f;
	constexpr float Vuoto = -700.f;      // sotto questa altezza si e caduti

	// Filtro: una pedana, un vuoto, una pedana.
	constexpr float Pedana = 1000.f;
	constexpr float FineAvvio = 1500.f;   // qui ci si risveglia e si fanno due passi
	constexpr float ParteVentola = 750.f;
	constexpr float InizioStrappo = FineAvvio + 3.f * Vento::VuotoFiltro + 2.f * Pedana;
	constexpr float FineStrappo = InizioStrappo + 4800.f;
	constexpr float InizioFarfalla = FineStrappo + 3.f * Vento::VuotoVolo + 2.f * Vento::PedanaVolo;
	constexpr float PostoPerno = InizioFarfalla + 1100.f;
	constexpr float PostoFarfalla = PostoPerno + 1400.f;
	constexpr float Fine = PostoFarfalla + 1600.f;

	constexpr float PrimoRiparo = InizioStrappo + 600.f;
	constexpr float TraRipari = 1200.f;
	constexpr float LatoRiparo = 250.f;
	constexpr float PostoVentola = -260.f;
	constexpr float Fondo = -800.f;
	constexpr int32 QuantePale = 7;
	constexpr int32 QuanteScie = 26;
	constexpr float TrattoScie = 3200.f; // quanto condotto riempiono attorno a Elia
	constexpr float DurataChiusura = 4.2f; // il perno cede piano: si passa correndo e scattando
	constexpr float GradiAperta = 85.f;
	constexpr float GradiPassaggio = 34.f; // sotto, Elia non ci sta piu

	constexpr float ScalaGiganti = 45.f;    // un occhio e alto piu di un metro

	const FLinearColor Carta(0.72f, 0.52f, 0.30f);
	const FLinearColor Ghiaccio(0.16f, 0.34f, 0.46f);
	const FLinearColor Pavimento(0.34f, 0.44f, 0.50f);
	const FLinearColor Ottone(0.75f, 0.46f, 0.12f);
	const FLinearColor Riparo(0.12f, 0.36f, 0.55f);

	// Dove si riparte dopo una caduta: solo punti con il pavimento sotto e al riparo.
	const FVector Riprese[] = {
		{ 200.f, 0.f, 100.f },
		{ FineAvvio + Vento::VuotoFiltro + 350.f, 0.f, 100.f },
		{ FineAvvio + 2.f * Vento::VuotoFiltro + Pedana + 350.f, 0.f, 100.f },
		{ PrimoRiparo, LatoRiparo - 100.f, 100.f },
		{ PrimoRiparo + TraRipari, LatoRiparo - 100.f, 100.f },
		{ PrimoRiparo + 2.f * TraRipari, LatoRiparo - 100.f, 100.f },
		{ PrimoRiparo + 3.f * TraRipari, LatoRiparo - 100.f, 100.f },
		{ FineStrappo + Vento::VuotoVolo + 350.f, 0.f, 100.f },
		{ FineStrappo + 2.f * Vento::VuotoVolo + Vento::PedanaVolo + 350.f, 0.f, 100.f },
		{ InizioFarfalla + 350.f, 0.f, 100.f } };
}

void AAspirazioneGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		SuonoFondo = S->Ciclo(TEXT("ciclo_fondo"), 0.35f);
		SuonoAria = S->Ciclo(TEXT("ciclo_aria"), 0.f);
		for (int32 i = 0; i < 3; ++i) { SuoniVapore.Add(S->Ciclo(TEXT("ciclo_vapore"), 0.3f, &Punti[i])); }
	}
}

void AAspirazioneGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, Riprese[0]));
}

void AAspirazioneGameMode::Blocco(float DaX, float AX, float DaY, float AY, float DaZ, float AZ, const FLinearColor& Colore)
{
	Forma(Cubo, FVector(DaX + AX, DaY + AY, DaZ + AZ) / 2.f, FVector(AX - DaX, AY - DaY, AZ - DaZ), Colore)->SetActorHiddenInGame(bVestito);
}

void AAspirazioneGameMode::Fila(const TCHAR* Nome, float Da, float A, float Passo, float Yaw, float Y, float Z)
{
	const int32 Quanti = FMath::Max(1, FMath::RoundToInt((A - Da) / Passo));
	const float Lungo = (A - Da) / Quanti;
	for (int32 i = 0; i < Quanti; ++i) { Schiera(Nome, FTransform(FRotator(0.f, Yaw, 0.f), FVector(Da + (i + 0.5f) * Lungo, Y, Z), FVector(Lungo / Passo, 1.f, 1.f))); }
}

// I pezzi di Strumenti/crea_condotto.py sopra i blocchi: scatola del filtro, soffietto di gomma, collettore di alluminio.
void AAspirazioneGameMode::Vesti()
{
	for (const float Yaw : { 0.f, 180.f })
	{
		Fila(TEXT("condotto_carta"), Fondo, InizioStrappo, 300.f, Yaw);
		for (const TCHAR* Parte : { TEXT("condotto_gomma_fondo"), TEXT("condotto_gomma_alto") }) { Fila(Parte, InizioStrappo, FineStrappo, 300.f, Yaw); }
		Fila(TEXT("condotto_fuso"), FineStrappo, Fine, 300.f, Yaw);
	}
	Fila(TEXT("condotto_gomma_basso"), InizioStrappo, FineStrappo, 300.f, 0.f);
	Fila(TEXT("condotto_coperchio"), Fondo, InizioStrappo, 300.f, 0.f);

	auto Piano = [this](const TCHAR* Nome, float Da, float A, bool bVuotoPrima, bool bVuotoDopo)
	{
		Fila(Nome, Da, A, 500.f, 0.f);
		if (bVuotoPrima) { Schiera(TEXT("condotto_bordo"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(Da, 0.f, 0.f))); }
		if (bVuotoDopo) { Schiera(TEXT("condotto_bordo"), FTransform(FVector(A, 0.f, 0.f))); }
	};
	auto Buca = [this](float Da, float A, const FLinearColor& Colore)
	{
		Fila(TEXT("condotto_vasca"), Da - 60.f, A + 60.f, 1000.f, 0.f, 0.f, -1200.f);
		APointLight* L = Luce(FVector((Da + A) / 2.f, -150.f, -650.f), Colore, 75.f);
		L->PointLightComponent->SetAttenuationRadius(1500.f);
		L->PointLightComponent->SetCastShadows(false);
	};
	const FLinearColor Caldo(1.f, 0.72f, 0.45f), Freddo(0.62f, 0.82f, 1.f);
	Piano(TEXT("condotto_pav_filtro"), Fondo, FineAvvio, false, true);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Filtro = FineAvvio + Vento::VuotoFiltro + i * (Vento::VuotoFiltro + Pedana);
		const float Volo = FineStrappo + Vento::VuotoVolo + i * (Vento::VuotoVolo + Vento::PedanaVolo);
		Piano(TEXT("condotto_pav_filtro"), Filtro, Filtro + Pedana, true, true);
		Piano(TEXT("condotto_pav_fuso"), Volo, Volo + Vento::PedanaVolo, true, true);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const float Filtro = FineAvvio + i * (Vento::VuotoFiltro + Pedana), Volo = FineStrappo + i * (Vento::VuotoVolo + Vento::PedanaVolo);
		Buca(Filtro, Filtro + Vento::VuotoFiltro, Caldo);
		Buca(Volo, Volo + Vento::VuotoVolo, Freddo);
	}
	Piano(TEXT("condotto_pav_gomma"), InizioStrappo, FineStrappo, true, true);
	Piano(TEXT("condotto_pav_fuso"), InizioFarfalla, Fine, true, false);

	// Lo strappo: gomma lacerata sopra e sotto, e fuori il vano motore.
	Fila(TEXT("condotto_orlo"), InizioStrappo, FineStrappo, 600.f, 0.f, Meta, 620.f);
	for (float X = InizioStrappo + 300.f; X < FineStrappo; X += 600.f) { Schiera(TEXT("condotto_orlo"), FTransform(FRotator(0.f, 0.f, 180.f), FVector(X, Meta + 55.f, 8.f), FVector(1.f, 1.f, 0.6f))); }
	const float Mezzo = (InizioStrappo + FineStrappo) / 2.f;
	Pezzo(TEXT("condotto_vano"), FVector(Mezzo, 0.f, 0.f));
	for (const FVector& Lampada : { FVector(Mezzo - 1500.f, 1900.f, 1700.f), FVector(Mezzo + 2100.f, 1500.f, 1300.f) })
	{
		APointLight* L = Luce(Lampada, FLinearColor(1.f, 0.80f, 0.55f), 420.f);
		L->PointLightComponent->SetAttenuationRadius(6500.f);
	}
	Luce(FVector(Mezzo, 1600.f, -1500.f), FLinearColor(0.35f, 0.55f, 0.9f), 240.f)->PointLightComponent->SetAttenuationRadius(4500.f);
	for (float X = InizioStrappo + 150.f; X < FineStrappo; X += 300.f)
	{
		if (AStaticMeshActor* P = Pezzo(TEXT("condotto_gomma_basso"), FVector(X, 0.f, -1300.f), 180.f)) { VesteToppa.Add(P); }
	}

	const FVector Mozzo(PostoVentola, 0.f, Alto / 2.f);
	Pezzo(TEXT("condotto_telaio"), Mozzo);
	Pezzo(TEXT("condotto_griglia"), FVector(-60.f, 0.f, Alto / 2.f));
	// La valvola e aperta: il piattello sta un metro e mezzo oltre la sede. Dalla fessura arriva la luce del cilindro.
	Pezzo(TEXT("condotto_sede"), FVector(Fine - 25.f, 0.f, Alto / 2.f));
	Pezzo(TEXT("condotto_valvola"), FVector(Fine + 125.f, 0.f, Alto / 2.f));
	Forma(Cubo, FVector(Fine + 420.f, 0.f, Alto / 2.f), FVector(20.f, 1500.f, 1800.f), FLinearColor(0.02f, 0.018f, 0.016f))->SetActorEnableCollision(false);
	Luce(FVector(Fine + 60.f, 0.f, 20.f), FLinearColor(1.f, 0.62f, 0.32f), 14.f);
	VesteFarfalla = Pezzo(TEXT("condotto_farfalla"), FVector(PostoFarfalla, 0.f, Alto / 2.f));
	for (int32 i = 0; i < 4; ++i) { Schiera(TEXT("condotto_riparo"), FTransform(FVector(PrimoRiparo + i * TraRipari, LatoRiparo + 12.f, 0.f))); }
	for (float X = 300.f; X < Fine; X += 1500.f) { Schiera(TEXT("sala_lampada"), FTransform(FRotator::ZeroRotator, FVector(X, 0.f, Alto - 8.f), FVector(1.7f))); }
}

void AAspirazioneGameMode::Costruisci()
{
	bVestito = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Motore/Sala/condotto_carta.condotto_carta"), nullptr, LOAD_NoWarn | LOAD_Quiet) != nullptr;
	if (bVestito) { Vesti(); }
	// Pavimenti: tra uno e l'altro c'e il vuoto.
	// Pieni fino al fondo: chi cade non passa sotto le pedane.
	auto Piano = [this](float Da, float A, const FLinearColor& Colore) { Blocco(Da, A, -Meta - 40.f, Meta + 40.f, -1200.f, 0.f, Colore); };
	Piano(Fondo, FineAvvio, Carta);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Filtro = FineAvvio + Vento::VuotoFiltro + i * (Vento::VuotoFiltro + Pedana);
		const float Volo = FineStrappo + Vento::VuotoVolo + i * (Vento::VuotoVolo + Vento::PedanaVolo);
		Piano(Filtro, Filtro + Pedana, Carta);
		Piano(Volo, Volo + Vento::PedanaVolo, Ottone);
	}
	Piano(InizioStrappo, FineStrappo, Pavimento);
	Piano(InizioFarfalla, Fine, Pavimento);

	// Pareti e soffitto; a destra la parete manca lungo lo strappo.
	Blocco(Fondo, Fine, -Meta - 50.f, -Meta, -900.f, Alto, Ghiaccio);
	Blocco(Fondo, InizioStrappo, Meta, Meta + 50.f, -900.f, Alto, Ghiaccio);
	Blocco(FineStrappo, Fine, Meta, Meta + 50.f, -900.f, Alto, Ghiaccio);
	Blocco(InizioStrappo, FineStrappo, Meta, Meta + 50.f, 620.f, Alto, Ghiaccio);
	Blocco(Fondo, Fine, -Meta - 50.f, Meta + 50.f, Alto, Alto + 50.f, Ghiaccio);
	Blocco(Fondo - 50.f, Fondo, -Meta, Meta, -900.f, Alto, Ghiaccio);

	// Fuori e sotto, il buio del vano motore.
	const FLinearColor Notte(0.012f, 0.014f, 0.018f);
	for (const FBox& B : { FBox(FVector(Fondo - 3000.f, 4600.f, -3100.f), FVector(Fine, 4700.f, 6000.f)), FBox(FVector(Fondo - 3000.f, -Meta, -3200.f), FVector(Fine, 4700.f, -3100.f)),
		FBox(FVector(Fondo - 3000.f, -Meta, 6000.f), FVector(Fine, 4700.f, 6100.f)), FBox(FVector(Fondo - 1500.f, Meta + 200.f, -3100.f), FVector(Fondo - 1400.f, 4700.f, 6000.f)),
		FBox(FVector(Fine + 100.f, Meta, -3100.f), FVector(Fine + 200.f, 4700.f, 6000.f)), FBox(FVector(Fondo - 60.f, -Meta - 100.f, -1300.f), FVector(Fondo - 50.f, Meta + 100.f, Alto + 60.f)) })
	{
		Forma(Cubo, B.GetCenter(), B.GetSize(), Notte);
	}
	Blocco(Fondo, InizioStrappo, -Meta, Meta, -1300.f, -1200.f, Notte);
	Blocco(FineStrappo, Fine, -Meta, Meta, -1300.f, -1200.f, Notte);

	// La ventola alle spalle: mozzo, pale svergolate, e davanti una griglia che non si attraversa.
	const FVector Mozzo(PostoVentola, 0.f, Alto / 2.f);
	for (int32 i = 0; i < QuantePale; ++i)
	{
		AStaticMeshActor* Pala = bVestito ? Pezzo(TEXT("condotto_pala"), Mozzo) : Forma(Cubo, Mozzo, FVector(14.f, 170.f, 330.f), Ottone);
		Pala->SetActorEnableCollision(false);
		Pale.Add(Pala);
	}
	for (int32 i = 0; i < QuanteScie; ++i)
	{
		AStaticMeshActor* Scia = Forma(Cubo, FVector(0.f, 0.f, -2000.f), FVector(100.f), i % 3 == 0 ? FLinearColor(0.16f, 0.08f, 0.025f) : i % 3 == 1 ? FLinearColor(0.10f, 0.10f, 0.095f) : FLinearColor(0.22f, 0.17f, 0.08f));
		Scia->SetActorEnableCollision(false);
		Scia->GetStaticMeshComponent()->SetCastShadow(false);
		Scie.Add(Scia);
	}
	if (bVestito) { Pale.Add(Pezzo(TEXT("condotto_mozzo"), Mozzo)); }
	else { Forma(Tondo, Mozzo, FVector(190.f, 190.f, 150.f), Ghiaccio)->SetActorRotation(FRotator(90.f, 0.f, 0.f)); }
	for (int32 i = -3; i <= 3; ++i) { Blocco(-66.f, -54.f, i * 128.f - 6.f, i * 128.f + 6.f, 0.f, Alto, Ghiaccio); }
	for (int32 i = 1; i <= 3; ++i) { Blocco(-66.f, -54.f, -Meta, Meta, i * 225.f - 6.f, i * 225.f + 6.f, Ghiaccio); }
	// La luce sta dietro: le pale la tagliano, e le ombre corrono lungo il condotto.
	LuceVentola = Luce(FVector(Fondo + 120.f, 0.f, Alto / 2.f), FLinearColor(0.75f, 0.88f, 1.f), 120.f);
	LuceVentola->PointLightComponent->SetAttenuationRadius(4200.f);
	LuceVentola->PointLightComponent->SetCastShadows(true);
	Blocco(Fine, Fine + 50.f, -Meta, Meta, -900.f, Alto, Ottone);
	Toppa = Forma(Cubo, FVector((InizioStrappo + FineStrappo) / 2.f, Meta + 25.f, -900.f), FVector(FineStrappo - InizioStrappo, 50.f, 620.f), Ghiaccio);
	Toppa->SetActorHiddenInGame(bVestito);

	// Le pieghe di carta del filtro e le costole del condotto.
	for (float X = 0.f; !bVestito && X < InizioStrappo - 100.f; X += 170.f)
	{
		for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, FVector(X, Lato * (Meta - 45.f), 390.f), FVector(12.f, 130.f, 1020.f), Carta, Lato * 35.f)->SetActorEnableCollision(false); }
	}
	for (float X = FineStrappo; !bVestito && X < Fine; X += 750.f)
	{
		for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, FVector(X, Lato * (Meta - 15.f), 250.f), FVector(60.f, 30.f, 1300.f), Ottone)->SetActorEnableCollision(false); }
	}

	// Ripari: stanno tra Elia e lo strappo, cosi l'aria lo schiaccia contro invece di portarlo via.
	for (int32 i = 0; i < 4; ++i)
	{
		const float X = PrimoRiparo + i * TraRipari;
		// Una finestrella all'altezza degli occhi: da li si vede Bruno che cerca.
		auto Pannello = [&](float DaX, float AX, float DaZ, float AZ) { Blocco(X + DaX, X + AX, LatoRiparo - 25.f, LatoRiparo + 50.f, DaZ, AZ, Riparo); };
		Pannello(-170.f, 170.f, 0.f, 118.f);
		Pannello(-170.f, 170.f, 212.f, 260.f);
		Pannello(-170.f, -75.f, 118.f, 212.f);
		Pannello(75.f, 170.f, 118.f, 212.f);
		Luce(FVector(X, LatoRiparo - 150.f, 330.f), FLinearColor(0.35f, 0.6f, 1.f), 6.f);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector Dado(PrimoRiparo + (i + 0.5f) * TraRipari, Meta - 90.f, 120.f);
		Punto(Dado, -FVector::YAxisVector, 2.5f, TEXT("Stringere la fascetta"), true);
		// La fascetta non fa da riparo: chi resta li durante l'ondata vola fuori.
		if (bVestito) { for (int32 k = 0; k < 3; ++k) { Schiera(TEXT("condotto_fascetta"), FTransform(FVector(Dado.X, Dado.Y + 62.f, 250.f * k))); } }
		else { Forma(Cubo, FVector(Dado.X, Dado.Y + 36.f, 120.f), FVector(44.f, 48.f, 240.f), Ottone)->SetActorEnableCollision(false); }
		if (AActor* Tubo = Pezzo(TEXT("sala_guasto"), Dado, 90.f)) { Tubo->SetActorEnableCollision(false); }
	}

	const FVector Posto(PostoPerno, -Meta + 90.f, 120.f);
	Perno = Punto(Posto, FVector::YAxisVector, 2.5f, TEXT("Bloccare la farfalla"), true);
	Blocco(Posto.X - 22.f, Posto.X + 22.f, Posto.Y - 60.f, Posto.Y - 12.f, 0.f, 240.f, Ottone);
	Schiera(TEXT("condotto_fascetta"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(Posto.X, Posto.Y - 62.f, 0.f)));
	Pezzo(TEXT("sala_guasto"), Posto, -90.f);
	Farfalla = Forma(Cubo, FVector(PostoFarfalla, 0.f, Alto / 2.f), FVector(36.f, Vento::Larghezza - 12.f, Alto - 12.f), Ottone);
	Farfalla->SetActorHiddenInGame(bVestito);

	for (float X = 300.f; X < Fine; X += 1500.f)
	{
		Luce(FVector(X, 0.f, Alto - 130.f), X < InizioStrappo - 500.f ? FLinearColor(1.f, 0.78f, 0.5f) : FLinearColor(0.6f, 0.82f, 1.f), 38.f);
	}
	Luce(FVector(Fine - 150.f, 0.f, 300.f), FLinearColor(1.f, 0.55f, 0.25f), 30.f);
}

AAspirazioneGameMode::ETratto AAspirazioneGameMode::Dove(float X) const
{
	if (X < InizioStrappo - 200.f) { return ETratto::Filtro; }
	if (X >= InizioFarfalla) { return ETratto::Farfalla; }
	return Aperto() ? ETratto::Strappo : ETratto::Volo;
}

bool AAspirazioneGameMode::Attivo(int32 Quale) const
{
	if (Quale == Perno) { return TempoPerno < 0.f; }
	return Respiro.Forza() <= 0.f; // con l'ondata addosso si lascia la presa; il lavoro fatto resta
}

void AAspirazioneGameMode::Riparato(int32 Quale)
{
	if (Quale == Perno)
	{
		TempoPerno = 0.f;
		Di(TEXT("ELIA: Non terrà a lungo. Via!"), 2.5f);
		return;
	}
	if (Riparati == 2) { Di(TEXT("BRUNO: Tira ancora... dov'è questo buco?"), 3.5f); }
	if (Riparati == 1) { Di(TEXT("ELIA: Manicotto crepato. Aspira aria falsa. Lo so riparare."), 4.f); }
	if (Riparati == 3)
	{
		Di(TEXT("ELIA: Chiuso. Adesso l'aria corre tutta in avanti. E io con lei."), 5.f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("colpo_pistone"), Punti[Quale], 0.8f); }
		if (Elia()) { Elia()->Scossa(0.8f); }
	}
}

void AAspirazioneGameMode::AggiornaVento(float Delta)
{
	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	const FVector Qui = Lui->GetActorLocation();
	const ETratto Adesso = Dove(Qui.X);
	if (Adesso != Tratto)
	{
		// In volo si resta nell'ondata che ci sta portando.
		if (Lui->GetCharacterMovement()->IsMovingOnGround())
		{
			Tratto = Adesso;
			Respiro = Vento::Respiro();
			Respiro.R = Tratto == ETratto::Filtro ? Vento::RitmoFiltro : Tratto == ETratto::Strappo ? Vento::RitmoStrappo : Vento::RitmoVolo;
		}
	}
	AggiornaVentola(Delta);
	if (!bAccesa) { Lui->SoffiaVento(FVector::ZeroVector, FVector::ZeroVector); return; }
	if (Respiro.Avanza(Delta) && Respiro.Corrente == Vento::Fase::Ondata && Tratto != ETratto::Farfalla) { Lui->Scossa(0.35f); }

	const float Forza = Respiro.Forza();
	const bool bStrappo = Tratto == ETratto::Strappo;
	// La ventola avvita l'aria: mentre spinge avanti, butta prima da una parte e poi dall'altra.
	const float Giro = 2.f * PI * GetWorld()->GetTimeSeconds() / Vento::GiroSpirale;
	const float Sbanda = bStrappo ? 0.f : FMath::Sin(Giro) * Forza;
	const FVector Verso = bStrappo ? FVector::YAxisVector : FVector::ForwardVector;
	const float Aria = bStrappo ? Vento::TiroStrappo : Tratto == ETratto::Filtro ? Vento::VelocitaFiltro : Tratto == ETratto::Volo ? Vento::VelocitaVolo : 0.f;
	// Passata la farfalla, l'aria accompagna Elia verso il cilindro.
	const bool bPassata = Qui.X > PostoFarfalla + 100.f;
	const bool bSpirale = Tratto == ETratto::Filtro || Tratto == ETratto::Volo;
	Lui->SoffiaVento(Verso * Aria * Forza + FVector(0.f, bSpirale ? Vento::SbandataInAria * Sbanda : 0.f, 0.f), bPassata ? FVector(350.f, 0.f, 0.f) : bStrappo ? Verso * Aria * Forza : FVector(0.f, bSpirale ? Vento::SbandataTerra * Sbanda : 0.f, 0.f));
	Lui->VistaLarga(Tratto == ETratto::Volo);

	// La polvere corre avanti un attimo prima dell'aria: e lei l'avviso.
	const bool bAvviso = Respiro.Corrente == Vento::Fase::Avviso;
	AttesaPolvere -= Delta;
	if ((bAvviso || Forza > 0.f) && AttesaPolvere <= 0.f && Aria > 0.f)
	{
		AttesaPolvere = bAvviso ? 0.09f : 0.05f;
		const float Corre = bAvviso ? 700.f : 1700.f;
		// Lungo il condotto la polvere disegna la spirale.
		const float Angolo = 1.6f * Giro + FMath::RandRange(0, 2) * 2.f * PI / 3.f;
		const float Raggio = FMath::FRandRange(230.f, 390.f);
		const FVector Spirale(0.f, FMath::Cos(Angolo), FMath::Sin(Angolo));
		const FVector Da = bStrappo
			? FVector(Qui.X + FMath::FRandRange(-900.f, 1200.f), FMath::FRandRange(-Meta, 0.f), FMath::FRandRange(20.f, 400.f))
			: FVector(Qui.X + FMath::FRandRange(-200.f, 1100.f), 0.f, Alto / 2.f - 20.f) + Spirale * Raggio;
		const FVector Avvita = bStrappo ? FVector::ZeroVector : FVector(0.f, -Spirale.Z, Spirale.Y) * Corre * 0.6f;
		Effetti->Sbuffo(Da, Verso * Corre + Avvita, bStrappo ? 90.f : 130.f, 0.9f, bAvviso ? 0.05f : 0.08f); // un velo d'aria sporca, non una nuvola
	}
	VolumeAria = FMath::FInterpTo(VolumeAria, bAvviso ? 0.35f : Forza > 0.f ? 0.95f : 0.06f, Delta, bAvviso ? 2.f : 6.f);
	if (SuonoAria)
	{
		SuonoAria->SetVolumeMultiplier(VolumeAria);
		SuonoAria->SetPitchMultiplier(0.7f + 0.6f * VolumeAria);
	}
}

void AAspirazioneGameMode::AggiornaVentola(float Delta)
{
	AEliaCharacter* Lui = Elia();
	if (!bAccesa && Lui->GetActorLocation().X > ParteVentola)
	{
		bAccesa = true;
		Respiro = Vento::Respiro();
		Di(TEXT("ELIA: La ventola. È partita!"), 3.f);
		Lui->Scossa(0.7f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("avviamento"), FVector(PostoVentola, 0.f, Alto / 2.f), 1.f, 0.f, 0.6f); }
	}
	// Da ferma gira piano, spinta dall'aria; accesa accelera a ogni ondata.
	const float Voluta = !bAccesa ? 20.f : 200.f + 420.f * Respiro.Forza();
	VelocitaVentola = FMath::FInterpTo(VelocitaVentola, Voluta, Delta, 1.6f);
	GiroVentola = FMath::Fmod(GiroVentola + VelocitaVentola * Delta, 360.f);
	const FVector Mozzo(PostoVentola, 0.f, Alto / 2.f);
	for (int32 i = 0; i < Pale.Num(); ++i)
	{
		const FQuat Attorno(FVector::XAxisVector, FMath::DegreesToRadians(GiroVentola + 360.f * i / Pale.Num()));
		if (bVestito) { Pale[i]->SetActorRotation(Attorno); continue; }
		const FQuat Svergola(FVector::ZAxisVector, FMath::DegreesToRadians(38.f));
		Pale[i]->SetActorLocationAndRotation(Mozzo + Attorno.RotateVector(FVector(0.f, 0.f, 245.f)), Attorno * Svergola);
	}
	// Foglie secche, fibre e briciole avvitate dall'aria: si vede da che parte gira guardando le cose che porta.
	const bool bSpirale = bAccesa && (Tratto == ETratto::Filtro || Tratto == ETratto::Volo);
	const float Forza = bSpirale ? Respiro.Forza() : 0.f;
	CorsaScie = FMath::Fmod(CorsaScie + 2300.f * Delta, TrattoScie);
	const float QuiX = Lui->GetActorLocation().X;
	for (int32 i = 0; i < Scie.Num(); ++i)
	{
		Scie[i]->SetActorHiddenInGame(Forza <= 0.05f);
		if (Forza <= 0.05f) { continue; }
		const float Lungo = FMath::Fmod(CorsaScie + i / 3 * (TrattoScie * 3.f / Scie.Num()), TrattoScie);
		const float Raggio = 290.f + 45.f * FMath::Sin(1.7f * i);
		const float Rotola = GetWorld()->GetTimeSeconds() * (5.f + i % 5);
		const float Passo = 2.f * PI / 1500.f; // un giro ogni quindici metri
		const float Angolo = Lungo * Passo + i % 3 * 2.f * PI / 3.f + 0.35f * FMath::Sin(2.3f * i);
		const FVector Tangente(1.f, -FMath::Sin(Angolo) * Raggio * Passo, FMath::Cos(Angolo) * Raggio * Passo);
		Scie[i]->SetActorLocationAndRotation(FVector(QuiX - 500.f + Lungo, FMath::Cos(Angolo) * Raggio, Alto / 2.f - 20.f + FMath::Sin(Angolo) * Raggio), FQuat(FVector(FMath::Sin(2.1f * i), FMath::Cos(3.7f * i), 0.4f).GetSafeNormal(), Rotola + i) * Tangente.ToOrientationQuat());
		// Una su tre e una foglia larga, le altre pagliuzze e fibre.
		const float Grande = (0.7f + 0.3f * FMath::Sin(3.1f * i)) * FMath::Min(1.f, Forza * 3.f);
		Scie[i]->SetActorScale3D((i % 3 == 0 ? FVector(0.13f, 0.075f, 0.004f) : i % 3 == 1 ? FVector(0.16f, 0.006f, 0.006f) : FVector(0.07f, 0.02f, 0.008f)) * Grande);
	}
	// Lontano non si vede piu: la sua luce costa e basta.
	LuceVentola->SetActorHiddenInGame(Lui->GetActorLocation().X > InizioStrappo);
}

void AAspirazioneGameMode::AggiornaFarfalla(float Delta)
{
	float Gradi = 9.f + 9.f * FMath::Sin(1.6f * GetWorld()->GetTimeSeconds()); // respira, ma non si passa
	if (TempoPerno >= 0.f)
	{
		TempoPerno += Delta;
		Gradi = GradiAperta * FMath::Clamp(1.f - (TempoPerno - 0.3f) / DurataChiusura, 0.f, 1.f) * FMath::Clamp(TempoPerno / 0.3f, 0.f, 1.f);
	}
	Farfalla->SetActorRotation(FRotator(0.f, Gradi, 0.f));
	if (VesteFarfalla) { VesteFarfalla->SetActorRotation(FRotator(0.f, Gradi, 0.f)); }

	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	const FVector Qui = Lui->GetActorLocation();
	const bool bPassata = Qui.X > PostoFarfalla + 100.f;
	if (Gradi < GradiPassaggio && FMath::Abs(Qui.X - PostoFarfalla) < 80.f)
	{
		// Si chiude addosso: lo spinge fuori dalla parte in cui si trova gia.
		Lui->SetActorLocation(FVector(PostoFarfalla + (Qui.X < PostoFarfalla ? -110.f : 110.f), Qui.Y, Qui.Z));
	}
	if (TempoPerno > 0.3f + DurataChiusura && !bPassata)
	{
		TempoPerno = -1.f;
		Progresso[Perno] = 0.f;
		--Riparati;
		Guasti[Perno]->PointLightComponent->SetLightColor(FLinearColor(1.f, 0.06f, 0.02f));
		Guasti[Perno]->SetActorLocation(Punti[Perno] + Uscite[Perno] * 25.f + FVector(0.f, 0.f, 45.f));
		Di(TEXT("ELIA: Si è richiusa. Ancora, e stavolta scatto."), 3.f);
	}
}

void AAspirazioneGameMode::Racconta(float X)
{
	if (!bAccesa)
	{
		// Finche e a terra niente scritte; poi, quando si e guardato intorno, parla.
		if (Elia()->Svenuto() || GetWorld()->GetTimeSeconds() < 2.f) { return; }
		Adesso(TEXT("Capisci dove sei"), TEXT("Guardati intorno: alle spalle una ventola, davanti il filtro.|Cammina verso la luce: dopo pochi passi il motore respira e tutto comincia."));
		if (!bDesto) { bDesto = true; Di(TEXT("ELIA: Ma dove... È il condotto dell'aria. Grande come una galleria."), 5.f); }
		return;
	}
	if (Frase == 0 && Ripresa >= 1) { ++Frase; Di(TEXT("ELIA: Il motore… sta respirando."), 4.f); }
	else if (Frase == 1 && X > InizioStrappo + 100.f) { ++Frase; Di(TEXT("ELIA: Uno strappo. Tira fuori tutto quello che non sta al riparo."), 5.f); }
	else if (Frase == 2 && Ripresa >= 8) { ++Frase; Di(TEXT("BRUNO: Elia? ...Sarà uscito a fumare."), 3.f); }
	else if (Frase == 3 && X > InizioFarfalla + 200.f) { ++Frase; Di(TEXT("BRUNO: Però Elia non fuma."), 3.f); }

	switch (Tratto)
	{
	case ETratto::Filtro: Adesso(TEXT("Attraversa il filtro"), TEXT("L'aria spinge a ondate: aspetta quella giusta.|Sul bordo della pedana, quando l'aria tira in avanti, salta due volte: ti porta di là.")); break;
	case ETratto::Strappo: 
		if (Turno() == 0 || Riparati == 0) { Adesso(TEXT("Stringi la prima fascetta"), TEXT("Lo strappo è a destra: da lì l'aria tira fuori tutto. I blocchi azzurri riparano.|Aspetta la calma dietro un blocco, poi corri al dado rosso e tieni premuto E. Se l'aria torna, molla e riparati: il lavoro fatto resta.")); }
		else if (Riparati == 1) { Adesso(TEXT("Stringi la seconda fascetta"), TEXT("È tra il secondo e il terzo riparo azzurro, sulla destra.|Un'ondata, poi la calma: usa la calma per correre al dado rosso, e tieni premuto E.")); }
		else { Adesso(TEXT("Stringi l'ultima fascetta"), TEXT("Manca quella più avanti, sulla destra.|Dietro l'ultimo riparo azzurro sei al sicuro: esci quando l'aria smette di tirare, corri al dado rosso e tieni premuto E.")); } break;
	case ETratto::Volo: Adesso(TEXT("Vola con l'aria"), TEXT("Lo strappo è chiuso: adesso l'aria corre tutta in avanti.|Salta nel vuoto e lasciati portare: il doppio salto ti tiene su.")); break;
	default:
		if (TempoPerno < 0.f) { Adesso(TEXT("Blocca la farfalla"), TEXT("La valvola sbatte: va fermata dal suo perno.|Il dado rosso è sulla parete di sinistra, prima della farfalla. Tieni premuto E.")); }
		else if (X < PostoFarfalla) { Adesso(TEXT("Passa, prima che si richiuda"), TEXT("Il perno cede piano: hai pochi secondi.|Corri dritto e usa lo scatto, Maiusc.")); }
		else { Adesso(TEXT("Prosegui verso la luce"), TEXT("In fondo al condotto c'è la valvola del cilindro.|Cammina dritto, verso la luce.")); }
	}
	if (!Suggerimento.IsEmpty()) { return; }
	if (Ripresa == 0) { Suggerimento = TEXT("Aspetta che l'aria spinga, poi doppio salto: ti porta lei"); }
	else if (Tratto == ETratto::Strappo && Riparati == 0) { Suggerimento = TEXT("Quando tira, mettiti dietro un blocco azzurro"); }
	else if (TempoPerno >= 0.f && X < PostoFarfalla) { Suggerimento = TEXT("Corri e scatta: Maiusc"); }
}

void AAspirazioneGameMode::Rilancia(const FString& Testo, const FVector& Via, float Durata, const FVector& Osserva)
{
	AEliaCharacter* Lui = Elia();
	if (Lui->InTrasporto()) { return; }
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scatto"), Lui->GetActorLocation(), 1.f, 0.f, 0.4f); }
	Lui->Trasporta(Riprese[Ripresa], Via, Durata, Osserva);
	Lui->Scossa(0.6f);
	// La stessa folata che lo riporta su e l'ultima: quando tocca terra l'aria e calma.
	Respiro.Corrente = Vento::Fase::Calma;
	Respiro.Tempo = -Durata;
	TempoFondo = 0.f;
	Di(Testo, 3.f);
}

bool AAspirazioneGameMode::AlRiparo(const FVector& Qui) const
{
	for (int32 i = 0; i < 4; ++i)
	{
		if (FMath::Abs(Qui.X - PrimoRiparo - i * TraRipari) < 200.f && Qui.Y < LatoRiparo) { return true; }
	}
	return false;
}

// Bruno sente fischiare e cerca di chiudere lo strappo con le mani, senza sapere che dentro c'e Elia.
// Segue il respiro del condotto: lo stesso riparo salva dal vento e dalle sue dita.
void AAspirazioneGameMode::AggiornaBruno(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Ora = GetWorld()->GetTimeSeconds();
	const bool bCerca = Tratto == ETratto::Strappo && Aperto() && Qui.X > InizioStrappo + 250.f;
	if (!Bruno)
	{
		if (!bCerca) { return; }
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), ScalaGiganti);
		if (!Bruno) { return; }
		LuceBruno = Luce(FVector::ZeroVector, FLinearColor(1.f, 0.82f, 0.62f), 0.f);
		VisoX = Qui.X + 1100.f;
	}
	Presenza = FMath::FInterpConstantTo(Presenza, bCerca ? 1.f : 0.f, Delta, 0.45f);
	const float Vicina = FMath::SmoothStep(0.f, 1.f, Presenza);
	const bool bNascosto = AlRiparo(Qui);
	const bool bAvviso = Respiro.Corrente == Vento::Fase::Avviso, bOndata = Respiro.Corrente == Vento::Fase::Ondata;

	// Chi e al riparo si trova il suo occhio alla finestrella; chi corre lo vede piu avanti.
	const float Occhio = 3.2f * ScalaGiganti;
	const float Riparo_ = PrimoRiparo + TraRipari * FMath::RoundToFloat((Qui.X - PrimoRiparo) / TraRipari);
	VisoX = FMath::FInterpTo(VisoX, bNascosto ? Riparo_ + Occhio : FMath::Clamp(Qui.X + 750.f, InizioStrappo + 700.f, FineStrappo - 500.f), Delta, 1.6f);
	const FVector Viso(VisoX, FMath::Lerp(2600.f, 690.f, Vicina), FMath::Lerp(-700.f, bNascosto ? 185.f : 300.f, Vicina) + 10.f * FMath::Sin(Ora));
	Bruno->SetActorHiddenInGame(Presenza <= 0.f);
	Bruno->Viso = Viso;
	Bruno->Verso = FRotator(0.f, -90.f, 0.f);
	Bruno->Chino = 14.f;
	Bruno->Piega = 5.f * FMath::Sin(0.4f * Ora);
	// Guarda lo strappo, non Elia: solo per un attimo, prima dell'ondata, vede qualcosa muoversi.
	const bool bVisto = Presenza > 0.8f && bAvviso;
	Bruno->Osserva(bVisto ? Lui->Occhi() : FVector(Qui.X + 350.f * FMath::Sin(0.9f * Ora), 200.f, 250.f), bVisto);
	LuceBruno->SetActorLocation(Viso + FVector(-260.f, -230.f, 60.f));
	LuceBruno->PointLightComponent->SetIntensity((bNascosto ? 3.f : 8.f) * Vicina);

	if (FraseBruno == 0 && Presenza > 0.4f) { ++FraseBruno; Di(TEXT("BRUNO: Ecco cos'è che fischia. Il manicotto è strappato."), 4.f); }
	else if (FraseBruno == 1 && Tentativi >= 1 && bAvviso) { ++FraseBruno; Di(TEXT("BRUNO (davanti): Fermo lì, che ti chiudo."), 2.5f); }
	else if (FraseBruno == 2 && Tratto == ETratto::Volo) { ++FraseBruno; Di(TEXT("BRUNO: To'. Ha smesso da solo."), 3.f); }

	// Tra un'ondata e l'altra tira i bordi per farli combaciare; quando l'aria risucchia, infila le dita e tasta.
	const FVector Bordo(VisoX - 330.f + 25.f * FMath::Sin(2.3f * Ora), Meta - 10.f, 585.f + 12.f * FMath::Sin(4.6f * Ora));
	const FVector Dentro = bNascosto ? FVector(Riparo_ - 120.f, LatoRiparo + 80.f, 200.f) : Qui + FVector(0.f, 40.f, 30.f);
	const FVector Dove_ = bOndata ? Dentro : bAvviso ? FVector(Qui.X + 60.f, Meta - 20.f, 360.f) : Bordo;
	if (Steso < 0.05f) { Presa = Dove_; }
	Presa = FMath::VInterpTo(Presa, Dove_, Delta, bOndata ? 5.f : 2.5f);
	Steso = FMath::FInterpTo(Steso, bCerca && Presenza > 0.9f ? 1.f : 0.f, Delta, 2.5f);
	Pugno = FMath::FInterpTo(Pugno, bOndata ? (Respiro.Tempo > 0.5f ? 0.9f : 0.1f) : bAvviso ? 0.05f : 0.55f + 0.15f * FMath::Sin(4.6f * Ora), Delta, 7.f);
	Bruno->Allunga(Presa, FVector(-0.3f, -0.93f, -0.2f), Steso, FVector(0.6f, 0.f, 0.8f));
	Bruno->Stringi(Pugno);
	// Con il viso alla finestrella tutto il resto si sfoca, ma solo se Elia lo sta guardando.
	if (bNascosto && Presenza > 0.8f && (Lui->GetControlRotation().Vector() | (Viso - Lui->Occhi()).GetSafeNormal()) > 0.6f) { Lui->MettiAFuoco(FVector::Dist(Viso, Lui->Occhi()) * 0.8f, 14.f); }
	if (!bOndata)
	{
		if (bToccato) { ++Tentativi; }
		bToccato = false;
		return;
	}
	if (bToccato || Presenza < 0.95f || Respiro.Tempo < 0.6f) { return; }
	if (bNascosto || Tentativi == 0)
	{
		// Le dita battono contro il blocco azzurro. La prima volta mancano comunque Elia.
		bToccato = true;
		Lui->Scossa(0.5f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("atterra"), Presa, 1.f, 0.05f, 0.4f); }
		for (int32 i = 0; i < 6; ++i) { Effetti->Sbuffo(Presa + FVector(FMath::FRandRange(-150.f, 150.f), 0.f, FMath::FRandRange(-80.f, 90.f)), FVector(0.f, -120.f, 60.f), 60.f, 0.9f, 0.5f); }
	}
	else if (FVector::Dist(Presa, Qui) < 150.f)
	{
		bToccato = true;
		// Lo stringe tra le dita, lo guarda, e lo soffia via.
		Lui->Batti();
		Rilancia(TEXT("BRUNO (davanti): Bah. Un moscerino."), FVector(Qui.X, Meta + 260.f, 420.f), 2.8f, Viso);
	}
}

void AAspirazioneGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Farfalla || !Lui) { return; }

	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, true);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaVento(DeltaSeconds);
	AggiornaFarfalla(DeltaSeconds);

	// Le tre fascette tirano su la toppa.
	if (!Aperto())
	{
		const FVector T = Toppa->GetActorLocation();
		Toppa->SetActorLocation(FVector(T.X, T.Y, FMath::FInterpTo(T.Z, 310.f, DeltaSeconds, 3.f)));
		for (AStaticMeshActor* Parte : VesteToppa) { const FVector Q = Parte->GetActorLocation(); Parte->SetActorLocation(FVector(Q.X, Q.Y, T.Z - 310.f)); }
	}

	AggiornaBruno(DeltaSeconds);
	const FVector Qui = Lui->GetActorLocation();
	Racconta(Qui.X);
	if (Lui->GetCharacterMovement()->IsMovingOnGround() && Qui.Z > 0.f)
	{
		while (Ripresa + 1 < static_cast<int32>(UE_ARRAY_COUNT(Riprese)) && Qui.X >= Riprese[Ripresa + 1].X - 340.f) { ++Ripresa; }
	}
	if (Lui->InTrasporto())
	{
		for (int32 i = 0; i < 2; ++i) { Effetti->Sbuffo(Qui + FMath::VRand() * 160.f, Lui->GetVelocity() * 0.3f + FVector(0.f, 0.f, 500.f), 20.f, 0.6f, 0.5f); }
	}
	else if (Tratto == ETratto::Strappo && (Qui.Y > Meta + 60.f || Qui.Z < -200.f))
	{
		// Fuori dallo strappo ci si trova davanti a Bruno, che lo scaccia con un soffio: di nuovo dentro.
		const FVector Viso = Bruno ? Bruno->Viso : FVector(Qui.X + 700.f, 1500.f, 300.f);
		if (Bruno) { Bruno->Batti(); }
		Rilancia(TEXT("BRUNO (davanti): Pfff. Via, moscerino."), FVector(Qui.X - 100.f, Meta + 420.f, 520.f), 2.6f, Viso);
	}
	else if (Qui.Z < Vuoto)
	{
		// Sul fondo della scatola si batte, si vede dove si e finiti, e l'aria che risale riporta su.
		TempoFondo = Lui->GetCharacterMovement()->IsMovingOnGround() ? TempoFondo + DeltaSeconds : 0.f;
		if (TempoFondo > 0.5f || Qui.Z < -2000.f)
		{
			Rilancia(TEXT("ELIA: L'aria risale. Mi riporta su!"), FVector(Qui.X, 0.f, 1350.f), 2.1f, FVector(Qui.X + 900.f, 0.f, 500.f));
		}
	}
	if (Qui.X > Fine - 900.f && !bVistaValvola)
	{
		bVistaValvola = true;
		Di(TEXT("ELIA: Laggiù c'è luce. È il cilindro."), 3.f);
		Adesso(TEXT("Passa sotto la valvola"), TEXT("In fondo, sotto il fungo di metallo, c'è una fessura illuminata.|Vai al centro, accostati al bordo e tieni premuto E."));
		Varco(FVector(Fine - 45.f, 0.f, 108.f), FVector::ForwardVector, TEXT("/Game/Mappe/a3_cilindri"), TEXT("aggrappati al bordo"));
	}
}
