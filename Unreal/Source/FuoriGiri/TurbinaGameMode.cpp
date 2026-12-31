#include "TurbinaGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Asse = Turbina::AltezzaAsse;
	constexpr float Raggio = 560.f;
	// Lungo X: collettore, girante calda, corpo centrale, girante fredda, lato gelato.
	constexpr int32 QuanteCalde = 7;       // piastre da quattro metri
	constexpr float FineCaldo = 2800.f;
	constexpr float PostoCalda = 2950.f;   // la corona e lunga tre metri
	constexpr float InizioCentro = 3100.f;
	constexpr float FineCentro = 4300.f;
	constexpr float PostoFredda = 4450.f;
	constexpr float InizioFreddo = 4600.f;
	constexpr float FineFreddo = 6600.f;
	const float Scudi[] = { 1050.f, 1850.f, 2650.f };
	constexpr float PostoSonda = 1400.f;   // sopra la piastra 3, dove il tubo ha il foro
	const FVector Scarico(3700.f, 392.f, 107.f);

	const FLinearColor Fuoco(1.f, 0.42f, 0.13f);
	const FLinearColor Ambra(1.f, 0.62f, 0.30f);
	const FLinearColor Gelo(0.50f, 0.74f, 1.f);
}

void ATurbinaGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(230.f, 0.f, 100.f)));
}

void ATurbinaGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.35f);
		SuonoMotore = S->Ciclo(TEXT("ciclo_motore"), 0.12f);
		SuonoAria = S->Ciclo(TEXT("ciclo_aria"), 0.2f);
	}
	Adesso(TEXT("Raggiungi la girante"), TEXT("Le piastre del pavimento si arroventano a turno: guarda il colore.|Aspetta sugli scudi grigi, che restano freddi, e passa quando la piastra si spegne."));
	Recita({ { 2.4f, TEXT("ELIA: Lo scarico. Qui il ferro diventa rosso.") }, { 1.2f, TEXT("ELIA: Quando il pavimento si accende, su, sugli scudi.") } });
}

