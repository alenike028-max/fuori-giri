#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "RaffreddamentoGameMode.generated.h"

class AGigante;
class ASpotLight;

// Il raffreddamento: sott'acqua si salta alto e si cammina piano, l'aria e quella delle bolle, la pompa spinge a ondate.
// Chiuse le tre perdite il motore si scalda, il termostato si apre e la corrente porta al radiatore.
UCLASS()
class FUORIGIRI_API ARaffreddamentoGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale == Riparati; }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 1 ? EGesto::Stringe : EGesto::Spinge; }

private:
	UPROPERTY() TObjectPtr<AStaticMeshActor> Mercurio;
	UPROPERTY() TObjectPtr<APointLight> LuceTermometro;
	struct FBolla { FVector Posto = FVector::ZeroVector; float Sale = 0.f; float Misura = 0.f; float Fase = 0.f; int32 Colonna = 0; };

	void Costruisci();
	void AggiornaAcqua(float Delta);
	void AggiornaBolle(float Delta);
	void AggiornaBruno(float Delta);
	void AggiornaTermostato(float Delta);
	bool SottAcqua(const FVector& Punto) const;

	TArray<FBolla> Bolle;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FormeBolle;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Luci;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Tappo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Piattello;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Giorno;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoAcqua;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoCorrente;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoVapore;
	TArray<FLinearColor> Colori;

	float Aria = 1.f;
	float TempoPompa = 0.f;
	float Spinta = 0.f;
	float TempoBruno = -1.f;
	float TempoCaldo = -1.f;
	float Passo0 = 650.f;
	float Salto0 = 630.f;
	float Peso0 = 1.6f;
	int32 UltimaColonna = 0;
	int32 Affogato = 0;
	bool bPreso = false;
	bool bMisurato = false;
	bool bUscita = false;
};
