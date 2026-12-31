#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaMovenze.h"
#include "BancoGameMode.generated.h"

class APointLight;
class ASpotLight;

// Il banco di tre anni fa, grande come una piazza. L'Elia di allora ci lavora sopra: sente muoversi qualcosa, si avvicina,
// si china a guardare, e prova a schiacciarlo con il martello. A ogni colpo salta tutto, anche chi ci cammina.
UCLASS()
class FUORIGIRI_API ABancoGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual float Attenzione() const override;
	virtual bool Attivo(int32 Quale) const override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == Filo ? EGesto::Strappa : EGesto::Spinge; }

private:
	enum EPunto { Chiave, Filo, Cornetta };
	// Lavora, sente qualcosa, si china a cercare, alza il martello, colpisce, resta a guardare, torna su. Scena: lo guida la storia.
	enum class EFa : uint8 { Lavora, Nota, Guarda, Alza, Colpo, Resta, Torna, Scena };

	void Costruisci();
	// Un pezzo che si tocca davvero: la collisione e la sua forma.
	AStaticMeshActor* Vero(const TCHAR* Nome, const FVector& Dove, float Yaw = 0.f);
	void Comincia(EFa Nuovo);
	void AggiornaGigante(float Delta);
	void AggiornaCustodia(float Delta);
	void AggiornaBalli(float Delta);
	void AggiornaTelefono(float Delta);
	// Il colpo: polvere, scintille, oggetti che saltano, Elia che rimbalza o vola via.
	void Colpisce(const FVector& Dove, float Forza);
	bool Nascosto() const;
	FVector Vicino(const FVector& Dove) const; // un posto libero dove atterrare
	void Braccio(AStaticMeshActor* Quale, float Lato, const FVector& Punta);
	FVector DalCorpo(const FVector& Metri) const; // un punto del suo corpo, con la schiena piegata

	struct FBallo { FVector Casa, Dove, Via; FRotator Posa, Giro, Gira; float Alto = 0.f; bool bFermo = true; };
	TArray<FBallo> Balli;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Cose;
	UPROPERTY() TArray<TObjectPtr<ASpotLight>> Lampade;
	TArray<float> LampadeBase;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Corpo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Testa;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Destro;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Sinistro;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Martello;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Coperchio;
	UPROPERTY() TObjectPtr<AStaticMeshActor> PezzoFilo;
	UPROPERTY() TObjectPtr<AStaticMeshActor> PezzoCornetta;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Lancetta;
	UPROPERTY() TObjectPtr<APointLight> Avviso;

	EFa Fa = EFa::Lavora;
	float TempoFa = 0.f;
	float Attesa = 9.f;
	float Visto = 0.f;
	Movenze::Curiosita Curioso; // si accosta con un occhio, si ritira, riprova con l'altro
	float ViaLungo = 0.f, ViaChino = 0.f;
	FVector ViaMano = FVector::ZeroVector, ViaAltra = FVector::ZeroVector;
	float Chino = 0.f, ChinoVoluto = 0.f;
	float Lungo_ = 1900.f, LungoVoluto = 1900.f; // dove sta lungo il banco
	FVector Bersaglio = FVector::ZeroVector;
	FVector Mano = FVector(1500.f, 1200.f, 500.f), Altra = FVector(2300.f, 1200.f, 500.f);
	FVector Osservato = FVector::ZeroVector;
	FQuat Sguardo = FQuat::Identity;
	float Presa = 0.f;      // quanto il martello e in mano
	float Alzato = 0.f;     // gradi del manico sopra l'orizzontale
	float Galleggia = 0.f;  // secondi di ricordo che restano: le cose si alzano da sole
	float Trema = 0.f;
	float Ritmo = 1.f;
	float Penombra = -1.f;
	float TempoChiave = -1.f;
	float Squillo = 0.f;
	float TempoFine = -1.f;
	int32 Colpi = 0, Presi = 0, Sguardi = 0;
	bool bRisponde = false;
	bool bUscita = false;
};
