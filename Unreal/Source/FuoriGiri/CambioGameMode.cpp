#include "CambioGameMode.h"

#include "Components/PointLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float InMarcia = 9.f;   // secondi con la marcia dentro
	constexpr float InFolle = 2.4f;   // il respiro tra una marcia e l'altra
	struct FGiostra { FVector Dove; float Passo; int32 Bracci; };
	const FGiostra Giostre[] = {
		{ FVector(795.f, 0.f, 0.f), 24.f, 1 }, { FVector(1665.f, -230.f, 0.f), -28.f, 1 },
		{ FVector(2935.f, -130.f, 0.f), 30.f, 1 }, { FVector(3805.f, 100.f, 0.f), -32.f, 1 }, { FVector(5075.f, 50.f, 0.f), 38.f, 2 } };
	const FVector Isole[] = { FVector(160.f, 0.f, 0.f), FVector(2300.f, -230.f, 0.f), FVector(4440.f, 100.f, 0.f), FVector(5710.f, 0.f, 0.f) };
	const FVector Uscita(5866.f, 140.f, 107.f);
	const FLinearColor Calda(1.f, 0.74f, 0.44f);
	const FLinearColor Fredda(0.55f, 0.72f, 1.f);
}

void ACambioGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(110.f, 0.f, 100.f)));
}

void ACambioGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_motore"), 0.4f); S->Ciclo(TEXT("ciclo_olio"), 0.25f); }
	Adesso(TEXT("Raggiungi la prima isola"), TEXT("Gli ingranaggi girano come giostre, e a ogni marcia si invertono.|Tra una marcia e l'altra tutto si ferma: è il momento di saltare. Il braccio rosso si salta."));
	Consiglia(TEXT("Tra una marcia e l'altra tutto si ferma. Poi gira al contrario"), 10.f);
	Recita({ { 1.8f, TEXT("ELIA: Siamo partiti. Lo sento sotto i piedi.") }, { 1.4f, TEXT("VERA: Gli ingranaggi non guardano chi hanno sopra. Vai con loro.") } });
}

