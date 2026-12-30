#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Gigante.generated.h"

class UPoseableMeshComponent;

// Bruno o Sara, visti da chi e alto un dito. Si dice dove sta il viso, cosa guarda e dove va la mano: il corpo segue.
// Modelli e ossa vengono da Strumenti/crea_giganti.py.
UCLASS()
class FUORIGIRI_API AGigante : public AActor
{
	GENERATED_BODY()

public:
	AGigante();
	// Chi: "bruno" o "sara". Nullo se il modello non e stato importato.
	static AGigante* Nasci(UWorld* Mondo, const TCHAR* Chi, float Scala);
	virtual void Tick(float DeltaSeconds) override;

	FVector Viso = FVector::ZeroVector;    // il punto in mezzo agli occhi
	FRotator Verso = FRotator::ZeroRotator; // da che parte e rivolto il corpo
	float Chino = 0.f;                      // gradi di schiena piegata in avanti
	float Piega = 0.f;                      // gradi di testa inclinata di lato

	// Attento: gli occhi restano fissi su quel punto. Altrimenti vagano li attorno.
	void Osserva(const FVector& Punto, bool bAttento) { Mira = Punto; bFisso = bAttento; }
	// La mano destra arriva con le dita su un punto, venendo da quella direzione. Quanto: 0 a riposo, 1 arrivata.
	// Pollice: da che parte sta il pollice, cioe quanto la mano e girata sul polso.
	void Allunga(const FVector& Punto, const FVector& Direzione, float Quanto, const FVector& Pollice = FVector::UpVector) { Presa = Punto; VersoMano = Direzione; Steso = Quanto; VersoPollice = Pollice; }
	// Con la punta delle dita: solo pollice e indice, le altre restano raccolte. Altrimenti tutta la mano.
	void Stringi(float Quanto, bool bPunta = false) { Pugno = Quanto; bPizzica = bPunta; }
	void Batti() { TempoBattito = 0.f; }

private:
	void Calcola();
	int32 Osso(const TCHAR* Nome) const;

	UPROPERTY()
	TObjectPtr<UPoseableMeshComponent> Corpo;

	// Posa di partenza, nello spazio del corpo: avanti +Y, sinistra +X, alto +Z.
	TArray<FTransform> Prima;
	TArray<int32> Padri;
	TArray<FName> Nomi;
	TArray<FQuat> Giro;
	TArray<FVector> Posto;

	FVector Mira = FVector::ZeroVector;
	FVector MiraTesta = FVector::ZeroVector;
	FVector MiraOcchi = FVector::ZeroVector;
	FVector Vaga = FVector::ZeroVector;
	FVector Presa = FVector::ZeroVector;
	FVector VersoMano = FVector::ForwardVector;
	FVector VersoPollice = FVector::UpVector;
	float Steso = 0.f;
	float Pugno = 0.f;
	float TempoBattito = 9.f;
	float AttesaBattito = 2.f;
	float AttesaVaga = 0.f;
	bool bPizzica = false;
	bool bFisso = false;
	bool bNato = false;
};
