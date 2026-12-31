#include "AbitacoloGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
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
	constexpr float Lungo = 6400.f;
	constexpr float LargoLuce = 300.f; // il cerchio della torcia, sul cruscotto
	const FVector VisoBruno(1500.f, 2750.f, 1350.f);
	const FVector VisoSara(4800.f, 2700.f, 1250.f);
	const FVector Radio(3300.f, -200.f, 0.f);
	const FVector Console(3300.f, 1420.f, -600.f);
	const FVector Uscita(3300.f, 1112.f, -493.f);
	const FVector Scritta(5450.f, -735.f, 190.f); // in mezzo alla parola, sul vetro
	const FLinearColor Torcia(0.92f, 0.96f, 1.f);
	const FLinearColor Quadro(1.f, 0.62f, 0.30f);
	const FLinearColor Mattino(0.55f, 0.70f, 1.f);
	const FLinearColor Freccia(1.f, 0.45f, 0.08f);
}

void AAbitacoloGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(200.f, -200.f, 100.f)));
}

void AAbitacoloGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_fondo"), 0.25f); }
	Adesso(TEXT("Attraversa il cruscotto senza farti vedere"), TEXT("Due torce ti cercano: la luce ti trova, il buio ti nasconde.|Passa da un riparo all'altro: strumenti, bocchetta, radio. Muoviti quando le torce guardano altrove."));
	Consiglia(TEXT("Resta fuori dalla luce: dietro le cose non ti vedono"), 10.f);
	Recita({ { 1.8f, TEXT("ELIA: Bruno! Sara! Sono qui!") }, { 1.2f, TEXT("BRUNO (davanti): C'è un moscerino sul cruscotto.") } });
}

void AAbitacoloGameMode::Riparo(const TCHAR* Nome, const FVector& Dove, float Yaw, const FVector& Centro, const FVector& Misure)
{
	Pezzo(Nome, Dove, Yaw);
	Solido(Dove + Centro, Misure);
	Ripari.Add(FBox(Dove + Centro - Misure / 2.f, Dove + Centro + Misure / 2.f));
}

