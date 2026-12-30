#include "DistribuzioneGameMode.h"

#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Preavviso = 1.4f, Tiene = 3.0f, Respiro = 1.1f;
	constexpr float Passo = 600.f;      // tra un gradino della cinghia e il seguente
	constexpr float Fondo = -200.f, Cima = 2800.f;
	const FVector Cinghia(4860.f, 100.f, 0.f);
	const FVector Mensole[] = { FVector(200.f, -550.f, 0.f), FVector(1050.f, 550.f, 130.f), FVector(1900.f, -550.f, 260.f), FVector(2750.f, 550.f, 390.f), FVector(4700.f, 550.f, 390.f) };
	const FVector Tetto(4700.f, -330.f, 2000.f);
	const FVector Uscita(4300.f, -330.f, 2107.f);
	const FLinearColor Calda(1.f, 0.74f, 0.44f);
	const FLinearColor Fredda(0.55f, 0.72f, 1.f);

	struct FMossa { FVector Verso; const TCHAR* Voce; };
	// Chi sta dentro cade dalla parte opposta alla curva, avanti in frenata, indietro in accelerata.
	const FMossa Mosse[] = {
		{ FVector(0.f, -1.f, 0.f), TEXT("BRUNO: Curva a destra.") }, { FVector(0.f, 1.f, 0.f), TEXT("BRUNO: Adesso a sinistra.") },
		{ FVector(-1.f, 0.f, 0.f), TEXT("BRUNO: Qui posso spingere.") }, { FVector(1.f, 0.f, 0.f), TEXT("SARA: Rallenta.") } };
}

void ADistribuzioneGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, 12.f, 0.f), FVector(130.f, -550.f, 100.f)));
}

void ADistribuzioneGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_motore"), 0.45f); S->Ciclo(TEXT("ciclo_aria"), 0.15f); }
	Obiettivo = TEXT("Sali fino al tenditore");
	Consiglia(TEXT("Ascolta chi guida: dice dove cadrà il mondo"), 10.f);
	Recita({ { 1.4f, TEXT("SARA: Perché prendi la statale?") }, { 0.8f, TEXT("BRUNO: È la più dritta.") }, { 0.8f, TEXT("ELIA: Non la statale.") } });
}

void ADistribuzioneGameMode::AggiungiCarrello(const FVector& Centro, const FVector& Asse, float Corsa, float Inizio)
{
	const bool bLungo = FMath::Abs(Asse.X) > 0.5f;
	FCarrello C;
	C.Centro = Centro; C.Asse = Asse; C.Corsa = Corsa; C.Ora = Inizio; C.Rapido = 0.f;
	C.Vestito = Pezzo(TEXT("distr_carrello"), Centro + Asse * Inizio, bLungo ? 90.f : 0.f);
	C.Piano = Solido(Centro + Asse * Inizio - FVector(0.f, 0.f, 15.f), FVector(300.f, 300.f, 30.f));
	if (C.Piano) { C.Piano->SetMobility(EComponentMobility::Movable); C.Piano->SetActorLocation(Centro + Asse * Inizio - FVector(0.f, 0.f, 15.f)); }
	Tenuti.Add(C.Vestito);
	Tenuti.Add(C.Piano);
	Pezzo(TEXT("distr_rotaia"), Centro, bLungo ? 90.f : 0.f);
	Carrelli.Add(C);
}

