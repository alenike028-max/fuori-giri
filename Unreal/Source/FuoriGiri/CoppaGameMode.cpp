#include "CoppaGameMode.h"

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
	constexpr float Lungo = 6000.f;
	constexpr float Meta = 1500.f;
	constexpr float Fondo = -260.f;
	constexpr float CimaParatia = 120.f;
	constexpr float CimaCosta = -45.f;
	constexpr float LatoCosta = 700.f;
	const float Paratie[] = { 1500.f, 3000.f, 4500.f };
	const FVector Pescante(3750.f, 0.f, 0.f);
	const FVector Foro(2200.f, -200.f, Fondo);
	const FVector Uscita(Lungo - 136.f, 200.f, Fondo + 107.f); // la parete di fondo e spessa piu di un metro: il bordo sta davanti
	const FLinearColor Ambra(1.f, 0.56f, 0.22f);
	const FLinearColor Freddo(0.45f, 0.62f, 0.85f);
}

void ACoppaGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(190.f, -LatoCosta, CimaCosta + 95.f)));
}

void ACoppaGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	Sicuro = FVector(190.f, -LatoCosta, CimaCosta + 95.f);
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.45f);
		SuonoLago = S->Ciclo(TEXT("ciclo_olio"), 0.06f);
		SuonoGorgo = S->Ciclo(TEXT("ciclo_olio"), 0.f, &Foro);
	}
	Adesso(TEXT("Avanza sulle costole, sopra l'olio"), TEXT("Le costole di metallo spuntano dal lago: resta su quelle.|Il Battito nuota e ascolta: cammina piano, tenendo CTRL, quando i cerchi si avvicinano."));
	Recita({ { 2.6f, TEXT("ELIA: La coppa. Tutto l'olio, prima o poi, finisce qui.") }, { 2.f, TEXT("ELIA: C'è qualcosa, là in mezzo. Fa i cerchi.") } });
}