void AAbitacoloGameMode::Costruisci()
{
	// Oltre il parabrezza c'e l'officina: la macchina e ancora li, a terra.
	Fondale(FVector(2950.f, 2025.f, -4275.f), 90.f, 0.f, false);
	Nebbia(0.12f);
	for (int32 k = 0; k < 8; ++k)
	{
		const float X = 400.f + 800.f * k;
		Schiera(*FString::Printf(TEXT("abit_piano_%d"), k % 2), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("abit_sbrina"), FTransform(FVector(X, -720.f, 0.f)));
		Schiera(TEXT("abit_vetro"), FTransform(FVector(X, -860.f, 0.f)));
	}
	Solido(FVector(Lungo / 2.f, -100.f, -50.f), FVector(Lungo + 200.f, 1500.f, 100.f));
	Solido(FVector(Lungo / 2.f, -800.f, 700.f), FVector(Lungo + 200.f, 60.f, 1600.f));
	Solido(FVector(1500.f, 660.f, 700.f), FVector(3080.f, 60.f, 1600.f));
	Solido(FVector(5000.f, 660.f, 700.f), FVector(2880.f, 60.f, 1600.f));
	Sponda = Solido(FVector(3300.f, 660.f, 700.f), FVector(560.f, 60.f, 1600.f));
	for (const float X : { -20.f, Lungo + 20.f }) { Solido(FVector(X, 0.f, 700.f), FVector(60.f, 1700.f, 1600.f)); Forma(Cubo, FVector(X + (X < 0.f ? -60.f : 60.f), 0.f, 500.f), FVector(80.f, 2200.f, 1900.f), FLinearColor(0.02f, 0.02f, 0.022f)); }

	Riparo(TEXT("abit_strumenti"), FVector(1400.f, 400.f, 0.f), 0.f, FVector(0.f, -30.f, 175.f), FVector(1530.f, 400.f, 350.f));
	Volante = Pezzo(TEXT("abit_volante"), FVector(1400.f, 1120.f, -180.f));
	if (Volante) { Volante->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(22.f))); }
	Riparo(TEXT("abit_bocchetta"), FVector(2560.f, 330.f, 0.f), 0.f, FVector(0.f, 0.f, 118.f), FVector(650.f, 250.f, 236.f));
	Riparo(TEXT("abit_radio"), Radio, 0.f, FVector(0.f, 0.f, 130.f), FVector(900.f, 240.f, 260.f));
	Riparo(TEXT("abit_occhiali"), FVector(4180.f, 260.f, 0.f), 180.f, FVector(0.f, 0.f, 135.f), FVector(760.f, 60.f, 270.f));
	Riparo(TEXT("abit_fazzoletti"), FVector(4760.f, -120.f, 0.f), 0.f, FVector(0.f, 0.f, 100.f), FVector(470.f, 250.f, 200.f));
	Riparo(TEXT("abit_bocchetta"), FVector(5700.f, 60.f, 0.f), 0.f, FVector(0.f, 0.f, 118.f), FVector(650.f, 250.f, 236.f));
	Pezzo(TEXT("abit_disco"), FVector(2150.f, -430.f, 6.f), 20.f);
	Pezzo(TEXT("abit_moneta"), FVector(3700.f, 380.f, 16.f));
	Pezzo(TEXT("abit_moneta"), FVector(560.f, 330.f, 16.f));
	Pezzo(TEXT("abit_specchio"), FVector(3200.f, -420.f, 1320.f));
	Pezzo(TEXT("abit_console"), Console);
	Solido(Console + FVector(0.f, -60.f, -50.f), FVector(900.f, 1020.f, 100.f));
	for (const float L : { -1.f, 1.f }) { Solido(Console + FVector(L * 470.f, 0.f, 500.f), FVector(60.f, 1100.f, 1400.f)); }
	Solido(Console + FVector(0.f, 140.f, 300.f), FVector(620.f, 620.f, 700.f), 0.f, Tondo);

	Manopola = Pezzo(TEXT("abit_manopola"), Radio + FVector(-310.f, 120.f, 130.f));
	if (Manopola) { Manopola->SetActorRotation(FRotationMatrix::MakeFromZX(FVector::RightVector, FVector::ForwardVector).Rotator()); }
	Punto(Radio + FVector(-228.f, 176.f, 124.f), FVector::RightVector, 2.6f, TEXT("gira la manopola"), true); // sul bordo zigrinato, dove si fa forza
	// Le quattro frecce: il tasto sta su un fianco del cruscotto, davanti a Elia.
	if (AStaticMeshActor* T = Pezzo(TEXT("abit_frecce"), FVector(4180.f, -300.f, 118.f))) { T->SetActorRotation(FRotationMatrix::MakeFromZX(-FVector::ForwardVector, FVector::RightVector).Rotator()); }
	Riparo(TEXT("abit_moneta"), FVector(4230.f, -300.f, -40.f), 0.f, FVector(10.f, 0.f, 150.f), FVector(60.f, 240.f, 230.f));
	Forma(Cubo, FVector(4245.f, -300.f, 110.f), FVector(80.f, 260.f, 240.f), FLinearColor(0.015f, 0.015f, 0.017f));
	Punto(FVector(4140.f, -300.f, 122.f), -FVector::ForwardVector, 1.6f, TEXT("premi le quattro frecce"), true);
	Punto(FVector(5450.f, -712.f, 132.f), FVector::RightVector, 7.f, TEXT("scrivi sul vetro"), true);
	Compito(0, TEXT("Fatti sentire: gira la manopola della radio"), TEXT("È al centro del cruscotto, sul lato della radio.|Aspetta dietro la bocchetta che le torce si allontanino, poi corri alla manopola e tieni premuto E."));
	Compito(1, TEXT("Premi le quattro frecce"), TEXT("Il tasto rosso con il triangolo è più avanti, sul cruscotto.|Aspetta al riparo che le torce si allontanino, poi corri al tasto rosso e tieni premuto E."));
	Compito(2, TEXT("Scrivi sul vetro appannato"), TEXT("Il parabrezza è appannato, in fondo a sinistra.|Tieni premuto E a tratti: se una torce si avvicina, molla e nasconditi. Le lettere già scritte restano."));
	const TCHAR* Quali[] = { TEXT("b"), TEXT("u"), TEXT("l"), TEXT("l"), TEXT("o"), TEXT("n"), TEXT("e") };
	for (int32 k = 0; k < UE_ARRAY_COUNT(Quali); ++k)
	{
		AStaticMeshActor* L = Pezzo(*FString::Printf(TEXT("abit_l_%s"), Quali[k]), FVector(4820.f + 210.f * k, -860.f - 262.f + 10.f, 176.f));
		if (L) { L->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(58.f))); L->SetActorHiddenInGame(true); }
		Lettere.Add(L);
	}

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	if (Bruno) { Bruno->Accosto = 9.f; } // qui c'e spazio: si china davvero a guardare da vicino
	Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 45.f);
	if (Sara) { Sara->Accosto = 9.f; }
	Torce.Add(Faro(VisoBruno + FVector(500.f, -900.f, -100.f), Punta[0], Torcia, 1150.f, 9.f, 5200.f, 16.f));
	Torce.Add(Faro(VisoSara + FVector(-300.f, -900.f, -50.f), Punta[1], Torcia, 1150.f, 9.f, 5200.f, 16.f));
	// La luce del mattino dal vetro, i quadranti accesi, il riflesso sui loro visi.
	for (const float X : { 900.f, 2500.f, 4100.f, 5700.f }) 
	{
		Faro(FVector(X - 200.f, -330.f, 1250.f), FVector(X + 200.f, 120.f, 0.f), Mattino, 190.f, 58.f, 3400.f, 1.6f);
		Chiarore(FVector(X, 120.f, 620.f), FLinearColor(0.80f, 0.86f, 1.f), 13.f, 1700.f);
	}
	Chiarore(FVector(1400.f, 720.f, 260.f), Quadro, 40.f, 900.f);
	// L'officina oltre i finestrini: penombra, mai nero.
	for (const float X : { -1500.f, 7500.f }) { Chiarore(FVector(X, 9000.f, 4200.f), Mattino, 3600.f, 15000.f); }
	Chiarore(FVector(3000.f, -7000.f, 5200.f), FLinearColor(1.f, 0.78f, 0.52f), 2600.f, 13000.f);
	LuceRadio = Chiarore(Radio + FVector(80.f, 260.f, 200.f), Quadro, 9.f, 620.f);
	for (int32 k = 0; k < 16; ++k)
	{
		Barre.Add(Pezzo(TEXT("abit_barra"), Radio + FVector(-108.f + 27.f * k, 125.f, 134.f)));
		if (Barre.Last()) { Barre.Last()->SetActorScale3D(FVector(1.f, 1.f, 0.07f)); }
	}
	Faro(FVector(1950.f, 500.f, 900.f), VisoBruno, FLinearColor(1.f, 0.80f, 0.60f), 60000.f, 36.f, 5200.f, 0.f);
	Faro(FVector(4350.f, 450.f, 950.f), VisoSara, FLinearColor(0.88f, 0.90f, 1.f), 60000.f, 36.f, 5200.f, 0.f);
	Faro(FVector(3200.f, 900.f, 2600.f), FVector(3200.f, 2900.f, 900.f), Mattino, 22000.f, 70.f, 5200.f, 0.f);
	Chiarore(Console + FVector(0.f, -330.f, 330.f), Quadro, 14.f, 800.f);
	for (const float X : { 300.f, 6100.f }) { Lampeggia.Add(Chiarore(FVector(X, -500.f, 420.f), Freccia, 0.f, 1700.f)); }
}