void ATurbinaGameMode::Costruisci()
{
	// Lato caldo: si arriva dalla valvola di scarico.
	Pezzo(TEXT("turbina_valvola"), FVector(-30.f, 0.f, Asse));
	Pezzo(TEXT("varco_acciaio"), FVector(20.f, 0.f, 107.f), 180.f);
	Solido(FVector(-20.f, 0.f, 500.f), FVector(80.f, 1300.f, 1200.f));
	for (int32 i = 0; i < QuanteCalde; ++i)
	{
		const float X = 200.f + 400.f * i;
		Schiera(i == 3 ? TEXT("turbina_tubo_foro") : TEXT("turbina_tubo"), FTransform(FVector(X, 0.f, Asse)));
		Piastre.Add(Pezzo(TEXT("turbina_piastra"), FVector(X, 0.f, 0.f)));
		APointLight* L = Chiarore(FVector(X, 0.f, 130.f), Fuoco, 0.f, 900.f);
		Bagliori.Add(L);
	}
	Solido(FVector(FineCaldo / 2.f, 0.f, -25.f), FVector(FineCaldo + 60.f, 760.f, 50.f));
	for (const float X : Scudi)
	{
		Pezzo(TEXT("turbina_scudo"), FVector(X, 0.f, 0.f));
		Solido(FVector(X, 0.f, 46.f), FVector(232.f, 292.f, 32.f));
	}
	Pezzo(TEXT("turbina_fascetta"), FVector(2600.f, 0.f, Asse));
	Sonda = Pezzo(TEXT("turbina_sonda"), FVector(PostoSonda, 0.f, Asse + Raggio));

	// Le due corone, con la gola in cui passa chi attraversa, e le giranti.
	for (const bool bFredda : { false, true })
	{
		const float X = bFredda ? PostoFredda : PostoCalda;
		Pezzo(bFredda ? TEXT("turbina_corona_fredda") : TEXT("turbina_corona_calda"), FVector(X, 0.f, Asse));
		Solido(FVector(X, 0.f, -25.f), FVector(320.f, 400.f, 50.f));
		for (const float Lato : { -1.f, 1.f }) { Solido(FVector(X, Lato * 360.f, 300.f), FVector(300.f, 400.f, 600.f)); }
		// Il bordo della corona, tondo, copre gli angoli del tubo.
		for (const float Lato : { -1.f, 1.f }) { for (const float Capo : { -1.f, 1.f }) { Solido(FVector(X + Capo * 152.f, Lato * 330.f, 200.f), FVector(12.f, 260.f, 400.f)); } }
	}
	Calda = Pezzo(TEXT("turbina_girante"), FVector(PostoCalda, 0.f, Asse));
	Fredda = Pezzo(TEXT("turbina_compressore"), FVector(PostoFredda, 0.f, Asse));

	// Il corpo centrale: grata, albero sopra la testa, due cuscinetti con le gambe a terra.
	for (float X = InizioCentro + 200.f; X < FineCentro; X += 400.f)
	{
		Schiera(TEXT("turbina_centro"), FTransform(FVector(X, 0.f, Asse)));
		Schiera(TEXT("turbina_grata"), FTransform(FVector(X, 0.f, 0.f)));
		Alberi.Add(Pezzo(TEXT("turbina_albero"), FVector(X, 0.f, Asse)));
	}
	Solido(FVector((InizioCentro + FineCentro) / 2.f, 0.f, -25.f), FVector(FineCentro - InizioCentro + 20.f, 760.f, 50.f));
	for (const float X : { 3330.f, 4070.f })
	{
		Pezzo(TEXT("turbina_cuscinetto"), FVector(X, 0.f, Asse));
		for (const float Lato : { -1.f, 1.f }) { Solido(FVector(X, Lato * 212.f, 150.f), FVector(120.f, 100.f, 300.f)); }
	}
	Pezzo(TEXT("varco_acciaio"), FVector(Scarico.X, Scarico.Y, Scarico.Z), 90.f);
	Croste = Pezzo(TEXT("turbina_morchia"), FVector(Scarico.X, Scarico.Y - 20.f, Scarico.Z), 90.f);

	// Lato freddo.
	for (float X = InizioFreddo + 200.f; X < FineFreddo; X += 400.f)
	{
		Schiera(TEXT("turbina_tubo_freddo"), FTransform(FVector(X, 0.f, Asse)));
		Schiera(TEXT("turbina_lastra"), FTransform(FVector(X, 0.f, 0.f)));
	}
	Solido(FVector((InizioFreddo + FineFreddo) / 2.f, 0.f, -28.f), FVector(FineFreddo - InizioFreddo + 20.f, 780.f, 50.f));
	Pezzo(TEXT("turbina_presa"), FVector(FineFreddo + 20.f, 0.f, Asse));
	Solido(FVector(FineFreddo + 60.f, 0.f, 500.f), FVector(80.f, 1300.f, 1200.f));
	FRandomStream Sorte(12);
	for (int32 i = 0; i < 16; ++i)
	{
		FGhiacciolo G;
		const float Y = Sorte.FRandRange(-260.f, 260.f);
		G.Appeso = FVector(InizioFreddo + 200.f + 115.f * i, Y, Asse + FMath::Sqrt(FMath::Square(Raggio - 8.f) - Y * Y));
		G.Chi = Pezzo(i % 2 ? TEXT("turbina_ghiacciolo_1") : TEXT("turbina_ghiacciolo_0"), G.Appeso, Sorte.FRandRange(0.f, 360.f));
		G.Lungo = i % 2 ? 300.f : 230.f;
		Vivi.Add(G.Chi);
		Ghiaccioli.Add(G);
	}
	// Le pareti: chi cammina non sale lungo il tubo.
	for (const float Lato : { -1.f, 1.f }) { Solido(FVector(FineFreddo / 2.f, Lato * 410.f, 400.f), FVector(FineFreddo + 200.f, 60.f, 900.f)); }

	Punto(FVector(2600.f, -372.f, 150.f), FVector::RightVector, 2.2f, TEXT("stringi la fascetta"), true);
	Punto(FVector(FineFreddo - 260.f, 372.f, 130.f), -FVector::RightVector, 3.f, TEXT("sblocca il dado gelato"), true);
	Punto(FVector(Scarico.X, Scarico.Y - 50.f, Scarico.Z), -FVector::RightVector, 2.6f, TEXT("strappa l'olio cotto"), true);
	Compito(Fascetta, TEXT("Stringi la fascetta che sfiata"), TEXT("È in fondo al tubo rovente, prima delle pale, a sinistra.|Fermati sull'ultimo scudo, poi accostati alla parete di sinistra e tieni premuto E."));
	Compito(Dado, TEXT("Sblocca il dado gelato"), TEXT("È in fondo al tubo di ghiaccio, sulla parete di destra.|I ghiaccioli tremano prima di cadere: spostati, poi raggiungi il dado e tieni premuto E."));
	Compito(Morchia, TEXT("Torna al centro e libera lo scarico"), TEXT("Lo scarico è sotto l'albero, tra le due girandole di pale: una crosta nera sulla parete.|Bruno dà gas a tratti: ripassa tra le pale quando rallentano. Davanti alla crosta tieni premuto E."));
	Sbarra(Fascetta, FVector(2775.f, 0.f, 330.f), FVector(50.f, 740.f, 660.f), TEXT("la fascetta sfiata: prima stringila"));
	Pezzo(TEXT("guasto_fascetta"), Punti[Fascetta], -90.f);
	Pezzo(TEXT("guasto_gelato"), Punti[Dado], 90.f);
	Aria(EAria::Braci, 1.2f);
	Aria(EAria::Vapore, 0.6f);

	// Luce: rossa dal basso nel collettore (la accendono le piastre), ambra al centro, azzurra dalla presa d'aria.
	Luce(FVector(500.f, 0.f, 800.f), Ambra, 9.f);
	Chiarore(FVector(2300.f, 0.f, 780.f), Fuoco, 12.f, 1500.f);
	Luce(FVector(3700.f, -260.f, 780.f), Ambra, 26.f);
	Chiarore(FVector(3700.f, 250.f, 300.f), Ambra, 5.f, 700.f);
	Faro(FVector(FineFreddo + 500.f, 60.f, 760.f), FVector(4900.f, 0.f, 100.f), Gelo, 900.f, 44.f, 4500.f, 1.5f);
	Chiarore(FVector(5500.f, 0.f, 620.f), Gelo, 14.f, 1600.f);
}

