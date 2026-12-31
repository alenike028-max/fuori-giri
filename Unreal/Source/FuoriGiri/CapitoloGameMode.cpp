#include "CapitoloGameMode.h"

#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/SpotLight.h"
#include "Components/SpotLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Camera/PlayerCameraManager.h"
#include "CilindroController.h"
#include "CilindroHUD.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Gigante.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Ricordi.h"
#include "Schizzo.h"
#include "Suoni.h"
#include "UObject/UObjectIterator.h"

namespace
{
	constexpr float DurataVarco = 1.7f;
	constexpr float DurataArrivo = 1.9f;
	constexpr float DurataSchizzo = 3.f; // da quando lo schermo e nero
	// I pezzi modellati stanno in Sala; alberi, auto e persone veri un piano sopra.
	FString Percorso(const TCHAR* Nome) { return FString::Printf(TEXT("/Game/Motore/%s%s.%s"), FString(Nome).StartsWith(TEXT("ver")) ? TEXT("") : TEXT("Sala/"), Nome, Nome); }
}

ACapitoloGameMode::ACapitoloGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AEliaCharacter::StaticClass();
	HUDClass = ACilindroHUD::StaticClass();
	PlayerControllerClass = ACilindroController::StaticClass();
}

void ACapitoloGameMode::StartPlay()
{
	Effetti = GetWorld()->SpawnActor<AEffettiSala>();
	bDalBuio = UGameplayStatics::HasOption(OptionsString, TEXT("dalbuio"));
	Buio = bDalBuio ? 1.f : 0.f;
	SchizzoDa = UGameplayStatics::ParseOption(OptionsString, TEXT("da"));
	if (bDalBuio && !SchizzoDa.IsEmpty())
	{
		// Durante il caricamento e rimasto fermo sullo schermo: qui riparte gia finito e svanisce.
		SchizzoA = GetWorld()->GetMapName();
		SchizzoTempo = DurataSchizzo;
		SchizzoAlfa = 1.f;
	}
	Super::StartPlay();
}

void ACapitoloGameMode::Adesso(const FString& Cosa, const FString& Come)
{
	if (Obiettivo == Cosa && AiutiPer == Cosa && AiutiOra.Num()) { return; } // si puo richiamare a ogni fotogramma
	Obiettivo = Cosa;
	AiutiPer = Cosa;
	AiutiOra.Reset();
	Come.ParseIntoArray(AiutiOra, TEXT("|"));
	Visti = 0;
	TempoFermo_ = 0.f;
}

void ACapitoloGameMode::Compito(int32 Quale, const TCHAR* Cosa, const TCHAR* Come) { Compiti.Add(Quale, { Cosa, Come }); }

float ACapitoloGameMode::AttesaAiuto() const { return FMath::Max(0.f, float(UltimoAiuto + 25.0 - GetWorld()->GetRealTimeSeconds())); }

bool ACapitoloGameMode::ChiediAiuto()
{
	if (Visti >= AiutiOra.Num() || AttesaAiuto() > 0.f) { return false; }
	++Visti;
	UltimoAiuto = GetWorld()->GetRealTimeSeconds();
	return true;
}

void ACapitoloGameMode::AggiornaAiuto(float Delta)
{
	if (Obiettivo != ObiettivoPrima || Riparati != RiparatiPrima)
	{
		if (Obiettivo != AiutiPer) { AiutiOra.Reset(); AiutiPer = Obiettivo; Visti = 0; }
		ObiettivoPrima = Obiettivo;
		RiparatiPrima = Riparati;
		TempoFermo_ = 0.f;
	}
	if (Obiettivo.IsEmpty() || InUscita() || !AiutiOra.Num()) { return; }
	TempoFermo_ += Delta;
	if (TempoFermo_ < 60.f) { return; }
	// Chi non va avanti da un minuto riceve il primo suggerimento; se non basta, il successivo.
	TempoFermo_ = 20.f;
	if (Visti < AiutiOra.Num()) { ++Visti; }
	Consiglia(AiutiOra[Visti - 1], 9.f);
}

bool ACapitoloGameMode::TocaA(int32 Quale) const
{
#if !UE_BUILD_SHIPPING
	static const bool bTutti = FParse::Param(FCommandLine::Get(), TEXT("puntiliberi")); // per fotografare ogni gesto
	if (bTutti && Quale != PuntoVarco) { return true; }
#endif
	if (Quale == PuntoVarco) { return !StaRecitando() || AttesaUscita > 16.f; }
	if (Quale == PuntoRicordo) { return true; }
	return Attivo(Quale) && (!Guasti[Quale] || !InOrdine() || Quale == AccesoOra);
}

// Il guasto dopo si accende quando quello prima e a posto e nessuno sta parlando: cosi chi corre non si perde niente.
void ACapitoloGameMode::AggiornaTurno(float Delta)
{
	AttesaUscita = PuntoVarco >= 0 ? AttesaUscita + Delta : 0.f;
	int32 Prossimo = -1;
	for (int32 i = 0; i < Punti.Num() && Prossimo < 0; ++i) { if (Guasti[i] && Progresso[i] < 1.f) { Prossimo = i; } }
	if (Prossimo == AccesoOra) { AttesaTurno = 0.f; return; }
	AttesaTurno += Delta;
	if (Prossimo >= 0 && (!Attivo(Prossimo) || (StaRecitando() && AttesaTurno < 16.f))) { return; }
	AccesoOra = Prossimo;
	AttesaTurno = 0.f;
	if (Prossimo < 0) { return; }
	if (InOrdine() && Riparati > 0)
	{
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scintille"), Punti[Prossimo], 0.8f, 0.05f, 0.9f); }
		Effetti->Scintille(Punti[Prossimo], Uscite[Prossimo], 40);
	}
	// Anche se il titolo e gia quello, valgono gli aiuti del compito: sono loro a dire dove tenere premuto E.
	if (const FCompito* C = Compiti.Find(Prossimo)) { AiutiPer.Empty(); Adesso(C->Cosa, C->Come); }
}

void ACapitoloGameMode::Aria(EAria Cosa, float Quanta) { Arie.Add({ Cosa, Quanta, 0.f }); }

