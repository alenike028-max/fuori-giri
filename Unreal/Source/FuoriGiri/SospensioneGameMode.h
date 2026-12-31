#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "SospensioneGameMode.generated.h"

class AGigante;
class ASpotLight;

// Le sospensioni, su strada. Le buche schiacciano la molla e la rilasciano: chi sta sul segno giallo viene lanciato in alto.
// La ruota solleva acqua: ci si ripara dietro l'ammortizzatore. A meta si fermano, e Bruno cerca un sasso con la torcia.
UCLASS()
class FUORIGIRI_API ASospensioneGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale < 2 || TempoSosta > 21.f; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 1 ? EGesto::Spinge : EGesto::Stringe; }

private:
	void Costruisci();
	// Dove sta una quota della molla adesso: in alto e ferma, in basso segue la ruota.
	float Lega(float Quota) const { return Cima - (Cima - Quota) * Stretta; }
	bool SullaMolla(const FVector& Qui, float& Giro) const;
	bool Riparo(const FVector& Qui) const { return Qui.X < -150.f && FMath::Abs(Qui.Y) < 420.f; }
	void Molleggia(float Delta);
	void AggiornaStrada(float Delta);
	void Buca();
	void AggiornaOnda(float Delta);
	void AggiornaSosta(float Delta);
	void AggiornaElia();

	static constexpr float Cima = 2350.f;

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Gradini;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Segni;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Asfalti;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Basso; // corpo, braccio e i loro blocchi: vanno su e giu con la ruota
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Lampioni;
	UPROPERTY() TArray<TObjectPtr<APointLight>> LuciSegni;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Molla;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Ruota;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Disco;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Torcia;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoStrada;

	TArray<FVector> CasaBasso;
	FVector Sicuro = FVector(-1150.f, 0.f, 100.f);
	FVector Fascio = FVector(0.f, 0.f, 1500.f);
	float Stretta = 1.f, StrettaPrima = -1.f;
	float TempoBuca = -1.f, TempoOnda = -1.f, TempoEvento = -3.f, TempoSosta = -1.f;
	float Corre = 1.f, Strada = 0.f, GiroRuota = 0.f;
	float Visto = 0.f, Presa = -1.f;
	int32 Evento = 0, Bagnato = 0, Mancate = 0;
	bool bPreso = false, bUscita = false;
};
