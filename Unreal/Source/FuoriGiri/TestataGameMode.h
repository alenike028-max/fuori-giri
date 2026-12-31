#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaTestata.h"
#include "TestataGameMode.generated.h"

class AGigante;
class ASpotLight;

// La testata: una navata sotto due alberi a camme. Si cammina sui piattelli delle molle, che salgono e scendono;
// quando Bruno da gas lanciano in alto. Poi Sara toglie il tappo e versa l'olio.
UCLASS()
class FUORIGIRI_API ATestataGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual bool Attivo(int32 Quale) const override { return Quale != Filtrino || TempoFuori > 10.4f; }
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == Filtrino ? EGesto::Strappa : Super::GestoPer(Quale); }

private:
	enum EPunto { Cappello, Registro, Filtrino };

	struct FPunteria
	{
		TObjectPtr<AStaticMeshActor> Disco;     // quello che si tocca
		TObjectPtr<AStaticMeshActor> Piattello;
		TObjectPtr<AStaticMeshActor> Molla;
		TObjectPtr<AStaticMeshActor> Mollina;
		TObjectPtr<AStaticMeshActor> Camma;
		int32 Colonna = 0;
		int32 Fila = 0;
		float Prima = 0.f;
		float Pausa = 0.f; // dopo un lancio
	};

	void Costruisci();
	void AggiornaPunterie(float Delta);
	void AggiornaSara(float Delta);
	void CambioFase();

	TArray<FPunteria> Punterie;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Vivi; // tiene vivi i pezzi elencati nelle punterie
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Alberi;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Tappo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Colata;
	UPROPERTY() TObjectPtr<APointLight> LuceOlio;
	UPROPERTY() TObjectPtr<APointLight> LuceSara;
	UPROPERTY() TObjectPtr<ASpotLight> Raggio;
	UPROPERTY() TObjectPtr<AGigante> Sara;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoFondo;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoMotore;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoOlio;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Navata;
	TArray<float> NavataBase;

	Testata::Albero Orologio;
	float TempoSara = -1.f;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Fango; // tappa il foro finche Elia non lo strappa
	float TempoFuori = -1.f; // da quando Elia e oltre la colata
	float TempoFondo = 0.f;
	float Versa = 0.f;       // da 0 a 1: quanto e larga la colata
	float Ricorda = 0.f;     // la luce del ricordo
	bool bRicordo = false;
	bool bVistoPrima = false;
	int32 Gas = 0;
	int32 Cadute = 0;
};