// Attorno a chi cammina, dove di solito non guarda nessuno: un filo di vapore dal pavimento, una goccia dal soffitto, una brace che sale.
void ACapitoloGameMode::AggiornaAria(float Delta)
{
	const APlayerCameraManager* Vista = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Vista || !Effetti || !Arie.Num()) { return; }
	const FVector Occhio = Vista->GetCameraLocation(), Avanti = Vista->GetCameraRotation().Vector().GetSafeNormal2D();
	const FVector Lato(-Avanti.Y, Avanti.X, 0.f);
	FCollisionQueryParams Io(NAME_None, false, Elia());
	for (FAria& A : Arie)
	{
		A.Pausa -= Delta;
		if (A.Pausa > 0.f) { continue; }
		const float Ogni = A.Cosa == EAria::Vapore ? 0.42f : A.Cosa == EAria::Braci ? 0.10f : 0.62f;
		A.Pausa = Ogni * FMath::FRandRange(0.5f, 1.5f) / FMath::Max(0.05f, A.Quanta);
		const FVector P = Occhio + Avanti * FMath::FRandRange(180.f, 1500.f) + Lato * FMath::FRandRange(-850.f, 850.f);
		FHitResult Urto;
		if (A.Cosa == EAria::Gocce)
		{
			// Cade solo dove sopra c'e davvero qualcosa a cui stare appesa.
			if (GetWorld()->LineTraceSingleByChannel(Urto, P, P + FVector(0.f, 0.f, 1500.f), ECC_Visibility, Io)) { Effetti->Goccia(Urto.ImpactPoint - FVector(0.f, 0.f, 3.f)); }
			else { Effetti->Goccia(P + FVector(0.f, 0.f, 620.f)); }
			continue;
		}
		const bool bTerra = GetWorld()->LineTraceSingleByChannel(Urto, P, P - FVector(0.f, 0.f, 700.f), ECC_Visibility, Io);
		if (A.Cosa == EAria::Vapore) { if (bTerra) { Effetti->Sbuffo(Urto.ImpactPoint + FVector(0.f, 0.f, 8.f), FVector(FMath::FRandRange(-16.f, 16.f), FMath::FRandRange(-16.f, 16.f), FMath::FRandRange(26.f, 60.f)), FMath::FRandRange(110.f, 230.f), 5.5f, 0.055f); } }
		else { Effetti->Brace((bTerra ? Urto.ImpactPoint : P - FVector(0.f, 0.f, 200.f)) + FVector(0.f, 0.f, FMath::FRandRange(5.f, 260.f)), FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(35.f, 120.f))); }
	}
}

void ACapitoloGameMode::AggiornaSogno(float Delta)
{
	AEliaCharacter* Lui = Elia();
	if (!Lui || (RestaSogno <= 0.f && Sogno_ <= 0.f)) { return; }
	RestaSogno -= Delta;
	const float Prima = Sogno_;
	Sogno_ = FMath::FInterpConstantTo(Sogno_, RestaSogno > 0.f && !InUscita() ? 1.f : 0.f, Delta, RestaSogno > 0.f ? 0.8f : 0.6f);
	const float Q = FMath::SmoothStep(0.f, 1.f, Sogno_), Ora = GetWorld()->GetTimeSeconds();
	Lui->Sogna(Q * SognoMassimo);
	const FVector Occhi = Lui->Occhi(), Avanti = Lui->GetControlRotation().Vector().GetSafeNormal2D(), Lato(-Avanti.Y, Avanti.X, 0.f);
	if (!GocceSogno)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Percorso(TEXT("notte_sospesa")), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) { return; }
		AActor* Portatore = GetWorld()->SpawnActor<AActor>();
		GocceSogno = NewObject<UInstancedStaticMeshComponent>(Portatore);
		GocceSogno->SetStaticMesh(Mesh);
		GocceSogno->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GocceSogno->SetCastShadow(false);
		Portatore->SetRootComponent(GocceSogno);
		GocceSogno->RegisterComponent();
		for (int32 k = 0; k < 130; ++k) { GocceSogno->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), true); PostiGocce.Add(FVector::ZeroVector); }
		Candelina = Pezzo(TEXT("notte_candelina"), Occhi);
		LuceCandelina = Chiarore(Occhi, FLinearColor(1.f, 0.62f, 0.26f), 0.f, 420.f);
	}
	if (Prima <= 0.f)
	{
		// Compaiono dove lui sta guardando, a mezz'aria, come se fossero sempre state li.
		for (FVector& P : PostiGocce) { P = Occhi + Avanti * FMath::FRandRange(40.f, 900.f) + Lato * FMath::FRandRange(-420.f, 420.f) + FVector(0.f, 0.f, FMath::FRandRange(-120.f, 260.f)); }
		if (Candelina) { Candelina->SetActorLocation(Occhi + Avanti * 165.f + Lato * 62.f - FVector(0.f, 0.f, 26.f)); }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("vetro"), Occhi + Avanti * 200.f, 0.22f, 0.f, 0.45f); }
	}
	for (int32 k = 0; k < PostiGocce.Num(); ++k)
	{
		// Cadono di un dito al secondo, e chi ci cammina in mezzo le scosta.
		FVector& P = PostiGocce[k];
		P.Z -= (3.f + 40.f * FMath::Square(1.f - Q)) * Delta;
		FVector Da = P - Occhi;
		if (Da.SizeSquared() > 1100.f * 1100.f || (Da | Avanti) < -260.f) { P = Occhi + Avanti * FMath::FRandRange(420.f, 980.f) + Lato * FMath::FRandRange(-460.f, 460.f) + FVector(0.f, 0.f, FMath::FRandRange(-110.f, 280.f)); Da = P - Occhi; }
		if (Da.SizeSquared() < 60.f * 60.f) { P += Da.GetSafeNormal() * 110.f * Delta; }
		const float Grande = Q * (0.45f + 1.1f * FMath::Frac(k * 0.618f));
		GocceSogno->UpdateInstanceTransform(k, FTransform(FRotator(6.f * FMath::Sin(Ora + k), 40.f * k, 0.f), P, FVector(Grande)), true, k == PostiGocce.Num() - 1, true);
	}
	if (Candelina)
	{
		const FVector Voluto = Occhi + Avanti * 165.f + Lato * 62.f + FVector(0.f, 0.f, -26.f + 3.f * FMath::Sin(1.1f * Ora));
		Candelina->SetActorLocationAndRotation(FMath::VInterpTo(Candelina->GetActorLocation(), Voluto, Delta, 1.4f), FRotator(4.f * FMath::Sin(0.8f * Ora), 0.f, 5.f * FMath::Cos(0.7f * Ora)));
		Candelina->SetActorScale3D(FVector(FMath::Max(0.001f, Q)));
		Candelina->SetActorHiddenInGame(Q < 0.02f || bSenzaCandelina);
		LuceCandelina->SetActorLocation(Candelina->GetActorLocation() + FVector(0.f, 0.f, 16.f));
		LuceCandelina->PointLightComponent->SetIntensity((bSenzaCandelina ? 0.f : 1.7f) * Q * (0.86f + 0.14f * FMath::PerlinNoise1D(9.f * Ora)));
	}
}