void ACambioGameMode::Costruisci()
{
	for (int32 k = 0; k < 8; ++k)
	{
		const float X = 400.f + 800.f * k - 400.f;
		Schiera(TEXT("cambio_parete"), FTransform(FVector(X, -1000.f, 0.f)));
		Schiera(TEXT("cambio_parete"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 1000.f, 0.f)));
		Schiera(TEXT("cambio_olio"), FTransform(FVector(X, 0.f, -640.f)));
		if (k != 3) { Schiera(TEXT("cambio_coperchio"), FTransform(FVector(X, 0.f, 1500.f))); } // sopra la prima isola c'e la cuffia della leva
	}
	for (const float Y : { -800.f, 0.f, 800.f })
	{
		Schiera(TEXT("cambio_parete"), FTransform(FRotator(0.f, -90.f, 0.f), FVector(-20.f, Y, 0.f)));
		Schiera(TEXT("cambio_parete"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(5890.f, Y, 0.f)));
	}
	Solido(FVector(-40.f, 0.f, 500.f), FVector(60.f, 2200.f, 1400.f));
	Solido(FVector(5900.f, 0.f, 500.f), FVector(60.f, 2200.f, 1400.f));
	for (const float Y : { -1000.f, 1000.f }) { Solido(FVector(2900.f, Y, 300.f), FVector(6200.f, 60.f, 2400.f)); }

	for (int32 k = 0; k < UE_ARRAY_COUNT(Isole); ++k)
	{
		Pezzo(TEXT("cambio_isola"), Isole[k]);
		Solido(Isole[k] - FVector(0.f, 0.f, 24.f), FVector(320.f, 440.f, 52.f));
		Chiarore(Isole[k] + FVector(0.f, 0.f, 430.f), Calda, 34.f, 1150.f);
	}
	for (int32 k = 0; k < UE_ARRAY_COUNT(Giostre); ++k)
	{
		const FGiostra& G = Giostre[k];
		Vestite.Add(Pezzo(*FString::Printf(TEXT("cambio_giostra_%d"), k % 3), G.Dove));
		Pezzo(TEXT("cambio_albero"), G.Dove);
		AStaticMeshActor* P = Solido(G.Dove - FVector(0.f, 0.f, 55.f), FVector(812.f, 812.f, 110.f), 0.f, Tondo);
		if (P) { P->SetMobility(EComponentMobility::Movable); }
		Piani.Add(P);
		Solido(G.Dove + FVector(0.f, 0.f, 600.f), FVector(140.f, 140.f, 1200.f), 0.f, Tondo);
		for (int32 i = 0; i < G.Bracci; ++i) { Bracci.Add(Pezzo(TEXT("cambio_braccio"), G.Dove)); }
		Faro(G.Dove + FVector(-250.f, k % 2 ? 700.f : -700.f, 900.f), G.Dove, k % 2 ? Fredda : Calda, 2400.f, 40.f, 1900.f, 1.f);
	}
	Leva = Pezzo(TEXT("cambio_leva"), Piede);
	Pezzo(TEXT("cambio_forcella"), FVector(2360.f, -385.f, 0.f));
	Solido(FVector(2360.f, -385.f, 120.f), FVector(80.f, 120.f, 240.f));
	Punto(FVector(2268.f, -385.f, 122.f), -FVector::ForwardVector, 2.8f, TEXT("stringi la forcella"), true);
	Scheggia = Pezzo(TEXT("cambio_scheggia"), FVector(4350.f, -70.f, -30.f), 18.f);
	Punto(FVector(4370.f, -22.f, 105.f), FVector::RightVector, 3.f, TEXT("strappa la scheggia"), true);
	Pezzo(TEXT("cambio_forcella"), FVector(5800.f, -165.f, 0.f));
	Solido(FVector(5800.f, -165.f, 120.f), FVector(80.f, 120.f, 240.f));
	Punto(FVector(5705.f, -165.f, 124.f), -FVector::ForwardVector, 3.f, TEXT("metti in folle"), true);
	Aria(EAria::Gocce, 1.0f);
	Aria(EAria::Vapore, 0.7f);
	Compito(0, TEXT("Stringi la forcella"), TEXT("È sulla prima isola ferma, a sinistra.|Attraversa le prime due giostre, sali sull'isola e tieni premuto E davanti alla luce rossa."));
	Compito(1, TEXT("Strappa la scheggia dall'ingranaggio"), TEXT("È sulla seconda isola, dopo altre due giostre.|La leva scende dove eri: via da lì. Sulla seconda isola guarda a sinistra: tieni premuto E."));
	Compito(2, TEXT("Metti in folle"), TEXT("L'ultima forcella è sull'isola in fondo.|L'ultima giostra ha due bracci e corre di più: aspetta il cambio di marcia, poi attraversala. Davanti alla luce rossa tieni premuto E."));
	Sbarra(0, FVector(2482.f, -190.f, 300.f), FVector(36.f, 640.f, 640.f), TEXT("prima la forcella, qui a sinistra"), true);
	Sbarra(1, FVector(4622.f, 100.f, 300.f), FVector(36.f, 640.f, 640.f), TEXT("prima la scheggia, qui a sinistra"));

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	if (Bruno) { Bruno->bOccupato = true; } // tiene il pomo
	Faro(FVector(2350.f, -300.f, 1650.f), FVector(2350.f, 1700.f, 3000.f), Calda, 16000.f, 40.f, 4200.f, 0.f);
	Chiarore(FVector(2400.f, 0.f, 1750.f), Fredda, 90.f, 1500.f);
	for (const float X : { 1200.f, 3400.f, 5000.f }) { Chiarore(FVector(X, 0.f, -330.f), FLinearColor(1.f, 0.55f, 0.18f), 40.f, 1300.f); } // l'olio, dal basso
}

