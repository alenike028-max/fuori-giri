#include "ImpiantoGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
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
	constexpr float Passo = 1300.f;      // da un isolato all'altro: ottocento di basetta, cinquecento di vuoto
	constexpr float Isola = 800.f;
	constexpr float Fine = 6400.f;       // l'ultimo isolato e piu lungo
	constexpr float Meta = 800.f;
	constexpr float Tetto = 1700.f;
	constexpr float Velocita = 640.f;    // delle scintille
	constexpr float GiroBruno = 9.f;     // ogni quanto sfila un fusibile
	constexpr int32 Spegni = 2;
	const FLinearColor Colori[] = { FLinearColor(1.f, 0.52f, 0.13f), FLinearColor(0.20f, 0.50f, 1.f), FLinearColor(1.f, 0.12f, 0.06f) };
	const FVector Fus[] = { FVector(3000.f, 1000.f, 100.f), FVector(3500.f, 1000.f, 100.f) };
	const FVector Tasto_R(5700.f, 0.f, 0.f);
	const FVector Uscita(Fine - 34.f, 0.f, 107.f);
	float Inizio(int32 i) { return Passo * i; }
	float Termina(int32 i) { return i == 4 ? Fine : Passo * i + Isola; }
}

void AImpiantoGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(150.f, 0.f, 100.f)));
}

void AImpiantoGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.25f);
		Ronzio = S->Ciclo(TEXT("ciclo_aria"), 0.f);
		Radio = S->Ciclo(TEXT("ciclo_vapore"), 0.f);
	}
	Adesso(TEXT("Dai corrente al ponte"), TEXT("La strada finisce nel vuoto: il ponte è alzato.|Sali con i piedi sul pulsante arancione: il ponte scende."));
	Consiglia(TEXT("Sali su un pulsante per dare corrente"), 10.f);
	Recita({ { 2.2f, TEXT("ELIA: Sembra una città di notte, vista da lontano.") }, { 1.f, TEXT("ELIA: Quella che attraversavi per tornare a casa.") } });
}

