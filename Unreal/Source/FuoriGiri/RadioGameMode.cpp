#include "RadioGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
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
	constexpr float InizioBarre = 800.f;
	constexpr float FineBarre = 2400.f;
	constexpr float InizioAlto = 3200.f;
	constexpr float Fine = 5400.f;
	constexpr float Piano = 560.f;       // il pavimento di sopra
	constexpr float Meta = 680.f;
	constexpr float Bassa = -270.f;      // dove sta una colonna scesa: sotto c'e solo fruscio
	constexpr float VelocitaOnda = 540.f;
	constexpr float OgniGiro = 15.f;     // ogni quanto Bruno cambia stazione
	const float Durate[] = { 0.61209f, 0.50f, 0.72286f }; // secondi per battuta: misurati sui brani veri (Strumenti/crea_musica.py)
	const FLinearColor Tinte[] = { FLinearColor(1.f, 0.60f, 0.22f), FLinearColor(0.35f, 0.75f, 1.f), FLinearColor(0.55f, 1.f, 0.45f) };
	const FLinearColor Calda(1.f, 0.72f, 0.42f);
	const FVector Altoparlante(2800.f, 0.f, 2.f);
	const FVector Pomello(Fine + 10.f, 0.f, 1330.f);
	const FVector Uscita(Fine - 34.f, -430.f, Piano + 107.f); // di fianco alla manopola, che al centro la coprirebbe
	// Su ogni fila c'e sempre almeno una colonna su per lato: ogni due battute quella giu si sposta.
	bool Su(int32 i, int32 j, int32 Passo) { return (i + j + Passo) % 3 != 0; }
}

void ARadioGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(140.f, 0.f, 100.f)));
}

void ARadioGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.2f);
		Fruscio = S->Ciclo(TEXT("ciclo_vapore"), 0.f);
	}
	Sintonizza();
	Adesso(TEXT("Attraversa a tempo"), TEXT("Le colonne scendono a tempo di musica.|Quella che trema sta per scendere: passa sulle vicine. Quando Bruno cambia stazione cambia anche il ritmo."));
	Consiglia(TEXT("Ascolta il ritmo: la colonna che trema sta per scendere"), 10.f);
	Recita({ { 2.f, TEXT("ELIA: La radio. È qui dentro che cercava quella canzone.") }, { 1.2f, TEXT("BRUNO: Non prende niente, 'sta radio.") } });
}

