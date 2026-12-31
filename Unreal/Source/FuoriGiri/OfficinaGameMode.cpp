#include "OfficinaGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CilindroController.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/Light.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Gigante.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Suoni.h"

namespace
{
	const FVector Soglia(-556.f, -160.f, 0.f); // il centro del vano della porta d'ingresso
	constexpr float Sollevata = 95.f;    // quanto sta in alto l'auto all'inizio
	constexpr float GradiCofano = 55.f;
	constexpr float Arrivo = 210.f;      // a questa distanza si e trovata la fonte dei colpi

	// Sul motore, con Elia alto poco piu di un centimetro.
	const FVector SegnoGiallo(-154.5f, -10.f, 118.f);
	const FVector Bocca(-160.5f, -30.f, 119.6f);
	// Quanto dura la visita di Bruno: quello che viene dopo si sposta in avanti.
	constexpr float Visita = 6.f;
	constexpr float FineMotore = 16.4f + Visita;
	const FVector Piccolo(-155.f, -15.f, 117.2f); // gli occhi di Elia, alto un dito
	const FVector VisoBruno(-181.f, -15.f, 141.f);

	// Da dove vengono i colpi: si spostano, e alla fine tornano al motore.
	// Una molla che non rimbalza: parte piano e arriva piano.
	void Molla(FVector& Dove, FVector& Via, const FVector& Meta, float Delta, float Tempo)
	{
		const float W = 2.f / Tempo, K = W * Delta, E = 1.f / (1.f + K + 0.48f * K * K + 0.235f * K * K * K);
		const FVector D = Dove - Meta, T = (Via + D * W) * Delta;
		Via = (Via - T * W) * E;
		Dove = Meta + (D + T) * E;
	}

	// La parete dei ricordi: da dove si guarda, dove si guarda, quanto scorre in basso lo sguardo, per quanti secondi, che cosa dice.
	struct FRicordo { FVector Dove, Mira; float Gradi, Scorre, Quanto; const TCHAR* Frase; };
	const FRicordo Ricordi[] = {
		{ FVector(-97.f, 440.f, 197.f), FVector(-98.5f, 499.f, 198.f), 53.f, 0.f, 5.6f, TEXT("ELIA: Primo al Passo. Con una come quella là, sul ponte. Identica.") },
		{ FVector(-46.f, 449.f, 207.f), FVector(-45.5f, 499.f, 206.f), 50.f, -14.f, 8.6f, TEXT("ELIA: Il meccanico che sente i motori. Una volta.") },
		{ FVector(-5.f, 424.f, 171.f), FVector(0.f, 481.f, 171.f), 50.f, -13.f, 6.4f, TEXT("ELIA: È ancora fermo a ottobre. Tre anni, e nessuno l'ha più girato.") } };

	const FVector Fonti[] = { { 262.f, 50.f, 60.f }, { 160.f, 380.f, 80.f }, { -190.f, -10.f, 110.f } };
}

void AOfficinaGameMode::StartPlay()
{
	const FVector Indietro = -FVector::ForwardVector;
	Punto(FVector(-355.f, 440.f, 100.f), -FVector::YAxisVector, 0.8f, TEXT("Leggere il foglio"), false);
	Punto(FVector(10.f, -205.f, 142.f), -FVector::YAxisVector, 4.f, TEXT("Abbassare il ponte"), false);
	Punto(FVector(-215.f, 0.f, 105.f), Indietro, 1.f, TEXT("Aprire il cofano"), false);
	Punto(FVector(-150.f, 30.f, 121.f), Indietro, 3.f, TEXT("Controllare la candela"), true);
	Punto(FVector(-140.f, -21.f, 121.f), Indietro, 3.f, TEXT("Controllare la bobina"), true);
	Punto(FVector(-156.f, -10.f, 118.f), Indietro, 1.5f, TEXT("Toccare il segno giallo"), false);
	Punto(FVector(-98.f, 484.f, 176.f), -FVector::YAxisVector, 0.5f, TEXT("Guardare la fotografia"), false);
	Punto(FVector(-45.f, 484.f, 180.f), -FVector::YAxisVector, 0.5f, TEXT("Leggere il ritaglio"), false);
	Punto(FVector(0.f, 470.f, 160.f), -FVector::YAxisVector, 0.5f, TEXT("Guardare il calendario"), false);
	DistanzaRiparazione = 185.f;
	// Chi era Elia, prima: le coppe, il casco, le fotografie con questa macchina. E la dinamometrica, mai tolta dalla custodia.
	if (Pezzo(TEXT("garage_ricordi"), FVector::ZeroVector))
	{
		Solido(FVector(-95.f, 488.f, 110.f), FVector(136.f, 28.f, 220.f));
		Faro(FVector(-88.f, 372.f, 306.f), FVector(-92.f, 500.f, 172.f), FLinearColor(1.f, 0.80f, 0.56f), 26.f, 44.f, 520.f, 0.4f);
	}
	for (const auto& [Nome, Dove, Gira] : { TTuple<const TCHAR*, FVector, float>(TEXT("banco_custodia"), FVector(-484.f, 466.f, 96.2f), 7.f), TTuple<const TCHAR*, FVector, float>(TEXT("banco_pennarello"), FVector(-322.f, 432.f, 96.4f), 62.f) })
	{
		if (AStaticMeshActor* P = Pezzo(Nome, Dove, Gira)) { P->SetActorScale3D(FVector(0.036f)); }
	}

	TrovaAuto();
	// Luce di servizio, finche non si rifa l'illuminazione: calda sul banco, fredda sul ponte.
	Luce(FVector(-380.f, 300.f, 260.f), FLinearColor(1.f, 0.62f, 0.32f), 9.f);
	Luce(FVector(-330.f, -120.f, 330.f), FLinearColor(0.7f, 0.85f, 1.f), 12.f);
	Luce(FVector(60.f, -330.f, 300.f), FLinearColor(0.5f, 0.7f, 1.f), 9.f);
	Luce(FVector(330.f, 150.f, 320.f), FLinearColor(0.5f, 0.7f, 1.f), 9.f);
	Luce(FVector(-470.f, -230.f, 270.f), FLinearColor(1.f, 0.75f, 0.5f), 5.f); // dove comincia Elia
	// La bussola contro il muro di fondo: da li Elia entra dalla strada.
	Pezzo(TEXT("ingresso_bussola"), Soglia);
	Porta = Pezzo(TEXT("ingresso_porta"), Soglia + FVector(0.f, 51.f, 0.f));
	LuceBussola = Luce(Soglia + FVector(-70.f, 0.f, 236.f), FLinearColor(0.72f, 0.84f, 1.f), 2.f);
	LuceBussola->PointLightComponent->SetAttenuationRadius(260.f);
	LuceColpi = Luce(Fonti[0], FLinearColor(1.f, 0.75f, 0.35f), 0.f);
	LuceTemporale = Luce(FVector(560.f, -40.f, 300.f), FLinearColor(0.62f, 0.78f, 1.f), 0.f);
	LuceTemporale->PointLightComponent->SetAttenuationRadius(1700.f);

	// La scheda di lavoro e sul banco, storta come l'ha lasciata il cliente.
	if (Carta)
	{
		CartaBase = FTransform(FRotator(0.f, 101.f, 0.f), FVector(-355.f, 440.f, 97.0f));
		Carta->SetActorTransform(CartaBase);
		Carta->SetActorEnableCollision(false);
	}
	// La mano che la tiene e il braccio vero di Elia, con le dita che si chiudono sul bordo.
	USkeletalMesh* Braccio = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Elia/SKM_Elia_Braccio.SKM_Elia_Braccio"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UAnimSequenceBase* Stretta = AEliaCharacter::CaricaGesto(TEXT("Foglio"));
	if (Braccio && Stretta)
	{
		ManoCarta = GetWorld()->SpawnActor<ASkeletalMeshActor>();
		USkeletalMeshComponent* M = ManoCarta->GetSkeletalMeshComponent();
		M->SetMobility(EComponentMobility::Movable);
		M->SetSkeletalMesh(Braccio);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->PlayAnimation(Stretta, false);
		M->SetPlayRate(0.f);
		ManoCarta->SetActorHiddenInGame(true);
		// Numeri stampati da Strumenti/crea_gesti.py: il centro della presa, da che parte guarda il pollice, dove puntano le dita.
		PresaFoglio = FVector(-14.f, 36.f, 132.f);
		GiroPresa = FRotationMatrix::MakeFromXZ(FVector(-0.692f, -0.399f, 0.601f), FVector(-0.719f, 0.310f, -0.622f)).ToQuat();
	}
	LuceVano = Luce(FVector(-95.f, 0.f, 150.f), FLinearColor(1.f, 0.93f, 0.82f), 0.f);
	LuceVano->PointLightComponent->SetAttenuationRadius(260.f);
	LuceVano->PointLightComponent->SetSourceLength(60.f);
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bStelo = i % 2 == 1;
		AStaticMeshActor* M = Forma(Forme::Tondo, FVector(0.f, 0.f, -500.f), bStelo ? FVector(1.f, 1.f, 34.f) : FVector(2.2f, 2.2f, 34.f), bStelo ? FLinearColor(0.7f, 0.7f, 0.72f) : FLinearColor(0.02f, 0.02f, 0.022f));
		M->SetActorEnableCollision(false);
		Molle.Add(M);
	}

	Super::StartPlay();
	bFinale = UGameplayStatics::ParseOption(OptionsString, TEXT("finale")) == TEXT("b");
	if (bFinale) { Buio = 1.f; }
	for (TActorIterator<ALight> It(GetWorld()); It; ++It)
	{
		if (*It == LuceColpi || Guasti.Contains(*It)) { continue; }
		Luci.Add(It->GetLightComponent());
		LuciBase.Add(It->GetLightComponent()->Intensity);
	}
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.25f);
		SuonoAria = S->Ciclo(TEXT("ciclo_aria"), 0.f);
		SuonoPonte = S->Ciclo(TEXT("ciclo_motore"), 0.f, &Punti[Leva]);
	}
}