void ACoppaGameMode::Costruisci()
{
	for (int32 k = 0; k < 15; ++k)
	{
		const float X = 200.f + 400.f * k;
		Schiera(TEXT("coppa_parete"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("coppa_parete"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 0.f, 0.f)));
		for (const float Lato : { -1.f, 1.f }) { Schiera(TEXT("coppa_costa"), FTransform(FVector(X, Lato * LatoCosta, 0.f))); }
		for (int32 j = 0; j < 8; ++j)
		{
			const float Y = -1400.f + 400.f * j;
			Schiera(TEXT("coppa_olio"), FTransform(FVector(X, Y, 0.f)));
			const bool bForo = FMath::IsNearlyEqual(X, Foro.X) && FMath::IsNearlyEqual(Y, Foro.Y);
			Schiera(bForo ? TEXT("coppa_foro") : (k + j) % 2 ? TEXT("coppa_fondo_1") : TEXT("coppa_fondo_0"), FTransform(FRotator(0.f, bForo ? 0.f : 90.f * ((k * 3 + j) % 4), 0.f), FVector(X, Y, 0.f)));
		}
	}
	for (const float Lato : { -1.f, 1.f }) { Solido(FVector(Lungo / 2.f, Lato * (Meta + 20.f), 300.f), FVector(Lungo + 200.f, 100.f, 1300.f)); Solido(FVector(Lungo / 2.f, Lato * LatoCosta, (CimaCosta + Fondo) / 2.f), FVector(Lungo, 270.f, CimaCosta - Fondo)); }
	for (const float X : { -40.f, Lungo + 40.f }) { Solido(FVector(X, 0.f, 300.f), FVector(100.f, 2.f * Meta, 1300.f)); }
	Solido(FVector(Lungo / 2.f, 0.f, Fondo - 25.f), FVector(Lungo, 2.f * Meta, 50.f));
	for (int32 j = 0; j < 8; ++j)
	{
		const float Y = -1400.f + 400.f * j;
		for (const float X : Paratie) { Schiera(TEXT("coppa_paratia"), FTransform(FVector(X, Y, 0.f))); }
		Schiera(TEXT("coppa_testa"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.f, Y, 0.f)));
		Schiera(TEXT("coppa_testa"), FTransform(FRotator(0.f, -90.f, 0.f), FVector(Lungo, Y, 0.f)));
	}
	for (const float X : Paratie) { Solido(FVector(X, 0.f, (CimaParatia + Fondo) / 2.f), FVector(122.f, 2.f * Meta, CimaParatia - Fondo)); }
	Pezzo(TEXT("coppa_pescante"), Pescante);
	Solido(Pescante + FVector(0.f, 0.f, -25.f), FVector(530.f, 530.f, 170.f), 0.f, Tondo);
	Solido(Pescante + FVector(0.f, 0.f, 400.f), FVector(150.f, 150.f, 800.f), 0.f, Tondo);

	// Sopra, l'albero motore e il basamento, fino al buio dei cilindri.
	for (int32 i = 0; i < 8; ++i)
	{
		Schiera(TEXT("coppa_banco"), FTransform(FVector(400.f + 800.f * i, 0.f, 0.f)));
		if (i < 7) { AStaticMeshActor* M = Pezzo(TEXT("coppa_manovella"), FVector(800.f + 800.f * i, 0.f, 1010.f)); if (M) { M->SetActorRotation(FQuat(FVector::XAxisVector, 1.7f * i)); } Manovelle.Add(M); }
	}
	Forma(Cubo, FVector(Lungo / 2.f, 0.f, 1900.f), FVector(Lungo + 800.f, 3600.f, 60.f), FLinearColor(0.01f, 0.01f, 0.012f));

	Pezzo(TEXT("varco_acciaio"), FVector(-12.f, -LatoCosta, CimaCosta + 107.f), 180.f);
	Pezzo(TEXT("varco_acciaio"), Uscita, 0.f);
	Solido(FVector(Lungo - 55.f, 0.f, 300.f), FVector(120.f, 3200.f, 1500.f));
	Tappo = Pezzo(TEXT("coppa_tappo"), Foro + FVector(0.f, 0.f, -20.f));

	// Le tre bocche: in fondo alle due paratie esterne e sul tubo del pescante.
	const FVector Bocche[] = { FVector(Paratie[0], -Meta + 30.f, 235.f), FVector(Paratie[2], Meta - 30.f, 235.f), Pescante + FVector(-85.f, 0.f, 175.f) };
	const FVector Versi[] = { FVector::RightVector, -FVector::RightVector, -FVector::ForwardVector };
	const TCHAR* Detti[] = { TEXT("strappa la limatura"), TEXT("stringi la griglia"), TEXT("libera la pompa") };
	Aria(EAria::Gocce, 1.4f);
	Aria(EAria::Vapore, 0.7f);
	Compito(Sinistra, TEXT("Libera la prima bocca della pompa"), TEXT("È sulla prima parete che attraversa il lago, contro il fianco sinistro.|Sali sulla parete, vai a sinistra fino in fondo e tieni premuto E. Le viti che trovi si possono spingere giù: il rumore attira il Battito altrove."));
	Compito(Destra, TEXT("Raggiungi l'altra bocca"), TEXT("È sulla terza parete, contro il fianco destro.|Passa da una parete all'altra lungo le costole, piano con CTRL. Una vite buttata lontano ti dà tempo."));
	Compito(Centro, TEXT("Libera il pescante, in mezzo al lago"), TEXT("Sta al centro, tra la seconda e la terza parete.|Butta giù una vite dalla parte opposta, poi raggiungi la testa della pompa e tieni premuto E."));
	for (int32 i = 0; i < 3; ++i)
	{
		const FRotator Fuori = FRotationMatrix::MakeFromZ(Versi[i]).Rotator();
		if (AStaticMeshActor* B = Pezzo(TEXT("coppa_bocca"), Bocche[i])) { B->SetActorRotation(Fuori); }
		AStaticMeshActor* L = Pezzo(TEXT("coppa_limatura"), Bocche[i] + Versi[i] * 18.f);
		if (L) { L->SetActorRotation(Fuori); }
		Limature.Add(L);
		Punto(Bocche[i] + Versi[i] * 74.f, Versi[i], 3.f, Detti[i], true);
	}
	// Le viti dimenticate sulle paratie: si spingono giu, e dove cadono fanno rumore.
	const FVector Posti[][2] = {
		{ FVector(Paratie[0], -300.f, CimaParatia), FVector(700.f, 900.f, 0.f) }, { FVector(Paratie[0], 500.f, CimaParatia), FVector(2300.f, 1200.f, 0.f) },
		{ FVector(Paratie[1], -500.f, CimaParatia), FVector(2000.f, -1200.f, 0.f) }, { FVector(Paratie[1], 900.f, CimaParatia), FVector(2100.f, 300.f, 0.f) },
		{ FVector(Paratie[2], -300.f, CimaParatia), FVector(5500.f, -900.f, 0.f) }, { FVector(Paratie[2], 700.f, CimaParatia), FVector(5600.f, 200.f, 0.f) } };
	for (const auto& P : Posti)
	{
		FVite V;
		V.Da = P[0] + FVector(0.f, 0.f, 82.f);
		V.A = P[1];
		V.Chi = Pezzo(TEXT("coppa_vite"), V.Da);
		Vivi.Add(V.Chi);
		Viti.Add(V);
		Punto(P[0] + FVector(0.f, 0.f, 96.f), FVector::ForwardVector, 0.5f, TEXT("spingi giù la vite"), false);
	}
	for (int32 i = 0; i < 3; ++i) { AStaticMeshActor* B = Pezzo(*FString::Printf(TEXT("coppa_battito_%d"), i), FVector(0.f, 0.f, -900.f)); Forme3.Add(B); if (B) { B->SetActorHiddenInGame(true); } }
	for (int32 i = 0; i < 14; ++i) { FCerchio C; C.Chi = Pezzo(TEXT("coppa_cerchio"), FVector(0.f, 0.f, -900.f)); Vivi.Add(C.Chi); Cerchi.Add(C); }

	// Poca luce: lame ambra dai fori del basamento, e un filo freddo dall'astina dell'olio.
	for (int32 i = 0; i < 4; ++i) { Faro(FVector(700.f + 1550.f * i, i % 2 ? 420.f : -420.f, 1500.f), FVector(900.f + 1450.f * i, i % 2 ? 250.f : -350.f, 0.f), Ambra, 1300.f, 30.f, 3400.f, 3.f); }
	TintaCielo(FLinearColor(0.012f, 0.008f, 0.004f)); // sopra c'e il motore, non un cielo
	Faro(FVector(3300.f, 1350.f, 1300.f), FVector(4300.f, 1150.f, 0.f), Freddo, 620.f, 24.f, 2900.f, 3.f);
	Luce(FVector(260.f, -620.f, 420.f), Ambra, 16.f);
	// Un chiarore basso su tutto il lago: buio, ma si deve capire dove finisce.
	for (int32 i = 0; i < 4; ++i) { Chiarore(FVector(800.f + 1500.f * i, i % 2 ? -500.f : 500.f, 760.f), i % 2 ? Freddo : Ambra, 14.f, 2000.f); }
	Chiarore(FVector(3750.f, -150.f, 420.f), Ambra, 20.f, 1300.f);
	Chiarore(FVector(1500.f, -1250.f, 420.f), Ambra, 12.f, 1000.f);
	Chiarore(FVector(4500.f, 1250.f, 420.f), Freddo, 12.f, 1000.f);
}