void ACambioGameMode::AggiornaMarce(float Delta)
{
	const float Prima = TempoMarcia;
	TempoMarcia += Delta;
	const USuoni* S = USuoni::Di(this);
	if (TempoFine >= 0.f) { Gira = FMath::FInterpTo(Gira, 0.f, Delta, 2.f); return; }
	if (Prima < InMarcia && TempoMarcia >= InMarcia)
	{
		if (S) { S->Suona(TEXT("scatto"), Elia()->GetActorLocation() + FVector(200.f, 0.f, 300.f), 1.f, 0.f, 0.5f); }
		Elia()->Scossa(0.35f);
	}
	if (TempoMarcia > InMarcia + InFolle)
	{
		TempoMarcia = 0.f;
		Verso = -Verso;
		if (S) { S->Suona(TEXT("gancio"), Elia()->GetActorLocation() + FVector(200.f, 0.f, 300.f), 1.f, 0.f, 0.55f); }
		Elia()->Scossa(0.5f);
		for (const FGiostra& G : Giostre) { Effetti->Scintille(G.Dove + FVector(430.f, 0.f, 0.f), FVector::UpVector, 6); }
	}
	Gira = FMath::FInterpTo(Gira, TempoMarcia < InMarcia ? Verso : 0.f, Delta, TempoMarcia < InMarcia ? 1.6f : 3.2f);
}

void ACambioGameMode::AggiornaGiostre(float Delta)
{
	Angolo += Gira * Delta;
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Piedi = Qui.Z - 92.f;
	int32 b = 0;
	for (int32 k = 0; k < UE_ARRAY_COUNT(Giostre); ++k)
	{
		const FGiostra& G = Giostre[k];
		const FRotator Ora(0.f, G.Passo * Angolo, 0.f);
		if (Vestite[k]) { Vestite[k]->SetActorRotation(Ora); }
		if (Piani[k]) { Piani[k]->SetActorRotation(Ora); }
		for (int32 i = 0; i < G.Bracci; ++i, ++b)
		{
			const float A = -1.9f * G.Passo * Angolo + 180.f * i + 70.f * k;
			if (!Bracci[b]) { continue; }
			Bracci[b]->SetActorRotation(FRotator(0.f, A, 0.f));
			const FVector Asse = FRotator(0.f, A, 0.f).Vector(), Da = Qui - G.Dove;
			const float Lungo = FVector::DotProduct(Da, Asse), Largo = (Da - Asse * Lungo).Size2D();
			if (FMath::Abs(Gira) > 0.2f && !Lui->InTrasporto() && Piedi > -40.f && Piedi < 50.f && Lungo > 90.f && Lungo < 415.f && Largo < 42.f)
			{
				Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(0.f, 0.f, 380.f), G.Dove + FVector(0.f, 0.f, 60.f), 1.5f, TEXT("gancio"));
				if (++Colpi == 2) { Consiglia(TEXT("Il braccio rosso si salta"), 5.f); }
			}
		}
	}
	for (const FVector& I : Isole) { if (FMath::Abs(Qui.X - I.X) < 165.f && FMath::Abs(Qui.Y - I.Y) < 225.f && Piedi > -10.f && Piedi < 20.f) { Sicuro = I + FVector(-90.f, 60.f, 100.f); } }
	if (Qui.Z < -330.f && !Lui->InTrasporto()) { Riporta(Sicuro, FVector(Sicuro.X, Sicuro.Y, 520.f), Sicuro + FVector(600.f, 0.f, 0.f), 1.8f, TEXT("tuffo")); }
}

