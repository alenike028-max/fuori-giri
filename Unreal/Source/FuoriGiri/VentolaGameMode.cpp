#include "VentolaGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Raggio = 900.f;
	constexpr float Cima = 3600.f;
	constexpr float RaggioColonna = 165.f;
	constexpr float DurataAccesa = 11.f;
	constexpr float DurataAvviso = 1.6f;
	constexpr float DurataSpenta = 3.6f;

	// Le mensole, a spirale: angolo e quota. La colonna d'aria con lo stesso numero sale li accanto.
	struct FPosto { float Angolo, Quota; };
	constexpr FPosto Mensole[] = { { 200.f, 480.f }, { 262.f, 1000.f }, { 325.f, 1560.f }, { 20.f, 2120.f }, { 270.f, 2800.f } };
	constexpr int32 Quante = UE_ARRAY_COUNT(Mensole);
	const FLinearColor Lampada(1.f, 0.86f, 0.66f);
	const FLinearColor Cielo(0.55f, 0.70f, 0.95f);

	FVector Verso(float Angolo) { return FRotator(0.f, Angolo, 0.f).Vector(); }
	FVector Sopra(int32 i, float Dentro = 0.f) { return Verso(Mensole[i].Angolo) * (730.f - Dentro) + FVector(0.f, 0.f, Mensole[i].Quota); }
	// La colonna sta tra il centro e la mensola; l'ultima e larga e sta in mezzo al pozzo.
	FVector Colonna(int32 i) { return i == Quante - 1 ? FVector(0.f, -230.f, 0.f) : Verso(Mensole[i].Angolo) * 385.f; }
	float Tetto(int32 i) { return Mensole[i].Quota + 230.f; }
}

void AVentolaGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, -90.f, 0.f), FVector(0.f, 520.f, 100.f)));
}

void AVentolaGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.35f);
		SuonoAria = S->Ciclo(TEXT("ciclo_aria"), 0.f);
		SuonoMotorino = S->Ciclo(TEXT("ciclo_aria"), 0.f);
	}
	Adesso(TEXT("Guarda il pozzo"), TEXT("La ventola è ferma: qualcosa si è staccato.|Cerca una luce rossa sulla parete, in basso."));
	Recita({ { 2.4f, TEXT("ELIA: Dietro il radiatore. Un pozzo, e in fondo la ventola. Ferma.") }, { 1.2f, TEXT("BRUNO: La ventola non parte. Guarda lo spinotto.") } });
}