void AImpiantoGameMode::Costruisci()
{
	for (int32 i = 0; i < 5; ++i)
	{
		const float Da = Inizio(i), A = Termina(i), Mezzo = (Da + A) / 2.f;
		for (int32 k = 0; k < FMath::RoundToInt((A - Da) / 400.f); ++k) { Schiera(*FString::Printf(TEXT("imp_basetta_%d"), (k + i) % 2), FTransform(FRotator(0.f, 180.f * (i % 2), 0.f), FVector(Da + 200.f + 400.f * k, 0.f, 0.f))); }
		Solido(FVector(Mezzo, 0.f, -55.f), FVector(A - Da, 3600.f, 110.f));
		// Isolati di torri, chip e lampioni, diversi da una parte all'altra.
		const float L = i % 2 ? -1.f : 1.f;
		Schiera(TEXT("imp_torre"), FTransform(FVector(Da + 230.f, L * 1180.f, 0.f)));
		Schiera(TEXT("imp_torre"), FTransform(FRotator(0.f, 70.f, 0.f), FVector(Da + 610.f, L * 1480.f, 0.f), FVector(0.8f, 0.8f, 1.25f)));
		Schiera(TEXT("imp_chip"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(Da + 260.f, -L * 1260.f, 0.f)));
		if (i != 2) { Schiera(TEXT("imp_torre"), FTransform(FRotator(0.f, 30.f, 0.f), FVector(Da + 640.f, -L * 1500.f, 0.f), FVector(0.7f, 0.7f, 0.9f))); }
		Schiera(TEXT("imp_resistenza"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(Da + 620.f, -L * 1120.f, 0.f)));
		for (const float Q : { 90.f, 710.f })
		{
			const FVector P(Da + Q, (Q < 400.f ? 1.f : -1.f) * 870.f, 0.f);
			Schiera(TEXT("imp_lampione"), FTransform(P));
			if (APointLight* Lume = Chiarore(P + FVector(0.f, P.Y > 0.f ? -60.f : 60.f, 330.f), Colori[i % 2], 5.f, 900.f)) { Lampioni.Add(Lume); }
		}
		Chiarore(FVector(Mezzo, 0.f, 900.f), FLinearColor(0.30f, 0.40f, 0.75f), 5.f, 1700.f);
		if (i < 4) { Chiarore(FVector(A + 250.f, 0.f, -300.f), Colori[(i + 1) % 2], 9.f, 900.f); }
	}
	for (int32 k = 0; k < 16; ++k)
	{
		const float X = 200.f + 400.f * k;
		Schiera(TEXT("imp_coperchio"), FTransform(FVector(X, 0.f, Tetto)));
		Schiera(TEXT("imp_sponda"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("imp_sponda"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 0.f, 0.f)));
	}
	for (int32 k = 0; k < 8; ++k) { Schiera(TEXT("imp_cavi"), FTransform(FVector(400.f + 800.f * k, -430.f, 1180.f))); Schiera(TEXT("imp_cavi"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(400.f + 800.f * k, 620.f, 1330.f))); }
	Pezzo(TEXT("imp_muro"), FVector(-30.f, 0.f, 0.f));
	Pezzo(TEXT("imp_muro"), FVector(Fine + 30.f, 0.f, 0.f));
	Forma(Cubo, FVector(Fine / 2.f, 0.f, -760.f), FVector(Fine + 400.f, 3800.f, 40.f), FLinearColor(0.01f, 0.01f, 0.012f));
	for (const float Lato : { -1.f, 1.f })
	{
		Solido(FVector(Fine / 2.f, Lato * (Meta + 60.f), 700.f), FVector(Fine + 200.f, 60.f, 3000.f));
		Solido(FVector(Fine / 2.f + Lato * (Fine / 2.f + 20.f), 0.f, 700.f), FVector(60.f, 2.f * Meta + 200.f, 3000.f));
	}

	// Ponti, pulsanti, strade.
	for (int32 i = 0; i < 4; ++i)
	{
		FPonte P;
		P.Cerniera = FVector(Termina(i) + 6.f, 0.f, 2.f);
		P.Circuito = i % 2;
		P.Braccio = Pezzo(P.Circuito ? TEXT("imp_braccio_b") : TEXT("imp_braccio_a"), P.Cerniera);
		P.Appoggio = Solido(P.Cerniera, FVector(530.f, 205.f, 20.f));
		if (P.Appoggio) { P.Appoggio->SetMobility(EComponentMobility::Movable); }
		P.Luce = Chiarore(P.Cerniera + FVector(250.f, 0.f, 160.f), Colori[P.Circuito], 0.f, 700.f);
		Schiera(TEXT("imp_rele"), FTransform(P.Cerniera + FVector(-150.f, 250.f, 0.f)));
		Solido(P.Cerniera + FVector(-150.f, 250.f, 160.f), FVector(260.f, 200.f, 320.f));
		Tutti.Append({ P.Braccio.Get(), P.Appoggio.Get(), P.Luce.Get() });
		Ponti.Add(P);
	}
	auto Tasto = [this](const FVector& Dove, int32 Circuito)
	{
		static const TCHAR* Nomi[] = { TEXT("imp_tasto_a"), TEXT("imp_tasto_b"), TEXT("imp_tasto_r") };
		FTasto T{ Dove, Circuito, Pezzo(Nomi[Circuito], Dove) };
		Pezzo(*(FString(Nomi[Circuito]) + TEXT("_ghiera")), Dove);
		Chiarore(Dove + FVector(0.f, 0.f, 90.f), Colori[Circuito], 2.5f, 260.f);
		Tutti.Add(T.Cupola);
		Tasti.Add(T);
	};
	Tasto(FVector(480.f, -260.f, 0.f), 0);
	for (int32 i = 1; i < 4; ++i) { Tasto(FVector(Inizio(i) + 410.f, 330.f, 0.f), 0); Tasto(FVector(Inizio(i) + 410.f, -330.f, 0.f), 1); }
	Tasto(FVector(Inizio(4) + 140.f, -420.f, 0.f), 1);
	Tasto(Tasto_R, Spegni);
	auto Strada = [this](float X, int32 Circuito, float Verso)
	{
		FStrada V;
		V.X = X; V.Circuito = Circuito; V.Verso = Verso;
		V.Pista = Pezzo(TEXT("imp_pista"), FVector(X, 0.f, 0.f));
		V.Luce = Chiarore(FVector(X, 0.f, 190.f), Colori[Circuito], 0.f, 950.f);
		Tutti.Append({ V.Pista.Get(), V.Luce.Get() });
		for (int32 k = 0; k < 2; ++k)
		{
			// Il pezzo guarda verso la Y negativa di Unreal.
			V.Auto[k] = Pezzo(TEXT("imp_faro"), FVector(X, 0.f, 5.f), Verso > 0.f ? 180.f : 0.f);
			V.Fari[k] = Chiarore(FVector(X, 0.f, 60.f), FLinearColor(1.f, 0.93f, 0.80f), 0.f, 420.f);
			Tutti.Append({ V.Auto[k].Get(), V.Fari[k].Get() });
		}
		Strade.Add(V);
	};
	Strada(Inizio(1) + 200.f, 0, 1.f); Strada(Inizio(1) + 620.f, 1, -1.f);
	Strada(Inizio(2) + 190.f, 1, 1.f); Strada(Inizio(2) + 620.f, 0, -1.f);
	Strada(Inizio(3) + 180.f, 0, -1.f); Strada(Inizio(3) + 620.f, 1, 1.f);

	// I guasti: un morsetto allentato, un fusibile da spingere in sede, una guaina bruciata.
	const FVector G0(Inizio(1) + 400.f, 720.f, 120.f), G1(Inizio(2) + 400.f, -700.f, 124.f), G2(Inizio(3) + 380.f, 690.f, 116.f);
	Schiera(TEXT("imp_chip"), FTransform(FRotator(90.f, 0.f, 90.f), G0 + FVector(0.f, 110.f, 130.f)));
	Pezzo(TEXT("guasto_morsetto"), G0, 90.f);
	Aria(EAria::Braci, 0.35f);
	Punto(G0, -FVector::RightVector, 3.f, TEXT("stringi il morsetto"), true);
	if (AStaticMeshActor* F = Pezzo(TEXT("imp_fusibile_b"), G1 + FVector(0.f, -56.f, 0.f))) { F->SetActorRotation(FRotationMatrix::MakeFromZX(FVector::RightVector, FVector::ForwardVector).Rotator()); F->SetActorLocation(G1 - FVector(0.f, 436.f, 0.f)); }
	Punto(G1, FVector::RightVector, 2.6f, TEXT("spingi il contatto in sede"), true);
	Bruciato = Pezzo(TEXT("imp_bruciato"), G2 + FVector(0.f, 40.f, 0.f));
	Forma(Cubo, G2 + FVector(0.f, 90.f, -40.f), FVector(420.f, 50.f, 230.f), FLinearColor(0.02f, 0.02f, 0.022f));
	Punto(G2, -FVector::RightVector, 2.8f, TEXT("strappa la guaina bruciata"), true);
	Compito(0, TEXT("Accendi le luci: stringi il morsetto"), TEXT("È sul secondo isolato, sulla parete di destra.|Pulsante arancione, poi il ponte. Attraversa le strade accese quando la scintilla è passata, vai alla parete di destra e tieni premuto E."));
	Compito(1, TEXT("Riaccendi la centralina: spingi il contatto"), TEXT("È sul terzo isolato, sulla parete di sinistra.|Ora funziona il pulsante blu, a sinistra: salici e passa il ponte. Bruno sfila i fusibili: se il ponte si alza, aspetta che lo rimetta.|Il contatto è vicino alla luce rossa, a sinistra: tieni premuto E."));
	Compito(2, TEXT("Libera la radio: strappa la guaina bruciata"), TEXT("È sul quarto isolato, sulla parete di destra.|Pulsante arancione, a destra, poi il ponte. Non restare fermo in vista: Bruno ti nota.|La guaina è vicino alla luce rossa, a destra: tieni premuto E."));

	for (int32 c = 0; c < 2; ++c)
	{
		Pezzo(TEXT("imp_sede"), FVector(Fus[c].X, Fus[c].Y, 0.f));
		Fusibili[c] = Pezzo(c ? TEXT("imp_fusibile_b") : TEXT("imp_fusibile_a"), Fus[c]);
		Chiarore(Fus[c] + FVector(0.f, -220.f, 330.f), Colori[c], 6.f, 520.f);
	}
	// Il tratteggio della strada vera: si accende solo quando tutto il resto tace.
	for (int32 k = 0; k < 6; ++k) { if (AStaticMeshActor* T = Pezzo(TEXT("imp_tratto"), FVector(5890.f + 88.f * k, 0.f, 1.f))) { T->SetActorScale3D(FVector(0.38f, 0.8f, 1.f)); T->SetActorHiddenInGame(true); Tratti.Add(T); } }
}

