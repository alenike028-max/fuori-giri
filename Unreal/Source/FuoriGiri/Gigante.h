#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LogicaMovenze.h"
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
	// Quello che i capitoli chiedono qui sopra e una meta: il corpo ci arriva con il suo peso, mai di scatto.
	float Accosto = 2.5f;   // di quanti dei suoi centimetri avvicina l'occhio a quello che ha visto. 0: resta dove lo mette il capitolo
	FVector VersoGomito = FVector(-0.6f, -0.8f, -0.3f); // da che parte sporge il gomito quando allunga la mano: destra (meno), davanti, alto
	bool bOccupato = false; // la mano tiene qualcosa: ci resta attaccata, e non e mai una minaccia
	// Per l'occhio in alto: 0 non c'e, 0.35 cerca, 0.7 guarda proprio Elia, 1 allunga la mano per prenderlo.
	float Attenzione() const;
	FVector DoveGuarda() const { return VisoOra; }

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
	void Parla(float DeltaSeconds);
	void Muovi(float DeltaSeconds);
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
	FString Persona;
	float Bocca = 0.f;      // 0 chiusa, 1 aperta quanto serve a parlare
	float Slancio = 0.f;    // la foga del discorso: testa, sopracciglia e petto la seguono piu lenti
	float VoceMassima = 0.02f;
	float TempoVoce = 0.f;
	float TempoBattito = 9.f;
	float AttesaBattito = 2.f;
	float AttesaVaga = 0.f;
	Movenze::Curiosita Curioso;
	FVector VisoOra = FVector::ZeroVector, ViaViso = FVector::ZeroVector, ViaTesta = FVector::ZeroVector;
	FVector PresaOra = FVector::ZeroVector, PresaPrima = FVector::ZeroVector, ViaPresa = FVector::ZeroVector;
	FVector DitaOra = FVector::ForwardVector, PolliceOra = FVector::UpVector;
	FQuat VersoOra = FQuat::Identity;
	float ChinoOra = 0.f, ViaChino = 0.f, PiegaOra = 0.f, ViaPiega = 0.f;
	float StesoOra = 0.f, ViaSteso = 0.f, PugnoOra = 0.f, ViaPugno = 0.f, VeloceMano = 0.f;
	float Seme = 0.f;       // due giganti insieme non respirano all'unisono
	bool bPizzica = false;
	bool bFisso = false;
	bool bNato = false;
};
