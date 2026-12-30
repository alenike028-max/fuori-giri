#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "SerbatoioGameMode.generated.h"

class AGigante;
class ASpotLight;

// Il serbatoio: buio completo. Un colpo di chiave sulla lamiera, e l'eco disegna le cose per un momento.
// Dove ristagna il vapore, pero, quel colpo e una scintilla.
UCLASS()
class FUORIGIRI_API ASerbatoioGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	// Il colpo di chiave: F, il tasto sinistro del mouse o il dorsale sinistro. Lo usa anche la prova automatica.
	UFUNCTION(BlueprintCallable, Category = "Serbatoio")
	void Batti();

protected:
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Strappa : Quale == 1 ? EGesto::Stringe : EGesto::Spinge; }

private:
	struct FEco { TObjectPtr<APointLight> Luce; float Tempo = 99.f; float Forza = 1.f; float Ampiezza = 1500.f; };

	void Costruisci();
	void Eco(const FVector& Dove, float Forza, float Ampiezza, const FLinearColor& Colore);
	void AggiornaEchi(float Delta);
	void AggiornaPieno(float Delta);
	int32 NelVapore(const FVector& Dove) const;

	TArray<FEco> Echi;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Fuochi;
	UPROPERTY() TObjectPtr<APointLight> Alone;
	UPROPERTY() TObjectPtr<APointLight> Lampo;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Ambre;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Tappo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Pistola;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Galleggiante;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Zattera;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Calza;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Sole;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoVapore;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoBenzina;

	float PausaColpo = 0.f;
	float PausaGoccia = 0.f;
	float PausaFumo = 0.f;
	float TempoLampo = 9.f;
	float TempoPieno = -1.f;
	float Livello = -40.f;
	FVector Punta = FVector::ZeroVector;
	int32 Goccia = 0;
	int32 Colpi = 0;
	int32 Scoppi = 0;
	bool bPremuto = false;
	bool bUscita = false;
};
