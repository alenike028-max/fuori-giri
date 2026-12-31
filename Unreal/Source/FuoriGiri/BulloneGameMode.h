#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "BulloneGameMode.generated.h"

class AGigante;
class ASpotLight;

// L'ultimo luogo. Il bullone e lento da tre anni: la riga di vernice sul blocco e quella sul bullone sono a un quarto di giro.
// Si sceglie: scappare dallo scarico, stringere e andarsene in silenzio, oppure stringere e togliere la propria riga.
UCLASS()
class FUORIGIRI_API ABulloneGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual bool Attivo(int32 Quale) const override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == Chiave ? EGesto::Spinge : EGesto::Tocca; }

private:
	enum EPunto { Riga, Chiave, Verita };

	void Costruisci();
	void MettiChiave();
	void AggiornaChiave(float Delta);
	void AggiornaColpi(float Delta);
	void AggiornaBruno(float Delta);
	void AggiornaScarico(float Delta);
	// Tutto si spegne e comincia il finale: a, b oppure c.
	void Finisce(const TCHAR* Quale);
	void AggiornaFine(float Delta);

	UPROPERTY() TObjectPtr<AStaticMeshActor> Testa;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Attrezzo;
	UPROPERTY() TObjectPtr<APointLight> Sotto;     // la luce rossa che scappa da sotto la rosetta
	UPROPERTY() TObjectPtr<APointLight> Vampa;     // l'ondata calda nello scarico
	UPROPERTY() TObjectPtr<APointLight> LuceFondo; // l'officina, in fondo allo scarico
	UPROPERTY() TObjectPtr<ASpotLight> Torcia;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Tubi;
	UPROPERTY() TObjectPtr<AGigante> Bruno;
	UPROPERTY() TObjectPtr<UAudioComponent> SuonoScarico;

	float Giro = 0.f;          // quanto ha girato il bullone, da zero a uno
	float TempoColpi = 0.f, Salto = 0.f;
	float TempoLuogo = 0.f;
	float TempoStretto = -1.f; // da quando e a posto
	float Onda = -1.f, Attesa = 2.f;
	float AttesaPasso = 0.f;
	float Chiude = -1.f;
	float Cerca = 0.f;
	int32 Dette = 0, Bruciature = 0;
	bool bScelta = false, bDetto = false, InviatoAvviso = false;
	FVector Sicuro = FVector(0.f, 1100.f, 100.f);
	FString Finale;
};