void AOfficinaGameMode::TrovaAuto()
{
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMesh* Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
		const FString Nome = Mesh ? Mesh->GetName() : FString();
		if (Nome == TEXT("scheda")) { Carta = *It; }
		if (Nome == TEXT("mano_scheda")) { It->SetActorHiddenInGame(true); } // la mano di prima, tutta d'un pezzo
		if (Nome != TEXT("auto_scura") && Nome != TEXT("auto_cofano") && Nome != TEXT("auto_dentro") && Nome != TEXT("a1_dyn_motore")) { continue; }
		Auto.Add(*It);
		if (Nome == TEXT("auto_cofano")) { Sportello = *It; }
	}
	// Carrelli, bracci e tamponi che la reggono, e il suo fondo con scarico e sospensioni: salgono e scendono con lei.
	for (const TCHAR* Nome : { TEXT("garage_ponte"), TEXT("garage_fondo") })
	{
		if (AStaticMeshActor* P = Pezzo(Nome, FVector::ZeroVector)) { Auto.Add(P); }
	}
	for (const AStaticMeshActor* A : Auto) { Base.Add(A->GetActorLocation()); }
	AggiornaAuto(0.f);
}

void AOfficinaGameMode::AggiornaAuto(float Delta)
{
	// Scende quanto a lungo si tiene la leva; negli ultimi centimetri rallenta.
	const float Altezza = Sollevata * (1.f - FMath::InterpEaseOut(0.f, 1.f, FMath::Min(1.f, Progresso[Leva]), 1.5f));
	for (int32 i = 0; i < Auto.Num(); ++i) { Auto[i]->SetActorLocation(Base[i] + FVector(0.f, 0.f, Altezza)); }
	if (Sportello)
	{
		if (Passo > Cofano || VetrinaCofano > 0.5f) { TempoCofano = TempoCofano < 0.f ? 0.f : TempoCofano + Delta; }
		// Il gancio scatta e il cofano balza di un dito; un attimo dopo le molle a gas lo portano su, frenando in cima.
		const float T = TempoCofano;
		const float Balzo = T <= 0.f ? 0.f : 3.2f * (1.f - FMath::Exp(-T * 14.f) * FMath::Cos(T * 38.f));
		const float Su = FMath::Clamp((T - 0.75f) / 1.9f, 0.f, 1.f);
		const float Frena = 1.f - FMath::Pow(1.f - Su, 3.f) * (1.f + 1.2f * Su);
		const float Assesta = T > 2.4f ? 0.7f * FMath::Exp(-(T - 2.4f) * 3.2f) * FMath::Sin((T - 2.4f) * 11.f) : 0.f;
		const float Gradi = CofanoFinale >= 0.f ? GradiCofano * CofanoFinale : FMath::Max(0.f, FMath::Lerp(Balzo, GradiCofano, Frena) + Assesta);
		Apertura = Gradi / GradiCofano;
		Sportello->SetActorRotation(FRotator(-Gradi, 0.f, 0.f));
		for (int32 i = 0; i < Molle.Num(); ++i)
		{
			const float Lato = i < 2 ? -1.f : 1.f;
			const FVector Sotto(-90.f, 70.f * Lato, 103.f + Altezza);
			const FVector Sopra = Sportello->GetActorTransform().TransformPosition(FVector(-55.f, 66.f * Lato, -7.f));
			const FVector Asse = (Sopra - Sotto).GetSafeNormal();
			Molle[i]->SetActorLocationAndRotation(i % 2 ? Sopra - Asse * 17.f : Sotto + Asse * 17.f, FRotationMatrix::MakeFromZ(Asse).ToQuat());
			Molle[i]->SetActorHiddenInGame(Apertura < 0.04f);
		}
		if (LuceVano)
		{
			LuceVano->SetActorLocation(Sportello->GetActorTransform().TransformPosition(FVector(-70.f, 0.f, -14.f)));
			LuceVano->PointLightComponent->SetIntensity(0.9f * FMath::SmoothStep(0.12f, 0.4f, Apertura) * (Scena == EScena::Motore ? FMath::Clamp(1.f - (TempoScena - 3.4f) / 3.f, 0.12f, 1.f) : 1.f));
		}
	}
	if (SuonoPonte && Delta > 0.f)
	{
		VolumePonte = FMath::FInterpTo(VolumePonte, Altezza < AltezzaPrima ? 0.6f : 0.f, Delta, 8.f);
		SuonoPonte->SetVolumeMultiplier(VolumePonte);
		SuonoPonte->SetPitchMultiplier(1.5f);
	}
	AltezzaPrima = Altezza;
}