void ATurbinaGameMode::Riparato(int32 Quale)
{
	if (Quale == Fascetta)
	{
		Recita({ { 0.5f, TEXT("ELIA: Non sfiata più. E adesso le pale.") } });
		Adesso(TEXT("Passa tra le pale fino al lato freddo"), TEXT("Tra una pala e l'altra c'è lo spazio per una persona.|Accostati, conta il giro, e quando la pala è passata attraversa di corsa. Poi c'è una seconda girante, più avanti."));
	}
	else if (Quale == Dado)
	{
		Recita({ { 0.5f, TEXT("ELIA: Dado gelato. Un quarto di giro, e cede.") }, { 0.8f, TEXT("BRUNO: Dagli un po' di gas, che si scalda.") } });
		Fase = EFase::Calma;
		TempoFase = 3.f;
	}
	else
	{
		bRicordo = true;
		Obiettivo.Empty();
		if (Croste) { Croste->SetActorHiddenInGame(true); }
		Recita({ { 2.f, TEXT("VERA: Quando è freddo, batte. Poi si scalda, e smette.") }, { 1.4f, TEXT("ELIA: Le dissi che era normale.") } });
	}
}

void ATurbinaGameMode::Respinto(const FVector& Dove, const TCHAR* Suono)
{
	AEliaCharacter* Lui = Elia();
	Lui->Batti();
	Riporta(Dove, (Lui->GetActorLocation() + Dove) / 2.f + FVector(0.f, 0.f, 190.f), Lui->GetActorLocation() + FVector(0.f, 0.f, 40.f), 1.3f, Suono);
}