bool AAbitacoloGameMode::InLuce(int32 Quale) const
{
	const FVector Testa = Elia()->GetActorLocation() + FVector(0.f, 0.f, 30.f);
	if (FVector::Dist2D(Testa, Punta[Quale]) > LargoLuce || !Torce[Quale]) { return false; }
	const FVector Da = Torce[Quale]->GetActorLocation();
	for (const FBox& R : Ripari) { if (FMath::LineBoxIntersection(R, Da, Testa, Testa - Da)) { return false; } }
	return true;
}

void AAbitacoloGameMode::AggiornaTorce(float Delta)
{
	const float Ora = GetWorld()->GetTimeSeconds();
	const FVector Qui = Elia()->GetActorLocation();
	Attira = FMath::Max(0.f, Attira - Delta);
	for (int32 k = 0; k < 2; ++k)
	{
		const float C = k ? 4650.f : 1750.f, A = k ? 1250.f : 1350.f, F = k ? 0.50f : 0.44f;
		FVector Va(C + A * FMath::Sin(F * Ora + 1.7f * k), -140.f + 330.f * FMath::Sin(1.27f * F * Ora + k), 0.f);
		// Un rumore: tutti e due cercano li. Mentre lo schiaffo parte, la luce resta addosso.
		if (Attira > 0.f) { Va = Rumore + FVector((k ? 150.f : -150.f) + 90.f * FMath::Sin(1.6f * Ora), 70.f * FMath::Sin(2.1f * Ora + k), 0.f); }
		if (TempoMano >= 0.f && k == ChiVede) { Va = FVector(Schiaffo.X, Schiaffo.Y, 0.f); }
		if (TempoFine >= 0.f) { Va = FVector(k ? 5500.f : 5000.f, -760.f, 260.f); }
		Punta[k] = FMath::VInterpConstantTo(Punta[k], Va, Delta, Attira > 0.f || TempoFine >= 0.f ? 1100.f : 760.f);
		if (Torce[k]) { Torce[k]->SetActorRotation((Punta[k] - Torce[k]->GetActorLocation()).Rotation()); }
	}
	if (TempoMano >= 0.f || TempoFine >= 0.f || Elia()->InTrasporto()) { return; }
	const bool bUno = InLuce(0), bDue = InLuce(1);
	Visto = FMath::Clamp(Visto + (bUno || bDue ? Delta / 0.95f : -0.8f * Delta), 0.f, 1.f);
	if (!bUno && !bDue && Visto <= 0.f && Qui.Z < 130.f && Elia()->GetVelocity().Size() < 60.f) { Sicuro = Qui; } // solo a terra: si torna sempre al pavimento, mai dentro un oggetto
	if (Visto >= 1.f) { ChiVede = bUno ? 0 : 1; TempoMano = 0.f; Schiaffo = Qui; if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), Qui + FVector(0.f, 400.f, 300.f), 0.7f, 0.05f, 0.6f); } }
}