void AVentolaGameMode::Costruisci()
{
	Pale = Pezzo(TEXT("vent_pale"), FVector(0.f, 0.f, -240.f));
	Pezzo(TEXT("vent_griglia"), FVector::ZeroVector);
	Solido(FVector(0.f, 0.f, -10.f), FVector(2.f * Raggio, 2.f * Raggio, 20.f));
	for (int32 k = -2; k < 9; ++k)
	{
		Schiera(TEXT("vent_parete"), FTransform(FVector(0.f, 0.f, 400.f * k)));
		Schiera(TEXT("vent_radiatore"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(0.f, 700.f, 400.f * k)));
	}
	for (int32 k = 0; k < 20; ++k) { const float A = 18.f * k; Solido(Verso(A) * (Raggio + 35.f) + FVector(0.f, 0.f, Cima / 2.f + 300.f), FVector(80.f, 310.f, Cima + 700.f), A); }
	Solido(FVector(0.f, 735.f, Cima / 2.f + 300.f), FVector(1300.f, 70.f, Cima + 700.f));
	for (int32 i = 0; i < Quante; ++i)
	{
		const FVector Dove = Sopra(i);
		Schiera(TEXT("vent_ripiano"), FTransform(FRotator(0.f, Mensole[i].Angolo + 90.f, 0.f), Dove));
		Solido(Dove - FVector(0.f, 0.f, 14.f), FVector(335.f, 440.f, 28.f), Mensole[i].Angolo);
		Chiarore(Sopra(i, 160.f) + FVector(0.f, 0.f, 260.f), i % 2 ? Cielo : Lampada, 24.f, 1100.f);
	}

	// 0: lo spinotto, giu sulla griglia.
	const FVector Muro = Verso(195.f);
	Pezzo(TEXT("vent_presa"), Muro * 800.f + FVector(0.f, 0.f, 120.f), 285.f);
	Spina = Pezzo(TEXT("vent_spina"), Muro * 690.f + FVector(0.f, 0.f, 120.f), 285.f);
	Punto(Muro * 628.f + FVector(0.f, 0.f, 120.f), -Muro, 1.8f, TEXT("premi lo spinotto"), true);
	// 1: la foglia che tappa la bocchetta, sopra la seconda mensola.
	const FVector Lato = Verso(Mensole[1].Angolo), Bocca = Lato * 865.f + FVector(0.f, 0.f, Mensole[1].Quota + 150.f);
	Pezzo(TEXT("vent_bocchetta"), Bocca, Mensole[1].Angolo + 90.f);
	DaFoglia = Bocca - Lato * 45.f;
	Foglia = Pezzo(TEXT("vent_foglia"), DaFoglia);
	if (Foglia) { Foglia->SetActorRotation(FRotationMatrix::MakeFromYZ(FVector::UpVector, -Lato).Rotator()); }
	Punto(DaFoglia - Lato * 52.f - FVector(0.f, 0.f, 22.f), -Lato, 2.6f, TEXT("strappa la foglia"), true);
	// 2: la staffa del motorino, che balla.
	const FVector Terza = Verso(Mensole[2].Angolo);
	StaffaVera = Terza * 860.f + FVector(0.f, 0.f, Mensole[2].Quota + 140.f);
	Staffa = Pezzo(TEXT("vent_staffa"), StaffaVera, Mensole[2].Angolo + 90.f);
	Punto(StaffaVera - Terza * 78.f - FVector(0.f, 0.f, 16.f), -Terza, 3.f, TEXT("stringi la staffa"), true);
	Compito(0, TEXT("Rimetti lo spinotto della ventola"), TEXT("Sta sulla parete del pozzo, giù, dove sei adesso.|Cerca la luce rossa all'altezza degli occhi, accostati e tieni premuto E."));
	Compito(1, TEXT("Sali con l'aria e strappa la foglia"), TEXT("Quando la ventola gira, le strisce d'aria salgono: entraci.|La prima corrente ti porta alla prima mensola. Da lì passa alla corrente vicina: la foglia tappa una bocchetta sopra la seconda mensola. Tieni premuto E."));
	Compito(2, TEXT("Stringi la staffa che trema"), TEXT("La bocchetta è libera: c'è una corrente nuova.|Porta alla terza mensola. La staffa è sulla parete: tieni premuto E, anche se trema."));

	Pezzo(TEXT("vent_tubicino"), FVector(0.f, -830.f, Mensole[4].Quota + 330.f));
	Pezzo(TEXT("varco_acciaio"), FVector(0.f, -Raggio + 14.f, Mensole[4].Quota + 107.f), -90.f);
	Striscia = Pezzo(TEXT("vent_striscia"), FVector(260.f, 160.f, 4900.f));

	// La luce arriva da sotto e passa tra le pale: gira sulle pareti. Dall'alto, la lampada dell'officina.
	DaSotto = Faro(FVector(0.f, 0.f, -1500.f), FVector(0.f, 0.f, 0.f), Lampada, 2800.f, 36.f, 5600.f, 2.f);
	Faro(FVector(420.f, -260.f, 5200.f), FVector(0.f, 100.f, 0.f), Cielo, 3200.f, 24.f, 6800.f, 3.f);
	// Il pozzo e profondo, ma si devono contare le mensole.
	for (int32 k = 0; k < 5; ++k) { Chiarore(FVector(0.f, -150.f, 700.f + 750.f * k), k % 2 ? Lampada : Cielo, 18.f, 1500.f); }
	Chiarore(FVector(0.f, 300.f, 260.f), Lampada, 24.f, 1300.f);

	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Motore/Sala/vent_foglia.vent_foglia"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		AActor* Portatore = GetWorld()->SpawnActor<AActor>();
		Foglie = NewObject<UInstancedStaticMeshComponent>(Portatore);
		Foglie->SetStaticMesh(Mesh);
		Foglie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Foglie->SetCastShadow(false);
		Portatore->SetRootComponent(Foglie);
		Foglie->RegisterComponent();
		for (int32 i = 0; i < 150; ++i)
		{
			FDetrito D;
			D.Colonna = i % Quante;
			D.Sale = FMath::FRand();
			D.Fase = FMath::FRandRange(0.f, 6.28f);
			D.Misura = 0.02f + 0.07f * FMath::Pow(FMath::FRand(), 2.f);
			D.Raggio = FMath::FRandRange(0.2f, 1.f);
			Detriti.Add(D);
			Foglie->AddInstance(FTransform(FQuat::Identity, FVector(0.f, 0.f, -2000.f), FVector(D.Misura)), true);
		}
	}
}

void AVentolaGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		TempoSpina = 0.f;
		bAccesa = true;
		TempoContatto = 0.f;
		Recita({ { 1.2f, TEXT("SARA: Eccola, gira.") }, { 1.6f, TEXT("VERA: Mia figlia dice che questa macchina respira.") } });
	}
	else if (Quale == 1)
	{
		TempoFoglia = 0.f;
	}
	else
	{
		Adesso(TEXT("Raggiungi il tubicino, in cima"), TEXT("Restano due mensole: la corrente al centro del pozzo porta fino in cima.|Quando Sara guarda giù con la torcia, resta fermo. Se spengono la ventola, aspetta su una mensola."));
		Recita({ { 0.8f, TEXT("BRUNO: Ecco, adesso non balla più.") }, { 1.2f, TEXT("ELIA: Più su c'è il tubo della benzina.") } });
	}
}

void AVentolaGameMode::AggiornaVentola(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	if (Riparati > 0)
	{
		const float Prima = TempoContatto;
		TempoContatto += Delta;
		const float Fine = DurataAccesa + DurataAvviso;
		if (Prima < DurataAccesa && TempoContatto >= DurataAccesa) { if (S) { S->Suona(TEXT("scatto"), FVector(0.f, 0.f, Cima), 0.9f, 0.05f, 0.8f); } }
		if (Prima < Fine && TempoContatto >= Fine)
		{
			bAccesa = false;
			if (++Spegnimenti == 1) { Recita({ { 0.6f, TEXT("SARA: Senti? Quando la spengo, qualcosa cade. Quando la accendo, sale.") }, { 0.8f, TEXT("BRUNO: Una foglia, Sara.") } }); }
		}
		if (TempoContatto >= Fine + DurataSpenta) { TempoContatto = 0.f; bAccesa = true; if (S) { S->Suona(TEXT("scatto"), FVector(0.f, 0.f, Cima), 0.9f, 0.05f, 1.f); } }
	}
	const bool bCala = bAccesa && TempoContatto > DurataAccesa;
	Giri = FMath::FInterpTo(Giri, !bAccesa ? 0.f : bCala ? 0.62f : 1.f, Delta, bAccesa ? 1.6f : 1.1f);
	if (Pale) { Pale->AddActorWorldRotation(FRotator(0.f, 640.f * Giri * Delta, 0.f)); }
	if (SuonoAria) { SuonoAria->SetVolumeMultiplier(0.75f * Giri); SuonoAria->SetPitchMultiplier(0.6f + 0.6f * Giri); }
	if (SuonoMotorino) { SuonoMotorino->SetVolumeMultiplier(0.25f * Giri); SuonoMotorino->SetPitchMultiplier(0.4f + 1.5f * Giri); }

	// Finche la staffa balla, trema tutto: di piu vicino a lei.
	if (Staffa && Riparati < 3)
	{
		const float T = GetWorld()->GetTimeSeconds();
		Staffa->SetActorLocation(StaffaVera + 3.5f * Giri * FVector(FMath::Sin(61.f * T), FMath::Sin(47.f * T), FMath::Sin(73.f * T)));
		if (Giri > 0.5f && FVector::Dist(Lui->GetActorLocation(), StaffaVera) < 420.f) { Lui->Scossa(0.05f); }
	}
	if (TempoSpina >= 0.f && TempoSpina < 1.f && Spina) { TempoSpina += Delta * 5.f; Spina->SetActorLocation(Verso(195.f) * FMath::Lerp(690.f, 762.f, FMath::Min(1.f, TempoSpina)) + FVector(0.f, 0.f, 120.f)); }
	if (TempoFoglia >= 0.f && TempoFoglia < 9.f && Foglia)
	{
		// Strappata, la foglia parte nella corrente e gira fino in cima.
		TempoFoglia += Delta;
		const float T = TempoFoglia, A = FMath::DegreesToRadians(Mensole[1].Angolo) + 1.3f * T, R = FMath::Lerp(820.f, 380.f, FMath::Min(1.f, T));
		Foglia->SetActorLocationAndRotation(FVector(R * FMath::Cos(A), R * FMath::Sin(A), DaFoglia.Z + 90.f * T * T), FRotator(140.f * T, 200.f * T, 60.f * FMath::Sin(2.f * T)));
	}
}

