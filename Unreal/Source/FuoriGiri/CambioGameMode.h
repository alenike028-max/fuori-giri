#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "CambioGameMode.generated.h"

class AGigante;

// Il cambio, con l'auto in marcia: gli ingranaggi sono giostre che portano con se chi ci sale, i bracci rossi si saltano.
// A ogni marcia tutto si ferma un attimo, e poi gira al contrario. In cima alla leva c'e la mano di Bruno.
UCLASS()
class FUORIGIRI_API ACambioGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { const AEliaCharacter* Lui = Elia(); return Lui && Lui->GetActorLocation().X > (Quale == 0 ? 1300.f : 0.f); }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Strappa : EGesto::Spinge; }

private:
	void Costruisci();
	void AggiornaMarce(float Delta);
	void AggiornaGiostre(float Delta);
	void AggiornaLeva(float Delta);
	void AggiornaFine(float Delta);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Vestite;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Piani;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Bracci;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Leva;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Scheggia;
	UPROPERTY() TObjectPtr<AGigante> Bruno;

	FVector Sicuro = FVector(150.f, 0.f, 100.f);
	FVector Piede = FVector(2300.f, -230.f, 360.f);
	float Gira = 0.f;       // -1 .. 1: quanto e in che verso
	float Verso = 1.f;
	float TempoMarcia = 0.f;
	float Angolo = 0.f;
	float TempoCerca = -1.f;
	float TempoFine = -1.f;
	int32 Colpi = 0;
	bool bUscita = false;
};