void ARadioGameMode::Costruisci()
{
	auto Basetta = [this](float Da, float A, float Z) { for (float X = Da + 200.f; X < A; X += 400.f) { Schiera(*FString::Printf(TEXT("imp_basetta_%d"), FMath::RoundToInt32(X / 400.f) % 2), FTransform(FVector(X, 0.f, Z))); } Solido(FVector((Da + A) / 2.f, 0.f, Z - 55.f), FVector(A - Da, 3600.f, 110.f)); };
	Basetta(0.f, InizioBarre, 0.f);
	Basetta(FineBarre, InizioAlto, 0.f);
	Basetta(InizioAlto, 5600.f, Piano);
	Forma(Cubo, FVector(InizioAlto + 30.f, 0.f, Piano / 2.f - 60.f), FVector(60.f, 3600.f, Piano - 20.f), FLinearColor(0.03f, 0.03f, 0.035f));
	for (int32 k = 0; k < 14; ++k)
	{
		const float X = 200.f + 400.f * k;
		Schiera(TEXT("imp_coperchio"), FTransform(FVector(X, 0.f, 2300.f)));
		for (const float G : { 0.f, 180.f }) { Schiera(TEXT("imp_sponda"), FTransform(FRotator(0.f, G, 0.f), FVector(X, 0.f, 0.f))); Schiera(TEXT("imp_sponda"), FTransform(FRotator(0.f, G, 0.f), FVector(X, 0.f, 1100.f))); }
	}
	for (int32 k = 0; k < 7; ++k) { Schiera(TEXT("imp_cavi"), FTransform(FVector(400.f + 800.f * k, k % 2 ? 900.f : -900.f, 1750.f))); }
	for (const float X : { 260.f, 620.f }) { Schiera(TEXT("imp_torre"), FTransform(FVector(X, 1200.f, 0.f))); Schiera(TEXT("imp_torre"), FTransform(FRotator(0.f, 55.f, 0.f), FVector(X + 60.f, -1240.f, 0.f))); }
	for (const float X : { 3500.f, 4150.f, 4800.f }) { Schiera(TEXT("imp_chip"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(X, 1150.f, Piano))); Schiera(TEXT("imp_torre"), FTransform(FRotator(0.f, 40.f, 0.f), FVector(X + 150.f, -1250.f, Piano), FVector(0.9f, 0.9f, 0.8f))); }
	for (const float Z : { 0.f, 1100.f }) { Pezzo(TEXT("imp_muro"), FVector(-30.f, 0.f, Z)); Pezzo(TEXT("imp_muro"), FVector(Fine + 40.f, 0.f, Z)); }
	for (const float Lato : { -1.f, 1.f })
	{
		Solido(FVector(Fine / 2.f, Lato * (Meta + 40.f), 900.f), FVector(Fine + 200.f, 60.f, 3600.f));
		Solido(FVector(Fine / 2.f + Lato * (Fine / 2.f + 10.f), 0.f, 900.f), FVector(60.f, 2.f * Meta + 200.f, 3600.f));
	}

	// Le dodici colonne: verdi in basso, ambra, rosse verso la fine, come su un vero indicatore.
	for (int32 i = 0; i < 4; ++i)
	{
		for (int32 j = 0; j < 3; ++j)
		{
			const FVector P(InizioBarre + 200.f + 400.f * i, 400.f * (j - 1), Su(i, j, 0) ? 0.f : Bassa);
			Barre.Add(Pezzo(TEXT("rad_barra"), P));
			AStaticMeshActor* A = Solido(P - FVector(0.f, 0.f, 200.f), FVector(396.f, 396.f, 400.f));
			if (A) { A->SetMobility(EComponentMobility::Movable); }
			Appoggi.Add(A);
			Quote.Add(P.Z);
			LuciBarre.Add(Chiarore(P + FVector(0.f, 0.f, 110.f), i < 2 ? FLinearColor(0.35f, 1.f, 0.45f) : i == 2 ? FLinearColor(1.f, 0.72f, 0.2f) : FLinearColor(1.f, 0.2f, 0.1f), 5.f, 420.f));
		}
	}

	Pezzo(TEXT("rad_cestello"), Altoparlante);
	Cono = Pezzo(TEXT("rad_cono"), Altoparlante);
	for (const float Y : { -520.f, 520.f }) { Pulsano.Add(Chiarore(FVector(2800.f, Y, 260.f), Tinte[0], 24.f, 900.f)); }
	Pulsano.Add(Chiarore(FVector(400.f, 0.f, 420.f), Tinte[0], 26.f, 1100.f));
	Pulsano.Add(Chiarore(FVector(1600.f, 0.f, 700.f), Tinte[0], 26.f, 1500.f));
	for (const float X : { 3600.f, 4400.f, 5100.f }) { Pulsano.Add(Chiarore(FVector(X, 0.f, Piano + 460.f), Tinte[0], 28.f, 1200.f)); }
	// Luce che non pulsa: fa leggere legno, saldature e metallo anche tra una battuta e l'altra.
	for (const float X : { 300.f, 1500.f, 2700.f }) { Faro(FVector(X - 300.f, 900.f, 1100.f), FVector(X + 200.f, -100.f, 0.f), Calda, 2600.f, 46.f, 2600.f, 0.5f); }
	for (const float X : { 3700.f, 4700.f }) { Faro(FVector(X - 200.f, 700.f, Piano + 900.f), FVector(X + 250.f, -100.f, Piano), FLinearColor(0.62f, 0.76f, 1.f), 2200.f, 46.f, 2200.f, 0.5f); }
	Faro(FVector(3900.f, -500.f, 2100.f), Pomello, FLinearColor(1.f, 0.93f, 0.82f), 1500.f, 26.f, 3400.f, 2.f);

	Manopola = Pezzo(TEXT("rad_manopola"), Pomello);
	Pezzo(TEXT("rad_scala"), Pomello + FVector(-20.f, 0.f, 800.f));
	Lancetta = Pezzo(TEXT("rad_lancetta"), Pomello + FVector(-50.f, 0.f, 800.f));
	for (int32 k = 0; k < 4; ++k)
	{
		Onde.Add(Pezzo(TEXT("rad_onda"), FVector(Fine, 0.f, Piano)));
		LuciOnde.Add(Chiarore(FVector(Fine, 0.f, Piano + 60.f), Calda, 0.f, 520.f));
		Partite.Add(-99.f);
	}

	const FVector G0(2640.f, 640.f, 120.f), G1(3850.f, -620.f, Piano + 124.f), G2(4650.f, 610.f, Piano + 122.f);
	Pezzo(TEXT("guasto_cestello"), G0, 90.f);
	Aria(EAria::Vapore, 0.4f);
	Punto(G0, -FVector::RightVector, 3.f, TEXT("stringi il cestello"), true);
	if (AStaticMeshActor* F = Pezzo(TEXT("imp_fusibile_a"), G1 - FVector(0.f, 436.f, 0.f))) { F->SetActorRotation(FRotationMatrix::MakeFromZX(FVector::RightVector, FVector::ForwardVector).Rotator()); }
	Punto(G1, FVector::RightVector, 2.6f, TEXT("spingi il condensatore in sede"), true);
	Nastro = Pezzo(TEXT("rad_nastro"), G2 + FVector(0.f, 62.f, 0.f), 0.f);
	if (Nastro) { Nastro->SetActorRotation(FRotator(0.f, 180.f, 0.f)); }
	Forma(Cubo, G2 + FVector(0.f, 95.f, -20.f), FVector(300.f, 40.f, 280.f), FLinearColor(0.03f, 0.03f, 0.035f));
	Punto(G2, -FVector::RightVector, 3.f, TEXT("libera il nastro"), true);
	Compito(0, TEXT("Stringi il cestello dell'altoparlante"), TEXT("L'altoparlante balla: così il basso non spinge.|È sulla destra, accanto all'altoparlante: luce rossa, tieni premuto E."));
	Compito(1, TEXT("Spingi il condensatore in sede"), TEXT("È di sopra, sulla parete di sinistra.|Le onde corrono verso di te: saltale, poi vai alla luce rossa a sinistra e tieni premuto E."));
	Compito(2, TEXT("Libera il nastro"), TEXT("È più avanti, sulla parete di destra.|Salta le onde e raggiungi la luce rossa a destra: tieni premuto E finché il nastro si stacca."));
	Sbarra(1, FVector(4270.f, 0.f, Piano + 300.f), FVector(50.f, 1360.f, 600.f), TEXT("il condensatore scarica: prima rimettilo in sede"), false, true);
}

