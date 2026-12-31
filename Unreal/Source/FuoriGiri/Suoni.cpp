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
	// Tutti i suoni della cartella, senza elenchi da tenere aggiornati: un nome dimenticato era un suono muto.
	// Le voci hanno il nome della battuta (Strumenti/crea_voci.py).
	IAssetRegistry& Registro = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registro.ScanPathsSynchronous({ TEXT("/Game/Motore/Suoni") });
	TArray<FAssetData> Trovati;
	Registro.GetAssetsByPath(TEXT("/Game/Motore/Suoni"), Trovati);
	for (const FAssetData& A : Trovati)
	{
		USoundBase* Suono = Cast<USoundBase>(A.GetAsset());
		if (!Suono) { continue; }
		(A.AssetName.ToString().StartsWith(TEXT("voce_")) ? Voci : Tutti).Add(A.AssetName, Suono);
	}
	UE_LOG(LogTemp, Display, TEXT("SUONI %d, voci %d"), Tutti.Num(), Voci.Num());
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

float USuoni::Volume(const TCHAR* Chi) const
{
	float Forte = 0.f;
	for (const TPair<FString, TObjectPtr<UAudioComponent>>& Voce : Parlano)
	{
		// "BRUNO" e "BRUNO (davanti)" sono la stessa bocca. Il volume sta nel file: lo prepara importa_suoni.py.
		float Ora = 0.f;
		if (Voce.Key.StartsWith(Chi) && IsValid(Voce.Value) && Voce.Value->GetCookedEnvelopeData(Ora)) { Forte = FMath::Max(Forte, Ora); }
	}
	return Forte;
}