void ATurbinaGameMode::AggiornaGiranti(float Delta)
{
	using namespace Turbina;
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const bool bGas = Riparati > Dado && !bRicordo;
	if (bGas)
	{
		TempoFase += Delta;
		const float Dura = Fase == EFase::Calma ? DurataCalma : Fase == EFase::Avviso ? DurataAvviso : DurataGas;
		if (TempoFase >= Dura)
		{
			TempoFase = 0.f;
			Fase = Fase == EFase::Calma ? EFase::Avviso : Fase == EFase::Avviso ? EFase::Gas : EFase::Calma;
			if (Fase == EFase::Avviso && S) { S->Suona(TEXT("avviamento"), Lui->GetActorLocation() + FVector(-300.f, 0.f, 300.f), 0.8f, 0.f, 0.9f); }
		}
	}
	const float Voluto = bRicordo ? 0.f : bGas && Fase == EFase::Gas ? GiroGas : Preso >= 3 ? 0.55f * GiroCalma : GiroCalma; // chi e gia stato preso tre volte ha piu tempo
	Giro = FMath::FInterpConstantTo(Giro, Voluto, Delta, bRicordo ? 0.25f : 1.8f);
	Angolo = FMath::Fmod(Angolo + Giro * Delta, 2.f * Pi);
	const FQuat Q(FVector::XAxisVector, Angolo);
	if (Calda) { Calda->SetActorRotation(Q); Scalda(Calda, 0.24f + 0.28f * FMath::Clamp(Giro / GiroGas, 0.f, 1.f)); }
	if (Fredda) { Fredda->SetActorRotation(Q); }
	for (AStaticMeshActor* A : Alberi) { if (A) { A->SetActorRotation(Q); } }

	const FVector Qui = Lui->GetActorLocation();
	const float Vicino = FMath::Min(FMath::Abs(Qui.X - PostoCalda), FMath::Abs(Qui.X - PostoFredda));
	const float Forza = FMath::Clamp(1.f - Vicino / 1600.f, 0.f, 1.f), Svelto = FMath::Clamp(Giro / GiroGas, 0.f, 1.f);
	if (SuonoAria) { SuonoAria->SetVolumeMultiplier(0.05f + 0.5f * Forza * (0.3f + 0.7f * Svelto)); SuonoAria->SetPitchMultiplier(0.7f + 0.7f * Svelto); }
	if (SuonoMotore) { SuonoMotore->SetVolumeMultiplier(bRicordo ? 0.f : 0.10f + 0.22f * Svelto); SuonoMotore->SetPitchMultiplier(0.6f + 0.5f * Svelto); }
	if (Svelto > 0.5f) { Lui->Scossa(0.10f * Forza + 0.03f); }
	// L'aria corre dal freddo verso la girante e, di qua, spinge chi arriva dal collettore.
	const float Tira = Qui.X > InizioFreddo ? -(90.f + 260.f * Svelto) * FMath::Clamp(1.4f - (Qui.X - InizioFreddo) / 1800.f, 0.2f, 1.f) : Qui.X < FineCaldo ? 60.f + 120.f * Svelto : 0.f;
	Lui->SoffiaVento(FVector(Tira, 0.f, 0.f), FVector(Tira * 0.5f, 0.f, 0.f));

	if (Lui->InTrasporto() || Lui->InRegia()) { return; }
	for (const bool bFredda : { false, true })
	{
		const float Dx = Qui.X - (bFredda ? PostoFredda : PostoCalda);
		bool bPreso = false;
		for (const float Z : { Qui.Z - 70.f, Qui.Z, Qui.Z + 70.f }) { bPreso |= Giro > 0.1f && Colpisce(Angolo, bFredda ? PaleFredde : PaleCalde, Dx, Qui.Y, Z); }
		if (!bPreso) { continue; }
		// La pala lo ributta dalla parte da cui e venuto.
		const bool bDaPrima = Lui->GetVelocity().X > 0.f;
		const float X = (bFredda ? PostoFredda : PostoCalda) + (bDaPrima ? -330.f : 330.f);
		Respinto(FVector(X, 0.f, !bFredda && bDaPrima ? 155.f : 100.f), TEXT("schiacciato"));
		if (++Preso == 1) { Di(TEXT("ELIA: Troppo tardi. Si parte appena è passata la pala."), 2.5f); }
	}
}