// La stazione parte dal punto giusto della battuta: cosi musica e colonne vanno insieme senza salti.
void ARadioGameMode::Sintonizza()
{
	const USuoni* S = USuoni::Di(this);
	if (Musica) { Musica->FadeOut(0.25f, 0.f); Musica = nullptr; }
	if (!S) { return; }
	if (TempoFine >= 0.f) { Musica = S->Ciclo(TEXT("canzone_vera"), 0.75f); return; } // intera, tutta attorno
	Musica = S->Ciclo(*FString::Printf(TEXT("ciclo_radio_%d"), Stazione), 0.f, &Altoparlante);
	if (Musica) { Musica->Play((FMath::Fmod(Battute, 4.f) + 4.f * FMath::RandRange(0, 7)) * Durate[Stazione]); }
}

// Il tempo. Tutto il resto lo segue: le colonne, il basso e le luci battono sulla musica.
void ARadioGameMode::AggiornaRitmo(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Elia()->GetActorLocation();
	Prima = Battute;
	const bool bFine = TempoFine >= 0.f;
	Battute += Delta / Durate[bFine ? 0 : Stazione];
	const int32 B = FMath::FloorToInt32(Battute);
	if (B != FMath::FloorToInt32(Prima) && S && !bFine)
	{
		// Un ticchettio leggero sotto la musica: chi ha perso il tempo lo ritrova.
		S->Suona(TEXT("tic"), Qui + FVector(300.f, 0.f, 100.f), 0.16f, 0.03f, B % 2 ? 1.f : 0.8f);
		if (B % 4 == 0) { S->Suona(TEXT("basso"), Altoparlante, 0.8f, 0.02f, Stazione == 1 ? 1.15f : 1.f); }
	}
	if (Musica && !bFine)
	{
		// Viene sempre dall'altoparlante, ma si sente ovunque: il punto non si allontana piu di nove metri. A ogni guasto riparato e piu pulita.
		const FVector Verso = Altoparlante + FVector(0.f, 0.f, 80.f) - Qui;
		Musica->SetWorldLocation(Qui + Verso.GetClampedToMaxSize(900.f));
		Musica->SetVolumeMultiplier((0.44f + 0.12f * Riparati) * FMath::Square(1.f - Gira));
	}
	const float Colpo = FMath::Exp(-5.f * FMath::Frac(Battute)) * (B % 4 == 0 ? 1.f : 0.45f);
	for (APointLight* L : Pulsano) { L->PointLightComponent->SetIntensity(bFine ? 26.f : 18.f + 18.f * Colpo); L->PointLightComponent->SetLightColor(bFine ? Calda : Tinte[Stazione]); }
	if (Fruscio) { Fruscio->SetVolumeMultiplier(bFine ? 0.f : 0.12f - 0.03f * Riparati + 0.5f * Gira); }
}