void ACapitoloGameMode::Nebbia(float Quanta)
{
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		UExponentialHeightFogComponent* N = It->GetComponent();
		N->SetFogDensity(N->FogDensity * Quanta);
		N->SecondFogData.FogDensity *= Quanta;
		N->MarkRenderStateDirty();
	}
}

// L'officina vera, quarantacinque volte piu grande: il fondale di chi e alto un dito. Origine: il centro del ponte, a terra.
void ACapitoloGameMode::Fondale(const FVector& Origine, float Yaw, float Alzata, bool bAuto)
{
	constexpr float Grande = 45.f;
	const FRotator Gira(0.f, Yaw, 0.f);
	auto Metti = [&](const TCHAR* Nome, const FVector& Dove)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Motore/%s.%s"), Nome, Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) { return; }
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(Origine + Gira.RotateVector(Dove * Grande), Gira);
		A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
		A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		A->GetStaticMeshComponent()->SetCastShadow(false);
		A->SetActorScale3D(FVector(Grande));
	};
	Metti(TEXT("a1_statico"), FVector::ZeroVector);
	Metti(TEXT("veri_arredi"), FVector::ZeroVector);
	if (bAuto)
	{
		Metti(TEXT("auto_scura"), FVector(0.f, 0.f, 32.f + Alzata));
		Metti(TEXT("auto_dentro"), FVector(0.f, 0.f, 32.f + Alzata));
		Metti(TEXT("auto_cofano"), FVector(-73.f, 0.f, 127.f + Alzata));
	}
	// Le stesse luci della stanza vera: a questa distanza servono migliaia di volte piu forti.
	struct FLume { FVector Da, A; FLinearColor Colore; float Forza; };
	for (const FLume& L : { FLume{ FVector(-330.f, -120.f, 330.f), FVector(-150.f, 0.f, 80.f), FLinearColor(0.70f, 0.85f, 1.f), 90000.f }, FLume{ FVector(330.f, 150.f, 330.f), FVector(150.f, -50.f, 60.f), FLinearColor(0.55f, 0.74f, 1.f), 70000.f },
		FLume{ FVector(-380.f, 300.f, 280.f), FVector(-360.f, 430.f, 90.f), FLinearColor(1.f, 0.66f, 0.36f), 60000.f }, FLume{ FVector(60.f, -330.f, 320.f), FVector(60.f, -470.f, 120.f), FLinearColor(0.55f, 0.72f, 1.f), 60000.f } })
	{
		ASpotLight* F = Faro(Origine + Gira.RotateVector(L.Da * Grande), Origine + Gira.RotateVector(L.A * Grande), L.Colore, L.Forza, 72.f, 34000.f, 0.f);
		F->SpotLightComponent->SetCastShadows(false);
	}
}

void ACapitoloGameMode::Sbarra(int32 Quale, const FVector& Centro, const FVector& Misure, const TCHAR* Perche, bool bSubito, bool bScintille)
{
	Getti.Add({ Quale, Centro, Misure, Perche, bSubito, bScintille, 0.f, 0.f });
	MuriGetti.Add(Solido(Centro, Misure));
	LuciGetti.Add(Chiarore(Centro - FVector(0.f, 0.f, Misure.Z * 0.5f - 90.f), FLinearColor(1.f, 0.74f, 0.50f), 7.f, 520.f));
	const USuoni* S = USuoni::Di(this);
	SuoniGetti.Add(S ? S->Ciclo(bScintille ? TEXT("ciclo_aria") : TEXT("ciclo_vapore"), bScintille ? 0.3f : 0.55f, &Centro) : nullptr);
}

void ACapitoloGameMode::AggiornaGetti(float Delta)
{
	const AEliaCharacter* Lui = Elia();
	for (int32 k = Getti.Num() - 1; k >= 0; --k)
	{
		FGetto& G = Getti[k];
		const FVector Meta = G.Misure * 0.5f;
		const bool bFatto = Libero(G.Quale);
		if (bFatto) { G.Attesa += Delta; }
		if (bFatto && (G.bSubito || !StaRecitando() || G.Attesa > 14.f))
		{
			// Il getto si spegne con un ultimo sbuffo: la strada e aperta.
			for (int32 i = 0; i < 10; ++i) { Effetti->Sbuffo(G.Centro + FVector(FMath::FRandRange(-Meta.X, Meta.X), FMath::FRandRange(-Meta.Y, Meta.Y), -Meta.Z + 30.f), FVector(0.f, 0.f, 240.f), 170.f, 1.4f, 0.35f); }
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), G.Centro, 0.9f, 0.05f, 0.8f); }
			if (SuoniGetti[k]) { SuoniGetti[k]->FadeOut(0.7f, 0.f); }
			if (MuriGetti[k]) { MuriGetti[k]->Destroy(); }
			if (LuciGetti[k]) { LuciGetti[k]->Destroy(); }
			Getti.RemoveAt(k); MuriGetti.RemoveAt(k); SuoniGetti.RemoveAt(k); LuciGetti.RemoveAt(k);
			continue;
		}
		if (!Lui) { continue; }
		const FVector Da = Lui->GetActorLocation() - G.Centro;
		if (Da.SizeSquared2D() > FMath::Square(3200.f)) { continue; } // lontano non si vede: niente sprechi
		G.Pausa -= Delta;
		if (G.bScintille)
		{
			// Corrente libera: cade a grappoli dal bordo alto, con un lampo azzurro.
			const bool bScocca = G.Pausa <= 0.f;
			if (bScocca)
			{
				G.Pausa = FMath::FRandRange(0.05f, 0.16f);
				const FVector Dove = G.Centro + FVector(0.f, FMath::FRandRange(-Meta.Y, Meta.Y), FMath::FRandRange(0.1f, 0.9f) * Meta.Z);
				Effetti->Scintille(Dove, -FVector::UpVector, 7);
				if (FMath::FRand() < 0.16f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scintille"), Dove, 0.5f, 0.15f, 1.3f); } }
				LuciGetti[k]->SetActorLocation(Dove);
			}
			LuciGetti[k]->PointLightComponent->SetLightColor(FLinearColor(0.45f, 0.68f, 1.f));
			LuciGetti[k]->PointLightComponent->SetIntensity(bScocca ? 26.f : LuciGetti[k]->PointLightComponent->Intensity * FMath::Exp(-14.f * Delta));
		}
		else if (G.Pausa <= 0.f)
		{
			G.Pausa = 0.05f;
			for (int32 i = 0; i < 2; ++i)
			{
				const FVector Dove = G.Centro + FVector(FMath::FRandRange(-Meta.X, Meta.X), FMath::FRandRange(-Meta.Y, Meta.Y), -Meta.Z + 12.f);
				Effetti->Sbuffo(Dove, FVector(0.f, 0.f, FMath::FRandRange(300.f, 460.f)), 105.f, 1.05f, 0.42f);
			}
		}
		if (FMath::Abs(Da.X) < Meta.X + 95.f && FMath::Abs(Da.Y) < Meta.Y + 95.f && !G.Perche.IsEmpty() && TempoConsiglio <= 0.f && Suggerimento.IsEmpty())
		{
			// Gia riparato, ma qualcuno parla ancora: come davanti all'uscita, si dice solo di ascoltare.
			if (bFatto) { Consiglia(TEXT("ascolta"), 0.6f); } else { Consiglia(G.Perche, 3.5f); }
		}
	}
}

void ACapitoloGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TempoTesto -= DeltaSeconds;
	if (TempoTesto <= 0.f) { Sottotitolo.Empty(); }
	if (Copione.Num() && TempoTesto <= 0.f)
	{
		Attesa += DeltaSeconds;
		if (Attesa >= Copione[0].Pausa)
		{
			const FString Testo = Copione[0].Testo;
			const float Durata = Copione[0].Durata;
			Copione.RemoveAt(0);
			InCoda = FMath::Max(0, InCoda - 1);
			Attesa = 0.f;
			Di(Testo, Durata);
		}
	}

	AggiornaAiuto(DeltaSeconds);
	if (!InUscita()) { AggiornaAria(DeltaSeconds); }
	AggiornaSogno(DeltaSeconds);
	AggiornaRicordo(DeltaSeconds);
	if (!InUscita())
	{
		// I primi istanti di una mappa sono a scatti: si resta al buio finche non e tutto pronto.
		if (GetWorld()->GetTimeSeconds() > 0.6f)
		{
			// Chi arriva dal capitolo prima riapre gli occhi da terra.
			SchizzoAlfa = FMath::Max(0.f, SchizzoAlfa - 2.2f * DeltaSeconds);
			if (bDalBuio && Elia() && SchizzoAlfa <= 0.f)
			{
				bDalBuio = false;
				if (ArrivaSvenuto()) { Elia()->Risveglia(true); }
				else { TempoArrivo = 0.f; }
			}
			if (!bDalBuio) { Buio = FMath::Max(0.f, Buio - (TempoArrivo >= 0.f ? 1.1f : 4.f) * DeltaSeconds); }
		}
		AggiornaVarco(DeltaSeconds);
		AggiornaArrivo(DeltaSeconds);
		return;
	}
	AggiornaVarco(DeltaSeconds);
	Buio = FMath::Min(1.f, Buio + DeltaSeconds / DurataBuio);
	if (Buio < 1.f || bPartito) { return; }
	if (SchizzoTempo <= 0.f)
	{
		SchizzoDa = GetWorld()->GetMapName();
		SchizzoA = Prossima;
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("penna"), Elia() ? Elia()->Occhi() : FVector::ZeroVector, 0.6f); }
	}
	SchizzoTempo += DeltaSeconds;
	SchizzoAlfa = FMath::Min(1.f, SchizzoAlfa + 3.f * DeltaSeconds);
	if (SchizzoTempo < DurataSchizzo) { return; }
	bPartito = true;
	if (Schizzo::Numero(Prossima) >= Schizzo::Costruiti) { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina"), true, TEXT("continua")); return; }
	UGameplayStatics::OpenLevel(this, *Prossima, true, FString::Printf(TEXT("subito?dalbuio?da=%s"), *FPaths::GetBaseFilename(SchizzoDa)));
}

void ACapitoloGameMode::Varco(const FVector& Bordo, const FVector& Avanti, const TCHAR* Mappa, const TCHAR* Invito)
{
	if (PuntoVarco >= 0) { return; }
	PuntoVarco = Punto(Bordo, -Avanti, 0.8f, Invito, false);
	MappaVarco = Mappa;
	VarcoAvanti = Avanti.GetSafeNormal();
	// Dentro la cavita si accende una luce: da lontano si vede che li c'e un buco, e che e quello giusto.
	LuceVarco = Chiarore(Bordo + VarcoAvanti * 105.f + FVector(0.f, 0.f, 30.f), FLinearColor(1.f, 0.72f, 0.42f), 0.f, 280.f);
	if (FString(Invito) != TEXT("infilati")) { return; } // qui si esce in un altro modo: niente bordo da afferrare
	bool bBordo = false;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMesh* M = It->GetStaticMeshComponent()->GetStaticMesh();
		if (M && M->GetName().StartsWith(TEXT("varco_")) && FVector::Dist(It->GetActorLocation(), Bordo) < 170.f) { bBordo = true; }
	}
	if (!bBordo) { Pezzo(TEXT("varco_acciaio"), Bordo, VarcoAvanti.Rotation().Yaw); }
	ApriParete(Bordo, VarcoAvanti);
}

// Dove passa il cunicolo la parete non si disegna: ogni pezzo che lo attraversa prende la versione ritagliata del suo materiale
// (MI_<nome>_foro, da importa_sala.py). Cosi la cavita si vede sempre libera, qualunque muro ci sia.
void ACapitoloGameMode::ApriParete(const FVector& Bordo, const FVector& Avanti)
{
	const FVector A = Avanti.GetSafeNormal2D(), Lato(-A.Y, A.X, 0.f);
	FBox Zona(ForceInit);
	for (const float Da : { -92.f, 370.f }) { for (const float L : { -110.f, 110.f }) { Zona += Bordo + A * Da + Lato * L - FVector(0.f, 0.f, 28.f); Zona += Bordo + A * Da + Lato * L + FVector(0.f, 0.f, 140.f); } }
	int32 Forati = 0;
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		UStaticMeshComponent* C = *It;
		const UStaticMesh* Forma_ = C->GetStaticMesh();
		if (C->GetWorld() != GetWorld() || !C->IsRegistered() || !Forma_ || Forma_->GetName().StartsWith(TEXT("varco_"))) { continue; }
		if (C->GetOwner() == Effetti || Cast<APawn>(C->GetOwner()) || !C->Bounds.GetBox().Intersect(Zona)) { continue; }
		for (int32 i = 0; i < C->GetNumMaterials(); ++i)
		{
			UMaterialInstanceDynamic* Mosso = Cast<UMaterialInstanceDynamic>(C->GetMaterial(i));
			const UMaterialInterface* Suo = Mosso ? Mosso->Parent.Get() : C->GetMaterial(i);
			const FString Nome = Suo ? Suo->GetName() : FString();
			if (!Nome.StartsWith(TEXT("MI_")) || Nome.EndsWith(TEXT("_foro"))) { continue; }
			UMaterialInterface* Ritagliato = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Motore/Sala/%s_foro.%s_foro"), *Nome, *Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Ritagliato) { continue; }
			UMaterialInstanceDynamic* Nuovo = UMaterialInstanceDynamic::Create(Ritagliato, C);
			if (Mosso) { Nuovo->CopyInterpParameters(Mosso); }
			Nuovo->SetVectorParameterValue(TEXT("ForoDove"), FLinearColor(Bordo.X, Bordo.Y, Bordo.Z, 1.f));
			Nuovo->SetVectorParameterValue(TEXT("ForoVerso"), FLinearColor(A.X, A.Y, 0.f, 0.f));
			Nuovo->SetScalarParameterValue(TEXT("Foro"), 1.f);
			C->SetMaterial(i, Nuovo);
			++Forati;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("VARCO aperto in %s: %d superfici forate"), *Bordo.ToCompactString(), Forati);
}