void AAbitacoloGameMode::AggiornaGiganti(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	float Arriva = 0.f;
	if (TempoMano >= 0.f)
	{
		const float Prima = TempoMano;
		TempoMano += Delta;
		// La mano parte: chi si nasconde entro un attimo la sente battere accanto.
		if (TempoMano < 0.75f) { Schiaffo = FMath::VInterpTo(Schiaffo, Lui->GetActorLocation(), Delta, 5.f); }
		Arriva = FMath::SmoothStep(0.f, 1.05f, TempoMano) * (1.f - FMath::SmoothStep(1.7f, 2.6f, TempoMano));
		if (Prima < 1.05f && TempoMano >= 1.05f)
		{
			if (S) { S->Suona(TEXT("schiacciato"), Schiaffo, 1.f, 0.04f, 0.85f); }
			Lui->Scossa(0.7f);
			for (int32 k = 0; k < 10; ++k) { const float A = 0.628f * k; Effetti->Sbuffo(FVector(Schiaffo.X + 170.f * FMath::Cos(A), Schiaffo.Y + 170.f * FMath::Sin(A), 12.f), FVector(130.f * FMath::Cos(A), 130.f * FMath::Sin(A), 35.f), 38.f, 1.f, 0.25f); }
			if (FVector::Dist2D(Lui->GetActorLocation(), Schiaffo) < 190.f && !Lui->InTrasporto() && Lui->GetActorLocation().Z < 330.f)
			{
				Riporta(FVector(Sicuro.X, Sicuro.Y, 100.f), (Lui->GetActorLocation() + Sicuro) / 2.f + FVector(0.f, 0.f, 430.f), ChiVede ? VisoSara : VisoBruno, 1.7f, TEXT("gancio"));
				if (++Scacciato == 1) { Di(TEXT("BRUNO (davanti): Eccolo. Via, sciò."), 1.6f); }
				else if (Scacciato == 3) { Di(TEXT("SARA (davanti): Non farle male, è solo una falena."), 1.6f); }
			}
		}
		if (TempoMano > 2.6f) { TempoMano = -1.f; Visto = 0.f; }
	}
	const FVector Cala = Schiaffo + FVector(0.f, 0.f, FMath::Lerp(420.f, 30.f, FMath::SmoothStep(0.75f, 1.05f, TempoMano)) - 90.f);
	struct FChi { AGigante* G; const FVector& Viso; const FVector Riposo; };
	const FChi Chi[] = { { Bruno, VisoBruno, FVector(1950.f, 1080.f, 420.f) }, { Sara, VisoSara, FVector(4350.f, 1250.f, 250.f) } };
	for (int32 k = 0; k < 2; ++k)
	{
		AGigante* G = Chi[k].G;
		if (!G) { continue; }
		G->Viso = Chi[k].Viso + FVector(0.f, 0.f, 9.f * FMath::Sin(1.1f * Ora + k));
		G->Verso = FRotator(-20.f, -90.f, 0.f);
		const bool bMia = TempoMano >= 0.f && k == ChiVede;
		// Ogni tanto si guardano: e il momento buono.
		const bool bParla = !bMia && Attira <= 0.f && TempoFine < 0.f && FMath::Fmod(Ora + 5.f * k, 13.f) > 11.f;
		if (TempoFine >= 0.f && k == 1)
		{
			// Sara si china fino al vetro. Il suo dito si ferma accanto alla mano di Elia.
			const float China = FMath::SmoothStep(1.2f, 4.2f, TempoFine) * (1.f - FMath::SmoothStep(13.5f, 16.f, TempoFine));
			G->Viso = FMath::Lerp(G->Viso, FVector(5330.f, 1010.f, 720.f), China);
			G->Verso = FRotator(FMath::Lerp(-20.f, -14.f, China), -90.f, 0.f);
			G->Piega = 9.f * China;
			G->Osserva(FMath::Lerp(Scritta, Lui->Occhi(), TempoFine > 6.4f && TempoFine < 9.6f ? 0.7f : 0.f), true);
			DitoSara = FMath::SmoothStep(4.6f, 7.0f, TempoFine) * (1.f - FMath::SmoothStep(10.2f, 11.4f, TempoFine));
			DoveSara = Scritta + FVector(330.f, 26.f, 70.f);
			G->Allunga(FMath::Lerp(FVector(5900.f, 900.f, 420.f), DoveSara, DitoSara), FVector(-0.28f, -0.92f, -0.26f), 1.f);
			G->Stringi(0.55f, true);
			continue;
		}
		if (TempoFine >= 0.f && Manica >= 0.f)
		{
			// Bruno non legge: passa la manica, da un capo all'altro della parola.
			G->Viso = FMath::Lerp(G->Viso, FVector(3900.f, 1500.f, 1050.f), FMath::SmoothStep(0.f, 0.5f, Manica));
			G->Osserva(Scritta, true);
			G->Allunga(FVector(FMath::Lerp(4300.f, 6500.f, FMath::SmoothStep(0.25f, 0.85f, Manica)), -690.f, 250.f), FVector(0.35f, -0.90f, -0.2f), FMath::SmoothStep(0.f, 0.25f, Manica) * (1.f - FMath::SmoothStep(0.88f, 1.f, Manica)));
			G->Stringi(0.05f);
			continue;
		}
		G->Osserva(bParla ? Chi[1 - k].Viso : bMia ? Lui->Occhi() : Punta[k], bMia);
		G->Allunga(FMath::Lerp(Chi[k].Riposo, Cala, bMia ? Arriva : 0.f), FVector(0.f, -0.7f, -0.7f), 1.f);
		G->Stringi(bMia ? 0.15f : 0.6f);
	}
}