void ARadioGameMode::AggiornaColonne(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Ora = GetWorld()->GetTimeSeconds();
	const int32 Passo = FMath::FloorToInt32(Battute / 2.f);
	const float Dentro = FMath::Frac(Battute / 2.f); // da zero a uno nelle due battute
	for (int32 k = 0; k < Barre.Num(); ++k)
	{
		const int32 i = k / 3, j = k % 3;
		const bool bFine = TempoFine >= 0.f, bOra = bFine || Su(i, j, Passo), bScende = !bFine && bOra && !Su(i, j, Passo + 1) && Dentro > 0.5f;
		Quote[k] = FMath::FInterpConstantTo(Quote[k], bOra ? 0.f : Bassa, Delta, bOra ? 1500.f : 900.f);
		const float Trema = bScende ? 2.2f * FMath::Sin(52.f * Ora) : 0.f;
		const FVector P(InizioBarre + 200.f + 400.f * i, 400.f * (j - 1), Quote[k] + Trema);
		if (Barre[k]) { Barre[k]->SetActorLocation(P); }
		if (Appoggi[k]) { Appoggi[k]->SetActorLocation(FVector(P.X, P.Y, Quote[k] - 200.f)); }
		if (LuciBarre[k]) { LuciBarre[k]->SetActorLocation(P + FVector(0.f, 0.f, 110.f)); LuciBarre[k]->PointLightComponent->SetIntensity(bScende ? (FMath::Sin(30.f * Ora) > 0.f ? 14.f : 1.f) : bOra ? 7.f : 1.f); }
	}
	if (Qui.X > InizioBarre - 40.f && Qui.X < FineBarre + 20.f && Qui.Z < -45.f && !Lui->InTrasporto())
	{
		// Nel fruscio non si resta: un colpo di suono lo rimanda sul bordo piu vicino.
		const float X = Qui.X < 1700.f ? InizioBarre - 170.f : FineBarre + 130.f;
		const FVector A(X, FMath::Clamp(Qui.Y, -400.f, 400.f), 100.f);
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 460.f), FVector(X < 1000.f ? 1600.f : 2800.f, 0.f, 60.f), 1.5f, TEXT("basso"));
		if (++Cadute == 1) { Di(TEXT("ELIA: A tempo. Devo andare a tempo."), 2.f); }
	}
}

void ARadioGameMode::AggiornaCono(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const int32 B = FMath::FloorToInt32(Battute);
	const bool bBatte = B != FMath::FloorToInt32(Prima), bBasso = bBatte && B % 4 == 0 && (TempoFine < 0.f || Qui.Z < Piano); // alla fine spinge ancora chi e tornato di sotto
	if (bBatte) { VaMolla += bBasso ? (Riparati ? 520.f : 210.f) : 130.f; }
	VaMolla += (-900.f * Molla - 13.f * VaMolla) * Delta;
	Molla = FMath::Clamp(Molla + VaMolla * Delta, -16.f, 22.f);
	if (Cono) { Cono->SetActorLocation(Altoparlante + FVector(0.f, 0.f, Molla)); }
	if (bBasso)
	{
		for (int32 k = 0; k < 10; ++k) { const float A = 0.628f * k; Effetti->Sbuffo(Altoparlante + FVector(230.f * FMath::Cos(A), 230.f * FMath::Sin(A), 20.f), FVector(120.f * FMath::Cos(A), 120.f * FMath::Sin(A), 150.f), 40.f, 0.8f, 0.22f); }
		UCharacterMovementComponent* Mov = Lui->GetCharacterMovement();
		if (TempoFine >= 0.f) { Consiglia(TEXT("Mettiti sull'altoparlante: il basso ti riporta di sopra"), 3.f); }
		if (Riparati == 0 && FVector::Dist2D(Qui, Altoparlante) < 265.f && Qui.Z < 300.f) { Consiglia(TEXT("Il cestello balla: il basso non spinge"), 4.f); }
		if (Riparati > 0 && FVector::Dist2D(Qui, Altoparlante) < 265.f && Mov->IsMovingOnGround() && !Lui->InTrasporto())
		{
			const float Alto = Piano + 330.f;
			Lui->LaunchCharacter(FVector(120.f, 0.f, FMath::Sqrt(2.f * FMath::Abs(Mov->GetGravityZ()) * Alto)), false, true);
			Lui->Scossa(0.6f);
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), Qui, 0.8f, 0.05f, 1.2f); }
		}
	}
}

