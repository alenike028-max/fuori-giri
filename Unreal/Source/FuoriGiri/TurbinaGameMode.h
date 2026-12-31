#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaTurbina.h"
#include "TurbinaGameMode.generated.h"

class AGigante;
class ASpotLight;

// La turbina: dal collettore rovente si passa tra le pale di due giranti fino al lato gelato, e si torna indietro
// mentre Bruno da gas. In mezzo, sotto l'albero, lo scarico dell'olio che porta in coppa.
UCLASS()
class FUORIGIRI_API ATurbinaGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override { return Quale == Riparati && (Quale != Dado || bDettoFreddo); }
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == Morchia ? EGesto::Strappa : Super::GestoPer(Quale); }

private:
	enum EPunto { Fascetta, Dado, Morchia };
	enum class EFase : uint8 { Calma, Avviso, Gas };

	struct FGhiacciolo
	{
		TObjectPtr<AStaticMeshActor> Chi;
		FVector Appeso = FVector::ZeroVector;
		float Tempo = -1.f; // da quando scricchiola; negativo: fermo
		float Lungo = 0.f;
		bool bCaduto = false;
	};

	void Costruisci();
	void AggiornaGiranti(float Delta);
	void AggiornaPiastre(float Delta);
	void AggiornaMano(float Delta);
	void AggiornaGhiaccio(float Delta);
	void Respinto(const FVector& Dove, const TCHAR* Suono);

	UPROPERTY() TObjectPtr<AStaticMeshActor> Calda;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Fredda;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Alberi;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Piastre;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Vivi;
	UPROPERTY() TArray<TObjectPtr<APointLight>> Bagliori;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Sonda;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Croste;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<ASpotLight> Giorno;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoAria;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoMotore;
	TArray<FGhiacciolo> Ghiaccioli;

	EFase Fase = EFase::Calma;
	float TempoFase = 0.f;
	float Angolo = 0.f;
	float Giro = 0.f;
	float TempoMano = -1.f;
	float TempoPiastre = 0.f;
	float Presa = -1.f;      // da quando la mano lo tiene
	float ProssimoGhiaccio = 2.f;
	float AttritoVero = 8.f;
	FVector Caccia = FVector::ZeroVector;
	bool bDettoCentro = false;
	bool bDettoFreddo = false;
	bool bDettoPale = false;
	bool bRicordo = false;
	int32 Vampate = 0;
	int32 Preso = 0;
};