void ATurbinaGameMode::AggiornaPiastre(float Delta)
{
	using namespace Turbina;
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const float Prima = TempoPiastre;
	if (!bRicordo) { TempoPiastre += Delta; }
	for (int32 i = 0; i < Piastre.Num(); ++i)
	{
		// Le prime due restano scure: li si arriva, e si guarda come funziona.
		const bool bFerma = i < 2;
		const float C = bRicordo ? 0.f : bFerma ? 0.12f : Calore(TempoPiastre, i);
		Scalda(Piastre[i], C);
		Bagliori[i]->PointLightComponent->SetIntensity(6.f * C * C);
		if (bFerma || bRicordo) { continue; }
		const FVector Centro(200.f + 400.f * i, 0.f, 0.f);
		const float T = Istante(TempoPiastre, i);
		if (T >= Brucia && Istante(Prima, i) < Brucia)
		{
			// La vampata passa: un soffio, scintille, aria che trema.
			if (S && FMath::Abs(Qui.X - Centro.X) < 900.f) { S->Suona(TEXT("scintille"), Centro, 0.35f, 0.15f, 0.6f); }
			for (int32 k = 0; k < 3; ++k) { Effetti->Sbuffo(Centro + FVector(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-300.f, 300.f), 20.f), FVector(240.f, 0.f, 110.f), 60.f, 1.1f, 0.25f); }
			Effetti->Scintille(Centro + FVector(0.f, FMath::FRandRange(-250.f, 250.f), 10.f), FVector(0.5f, 0.f, 1.f), 14);
		}
		if (T >= Brucia + 0.1f && !Lui->InTrasporto() && !Lui->InRegia() && FMath::Abs(Qui.X - Centro.X) < 200.f && Qui.Z < 118.f && Presa < 0.f)
		{
			// Scotta: un salto all'indietro, sull'ultimo scudo.
			float X = 420.f, Z = 100.f;
			for (const float Q : Scudi) { if (Qui.X > Q - 116.f) { X = Q; Z = 155.f; } } // vale anche di fianco allo scudo: la fascetta e a x 2600, l'ultimo scudo a 2650
			Lui->Lampo(0.35f);
			Respinto(FVector(X, 0.f, Z), TEXT("scintille"));
			if (++Vampate == 1) { Di(TEXT("ELIA: Scotta! Devo stare sugli scudi."), 2.f); }
		}
	}
}

