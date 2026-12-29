#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LogicaCilindro.h"
#include "CilindroGameMode.generated.h"

class APointLight;
class AStaticMeshActor;

// Costruisce la stanza da codice e dirige la scena: basta premere Play in una mappa vuota.
UCLASS()
class FUORIGIRI_API ACilindroGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACilindroGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	FString Sottotitolo;
	FString Obiettivo;
	FString Suggerimento;
	float AvanzamentoRiparazione = 0.f;
	bool bTitolo = false;

private:
	AStaticMeshActor* Forma(const TCHAR* Mesh, const FVector& Centro, const FVector& Misure, float Yaw = 0.f);
	bool Modello(const TCHAR* Nome, const FVector& Posizione, AActor* Genitore = nullptr);
	APointLight* Luce(const FVector& Posizione, const FLinearColor& Colore, float Intensita);
	void CostruisciStanza();
	void Di(const FString& Testo, float Durata);
	void CambioFase();
	void AggiornaRiparazioni(float Delta);
	void Finale(float Delta);

	Cilindro::Orologio Orologio;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Pistone;

	UPROPERTY()
	TArray<TObjectPtr<APointLight>> Guasti;

	TArray<float> Progresso;
	int32 Riparati = 0;
	float TempoTesto = 0.f;
	float TempoFinale = 0.f;
};
