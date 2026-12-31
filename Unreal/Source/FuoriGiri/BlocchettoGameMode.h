#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "BlocchettoGameMode.generated.h"

class AGigante;

// Dentro il blocchetto dell'accensione. Quando qualcuno gira la chiave, tutta la stanza fa un quarto di giro con lei:
// la parete diventa pavimento, e le porte nei dischi arrivano a terra. Elia blocca i perni perche non partano. Non basta.
UCLASS()
class FUORIGIRI_API ABlocchettoGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return EGesto::Spinge; }
	virtual bool SognaConVera() const override { return true; }

private:
	void Costruisci();
	// Un pezzo che gira con la stanza: posto e misure quando la chiave e diritta.
	AStaticMeshActor* Attacca(AStaticMeshActor* A);
	FVector Mondo(const FVector& P) const { return FRotator(0.f, 0.f, Giro).RotateVector(P); }
	FVector Stanza(const FVector& P) const { return FRotator(0.f, 0.f, Giro).UnrotateVector(P); }
	void AggiornaChiave(float Delta);
	void AggiornaBruno(float Delta);
	void AggiornaElia(float Delta);
	void AggiornaFine(float Delta);

	UPROPERTY() TObjectPtr<AActor> Radice;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Perni;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Fermi;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Contatti;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoGiro;

	float Giro = 0.f, Meta = 0.f, Rapido = 0.f; // gradi, visti da chi tiene la chiave
	float TempoChiave = -10.f;
	float TempoInizio = 0.f, TempoFine = -1.f;
	float Soffio = 0.f;
	float Sicuro = 500.f; // fin dove si e arrivati, lungo il corridoio
	int32 Mosse = 0, Cadute = 0;
	bool bGirata = false, bUscita = false;
};