void AOfficinaGameMode::Riparato(int32 Quale)
{
	if (Quale >= PrimoRicordo) { Ricordo = Quale - PrimoRicordo; Comincia(EScena::Ricordo); return; }
	Passo = Quale + 1;
	const USuoni* S = USuoni::Di(this);
	switch (Quale)
	{
	case Foglio:
		Di(TEXT("ELIA: Nessun nome. Nessun numero. Solo «fa un rumore»."), 5.f);
		Comincia(EScena::Foglio);
		break;
	case Leva:
		if (S) { S->Suona(TEXT("pulsante"), Punti[Leva], 0.8f, 0.f, 0.8f); }
		if (S) { S->Suona(TEXT("atterra"), FVector(0.f, 0.f, 40.f), 1.f, 0.f, 0.6f); }
		Di(TEXT("ELIA: Vediamo cos'hai."), 3.f);
		if (Elia()) { Elia()->Scossa(0.5f); }
		for (int32 i = 0; i < 14; ++i)
		{
			const FVector Lato = FRotator(0.f, i * 26.f, 0.f).Vector();
			Effetti->Sbuffo(FVector(Lato.X * 170.f, Lato.Y * 90.f, 12.f), Lato * 130.f, 60.f, 1.6f, 0.5f);
		}
		break;
	case Cofano: if (S) { S->Suona(TEXT("gancio"), Punti[Cofano], 1.f); S->Suona(TEXT("molle"), Punti[Cofano], 0.9f); }
		Comincia(EScena::Cofano);
		break;
	case Candela: Di(TEXT("ELIA: Candela a posto."), 3.f); break;
	case Bobina:
		Di(TEXT("ELIA: Bobina a posto. Allora che rumore fai?"), 4.f);
		bCerca = true;
		TempoColpi = -4.f;
		break;
	case Segno:
		Comincia(EScena::Motore);
		break;
	default: break;
	}
}

bool AOfficinaGameMode::Guardato(int32 Quale) const
{
	const AEliaCharacter* Lui = Elia();
	if (!Lui || Scena != EScena::Nessuna) { return false; }
	const FVector Verso = Punti[Quale] - Lui->Occhi();
	return Verso.Size() < 230.f && (Verso.GetSafeNormal() | Lui->GetControlRotation().Vector()) > 0.94f;
}

void AOfficinaGameMode::EntraDallaPorta(float Prima)
{
	const float T = TempoScena;
	auto Ora = [Prima, T](float Quando) { return Prima < Quando && T >= Quando; };
	const USuoni* S = USuoni::Di(this);
	if (S && !SuonoPioggia) { SuonoPioggia = S->Ciclo(TEXT("ciclo_pioggia"), 0.55f); }
	// Si apre sotto la spinta e il chiudiporta la riporta indietro: rallenta poco prima di battere.
	const float Aperta = FMath::SmoothStep(2.55f, 4.0f, T) * (1.f - FMath::Pow(FMath::Clamp((T - 4.7f) / 2.1f, 0.f, 1.f), 1.6f));
	Porta->SetActorRotation(FRotator(0.f, 86.f * Aperta, 0.f));
	Elia()->ManiInScena(TEXT("Spinge"), 0.93f * FMath::SmoothStep(1.7f, 2.6f, T), FMath::SmoothStep(1.5f, 2.2f, T) * (1.f - FMath::SmoothStep(3.0f, 3.7f, T)));
	// Con la porta chiusa la pioggia resta fuori.
	if (SuonoPioggia) { SuonoPioggia->SetVolumeMultiplier(FMath::Lerp(0.55f, 0.07f, FMath::SmoothStep(3.2f, 6.8f, T))); }
	if (!S) { return; }
	const float Passi_[] = { 0.5f, 1.3f, 3.3f, 3.9f, 4.6f, 5.3f, 6.2f };
	for (int32 k = 0; k < UE_ARRAY_COUNT(Passi_); ++k) { if (Ora(Passi_[k])) { S->Suona(*FString::Printf(TEXT("passo_%d"), k % 4 + 1), Elia()->GetActorLocation(), 0.5f, 0.f, 0.95f + 0.03f * (k % 3)); } }
	const FVector Maniglia = Soglia + FVector(0.f, -30.f, 105.f);
	if (Ora(2.5f)) { S->Suona(TEXT("gancio"), Maniglia, 0.7f, 0.f, 0.8f); }
	if (Ora(2.7f)) { S->Suona(TEXT("molla"), Maniglia, 0.25f, 0.f, 0.6f); }
	if (Ora(6.8f)) { S->Suona(TEXT("gancio"), Maniglia, 0.8f, 0.f, 0.6f); S->Suona(TEXT("toc"), Maniglia, 0.5f, 0.f, 0.7f); }
}

void AOfficinaGameMode::Neon(float Quanto)
{
	for (int32 i = 0; i < Luci.Num(); ++i) { Luci[i]->SetIntensity(LuciBase[i] * Quanto); }
}