void AImpiantoGameMode::Cade()
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	if (Qui.Z > -170.f || Lui->InTrasporto()) { return; }
	// A corrente spenta i ponti non scendono piu: chi cade torna sull'ultimo isolato, dove c'e l'uscita.
	const int32 i = bSpento ? 4 : FMath::Clamp(FMath::FloorToInt32(Qui.X / Passo), 0, 4);
	const FVector A(Termina(i) - 270.f, FMath::Clamp(Qui.Y, -300.f, 100.f), 100.f);
	Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 520.f), FVector(Termina(i) + 700.f, 0.f, 120.f), 1.7f, TEXT("gancio"));
}

void AImpiantoGameMode::AggiornaTasti(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	for (FTasto& T : Tasti)
	{
		const float Largo = T.Circuito == Spegni ? 150.f : 105.f;
		const bool bOra = !Lui->InTrasporto() && Lui->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist2D(Qui, T.Posto) < Largo && Qui.Z < 160.f;
		if (bOra && !T.bSotto && !bSpento)
		{
			if (S) { S->Suona(TEXT("toc"), T.Posto, 0.9f, 0.05f, 1.3f); }
			Lui->Scossa(0.15f);
			if (T.Circuito == Spegni)
			{
				if (Riparati >= 3)
				{
					bSpento = true;
					TempoSpento = 0.f;
					Obiettivo.Empty();
					if (S) { S->Suona(TEXT("pulsante"), T.Posto, 1.f); }
				}
			}
			else if (Acceso != T.Circuito)
			{
				Acceso = T.Circuito;
				if (S) { S->Suona(TEXT("scintille"), T.Posto, 0.7f, 0.05f, 1.2f); }
				Effetti->Scintille(T.Posto + FVector(0.f, 0.f, 12.f), FVector::UpVector, 24);
				if (FMath::FloorToInt32(Qui.X / Passo) > Riparati) { Consiglia(TEXT("Il ponte non risponde: prima il guasto di questo isolato"), 7.f); }
				else if (!bInvita) { bInvita = true; Consiglia(TEXT("Il ponte è giù, ma sulle strade accese corrono le scintille"), 9.f); }
			}
		}
		T.bSotto = bOra;
		T.Giu = FMath::FInterpTo(T.Giu, bOra ? 11.f : 0.f, Delta, 16.f);
		if (T.Cupola) { T.Cupola->SetActorLocation(T.Posto - FVector(0.f, 0.f, T.Giu)); }
	}
}

