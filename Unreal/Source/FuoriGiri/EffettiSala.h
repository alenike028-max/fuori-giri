#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EffettiSala.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;

// Scintille, sbuffi e polvere sospesa: poche forme riusate di continuo, mosse da codice.
UCLASS()
class FUORIGIRI_API AEffettiSala : public AActor
{
	GENERATED_BODY()

public:
	AEffettiSala();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void Scintille(const FVector& Punto, const FVector& Verso, int32 Quante);
	void Sbuffo(const FVector& Punto, const FVector& Velocita, float Misura, float Vita, float Densita);
	// Una brace che sale piano e si spegne.
	void Brace(const FVector& Punto, const FVector& Velocita);
	// Una goccia che si stacca e scoppia dove cade.
	void Goccia(const FVector& Punto);

private:
	struct FGranello
	{
		FVector Posto = FVector::ZeroVector;
		FVector Velocita = FVector::ZeroVector;
		float Eta = 0.f;
		float Vita = 0.f; // zero: libero
		float Misura = 0.f;
		float Densita = 0.f;
		float Terra = -1.e6f; // dove rimbalza
		float Peso = 1.f;     // quanto cade: una brace sale
		float Forza = 1.f;    // quanto brilla
		bool bGoccia = false;
	};
	void Polvere(float Delta, const FVector& Vista, const FQuat& Verso);

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FormeScintille;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FormeSbuffi;

	// I granelli che si vedono nell'aria quando la luce li prende: stanno sempre attorno agli occhi e seguono il vento.
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FormePolvere;

	// Le scintille rischiarano quello che hanno attorno.
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Bagliore;

	TArray<FVector> GraniPolvere; // posto nella scatola, da 0 a 1
	FVector Aria = FVector::ZeroVector;
	FVector VistaPrima = FVector::ZeroVector;
	float Compare = 0.f;
	float Fiamma = 0.f;
	bool bRegiaPrima = false;

	TArray<FGranello> GraniScintille;
	TArray<FGranello> GraniSbuffi;
	int32 ProssimaScintilla = 0;
	int32 ProssimoSbuffo = 0;
};