void ACoppaGameMode::Onda(const FVector& Dove, float Forza)
{
	if (Livello < Fondo + 20.f) { return; }
	FCerchio* Vecchio = &Cerchi[0];
	for (FCerchio& C : Cerchi) { if (C.Tempo > Vecchio->Tempo) { Vecchio = &C; } }
	Vecchio->Tempo = 0.f;
	Vecchio->Forza = Forza;
	if (Vecchio->Chi) { Vecchio->Chi->SetActorLocation(FVector(Dove.X, Dove.Y, Livello)); Vecchio->Chi->SetActorHiddenInGame(false); }
}

void ACoppaGameMode::Riparato(int32 Quale)
{
	if (Quale >= PrimaVite)
	{
		Viti[Quale - PrimaVite].Tempo = 0.f;
		return;
	}
	if (Limature[Quale]) { Limature[Quale]->SetActorHiddenInGame(true); }
	if (Riparati == 1) { Recita({ { 0.6f, TEXT("ELIA: Limatura. Qualcosa si sta consumando, più su. Qualcosa che balla.") } }); }
	else if (Riparati == 2) { Recita({ { 0.8f, TEXT("SARA: Guarda l'olio, sull'astina. È pieno di metallo.") } }); }
	else
	{
		Adesso(TEXT("Tieniti in alto"), TEXT("Stanno svuotando la coppa: l'olio corre tutto verso il foro.|Resta sulle pareti o sulle costole finché il lago non è sceso."));
		TempoScarico = 0.f;
		Recita({ { 0.8f, TEXT("BRUNO: Cambialo, e non dirlo in giro.") }, { 0.8f, TEXT("ELIA: Diglielo, Sara. Diglielo tu.") } });
	}
}

