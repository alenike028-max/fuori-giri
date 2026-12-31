#include "DistribuzioneGameMode.h"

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
	constexpr float Preavviso = 1.4f, Tiene = 3.0f, Respiro = 1.1f;
	constexpr float Passo = 600.f;      // tra un gradino della cinghia e il seguente
	constexpr float Fondo = -200.f, Cima = 2800.f;
	const FVector Cinghia(4860.f, 100.f, 0.f);
	const FVector Mensole[] = { FVector(200.f, -550.f, 0.f), FVector(1050.f, 550.f, 130.f), FVector(1900.f, -550.f, 260.f), FVector(2750.f, 550.f, 390.f), FVector(4700.f, 550.f, 390.f) };
	const FVector Tetto(4700.f, -330.f, 2000.f); // tre mensole in fila, fino alla parete
	const FVector Uscita(4700.f, -985.f, 2107.f);
	constexpr float AltoCoperchio = 3230.f;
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
	Adesso(TEXT("Raggiungi la prima guida della cinghia"), TEXT("I carrelli rossi corrono sulle rotaie, spinti dalle curve.|In curva a destra tutto cade a sinistra, e il contrario: ascolta chi guida, lo dice un attimo prima.|Sali sul carrello quando è fermo dalla tua parte e aspetta la curva che lo porta di là."));
	Nebbia(0.22f);
	TintaCielo(FLinearColor(0.020f, 0.028f, 0.050f));
	Aria(EAria::Vapore, 0.7f);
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
	Forma(Cubo, FVector(2700.f, 0.f, -790.f), FVector(5700.f, 2100.f, 40.f), FLinearColor(0.012f, 0.011f, 0.010f)); // in fondo, l'olio
	for (const float Y : { -600.f, 200.f, 1000.f }) { for (int32 z = -1; z < 4; ++z)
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
	// In cima: tre mensole in fila, fino alla parete da cui si passa al bullone.
	for (const float Y : { 0.f, -300.f, -520.f }) { Pezzo(TEXT("distr_mensola"), Tetto + FVector(0.f, Y, Y < -400.f ? -1.f : 0.f)); }
	Solido(Tetto + FVector(0.f, -260.f, -17.f), FVector(300.f, 820.f, 34.f));
	Chiarore(Tetto + FVector(-60.f, -220.f, 420.f), Calda, 46.f, 1300.f);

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
	Compito(0, TEXT("Raggiungi la prima guida della cinghia"), TEXT("I carrelli rossi corrono sulle rotaie, spinti dalle curve.|In curva a destra tutto cade a sinistra, e il contrario: ascolta chi guida, lo dice un attimo prima.|Sali sul carrello quando è fermo dalla tua parte e aspetta la curva che lo porta di là. Poi tieni premuto E sul dado."));
	Compito(1, TEXT("Più su: strappa il lembo sfilacciato"), TEXT("Ancora due carrelli, uno per curva.|Il lembo è una striscia di cinghia rotta, sulla mensola più alta. Tieni premuto E."));
	Compito(2, TEXT("Prendi la cinghia: sali fino al tenditore"), TEXT("L'ultimo carrello corre in avanti: parte quando frenano.|Dalla mensola in fondo salta su un gradino rosso della cinghia, mentre sale.|In cima salta sulla mensola a sinistra e tieni premuto E davanti al tenditore."));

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

	// Sopra e chiuso: si apre solo alla fine, quando alzano il cofano. I lampioni della statale passano dalla fessura.
	Coperchio = Forma(Cubo, FVector(2700.f, 0.f, AltoCoperchio), FVector(5700.f, 2100.f, 60.f), FLinearColor(0.03f, 0.03f, 0.033f));
	if (Coperchio) { Coperchio->SetMobility(EComponentMobility::Movable); }
	for (int32 k = 0; k < 2; ++k) { Lampioni.Add(Faro(FVector(6000.f, -840.f, 3060.f), FVector(5500.f, 500.f, 0.f), Calda, 0.f, 40.f, 4600.f, 1.6f)); }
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
}

// La statale di notte: i lampioni passano sopra, da davanti a dietro, finche l'auto corre.
void ADistribuzioneGameMode::AggiornaStrada(float Delta)
{
	Strada += Corre * Delta;
	for (int32 k = 0; k < Lampioni.Num(); ++k)
	{
		if (!Lampioni[k]) { continue; }
		const float U = FMath::Frac(Strada / 2.6f + 0.5f * k);
		const FVector Da(FMath::Lerp(6100.f, -700.f, U), -840.f, 3060.f);
		Lampioni[k]->SetActorLocationAndRotation(Da, FVector(-500.f, 1300.f, -3000.f).Rotation());
		Lampioni[k]->SpotLightComponent->SetIntensity(30000.f * Corre * FMath::Square(FMath::Sin(UE_PI * U)));
	}
}

