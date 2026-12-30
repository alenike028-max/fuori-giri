#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "BancoGameMode.generated.h"

class ASpotLight;
class UPoseableMeshComponent;

// Il banco di tre anni fa. Un'ombra ripete quello che Elia ha fatto sei secondi prima: pesa sugli scatti e sull'altalena,
// e attira la mano dell'Elia di allora, che sopra di lui lavora e vede solo quello che si muove.
UCLASS()
class FUORIGIRI_API ABancoGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale != 0 || Aperta >= 1.f; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 1 ? EGesto::Strappa : EGesto::Spinge; }

private:
	void Costruisci();
	void AggiornaOmbra(float Delta);
	void AggiornaCustodia(float Delta);
	void AggiornaAltalena(float Delta);
	void AggiornaGigante(float Delta);
	void TempoMira(float Delta);
	void AggiornaTelefono(float Delta);
	// Un braccio dell'Elia di allora: dalla spalla, con la punta delle dita su un punto.
	void Braccio(AStaticMeshActor* Quale, float Lato, const FVector& Punta);
	bool Preme(const FVector& Dove, float Raggio) const; // Elia o la sua ombra

	struct FPasso { float Quando = 0.f; FTransform Dove; float Passo = 0.f; TArray<FTransform> Ossa; };
	TArray<FPasso> Passi;

	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Eco;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Scatti;
	UPROPERTY() TArray<TObjectPtr<APointLight>> LuciScatti;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Capi;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Lampade;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Coperchio;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Righello;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Corpo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Testa;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Destro;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Sinistro;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Filo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Cornetta;
	UPROPERTY() TObjectPtr<APointLight> Avviso;

	FVector DoveOmbra = FVector(0.f, 0.f, -5000.f);
	FVector Bersaglio = FVector::ZeroVector;
	FVector Mano = FVector(3300.f, 350.f, 600.f);
	FQuat Sguardo = FQuat::Identity;
	float PassoOmbra = 0.f;
	float Registra = 0.f;
	float Aperta = 0.f;
	float Pende = 0.f;
	float Ciclo = 0.f;
	float Aspetta = 0.6f;
	float Squillo = 0.f;
	float Penombra = 0.f;
	float TempoFine = -1.f;
	int32 Colpi = 0;
	int32 Premuti = 0;
	bool bOmbraSotto = false;
	bool bRisponde = false;
	bool bUscita = false;
};