void AVentolaGameMode::AggiornaAria(float Delta)
{
	AEliaCharacter* Lui = Elia();
	UCharacterMovementComponent* Mov = Lui->GetCharacterMovement();
	const USuoni* S = USuoni::Di(this);
	if (!bMisurato) { bMisurato = true; PesoVero = Mov->GravityScale; }
	const FVector Qui = Lui->GetActorLocation();
	const float Ora = GetWorld()->GetTimeSeconds();

	int32 Dentro = -1;
	for (int32 i = 0; i < Quante; ++i)
	{
		const float Largo = i == Quante - 1 ? 260.f : RaggioColonna;
		if (Aperta(i) && FVector::Dist2D(Qui, Colonna(i)) < Largo && Qui.Z < Tetto(i) + 60.f && (i == 0 || Qui.Z > Mensole[i - 1].Quota - 260.f)) { Dentro = i; }
	}
	const bool bPorta = Dentro >= 0 && Giri > 0.55f && !Lui->InTrasporto() && !InPassaggio();
	Mov->GravityScale = bPorta ? 0.05f : PesoVero;
	if (bPorta)
	{
		const float Voluta = FMath::Clamp((Tetto(Dentro) - Qui.Z) * 2.4f, -140.f, 640.f) * FMath::GetMappedRangeValueClamped(FVector2D(0.55f, 0.9f), FVector2D(0.2f, 1.f), Giri);
		if (Mov->IsMovingOnGround() && Voluta > 80.f) { Mov->SetMovementMode(MOVE_Falling); Mov->Velocity.Z = 160.f; if (S) { S->Suona(TEXT("soffio"), Qui, 0.7f, 0.08f); } }
		Mov->Velocity.Z = FMath::FInterpTo(Mov->Velocity.Z, Voluta + 14.f * FMath::Sin(5.f * Ora), Delta, 4.5f);
	}
	// In aria tra una corrente e l'altra si plana un poco: il soffio non finisce di colpo.
	else if (Giri > 0.6f && Mov->IsFalling() && Mov->Velocity.Z < -420.f) { Mov->Velocity.Z = FMath::FInterpTo(Mov->Velocity.Z, -420.f, Delta, 5.f); }

	if (Mov->IsMovingOnGround())
	{
		for (int32 i = Quante - 1; i >= 0; --i) { if (FMath::Abs(Qui.Z - 95.f - Mensole[i].Quota) < 30.f) { Mensola = FMath::Max(Mensola, i + 1); break; } }
	}
	// Chi e caduto fino in fondo viene ripreso dal soffio e rimesso sull'ultima mensola.
	AGriglia = Qui.Z < 130.f && Mensola > 0 && !Lui->InTrasporto() ? AGriglia + Delta : 0.f;
	if (AGriglia > 0.7f && Giri > 0.8f)
	{
		AGriglia = 0.f;
		const FVector A = Sopra(Mensola - 1, 40.f) + FVector(0.f, 0.f, 96.f);
		Riporta(A, FVector(0.f, 0.f, A.Z + 160.f), A + FVector(0.f, 0.f, 60.f), 2.2f, TEXT("soffio"));
	}

	// Foglie e polvere fanno vedere dove sale l'aria.
	if (Foglie)
	{
		for (int32 i = 0; i < Detriti.Num(); ++i)
		{
			FDetrito& D = Detriti[i];
			const bool bViva = Aperta(D.Colonna) && Riparati > 0;
			const float Base = D.Colonna == 0 ? 0.f : Mensole[D.Colonna - 1].Quota - 200.f, Alto = Tetto(D.Colonna) + 120.f - Base;
			D.Sale += Delta * (Giri * 620.f - (1.f - Giri) * 260.f) / Alto;
			if (D.Sale > 1.f) { D.Sale -= 1.f; }
			D.Sale = FMath::Max(D.Sale, 0.f);
			const float A = D.Fase + 2.6f * Ora * (0.3f + Giri), R = 150.f * D.Raggio;
			const FVector Dove = Colonna(D.Colonna) + FVector(R * FMath::Cos(A), R * FMath::Sin(A), Base + 4.f + Alto * D.Sale);
			Foglie->UpdateInstanceTransform(i, FTransform(FRotator(300.f * Ora * D.Raggio + 57.f * D.Fase, 57.f * A, 40.f * FMath::Sin(A)), Dove, FVector(bViva ? D.Misura : 0.001f)), true, i == Detriti.Num() - 1, true);
		}
	}
	Attesa_ -= Delta;
	if (Attesa_ <= 0.f && Giri > 0.3f)
	{
		Attesa_ = 0.07f;
		const int32 i = FMath::RandRange(0, Quante - 1);
		if (Aperta(i)) { Effetti->Sbuffo(Colonna(i) + FVector(FMath::FRandRange(-110.f, 110.f), FMath::FRandRange(-110.f, 110.f), FMath::FRandRange(0.f, Tetto(i))), FVector(0.f, 0.f, 520.f * Giri), 26.f, 0.9f, 0.18f); }
	}
}