void ACoppaGameMode::AggiornaViti(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	for (FVite& V : Viti)
	{
		if (V.Tempo < 0.f || !V.Chi || V.Tempo > 5.f) { continue; }
		const float Prima = V.Tempo;
		V.Tempo += Delta;
		const float T = FMath::Min(1.f, V.Tempo / 1.1f);
		FVector Dove = FMath::Lerp(V.Da, V.A, T);
		Dove.Z += 420.f * FMath::Sin(T * PI) - (T >= 1.f ? 200.f * (V.Tempo - 1.1f) : 0.f);
		V.Chi->SetActorLocationAndRotation(Dove, FRotator(560.f * V.Tempo, 0.f, 210.f * V.Tempo));
		if (Prima < 1.1f && V.Tempo >= 1.1f)
		{
			if (S) { S->Suona(TEXT("tuffo"), V.A, 1.f, 0.1f, 1.5f); }
			Onda(V.A, 2.2f);
			Onda(V.A, 1.2f);
			for (int32 k = 0; k < 4; ++k) { Effetti->Sbuffo(V.A, FMath::VRand() * 90.f + FVector(0.f, 0.f, 240.f), 16.f, 0.6f, 0.6f); }
			if (TempoScarico < 0.f) { Orecchio.Sente(V.A.X, V.A.Y, Coppa::RumoreVite, true); }
			if (!bSpiegato) { bSpiegato = true; Di(TEXT("ELIA: Va dove sente rumore. Bene."), 2.f); }
		}
		if (V.Tempo > 5.f) { V.Chi->SetActorHiddenInGame(true); }
	}
}