void AImpiantoGameMode::AggiornaPonti(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	for (int32 i = 0; i < Ponti.Num(); ++i)
	{
		FPonte& P = Ponti[i];
		const bool bGiu = Corrente(P.Circuito) && i <= Riparati; // il ponte dopo risponde solo quando il guasto prima e a posto
		const float Prima = P.Alzato;
		// La corrente lo attira di scatto; la molla lo rialza piu piano, e si fa in tempo a saltare via.
		P.Alzato = FMath::FInterpConstantTo(P.Alzato, bGiu ? 0.f : 1.f, Delta, bGiu ? 3.2f : 1.1f);
		if (bGiu && Prima > 0.f && P.Alzato <= 0.f)
		{
			if (S) { S->Suona(TEXT("colpo_pistone"), P.Cerniera + FVector(500.f, 0.f, 0.f), 0.6f, 0.05f, 1.5f); }
			for (const float Y : { -55.f, 55.f }) { Effetti->Scintille(P.Cerniera + FVector(500.f, Y, -20.f), FVector(0.3f, 0.f, 1.f), 12); }
		}
		if (!bGiu && Prima <= 0.f && P.Alzato > 0.f && S) { S->Suona(TEXT("toc"), P.Cerniera, 0.8f, 0.05f, 0.7f); }
		const FRotator R(64.f * FMath::InterpEaseIn(0.f, 1.f, P.Alzato, 1.6f), 0.f, 0.f);
		if (P.Braccio) { P.Braccio->SetActorRotation(R); }
		if (P.Appoggio) { P.Appoggio->SetActorLocationAndRotation(P.Cerniera + R.RotateVector(FVector(258.f, 0.f, -10.f)), R); }
		if (P.Luce) { P.Luce->PointLightComponent->SetIntensity(FMath::FInterpTo(P.Luce->PointLightComponent->Intensity, bGiu ? 9.f : 0.f, Delta, 7.f)); }
	}
}

