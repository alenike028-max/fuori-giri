#include "FinaleGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Parte = 2600.f;     // dove Elia riapre gli occhi
	constexpr float Mattonella = 1600.f, AltaPioggia = 1500.f;
	const FLinearColor Abbaglia(1.f, 0.95f, 0.86f);
	const FLinearColor Luna(0.50f, 0.64f, 1.f);
	const FLinearColor Sodio(1.f, 0.58f, 0.22f);
	const FLinearColor Sole(1.f, 0.66f, 0.40f);
}

bool AFinaleGameMode::Alba() const { return UGameplayStatics::ParseOption(OptionsString, TEXT("finale")) == TEXT("c"); }

void AFinaleGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, Alba() ? FTransform(FRotator(0.f, 14.f, 0.f), FVector(Parte, -330.f, 100.f)) : FTransform(FRotator::ZeroRotator, FVector(Parte, 60.f, 100.f)));
}

AStaticMeshActor* AFinaleGameMode::Vera(const TCHAR* Nome, const FVector& Dove, float Yaw)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Motore/%s.%s"), Nome, Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) { return nullptr; }
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(Dove, FRotator(0.f, Yaw, 0.f));
	A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const FVector Mezza = Mesh->GetBounds().BoxExtent;
	A->SetActorScale3D(FVector(225.f / FMath::Max(1.f, FMath::Max(Mezza.X, Mezza.Y))));
	return A;
}

void AFinaleGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	const USuoni* S = USuoni::Di(this);
	if (Alba())
	{
		if (S) { S->Ciclo(TEXT("ciclo_aria"), 0.10f); }
	}
	else if (S)
	{
		S->Ciclo(TEXT("ciclo_pioggia"), 0.4f);
		S->Suona(TEXT("tuono"), FVector(Parte + 4000.f, 900.f, 1500.f), 0.5f);
	}
	if (S && Auto) { SuonoAuto = S->Ciclo(TEXT("ciclo_motore"), 0.f, &AutoLuogo); }
}

void AFinaleGameMode::Costruisci()
{
	const bool bAlba = Alba();
	FRandomStream Caso(1411);
	for (int32 k = 0; k < 22; ++k)
	{
		const float X = -3200.f + 800.f * k;
		Schiera(*FString::Printf(TEXT("notte_strada_%d"), Caso.RandRange(0, 2)), FTransform(FRotator(0.f, k % 2 ? 180.f : 0.f, 0.f), FVector(X, 0.f, 0.f)));
		for (const float G : { 0.f, 180.f })
		{
			const float L = G > 0.f ? 1.f : -1.f;
			Schiera(TEXT("notte_bordo"), FTransform(FRotator(0.f, G, 0.f), FVector(X, 0.f, 0.f)));
			for (const float D : { -200.f, 200.f }) { Schiera(TEXT("notte_guardrail"), FTransform(FRotator(0.f, G, 0.f), FVector(X + D, L * 490.f, 0.f))); }
			for (int32 j = 0; j < 5; ++j)
			{
				const float A = Caso.FRandRange(7.5f, 15.f);
				Schiera(*FString::Printf(TEXT("vero_abete%d"), Caso.RandRange(0, 3)), FTransform(FRotator(0.f, Caso.FRandRange(0.f, 360.f), 0.f), FVector(X + Caso.FRandRange(-400.f, 400.f), L * Caso.FRandRange(950.f + 260.f * j, 1200.f + 330.f * j), -150.f), FVector(A, A, A * Caso.FRandRange(0.9f, 1.2f))));
			}
		}
	}
	Solido(FVector(5000.f, 0.f, -100.f), FVector(18000.f, 1100.f, 200.f));
	for (const float L : { -1.f, 1.f }) { Solido(FVector(5000.f, L * 500.f, 500.f), FVector(18000.f, 60.f, 1800.f)); }
	for (const float X : { Parte - 900.f, Parte + 2600.f }) { Solido(FVector(X, 0.f, 400.f), FVector(60.f, 1100.f, 1200.f)); } // non si va lontano: e qui che succede
	Pezzo(TEXT("notte_curva"), FVector(Parte - 1500.f, 430.f, 0.f), 0.f);

	for (int32 k = 0; k < 5; ++k)
	{
		const float X = 900.f + 2300.f * k, L = k % 2 ? 1.f : -1.f;
		Pezzo(TEXT("notte_lampione"), FVector(X, L * 540.f, 0.f), L > 0.f ? 180.f : 0.f);
		if (!bAlba) { Faro(FVector(X, L * 345.f, 715.f), FVector(X, L * 200.f, 0.f), Sodio, 1100.f, 60.f, 1700.f, 3.f); }
	}
	if (bAlba)
	{
		// Il sole appena sopra gli abeti, la nebbia che si scalda, l'asfalto ancora bagnato.
		if (ADirectionalLight* D = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-9.f, 196.f, 0.f)))
		{
			D->GetLightComponent()->SetMobility(EComponentMobility::Movable);
			D->GetLightComponent()->SetLightColor(Sole);
			D->GetLightComponent()->SetIntensity(3.2f);
			D->GetLightComponent()->SetVolumetricScatteringIntensity(2.f);
		}
		TintaCielo(FLinearColor(0.36f, 0.225f, 0.165f));
		for (TActorIterator<AExponentialHeightFog> N(GetWorld()); N; ++N) { N->GetComponent()->SetVolumetricFogAlbedo(FColor(255, 214, 178)); }
		for (int32 k = 0; k < 5; ++k) { Chiarore(FVector(600.f + 1700.f * k, 0.f, 900.f), FLinearColor(0.74f, 0.80f, 1.f), 14.f, 2600.f); }
	}
	else
	{
		Nebbia(1.2f);
		Chiarore(FVector(Parte, 0.f, 420.f), Luna, 18.f, 1500.f);
		Chiarore(FVector(Parte + 2600.f, -500.f, 700.f), Luna, 60.f, 2600.f);
		TArray<FVector> Punte;
		for (int32 k = 0; k < 190; ++k) { Punte.Add(FVector(Caso.FRandRange(0.f, Mattonella), Caso.FRandRange(-1000.f, 1000.f), Caso.FRandRange(0.f, AltaPioggia))); }
		for (int32 m = -1; m < 5; ++m) { for (const FVector& P : Punte) { for (const float Z : { 0.f, AltaPioggia }) { Schiera(TEXT("notte_goccia"), FTransform(FRotator(4.f, 0.f, 0.f), P + FVector(Mattonella * m, 0.f, Z))); } } }
	}

	// La stessa berlina scura.
	AutoX = bAlba ? Parte + 5200.f : Parte + 15000.f;
	AutoY = bAlba ? 150.f : 120.f;
	Auto = Vera(TEXT("vera_berlina"), FVector(AutoX, AutoY, 0.f), 0.f);
	for (int32 k = 0; k < 2; ++k) { Fari.Add(Faro(FVector(AutoX - 245.f, AutoY, 68.f), FVector(AutoX - 2000.f, AutoY, 0.f), Abbaglia, 0.f, 24.f, 9000.f, 0.8f)); }
	Riverbero = Chiarore(FVector(AutoX - 330.f, AutoY, 80.f), Abbaglia, 0.f, 1600.f);
}