// Le mani tirano, la testa passa sotto il bordo, il buio e quello di un posto stretto.
void ACapitoloGameMode::AggiornaVarco(float Delta)
{
	AEliaCharacter* Lui = Elia();
	if (PuntoVarco >= 0 && TempoVarco < 0.f && Effetti)
	{
		// L'aria ci entra piano e porta con se un filo di polvere.
		if (LuceVarco) { LuceVarco->PointLightComponent->SetIntensity(1.5f + 0.5f * FMath::Sin(2.2f * GetWorld()->GetTimeSeconds())); }
		AttesaRichiamo -= Delta;
		if (AttesaRichiamo <= 0.f)
		{
			AttesaRichiamo = 0.22f;
			const FVector Lato = FVector::CrossProduct(FVector::UpVector, VarcoAvanti);
			const FVector Da = Punti[PuntoVarco] - VarcoAvanti * FMath::FRandRange(90.f, 190.f) + Lato * FMath::FRandRange(-70.f, 70.f) + FVector(0.f, 0.f, FMath::FRandRange(-50.f, 60.f));
			Effetti->Sbuffo(Da, (Punti[PuntoVarco] + VarcoAvanti * 90.f - Da) * 1.15f, 15.f, 1.1f, 0.22f);
		}
	}
	if (TempoVarco < 0.f || !Lui) { return; }
	TempoVarco += Delta;
	const float T = FMath::Min(1.f, TempoVarco / DurataVarco);
	const FVector Bordo = Punti[PuntoVarco];
	const FVector Soglia = Bordo - VarcoAvanti * 34.f + FVector(0.f, 0.f, 24.f), Dentro = Bordo + VarcoAvanti * 130.f + FVector(0.f, 0.f, 12.f);
	const float Primo = FMath::SmoothStep(0.f, 0.5f, T), Secondo = FMath::SmoothStep(0.4f, 1.f, T);
	FVector Dove = FMath::Lerp(FMath::Lerp(VarcoDa, Soglia, Primo), Dentro, Secondo);
	Dove.Z += 5.f * FMath::Sin(T * 2.f * PI); // si tira su, poi si abbassa
	const FRotator Verso = FMath::Lerp(VarcoVerso, FRotator(-9.f * FMath::Sin(T * PI), VarcoAvanti.Rotation().Yaw, 0.f), Primo);
	Lui->Regia(Dove, Verso, 95.f, 0.f);
	Lui->ManiInScena(TEXT("Aggrappa"), 1.f, 1.f - FMath::SmoothStep(0.45f, 0.8f, T));
	if (T > 0.45f && !InUscita()) { VaiA(MappaVarco, DurataVarco * 0.5f); }
}

// Dall'altra parte: si sbuca dal buio e ci si rimette in piedi.
void ACapitoloGameMode::AggiornaArrivo(float Delta)
{
	AEliaCharacter* Lui = Elia();
	if (TempoArrivo < 0.f || !Lui) { return; }
	TempoArrivo += Delta;
	const float T = FMath::Min(1.f, TempoArrivo / DurataArrivo);
	const FRotator Verso(0.f, Lui->GetControlRotation().Yaw, 0.f);
	const float Va = FMath::SmoothStep(0.f, 1.f, T);
	const FVector Da = Lui->Occhi() + Verso.RotateVector(Sbuca());
	const FVector Dove = FMath::Lerp(Da, Lui->Occhi(), Va) - FVector(0.f, 0.f, 6.f * FMath::Sin(T * PI));
	Lui->Regia(Dove, Verso + FRotator(-16.f * FMath::Sin(T * PI), 0.f, 0.f), 95.f, 0.f);
	Lui->ManiInScena(TEXT("Aggrappa"), 1.f - T, 1.f - FMath::SmoothStep(0.25f, 0.6f, T));
	if (T < 1.f) { return; }
	TempoArrivo = -1.f;
	Lui->FineRegia();
}

void ACapitoloGameMode::VaiA(const FString& Mappa, float Durata)
{
	if (InUscita()) { return; }
	Prossima = Mappa;
	DurataBuio = Durata;
}

void ACapitoloGameMode::Recita(const TArray<FBattuta>& Battute)
{
	if (!Copione.Num()) { Attesa = 0.f; }
	Copione.Append(Battute);
}

AStaticMeshActor* ACapitoloGameMode::Solido(const FVector& Centro, const FVector& Misure, float Yaw, const TCHAR* Mesh)
{
	AStaticMeshActor* Attore = Forma(Mesh, Centro, Misure, FLinearColor::Black, Yaw);
	Attore->SetActorHiddenInGame(true);
	return Attore;
}

APointLight* ACapitoloGameMode::Chiarore(const FVector& Posizione, const FLinearColor& Colore, float Intensita, float Raggio)
{
	APointLight* L = Luce(Posizione, Colore, Intensita);
	L->PointLightComponent->SetCastShadows(false);
	L->PointLightComponent->SetAttenuationRadius(Raggio);
	// Riempie e basta: sul metallo il suo riflesso sarebbe una macchia bianca.
	L->PointLightComponent->SetSpecularScale(0.10f);
	L->PointLightComponent->SetSourceRadius(36.f);
	L->PointLightComponent->SetSoftSourceRadius(70.f);
	return L;
}