void ARadioGameMode::AggiornaOnde(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const int32 B = FMath::FloorToInt32(Battute);
	// Un'onda ogni quattro battute, ma solo quando c'e qualcuno di sopra.
	if (B != FMath::FloorToInt32(Prima) && B % 4 == 2 && TempoFine < 0.f && Qui.Z > Piano)
	{
		for (int32 k = 0; k < Onde.Num(); ++k) { if (Partite[k] < 0.f) { Partite[k] = 0.f; if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("basso"), FVector(Fine, 0.f, Piano), 0.6f, 0.03f, 1.6f); } break; } }
	}
	for (int32 k = 0; k < Onde.Num(); ++k)
	{
		if (Partite[k] >= 0.f) { Partite[k] += Delta; }
		const float X = Fine - 60.f - VelocitaOnda * Partite[k];
		if (X < InizioAlto + 40.f) { Partite[k] = -99.f; }
		const bool bViva = Partite[k] >= 0.f;
		const float Alta = FMath::Min(1.f, Partite[k] / 0.4f) * FMath::Clamp((X - InizioAlto) / 300.f, 0.f, 1.f);
		if (Onde[k]) { Onde[k]->SetActorHiddenInGame(!bViva); if (bViva) { Onde[k]->SetActorLocation(FVector(X, 0.f, Piano)); Onde[k]->SetActorScale3D(FVector(1.f, 1.f, FMath::Max(0.05f, Alta) * (1.f + 0.15f * FMath::Sin(20.f * Partite[k])))); } }
		if (LuciOnde[k]) { LuciOnde[k]->SetActorLocation(FVector(X, FMath::Clamp(Qui.Y, -400.f, 400.f), Piano + 50.f)); LuciOnde[k]->PointLightComponent->SetIntensity(bViva ? 7.f * Alta : 0.f); }
		if (bViva && Alta > 0.6f && !Lui->InTrasporto() && !Lui->StaRiparando() && FMath::Abs(Qui.X - X) < 48.f && Qui.Z < Piano + 122.f && Qui.Z > Piano)
		{
			const FVector A(FMath::Max(InizioAlto + 150.f, Qui.X - 520.f), FMath::Clamp(Qui.Y, -500.f, 500.f), Piano + 100.f);
			Lui->Batti();
			Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 190.f), FVector(X, Qui.Y, Piano + 60.f), 1.1f, TEXT("basso"));
			Partite[k] = -99.f;
		}
	}
}