void ADistribuzioneGameMode::Costruisci()
{
	for (int32 k = 0; k < 7; ++k)
	{
		for (int32 z = -1; z < 4; ++z)
		{
			Schiera(TEXT("distr_parete"), FTransform(FVector(400.f + 800.f * k, 1000.f, 800.f * z)));
			Schiera(TEXT("distr_parete"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(400.f + 800.f * k, -1000.f, 800.f * z)));
		}
	}
	for (const float Y : { -600.f, 200.f }) { for (int32 z = -1; z < 4; ++z)
	{
		Schiera(TEXT("distr_parete"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(-10.f, Y, 800.f * z)));
		Schiera(TEXT("distr_parete"), FTransform(FRotator(0.f, -90.f, 0.f), FVector(5400.f, Y, 800.f * z)));
	} }
	for (const float Y : { -1000.f, 1000.f }) { Solido(FVector(2700.f, Y, 1200.f), FVector(5700.f, 60.f, 4200.f)); }
	for (const float X : { -30.f, 5400.f }) { Solido(FVector(X, 0.f, 1200.f), FVector(60.f, 2100.f, 4200.f)); }

	for (const FVector& M : Mensole)
	{
		Pezzo(TEXT("distr_mensola"), M);
		Solido(M - FVector(0.f, 0.f, 17.f), FVector(300.f, 300.f, 34.f));
		Chiarore(M + FVector(0.f, 0.f, 430.f), Calda, 32.f, 1100.f);
	}
	// In cima: due mensole affiancate, e la porta verso il bullone.
	for (const float X : { 0.f, -300.f }) { Pezzo(TEXT("distr_mensola"), Tetto + FVector(X, 0.f, 0.f)); }
	Solido(Tetto + FVector(-150.f, 0.f, -17.f), FVector(600.f, 300.f, 34.f));
	Chiarore(Tetto + FVector(-120.f, 0.f, 420.f), Calda, 46.f, 1300.f);

	AggiungiCarrello(FVector(625.f, 0.f, 0.f), FVector::RightVector, 550.f, 550.f);
	AggiungiCarrello(FVector(1475.f, 0.f, 130.f), FVector::RightVector, 550.f, -550.f);
	AggiungiCarrello(FVector(2325.f, 0.f, 260.f), FVector::RightVector, 550.f, 550.f);
	AggiungiCarrello(FVector(3725.f, 550.f, 390.f), FVector::ForwardVector, 550.f, 550.f);

	Pezzo(TEXT("distr_guida"), FVector(1150.f, 670.f, 130.f));
	Punto(FVector(1105.f, 670.f, 254.f), -FVector::ForwardVector, 2.8f, TEXT("stringi la guida della cinghia"), true);
	Lembo = Pezzo(TEXT("distr_lembo"), FVector(2850.f, 665.f, 390.f));
	Punto(FVector(2805.f, 665.f, 505.f), -FVector::ForwardVector, 3.f, TEXT("strappa il lembo"), true);
	Pezzo(TEXT("distr_tenditore"), Tetto + FVector(75.f, -20.f, 0.f));
	Solido(Tetto + FVector(125.f, -20.f, 120.f), FVector(70.f, 230.f, 240.f));
	Punto(Tetto + FVector(38.f, -20.f, 125.f), -FVector::ForwardVector, 3.6f, TEXT("spingi il tenditore"), true);

	// Le pulegge, piano dell'albero lungo X: ferme contro la parete di fondo e ai lati della cinghia.
	const FVector Assi[] = { FVector(5230.f, 100.f, Cima), FVector(5230.f, 100.f, Fondo), FVector(5230.f, -760.f, 1100.f), FVector(3300.f, -700.f, 1250.f), FVector(1700.f, 650.f, 1150.f) };
	for (int32 k = 0; k < UE_ARRAY_COUNT(Assi); ++k) { Pulegge.Add(Pezzo(k < 2 ? TEXT("distr_puleggia") : TEXT("distr_ruota"), Assi[k])); }
	for (int32 k = 0; k < 8; ++k) { Tratti.Add(Pezzo(TEXT("distr_cinghia"), Cinghia + FVector(12.f, 0.f, 400.f * k))); }
	for (int32 k = 0; k < 5; ++k)
	{
		Gradini.Add(Pezzo(TEXT("distr_gradino"), Cinghia + FVector(0.f, 0.f, Passo * k)));
		AStaticMeshActor* A = Solido(Cinghia + FVector(-120.f, 0.f, Passo * k - 17.f), FVector(240.f, 330.f, 34.f));
		if (A) { A->SetMobility(EComponentMobility::Movable); }
		Appoggi.Add(A);
	}

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	Faro(FVector(2600.f, -300.f, 2100.f), FVector(2600.f, 1750.f, 2700.f), Calda, 16000.f, 40.f, 4200.f, 0.f);
	for (int32 k = 0; k < 5; ++k) { const float X = 700.f + 1000.f * k; Faro(FVector(X, k % 2 ? 750.f : -750.f, 1500.f), FVector(X + 250.f, 0.f, 100.f), k % 2 ? Fredda : Calda, 6500.f, 46.f, 2800.f, 0.7f); }
	Faro(FVector(4300.f, 500.f, 2500.f), FVector(4900.f, 0.f, 1100.f), Fredda, 9000.f, 44.f, 3200.f, 0.6f);
}

