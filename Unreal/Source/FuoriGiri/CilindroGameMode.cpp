#include "CilindroGameMode.h"

#include "CilindroHUD.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* Cubo = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* Tondo = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const FVector Nicchia(1230.f, 0.f, 100.f);
	constexpr float SpessorePistone = 1100.f;
	constexpr float DurataRiparazione = 6.f;
	constexpr float DistanzaRiparazione = 230.f;
	constexpr int32 Lati = 32;
}

ACilindroGameMode::ACilindroGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AEliaCharacter::StaticClass();
	HUDClass = ACilindroHUD::StaticClass();
}

void ACilindroGameMode::StartPlay()
{
	CostruisciStanza();
	Super::StartPlay();
	Di(TEXT("ELIA: Sono... dentro il cilindro."), 5.f);
}

void ACilindroGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, 180.f, 0.f), Nicchia));
}

AStaticMeshActor* ACilindroGameMode::Forma(const TCHAR* Mesh, const FVector& Centro, const FVector& Misure, float Yaw)
{
	AStaticMeshActor* Attore = GetWorld()->SpawnActor<AStaticMeshActor>(Centro, FRotator(0.f, Yaw, 0.f));
	UStaticMeshComponent* Componente = Attore->GetStaticMeshComponent();
	Componente->SetMobility(EComponentMobility::Movable);
	Componente->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
	Attore->SetActorScale3D(Misure / 100.f);
	return Attore;
}

// Mostra il modello definitivo, se importato. Le collisioni restano quelle delle forme semplici.
bool ACilindroGameMode::Modello(const TCHAR* Nome, const FVector& Posizione, AActor* Genitore)
{
	const FString Percorso = FString::Printf(TEXT("/Game/Motore/%s.%s"), Nome, Nome);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Percorso, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) { return false; }

	AStaticMeshActor* Attore = GetWorld()->SpawnActor<AStaticMeshActor>(Posizione, FRotator::ZeroRotator);
	UStaticMeshComponent* Componente = Attore->GetStaticMeshComponent();
	Componente->SetMobility(EComponentMobility::Movable);
	Componente->SetStaticMesh(Mesh);
	Componente->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Genitore) { Attore->AttachToActor(Genitore, FAttachmentTransformRules::KeepWorldTransform); }
	return true;
}

APointLight* ACilindroGameMode::Luce(const FVector& Posizione, const FLinearColor& Colore, float Intensita)
{
	APointLight* Attore = GetWorld()->SpawnActor<APointLight>(Posizione, FRotator::ZeroRotator);
	ULightComponent* Componente = Attore->GetLightComponent();
	Componente->SetMobility(EComponentMobility::Movable);
	Componente->SetLightColor(Colore);
	Componente->SetIntensity(Intensita);
	CastChecked<UPointLightComponent>(Componente)->SetAttenuationRadius(2500.f);
	return Attore;
}

void ACilindroGameMode::CostruisciStanza()
{
	using namespace Cilindro;

	Pistone = Forma(Tondo, FVector(0.f, 0.f, -SpessorePistone / 2.f), FVector(2.f * Raggio, 2.f * Raggio, SpessorePistone));
	if (Modello(TEXT("a3_dyn_pistone"), FVector::ZeroVector, Pistone)) { Pistone->SetActorHiddenInGame(true); }

	const bool bModello = Modello(TEXT("a3_statico"), FVector::ZeroVector);
	const float Larghezza = 2.f * PI * (Raggio + 50.f) / Lati + 20.f;
	for (int32 i = 0; i < Lati; ++i)
	{
		const float Gradi = 360.f * i / Lati;
		const float Rad = FMath::DegreesToRadians(Gradi);
		const bool bApertura = i <= 1 || i == Lati - 1;
		const float Base = bApertura ? 350.f : -200.f;
		const FVector Centro(FMath::Cos(Rad) * (Raggio + 50.f), FMath::Sin(Rad) * (Raggio + 50.f), (Base + 1250.f) / 2.f);
		Forma(Cubo, Centro, FVector(100.f, Larghezza, 1250.f - Base), Gradi)->SetActorHiddenInGame(bModello);
	}

	Forma(Tondo, FVector(0.f, 0.f, AltezzaTestata + 50.f), FVector(2200.f, 2200.f, 100.f))->SetActorHiddenInGame(bModello);

	// Nicchia: l'unico posto sicuro.
	Forma(Cubo, FVector(1275.f, 0.f, -50.f), FVector(550.f, 700.f, 100.f))->SetActorHiddenInGame(bModello);
	Forma(Cubo, FVector(1275.f, 0.f, 400.f), FVector(550.f, 700.f, 100.f))->SetActorHiddenInGame(bModello);
	Forma(Cubo, FVector(1575.f, 0.f, 175.f), FVector(50.f, 700.f, 550.f))->SetActorHiddenInGame(bModello);
	Forma(Cubo, FVector(1300.f, 325.f, 175.f), FVector(500.f, 50.f, 550.f))->SetActorHiddenInGame(bModello);
	Forma(Cubo, FVector(1300.f, -325.f, 175.f), FVector(500.f, 50.f, 550.f))->SetActorHiddenInGame(bModello);

	Luce(FVector(0.f, 0.f, 1050.f), FLinearColor(1.f, 0.45f, 0.15f), 60000.f);
	Luce(FVector(1350.f, 0.f, 280.f), FLinearColor(0.35f, 0.6f, 1.f), 8000.f);

	for (int32 i = 0; i < RiparazioniTotali; ++i)
	{
		const float Rad = FMath::DegreesToRadians(90.f * (i + 1));
		Guasti.Add(Luce(FVector(FMath::Cos(Rad) * 960.f, FMath::Sin(Rad) * 960.f, 120.f), FLinearColor(1.f, 0.05f, 0.02f), 12000.f));
		Progresso.Add(0.f);
	}
}