// La mano di Bruno muove la leva; quando qualcosa gratta, la scuote, e il piede della leva spazza la prima isola.
void ACambioGameMode::AggiornaLeva(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	FVector Voluto(2300.f + 70.f * Verso, -230.f, 360.f);
	float Fretta = 5.f;
	if (TempoMarcia > InMarcia && TempoFine < 0.f) { Voluto.X = 2300.f; }
	if (TempoFine >= 0.f) { Voluto = FVector(2300.f, -230.f, 420.f + 4.f * FMath::Sin(9.f * Ora)); }
	if (TempoCerca >= 0.f)
	{
		const float Prima = TempoCerca;
		TempoCerca += Delta;
		const float P = TempoCerca - 1.6f; // si abbassa piano: c'e il tempo di andarsene
		Voluto = FVector(2300.f + (P > 0.f ? 110.f * FMath::Sin(2.6f * P) : 0.f), -230.f + (P > 0.f ? 150.f * FMath::Sin(4.1f * P) : 0.f), 95.f);
		Fretta = P > 0.f ? 8.f : 2.2f;
		if (Prima < 1.6f && P >= 0.f) { if (S) { S->Suona(TEXT("atterra"), Piede, 1.f, 0.f, 0.5f); } Elia()->Scossa(0.5f); }
		const FVector Qui = Elia()->GetActorLocation();
		if (P > 0.f && !Elia()->InTrasporto() && FVector::Dist2D(Qui, Piede) < 95.f && Qui.Z < 330.f)
		{
			Riporta(FVector(1950.f, -230.f, 100.f), FVector(2100.f, -100.f, 480.f), Piede, 1.4f, TEXT("schiacciato"));
		}
		if (TempoCerca > 7.f) { TempoCerca = -1.f; }
	}
	Piede = FMath::VInterpTo(Piede, Voluto, Delta, Fretta);
	const FVector Perno(2300.f, -230.f, 1500.f);
	const FVector Pomo = Perno + (Perno - Piede).GetSafeNormal() * 420.f;
	if (Leva) { Leva->SetActorLocationAndRotation(Piede, FRotationMatrix::MakeFromZX(Perno - Piede, FVector::ForwardVector).Rotator()); }
	if (Bruno)
	{
		// Dalla cuffia si vede lui, che guida: guarda la strada, e ogni tanto giu.
		Bruno->Viso = FVector(2350.f, 1750.f, 3050.f + 8.f * FMath::Sin(1.2f * Ora));
		Bruno->Verso = FRotator(-35.f, -90.f, 0.f); // sta oltre la parete: nella scatola entra solo lo sguardo
		Bruno->Osserva(TempoCerca >= 0.f || FMath::Fmod(Ora, 11.f) > 8.f ? Elia()->Occhi() : FVector(-3000.f, -1500.f, 2300.f), TempoCerca >= 0.f);
		Bruno->Allunga(Pomo, FVector(0.f, -0.5f, -0.85f), 1.f);
		Bruno->Stringi(0.85f);
	}
}

void ACambioGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		TempoCerca = 0.f;
		Recita({ { 0.3f, TEXT("BRUNO (davanti): Gratta.") }, { 2.6f, TEXT("SARA: Bruno, ti ricordi quando Elia ha smesso di riparare i motori?") }, { 1.f, TEXT("BRUNO: Tre anni fa. Da un giorno all'altro.") } });
		Consiglia(TEXT("La leva scende: via da qui"), 4.f);
	}
	else if (Quale == 1)
	{
		if (Scheggia) { Scheggia->SetActorHiddenInGame(true); }
		Effetti->Scintille(FVector(4350.f, -70.f, 60.f), FVector::UpVector, 24);
		Recita({ { 0.8f, TEXT("VERA: Mi chiedevo se si ricordasse almeno il colore della macchina.") }, { 1.2f, TEXT("ELIA: Scura. Con un graffio sulla portiera.") } });
	}
	if (Riparati >= 3)
	{
		// Folle. Per un momento non gira piu niente.
		TempoFine = 0.f;
		TempoCerca = -1.f;
		Obiettivo.Empty();
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("svita"), Isole[3], 0.8f, 0.f, 0.6f); }
		Recita({ { 3.4f, TEXT("SARA: Tre anni fa, Bruno. Come la fattura.") }, { 1.6f, TEXT("BRUNO: Frena, che c'è la curva.") } });
	}
}

void ACambioGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	TempoFine += Delta;
	if (TempoFine > 7.5f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_gomma"), Uscita, 0.f);
		Chiarore(Uscita + FVector(-170.f, 0.f, 70.f), FLinearColor(1.f, 0.5f, 0.2f), 16.f, 560.f);
		Adesso(TEXT("Segui il semiasse, verso la ruota"), TEXT("Tutto è fermo. Nella parete dell'ultima isola c'è una cuffia di gomma aperta.|Accostati al bordo, a destra della forcella, e tieni premuto E."));
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/d2_freni"));
	}
}

void ACambioGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Vestite.Num() < UE_ARRAY_COUNT(Giostre) || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaMarce(DeltaSeconds);
	AggiornaGiostre(DeltaSeconds);
	AggiornaLeva(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