void ACapitoloGameMode::PassoPiano()
{
	AEliaCharacter* Lui = Elia();
	const APlayerController* Mani = Lui ? Cast<APlayerController>(Lui->GetController()) : nullptr;
	if (!Mani) { return; }
	const bool bPiano = Mani->IsInputKeyDown(EKeys::LeftControl) || Mani->IsInputKeyDown(EKeys::C) || Mani->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
	if (bPiano && !Lui->bIsCrouched) { Lui->Crouch(); }
	else if (!bPiano && Lui->bIsCrouched) { Lui->UnCrouch(); }
}

void ACapitoloGameMode::Scalda(AStaticMeshActor* Chi, float Quanto)
{
	UStaticMeshComponent* C = Chi ? Chi->GetStaticMeshComponent() : nullptr;
	for (int32 i = 0; C && i < C->GetNumMaterials(); ++i)
	{
		UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(i));
		if (!M) { M = C->CreateDynamicMaterialInstance(i); }
		if (M) { M->SetScalarParameterValue(TEXT("Calore"), Quanto); }
	}
}

ASpotLight* ACapitoloGameMode::Faro(const FVector& Da, const FVector& A, const FLinearColor& Colore, float Intensita, float Apertura, float Raggio, float Nebbia)
{
	ASpotLight* Attore = GetWorld()->SpawnActor<ASpotLight>(Da, (A - Da).Rotation());
	Attore->SetMobility(EComponentMobility::Movable);
	USpotLightComponent* L = Attore->SpotLightComponent;
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Intensita);
	L->SetAttenuationRadius(Raggio);
	L->SetInnerConeAngle(Apertura * 0.5f);
	L->SetOuterConeAngle(Apertura);
	L->SetLightColor(Colore);
	L->SetVolumetricScatteringIntensity(Nebbia);
	L->SetSpecularScale(0.65f);
	L->SetSourceRadius(9.f);
	L->SetSoftSourceRadius(22.f);
	return Attore;
}

void ACapitoloGameMode::Riporta(const FVector& Dove, const FVector& Via, const FVector& Osserva, float Durata, const TCHAR* Suono)
{
	AEliaCharacter* Lui = Elia();
	if (!Lui || Lui->InTrasporto()) { return; }
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(Suono, Lui->GetActorLocation(), 1.f, 0.05f, 0.5f); }
	Lui->Trasporta(Dove, Via, Durata, Osserva);
	Lui->Scossa(0.6f);
}

AEliaCharacter* ACapitoloGameMode::Elia() const { return Cast<AEliaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }

AStaticMeshActor* ACapitoloGameMode::Forma(const TCHAR* Mesh, const FVector& Centro, const FVector& Misure, const FLinearColor& Colore, float Yaw)
{
	AStaticMeshActor* Attore = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator(0.f, Yaw, 0.f));
	UStaticMeshComponent* Componente = Attore->GetStaticMeshComponent();
	Componente->SetMobility(EComponentMobility::Movable);
	Componente->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
	UMaterialInterface* Graffiato = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Motore/Sala/MI_mondo.MI_mondo"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInstanceDynamic* Tinta = UMaterialInstanceDynamic::Create(Graffiato ? Graffiato : LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")), this);
	Tinta->SetVectorParameterValue(TEXT("Color"), Colore); // solo nel materiale di riserva
	Tinta->SetVectorParameterValue(TEXT("Tinta"), Colore);
	Tinta->SetVectorParameterValue(TEXT("TintaBassa"), Colore);
	Tinta->SetScalarParameterValue(TEXT("Metallo"), 0.35f);
	Tinta->SetScalarParameterValue(TEXT("Ruvido"), 0.5f);
	Componente->SetMaterial(0, Tinta);
	Attore->SetActorScale3D(Misure / 100.f);
	return Attore;
}

bool ACapitoloGameMode::Schiera(const TCHAR* Nome, const FTransform& Dove)
{
	TObjectPtr<UInstancedStaticMeshComponent>& Fila = Schiere.FindOrAdd(Nome);
	if (!Fila)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Percorso(Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) { return false; }
		AActor* Portatore = GetWorld()->SpawnActor<AActor>();
		Fila = NewObject<UInstancedStaticMeshComponent>(Portatore);
		Fila->SetStaticMesh(Mesh);
		Fila->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Portatore->SetRootComponent(Fila);
		Fila->RegisterComponent();
	}
	Fila->AddInstance(Dove, true);
	return true;
}

AStaticMeshActor* ACapitoloGameMode::Pezzo(const TCHAR* Nome, const FVector& Dove, float Yaw)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Percorso(Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) { return nullptr; }
	AStaticMeshActor* Attore = GetWorld()->SpawnActor<AStaticMeshActor>(Dove, FRotator(0.f, Yaw, 0.f));
	Attore->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Attore->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	Attore->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Attore;
}

APointLight* ACapitoloGameMode::Luce(const FVector& Posizione, const FLinearColor& Colore, float Intensita)
{
	APointLight* Attore = GetWorld()->SpawnActor<APointLight>(Posizione, FRotator::ZeroRotator);
	Attore->PointLightComponent->SetMobility(EComponentMobility::Movable);
	Attore->PointLightComponent->SetLightColor(Colore);
	Attore->PointLightComponent->SetIntensityUnits(ELightUnits::Candelas);
	Attore->PointLightComponent->SetIntensity(Intensita);
	Attore->PointLightComponent->SetSourceRadius(16.f);
	Attore->PointLightComponent->SetSoftSourceRadius(34.f);
	Attore->PointLightComponent->SetSpecularScale(0.45f);
	Attore->PointLightComponent->SetVolumetricScatteringIntensity(0.3f);
	Attore->PointLightComponent->SetAttenuationRadius(2500.f);
	return Attore;
}

void ACapitoloGameMode::Di(const FString& Testo, float Durata)
{
	// Nessuno interrompe chi sta parlando: la battuta aspetta, davanti a quelle gia in fila.
	if (TempoTesto > 0.35f)
	{
		Copione.Insert({ 0.12f, Testo, Durata }, FMath::Min(InCoda, Copione.Num()));
		++InCoda;
		return;
	}
	Sottotitolo = Testo.Replace(TEXT(" (davanti):"), TEXT(":"));
	float Voce = 0.f;
	if (USuoni* S = USuoni::Di(this))
	{
		const AEliaCharacter* Lui = Elia();
		if (!Lui || (Testo.StartsWith(TEXT("ELIA")) && !Testo.StartsWith(TEXT("ELIA (davanti)")))) { Voce = S->Parla(Sottotitolo); } // l'Elia di allora, sul banco, parla da fuori
		else
		{
			// Se il gigante si vede, la voce esce dalla sua bocca; se no da sopra, oltre il metallo.
			FVector Verso(0.6f, 0.35f, 1.f);
			for (TActorIterator<AGigante> G(GetWorld()); G; ++G) { if (!G->IsHidden()) { Verso = G->Viso - Lui->Occhi(); } }
			Voce = S->Parla(Sottotitolo, &Verso);
		}
	}
	TempoTesto = Voce > 0.f ? Voce + 0.25f : Durata;
	if (Testo.StartsWith(TEXT("VERA")) && SognaConVera()) { RestaSogno = TempoTesto + 1.6f; }
}

