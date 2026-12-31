#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "ParabrezzaGameMode.generated.h"

class AGigante;

// Il parabrezza, in corsa sotto la pioggia: dove passa la spazzola il vetro tiene per qualche secondo, poi torna l'acqua e si scivola.
// Sotto il vetro ci sono Bruno, che guida, e Sara, che lo vede. In fondo c'e una galleria: la pioggia smette di colpo.
UCLASS()
class FUORIGIRI_API AParabrezzaGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale == Riparati; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Strappa : EGesto::Tocca; }

private:
	void Costruisci();
	void AggiornaSpazzole(float Delta);
	void AggiornaElia(float Delta);
	void AggiornaSpruzzo(float Delta);
	void AggiornaMondo(float Delta);
	void AggiornaFine(float Delta);
	// Tenendo premuto E vicino a una spazzola ci si aggrappa, e lei porta su.
	void AggiornaPresa(float Delta);
	void AggiornaFanali(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Spazzole;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Veli;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Alberi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Volte;
	UPROPERTY() TArray<TObjectPtr<class APointLight>> Lampade;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Rametto;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Specchietto;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<AGigante> Sara;

	TArray<float> Asciutto; // da quanti secondi la spazzola e passata su ogni spicchio
	FVector Sicuro = FVector(330.f, -2450.f, 100.f);
	FVector Bersaglio = FVector::ZeroVector;
	// Le due spazzole vanno per conto loro: la seconda e bloccata finche c'e il rametto.
	float Angoli[2] = { 6.f, 6.f };
	float Versi[2] = { 1.f, 1.f };
	float Soste[2] = { 1.5f, 1.5f };
	int32 Preso = -1;          // la spazzola a cui e aggrappato
	float LungoPresa = 0.f;    // a che distanza dal perno
	float Bussate = 0.f;
	float TempoFanali = 4.f;
	UPROPERTY() TArray<TObjectPtr<class ASpotLight>> Fanali;
	bool bPortato = false;
	float Strada = 0.f;
	float Goccia = 0.f;
	float Pioggia = 1.f;
	float Scivola = 0.f;
	float TempoSpruzzo = -1.f;
	float TempoFine = -1.f;
	int32 Colpi = 0;
	bool bUscita = false;
};
