#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "RadioGameMode.generated.h"

class AGigante;

// Dentro la radio: tutto si muove a tempo. Le colonne dell'equalizzatore salgono e scendono, il basso lancia in alto,
// le onde attraversano il pavimento. Quando Bruno gira la manopola cambia la stazione, e con lei il ritmo.
UCLASS()
class FUORIGIRI_API ARadioGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	// Le battute contate finora: le usa anche la prova automatica.
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	float Battute = 0.f;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Spinge : EGesto::Strappa; }

private:
	void Costruisci();
	void AggiornaRitmo(float Delta);
	void Sintonizza();
	void AggiornaColonne(float Delta);
	void AggiornaCono(float Delta);
	void AggiornaOnde(float Delta);
	void AggiornaBruno(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Barre;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Appoggi;
	UPROPERTY() TArray<TObjectPtr<APointLight>> LuciBarre;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Onde;
	UPROPERTY() TArray<TObjectPtr<APointLight>> LuciOnde;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Pulsano;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Cono;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Manopola;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Lancetta;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Nastro;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<UAudioComponent> Fruscio;
	UPROPERTY() TObjectPtr<UAudioComponent> Musica;

	TArray<float> Quote;
	TArray<float> Partite; // a che battuta e partita ogni onda
	float Prima = 0.f;
	float TempoGiro = 0.f;
	float Gira = 0.f;
	float Angolo = 0.f;
	float Molla = 0.f;
	float VaMolla = 0.f;
	float Sfasa = 0.f;
	float TempoFine = -1.f;
	int32 Stazione = 0;
	int32 Giri = 0;
	int32 Cadute = 0;
	bool bUscita = false;
};