void AImpiantoGameMode::AggiornaStrade(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	float Vicino = 0.f;
	for (int32 i = 0; i < Strade.Num(); ++i)
	{
		FStrada& V = Strade[i];
		const bool bOra = Corrente(V.Circuito);
		V.Acceso = FMath::FInterpConstantTo(V.Acceso, bOra ? 1.f : 0.f, Delta, bOra ? 2.5f : 5.f);
		const float Trema = 0.92f + 0.08f * FMath::Sin(37.f * Ora + 5.f * i) * FMath::Sin(23.f * Ora);
		if (V.Pista) { Scalda(V.Pista, V.Circuito == 0 ? 0.42f * V.Acceso * Trema : 0.f); }
		if (V.Luce) { V.Luce->PointLightComponent->SetIntensity((V.Circuito == 0 ? 9.f : 20.f) * V.Acceso * Trema); }
		if (V.Acceso > 0.f) { Vicino = FMath::Max(Vicino, 1.f - FMath::Abs(Qui.X - V.X) / 700.f); }
		for (int32 k = 0; k < 2; ++k)
		{
			const float Lunga = 2.f * Meta + 200.f, Y = V.Verso * (FMath::Fmod(Velocita * Ora + 0.5f * Lunga * k + 310.f * i, Lunga) - Lunga / 2.f);
			const FVector Dove(V.X, Y, 5.f);
			const bool bCorre = V.Acceso > 0.95f;
			if (V.Auto[k]) { V.Auto[k]->SetActorHiddenInGame(!bCorre); V.Auto[k]->SetActorLocation(Dove); }
			if (V.Fari[k]) { V.Fari[k]->PointLightComponent->SetIntensity(bCorre ? 6.f : 0.f); V.Fari[k]->SetActorLocation(Dove + FVector(0.f, 130.f * V.Verso, 50.f)); }
			if (bCorre && FMath::FRand() < 5.f * Delta) { Effetti->Scintille(Dove - FVector(0.f, 80.f * V.Verso, 0.f), FVector(0.f, -V.Verso, 0.6f), 3); }
			if (bCorre && !Lui->InTrasporto() && !Lui->StaRiparando() && FMath::Abs(Qui.X - V.X) < 82.f && FMath::Abs(Qui.Y - Y) < 100.f && Qui.Z < 135.f)
			{
				// La scossa lo ributta da dove veniva: di qua dalla strada.
				const float Lato = Lui->GetVelocity().X < 0.f ? 1.f : -1.f;
				FVector A(V.X + Lato * 170.f, FMath::Clamp(Qui.Y, -560.f, 560.f), 100.f);
				const int32 Dove_ = FMath::Clamp(FMath::FloorToInt32(V.X / Passo), 0, 4);
				A.X = FMath::Clamp(A.X, Inizio(Dove_) + 70.f, Termina(Dove_) - 70.f);
				if (S) { S->Suona(TEXT("scintille"), Qui, 1.f, 0.05f, 0.8f); }
				Effetti->Scintille(Qui, FVector::UpVector, 60);
				Lui->Lampo(0.5f);
				Lui->Batti();
				Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 210.f), Dove, 1.1f, TEXT("gancio"));
				if (++Colpi == 1) { Di(TEXT("ELIA: Ahi! Fari. Hanno la forma dei fari."), 2.f); }
			}
		}
	}
	if (Ronzio) { Ronzio->SetVolumeMultiplier(0.55f * FMath::Max(0.f, Vicino)); Ronzio->SetPitchMultiplier(Acceso == 1 ? 2.2f : 1.7f); }
}

