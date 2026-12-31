#include "EffettiSala.h"

#include "Suoni.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "EliaCharacter.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr int32 MassimoScintille = 260;
	constexpr int32 MassimoSbuffi = 240;
	constexpr int32 MassimoPolvere = 320;
	const FTransform Nascosto(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

AEffettiSala::AEffettiSala()
{
	PrimaryActorTick.bCanEverTick = true;
	auto Crea = [this](const TCHAR* Nome)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nome);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->NumCustomDataFloats = 1;
		return C;
	};
	FormeScintille = Crea(TEXT("Scintille"));
	RootComponent = FormeScintille;
	FormeSbuffi = Crea(TEXT("Sbuffi"));
	FormeSbuffi->SetupAttachment(RootComponent);
	FormePolvere = Crea(TEXT("Polvere"));
	FormePolvere->SetupAttachment(RootComponent);
	Bagliore = CreateDefaultSubobject<UPointLightComponent>(TEXT("Bagliore"));
	Bagliore->SetupAttachment(RootComponent);
	Bagliore->SetUsingAbsoluteLocation(true);
	Bagliore->SetIntensityUnits(ELightUnits::Candelas);
	Bagliore->SetIntensity(0.f);
	Bagliore->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
	Bagliore->SetAttenuationRadius(500.f);
	Bagliore->SetSourceRadius(12.f);
	Bagliore->SetSoftSourceRadius(40.f);
	Bagliore->SetSpecularScale(0.15f);
	Bagliore->SetCastShadows(false);
	Bagliore->SetVolumetricScatteringIntensity(0.2f);
	Bagliore->SetVisibility(false);
}

void AEffettiSala::BeginPlay()
{
	Super::BeginPlay();
	auto Prepara = [](UInstancedStaticMeshComponent* C, TArray<FGranello>& Grani, const TCHAR* Mesh, const TCHAR* Materiale, int32 Quanti)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Materiale, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!M) { return; } // materiali non ancora importati: si gioca senza effetti
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
		C->SetMaterial(0, M);
		Grani.SetNum(Quanti);
		for (int32 i = 0; i < Quanti; ++i) { C->AddInstance(Nascosto); }
	};
	Prepara(FormeScintille, GraniScintille, TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Game/Motore/Sala/MI_scintilla.MI_scintilla"), MassimoScintille);
	Prepara(FormeSbuffi, GraniSbuffi, TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("/Game/Motore/Sala/MI_nuvola.MI_nuvola"), MassimoSbuffi);
	TArray<FGranello> Segnaposto;
	Prepara(FormePolvere, Segnaposto, TEXT("/Engine/BasicShapes/Plane.Plane"), TEXT("/Game/Motore/Sala/MI_polvere.MI_polvere"), MassimoPolvere);
	for (int32 i = 0; i < Segnaposto.Num(); ++i) { GraniPolvere.Add(FVector(FMath::FRand(), FMath::FRand(), FMath::FRand())); }
}

void AEffettiSala::Scintille(const FVector& Punto, const FVector& Verso, int32 Quante)
{
	if (GraniScintille.Num() == 0) { return; }
	FHitResult Sotto;
	const bool bTerra = GetWorld()->LineTraceSingleByChannel(Sotto, Punto + Verso * 15.f, Punto + Verso * 15.f - FVector(0.f, 0.f, 600.f), ECC_Visibility);
	Bagliore->SetWorldLocation(Punto + Verso * 62.f + FVector(0.f, 0.f, 34.f)); // da vicino al metallo diventerebbe una macchia bianca
	Fiamma = FMath::Min(1.f, Fiamma + 0.09f * Quante);
	for (int32 i = 0; i < Quante; ++i)
	{
		FGranello& G = GraniScintille[ProssimaScintilla];
		ProssimaScintilla = (ProssimaScintilla + 1) % GraniScintille.Num();
		G.Posto = Punto;
		G.Velocita = FMath::VRandCone(Verso, 0.9f) * FMath::FRandRange(150.f, 480.f) + FVector(0.f, 0.f, 120.f);
		G.Eta = 0.f;
		G.Vita = FMath::FRandRange(0.25f, 1.1f);
		G.Terra = bTerra ? Sotto.ImpactPoint.Z : -1.e6f;
		G.Misura = FMath::FRandRange(0.10f, 0.26f); // si guardano da mezzo metro
		G.Peso = 1.f; G.Forza = 1.f; G.bGoccia = false;
	}
}

void AEffettiSala::Brace(const FVector& Punto, const FVector& Velocita)
{
	if (GraniScintille.Num() == 0) { return; }
	FGranello& G = GraniScintille[ProssimaScintilla];
	ProssimaScintilla = (ProssimaScintilla + 1) % GraniScintille.Num();
	G.Posto = Punto; G.Velocita = Velocita; G.Eta = 0.f; G.Vita = FMath::FRandRange(1.6f, 3.6f); G.Terra = -1.e6f;
	G.Misura = FMath::FRandRange(0.25f, 0.6f); G.Peso = -0.02f; G.Forza = 0.8f; G.bGoccia = false;
}