void AAbitacoloGameMode::AggiornaScritta(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	if (Progresso.IsValidIndex(2))
	{
		const int32 Ora_ = FMath::Min(Lettere.Num(), FMath::FloorToInt32(Progresso[2] * Lettere.Num() + 0.15f));
		if (Ora_ > Scritte)
		{
			if (Lettere[Scritte]) { Lettere[Scritte]->SetActorHiddenInGame(false); }
			++Scritte;
			if (S) { S->Suona(TEXT("vetro"), Elia()->GetActorLocation(), 0.25f, 0.1f, 1.7f); }
			if (Scritte == 2) { Rumore = FVector(5450.f, -520.f, 0.f); Attira = 0.f; Di(TEXT("ELIA: Bul. Lo. Ne. Leggete."), 0.2f); }
		}
	}
	if (TempoFrecce >= 0.f)
	{
		const float Prima = TempoFrecce;
		TempoFrecce += Delta;
		const bool bAccesa = FMath::Frac(TempoFrecce / 0.8f) < 0.5f;
		if (FMath::FloorToInt32(Prima / 0.4f) != FMath::FloorToInt32(TempoFrecce / 0.4f) && S) { S->Suona(TEXT("tic"), Radio, 0.5f, 0.f, bAccesa ? 0.7f : 0.55f); }
		for (APointLight* L : Lampeggia) { if (L) { L->PointLightComponent->SetIntensity(bAccesa ? 70.f : 0.f); } }
	}
}