void ACoppaGameMode::AggiornaBattito(float Delta)
{
	using namespace Coppa;
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const bool bTerra = Lui->GetCharacterMovement()->IsMovingOnGround();
	const float Piedi = Qui.Z - (Lui->bIsCrouched ? 55.f : 90.f);
	const bool bBagnato = bTerra && Piedi < Livello - 10.f;
	const float Va = Lui->GetVelocity().Size2D();

	// Chi cammina nell'olio lascia i cerchi.
	AttesaPasso -= Delta;
	if (bBagnato && Va > 60.f && AttesaPasso <= 0.f) { AttesaPasso = Va > 300.f ? 0.22f : 0.5f; Onda(Qui, Va > 300.f ? 0.9f : 0.5f); }

	if (TempoScarico < 0.f)
	{
		if (bTerra) { Orecchio.Sente(Qui.X, Qui.Y, Rumore(Va, bBagnato)); }
		if (bTerra && bInAria) { Orecchio.Sente(Qui.X, Qui.Y, RumoreAtterra); if (bBagnato) { Onda(Qui, 1.4f); if (S) { S->Suona(TEXT("tuffo"), Qui, 0.35f, 0.1f, 1.7f); } } }
		if (Lui->StaRiparando() && InRiparazione >= 0 && InRiparazione < PrimaVite) { Orecchio.Sente(Qui.X, Qui.Y, RumoreLavoro); }
		const Stato Prima = Orecchio.Ora;
		const bool bColpo = Orecchio.Avanza(Delta);
		if (Orecchio.Ora == Stato::Colpisce && Prima != Stato::Colpisce) { Colpi = 0; AttesaColpo = 0.f; }
		if (Orecchio.Ora == Stato::Colpisce)
		{
			AttesaColpo -= Delta;
			if (AttesaColpo <= 0.f && Colpi < 3) { ++Colpi; AttesaColpo = 0.32f; if (S) { S->Suona(TEXT("toc"), FVector(Orecchio.X, Orecchio.Y, 60.f), 1.f, 0.04f); } Lui->Scossa(0.4f); Onda(FVector(Orecchio.X, Orecchio.Y, 0.f), 1.6f); }
		}
		if (bColpo && !Lui->InTrasporto() && FMath::Sqrt(FMath::Square(Qui.X - Orecchio.X) + FMath::Square(Qui.Y - Orecchio.Y)) < RaggioColpo)
		{
			// Non ferisce: lo spinge via, sulla paratia piu lontana da lui.
			float Dove = Paratie[0];
			for (const float X : Paratie) { if (FMath::Abs(X - Qui.X) < FMath::Abs(Dove - Qui.X) + 200.f && FMath::Abs(X - Orecchio.X) > 300.f) { Dove = X; } }
			Lui->Batti();
			const FVector A(Dove, FMath::Clamp(Qui.Y, -1200.f, 1200.f), CimaParatia + 95.f);
			Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 330.f), FVector(Orecchio.X, Orecchio.Y, 60.f), 1.8f, TEXT("tuffo"));
			if (++Presi == 1) { Consiglia(TEXT("Il Battito ascolta: tieni CTRL per camminare piano, o resta fermo"), 9.f); Recita({ { 2.f, TEXT("ELIA: Mi ha sentito. Piano. Piano.") } }); }
		}
		AttesaOnda -= Delta;
		if (AttesaOnda <= 0.f) { AttesaOnda = Orecchio.Ora == Stato::Cerca ? 0.35f : Orecchio.Ora == Stato::Vaga ? 0.9f : 1.3f; Onda(FVector(Orecchio.X, Orecchio.Y, 0.f), Orecchio.Ora == Stato::Cerca ? 1.5f : 1.f); }
	}
	bInAria = !bTerra;

	// Affiora quando ascolta; quando attacca si copre di punte.
	const bool bFuori = TempoScarico >= 0.f || Orecchio.Ora == Stato::Ascolta || Orecchio.Ora == Stato::Colpisce;
	Emerge = FMath::FInterpTo(Emerge, bAddio ? 0.f : bFuori ? 1.f : 0.32f, Delta, bAddio ? 0.7f : 3.f);
	Rabbia = FMath::FInterpTo(Rabbia, Orecchio.Ora == Stato::Colpisce ? 1.f : Orecchio.Ora == Stato::Cerca ? 0.55f : 0.1f, Delta, 5.f);
	const int32 Quale = Rabbia > 0.7f ? 2 : Rabbia > 0.32f ? 1 : 0;
	const float Trema = 1.f + 0.03f * FMath::Sin(GetWorld()->GetTimeSeconds() * (4.f + 26.f * Rabbia));
	for (int32 i = 0; i < Forme3.Num(); ++i)
	{
		AStaticMeshActor* F = Forme3[i];
		if (!F) { continue; }
		F->SetActorHiddenInGame(i != Quale || Emerge < 0.03f);
		F->SetActorLocation(FVector(Orecchio.X, Orecchio.Y, FMath::Max(Livello, Fondo) - 95.f * (1.f - Emerge)));
		F->SetActorScale3D(FVector(0.95f * Trema, 0.95f * Trema, (0.8f + 0.5f * Rabbia) * (bAddio ? Emerge : 1.f)));
		F->AddActorWorldRotation(FRotator(0.f, 25.f * Delta, 0.f));
	}
}