void ACilindroGameMode::Di(const FString& Testo, float Durata)
{
	Sottotitolo = Testo;
	TempoTesto = Durata;
}

void ACilindroGameMode::CambioFase()
{
	if (Orologio.Corrente == Cilindro::Fase::Avviso)
	{
		const TCHAR* Frasi[] = {
			TEXT("BRUNO: Vabbè, intanto proviamo. Gira la chiave."),
			TEXT("BRUNO: È il motore. Riprova."),
			TEXT("BRUNO: Metti in moto, sentiamo.") };
		Di(Frasi[Orologio.Avviamenti % 3], Cilindro::DurataAvviso);
	}
	else if (Orologio.Corrente == Cilindro::Fase::Calma && Orologio.Avviamenti == 1)
	{
		Di(TEXT("SARA: Hai sentito? Come una voce."), 5.f);
	}
}

void ACilindroGameMode::AggiornaRiparazioni(float Delta)
{
	Suggerimento.Empty();
	AvanzamentoRiparazione = 0.f;
	const AEliaCharacter* Elia = Cast<AEliaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Elia) { return; }

	for (int32 i = 0; i < Guasti.Num(); ++i)
	{
		const bool bVicino = FVector::Dist(Elia->GetActorLocation(), Guasti[i]->GetActorLocation()) < DistanzaRiparazione;
		if (Progresso[i] >= 1.f || !bVicino) { continue; }

		if (Elia->StaRiparando()) { Progresso[i] += Delta / DurataRiparazione; }
		AvanzamentoRiparazione = Progresso[i];
		Suggerimento = TEXT("Tieni premuto E per riparare");
		if (Progresso[i] >= 1.f)
		{
			++Riparati;
			Guasti[i]->GetLightComponent()->SetLightColor(FLinearColor(0.2f, 1.f, 0.4f));
		}
	}
	Obiettivo = FString::Printf(TEXT("Riparazioni: %d / %d"), Riparati, Cilindro::RiparazioniTotali);
}

void ACilindroGameMode::Finale(float Delta)
{
	const float Prima = TempoFinale;
	TempoFinale += Delta;
	auto Passa = [Prima, this](float Istante) { return Prima < Istante && TempoFinale >= Istante; };

	if (Passa(1.f)) { Di(TEXT("BRUNO: Eccola! Gira come un orologio. Spegni, va'."), 4.f); }
	if (Passa(8.f)) { Di(TEXT("ELIA: È finita."), 3.f); }
	if (Passa(13.f)) { Di(TEXT("TOC."), 1.f); }
	if (Passa(14.5f)) { Di(TEXT("TOC. TOC."), 1.f); }
	if (Passa(16.f)) { Di(TEXT("TOC. TOC. TOC."), 1.5f); }
	if (TempoFinale >= 18.f) { bTitolo = true; }
}

void ACilindroGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Pistone) { return; }

	TempoTesto -= DeltaSeconds;
	if (TempoTesto <= 0.f) { Sottotitolo.Empty(); }

	if (Orologio.Corrente == Cilindro::Fase::Finito)
	{
		Finale(DeltaSeconds);
		return;
	}

	if (Orologio.Avanza(DeltaSeconds)) { CambioFase(); }
	const float Altezza = Orologio.Pistone();
	Pistone->SetActorLocation(FVector(0.f, 0.f, Altezza - SpessorePistone / 2.f));

	AggiornaRiparazioni(DeltaSeconds);
	if (Riparati >= Cilindro::RiparazioniTotali && Orologio.Corrente == Cilindro::Fase::Calma)
	{
		Orologio.Ferma();
		Obiettivo.Empty();
		Suggerimento.Empty();
		return;
	}

	APawn* Elia = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Elia && Cilindro::Schiacciato(Elia->GetActorLocation().Size2D(), Altezza, 180.f))
	{
		// Si riparte dalla nicchia; le riparazioni finite restano.
		Elia->TeleportTo(Nicchia, FRotator(0.f, 180.f, 0.f));
		Di(TEXT("Schiacciato. Quando senti la voce, torna nella nicchia."), 4.f);
	}
}
