#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "NotteGameMode.generated.h"

class AGigante;
class ASpotLight;

// La statale di tre anni fa. Il tempo scorre solo quando Elia si muove: la pioggia resta a mezz'aria, le auto si fermano
// a un passo da lui, i pezzi sospesi sul vuoto smettono di cadere.
UCLASS()
class FUORIGIRI_API ANotteGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	// Quanto corre il tempo adesso: zero da fermo, uno di corsa. Lo legge anche la prova automatica.
	UPROPERTY(BlueprintReadOnly, Category = "Notte")
	float Scorre = 0.f;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool SognaConVera() const override { return false; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == PuntoDado ? EGesto::Stringe : EGesto::Tocca; }

private:
	void Costruisci();
	AStaticMeshActor* Auto(const TCHAR* Nome, const FVector& Dove, float Yaw);
	void AggiornaPioggia(float Delta);
	// La luna-bullone che gira di un quarto, le sette candeline, i fulmini appesi, la canzone che rallenta con lui.
	void AggiornaVisioni(float Delta);
	void AggiornaTraffico(float Delta);
	void AggiornaVuoto(float Delta);
	void AggiornaVera(float Delta);
	void AggiornaFine(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Traffico;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Fari;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Sospesi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Appoggi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Sbarre;
	UPROPERTY() TObjectPtr<AStaticMeshActor> AutoVera;
	UPROPERTY() TObjectPtr<APointLight> Vicina;
	UPROPERTY() TObjectPtr<APointLight> Lampo;
	UPROPERTY() TObjectPtr<APointLight> Specchio;
	UPROPERTY() TObjectPtr<APointLight> Squilla;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<UAudioComponent> Pioggia;

	UPROPERTY() TObjectPtr<AStaticMeshActor> LunaBullone;
	UPROPERTY() TObjectPtr<ASpotLight> LuceLuna;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Cere;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Fiamme;
	UPROPERTY() TArray<TObjectPtr<APointLight>> LuciCere;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Saette;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Relitti;
	UPROPERTY() TObjectPtr<UAudioComponent> Canzone;
	TArray<float> Accese;
	TArray<FVector> CasaRelitti;
	float GiroLuna = 0.f, VoltaLuna = 0.f;
	int32 QuartiLuna = 0;

	TArray<float> Corsie;
	TArray<float> Avanti;
	float Notte = 0.f;
	float Era = 0.f;
	float Goccia = 0.f;
	float Prossima = 1.f;
	float Caduta = 0.f;
	float TempoAuto = -1.f;
	float TempoFine = -1.f;
	float Bagliore = 0.f;
	int32 Passate = 0;
	int32 Urti = 0;
	int32 Voli = 0;
	int32 PuntoDado = -1, PuntoVetro = -1; // nascono con l'auto di Vera, dopo il foglietto del ricordo: il numero non e fisso
	bool bUscita = false;
};
