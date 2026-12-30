#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "VentolaGameMode.generated.h"

class AGigante;
class ASpotLight;

// La ventola: un pozzo d'aria. Le correnti portano da una mensola all'altra; quando Sara stacca il contatto, tutto cade.
UCLASS()
class FUORIGIRI_API AVentolaGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale == Riparati; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Preme : Quale == 1 ? EGesto::Aggrappa : EGesto::Stringe; }

private:
	struct FDetrito { int32 Colonna = 0; float Sale = 0.f; float Fase = 0.f; float Misura = 0.f; float Raggio = 0.f; };

	void Costruisci();
	void AggiornaVentola(float Delta);
	void AggiornaAria(float Delta);
	void AggiornaSara(float Delta);
	bool Aperta(int32 Colonna) const { return Colonna < Riparati + (Riparati > 0 ? 1 : 0) || Riparati >= 3; }

	TArray<FDetrito> Detriti;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Foglie;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Pale;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Spina;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Foglia;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Staffa;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Striscia;
	UPROPERTY() TObjectPtr<AGigante> Sara;
	UPROPERTY() TObjectPtr<ASpotLight> DaSotto;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoAria;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoMotorino;

	float Giri = 0.f;        // 0 ferma, 1 a regime
	float TempoContatto = 0.f;
	float TempoSpina = -1.f;
	float TempoFoglia = -1.f;
	float TempoSara = -1.f;
	float Visto = 0.f;
	float Attesa_ = 0.f;
	float PesoVero = 1.6f;
	float AGriglia = 0.f;
	FVector StaffaVera = FVector::ZeroVector;
	FVector DaFoglia = FVector::ZeroVector;
	int32 Mensola = 0;       // l'ultima raggiunta: 0 e la griglia
	int32 Spegnimenti = 0;
	bool bAccesa = false;
	bool bMisurato = false;
	bool bFine = false;
};
