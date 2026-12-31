#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "AbitacoloGameMode.generated.h"

class AGigante;
class ASpotLight;

// Il cruscotto e una piazza, Bruno e Sara ci stanno seduti davanti e cercano il moscerino con la torcia del telefono.
// Chi resta nella luce viene scacciato; ogni rumore la attira. Elia si nasconde, si fa sentire, e scrive sul vetro.
UCLASS()
class FUORIGIRI_API AAbitacoloGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	// Quanto e stato visto, da zero a uno: lo legge anche la prova automatica.
	UPROPERTY(BlueprintReadOnly, Category = "Abitacolo")
	float Visto = 0.f;

protected:
	virtual void Riparato(int32 Quale) override;
	// Prima di essere visto davvero, l'occhio in alto sale con il sospetto.
	virtual float Attenzione() const override { const float A = Super::Attenzione(); return A > 0.f && A < 0.7f ? FMath::Max(A, 0.35f + 0.33f * FMath::Clamp(Visto, 0.f, 1.f)) : A; }
	virtual bool Attivo(int32 Quale) const override { return Quale != 2 || Riparati >= 2; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 2 ? EGesto::Tocca : EGesto::Spinge; }

private:
	void Costruisci();
	void Riparo(const TCHAR* Nome, const FVector& Dove, float Yaw, const FVector& Centro, const FVector& Misure);
	bool InLuce(int32 Quale) const;
	void AggiornaTorce(float Delta);
	void AggiornaGiganti(float Delta);
	void AggiornaScritta(float Delta);
	void AggiornaFine(float Delta);
	void AggiornaRadio(float Delta);
	void AggiornaVetro(float Delta); // Sara legge e tocca il vetro; Bruno cancella tutto con la manica

	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Torce;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Lettere;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Lampeggia;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<AGigante> Sara;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Manopola;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Volante;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Sponda;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Barre; // il ballo del suono sul display
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoRadio;
	UPROPERTY() TObjectPtr<APointLight> LuceRadio;

	TArray<FBox> Ripari;
	FVector Punta[2] = { FVector(1700.f, 0.f, 0.f), FVector(4600.f, 0.f, 0.f) };
	FVector Rumore = FVector::ZeroVector;
	FVector Schiaffo = FVector::ZeroVector;
	FVector Sicuro = FVector(200.f, -200.f, 100.f);
	float Attira = 0.f;
	float Musica = 0.f, TempoRadio = -1.f;
	float DitoSara = 0.f, Manica = -1.f; // quanto e arrivato il dito, dove passa la manica
	FVector DoveSara = FVector::ZeroVector;
	bool bCancellata = false;
	float TempoMano = -1.f;
	float TempoFine = -1.f;
	float TempoFrecce = -1.f;
	int32 ChiVede = 0;
	int32 Scacciato = 0;
	int32 Scritte = 0;
	bool bUscita = false;
};