// La radio suona davvero: le barre ballano, le voci la abbassano, e dopo un po' la mano di Bruno la spegne.
void AAbitacoloGameMode::AggiornaRadio(float Delta)
{
	if (TempoRadio >= 0.f) { TempoRadio += Delta; }
	const bool bSuona = TempoRadio >= 0.f && TempoRadio < 15.f && TempoFine < 0.f;
	Musica = FMath::FInterpTo(Musica, bSuona ? (StaRecitando() ? 0.35f : 1.f) : 0.f, Delta, bSuona ? 2.5f : 5.f);
	if (SuonoRadio) { SuonoRadio->SetVolumeMultiplier(0.85f * Musica); }
	const float Ora = GetWorld()->GetTimeSeconds();
	const float Colpo = FMath::Pow(FMath::Abs(FMath::Sin(UE_PI * 1.05f * Ora)), 0.6f);
	for (int32 k = 0; k < Barre.Num(); ++k)
	{
		if (!Barre[k]) { continue; }
		const float Alta = 0.07f + Musica * (0.10f + 0.62f * FMath::Square(0.5f + 0.5f * FMath::PerlinNoise1D(3.1f * Ora + 7.7f * k)) * FMath::Lerp(Colpo, 1.f, k / 22.f));
		const float Era = Barre[k]->GetActorScale3D().Z;
		Barre[k]->SetActorScale3D(FVector(1.f, 1.f, FMath::FInterpTo(Era, Alta, Delta, Alta > Era ? 26.f : 9.f)));
	}
	if (LuceRadio) { LuceRadio->PointLightComponent->SetIntensity(5.f + 13.f * Musica * (0.5f + 0.5f * Colpo)); }
}

void AAbitacoloGameMode::AggiornaVetro(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	// Il fiato di Sara appanna il vetro: la parola torna chiara per un momento.
	if (TempoFine > 4.f && TempoFine < 10.f && FMath::FRand() < 9.f * Delta)
	{
		Effetti->Sbuffo(Scritta + FVector(FMath::FRandRange(-260.f, 380.f), 120.f, FMath::FRandRange(0.f, 160.f)), FVector(0.f, -120.f, 30.f), FMath::FRandRange(60.f, 120.f), 1.6f, 0.22f);
	}
	if (TempoFine > 7.0f && TempoFine - Delta <= 7.0f && S) { S->Suona(TEXT("vetro"), DoveSara, 0.9f, 0.f, 0.6f); Lui->Scossa(0.2f); }
	if (TempoFine < 11.6f || bCancellata) { return; }
	const float Prima = Manica;
	Manica = FMath::Max(0.f, Manica) + Delta / 2.4f;
	if (Prima < 0.25f && Manica >= 0.25f && S) { S->Suona(TEXT("soffio"), Scritta + FVector(-600.f, 60.f, 60.f), 1.f, 0.f, 0.5f); S->Suona(TEXT("stridio"), Scritta, 0.35f, 0.f, 0.4f); }
	const float X = FMath::Lerp(4300.f, 6500.f, FMath::SmoothStep(0.25f, 0.85f, Manica));
	for (AStaticMeshActor* L : Lettere) { if (L && Manica > 0.25f && L->GetActorLocation().X < X) { L->SetActorHiddenInGame(true); } }
	if (Manica > 0.25f && Manica < 0.85f)
	{
		Effetti->Sbuffo(FVector(X, -640.f, FMath::FRandRange(60.f, 420.f)), FVector(500.f, 80.f, 40.f), 70.f, 0.8f, 0.35f);
		const FVector Qui = Lui->GetActorLocation();
		// La manica gli passa sopra: Elia rotola indietro sul cruscotto, senza farsi male.
		if (!Lui->InTrasporto() && Qui.Y < -420.f && FMath::Abs(Qui.X - X) < 230.f)
		{
			Riporta(FVector(FMath::Clamp(Qui.X + 260.f, 400.f, 6000.f), -120.f, 100.f), Qui + FVector(160.f, 260.f, 240.f), Scritta, 1.2f, TEXT("schiacciato"));
		}
	}
	if (Manica >= 1.f) { Manica = -1.f; bCancellata = true; }
}

void AAbitacoloGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Rumore = Radio + FVector(-200.f, 260.f, 0.f);
		Attira = 9.f;
		if (Manopola) { Manopola->AddActorLocalRotation(FRotator(0.f, 130.f, 0.f)); }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("sintonia"), Radio, 1.f, 0.f); SuonoRadio = S->Ciclo(TEXT("ciclo_radio_1"), 0.f, &Radio); }
		TempoRadio = 0.f;
		Recita({ { 1.6f, TEXT("RADIO: Non partite. Il bullone. Non partite.") }, { 0.7f, TEXT("SARA (davanti): Quella è la voce di Elia!") }, { 0.7f, TEXT("BRUNO (davanti): È una radio, Sara. Dice quello che vuole.") } });
		Adesso(TEXT("Nasconditi dietro la radio"), TEXT("Il rumore li ha attirati: cercano proprio lì davanti.|Vai dietro la radio, fuori dalla luce delle torce, e aspetta che si calmino."));
		Consiglia(TEXT("Il rumore li attira: scappa dietro la radio"), 6.f);
	}
	else if (Quale == 1)
	{
		TempoFrecce = 0.f;
		Rumore = FVector(4050.f, -260.f, 0.f);
		Attira = 6.f;
		Recita({ { 1.2f, TEXT("SARA (davanti): Le frecce. Da sole.") }, { 0.6f, TEXT("BRUNO (davanti): Un contatto. Capita.") } });
	}
	if (Riparati >= 3)
	{
		TempoFine = 0.f;
		TempoMano = -1.f;
		Obiettivo.Empty();
		Recita({ { 1.4f, TEXT("SARA (davanti): Bruno. Guarda il vetro.") }, { 2.6f, TEXT("SARA (davanti): Bul. Lo. Ne. C'è scritto bullone.") }, { 2.6f, TEXT("BRUNO (davanti): Condensa. Allora proviamola su strada. Se c'è qualcosa, si sentirà.") }, { 1.2f, TEXT("ELIA: No. No, non su strada.") } });
	}
}

void AAbitacoloGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	if (Prima < 17.f && TempoFine >= 17.f)
	{
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("avviamento"), Radio + FVector(0.f, 900.f, -200.f), 1.f, 0.f); S->Ciclo(TEXT("ciclo_motore"), 0.45f); }
		Elia()->Scossa(0.8f);
	}
	if (TempoFine > 17.f && Volante) { Volante->SetActorLocation(FVector(1400.f, 1120.f, -180.f + 1.5f * FMath::Sin(55.f * TempoFine))); }
	if (TempoFine > 18.f && !bUscita)
	{
		bUscita = true;
		if (Sponda) { Sponda->Destroy(); Sponda = nullptr; }
		Pezzo(TEXT("varco_gomma"), Uscita, 90.f);
		Chiarore(Uscita + FVector(0.f, -180.f, 90.f), Quadro, 14.f, 520.f);
		Adesso(TEXT("Giù, verso la leva del cambio"), TEXT("L'auto parte. Si scende davanti alla radio.|Torna alla radio, salta giù dal bordo del cruscotto e infilati nella cuffia della leva: tieni premuto E."));
		Consiglia(TEXT("Salta giù dal cruscotto, davanti alla radio"), 9.f);
		Varco(Uscita, FVector::RightVector, TEXT("/Game/Mappe/d1_cambio"));
	}
}

void AAbitacoloGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Torce.Num() < 2 || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaTorce(DeltaSeconds);
	AggiornaGiganti(DeltaSeconds);
	AggiornaScritta(DeltaSeconds);
	AggiornaRadio(DeltaSeconds);
	AggiornaVetro(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