// Bruno svita il tappo da sotto: il lago gira e scende, dal foro sale la luce della lampada, poi un dito cerca la limatura.
void ACoppaGameMode::AggiornaScarico(float Delta)
{
	if (TempoScarico < 0.f) { return; }
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const float Prima = TempoScarico;
	TempoScarico += Delta;
	const float T = TempoScarico;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	for (const float G : { 6.f, 7.f, 8.f }) { if (Passa(G)) { if (S) { S->Suona(TEXT("svita"), Foro, 1.f, 0.05f, 0.8f); } Lui->Scossa(0.35f); } }
	const float Via = FMath::SmoothStep(8.8f, 10.f, T);
	if (Tappo) { Tappo->SetActorLocationAndRotation(Foro + FVector(0.f, 0.f, -20.f - 40.f * FMath::Clamp((T - 6.f) / 2.8f, 0.f, 1.f) - 900.f * Via), FRotator(0.f, -500.f * FMath::Clamp((T - 6.f) / 2.8f, 0.f, 1.f), 0.f)); }
	const float Scende = FMath::SmoothStep(9.5f, 25.f, T);
	Livello = FMath::Lerp(0.f, Fondo - 25.f, Scende);
	if (const TObjectPtr<UInstancedStaticMeshComponent>* Olio = Schiere.Find(TEXT("coppa_olio"))) { if (*Olio) { (*Olio)->SetWorldLocation(FVector(0.f, 0.f, Livello)); } }
	if (SuonoGorgo) { const float G = Via * (1.f - FMath::SmoothStep(23.f, 27.f, T)); SuonoGorgo->SetVolumeMultiplier(1.1f * G); SuonoGorgo->SetPitchMultiplier(0.8f + 0.5f * Scende); }
	if (SuonoLago) { SuonoLago->SetVolumeMultiplier(0.06f * (1.f - Scende)); }

	// Il gorgo: cerchi che si stringono verso il foro.
	AttesaOnda -= Delta;
	if (T > 9.5f && T < 24.f && AttesaOnda <= 0.f) { AttesaOnda = 0.18f; Onda(Foro, -3.2f); }
	if (Passa(9.5f)) { Di(TEXT("ELIA: Il tappo! Stanno svuotando tutto."), 2.f); }

	if (!Bruno && T > 9.f)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		Sotto = Faro(Foro - FVector(60.f, 0.f, 1000.f), Foro + FVector(0.f, 0.f, 900.f), FLinearColor(1.f, 0.93f, 0.80f), 0.f, 15.f, 4200.f, 5.f);
	}
	if (Sotto) { Sotto->SpotLightComponent->SetIntensity(900.f * FMath::SmoothStep(18.f, 25.f, T)); }
	if (Bruno)
	{
		const float Dito = FMath::SmoothStep(27.f, 29.f, T) * (1.f - FMath::SmoothStep(38.f, 40.f, T));
		Bruno->SetActorHiddenInGame(T < 25.f || T > 42.f);
		Bruno->Viso = Foro + FVector(330.f, 0.f, -1500.f);
		Bruno->Verso = FRotator(60.f, 180.f, 0.f);
		Bruno->Osserva(Foro, true);
		const FVector Tasta = Foro + FVector(110.f * FMath::Sin(1.3f * T), 110.f * FMath::Cos(1.1f * T), 150.f + 50.f * FMath::Sin(2.1f * T));
		Bruno->Allunga(FMath::Lerp(Foro - FVector(0.f, 0.f, 500.f), Tasta, Dito), FVector(0.f, 0.f, 1.f), FMath::Max(0.02f, Dito));
		Bruno->Stringi(0.35f + 0.35f * FMath::Sin(2.6f * T), true);
		if (Dito > 0.8f && !Lui->InTrasporto() && FVector::Dist(Tasta, Qui) < 135.f)
		{
			Di(TEXT("BRUNO: Uh! E questo cos'era?"), 2.f);
			Riporta(FVector(Paratie[1], -300.f, CimaParatia + 95.f), Foro + FVector(400.f, 0.f, 620.f), Foro, 2.f, TEXT("gancio"));
		}
		if (Passa(29.f)) { Di(TEXT("BRUNO: Quanta limatura. Vabbè. Olio nuovo e via."), 3.f); }
	}

	// Il Battito, senza piu il lago: si trascina fino alla luce, si ferma, guarda. Tre colpi. Poi se ne va con l'olio.
	const FVector2D Bordo(Foro.X + 330.f, Foro.Y + 60.f);
	if (T > 14.f && !bAddio)
	{
		const FVector2D Ora(Orecchio.X, Orecchio.Y), Verso = Bordo - Ora;
		const FVector2D Nuovo = Verso.Size() < 20.f ? Ora : Ora + Verso.GetSafeNormal() * FMath::Min(Verso.Size(), 190.f * Delta);
		Orecchio.X = Nuovo.X;
		Orecchio.Y = Nuovo.Y;
		Orecchio.Ora = Coppa::Stato::Vaga;
	}
	for (const float C : { 42.f, 42.6f, 43.2f }) { if (Passa(C)) { if (S) { S->Suona(TEXT("toc"), FVector(Orecchio.X, Orecchio.Y, Fondo + 60.f), 1.f); } Rabbia = 0.75f; Lui->Scossa(0.4f); } }
	if (Passa(44.f)) { Di(TEXT("ELIA: Non voleva prendermi. Voleva che ascoltassi."), 3.f); }
	if (Passa(45.5f)) { bAddio = true; if (S) { S->Suona(TEXT("tuffo"), FVector(Orecchio.X, Orecchio.Y, Fondo), 0.6f, 0.f, 0.7f); } }
	if (Passa(47.f)) { Recita({ { 1.f, TEXT("VERA: Buongiorno, sono quella della berlina scura. Fa ancora un rumore.") }, { 1.6f, TEXT("ELIA: Quel messaggio l'ho ascoltato. Non ho richiamato.") } }); }
	if (Passa(49.f)) { Obiettivo.Empty(); }
	if (T > 50.f && Obiettivo.IsEmpty() && !StaRecitando())
	{
		Adesso(TEXT("In fondo al lago vuoto c'è un'apertura"), TEXT("È dalla parte opposta a dove sei entrato, al livello del fondo.|Scendi sul fondo asciutto e vai verso la luce verde. Accostati al bordo e tieni premuto E."));
		if (S) { S->Suona(TEXT("toc"), Uscita, 1.f); }
		Chiarore(Uscita + FVector(-160.f, 0.f, 120.f), FLinearColor(0.35f, 0.85f, 0.55f), 4.f, 900.f);
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/a5_raffreddamento"));
	}
	if (Passa(25.f)) { Adesso(TEXT("Il lago è vuoto: scendi e guarda"), TEXT("Vicino al foro di scarico c'è qualcuno.|Scendi dalle costole sul fondo e avvicinati alla luce.")); }
}

void ACoppaGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Cerchi.Num() || !Lui) { return; }
	PassoPiano();
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaViti(DeltaSeconds);
	AggiornaScarico(DeltaSeconds);
	AggiornaBattito(DeltaSeconds);

	for (FCerchio& C : Cerchi)
	{
		if (!C.Chi || C.Tempo > 3.f) { continue; }
		C.Tempo += DeltaSeconds;
		const float T = C.Tempo / 3.f, Forza = FMath::Abs(C.Forza);
		// Forza negativa: il cerchio si stringe, risucchiato dal gorgo.
		const float R = C.Forza < 0.f ? Forza * 2.2f * (1.f - T) + 0.3f : 0.3f + 4.2f * T * FMath::Sqrt(Forza);
		C.Chi->SetActorScale3D(FVector(R, R, FMath::Max(0.02f, 1.6f * Forza * (1.f - T) * (1.f - T))));
		C.Chi->SetActorLocation(FVector(C.Chi->GetActorLocation().X, C.Chi->GetActorLocation().Y, Livello));
		C.Chi->SetActorHiddenInGame(T >= 1.f || Livello < Fondo + 10.f);
	}

	// Un posto sicuro e l'ultimo su cui e stato in piedi; chi finisce nel fondo viene risputato la.
	const FVector Qui = Lui->GetActorLocation();
	const bool bTerra = Lui->GetCharacterMovement()->IsMovingOnGround();
	const float Piedi = Qui.Z - (Lui->bIsCrouched ? 55.f : 90.f);
	if (bTerra && Piedi > CimaCosta - 15.f && !Lui->InTrasporto()) { Sicuro = Qui + FVector(0.f, 0.f, Lui->bIsCrouched ? 40.f : 5.f); }
	if (Livello > Fondo + 130.f && Piedi < Livello - 120.f && !Lui->InTrasporto())
	{
		Onda(Qui, 2.f);
		Orecchio.Sente(Qui.X, Qui.Y, 1500.f);
		Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(0.f, 0.f, 300.f), Pescante, 1.6f, TEXT("tuffo"));
	}
}
