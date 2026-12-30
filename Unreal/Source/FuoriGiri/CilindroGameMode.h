#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaCilindro.h"
#include "CilindroGameMode.generated.h"

class AGigante;
class APointLight;
class ASpotLight;
class AStaticMeshActor;
class UAudioComponent;

// Costruisce la stanza da codice e dirige la scena: basta premere Play in una mappa vuota.
UCLASS()
class FUORIGIRI_API ACilindroGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

private:
	void Anello(float Interno, float Esterno, float Da, float A, const FLinearColor& Colore);
	void CostruisciNicchia(float Gradi, float Base, const FLinearColor& Colore);
	void CostruisciStanza();
	void CambioFase();
	void AggiornaEffetti(float Delta);
	void AvviaSuoni();
	void AggiornaSuoni(float Delta);
	void Finale(float Delta);
	void GuardaBruno(float Prima);

	Cilindro::Orologio Orologio;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Pistone;

	UPROPERTY()
	TArray<TObjectPtr<APointLight>> Lampade;

	float AttesaPolvere = 0.f;

	// Suoni continui: il volume segue quello che succede nella sala.
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoFondo;
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoMotore;
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoAria;
	float ForzaMotore = 0.f;
	float ForzaFondo = 1.f;
	float AltezzaPrima = 0.f;
	float VelocitaPrima = 0.f;
	float TempoFinale = 0.f;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Coperchio;
	UPROPERTY()
	TObjectPtr<AGigante> Bruno;
	UPROPERTY()
	TObjectPtr<ASpotLight> Torcia;
	UPROPERTY()
	TObjectPtr<APointLight> LuceBruno;
};