void AFinaleGameMode::MuoviAuto(float X, float Y, float Yaw, float Forza)
{
	AutoLuogo = FVector(X, Y, 60.f);
	if (Auto) { Auto->SetActorLocationAndRotation(FVector(X, Y, 0.f), FRotator(0.f, Yaw, 0.f)); }
	const FVector Avanti = -FRotator(0.f, Yaw, 0.f).Vector(), Lato(-Avanti.Y, Avanti.X, 0.f);
	for (int32 k = 0; k < Fari.Num(); ++k)
	{
		if (!Fari[k]) { continue; }
		const FVector Da = FVector(X, Y, 66.f) + Avanti * 236.f + Lato * (k ? 68.f : -68.f);
		Fari[k]->SetActorLocationAndRotation(Da, (Avanti - FVector(0.f, 0.f, 0.045f)).Rotation());
		Fari[k]->SpotLightComponent->SetIntensity(Forza);
	}
	if (Riverbero) { Riverbero->SetActorLocation(FVector(X, Y, 80.f) + Avanti * 320.f); Riverbero->PointLightComponent->SetIntensity(0.02f * Forza); }
}

// Finale A. E fuori, e grande. Ed e proprio quella notte.
void AFinaleGameMode::Scappato(float Prima, float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	if (Prima < 3.4f && Tempo >= 3.4f)
	{
		Recita({ { 0.f, TEXT("ELIA: Sono fuori. Sono… fuori."), 2.8f }, { 1.6f, TEXT("ELIA: L'autostrada. Devo togliermi di qui.") } });
		Adesso(TEXT("Togliti dalla strada"), TEXT("Il guardrail è alto, da tutte e due le parti.|Due fari, in lontananza."));
	}
	if (Tempo < 10.f) { MuoviAuto(AutoX, AutoY, 0.f, 0.f); return; }
	// Prima le voci, con i due fari fermi in fondo; poi l'auto parte: cosi "Non frena" si sente prima dell'impatto.
	if (!bDetta) { bDetta = true; Obiettivo.Empty(); Recita({ { 0.f, TEXT("SARA: Bruno, si è spento il motore!"), 1.8f }, { 0.1f, TEXT("BRUNO: Lo sterzo… non gira!"), 1.8f } }); }
	if (Tempo < 15.5f) { MuoviAuto(AutoX, AutoY, 0.f, 90.f); return; }
	// Lo sterzo non gira, il freno non prende: la strada piega e l'auto no, qualunque cosa faccia Elia.
	const float Manca = AutoX - Qui.X;
	AutoX -= 1750.f * Delta;
	AutoY = FMath::FInterpTo(AutoY, FMath::Clamp(Qui.Y, -330.f, 330.f), Delta, Manca < 5200.f ? 0.9f : 0.2f);
	MuoviAuto(AutoX, AutoY, FMath::Clamp((AutoY - Qui.Y) * 0.02f, -5.f, 5.f) + 1.4f * FMath::Sin(5.f * Tempo), 1500.f * FMath::Square(FMath::Clamp(1.f - Manca / 15000.f, 0.25f, 1.f)));
	if (SuonoAuto) { SuonoAuto->SetVolumeMultiplier(0.f); } // il motore e spento: si sentono solo le gomme sull'acqua
	const float Soglie[] = { 5600.f, 4700.f, 3800.f };
	if (Colpi < 3 && Manca < Soglie[Colpi]) { ++Colpi; if (S) { S->Suona(TEXT("toc"), AutoLuogo, 1.f, 0.f, 0.6f); } Lui->Scossa(0.2f); }
	if (!bParla && Manca < 3300.f) { bParla = true; Di(TEXT("VERA (davanti): Non frena."), 1.6f); }
	if (!bClacson && Manca < 2700.f) { bClacson = true; if (S) { S->Suona(TEXT("clacson"), AutoLuogo, 1.f, 0.f, 0.8f); } }
	if (!bFrena && Manca < 1500.f) { bFrena = true; if (S) { S->Suona(TEXT("stridio"), AutoLuogo, 1.f, 0.f, 0.7f); } Lui->Scossa(0.5f); }
	if (Nero < 0.f && Manca < 330.f) { Nero = 0.f; } // nero prima dell'impatto
}