void AEffettiSala::Goccia(const FVector& Punto)
{
	if (GraniScintille.Num() == 0) { return; }
	FHitResult Sotto;
	const bool bTerra = GetWorld()->LineTraceSingleByChannel(Sotto, Punto - FVector(0.f, 0.f, 20.f), Punto - FVector(0.f, 0.f, 2600.f), ECC_Visibility);
	FGranello& G = GraniScintille[ProssimaScintilla];
	ProssimaScintilla = (ProssimaScintilla + 1) % GraniScintille.Num();
	G.Posto = Punto; G.Velocita = FVector(0.f, 0.f, -20.f); G.Eta = 0.f; G.Vita = 3.f; G.Terra = bTerra ? Sotto.ImpactPoint.Z : -1.e6f;
	G.Misura = FMath::FRandRange(0.5f, 0.9f); G.Peso = 1.f; G.Forza = 0.12f; G.bGoccia = true;
}

void AEffettiSala::Sbuffo(const FVector& Punto, const FVector& Velocita, float Misura, float Vita, float Densita)
{
	if (GraniSbuffi.Num() == 0) { return; }
	FGranello& G = GraniSbuffi[ProssimoSbuffo];
	ProssimoSbuffo = (ProssimoSbuffo + 1) % GraniSbuffi.Num();
	G.Posto = Punto;
	G.Velocita = Velocita + FMath::VRand() * Velocita.Size() * 0.25f;
	G.Eta = 0.f;
	G.Vita = Vita * FMath::FRandRange(0.8f, 1.2f);
	G.Misura = Misura * FMath::FRandRange(0.8f, 1.2f);
	G.Densita = Densita;
}

void AEffettiSala::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	for (int32 i = 0; i < GraniScintille.Num(); ++i)
	{
		FGranello& G = GraniScintille[i];
		if (G.Vita <= 0.f) { continue; }
		G.Eta += DeltaSeconds;
		if (G.Eta >= G.Vita) { G.Vita = 0.f; FormeScintille->UpdateInstanceTransform(i, Nascosto, false); continue; }
		G.Velocita.Z -= 980.f * G.Peso * DeltaSeconds;
		if (G.Peso < 0.f) { G.Velocita += FMath::VRand() * 220.f * DeltaSeconds; } // le braci vagano
		G.Posto += G.Velocita * DeltaSeconds;
		if (G.bGoccia && G.Posto.Z < G.Terra && G.Velocita.Z < 0.f)
		{
			// Scoppia: una corona di schizzi, un tonfo piccolo, e sparisce.
			for (int32 k = 0; k < 3; ++k) { Sbuffo(FVector(G.Posto.X, G.Posto.Y, G.Terra + 3.f), FVector(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), 60.f), 12.f, 0.45f, 0.30f); }
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("tuffo"), G.Posto, 0.10f, 0.2f, 2.6f); }
			G.Vita = 0.f;
			FormeScintille->UpdateInstanceTransform(i, Nascosto, false);
			continue;
		}
		if (G.Posto.Z < G.Terra && G.Velocita.Z < 0.f)
		{
			// Rimbalza e si sparpaglia, perdendo forza a ogni colpo.
			G.Posto.Z = G.Terra + 0.2f;
			G.Velocita = FVector(G.Velocita.X * 0.6f, G.Velocita.Y * 0.6f, G.Velocita.Z * -0.38f) + FMath::VRand() * 35.f;
		}
		// Allungata nella direzione in cui vola.
		// Vicino agli occhi si assottiglia: altrimenti una scintilla sembra un'asse.
		const APlayerCameraManager* Occhi = UGameplayStatics::GetPlayerCameraManager(this, 0);
		const float Vicina = Occhi ? FMath::Clamp(FVector::Dist(Occhi->GetCameraLocation(), G.Posto) / 90.f, 0.12f, 1.f) : 1.f;
		const FVector Scala(FMath::Clamp(G.Velocita.Size() * 0.02f, 1.f, 9.f) * Vicina / 100.f, G.Misura * Vicina / 100.f, G.Misura * Vicina / 100.f);
		FormeScintille->UpdateInstanceTransform(i, FTransform(G.Velocita.ToOrientationQuat(), G.Posto, Scala), false);
		FormeScintille->SetCustomDataValue(i, 0, G.Forza * (G.bGoccia ? 1.f : 1.f - G.Eta / G.Vita));
	}
	// Solo le posizioni: rifare tutto il componente a ogni fotogramma costa di piu.
	FormeScintille->MarkRenderInstancesDirty();
	Fiamma = FMath::FInterpTo(Fiamma, 0.f, DeltaSeconds, 9.f);
	Bagliore->SetVisibility(Fiamma > 0.02f);
	Bagliore->SetIntensity(0.55f * Fiamma * FMath::FRandRange(0.6f, 1.f));

	const APlayerCameraManager* Vista = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Vista) { return; }
	const FQuat VersoVista = FRotationMatrix::MakeFromZX(-Vista->GetCameraRotation().Vector(), FVector::UpVector).ToQuat();
	for (int32 i = 0; i < GraniSbuffi.Num(); ++i)
	{
		FGranello& G = GraniSbuffi[i];
		if (G.Vita <= 0.f) { continue; }
		G.Eta += DeltaSeconds;
		if (G.Eta >= G.Vita) { G.Vita = 0.f; FormeSbuffi->UpdateInstanceTransform(i, Nascosto, false); continue; }
		const float T = G.Eta / G.Vita;
		G.Velocita *= FMath::Exp(-1.5f * DeltaSeconds);
		G.Posto += (G.Velocita + FVector(0.f, 0.f, 18.f)) * DeltaSeconds;
		FormeSbuffi->UpdateInstanceTransform(i, FTransform(VersoVista * FQuat(FVector::UpVector, i * 2.4f + (i % 2 ? 0.5f : -0.5f) * T), G.Posto, FVector(G.Misura * (0.5f + 1.5f * T) / 100.f)), false);
		FormeSbuffi->SetCustomDataValue(i, 0, G.Densita * FMath::Min(T * 8.f, 1.f) * (1.f - T));
	}
	FormeSbuffi->MarkRenderInstancesDirty();
	Polvere(DeltaSeconds, Vista->GetCameraLocation(), VersoVista);
}