void AOfficinaGameMode::Comincia(EScena Quale)
{
	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	Lui->LavoraSu(nullptr);
	Suggerimento.Empty();
	InvitoAttivo = -1;
	Scena = Quale;
	TempoScena = 0.f;
	const FVector Da = Lui->Occhi();
	const FVector Avanti = Lui->GetControlRotation().Vector();
	Riprese = { { 0.f, Da, Da + Avanti * 100.f, 95.f, 0.f } };
	if (Quale == EScena::Ingresso)
	{
		// Fuori piove. Dal vetro si vede la luce dell'officina: due palmi sul maniglione, la porta cede, due passi, e si e dentro.
		const float Z = Da.Z;
		const FVector Vetro = Soglia + FVector(0.f, 0.f, 142.f), Auto_(-150.f, 0.f, 105.f);
		Riprese = { { 0.f, FVector(Soglia.X - 92.f, Soglia.Y + 5.f, Z - 5.f), Vetro + FVector(0.f, 6.f, -34.f), 84.f, 0.f },
			{ 1.7f, FVector(Soglia.X - 80.f, Soglia.Y, Z), Vetro + FVector(0.f, 0.f, 8.f), 80.f, 0.f },
			{ 2.6f, FVector(Soglia.X - 68.f, Soglia.Y, Z - 5.f), Vetro + FVector(0.f, 0.f, -20.f), 82.f, 0.f },
			{ 4.3f, FVector(Soglia.X - 2.f, Soglia.Y - 10.f, Z - 1.f), Auto_ + FVector(0.f, -60.f, 30.f), 88.f, 0.f },
			{ 5.8f, FVector(Soglia.X + 84.f, Soglia.Y - 6.f, Z), FVector(-110.f, 480.f, 168.f), 66.f, 0.f },
			{ 7.2f, FVector(Soglia.X + 96.f, Soglia.Y - 4.f, Z), FVector(-98.f, 480.f, 172.f), 58.f, 0.f },
			{ 9.0f, FVector(Soglia.X + 118.f, Soglia.Y, Z), Auto_ + FVector(0.f, 0.f, 60.f), 95.f, 0.f } };
	}
	else if (Quale == EScena::Foglio)
	{
		// Elia guarda il banco, prende la scheda, la legge da vicino e la rimette giu: li resta.
		const FVector Banco = CartaBase.GetLocation();
		const FVector Lettura = Da + (FVector(Banco.X, Banco.Y, 0.f) - FVector(Da.X, Da.Y, 0.f)).GetSafeNormal() * 60.f - FVector(0.f, 0.f, 26.f);
		Riprese.Append({ { 0.8f, Da + (Banco - Da) * 0.12f, Banco, 74.f, 0.f }, { 1.9f, Da, Lettura, 60.f, 36.f }, { 6.2f, Da + FVector(0.f, 0.f, -0.8f), Lettura, 54.f, 36.f },
			{ 7.2f, Da + (Banco - Da) * 0.12f, Banco, 74.f, 0.f }, { 8.1f, Da, Da + Avanti * 100.f, 95.f, 0.f } });
	}
	else if (Quale == EScena::Cofano)
	{
		// Chino sulla fessura mentre il gancio scatta; il cofano sale e la luce si accende sul motore, che gli occhi percorrono piano.
		Riprese.Append({ { 0.6f, FVector(-292.f, 26.f, 134.f), FVector(-215.f, 0.f, 108.f), 72.f, 0.f },
			{ 1.3f, FVector(-298.f, 24.f, 142.f), FVector(-200.f, 0.f, 118.f), 72.f, 0.f },
			{ 2.9f, FVector(-268.f, 30.f, 172.f), FVector(-155.f, 8.f, 114.f), 64.f, 125.f },
			{ 4.6f, FVector(-236.f, -22.f, 158.f), FVector(-158.f, -14.f, 114.f), 52.f, 88.f },
			{ 5.8f, Da, FVector(-160.f, 0.f, 118.f), 95.f, 0.f } });
	}
	else if (Quale == EScena::Ricordo)
	{
		// Gli occhi si avvicinano alla parete, restano il tempo di leggere, e tornano dov'erano.
		const FRicordo& R = Ricordi[Ricordo];
		const float Fuoco = FVector::Dist(R.Dove, R.Mira);
		const FVector Giu(0.f, 0.f, R.Scorre);
		Riprese.Append({ { 1.2f, R.Dove, R.Mira, R.Gradi, Fuoco }, { 1.9f, R.Dove, R.Mira, R.Gradi, Fuoco },
			{ 1.2f + R.Quanto, R.Dove + Giu + (R.Mira - R.Dove) * 0.05f, R.Mira + Giu, R.Gradi - 3.f, Fuoco * 0.95f }, { 2.4f + R.Quanto, Da, Da + Avanti * 100.f, 95.f, 0.f } });
	}
	else
	{
		Riprese.Append({
			{ 1.6f, FVector(-212.f, -10.f, 150.f), SegnoGiallo, 78.f, 65.f },         // si china sul segno
			{ 3.4f, FVector(-206.f, -10.f, 146.f), SegnoGiallo, 70.f, 60.f },         // l'ultimo colpo, poi silenzio
			{ 7.2f, Piccolo, FVector(-150.f, -11.f, 118.4f), 112.f, 6.f },            // tutto cresce
			{ 8.6f, Piccolo, FVector(-149.f, -14.f, 124.f), 100.f, 0.f },             // il cofano e un cielo
			{ 9.4f, Piccolo, FVector(-146.f, -15.f, 117.6f), 92.f, 9.f },             // cade la chiave
			{ 10.4f, Piccolo, FVector(-146.f, -15.f, 117.4f), 88.f, 9.f },
			{ 11.1f, Piccolo, FVector(-155.f, -30.f, 126.f), 86.f, 35.f },             // passi: ci si volta
			{ 11.8f, Piccolo, VisoBruno, 78.f, 25.f },                                 // il viso di Bruno riempie il cielo
			{ 15.4f, Piccolo, VisoBruno, 66.f, 25.f },
			{ 10.8f + Visita, Piccolo, FVector(-172.f, -18.f, 130.f), 78.f, 14.f },    // la mano
			{ 11.8f + Visita, FVector(-156.f, -15.5f, 119.f), Bocca, 74.f, 15.f },            // qualcosa respira
			{ 13.f + Visita, FVector(-160.5f, -18.f, 119.2f), Bocca, 84.f, 12.f },             // scivola
			{ 14.2f + Visita, FVector(-164.5f, -24.f, 118.6f), Bocca, 100.f, 0.f },            // si stacca da terra
			{ 15.f + Visita, FVector(-168.f, -30.f, 120.f), Bocca + FVector(20.f, 0.f, 0.f), 118.f, 0.f },
			{ FineMotore, FVector(-134.f, -30.f, 119.6f), Bocca + FVector(60.f, 0.f, 0.f), 138.f, 0.f } });
		Trave = Pezzo(TEXT("sala_chiave"), FVector(0.f, 0.f, -500.f));
		for (int32 i = 0; i < 46; ++i)
		{
			const FVector Dove(FMath::FRandRange(-157.f, -140.f), FMath::FRandRange(-18.7f, -11.6f), 116.15f);
			AStaticMeshActor* Truciolo = Forma(Forme::Cubo, Dove, FVector(FMath::FRandRange(0.12f, 0.5f), 0.1f, 0.06f), FLinearColor(0.8f, 0.6f, 0.3f), FMath::FRandRange(0.f, 180.f));
			Truciolo->SetActorEnableCollision(false);
			Trucioli.Add(Truciolo);
			TrucioliBase.Add(Dove);
		}
		Obiettivo.Empty();
		if (SuonoPonte) { SuonoPonte->SetVolumeMultiplier(0.f); }
	}
}