// Finale C. L'alba; l'auto arriva piano, si ferma, e il motore si spegne da solo. Nessun colpo.
void AFinaleGameMode::Raccontato(float Prima, float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const float Fermata = Parte + 330.f;
	if (Prima < 4.f && Tempo >= 4.f) { Di(TEXT("ELIA: L'alba."), 1.6f); Adesso(TEXT("Aspetta"), TEXT("Sei di nuovo grande. Arriva qualcuno, piano.")); }
	if (Tempo > 5.f && !bFerma)
	{
		const float Manca = AutoX - Fermata;
		AutoX -= FMath::Clamp(0.55f * Manca, 14.f, 900.f) * Delta;
		if (Manca < 8.f) { bFerma = true; Tempo = 100.f; Prima = 100.f; }
	}
	MuoviAuto(AutoX, AutoY, 0.f, Tempo < 100.f ? 260.f : 260.f * FMath::Max(0.f, 1.f - (Tempo - 116.f)));
	if (SuonoAuto) { SuonoAuto->SetVolumeMultiplier(Tempo < 100.f ? 0.4f * FMath::Clamp(1.f - (AutoX - Fermata) / 5200.f, 0.1f, 1.f) : bParla && !StaRecitando() ? 0.f : 0.25f); }
	if (!bFerma) { return; }
	if (!bParla)
	{
		bParla = true;
		Obiettivo.Empty();
		Recita({ { 1.2f, TEXT("VERA (davanti): Buongiorno. Fa ancora un rumore.") }, { 1.f, TEXT("ELIA: Lo so. Ho sbagliato io. Tre anni fa. Un quarto di giro.") },
			{ 0.8f, TEXT("ELIA: Doveva saperlo da me. Non me lo ha mai chiesto nessuno, e io non l'ho mai detto.") }, { 1.f, TEXT("VERA (davanti): L'ha detto adesso. Ascolti.") } });
		return;
	}
	if (StaRecitando()) { Attesa_ = 0.f; return; }
	// Il motore e spento. Nessun colpo: solo il vento e un uccello che comincia.
	const float Era = Attesa_;
	Attesa_ += Delta;
	if (Era <= 0.f && S) { S->Suona(TEXT("pulsante"), AutoLuogo, 0.5f, 0.f, 0.8f); }
	if (!bDetta && Attesa_ > 4.6f) { bDetta = true; Recita({ { 0.f, TEXT("SARA: Elia! Dov'eri finito?"), 2.f }, { 1.1f, TEXT("ELIA: A sistemare una cosa. Vieni, ti racconto tutto."), 3.f } }); return; }
	if (bDetta && Nero < 0.f && Attesa_ > 1.4f) { Nero = 0.f; }
}

void AFinaleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Elia() || bFine) { return; }
	Suggerimento.Empty();
	InvitoAttivo = -1;
	const bool bAlba = Alba();
	const float Prima = Tempo;
	Tempo += DeltaSeconds;
	if (Nero < 0.f) { if (bAlba) { Raccontato(Prima, DeltaSeconds); } else { Scappato(Prima, DeltaSeconds); } }
	if (Nero < 0.f) { return; }
	Nero += DeltaSeconds;
	Buio = bAlba ? FMath::Clamp(Nero / 3.5f, 0.f, 1.f) : 1.f;
	if (!bAlba && Nero < 0.1f) { if (SuonoAuto) { SuonoAuto->SetVolumeMultiplier(0.f); } MuoviAuto(AutoX + 9000.f, AutoY, 0.f, 0.f); }
	if (Nero > (bAlba ? 5.f : 3.4f)) { bFine = true; Titoli(bAlba ? 3 : 1); }
}