int32 ACapitoloGameMode::Punto(const FVector& Dove, const FVector& Uscita, float Durata, const FString& Invito, bool bGuasto)
{
	// La luce sta davanti al tubo, cosi non resta chiusa nel metallo.
	Guasti.Add(bGuasto ? Luce(Dove + Uscita * 25.f + FVector(0.f, 0.f, 45.f), FLinearColor(1.f, 0.06f, 0.02f), 8.f) : nullptr);
	if (Guasti.Last()) { Guasti.Last()->PointLightComponent->SetSpecularScale(0.12f); }
	Uscite.Add(Uscita);
	Durate.Add(Durata);
	Inviti.Add(Invito);
	Progresso.Add(0.f);
	return Punti.Add(Dove);
}

void ACapitoloGameMode::AggiornaRiparazioni(float Delta)
{
	Suggerimento.Empty();
	InvitoAttivo = -1;
	AvanzamentoRiparazione = 0.f;
	InRiparazione = -1;
	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	AggiornaTurno(Delta);

	for (int32 i = 0; i < Punti.Num(); ++i)
	{
		const bool bVicino = FVector::Dist(Lui->GetActorLocation(), Punti[i]) < DistanzaRiparazione;
		if (Progresso[i] >= 1.f || !bVicino) { continue; }
		if (!TocaA(i))
		{
			// Davanti all'uscita, ma qualcuno parla ancora: si dice perche non ci si puo infilare.
			if (i == PuntoVarco) { Suggerimento = TEXT("ascolta"); }
			continue;
		}

		if (Lui->StaRiparando())
		{
			Progresso[i] += Delta / Durate[i];
			InRiparazione = i;
		}
		AvanzamentoRiparazione = Progresso[i];
		InvitoAttivo = i;
		Suggerimento = Inviti[i];
		if (Progresso[i] >= 1.f) { InRiparazione = -1; Finito(i); }
	}
	AggiornaGetti(Delta);
	TempoConsiglio -= Delta;
	if (Suggerimento.IsEmpty() && TempoConsiglio > 0.f) { Suggerimento = Consiglio; }
	const EGesto Come = InRiparazione < 0 ? EGesto::Niente : InRiparazione == PuntoVarco ? EGesto::Aggrappa : InRiparazione == PuntoRicordo ? EGesto::Tocca : GestoPer(InRiparazione);
	Lui->LavoraSu(Come != EGesto::Niente ? &Punti[InRiparazione] : nullptr, Come, InRiparazione >= 0 ? &Uscite[InRiparazione] : nullptr);
}

void ACapitoloGameMode::Finito(int32 i)
{
	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	if (i == PuntoRicordo)
	{
		// Non e un guasto: si legge, resta nella raccolta, e il capitolo non se ne accorge.
		RicordoLetto = Ricordi::Numero(GetWorld()->GetMapName());
		TempoRicordo = 0.f;
		GConfig->SetInt(TEXT("FuoriGiri"), TEXT("Ricordi"), RicordiTrovati() | (1 << RicordoLetto), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("carta"), Punti[i], 0.9f, 0.04f); }
		if (Foglietto) { Foglietto->SetActorHiddenInGame(true); }
		return;
	}
	if (Guasti[i])
	{
		++Riparati;
		Guasti[i]->PointLightComponent->SetLightColor(FLinearColor(0.2f, 1.f, 0.4f));
		// Piu in alto: dov'era, a un palmo dal viso, tingeva Elia di verde.
		Guasti[i]->SetActorLocation(Punti[i] + Uscite[i] * 10.f + FVector(0.f, 0.f, 110.f));
		Guasti[i]->PointLightComponent->SetIntensity(0.4f);
		Effetti->Scintille(Punti[i], Uscite[i], 50);
		Lui->Lampo(0.3f);
		Lui->Scossa(0.35f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("riparato"), Punti[i], 0.7f, 0.f, 1.f + 0.06f * Riparati); }
		if (SuoniVapore.IsValidIndex(i) && SuoniVapore[i]) { SuoniVapore[i]->FadeOut(0.5f, 0.f); }
		Effetti->Sbuffo(Punti[i] - Uscite[i] * 5.f, FVector(0.f, 0.f, 90.f), 45.f, 1.2f, 0.5f); // in alto, non negli occhi
	}
	if (i == PuntoVarco)
	{
		TempoVarco = 0.f;
		VarcoDa = Lui->Occhi();
		VarcoVerso = Lui->GetControlRotation();
		VarcoVerso.Yaw = VarcoAvanti.Rotation().Yaw + FRotator::NormalizeAxis(VarcoVerso.Yaw - VarcoAvanti.Rotation().Yaw);
		VarcoVerso.Pitch = FRotator::NormalizeAxis(VarcoVerso.Pitch);
		return;
	}
	Riparato(i);
	// Fatto: se il capitolo non ne ha dato un altro, il vecchio obiettivo sparisce invece di restare scritto.
	if (const FCompito* C = Compiti.Find(i)) { if (Obiettivo == C->Cosa) { Obiettivo.Empty(); } }
}