void AOfficinaGameMode::AggiornaScena(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const float Prima = TempoScena;
	TempoScena += Delta;
	const APlayerController* Mani = Cast<APlayerController>(Lui->GetController());
	SaltoTenuto = Mani && Mani->IsInputKeyDown(EKeys::Enter) ? SaltoTenuto + Delta : 0.f;
	if (SaltoTenuto > 0.7f)
	{
		SaltoTenuto = 0.f;
		TempoScena = Riprese.Last().Quando;
	}

	// Tra un'inquadratura e l'altra si parte e si arriva piano.
	int32 i = 0;
	while (i < Riprese.Num() - 2 && TempoScena > Riprese[i + 1].Quando) { ++i; }
	const FInquadratura& A = Riprese[i];
	const FInquadratura& B = Riprese[i + 1];
	const float T = FMath::Clamp((TempoScena - A.Quando) / (B.Quando - A.Quando), 0.f, 1.f);
	float S = FMath::SmoothStep(0.f, 1.f, T);
	const bool bMotore = Scena == EScena::Motore;
	// Rimpicciolendo la distanza cala in proporzione: sembra che cresca il mondo. Nel condotto si accelera e basta.
	if (bMotore && i == 2) { S = (1.f - FMath::Pow(0.02f, S)) / 0.98f; }
	if (bMotore && A.Quando > 12.9f + Visita) { S = i == Riprese.Num() - 2 ? T * T : T; }
	const FVector Dove = FMath::Lerp(A.Dove, B.Dove, S);
	const FVector Mira = FMath::Lerp(A.Mira, B.Mira, S);
	FRotator Verso = (Mira - Dove).Rotation();
	const float Dentro = 13.f + Visita;
	// Lo sguardo resta dritto: e l'aria a tirare, non il mondo a girare.
	if (bMotore && TempoScena > Dentro) { Verso.Roll = 7.f * FMath::Sin((TempoScena - Dentro) * 2.6f) * (TempoScena - Dentro) / (FineMotore - Dentro); }
	float Fuoco = A.Fuoco > 0.f && B.Fuoco > 0.f ? FMath::Lerp(A.Fuoco, B.Fuoco, S) : T < 0.5f ? A.Fuoco : B.Fuoco;
	// Gli occhi di Bruno restano nitidi mentre si china; quando scatta la mano, il fuoco passa alle dita.
	if (bMotore && Bruno && TempoScena > 11.2f && TempoScena < 16.5f) { Fuoco = FVector::Dist(Dove, Bruno->Viso) - 1.5f; }
	Lui->Regia(Dove, Verso, FMath::Lerp(A.Gradi, B.Gradi, S), Fuoco);

	if (bMotore) { EntraNelMotore(Prima); }
	if (Scena == EScena::Ingresso) { EntraDallaPorta(Prima); }
	if (Scena == EScena::Foglio)
	{
		PrendiFoglio(Dove, Verso, Prima);
	}
	if (Scena == EScena::Ricordo && Prima < 1.7f && TempoScena >= 1.7f) { Di(Ricordi[Ricordo].Frase, 3.f); }
	if (Scena == EScena::Cofano)
	{
		// Le due mani entrano sotto il bordo, sollevano, e appena le molle a gas lo reggono lasciano la presa.
		const float T_ = TempoScena;
		Lui->ManiInScena(TEXT("Solleva"), 2.f * FMath::SmoothStep(0.25f, 2.3f, T_), FMath::SmoothStep(0.1f, 0.6f, T_) * (1.f - FMath::SmoothStep(2.2f, 2.8f, T_)));
	}
	if (TempoScena < Riprese.Last().Quando) { return; }
	if (bMotore) { VaiA(TEXT("/Game/Mappe/a2_aspirazione"), 0.35f); return; }
	if (Scena == EScena::Ingresso)
	{
		Lui->SetActorLocation(FVector(Soglia.X + 118.f, Soglia.Y, Lui->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Solido(Soglia + FVector(-70.f, 0.f, 131.f), FVector(152.f, 186.f, 262.f));
		Di(TEXT("ELIA: Ultima macchina, e poi a casa."), 5.f);
	}
	Scena = EScena::Nessuna;
	Lui->Guarda(Verso);
	Lui->FineRegia();
}

// La mano arriva da sotto, il cartoncino si solleva dal bordo vicino, sale davanti agli occhi, e alla fine torna sul banco.
void AOfficinaGameMode::PrendiFoglio(const FVector& Occhi, const FRotator& Verso, float Prima)
{
	if (!Carta) { return; }
	const float T = TempoScena;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	auto Tra = [T](float Da, float A) { return FMath::SmoothStep(Da, A, T); };
	const FRotationMatrix Occhiata(Verso);
	const FVector Avanti = Occhiata.GetUnitAxis(EAxis::X), Destra = Occhiata.GetUnitAxis(EAxis::Y), Alto = Occhiata.GetUnitAxis(EAxis::Z);

	// Tenuto davanti: appena inclinato, con il respiro della mano.
	const float Trema = 0.35f * FMath::Sin(T * 1.7f) + 0.12f * FMath::Sin(T * 5.3f);
	const FQuat Piatto = FRotationMatrix::MakeFromZX(-Avanti, Alto).ToQuat();
	const FQuat Tenuto = FQuat(Avanti, FMath::DegreesToRadians(-3.f + 0.8f * Trema)) * FQuat(Destra, FMath::DegreesToRadians(-7.f + 1.2f * FMath::Sin(T * 1.1f))) * Piatto;
	const FVector Davanti = Occhi + Avanti * 36.f + Destra * (0.4f + 0.2f * Trema) + Alto * (-0.6f + 0.3f * Trema);

	const float Su = Tra(0.95f, 1.95f) * (1.f - Tra(6.1f, 7.1f));
	const float Lembo = Tra(0.55f, 0.95f) * (1.f - Tra(7.05f, 7.45f)); // il bordo verso Elia si alza per primo e si posa per ultimo
	if (T > 4.f) { CartaBase.SetRotation(FRotator(0.f, 94.f, 0.f).Quaternion()); } // riappoggiato un po' piu dritto
	const FQuat Giu = CartaBase.GetRotation();
	const FQuat Alzato = Giu * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(17.f * Lembo));
	const FVector DoveGiu = CartaBase.GetLocation() + FVector(0.f, 0.f, 3.4f * Lembo);
	FVector Dove = FMath::Lerp(DoveGiu, Davanti, Su);
	Dove += (FVector(0.f, 0.f, 3.f) - Avanti * 4.f) * FMath::Sin(Su * PI); // un arco, non una linea
	const FTransform Ora(FQuat::Slerp(Alzato, Tenuto, Su), Dove);
	Carta->SetActorTransform(Ora);

	const float Presa = Tra(0.2f, 0.7f) * (1.f - Tra(7.25f, 7.9f));
	if (ManoCarta)
	{
		ManoCarta->SetActorHiddenInGame(Presa < 0.01f);
		// Le dita arrivano aperte, si chiudono sul bordo in basso a destra, si riaprono quando il foglio e giu.
		const float Chiuse = Tra(0.5f, 0.85f) * (1.f - Tra(7.0f, 7.35f));
		ManoCarta->GetSkeletalMeshComponent()->SetPosition(0.49f * Chiuse, false);
		// La carta ha X verso l'alto della pagina e Y a destra; il pollice sta davanti, le dita dietro.
		const FQuat Pagina = FRotationMatrix::MakeFromXZ(FVector(0.55f, -0.83f, 0.f), FVector::ZAxisVector).ToQuat();
		const FQuat Giro = Ora.GetRotation() * Pagina * GiroPresa.Inverse();
		const FVector Bordo = Ora.TransformPosition(FVector(-6.2f, 6.9f, 0.05f)) + Ora.GetRotation().RotateVector(FVector(-13.f, 16.f, -3.f)) * (1.f - Presa);
		ManoCarta->SetActorLocationAndRotation(Bordo - Giro.RotateVector(PresaFoglio), Giro);
	}
	if (const USuoni* S = USuoni::Di(this))
	{
		if (Passa(0.75f)) { S->Suona(TEXT("carta"), Ora.GetLocation(), 0.9f); }
		if (Passa(3.7f)) { S->Suona(TEXT("carta"), Ora.GetLocation(), 0.35f, 0.f, 1.25f); }
		if (Passa(7.05f)) { S->Suona(TEXT("carta"), Ora.GetLocation(), 0.7f, 0.f, 0.85f); }
	}
}

void AOfficinaGameMode::EntraNelMotore(float Prima)
{
	AEliaCharacter* Lui = Elia();
	const float T = TempoScena;
	const USuoni* S = USuoni::Di(this);
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };

	// I neon impazziscono, poi si calmano piu bassi.
	const float Ansia = T < 1.8f ? 0.3f : T < 7.f ? 0.75f : 0.25f;
	// Da vicino il metallo riflette di piu: la luce cala insieme alla statura.
	Neon((1.f - 0.6f * FMath::Clamp((T - 3.4f) / 3.f, 0.f, 1.f)) * (1.f - Ansia * FMath::Clamp(FMath::PerlinNoise1D(T * 9.f) + 0.45f, 0.f, 1.f)));

	if (Passa(1.8f))
	{
		if (S) { S->Suona(TEXT("toc"), SegnoGiallo, 1.f, 0.f, 0.6f); }
		Lui->Scossa(1.f);
		Lui->Lampo(0.35f);
	}
	if (Passa(3.6f)) { Di(TEXT("ELIA: No. No, no, no."), 3.f); }
	if (Passa(3.4f) && S) { S->Suona(TEXT("scatto"), SegnoGiallo, 1.f, 0.f, 0.35f); }
	// La chiave cade come una trave e rimbalza.
	if (Trave && T > 8.7f)
	{
		const float Giu = FMath::Clamp((T - 8.7f) / 0.55f, 0.f, 1.f);
		const float Balzo = T > 9.25f ? FMath::Abs(FMath::Sin((T - 9.25f) * 11.f)) * 1.6f * FMath::Exp(-(T - 9.25f) * 4.5f) : 0.f;
		// Lunga trenta centimetri: cade di traverso davanti a lui, ruotando.
		const FQuat Sdraiata = FRotationMatrix::MakeFromZY(-FVector::YAxisVector, FVector::ZAxisVector).ToQuat();
		const FQuat Gira(FVector::XAxisVector, FMath::DegreesToRadians(70.f * (1.f - Giu) + Balzo * 4.f));
		Trave->SetActorLocationAndRotation(FVector(-144.f, 0.f, 118.1f + 45.f * (1.f - Giu * Giu) + Balzo), Gira * Sdraiata);
	}
	if (Passa(9.25f))
	{
		if (S) { S->Suona(TEXT("chiave_1"), Lui->GetActorLocation(), 1.f, 0.f, 0.3f); S->Suona(TEXT("atterra"), Lui->GetActorLocation(), 1.f, 0.f, 0.4f); }
		Lui->Scossa(1.f);
		for (int32 i = 0; i < 16; ++i) { Effetti->Sbuffo(FVector(-146.f, -15.f, 116.3f), FRotator(0.f, i * 22.5f, 0.f).Vector() * 5.f, 1.6f, 1.3f, 0.5f); }
	}
	if (Passa(9.6f) && S) { S->Suona(TEXT("chiave_2"), Lui->GetActorLocation(), 0.6f, 0.f, 0.35f); }

	// Il condotto respira: due volte piano, poi non smette piu.
	ArrivaBruno(Prima);
	const float U = T - Visita;
	const float Respiro = U < 10.8f ? 0.f : U < 12.6f ? 0.45f * FMath::Square(FMath::Sin((U - 10.8f) * PI / 0.9f)) : FMath::Clamp((U - 12.6f) / 1.6f, 0.f, 1.f);
	if (Passa(11.f + Visita)) { Di(TEXT("ELIA: Il motore… sta respirando."), 3.f); }
	if (SuonoAria)
	{
		SuonoAria->SetVolumeMultiplier(Respiro);
		SuonoAria->SetPitchMultiplier(0.55f + 0.7f * Respiro);
	}
	Tirati += Respiro * Respiro * (T - Prima) * 1.6f;
	for (int32 i = 0; i < Trucioli.Num(); ++i)
	{
		// I piu vicini alla bocca partono prima: scivolano, poi volano dentro.
		const float Mio = FMath::Clamp(Tirati - 0.02f * i, 0.f, 1.f);
		const FVector Bordo(-161.f, -25.f, 117.8f);
		const FVector Ora = Mio < 0.7f ? FMath::Lerp(TrucioliBase[i], Bordo, FMath::Square(Mio / 0.7f)) : FMath::Lerp(Bordo, Bocca + FVector(12.f, 0.f, 0.f), (Mio - 0.7f) / 0.3f);
		Trucioli[i]->SetActorLocationAndRotation(Ora, FRotator(Mio * 900.f, i * 40.f + Mio * 500.f, 0.f));
	}
	if (U > 11.f && Respiro > 0.2f) { Lui->Scossa(0.05f + 0.2f * Respiro); }
	if (Passa(13.3f + Visita) && S) { S->Suona(TEXT("avviamento"), Lui->GetActorLocation(), 0.9f, 0.f, 0.7f); }
	if (U > 13.f)
	{
		// L'aria che corre dentro porta con se polvere e trucioli: si capisce da che parte si va.
		const FVector Occhio = Riprese.Last().Dove;
		for (int32 i = 0; i < 2; ++i) { Effetti->Sbuffo(Occhio + FVector(-34.f, 0.f, 0.f) + FMath::VRand() * 9.f, FVector(170.f, 0.f, 0.f) + FMath::VRand() * 12.f, 1.4f, 0.5f, 0.35f); }
	}
}