// Il motore tace. Il cofano si alza, una torcia scende, e poi le dita: cercano quello che batteva.
void ADistribuzioneGameMode::AggiornaBruno(float Delta)
{
	if (TempoBruno < 0.f) { return; }
	const float Prima = TempoBruno;
	TempoBruno += Delta;
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	if (Coperchio) { Coperchio->SetActorLocation(FVector(2700.f, 2300.f * FMath::SmoothStep(0.4f, 3.2f, TempoBruno), AltoCoperchio + 260.f * FMath::SmoothStep(0.f, 1.2f, TempoBruno))); }
	if (Prima < 0.4f && TempoBruno >= 0.4f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("stridio"), FVector(4300.f, 0.f, AltoCoperchio), 0.7f, 0.f, 0.38f); } Lui->Scossa(0.2f); }
	if (!Bruno) { return; }
	const float Scende = FMath::SmoothStep(1.8f, 4.6f, TempoBruno);
	Bruno->SetActorHiddenInGame(TempoBruno < 1.2f);
	Bruno->Viso = FMath::Lerp(FVector(3900.f, 1500.f, 4700.f), FVector(3950.f, 420.f, 3560.f), Scende);
	Bruno->Verso = FRotator(-52.f, -55.f, 0.f);
	Bruno->Osserva(TempoBruno > 5.5f ? Lui->Occhi() : FVector(4860.f, 100.f, 1500.f), TempoBruno > 5.5f);
	// La mano arriva piano: chi si infila e salvo, chi resta viene scostato, senza farsi male.
	const float Vuole = TempoBruno > 8.f && !InPassaggio() ? 1.f : 0.f;
	Dita = FMath::FInterpConstantTo(Dita, Vuole, Delta, Vuole > 0.f ? 0.16f : 0.6f);
	const FVector Meta(FMath::Clamp(Qui.X, 4580.f, 4820.f), FMath::Clamp(Qui.Y, -900.f, -220.f), Tetto.Z + 90.f);
	Bruno->Allunga(FMath::Lerp(FVector(4500.f, 200.f, 3300.f), Meta, FMath::SmoothStep(0.f, 1.f, Dita)), FVector(0.15f, -0.35f, -0.92f), FMath::Max(0.02f, FMath::Min(1.f, 2.f * Dita)));
	Bruno->Stringi(0.25f + 0.2f * FMath::Sin(2.2f * TempoBruno), true);
	if (Torcia)
	{
		const FVector Da = Bruno->DoveGuarda() + FVector(260.f, 260.f, 120.f);
		Torcia->SetActorLocationAndRotation(Da, (FMath::Lerp(FVector(4860.f, 100.f, 1500.f), Qui, FMath::SmoothStep(4.8f, 6.2f, TempoBruno)) - Da).Rotation());
		Torcia->SpotLightComponent->SetIntensity(4200.f * FMath::SmoothStep(1.6f, 2.6f, TempoBruno));
	}
	if (Dita > 0.97f && !Lui->InTrasporto() && FVector::Dist(Meta, Qui) < 190.f)
	{
		Dita = 0.35f;
		Riporta(Tetto + FVector(-20.f, -40.f, 100.f), (Qui + Tetto) / 2.f + FVector(0.f, 0.f, 330.f), Uscita, 1.4f, TEXT("soffio"));
		Consiglia(TEXT("Nel buco della parete, a sinistra: infilati"), 6.f);
	}
}

void ADistribuzioneGameMode::Riparato(int32 Quale)
{
	if (Quale == 0) { Recita({ { 0.8f, TEXT("SARA: Lo senti anche tu, quel rumore?") }, { 1.f, TEXT("ELIA: Le stesse parole di Vera.") } }); }
	else if (Quale == 1)
	{
		if (Lembo) { Lembo->SetActorHiddenInGame(true); }
		Recita({ { 0.8f, TEXT("ELIA: Non volevi uccidermi. Volevi che venissi a sentire.") } });
	}
	else
	{
		// L'incidente: tre colpi, poi niente. Lo sterzo che si indurisce.
		TempoFine = 0.f;
		Adesso(TEXT("Ascolta"), TEXT("Il motore si è spento. Tre colpi: come allora."));
		Recita({ { 5.2f, TEXT("VERA: Si è spento. Lo sterzo non gira.") }, { 1.2f, TEXT("VERA: Non frena.") }, { 2.4f, TEXT("ELIA: Era qui. Tre anni fa era qui.") },
			{ 1.6f, TEXT("SARA: Fermati. Apri il cofano.") }, { 3.2f, TEXT("BRUNO (davanti): Viene da qui dentro.") } });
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
			// La polvere cade dalla lamiera a ogni colpo.
			for (int32 k = 0; k < 14; ++k) { Effetti->Sbuffo(Tetto + FVector(FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-700.f, 200.f), FMath::FRandRange(260.f, 420.f)), FVector(0.f, 0.f, -90.f), FMath::FRandRange(12.f, 34.f), 1.6f, 0.35f); }
		}
	}
	// I dialoghi hanno il loro passo: il cofano si alza dopo che lui ha capito, non a un secondo fisso.
	if (TempoBruno < 0.f && TempoFine > 15.f)
	{
		TempoBruno = 0.f;
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->SetActorHiddenInGame(true); Bruno->Accosto = 5.f; }
		Torcia = Faro(FVector(4200.f, 700.f, 3700.f), FVector(4860.f, 100.f, 1500.f), FLinearColor(0.92f, 0.96f, 1.f), 0.f, 13.f, 5200.f, 0.5f);
		Faro(FVector(3300.f, -700.f, 3900.f), FVector(3950.f, 420.f, 3560.f), Fredda, 26000.f, 46.f, 3200.f, 0.f);
	}
	if (TempoBruno > 3.f && !bUscita)
	{
		bUscita = true;
		Adesso(TEXT("Dietro la parete, da dove viene il rumore"), TEXT("I tre colpi venivano da qui accanto.|In fondo alle mensole, a sinistra, c'è un'apertura nella parete: accostati e tieni premuto E, prima che arrivi la mano."));
		Varco(Uscita, -FVector::RightVector, TEXT("/Game/Mappe/a8_il_bullone_e_lo_scarico"));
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
	AggiornaStrada(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
}