// Bruno apre la scatola e prova i fusibili uno a uno: quando sfila quello acceso, tutto si spegne e i ponti si alzano.
void AImpiantoGameMode::AggiornaBruno(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	if (TempoBruno < 0.f)
	{
		if (Qui.X < Inizio(2) + 60.f) { return; }
		TempoBruno = 0.f;
		if (S) { S->Suona(TEXT("svita"), Fus[0] + FVector(0.f, 0.f, 1200.f), 1.f, 0.f, 0.7f); }
		Lui->Scossa(0.5f);
		Giorno = Faro(FVector(2700.f, 500.f, 3800.f), FVector(3350.f, 300.f, 0.f), FLinearColor(1.f, 0.95f, 0.85f), 0.f, 24.f, 5600.f, 4.f);
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		Caccia = FVector(3250.f, 1000.f, 1500.f);
		Recita({ { 1.6f, TEXT("BRUNO: Vediamo i fusibili. Uno alla volta.") } });
	}
	TempoBruno += Delta;
	const float Apre = FMath::SmoothStep(0.8f, 3.2f, TempoBruno);
	if (const TObjectPtr<UInstancedStaticMeshComponent>* Su = Schiere.Find(TEXT("imp_coperchio"))) { if (*Su) { (*Su)->SetWorldLocation(FVector(-900.f * Apre, 4200.f * Apre, 500.f * Apre)); } }
	const bool bVia = Riparati >= 3 || bSpento;
	if (Giorno) { Giorno->SpotLightComponent->SetIntensity(1700.f * Apre * (bSpento ? 0.f : 1.f)); }
	if (!Bruno) { return; }

	// Nove secondi: tasta, afferra, sfila, guarda, rimette.
	const float Prima = TempoGiro;
	if (TempoBruno > 4.f && !bVia) { TempoGiro += Delta; }
	if (TempoGiro >= GiroBruno) { TempoGiro -= GiroBruno; }
	const float T = TempoGiro;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	if (T < 3.8f && Acceso >= 0) { InMano = Acceso; } // sceglie sempre quello che scotta
	if (Passa(4.4f)) { if (S) { S->Suona(TEXT("scintille"), Fus[InMano], 0.7f, 0.05f, 1.5f); } Lui->Scossa(0.25f); }
	const float Tira = bVia ? 0.f : FMath::SmoothStep(5.4f, 6.2f, T) * (1.f - FMath::SmoothStep(8.f, 8.7f, T));
	const float Balla = !bVia && T > 4.4f && T < 5.4f ? 1.f : 0.f;
	const bool bEra = bSfilato;
	bSfilato = Tira > 0.12f && InMano == Acceso;
	if (bSfilato != bEra && S) { S->Suona(bSfilato ? TEXT("pulsante") : TEXT("riparato"), Fus[InMano], 0.7f, 0.f, bSfilato ? 1.4f : 0.8f); }
	for (int32 c = 0; c < 2; ++c)
	{
		if (Fusibili[c]) { Fusibili[c]->SetActorLocationAndRotation(Fus[c] + FVector(0.f, 0.f, c == InMano ? 620.f * Tira : 0.f), FRotator(c == InMano ? 5.f * Balla * FMath::Sin(41.f * Ora) + 16.f * Tira : 0.f, 0.f, c == InMano ? 4.f * Balla * FMath::Sin(33.f * Ora) : 0.f)); }
	}

	// Chi resta fermo in vista troppo a lungo viene notato, e le dita cambiano idea.
	const bool bInVista = !bVia && TempoBruno > 6.f && Qui.X > Inizio(2) - 60.f && Qui.X < Termina(3) && !Lui->StaRiparando() && !Lui->InTrasporto();
	TempoFermo = bInVista && Lui->GetVelocity().Size() < 60.f ? TempoFermo + Delta : FMath::Max(0.f, TempoFermo - 2.f * Delta);
	const bool bPrende = TempoFermo > 3.5f && Tira < 0.05f;
	const FVector Sopra = Fus[InMano] + FVector(0.f, 0.f, 420.f + 620.f * Tira);
	const FVector Meta_ = bVia ? FVector(3250.f, 1500.f, 2600.f) : bPrende ? Qui + FVector(0.f, 0.f, 70.f) : T < 3.f ? FMath::Lerp(Fus[0], Fus[1], 0.5f + 0.5f * FMath::Sin(1.6f * T)) + FVector(0.f, 0.f, 560.f) : Sopra;
	Caccia = FMath::VInterpTo(Caccia, Meta_, Delta, bPrende ? 1.5f : 5.f);
	Bruno->Viso = FVector(3250.f, 1500.f, 2750.f);
	Bruno->Verso = FRotator(-62.f, -90.f, 0.f);
	Bruno->Osserva(TempoFermo > 1.5f ? Lui->Occhi() : Fus[InMano], TempoFermo > 1.5f);
	Bruno->Allunga(Caccia, FVector(0.f, 0.f, -1.f), 0.6f * Apre);
	Bruno->Stringi(T > 3.8f && T < 8.8f && !bPrende ? 0.85f : 0.3f, true);
	Bruno->SetActorHiddenInGame(TempoBruno < 1.2f || (bSpento && TempoSpento > 0.4f));
	if (bPrende && FVector::Dist(Caccia, Qui + FVector(0.f, 0.f, 70.f)) < 90.f)
	{
		TempoFermo = 0.f;
		const FVector A(Inizio(2) + 80.f, 0.f, 100.f);
		Di(TEXT("BRUNO (davanti): Fermo lì, che ti prendo."), 2.f);
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 620.f), Bruno->Viso, 2.4f, TEXT("gancio"));
	}
	if (TempoBruno > 9.f && TempoBruno - Delta <= 9.f) { Di(TEXT("BRUNO: Questo? No. Questo? Nemmeno."), 2.5f); }
}