// Bruno sente soffiare: svita la sonda e infila due dita per capire da dove. Se trova Elia, lo prende.
void ATurbinaGameMode::AggiornaMano(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation(), Foro(PostoSonda, 0.f, Asse + Raggio);
	if (TempoMano < 0.f)
	{
		if (Qui.X < 800.f || Riparati > 0) { return; }
		TempoMano = 0.f;
		Caccia = FVector(PostoSonda, 0.f, 200.f);
		Di(TEXT("BRUNO: Qui soffia. Aspetta, che tolgo la sonda."), 3.f);
	}
	const float Prima = TempoMano;
	TempoMano += Delta;
	const float T = TempoMano;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	for (const float G : { 2.2f, 2.9f, 3.6f }) { if (Passa(G)) { if (S) { S->Suona(TEXT("chiave_2"), Foro, 1.f, 0.05f, 0.4f); } Lui->Scossa(0.35f); } }
	const float Fuori = FMath::SmoothStep(4.2f, 5.6f, T) * (1.f - FMath::SmoothStep(18.5f, 20.f, T));
	if (Sonda) { Sonda->SetActorLocationAndRotation(Foro + FVector(0.f, 0.f, 60.f * FMath::Clamp((T - 2.f) / 2.2f, 0.f, 1.f) * (T < 18.f ? 1.f : 0.f) + 1400.f * Fuori), FRotator(0.f, -200.f * FMath::Clamp(T - 2.f, 0.f, 2.4f), 0.f)); }
	if (!Bruno && T > 4.f)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		Giorno = Faro(Foro + FVector(80.f, 0.f, 900.f), Foro - FVector(0.f, 0.f, 400.f), FLinearColor(0.82f, 0.90f, 1.f), 0.f, 20.f, 3000.f, 4.f);
	}
	if (!Bruno) { return; }
	Giorno->SpotLightComponent->SetIntensity(320.f * Fuori);

	// Sopra il foro si intravede il viso; la mano scende e tasta, piu lenta di chi corre.
	const float Mano = FMath::SmoothStep(6.2f, 7.6f, T) * (1.f - FMath::SmoothStep(16.5f, 18.f, T));
	Bruno->Viso = Foro + FVector(260.f, 0.f, 1500.f);
	Bruno->Verso = FRotator(-80.f, 180.f, 0.f);
	Bruno->Chino = 8.f;
	Bruno->Osserva(Foro, false);
	// Sugli scudi non arriva: insegue solo chi passa a terra sotto il foro.
	const bool bSotto = Qui.Z < 130.f && FMath::Abs(Qui.X - PostoSonda) < 260.f;
	const FVector Meta = bSotto ? FVector(FMath::Clamp(Qui.X, PostoSonda - 170.f, PostoSonda + 170.f), FMath::Clamp(Qui.Y, -240.f, 240.f), Qui.Z + 60.f)
		: FVector(PostoSonda + 90.f * FMath::Sin(0.9f * T), 170.f * FMath::Cos(0.7f * T), 175.f);
	if (Presa < 0.f) { Caccia = FMath::VInterpConstantTo(Caccia, Meta, Delta, 210.f); }
	Bruno->Allunga(FMath::Lerp(Foro + FVector(0.f, 0.f, 420.f), Caccia, Mano), FVector(0.f, 0.f, -1.f), FMath::Max(Mano, 0.02f));
	Bruno->Stringi(Presa >= 0.f ? 0.8f : 0.25f + 0.25f * FMath::Sin(3.f * T), true);
	Bruno->SetActorHiddenInGame(T < 4.f || T > 20.f);
	if (T > 20.f && Giorno) { Giorno->SpotLightComponent->SetIntensity(0.f); }
	if (Passa(8.f)) { Di(TEXT("BRUNO: C'è una perdita, la sento sulle dita."), 2.5f); }
	if (Passa(16.4f)) { Di(TEXT("BRUNO: Ahia! Scotta, 'sto coso."), 2.f); if (S) { S->Suona(TEXT("scintille"), Caccia, 0.6f, 0.f, 0.7f); } }

	if (Presa < 0.f && Mano > 0.9f && !Lui->InTrasporto() && FVector::Dist(Caccia, Qui + FVector(0.f, 0.f, 60.f)) < 75.f)
	{
		Presa = 0.f;
		if (S) { S->Suona(TEXT("gancio"), Qui, 1.f, 0.05f, 0.6f); }
		Lui->Scossa(0.8f);
	}
	if (Presa >= 0.f)
	{
		// Lo tiene un istante, tra due dita; poi il ferro si accende e lascia andare.
		Presa += Delta;
		Caccia.Z += 130.f * Delta;
		if (!Lui->InTrasporto())
		{
			Lui->Trasporta(FVector(1050.f, 0.f, 155.f), Caccia + FVector(-160.f, 0.f, 240.f), 2.2f, Foro);
			Di(TEXT("BRUNO: Cos'era? Un bullone?"), 2.f);
		}
		if (Presa > 2.4f) { Presa = -1.f; Caccia = FVector(PostoSonda, 0.f, 320.f); }
	}
}