// Lavora, ti nota, si china, prova a prenderti: per lui e un moscerino sul motore.
void AOfficinaGameMode::ArrivaBruno(float Prima)
{
	const float T = TempoScena;
	const USuoni* S = USuoni::Di(this);
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	auto Tra = [T](float Da, float A) { return FMath::SmoothStep(Da, A, T); };
	const FVector Io = Piccolo; // non gli occhi del corpo, che e rimasto a grandezza naturale

	for (int32 i = 0; i < 3; ++i)
	{
		// Passi di un gigante: gravi, e il metallo trema.
		if (Passa(9.8f + 0.55f * i)) { if (S) { S->Suona(TEXT("passo_2"), FVector(-330.f + 25.f * i, -15.f, 20.f), 1.f, 0.f, 0.4f); } Elia()->Scossa(0.3f + 0.1f * i); }
	}
	if (Passa(10.f)) { Di(TEXT("BRUNO: Elia? Il cofano aperto, e nessuno."), 2.8f); }
	if (Passa(10.2f))
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 1.f);
		LuceBruno = Luce(FVector(-158.f, -44.f, 134.f), FLinearColor(1.f, 0.88f, 0.76f), 0.f);
	}
	if (!Bruno) { return; }

	const float Arriva = Tra(10.4f, 12.f), Via = Tra(18.f, 19.4f), China = Tra(14.f, 15.6f);
	Bruno->Viso = FMath::Lerp(FVector(-275.f, -15.f, 176.f), VisoBruno, Arriva) + FVector(5.f, 0.f, -6.f) * China + FVector(-40.f, 0.f, 25.f) * Via;
	Bruno->Verso = FRotator(-12.f * Arriva, 0.f, 0.f);
	Bruno->Chino = 58.f * Arriva;
	const bool bVisto = T > 12.7f;
	Bruno->Osserva(bVisto ? Io : FVector(-150.f, 12.f, 118.f), bVisto);
	Bruno->Piega = 9.f * Tra(12.9f, 13.6f) * (1.f - China);
	LuceBruno->PointLightComponent->SetIntensity(0.075f * Arriva * (1.f - Via));
	if (Passa(12.7f)) { Elia()->Scossa(0.35f); if (S) { S->Suona(TEXT("scatto"), Io, 0.7f, 0.f, 0.3f); } }
	if (Passa(13.7f)) { Bruno->Batti(); Di(TEXT("BRUNO (davanti): E tu cosa sei? Un moscerino?"), 2.8f); }

	// La mano si ferma sopra Elia, poi scatta: un attimo troppo tardi, il condotto lo ha gia tirato via.
	const float Presa = Tra(16.6f, 17.2f);
	// Arriva di lato, cosi il viso resta in vista: indice e pollice aperti, come per prendere una briciola.
	const FVector Sopra = FVector(-165.f, -7.f, 125.f) + FVector(0.f, 0.25f, 0.35f) * FMath::Sin(T * 4.f);
	Bruno->Allunga(FMath::Lerp(Sopra, FVector(-157.f, -14.5f, 118.6f), Presa), FVector(0.74f, -0.36f, -0.57f), Tra(14.2f, 15.9f) * (1.f - Via), FVector(0.f, -0.55f, 0.83f));
	Bruno->Stringi(0.2f * FMath::Square(FMath::Sin(T * 2.2f)) * Tra(15.4f, 16.f) * (1.f - Presa) + Tra(17.f, 17.3f), true);
	if (Passa(17.2f)) { Elia()->Scossa(0.8f); if (S) { S->Suona(TEXT("atterra"), Io, 1.f, 0.f, 0.45f); } }
}