// Dal foro della manopola si vedono le dita di Bruno: girano, il fruscio copre tutto, e la stazione cambia.
void ARadioGameMode::AggiornaBruno(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	if (!Bruno) { Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f); if (!Bruno) { return; } Bruno->bOccupato = true; }
	const float Era = TempoGiro;
	TempoGiro += Delta;
	const bool bFine = TempoFine >= 0.f;
	if (!bFine && TempoGiro >= OgniGiro) { TempoGiro = 0.f; }
	const float T = TempoGiro, Tocca = bFine ? FMath::SmoothStep(0.f, 1.f, 1.f - TempoFine / 3.f) : FMath::SmoothStep(8.5f, 10.f, T) * (1.f - FMath::SmoothStep(13.4f, 14.6f, T));
	const bool bGira = !bFine && T > 10.4f && T < 13.f;
	Gira = FMath::FInterpTo(Gira, bGira ? 1.f : 0.f, Delta, 6.f);
	if (Gira < 0.02f) { Gira = 0.f; }
	if (Era < 10.4f && T >= 10.4f && !bFine) { if (S) { S->Suona(TEXT("sintonia"), Pomello, 0.9f, 0.03f); } Lui->Scossa(0.25f); }
	if (Era < 11.8f && T >= 11.8f && !bFine)
	{
		Stazione = (Stazione + 1) % 3;
		Sintonizza();
		if (++Giri == 1) { Di(TEXT("ELIA: Ha cambiato stazione. È cambiato il tempo."), 2.f); }
		else if (Giri == 3) { Di(TEXT("BRUNO: Solo fruscio. Aspetta, aspetta."), 2.f); }
	}
	Sfasa = FMath::FInterpConstantTo(Sfasa, bGira ? 1.f : 0.f, Delta, 1.2f);
	Angolo += (bGira ? 38.f : 0.f) * Delta;
	if (Manopola) { Manopola->SetActorRotation(FRotator(0.f, 0.f, Angolo)); }
	if (Lancetta) { Lancetta->SetActorLocation(Pomello + FVector(-50.f, 1000.f * FMath::Sin(FMath::DegreesToRadians(Angolo) * 0.9f) + 14.f * Gira * FMath::Sin(17.f * T), 800.f)); }
	const FRotator Rota(0.f, 0.f, Angolo);
	Bruno->SetActorHiddenInGame(Tocca <= 0.01f);
	Bruno->Viso = Pomello + FVector(-900.f, 1900.f, 1900.f);
	Bruno->Verso = FRotator(-30.f, -90.f, 0.f);
	Bruno->Osserva(Pomello, false);
	Bruno->Allunga(FMath::Lerp(Pomello + FVector(-500.f, 1300.f, 700.f), Pomello + FVector(-330.f, 0.f, 0.f) + Rota.RotateVector(FVector(0.f, 330.f, 330.f)), Tocca), FVector(1.f, 0.f, -0.2f), FMath::Max(0.05f, Tocca));
	Bruno->Stringi(0.45f + 0.2f * Tocca, true);
}

bool ARadioGameMode::Attivo(int32 Quale) const
{
	const AEliaCharacter* Lui = Elia();
	if (!Lui) { return false; }
	return Quale == 0 ? Lui->GetActorLocation().X > 2250.f : Quale == 1 ? Lui->GetActorLocation().Z > Piano : true;
}

void ARadioGameMode::Riparato(int32 Quale)
{
	if (Quale == 2 && Nastro) { Nastro->SetActorHiddenInGame(true); }
	if (Riparati == 1) { Di(TEXT("RADIO: Piove su tutta la statale. Si raccomanda prudenza."), 3.f); Adesso(TEXT("Sali sull'altoparlante e aspetta il basso"), TEXT("Il cestello è fermo: adesso il basso spinge davvero.|Mettiti al centro del cono e aspetta il colpo più forte, uno ogni quattro: ti lancia di sopra.")); }
	else if (Riparati == 2) { Di(TEXT("VERA: Questa la conosco. Alza, alza."), 3.f); }
	if (Riparati >= 3)
	{
		TempoFine = 0.f;
		Sintonizza();
		Obiettivo.Empty();
		Recita({ { 3.f, TEXT("BRUNO: Ecco. Questa mi piace.") }, { 2.5f, TEXT("VERA: La cantavo in macchina, da sola. Quando avevo paura.") }, { 2.f, TEXT("ELIA: È la canzone di quella sera.") } });
	}
}

void ARadioGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Barre.Num() || !Lui) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaRitmo(DeltaSeconds);
	AggiornaColonne(DeltaSeconds);
	AggiornaCono(DeltaSeconds);
	AggiornaOnde(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
	if (TempoFine < 0.f) { return; }
	TempoFine += DeltaSeconds;
	if (TempoFine > 9.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_acciaio"), Uscita, 0.f);
		Chiarore(Uscita + FVector(-160.f, 0.f, 70.f), FLinearColor(0.45f, 0.62f, 1.f), 7.f, 560.f);
		Adesso(TEXT("Segui la canzone"), TEXT("La canzone esce da un'apertura nella parete di fondo.|Vai dritto fino alla luce azzurra, accostati al bordo e tieni premuto E."));
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/a9_autostrada"));
	}
}
