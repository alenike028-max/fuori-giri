#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Suoni.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

// I suoni del gioco, caricati all'avvio e chiamati per nome. Se un file manca si gioca in silenzio.
UCLASS()
class FUORIGIRI_API USuoni : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static USuoni* Di(const UObject* Contesto);

	// Un colpo solo, in un punto della sala. Varia: quanto puo cambiare il tono ogni volta.
	void Suona(const TCHAR* Nome, const FVector& Punto, float Volume = 1.f, float Varia = 0.f, float Tono = 1.f) const;

	// Un suono del menu: si sente anche a gioco fermo.
	void Tocco(const TCHAR* Nome, float Volume = 1.f, float Tono = 1.f) const;

	// Un suono continuo: con il punto si sente da li, senza si sente ovunque.
	UAudioComponent* Ciclo(const TCHAR* Nome, float Volume, const FVector* Punto = nullptr) const;

	// Una battuta: il file si trova dal testo. Chi parla interrompe se stesso, non gli altri. Rende la durata, zero se la voce manca.
	// Verso: da che parte arriva la voce rispetto a chi ascolta; senza, e nella testa di Elia.
	float Parla(const FString& Battuta, const FVector* Verso = nullptr);
	// Quanto e forte in questo istante la voce di chi parla ("bruno", "sara"): zero se tace. Muove le bocche.
	float Volume(const TCHAR* Chi) const;

	int32 Quanti() const { return Tutti.Num(); }

private:
	UPROPERTY()
	TMap<FName, TObjectPtr<USoundBase>> Tutti;

	UPROPERTY()
	TMap<FName, TObjectPtr<USoundBase>> Voci;

	UPROPERTY()
	TMap<FString, TObjectPtr<UAudioComponent>> Parlano;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> Distanza;
};