void AOfficinaGameMode::AggiornaColpi(float Delta)
{
	const AEliaCharacter* Lui = Elia();
	if (!Lui || Passo != Segno || Scena != EScena::Nessuna || InUscita()) { LuceColpi->PointLightComponent->SetIntensity(0.f); return; }
	const FVector& Qui = Fonti[Fonte];
	const float Prima = TempoColpi;
	TempoColpi += Delta;
	if (Prima < 0.f && TempoColpi >= 0.f) { Di(TEXT("ELIA: Tre colpi. A motore spento."), 4.f); }

	// Tre colpi, poi silenzio; a ogni colpo la luce sussulta da dove viene il suono.
	const float Giro = FMath::Fmod(FMath::Max(TempoColpi, 0.f), 3.2f);
	float Lampo = 0.f;
	for (const float Istante : { 0.05f, 0.5f, 0.95f })
	{
		if (TempoColpi <= 0.f) { break; }
		if (Giro >= Istante && Giro - Delta < Istante)
		{
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Qui, 1.f, 0.03f); }
			// Piu si e vicini, piu il colpo si sente anche negli occhi e nei neon.
			const float Vicino = FMath::Clamp(1.f - FVector::Dist(Lui->GetActorLocation(), Qui) / 800.f, 0.f, 1.f);
			Elia()->Scossa(0.1f + 0.3f * Vicino);
		}
		if (Giro >= Istante) { Lampo = FMath::Max(0.f, 1.f - (Giro - Istante) / 0.35f); }
	}
	LuceColpi->SetActorLocation(Qui + FVector(0.f, 0.f, 45.f));
	LuceColpi->PointLightComponent->SetIntensity(14.f * Lampo);
	Neon(1.f - 0.45f * Lampo);

	if (bCerca && TempoColpi > 1.5f && FVector::Dist2D(Lui->GetActorLocation(), Qui) < Arrivo)
	{
		if (Fonte == 0) { Di(TEXT("ELIA: Era qui. Si è spostato."), 3.f); }
		if (Fonte == 1) { Di(TEXT("ELIA: Di nuovo davanti. Viene dal motore."), 3.f); }
		if (Fonte == 2)
		{
			bCerca = false;
			Di(TEXT("ELIA: Vernice gialla. Questo segno… l'ho fatto io."), 5.f);
			return;
		}
		++Fonte;
		TempoColpi = -0.8f;
	}
}

