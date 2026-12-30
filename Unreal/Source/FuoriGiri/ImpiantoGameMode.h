#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "ImpiantoGameMode.generated.h"

class AGigante;
class ASpotLight;

// L'impianto elettrico: una citta di notte sopra una basetta. I pulsanti danno corrente a un circuito o all'altro:
// i rele di quello acceso abbassano i ponti, ma sulle sue strade corrono le scintille.
UCLASS()
class FUORIGIRI_API AImpiantoGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Spinge : EGesto::Strappa; }

private:
	struct FTasto { FVector Posto; int32 Circuito; TObjectPtr<AStaticMeshActor> Cupola; bool bSotto = false; float Giu = 0.f; };
	struct FPonte { FVector Cerniera; int32 Circuito; TObjectPtr<AStaticMeshActor> Braccio; TObjectPtr<AStaticMeshActor> Appoggio; TObjectPtr<APointLight> Luce; float Alzato = 1.f; };
	struct FStrada { float X; int32 Circuito; float Verso; TObjectPtr<AStaticMeshActor> Pista; TObjectPtr<APointLight> Luce; TObjectPtr<AStaticMeshActor> Auto[2]; TObjectPtr<APointLight> Fari[2]; float Acceso = 0.f; };

	void Costruisci();
	bool Corrente(int32 Circuito) const { return !bSpento && Acceso == Circuito && !bSfilato; }
	void AggiornaTasti(float Delta);
	void AggiornaPonti(float Delta);
	void AggiornaStrade(float Delta);
	void AggiornaBruno(float Delta);
	void Cade();

	TArray<FTasto> Tasti;
	TArray<FPonte> Ponti;
	TArray<FStrada> Strade;
	UPROPERTY() TArray<TObjectPtr<AActor>> Tutti; // tiene in vita quello che sta nelle tre file qui sopra
	UPROPERTY() TObjectPtr<AStaticMeshActor> Fusibili[2];
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Tratti;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Lampioni;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Lame;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Bruciato;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Giorno;
	UPROPERTY() TObjectPtr<UAudioComponent> Ronzio;
	UPROPERTY() TObjectPtr<UAudioComponent> Radio;

	int32 Acceso = -1;
	int32 InMano = 0;
	int32 Colpi = 0;
	float Ora = 0.f;
	float TempoBruno = -1.f;
	float TempoGiro = 0.f;
	float TempoFermo = 0.f;
	float TempoSpento = -1.f;
	float TempoRadio = -1.f;
	FVector Caccia = FVector::ZeroVector;
	bool bSfilato = false;
	bool bSpento = false;
	bool bInvita = false;
	bool bUscita = false;
};
