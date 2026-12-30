#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "FreniGameMode.generated.h"

// I freni, con l'auto in corsa: il disco scorre e trascina Elia verso la pinza. Quando Bruno frena il disco si ferma ma diventa rovente:
// si aspetta sui bracci fermi. In fondo c'e il suo piede, che a un certo punto lascia il pedale e cerca cosa vibra.
UCLASS()
class FUORIGIRI_API AFreniGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale != 2 || Riparati >= 2; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Strappa : EGesto::Spinge; }

private:
	void Costruisci();
	void AggiornaFrenata(float Delta);
	void AggiornaDisco(float Delta);
	void AggiornaPiede(float Delta);
	void AggiornaFine(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Dischi;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Cerchio;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Pedale;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Scarpa;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Sasso;
	UPROPERTY() TArray<TObjectPtr<class APointLight>> Braci;

	FVector Sicuro = FVector(850.f, 240.f, 136.f);
	FVector Suola = FVector(5850.f, 0.f, 950.f);
	float Inclina = 38.f;
	float Velocita = 0.f;
	float Strada = 0.f;
	float Ciclo = 0.f;
	float Calore = 0.f;
	float Scotta = 0.f;
	float Premuto = 0.f;
	float TempoCerca = -1.f;
	float TempoFine = -1.f;
	float AttesaFaville = 0.f;
	int32 Passi = 0;
	int32 Bruciature = 0;
	bool bUscita = false;
};