void AOfficinaGameMode::AggiornaFinale(float Delta)
{
	const float Prima = TempoFinale;
	TempoFinale += Delta;
	const float T = TempoFinale;
	auto Passa = [&](float Q) { return Prima < Q && T >= Q; };
	auto Tra = [T](float A, float B) { return FMath::SmoothStep(A, B, T); };
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	if (Prima <= 0.f)
	{
		Lui->SetActorHiddenInGame(true);
		Lui->SetActorLocation(FVector(330.f, 330.f, Lui->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Progresso[Leva] = 1.f;
		Obiettivo.Empty();
		Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 1.f);
		if (SuonoPioggia) { SuonoPioggia->SetVolumeMultiplier(0.f); }
		// Il sole del mattino dalla porta: e finita la notte.
		Faro(FVector(-560.f, -430.f, 330.f), FVector(-250.f, 10.f, 90.f), FLinearColor(1.f, 0.84f, 0.64f), 150.f, 38.f, 1500.f, 2.5f);
		LuceTemporale->PointLightComponent->SetLightColor(FLinearColor(1.f, 0.90f, 0.78f));
	}
	Suggerimento.Empty();
	InvitoAttivo = -1;
	for (const TObjectPtr<APointLight>& G : Guasti) { if (G) { G->PointLightComponent->SetIntensity(0.f); } }
	// Tre colpi a motore spento: i neon calano, come la prima volta.
	Battito = FMath::Max(0.f, Battito - Delta * 3.4f);
	for (const float Q : { 8.6f, 9.05f, 9.5f }) { if (Passa(Q)) { Battito = 1.f; if (S) { S->Suona(TEXT("toc"), Fonti[2], 1.f, 0.f); } } }
	Neon(0.40f * (1.f - 0.5f * Battito));
	LuceTemporale->PointLightComponent->SetIntensity(22.f);
	LuceColpi->SetActorLocation(Fonti[2] + FVector(20.f, 0.f, 95.f));
	LuceColpi->PointLightComponent->SetIntensity(9.f * Battito);

	const float Giu = FMath::Square(FMath::Clamp((T - 3.1f) / 1.5f, 0.f, 1.f)), Su = Tra(12.4f, 14.2f);
	CofanoFinale = 0.70f * (T < 6.f ? 1.f - Giu : Su); // fin dove arriva il suo braccio
	if (Passa(4.6f) && S) { S->Suona(TEXT("gancio"), FVector(-215.f, 0.f, 105.f), 1.f, 0.f, 0.8f); }
	if (Passa(12.3f) && S) { S->Suona(TEXT("scatto"), FVector(-215.f, 0.f, 105.f), 0.8f); }
	AggiornaAuto(Delta);

	const float Via = Tra(5.6f, 7.8f) * (1.f - Tra(10.6f, 12.1f));
	if (Sara && Sportello)
	{
		const FVector Bordo = Sportello->GetActorTransform().TransformPosition(FVector(-112.f, 16.f, -3.f));
		Sara->Viso = FMath::Lerp(FVector(-264.f, 24.f, 151.f), FVector(-372.f, 96.f, 152.f), Via) - FVector(0.f, 0.f, 9.f * Tra(3.1f, 4.6f) * (1.f - Tra(4.8f, 5.6f)));
		Sara->Verso = FRotator(0.f, 150.f * Via, 0.f);
		Sara->Chino = 12.f * Tra(3.1f, 4.6f) * (1.f - Tra(4.8f, 5.6f)) + 20.f * Su;
		const bool bSente = T > 9.7f;
		Sara->Osserva(Via > 0.5f && !bSente ? FVector(-620.f, 260.f, 140.f) : T > 14.2f ? FVector(-150.f, 0.f, 112.f) : Bordo, bSente);
		const float Mano = FMath::Max(Tra(1.4f, 2.6f) * (1.f - Tra(4.9f, 5.7f)), Tra(11.7f, 12.4f) * (1.f - 0.7f * Tra(14.2f, 15.f)));
		Sara->Allunga(Bordo, FVector(0.80f, -0.15f, 0.35f), Mano, FVector(0.f, 0.6f, 0.8f));
		Sara->Stringi(0.35f * Mano);
	}
	if (Passa(15.0f)) { Di(TEXT("SARA (davanti): Elia?"), 1.6f); }

	const float K = FMath::SmoothStep(0.f, 16.f, T);
	const FVector Da = FMath::Lerp(FVector(-452.f, -205.f, 158.f), FVector(-418.f, -168.f, 150.f), K), A(-268.f, 14.f, 126.f);
	Lui->Regia(Da + FVector(1.2f * FMath::Sin(0.7f * T), 0.9f * FMath::Sin(0.53f * T), 0.7f * FMath::Sin(0.9f * T)), (A - Da).Rotation(), FMath::Lerp(56.f, 46.f, K), FVector::Dist(Da, A));
	Buio = T < 3.f ? 1.f - Tra(0.4f, 3.f) : T > 17.f ? 1.f : 0.f;
	if (Passa(19.5f)) { Titoli(2); }
}

void AOfficinaGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!LuceColpi || !Elia()) { return; }
	if (const ACilindroController* Regia = Cast<ACilindroController>(Elia()->GetController()); Regia && Regia->Menu == EMenu::Inizio) { AggiornaVetrina(*Regia, DeltaSeconds); return; }
	if (bFinale) { AggiornaFinale(DeltaSeconds); return; }
	if (!bArrivato)
	{
		bArrivato = true;
		const bool bPorta = Porta && UGameplayStatics::HasOption(OptionsString, TEXT("ingresso"));
		Elia()->SetActorLocation(FVector(Soglia.X + (bPorta ? -100.f : 118.f), Soglia.Y, Elia()->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Elia()->Guarda(FRotator(0.f, bPorta ? 0.f : 20.f, 0.f));
		if (bPorta) { Comincia(EScena::Ingresso); }
		else { Solido(Soglia + FVector(-70.f, 0.f, 131.f), FVector(152.f, 186.f, 262.f)); Di(TEXT("ELIA: Ultima macchina, e poi a casa."), 5.f); }
	}
	if (Scena != EScena::Nessuna)
	{
		AggiornaAuto(DeltaSeconds);
		AggiornaScena(DeltaSeconds);
		return;
	}
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaAuto(DeltaSeconds);
	AggiornaColpi(DeltaSeconds);

	// Le spie si accendono solo quando tocca a loro.
	for (int32 i = 0; i < Guasti.Num(); ++i)
	{
		if (Guasti[i] && Progresso[i] < 1.f) { Guasti[i]->PointLightComponent->SetIntensity(i == Turno() && i == Passo ? 2.5f : 0.f); }
	}

	// Una cosa per volta, ognuna con i suoi suggerimenti.
	static const TCHAR* const Cose[][2] = {
		{ TEXT("Leggi il foglio sul bancone"), TEXT("Il bancone è contro il muro, sotto la luce calda.|Avvicinati al foglio bianco e tieni premuto E.") },
		{ TEXT("Abbassa il ponte"), TEXT("I comandi stanno su una delle due colonne blu.|Guarda l'auto dal muso: è la colonna a sinistra. Tieni premuto E sulla leva finché le ruote toccano terra.") },
		{ TEXT("Apri il cofano"), TEXT("Ora l'auto è a terra: vai davanti al muso.|Mettiti al centro del muso, vicino, e tieni premuto E.") },
		{ TEXT("Controlla la candela"), TEXT("Nel motore si è accesa una spia rossa.|Sporgiti sul motore e tieni premuto E sulla spia rossa.") },
		{ TEXT("Controlla la bobina"), TEXT("La spia rossa si è spostata di un palmo.|Resta davanti al motore e tieni premuto E sulla spia nuova.") },
		{ TEXT("Tocca il segno giallo"), TEXT("È sul motore, vicino alla bobina.|Torna davanti al cofano aperto e tieni premuto E sul tratto di vernice gialla.") },
		{ TEXT(""), TEXT("") },
		{ TEXT("Segui i tre colpi"), TEXT("Fermati e ascolta: a ogni colpo una luce trema dove nasce il suono.|Il suono si sposta: prima dietro l'auto, poi in fondo all'officina, poi di nuovo sul motore.") } };
	const int32 Ora = bCerca ? Fatto + 1 : Passo;
	if (Ora != PassoDetto && (!StaRecitando() || Ora == Fatto)) { PassoDetto = Ora; Adesso(Cose[Ora][0], Cose[Ora][1]); }
}

void AOfficinaGameMode::AggiornaVetrina(const ACilindroController& Regia, float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const bool bPrima = TempoVetrina <= 0.f;
	const float Prima = TempoVetrina;
	TempoVetrina += Delta;
	if (bPrima)
	{
		Lui->SetActorHiddenInGame(true);
		if (S) { SuonoPioggia = S->Ciclo(TEXT("ciclo_pioggia"), 0.f); }
	}
	if (SuonoPioggia) { SuonoPioggia->SetVolumeMultiplier(0.20f * FMath::Min(1.f, TempoVetrina)); }

	const EAzione Quale = Regia.Pagina == EPagina::Capitoli ? EAzione::Capitoli : Regia.Pagina == EPagina::Impostazioni ? EAzione::Impostazioni : Regia.Voci.IsValidIndex(Regia.Scelta) ? Regia.Voci[Regia.Scelta].Azione : EAzione::Nuova;
	FVector Dove(-462.f, -232.f, 118.f), Mira(-78.f, -112.f, 172.f); // l'auto sul ponte, vista dal muso
	float Campo = 76.f, Fuoco = 330.f, Aperto = 0.f;
	switch (Quale)
	{
	case EAzione::Nuova: Dove = FVector(-470.f, -262.f, 92.f); Mira = FVector(-90.f, -140.f, 176.f); Campo = 72.f; break;
	case EAzione::Capitoli: Dove = FVector(-352.f, 74.f, 292.f); Mira = FVector(-148.f, -62.f, 196.f); Campo = 58.f; Fuoco = 236.f; Aperto = 1.f; break;
	case EAzione::Impostazioni: Dove = FVector(-292.f, 318.f, 158.f); Mira = FVector(-326.f, 452.f, 88.f); Campo = 62.f; Fuoco = 150.f; break;
	case EAzione::Esci: Dove = FVector(-318.f, -222.f, 152.f); Mira = FVector(-548.f, -112.f, 138.f); Campo = 66.f; Fuoco = 250.f; break;
	default: break;
	}
	// Si parte: la ripresa scatta verso il motore.
	const float Parte = Regia.Partenza();
	if (Parte > 0.f) { const float K = Parte * Parte * 0.55f; Dove = FMath::Lerp(Dove, Mira, K); Campo -= 14.f * K; }
	if (bPrima) { VetrinaDove = Dove - FVector(70.f, 60.f, -46.f); VetrinaMira = Mira; }
	Molla(VetrinaDove, VetrinaVia, Dove, Delta, Parte > 0.f ? 0.35f : 1.05f);
	Molla(VetrinaMira, VetrinaGira, Mira, Delta, Parte > 0.f ? 0.35f : 0.9f);
	VetrinaCampo = FMath::FInterpTo(VetrinaCampo, Campo, Delta, 2.2f);
	VetrinaFuoco = FMath::FInterpTo(VetrinaFuoco, Fuoco, Delta, 2.6f);
	const float T = TempoVetrina;
	const FVector Culla(7.f * FMath::Sin(T * 0.21f), 9.f * FMath::Sin(T * 0.17f + 1.f), 4.f * FMath::Sin(T * 0.29f + 2.f));
	Lui->Regia(VetrinaDove + Culla, (VetrinaMira - VetrinaDove - Culla).Rotation() + FRotator(0.f, 0.f, 1.2f * FMath::Sin(T * 0.13f)), VetrinaCampo, VetrinaFuoco);

	// Il cofano si alza quando si guardano i capitoli, e resta su.
	VetrinaCofano = FMath::Max(VetrinaCofano, Aperto);
	AggiornaAuto(Delta);

	// Il temporale: due lampi vicini, poi il tuono.
	Fulmine = FMath::Max(0.f, Fulmine - Delta * 3.2f);
	if (T >= ProssimoLampo) { Fulmine = 1.f; }
	if (Prima < ProssimoLampo + 0.16f && T >= ProssimoLampo + 0.16f) { Fulmine = 0.75f; }
	if (T >= ProssimoLampo && Prima < ProssimoLampo && S) { S->Suona(TEXT("tuono"), FVector(700.f, -200.f, 400.f), 1.f, 0.12f); }
	if (T > ProssimoLampo + 0.4f) { ProssimoLampo = T + FMath::FRandRange(8.f, 17.f); }
	// Tre colpi dal motore, a motore spento: i neon calano e la lancetta salta.
	Battito = FMath::Max(0.f, Battito - Delta * 3.4f);
	for (const float Quando : { 0.f, 0.45f, 0.9f })
	{
		if (Prima < ProssimiColpi + Quando && T >= ProssimiColpi + Quando) { Battito = 1.f; if (S) { S->Suona(TEXT("toc"), Fonti[2], 0.9f, 0.02f); } }
	}
	if (T > ProssimiColpi + 1.2f) { ProssimiColpi = T + FMath::FRandRange(11.f, 19.f); }
	const float Trema = FMath::PerlinNoise1D(T * 0.6f) > 0.42f ? 0.75f + 0.25f * FMath::Sin(T * 90.f) : 1.f; // un tubo stanco
	Neon((1.f - 0.5f * Battito) * Trema);
	LuceTemporale->PointLightComponent->SetIntensity(95.f * Fulmine);
	LuceBussola->PointLightComponent->SetIntensity(2.f + 16.f * Fulmine);
	LuceColpi->SetActorLocation(Fonti[2] + FVector(20.f, 0.f, 95.f));
	LuceColpi->PointLightComponent->SetIntensity(12.f * Battito);
}
