#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "DistribuzioneGameMode.generated.h"

class AGigante;
class ASpotLight;

// La distribuzione, su strada: curve, frenate e accelerate inclinano il mondo. Le voci lo dicono un attimo prima.
// I carrelli corrono sulle rotaie dove il mondo cade, e portano Elia; poi la cinghia lo porta in cima, al tenditore.
// Dai tre colpi in poi e l'incidente di tre anni fa. Quando il motore tace, qualcuno apre il cofano e cerca quel rumore.
UCLASS()
class FUORIGIRI_API ADistribuzioneGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Strappa : EGesto::Spinge; }

private:
	struct FCarrello { TObjectPtr<AStaticMeshActor> Vestito; TObjectPtr<AStaticMeshActor> Piano; FVector Centro; FVector Asse; float Corsa; float Ora; float Rapido; };

	void Costruisci();
	void AggiungiCarrello(const FVector& Centro, const FVector& Asse, float Corsa, float Inizio);
	void AggiornaGuida(float Delta);
	void AggiornaCarrelli(float Delta);
	void AggiornaCinghia(float Delta);
	void AggiornaElia(float Delta);
	void AggiornaStrada(float Delta);
	void AggiornaBruno(float Delta);
	void AggiornaFine(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Tenuti; // perche nessuno butti via i carrelli
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Pulegge;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Tratti;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Gradini;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Appoggi;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Lembo;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Lampioni;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Coperchio;
	UPROPERTY() TObjectPtr<ASpotLight> Torcia;
	UPROPERTY() TObjectPtr<AGigante> Bruno;

	TArray<FCarrello> Carrelli;
	FVector Sicuro = FVector(200.f, -550.f, 100.f);
	FVector Cade = FVector::ZeroVector; // dove cade il mondo adesso, da zero a uno
	float TempoMossa = -3.f;
	float Salita = 0.f;
	float Corre = 1.f;
	float Rollio = 0.f;
	float TempoFine = -1.f;
	float Strada = 0.f;     // quanta ne e passata: muove i lampioni
	float TempoBruno = -1.f; // da quando si e aperto il cofano
	float Dita = 0.f;       // quanto e scesa la mano
	int32 Mossa = 0;
	int32 Cadute = 0;
	bool bUscita = false;
};
