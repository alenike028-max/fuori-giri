#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "OfficinaGameMode.generated.h"

class ASkeletalMeshActor;
class AGigante;
class ULightComponent;

// L'officina di notte: il foglio, il ponte, il cofano, i tre colpi e il segno giallo.
UCLASS()
class FUORIGIRI_API AOfficinaGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool HaVetrina() const override { return true; }

protected:
	virtual bool Attivo(int32 Quale) const override { return Quale >= PrimoRicordo ? Guardato(Quale) : Quale == Passo && !bCerca; }
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == Leva ? EGesto::Preme : Quale == Segno ? EGesto::Tocca : Super::GestoPer(Quale); }

private:
	// Nell'ordine in cui si fanno; i punti da toccare hanno gli stessi numeri.
	enum EPasso { Foglio, Leva, Cofano, Candela, Bobina, Segno, Fatto };
	// Sulla parete accanto al banco c'e chi era Elia: si guarda se si vuole, non fa parte dei compiti.
	static constexpr int32 PrimoRicordo = 6;
	bool Guardato(int32 Quale) const;
	int32 Ricordo = 0;

	// Una scena guidata: la vista passa da un'inquadratura all'altra senza stacchi.
	enum class EScena { Nessuna, Ingresso, Foglio, Cofano, Motore, Ricordo };
	struct FInquadratura { float Quando; FVector Dove; FVector Mira; float Gradi; float Fuoco; };

	void Comincia(EScena Quale);
	void AggiornaScena(float Delta);
	void EntraNelMotore(float Prima);
	void EntraDallaPorta(float Prima);
	void ArrivaBruno(float Prima);
	void Neon(float Quanto);
	void TrovaAuto();
	void AggiornaAuto(float Delta);
	void AggiornaColpi(float Delta);
	// Il menu iniziale e l'officina stessa: a ogni riga la ripresa vola in un altro angolo, tra pioggia, lampi e tre colpi.
	void AggiornaVetrina(const class ACilindroController& Regia, float Delta);
	FVector VetrinaDove = FVector::ZeroVector, VetrinaMira = FVector::ZeroVector, VetrinaVia = FVector::ZeroVector, VetrinaGira = FVector::ZeroVector;
	float TempoVetrina = 0.f, VetrinaCampo = 78.f, VetrinaFuoco = 330.f, VetrinaCofano = -1.f, ProssimoLampo = 5.f, ProssimiColpi = 8.f;
	bool bTuono = false;
	UPROPERTY()
	TObjectPtr<APointLight> LuceTemporale;
	int32 PassoDetto = -1;

	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Auto; // tutto quello che sale e scende con il ponte
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Sportello;    // il cofano
	UPROPERTY()
	TObjectPtr<APointLight> LuceColpi;
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoPonte;
	TArray<FVector> Base;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Carta;
	UPROPERTY()
	TObjectPtr<ASkeletalMeshActor> ManoCarta; // la destra di Elia, che la tiene
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Molle; // le molle a gas del cofano: per lato, cilindro e stelo
	UPROPERTY()
	TObjectPtr<APointLight> LuceVano;
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Trave; // la chiave che cade accanto a Elia
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Trucioli;
	UPROPERTY()
	TArray<TObjectPtr<ULightComponent>> Luci;
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoAria;
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Porta;        // quella che Elia spinge per entrare
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoPioggia;
	UPROPERTY()
	TObjectPtr<APointLight> LuceBussola;
	bool bArrivato = false;
	TArray<float> LuciBase;
	TArray<FVector> TrucioliBase;
	TArray<FInquadratura> Riprese;
	FTransform CartaBase;
	EScena Scena = EScena::Nessuna;
	float TempoScena = 0.f;
	UPROPERTY()
	TObjectPtr<AGigante> Bruno;
	UPROPERTY()
	TObjectPtr<APointLight> LuceBruno;
	float SaltoTenuto = 0.f;
	float Tirati = 0.f; // quanto il respiro ha gia trascinato i trucioli

	// Finale B, "ripari": e mattina, l'auto e perfetta. Sara chiude il cofano, se ne va, e sente tre colpi.
	void AggiornaFinale(float Delta);
	UPROPERTY()
	TObjectPtr<AGigante> Sara;
	bool bFinale = false;
	float TempoFinale = 0.f, CofanoFinale = -1.f;

	int32 Passo = Foglio;
	bool bCerca = false; // si cerca da dove vengono i colpi
	int32 Fonte = 0;
	float TempoColpi = 0.f;
	float Apertura = 0.f;
	float TempoCofano = -1.f; // da quando si e tirata la leva
	FVector PresaFoglio = FVector::ZeroVector; // dove le dita stringono, rispetto al corpo
	FQuat GiroPresa = FQuat::Identity;
	void PrendiFoglio(const FVector& Occhi, const FRotator& Verso, float Prima);
	float VolumePonte = 0.f;
	float AltezzaPrima = 0.f;
};