// Sara tiene uno scontrino sopra il pozzo per vedere se tira. Guarda la carta; ogni tanto guarda giu.
void AVentolaGameMode::AggiornaSara(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const float Ora = GetWorld()->GetTimeSeconds();
	if (TempoSara < 0.f)
	{
		if (Mensola < 3) { return; }
		TempoSara = 0.f;
		Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 45.f);
		Faro(FVector(250.f, -650.f, 2700.f), FVector(-120.f, 520.f, 4500.f), FLinearColor(1.f, 0.90f, 0.76f), 2200.f, 26.f, 4200.f, 1.f); // la luce che sale dal pozzo le prende il viso
		Di(TEXT("SARA (davanti): Con un pezzetto di carta si vede se tira."), 3.f);
	}
	TempoSara += Delta;
	const float Via = bFine ? FMath::Min(1.f, Visto) : 0.f, Entra = FMath::SmoothStep(0.f, 2.5f, TempoSara) * (1.f - Via);
	if (bFine) { Visto += 0.4f * Delta; }
	if (Striscia)
	{
		// Con l'aria la striscia sale e si agita; senza, pende dritta in mezzo al pozzo.
		Striscia->SetActorLocationAndRotation(FVector(260.f + 60.f * FMath::Sin(0.7f * Ora), 160.f, FMath::Lerp(5400.f, 4080.f, Entra) + 420.f * Giri),
			FRotator(Giri * 16.f * FMath::Sin(3.1f * Ora), 20.f + 25.f * FMath::Sin(0.9f * Ora), Giri * 14.f * FMath::Sin(4.3f * Ora)));
		Striscia->SetActorScale3D(FVector(1.f, 1.f, FMath::Lerp(1.f, 0.72f + 0.05f * FMath::Sin(9.f * Ora), Giri)));
	}
	if (!Sara) { return; }
	Sara->SetActorHiddenInGame(Via >= 1.f);
	Sara->Viso = FVector(-120.f, 520.f, FMath::Lerp(6200.f, 4350.f, Entra));
	Sara->Verso = FRotator(-68.f, -80.f, 0.f);
	Sara->Chino = 10.f;
	const float Giro = FMath::Fmod(TempoSara, 9.f);
	const bool bGuarda = Giro > 4.5f && Entra > 0.95f, bLoVede = bGuarda && Qui.Z > Mensole[2].Quota && Qui.Z < 3400.f && !Lui->InTrasporto();
	const FVector Carta = Striscia ? Striscia->GetActorLocation() - FVector(0.f, 0.f, 200.f) : FVector::ZeroVector;
	Sara->Osserva(bGuarda ? Lui->Occhi() : Carta, bGuarda);
	// Chi cammina viene notato; chi resta fermo, o vola nella corrente, sembra una foglia.
	if (!bFine) { Visto = bLoVede && Lui->GetCharacterMovement()->IsMovingOnGround() && Lui->GetVelocity().Size() > 90.f ? Visto + Delta : FMath::Max(0.f, Visto - 1.5f * Delta); }
	const bool bPrende = !bFine && Visto > 1.1f;
	if (bPrende && Visto - Delta <= 1.1f) { Di(TEXT("SARA (davanti): Ecco, là. Si muove!"), 2.f); if (S) { S->Suona(TEXT("soffio"), Qui + FVector(0.f, 0.f, 500.f), 0.6f, 0.05f, 0.7f); } }
	const float Tende = bPrende ? FMath::SmoothStep(1.1f, 2.3f, Visto) : 0.f;
	const FVector Mano = FMath::Lerp(Carta + FVector(0.f, 0.f, 230.f), Qui + FVector(0.f, 0.f, 70.f), Tende);
	Sara->Allunga(Mano, FVector(0.f, -0.1f, -1.f), FMath::Max(0.05f, Entra));
	Sara->Stringi(bPrende ? 0.45f + 0.35f * Tende : 0.8f, true);
	if (Tende > 0.95f && !Lui->InTrasporto())
	{
		Visto = 0.f;
		const FVector A = Sopra(2, 40.f) + FVector(0.f, 0.f, 96.f);
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 260.f), Sara->Viso, 2.f, TEXT("gancio"));
		Di(TEXT("SARA: No. Mi è scappata."), 2.f);
		Consiglia(TEXT("Quando Sara guarda giù, resta fermo"), 6.f);
	}
}

void AVentolaGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Pale || !Lui) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaVentola(DeltaSeconds);
	AggiornaAria(DeltaSeconds);
	AggiornaSara(DeltaSeconds);
	if (Mensola >= Quante && !bFine)
	{
		bFine = true;
		Visto = 0.f;
		Adesso(TEXT("Infilati dove passa il tubicino"), TEXT("Nella parete, sull'ultima mensola, c'è un'apertura rotonda.|Accanto al tubicino: accostati al bordo e tieni premuto E."));
		Recita({ { 0.8f, TEXT("VERA: Si chiama Nina. Quella sera compiva sette anni.") }, { 1.2f, TEXT("ELIA: Non me l'aveva detto.") }, { 1.f, TEXT("VERA: Lei non aveva chiesto.") } });
		Chiarore(FVector(0.f, -640.f, Mensole[4].Quota + 200.f), Lampada, 8.f, 700.f);
		Varco(FVector(0.f, -Raggio + 20.f, Mensole[4].Quota + 107.f), -FVector::RightVector, TEXT("/Game/Mappe/c2_serbatoio"));
	}
}