// Prima la voce, poi il mondo che cade, poi un attimo in piano.
void ADistribuzioneGameMode::AggiornaGuida(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const float Prima = TempoMossa;
	const bool bFermo = TempoFine >= 0.f;
	if (!bFermo) { TempoMossa += Delta; }
	const FMossa& M = Mosse[Mossa % UE_ARRAY_COUNT(Mosse)];
	if (Prima < 0.f && TempoMossa >= 0.f && !StaRecitando()) { Di(M.Voce, 0.6f); }
	const bool bCade = !bFermo && TempoMossa > Preavviso && TempoMossa < Preavviso + Tiene;
	if (Prima <= Preavviso && bCade)
	{
		if (S) { S->Suona(FMath::Abs(M.Verso.X) > 0.5f ? TEXT("soffio") : TEXT("stridio"), Elia()->GetActorLocation() + M.Verso * 400.f, 0.5f, 0.f, 0.55f); }
		Elia()->Scossa(0.3f);
	}
	if (TempoMossa > Preavviso + Tiene + Respiro) { TempoMossa = 0.f; ++Mossa; if (!StaRecitando()) { Di(Mosse[Mossa % UE_ARRAY_COUNT(Mosse)].Voce, 0.6f); } }
	// Un accenno durante la voce: il corpo lo sente prima.
	const float Quanto = bCade ? 1.f : !bFermo && TempoMossa > 0.5f && TempoMossa <= Preavviso ? 0.12f : 0.f;
	Cade = FMath::VInterpTo(Cade, M.Verso * Quanto, Delta, 3.f);

	APlayerController* Regia = GetWorld()->GetFirstPlayerController();
	const FVector Destra = FRotator(0.f, Regia->GetControlRotation().Yaw, 0.f).RotateVector(FVector::RightVector);
	Rollio = FMath::FInterpTo(Rollio, -7.f * FVector::DotProduct(Cade, Destra), Delta, 4.f);
	FRotator Vista = Regia->GetControlRotation();
	Vista.Roll = Rollio;
	Regia->SetControlRotation(Vista);
}

void ADistribuzioneGameMode::AggiornaCarrelli(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	for (FCarrello& C : Carrelli)
	{
		const float Spinta = FVector::DotProduct(Cade, C.Asse);
		const float Prima = C.Ora;
		C.Rapido = FMath::Abs(Spinta) > 0.3f ? FMath::Clamp(C.Rapido + 900.f * Spinta * Delta, -620.f, 620.f) : FMath::FInterpTo(C.Rapido, 0.f, Delta, 3.f);
		C.Ora = FMath::Clamp(C.Ora + C.Rapido * Delta, -C.Corsa, C.Corsa);
		if (FMath::Abs(C.Ora) >= C.Corsa && FMath::Abs(Prima) < C.Corsa)
		{
			if (S) { S->Suona(TEXT("gancio"), C.Centro + C.Asse * C.Ora, 0.8f, 0.f, 0.7f); }
			Effetti->Scintille(C.Centro + C.Asse * C.Ora - FVector(0.f, 0.f, 70.f), FVector::UpVector, 12);
		}
		if (FMath::Abs(C.Ora) >= C.Corsa) { C.Rapido = 0.f; }
		const FVector P = C.Centro + C.Asse * C.Ora;
		if (C.Vestito) { C.Vestito->SetActorLocation(P); }
		if (C.Piano) { C.Piano->SetActorLocation(P - FVector(0.f, 0.f, 15.f)); }
	}
}

void ADistribuzioneGameMode::AggiornaCinghia(float Delta)
{
	Corre = FMath::FInterpTo(Corre, TempoFine >= 0.f ? 0.f : 1.f, Delta, 1.2f);
	Salita += 170.f * Corre * Delta;
	for (int32 k = 0; k < Pulegge.Num(); ++k)
	{
		const float Raggio = k < 2 ? 500.f : 240.f;
		if (Pulegge[k]) { Pulegge[k]->SetActorRotation(FQuat(FVector::ForwardVector, (k % 2 ? -1.f : 1.f) * 2.4f * Salita / Raggio)); }
	}
	for (int32 k = 0; k < Tratti.Num(); ++k) { if (Tratti[k]) { Tratti[k]->SetActorLocation(Cinghia + FVector(12.f, 0.f, Fondo + 400.f * k + FMath::Fmod(Salita, 400.f))); } }
	const float Giro = Passo * Gradini.Num();
	for (int32 k = 0; k < Gradini.Num(); ++k)
	{
		const FVector P = Cinghia + FVector(0.f, 0.f, Fondo + FMath::Fmod(Salita + Passo * k, Giro));
		if (Gradini[k]) { Gradini[k]->SetActorLocation(P); }
		if (Appoggi[k]) { Appoggi[k]->SetActorLocation(P + FVector(-120.f, 0.f, -17.f)); }
	}
}

