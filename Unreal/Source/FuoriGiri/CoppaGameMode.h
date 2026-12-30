#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaCoppa.h"
#include "CoppaGameMode.generated.h"

class AGigante;
class ASpotLight;

// La coppa dell'olio: un lago nero, tre bocche intasate di limatura e il Battito, che non vede ma ascolta.
// Alla fine Bruno svita il tappo: il lago si svuota, e chi ci viveva resta allo scoperto.
UCLASS()
class FUORIGIRI_API ACoppaGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale != Centro || Riparati >= 2; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale > Centro ? EGesto::Tocca : Quale == Destra ? EGesto::Stringe : EGesto::Aggrappa; }

private:
	enum EPunto { Sinistra, Destra, Centro, PrimaVite };

	struct FVite { TObjectPtr<AStaticMeshActor> Chi; FVector Da = FVector::ZeroVector; FVector A = FVector::ZeroVector; float Tempo = -1.f; };
	struct FCerchio { TObjectPtr<AStaticMeshActor> Chi; float Tempo = 9.f; float Forza = 1.f; };

	void Costruisci();
	void AggiornaBattito(float Delta);
	void AggiornaViti(float Delta);
	void AggiornaScarico(float Delta);
	void Onda(const FVector& Dove, float Forza);

	Coppa::Orecchio Orecchio;
	TArray<FVite> Viti;
	TArray<FCerchio> Cerchi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Vivi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Forme3;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Limature;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Manovelle;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Tappo;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Sotto;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoLago;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoGorgo;

	float Livello = 0.f;     // quota dell'olio
	float TempoScarico = -1.f;
	float AttesaOnda = 0.f;
	float AttesaPasso = 0.f;
	float Rabbia = 0.f;      // quanto sono alte le punte
	float Emerge = 0.f;
	float AttesaColpo = 0.f;
	int32 Colpi = 0;
	int32 Presi = 0;
	bool bInAria = false;
	bool bSpiegato = false;
	bool bAddio = false;
	FVector Sicuro = FVector::ZeroVector;
};
