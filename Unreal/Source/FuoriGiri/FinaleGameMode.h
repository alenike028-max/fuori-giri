#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "FinaleGameMode.generated.h"

class ASpotLight;

// Due dei tre finali, sulla statale di quella notte. "a": chi e scappato si rialza sull'asfalto, e la stessa auto arriva.
// "c": chi ha detto la verita e di nuovo grande, all'alba, e l'auto si ferma piano accanto a lui. Il finale "b" e in officina.
UCLASS()
class FUORIGIRI_API AFinaleGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual bool ArrivaSvenuto() const override { return true; }
	virtual bool SognaConVera() const override { return false; } // qui e tutto vero

private:
	bool Alba() const;
	void Costruisci();
	void Scappato(float Prima, float Delta);
	void Raccontato(float Prima, float Delta);
	void MuoviAuto(float X, float Y, float Yaw, float Forza);
	AStaticMeshActor* Vera(const TCHAR* Nome, const FVector& Dove, float Yaw);

	UPROPERTY() TObjectPtr<AStaticMeshActor> Auto;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Fari;
	UPROPERTY() TObjectPtr<APointLight> Riverbero;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoAuto;

	float Tempo = 0.f;
	float AutoX = 0.f, AutoY = 0.f, Attesa_ = 0.f;
	FVector AutoLuogo = FVector::ZeroVector;
	float Nero = -1.f;
	int32 Colpi = 0;
	bool bDetta = false, bClacson = false, bFrena = false, bParla = false, bFerma = false, bFine = false;
};
