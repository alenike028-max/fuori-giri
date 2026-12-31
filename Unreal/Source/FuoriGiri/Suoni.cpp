#include "Suoni.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

void USuoni::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const TCHAR* Nomi[] = {
		TEXT("ciclo_fondo"), TEXT("ciclo_motore"), TEXT("ciclo_aria"), TEXT("ciclo_vapore"),
		TEXT("avviamento"), TEXT("colpo_pistone"), TEXT("schiacciato"),
		TEXT("passo_1"), TEXT("passo_2"), TEXT("passo_3"), TEXT("passo_4"), TEXT("salto"), TEXT("atterra"), TEXT("scatto"),
		TEXT("chiave_1"), TEXT("chiave_2"), TEXT("chiave_3"), TEXT("scintille"), TEXT("riparato"), TEXT("toc"),
		TEXT("carta"), TEXT("gancio"), TEXT("molle"), TEXT("pulsante") };
	for (const TCHAR* Nome : Nomi)
	{
		if (USoundBase* Suono = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Motore/Suoni/%s.%s"), Nome, Nome), nullptr, LOAD_NoWarn | LOAD_Quiet)) { Tutti.Add(Nome, Suono); }
	}
	// Le voci si trovano da sole: basta che il file si chiami come la battuta (Strumenti/crea_voci.py).
	IAssetRegistry& Registro = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registro.ScanPathsSynchronous({ TEXT("/Game/Motore/Suoni") });
	TArray<FAssetData> Trovati;
	Registro.GetAssetsByPath(TEXT("/Game/Motore/Suoni"), Trovati);
	for (const FAssetData& A : Trovati)
	{
		if (!A.AssetName.ToString().StartsWith(TEXT("voce_"))) { continue; }
		if (USoundBase* Suono = Cast<USoundBase>(A.GetAsset())) { Voci.Add(A.AssetName, Suono); }
	}
	// Pieno entro tre metri, poi cala fino a venticinque: la sala e larga venti.
	Distanza = NewObject<USoundAttenuation>(this);
	Distanza->Attenuation.AttenuationShapeExtents = FVector(300.f, 0.f, 0.f);
	Distanza->Attenuation.FalloffDistance = 2200.f;
}

USuoni* USuoni::Di(const UObject* Contesto)
{
	const UWorld* Mondo = GEngine->GetWorldFromContextObject(Contesto, EGetWorldErrorMode::ReturnNull);
	const UGameInstance* Gioco = Mondo ? Mondo->GetGameInstance() : nullptr;
	return Gioco ? Gioco->GetSubsystem<USuoni>() : nullptr;
}

void USuoni::Suona(const TCHAR* Nome, const FVector& Punto, float Volume, float Varia, float Tono) const
{
	const TObjectPtr<USoundBase>* Suono = Tutti.Find(Nome);
	if (!Suono) { return; }
	UGameplayStatics::PlaySoundAtLocation(GetWorld(), *Suono, Punto, FRotator::ZeroRotator, Volume, Tono * FMath::FRandRange(1.f - Varia, 1.f + Varia), 0.f, Distanza);
}

void USuoni::Tocco(const TCHAR* Nome, float Volume, float Tono) const
{
	if (const TObjectPtr<USoundBase>* Suono = Tutti.Find(Nome)) { UGameplayStatics::PlaySound2D(GetWorld(), *Suono, Volume, Tono); }
}

UAudioComponent* USuoni::Ciclo(const TCHAR* Nome, float Volume, const FVector* Punto) const
{
	const TObjectPtr<USoundBase>* Suono = Tutti.Find(Nome);
	if (!Suono) { return nullptr; }
	UAudioComponent* C = Punto
		? UGameplayStatics::SpawnSoundAtLocation(GetWorld(), *Suono, *Punto, FRotator::ZeroRotator, 1.f, 1.f, 0.f, Distanza, nullptr, false)
		: UGameplayStatics::SpawnSound2D(GetWorld(), *Suono, 1.f, 1.f, 0.f, nullptr, false, false);
	if (C) { C->SetVolumeMultiplier(Volume); }
	return C;
}

float USuoni::Parla(const FString& Battuta, const FVector* Verso)
{
	FString Nome;
	for (const TCHAR C : Battuta.ToLower())
	{
		if (C >= TEXT('a') && C <= TEXT('z')) { Nome.AppendChar(C); }
	}
	const TObjectPtr<USoundBase>* Voce = Voci.Find(*(TEXT("voce_") + Nome.Left(40)));
	if (!Voce) { return 0.f; }
	FString Chi, Resto;
	Battuta.Split(TEXT(":"), &Chi, &Resto);
	if (UAudioComponent* Prima = Parlano.FindRef(Chi)) { if (IsValid(Prima)) { Prima->FadeOut(0.15f, 0.f); } }
	// Vicino o lontano e gia nel file; qui conta solo la direzione, quindi il punto resta dentro la zona a volume pieno.
	const APlayerCameraManager* Vista = UGameplayStatics::GetPlayerCameraManager(this, 0);
	Parlano.Add(Chi, Verso && Vista
		? UGameplayStatics::SpawnSoundAtLocation(GetWorld(), *Voce, Vista->GetCameraLocation() + Verso->GetSafeNormal() * 250.f, FRotator::ZeroRotator, 1.f, 1.f, 0.f, Distanza)
		: UGameplayStatics::SpawnSound2D(GetWorld(), *Voce, 1.f));
	return (*Voce)->GetDuration();
}