void AImpiantoGameMode::Riparato(int32 Quale)
{
	const USuoni* S = USuoni::Di(this);
	if (S) { S->Suona(TEXT("scintille"), Punti[Quale], 0.8f, 0.05f, 1.3f); }
	if (Quale == 0)
	{
		for (int32 i = 0; i < Lampioni.Num(); ++i) { Lampioni[i]->PointLightComponent->SetIntensity(11.f); }
		Recita({ { 0.8f, TEXT("ELIA: Le luci. Adesso si vede la strada.") }, { 1.2f, TEXT("VERA: La strada la conoscevo a memoria.") } });
	}
	else if (Quale == 1) { Recita({ { 0.8f, TEXT("SARA: La centralina ha ancora in memoria l'ultimo errore.") }, { 0.5f, TEXT("BRUNO: Cancellalo.") }, { 0.9f, TEXT("SARA: Prima lo leggo.") } }); }
	else { if (Bruciato) { Bruciato->SetActorHiddenInGame(true); } }
	if (Riparati >= 3)
	{
		TempoRadio = 0.f;
		Adesso(TEXT("Spegni la radio, in fondo"), TEXT("La voce viene dall'ultimo isolato.|Pulsante blu, a sinistra, poi l'ultimo ponte: al centro c'è un pulsante rosso. Salici sopra."));
		Recita({ { 1.5f, TEXT("RADIO: Incidente nella notte sulla statale. Il motore si sarebbe spento all'improvviso.") }, { 0.4f, TEXT("ELIA: Spegnila.") }, { 0.4f, TEXT("RADIO: Sull'auto era stata eseguita di recente una riparazione.") }, { 0.2f, TEXT("ELIA: Spegnila!") } });
	}
}

void AImpiantoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Ponti.Num() || !Lui) { return; }
	Ora += DeltaSeconds;
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaTasti(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
	AggiornaPonti(DeltaSeconds);
	AggiornaStrade(DeltaSeconds);
	if (!InPassaggio()) { Cade(); }

	const USuoni* S = USuoni::Di(this);
	if (TempoRadio >= 0.f && !bSpento)
	{
		// La radio riempie tutto: fruscio che cresce, luci che pulsano.
		TempoRadio += DeltaSeconds;
		if (Radio) { Radio->SetVolumeMultiplier(0.35f * FMath::Min(1.f, TempoRadio / 8.f)); Radio->SetPitchMultiplier(1.5f + 0.2f * FMath::Sin(2.f * Ora)); }
		for (int32 i = 0; i < Lampioni.Num(); ++i) { Lampioni[i]->PointLightComponent->SetIntensity(8.f + 6.f * FMath::Sin(4.f * Ora + 0.6f * i)); }
	}
	if (TempoSpento < 0.f) { return; }
	const float Prima = TempoSpento;
	TempoSpento += DeltaSeconds;
	if (Radio) { Radio->SetVolumeMultiplier(0.f); }
	for (APointLight* L : Lampioni) { L->PointLightComponent->SetIntensity(FMath::Max(0.f, L->PointLightComponent->Intensity - 40.f * DeltaSeconds)); }
	// Un silenzio, poi il tratteggio di mezzeria si accende un pezzo alla volta.
	for (int32 k = 0; k < Tratti.Num(); ++k)
	{
		const float Q = 3.f + 0.45f * k;
		if (Prima < Q && TempoSpento >= Q)
		{
			Tratti[k]->SetActorHiddenInGame(false);
			if (k % 2 == 0) { Chiarore(Tratti[k]->GetActorLocation() + FVector(0.f, 0.f, 70.f), FLinearColor(1.f, 0.95f, 0.85f), 4.f, 420.f); }
			if (S) { S->Suona(TEXT("toc"), Tratti[k]->GetActorLocation(), 0.35f, 0.f, 1.8f); }
		}
	}
	if (Prima < 2.f && TempoSpento >= 2.f)
	{
		Recita({ { 0.6f, TEXT("SARA: Ho trovato la fattura. Distribuzione. Firmata da Elia, tre anni fa.") }, { 0.9f, TEXT("BRUNO: Rimettila dov'era. Facciamo un giro e la riconsegniamo.") }, { 1.4f, TEXT("ELIA: Ho firmato io. E la dinamometrica era ancora nella custodia.") } });
	}
	if (TempoSpento > 6.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_acciaio"), Uscita, 0.f);
		Adesso(TEXT("Segui la strada vera"), TEXT("Spento tutto, resta accesa solo la mezzeria.|Segui i tratti bianchi fino alla parete: accostati all'apertura e tieni premuto E."));
		Chiarore(Uscita + FVector(-150.f, 0.f, 70.f), FLinearColor(1.f, 0.72f, 0.42f), 6.f, 520.f);
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/f1_radio"));
	}
}