void ATurbinaGameMode::AggiornaGhiaccio(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	UCharacterMovementComponent* Passi = Lui->GetCharacterMovement();
	const bool bSulGhiaccio = Qui.X > InizioFreddo - 20.f;
	Passi->GroundFriction = bSulGhiaccio ? 0.9f : AttritoVero;
	Lui->Tenuta = bSulGhiaccio ? 0.12f : 1.f;
	if (bSulGhiaccio && !bRicordo)
	{
		ProssimoGhiaccio -= Delta * (Giro > 1.5f ? 1.8f : 1.f);
		if (ProssimoGhiaccio <= 0.f)
		{
			// Si stacca quello piu vicino a dove Elia sta andando.
			ProssimoGhiaccio = 1.9f;
			const FVector Meta = Qui + Lui->GetVelocity() * 0.9f;
			FGhiacciolo* Scelto = nullptr;
			for (FGhiacciolo& G : Ghiaccioli) { if (G.Tempo < 0.f && (!Scelto || FVector::Dist2D(G.Appeso, Meta) < FVector::Dist2D(Scelto->Appeso, Meta))) { Scelto = &G; } }
			if (Scelto) { Scelto->Tempo = 0.f; Scelto->bCaduto = false; if (S) { S->Suona(TEXT("ghiaccio"), Scelto->Appeso, 0.9f, 0.1f, 1.2f); } }
		}
	}
	for (FGhiacciolo& G : Ghiaccioli)
	{
		if (G.Tempo < 0.f || !G.Chi) { continue; }
		G.Tempo += Delta;
		const float Cade = G.Tempo - 0.95f; // il tempo di guardare in su e scansarsi
		if (Cade < 0.f)
		{
			G.Chi->SetActorLocation(G.Appeso + FVector(FMath::Sin(G.Tempo * 70.f), FMath::Cos(G.Tempo * 61.f), 0.f) * 2.f);
			if (FMath::FRand() < 9.f * Delta) { Effetti->Sbuffo(G.Appeso - FVector(0.f, 0.f, 30.f), FVector(0.f, 0.f, -120.f), 14.f, 1.f, 0.3f); }
			continue;
		}
		const float Z = G.Appeso.Z - 0.5f * 1600.f * Cade * Cade;
		if (!G.bCaduto && Z - G.Lungo > 0.f)
		{
			G.Chi->SetActorLocation(FVector(G.Appeso.X, G.Appeso.Y, Z));
			if (Z - G.Lungo < Qui.Z + 80.f && Z > Qui.Z && FVector::Dist2D(G.Appeso, Qui) < 62.f && !Lui->InTrasporto())
			{
				Respinto(FVector(FMath::Max(InizioFreddo + 120.f, Qui.X - 420.f), 0.f, 100.f), TEXT("schiacciato"));
			}
		}
		else if (!G.bCaduto)
		{
			G.bCaduto = true;
			G.Chi->SetActorHiddenInGame(true);
			if (S) { S->Suona(TEXT("vetro"), FVector(G.Appeso.X, G.Appeso.Y, 20.f), 0.9f, 0.1f); }
			Lui->Scossa(0.25f * FMath::Clamp(1.f - FVector::Dist2D(G.Appeso, Qui) / 1200.f, 0.f, 1.f));
			for (int32 k = 0; k < 5; ++k) { Effetti->Sbuffo(FVector(G.Appeso.X, G.Appeso.Y, 20.f), FMath::VRand() * 160.f + FVector(0.f, 0.f, 90.f), 34.f, 1.2f, 0.4f); }
		}
		else if (Cade > 5.f)
		{
			// L'aria gelata ne fa crescere un altro.
			G.Chi->SetActorHiddenInGame(false);
			const float Cresce = FMath::Clamp((Cade - 5.f) / 3.f, 0.05f, 1.f);
			G.Chi->SetActorLocation(G.Appeso);
			G.Chi->SetActorScale3D(FVector(Cresce));
			if (Cresce >= 1.f) { G.Tempo = -1.f; }
		}
	}
}

void ATurbinaGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Piastre.Num() || !Lui) { return; }
	const FVector Qui = Lui->GetActorLocation();
	AggiornaGiranti(DeltaSeconds);
	AggiornaPiastre(DeltaSeconds);
	AggiornaMano(DeltaSeconds);
	AggiornaGhiaccio(DeltaSeconds);
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, true);
	SuoniRiparazioni(DeltaSeconds);

	if (!bDettoPale && Riparati > Fascetta && Qui.X > 2350.f) { bDettoPale = true; Recita({ { 0.2f, TEXT("ELIA: Centomila giri al minuto, quando corre. Adesso dorme.") } }); }
	if (!bDettoCentro && Qui.X > InizioCentro + 150.f) { bDettoCentro = true; Recita({ { 0.f, TEXT("ELIA: Un albero solo. Di là il fuoco, di qua il ghiaccio.") } }); }
	if (!bDettoFreddo && Qui.X > InizioFreddo + 150.f) { bDettoFreddo = true; }

	if (bRicordo && Obiettivo.IsEmpty() && !StaRecitando())
	{
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Scarico + FVector(0.f, 200.f, -300.f), 1.f); }
		Lui->Scossa(0.5f);
		Recita({ { 1.2f, TEXT("ELIA: Più giù. Dove finisce l'olio.") } });
		Adesso(TEXT("Scendi per lo scarico dell'olio"), TEXT("Dove hai strappato la crosta adesso c'è un'apertura.|È sotto l'albero, al centro: accostati e tieni premuto E."));
		Varco(Scarico, FVector::RightVector, TEXT("/Game/Mappe/a4_coppa_dell_olio"));
	}
}