void ADistribuzioneGameMode::AggiornaElia(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Piedi = Qui.Z - 92.f;
	if (Lui->InTrasporto()) { return; }
	bool bMensola = false;
	auto Sopra = [&](const FVector& M) { return FMath::Abs(Qui.X - M.X) < 150.f && FMath::Abs(Qui.Y - M.Y) < 150.f && FMath::Abs(Piedi - M.Z) < 20.f; };
	for (const FVector& M : Mensole) { if (Sopra(M)) { bMensola = true; Sicuro = M + FVector(-40.f, 0.f, 100.f); } }
	if (Sopra(Tetto) || Sopra(Tetto - FVector(300.f, 0.f, 0.f))) { Sicuro = Tetto + FVector(-60.f, 0.f, 100.f); }
	// Sulle mensole il mondo inclinato lo fa scivolare un po; sui carrelli e sulla cinghia e portato, e regge.
	if (bMensola && InRiparazione < 0 && Lui->GetCharacterMovement()->IsMovingOnGround()) { Lui->AddActorWorldOffset(Cade * 90.f * Delta, true); }
	if (Piedi < Sicuro.Z - 100.f - 420.f || Qui.Z < -420.f)
	{
		Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(0.f, 0.f, 520.f), Sicuro + FVector(700.f, 0.f, 60.f), 1.7f, TEXT("soffio"));
		if (++Cadute == 2) { Consiglia(TEXT("Il carrello corre dalla parte opposta alla curva: salici prima"), 7.f); }
	}
	if (Bruno)
	{
		const float Ora = GetWorld()->GetTimeSeconds();
		Bruno->Viso = FVector(2600.f - 120.f * Cade.X, 1950.f - 160.f * Cade.Y, 2750.f + 8.f * FMath::Sin(1.2f * Ora));
		Bruno->Verso = FRotator(-20.f, -90.f, -6.f * Cade.Y);
		Bruno->Osserva(FMath::Fmod(Ora, 13.f) > 9.5f ? Lui->Occhi() : FVector(-3000.f, -1500.f, 2300.f), false);
	}
}

void ADistribuzioneGameMode::Riparato(int32 Quale)
{
	if (Quale == 0) { Recita({ { 0.8f, TEXT("SARA: Lo senti anche tu, quel rumore?") }, { 1.f, TEXT("ELIA: Le stesse parole di Vera.") } }); }
	else if (Quale == 1)
	{
		if (Lembo) { Lembo->SetActorHiddenInGame(true); }
		Obiettivo = TEXT("Prendi la cinghia: porta in cima");
		Recita({ { 0.8f, TEXT("ELIA: Non volevi uccidermi. Volevi che venissi a sentire.") } });
	}
	else
	{
		// L'incidente: tre colpi, poi niente. Lo sterzo che si indurisce.
		TempoFine = 0.f;
		Obiettivo.Empty();
		Recita({ { 5.2f, TEXT("VERA: Si è spento. Lo sterzo non gira.") }, { 1.2f, TEXT("VERA: Non frena.") }, { 2.4f, TEXT("ELIA: Era qui. Tre anni fa era qui.") } });
	}
}

void ADistribuzioneGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	for (const float T : { 1.6f, 2.5f, 3.4f })
	{
		if (Prima < T && TempoFine >= T)
		{
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Uscita, 1.f, 0.f, 0.6f); }
			Elia()->Scossa(0.35f);
		}
	}
	if (TempoFine > 12.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_alluminio"), Uscita, 180.f);
		Chiarore(Uscita + FVector(170.f, 0.f, 70.f), FLinearColor(1.f, 0.5f, 0.2f), 16.f, 560.f);
		Obiettivo = TEXT("Dietro la cinghia, da dove viene il rumore");
		Varco(Uscita, -FVector::ForwardVector, TEXT("/Game/Mappe/a8_il_bullone_e_lo_scarico"));
	}
}

void ADistribuzioneGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Gradini.Num() < 5 || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaGuida(DeltaSeconds);
	AggiornaCarrelli(DeltaSeconds);
	AggiornaCinghia(DeltaSeconds);
	AggiornaElia(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
