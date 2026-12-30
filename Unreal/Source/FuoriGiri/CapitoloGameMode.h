#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EliaCharacter.h"
#include "CapitoloGameMode.generated.h"

class AEffettiSala;
class AEliaCharacter;
class APointLight;
class AStaticMeshActor;
class UInstancedStaticMeshComponent;
class UAudioComponent;

namespace Forme
{
	inline const TCHAR* const Cubo = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline const TCHAR* const Tondo = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
}

// Quello che i capitoli hanno in comune: testi, forme, punti da riparare, buio e passaggio al capitolo dopo.
UCLASS(Abstract)
class FUORIGIRI_API ACapitoloGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACapitoloGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	int32 QuantiRiparati() const { return Riparati; }

	FString Sottotitolo;
	FString Obiettivo;
	FString Suggerimento;
	float AvanzamentoRiparazione = 0.f;
	int32 InvitoAttivo = -1; // il punto da toccare adesso, per disegnargli accanto il contagiri
	const FVector& DovePunto(int32 Quale) const { return Punti[Quale]; }
	int32 QuantiPunti() const { return Punti.Num(); }
	float Buio = 0.f; // 1: schermo nero
	bool bTitolo = false;
	// Lo schizzo dell'auto tra un luogo e l'altro (Schizzo.h): da dove, a dove, quanto e gia disegnato, quanto si vede.
	FString SchizzoDa, SchizzoA;
	float SchizzoTempo = 0.f;
	float SchizzoAlfa = 0.f;
	bool InPassaggio() const { return TempoVarco >= 0.f || TempoArrivo >= 0.f || InUscita(); }

protected:
	// Chi arriva dal buio di solito riapre gli occhi in fretta; da svenuto, piano.
	virtual bool ArrivaSvenuto() const { return false; }
	// Da dove si sbuca, rispetto a dove si comincia a camminare. Chi cade dall'alto lo dice qui.
	virtual FVector Sbuca() const { return FVector(-130.f, 0.f, -38.f); }
	AStaticMeshActor* Forma(const TCHAR* Mesh, const FVector& Centro, const FVector& Misure, const FLinearColor& Colore, float Yaw = 0.f);
	// Un pezzo modellato (Strumenti/crea_sala.py), senza collisione. Nullo se non e stato importato.
	AStaticMeshActor* Pezzo(const TCHAR* Nome, const FVector& Dove, float Yaw = 0.f);
	// Lo stesso pezzo ripetuto molte volte costa quanto uno solo. Falso se non e stato importato.
	bool Schiera(const TCHAR* Nome, const FTransform& Dove);
	APointLight* Luce(const FVector& Posizione, const FLinearColor& Colore, float Intensita);
	// "BRUNO: ..." arriva da fuori, ovattata; "BRUNO (davanti): ..." e di chi ha il viso a un passo da Elia.
	// Il trattamento e nel file audio (Strumenti/crea_voci.py), qui si toglie il segno e si trova la direzione.
	void Di(const FString& Testo, float Durata);
	AEliaCharacter* Elia() const;

	// Un punto su cui tenere premuto E. Guasto: luce rossa che diventa verde, gesto con la chiave, scintille.
	int32 Punto(const FVector& Dove, const FVector& Uscita, float Durata, const FString& Invito, bool bGuasto);
	virtual bool Attivo(int32 Quale) const { return true; }
	virtual void Riparato(int32 Quale) {}
	// I guasti si stringono con la chiave; gli altri punti, se il capitolo non dice altro, si guardano soltanto.
	virtual EGesto GestoPer(int32 Quale) const { return Guasti[Quale] ? EGesto::Stringe : EGesto::Niente; }
	void AggiornaRiparazioni(float Delta);
	void EffettiRiparazioni(float Delta, bool bVapore);
	void SuoniRiparazioni(float Delta);

	// L'uscita verso il prossimo luogo: ci si aggrappa al bordo con due mani e ci si infila. Avanti e verso dove si entra.
	void Varco(const FVector& Bordo, const FVector& Avanti, const TCHAR* Mappa, const TCHAR* Invito = TEXT("infilati"));
	// Lo schermo si fa nero, lo schizzo mostra la strada, poi comincia l'altra mappa.
	void VaiA(const FString& Mappa, float Durata = 1.f);
	bool InUscita() const { return !Prossima.IsEmpty(); }

	UPROPERTY()
	TArray<TObjectPtr<APointLight>> Guasti; // nullo per i punti che non sono guasti

	UPROPERTY()
	TObjectPtr<AEffettiSala> Effetti;

	UPROPERTY()
	TArray<TObjectPtr<UAudioComponent>> SuoniVapore;

	UPROPERTY()
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> Schiere;

	TArray<FVector> Punti;   // i dadi da stringere
	TArray<FVector> Uscite;  // da che parte escono vapore e scintille
	TArray<float> Durate;
	TArray<FString> Inviti;
	TArray<float> Progresso;
	int32 InRiparazione = -1;
	int32 Riparati = 0;
	float DistanzaRiparazione = 230.f;

private:
	void AggiornaVarco(float Delta);
	void AggiornaArrivo(float Delta);
	int32 PuntoVarco = -1;
	FString MappaVarco;
	FVector VarcoAvanti = FVector::ForwardVector;
	FVector VarcoDa = FVector::ZeroVector;
	FRotator VarcoVerso = FRotator::ZeroRotator;
	float TempoVarco = -1.f;
	float TempoArrivo = -1.f;
	FString Prossima;
	float DurataBuio = 1.f;
	bool bDalBuio = false;
	bool bPartito = false;
	float TempoTesto = 0.f;
	float AttesaVapore = 0.f;
	float AttesaScintille = 0.f;
	float AttesaChiave = 0.f;
};
