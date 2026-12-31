#include "Suoni.h"

#include "LogicaSordina.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	// Le voci suonano un poco piu forti di come sono registrate: il margine c'e, il picco piu alto e 0,71.
	constexpr float VolumeVoci = 1.25f;

	// Quanto e forte ogni file dove stanno le parole, misurato sui suoni veri. Un suono nuovo va aggiunto qui.
	float LivelloDi(const FString& Nome)
	{
		static const TMap<FString, float> Misure = {
			{ TEXT("ciclo_aria"), -14.5f }, { TEXT("ciclo_olio"), -15.f }, { TEXT("ciclo_pioggia"), -18.5f }, { TEXT("ciclo_acqua"), -23.f },
			{ TEXT("ciclo_vapore"), -25.f }, { TEXT("ciclo_fondo"), -27.f }, { TEXT("ciclo_motore"), -30.5f }, { TEXT("canzone_vera"), -17.f },
			{ TEXT("ciclo_radio_0"), -18.f }, { TEXT("ciclo_radio_1"), -25.f }, { TEXT("ciclo_radio_2"), -21.5f } };
		const float* Misura = Misure.Find(Nome);
		return Misura ? *Misura : -20.f;
	}

	float LivelloVoce(const FString& Chi)
	{
		return Sordina::Decibel(VolumeVoci) + (Chi.StartsWith(TEXT("VERA")) ? -22.3f : Chi.StartsWith(TEXT("SARA")) ? -19.5f : -21.f);
	}
}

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
	Orologio = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USuoni::Abbassa), 0.1f);
}

void USuoni::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Orologio);
	Super::Deinitialize();
}

bool USuoni::Abbassa(float Delta)
{
	float Voce = 0.f;
	bool bParla = false;
	for (const TPair<FString, TObjectPtr<UAudioComponent>>& P : Parlano)
	{
		if (!IsValid(P.Value) || !P.Value->IsPlaying()) { continue; }
		Voce = bParla ? FMath::Min(Voce, LivelloVoce(P.Key)) : LivelloVoce(P.Key);
		bParla = true;
	}
	Silenzio = bParla ? 0.f : Silenzio + Delta;
	Cicli.RemoveAll([](const FCiclo& C) { return !C.Suono.IsValid(); });
	if (!bParla && Silenzio < Sordina::Pausa) { return true; }
	const APlayerCameraManager* Vista = UGameplayStatics::GetPlayerCameraManager(this, 0);
	for (FCiclo& C : Cicli)
	{
		UAudioComponent* Suono = C.Suono.Get();
		if (!Suono->IsPlaying() || Suono->GetPlayState() == EAudioComponentPlayState::FadingOut) { continue; } // chi sta sfumando non va riacceso
		float Meta = 1.f;
		if (bParla)
		{
			const float Vicino = Suono->bAllowSpatialization && Vista ? Distanza->Attenuation.Evaluate(Suono->GetComponentTransform(), Vista->GetCameraLocation()) : 1.f;
			Meta = Sordina::Quanto(C.Livello, Suono->VolumeMultiplier * Vicino, Voce);
		}
		if (FMath::Abs(Meta - C.Ora) < 0.03f && (Meta < 1.f || C.Ora >= 1.f)) { continue; }
		Suono->AdjustVolume(Meta < C.Ora ? Sordina::Scende : bParla ? 0.4f : Sordina::Risale, Meta);
		C.Ora = Meta;
	}
	return true;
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
	if (C) { C->SetVolumeMultiplier(Volume); Cicli.Add({ C, LivelloDi(Nome), 1.f }); }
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
		? UGameplayStatics::SpawnSoundAtLocation(GetWorld(), *Voce, Vista->GetCameraLocation() + Verso->GetSafeNormal() * 250.f, FRotator::ZeroRotator, VolumeVoci, 1.f, 0.f, Distanza)
		: UGameplayStatics::SpawnSound2D(GetWorld(), *Voce, VolumeVoci));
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