void AEffettiSala::Polvere(float Delta, const FVector& Vista, const FQuat& Verso)
{
	const AEliaCharacter* Lui = Cast<AEliaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Lui || GraniPolvere.Num() == 0 || Delta <= 0.f) { return; }
	const bool bRegia = Lui->InRegia();
	const bool bStacco = bRegia != bRegiaPrima || FVector::Dist(Vista, VistaPrima) > 150.f;
	bRegiaPrima = bRegia;
	// Dopo uno stacco i granelli ricompaiono piano.
	Compare = bStacco ? 0.f : FMath::Min(1.f, Compare + Delta);
	const FVector Moto = bStacco ? FVector::ZeroVector : (Vista - VistaPrima) / Delta;
	VistaPrima = Vista;
	// Nelle scene da vicino Elia e alto un dito: scatola e granelli rimpiccioliscono con lui.
	const float Lato = bRegia ? 70.f : 380.f;
	const float Grana = bRegia ? 0.18f : 1.f;
	Aria = FMath::VInterpTo(Aria, bRegia ? FVector::ZeroVector : Lui->Corrente(), Delta, 5.f);
	const FVector Occhio = Verso.GetAxisZ();
	const float Ora = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < GraniPolvere.Num(); ++i)
	{
		// Ognuno galleggia per conto suo; il vento li porta via tutti.
		const float Seme = i * 7.31f;
		const FVector Galleggia(FMath::PerlinNoise1D(Ora * 0.3f + Seme), FMath::PerlinNoise1D(Ora * 0.3f + Seme + 100.f), FMath::PerlinNoise1D(Ora * 0.25f + Seme + 200.f) - 0.12f);
		const FVector Corsa = Galleggia * 16.f * Grana + Aria * (0.7f + 0.3f * FMath::Frac(Seme));
		FVector& G = GraniPolvere[i];
		G += Corsa * Delta / Lato;
		// La scatola segue gli occhi: chi esce da un lato rientra dall'altro.
		FVector Qui;
		for (int32 k = 0; k < 3; ++k)
		{
			G[k] = FMath::Frac(G[k]);
			Qui[k] = (FMath::Frac(G[k] - Vista[k] / Lato) - 0.5f) * Lato;
		}
		const float Lontano = Qui.Size() / Lato;
		const float Forza = Compare * FMath::SmoothStep(0.06f, 0.16f, Lontano) * (1.f - FMath::SmoothStep(0.36f, 0.5f, Lontano));
		// Con il vento, o correndo, il granello diventa un segno sottile.
		const FVector Relativa = Corsa - Moto;
		const FVector Piano = Relativa - Occhio * (Relativa | Occhio);
		const float Misura = Grana * (0.05f + 0.10f * FMath::Square(FMath::Frac(Seme * 3.7f)));
		const float Lungo = Misura + FMath::Min(Piano.Size() * 0.006f, 9.f * Grana);
		const FQuat Gira = Piano.SizeSquared() > 1.f ? FRotationMatrix::MakeFromZX(Occhio, Piano).ToQuat() : Verso;
		FormePolvere->UpdateInstanceTransform(i, FTransform(Gira, Vista + Qui, FVector(Lungo, Misura, Misura) / 100.f), true);
		FormePolvere->SetCustomDataValue(i, 0, 0.6f * Forza * FMath::Lerp(1.f, 0.35f, FMath::Min(1.f, Lungo / (8.f * Grana))));
	}
	FormePolvere->MarkRenderInstancesDirty();
}