void ACapitoloGameMode::EffettiRiparazioni(float Delta, bool bVapore)
{
	auto Scocca = [Delta](float& Attesa, float Ogni)
	{
		Attesa -= Delta;
		if (Attesa > 0.f) { return false; }
		Attesa = Ogni;
		return true;
	};
	const bool bSbuffa = bVapore && Scocca(AttesaVapore, 0.16f);
	for (int32 i = 0; i < Punti.Num(); ++i)
	{
		if (!Guasti[i] || Progresso[i] >= 1.f) { continue; }
		const bool bTocca = !InOrdine() || i == AccesoOra;
		if (SuoniVapore.IsValidIndex(i) && SuoniVapore[i]) { SuoniVapore[i]->SetVolumeMultiplier(bTocca ? 1.f : 0.f); }
		if (!bTocca) { Guasti[i]->PointLightComponent->SetIntensity(0.f); continue; }
		// Da lontano chiama, da vicino si abbassa: a un palmo dagli occhi coprirebbe tutto di rosso.
		const float Lontano = Elia() ? FVector::Dist(Elia()->Occhi(), Punti[i]) / 450.f : 1.f;
		Guasti[i]->PointLightComponent->SetIntensity(FMath::Clamp(Lontano * Lontano, i == InRiparazione ? 0.012f : 0.035f, 1.f) * (5.5f + 3.5f * FMath::Sin(4.f * GetWorld()->GetTimeSeconds())));
		// Vapore dai guasti ancora aperti; non da quello che si sta stringendo, che coprirebbe la vista.
		if (bSbuffa && i != InRiparazione) { Effetti->Sbuffo(Punti[i] + FVector(0.f, 0.f, 15.f), Uscite[i] * 70.f + FVector(0.f, 0.f, 90.f), 42.f, 1.3f, 0.6f); }
	}
	if (InRiparazione >= 0 && Guasti[InRiparazione] && Scocca(AttesaScintille, 0.07f)) { Effetti->Scintille(Punti[InRiparazione], Uscite[InRiparazione], 4); }
}

void ACapitoloGameMode::SuoniRiparazioni(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	if (!S) { return; }
	AttesaChiave -= Delta;
	if (InRiparazione < 0 || !Guasti[InRiparazione]) { AttesaChiave = FMath::Min(AttesaChiave, 0.1f); }
	else if (AttesaChiave <= 0.f)
	{
		AttesaChiave = 1.f; // come il gesto di Elia
		S->Suona(*FString::Printf(TEXT("chiave_%d"), FMath::RandRange(1, 3)), Punti[InRiparazione], 0.7f, 0.05f);
		S->Suona(TEXT("scintille"), Punti[InRiparazione], 0.6f, 0.1f);
		if (AEliaCharacter* Lui = Elia()) { Lui->Scossa(0.12f); }
	}
}

void ACapitoloGameMode::TintaCielo(const FLinearColor& Colore)
{
	for (TActorIterator<AExponentialHeightFog> N(GetWorld()); N; ++N) { N->GetComponent()->SetFogInscatteringColor(Colore); }
}

int32 ACapitoloGameMode::RicordiTrovati()
{
	int32 Bit = 0;
	GConfig->GetInt(TEXT("FuoriGiri"), TEXT("Ricordi"), Bit, GGameUserSettingsIni);
	return Bit;
}

// Il foglietto si mette da solo, quando il capitolo ha finito di costruirsi: vicino a dove si comincia, ma non sulla strada.
void ACapitoloGameMode::MettiRicordo()
{
	bRicordoMesso = true;
	const int32 k = Ricordi::Numero(GetWorld()->GetMapName());
	AEliaCharacter* Lui = Elia();
	// Il finale A usa la mappa della notte: li il foglietto non si potrebbe prendere.
	if (k == INDEX_NONE || !Lui || UGameplayStatics::HasOption(OptionsString, TEXT("finale"))) { return; }
	const FVector Qui = Lui->GetActorLocation();
	const FRotator Dritto(0.f, Lui->GetControlRotation().Yaw, 0.f);
	const FVector Vuole = Qui + Dritto.RotateVector(FVector(Ricordi::Tutti[k].Scarto.X, Ricordi::Tutti[k].Scarto.Y, 0.f));
	FCollisionQueryParams Io(NAME_None, false, Lui);
	for (int32 n = 0; n < 60; ++n)
	{
		// A spirale attorno al punto voluto, finche c'e terra sotto e posto per chi si china a prenderlo.
		const FVector P = Vuole + FRotator(0.f, 137.5f * n, 0.f).Vector() * 26.f * FMath::Sqrt(static_cast<float>(n));
		FHitResult Terra;
		if (!GetWorld()->LineTraceSingleByChannel(Terra, P + FVector(0.f, 0.f, 60.f), P - FVector(0.f, 0.f, 330.f), ECC_Pawn, Io) || Terra.ImpactNormal.Z < 0.8f) { continue; }
		const FVector Su = Terra.ImpactPoint + FVector(0.f, 0.f, 100.f);
		if (GetWorld()->OverlapBlockingTestByChannel(Su, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f), Io)) { continue; }
		const bool bPreso = (RicordiTrovati() >> k) & 1;
		Foglietto = Pezzo(TEXT("sala_foglietto"), Terra.ImpactPoint + FVector(0.f, 0.f, 1.f), (Qui - P).Rotation().Yaw);
		if (Foglietto && bPreso) { Foglietto->SetActorScale3D(FVector(0.8f)); }
		LuceRicordo = Chiarore(Terra.ImpactPoint + FVector(0.f, 0.f, 70.f), FLinearColor(1.f, 0.78f, 0.46f), bPreso ? 0.25f : 1.3f, 260.f);
		PuntoRicordo = Punto(Terra.ImpactPoint + FVector(0.f, 0.f, 46.f), FVector::ZeroVector, 0.45f, bPreso ? TEXT("rileggi il ricordo") : TEXT("raccogli il ricordo"), false);
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("RICORDO: nessun posto libero in %s"), *GetWorld()->GetMapName());
}

void ACapitoloGameMode::AggiornaRicordo(float Delta)
{
	if (!bRicordoMesso && GetWorld()->GetTimeSeconds() > 1.f && Elia() && !Elia()->InTrasporto()) { MettiRicordo(); }
	if (LuceRicordo && RicordoLetto < 0) { LuceRicordo->PointLightComponent->SetVolumetricScatteringIntensity(1.f); }
	if (RicordoLetto < 0) { return; }
	TempoRicordo += Delta;
	if (LuceRicordo) { LuceRicordo->PointLightComponent->SetIntensity(FMath::Max(0.f, 1.3f - 0.6f * TempoRicordo)); }
	if (TempoRicordo > 11.f) { RicordoLetto = -1; }
}

void ACapitoloGameMode::Titoli(int32 Quale)
{
	Epilogo = Quale;
	GConfig->GetInt(TEXT("FuoriGiri"), TEXT("Finali"), FinaliVisti, GGameUserSettingsIni);
	FinaliVisti |= 1 << (Quale - 1);
	GConfig->SetInt(TEXT("FuoriGiri"), TEXT("Finali"), FinaliVisti, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	Sottotitolo.Empty();
	Obiettivo.Empty();
	bTitolo = true;
}

float ACapitoloGameMode::Attenzione() const
{
	float Quanto = 0.f;
	for (TActorIterator<AGigante> G(GetWorld()); G; ++G) { Quanto = FMath::Max(Quanto, G->Attenzione()); }
	return Quanto;
}
