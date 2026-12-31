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
	// Per l'occhio in alto: 0 nessuno, 0.35 lo cercano, 0.7 lo guardano, 1 provano a prenderlo.
	virtual float Attenzione() const;
	float AvanzamentoRiparazione = 0.f;
	int32 InvitoAttivo = -1; // il punto da toccare adesso, per disegnargli accanto il contagiri
	const FVector& DovePunto(int32 Quale) const { return Punti[Quale]; }
	int32 QuantiPunti() const { return Punti.Num(); }
	float Buio = 0.f; // 1: schermo nero
	bool bTitolo = false;
	int32 Epilogo = 0;       // quale dei tre finali: 1 scappi, 2 ripari, 3 racconti
	int32 FinaliVisti = 0;   // un bit per ciascuno
	// Il foglietto nascosto in questo luogo (Ricordi.h): quale si sta leggendo, da quanto, e quali sono gia stati trovati.
	int32 RicordoLetto = -1;
	float TempoRicordo = 0.f;
	static int32 RicordiTrovati();
	float Battito = 0.f, Fulmine = 0.f; // il menu iniziale: i colpi fanno saltare la lancetta, i lampi schiariscono
	virtual bool HaVetrina() const { return false; } // il menu iniziale ha una ripresa sua, e il gioco non si ferma

	// I suggerimenti della pausa: per l'obiettivo di adesso, dal piu leggero al piu preciso, uno per volta.
	const TArray<FString>& Aiuti() const { return AiutiOra; }
	int32 AiutiVisti() const { return Visti; }
	float AttesaAiuto() const; // secondi prima di poterne chiedere un altro
	bool ChiediAiuto();
	// Lo schizzo dell'auto tra un luogo e l'altro (Schizzo.h): da dove, a dove, quanto e gia disegnato, quanto si vede.
	FString SchizzoDa, SchizzoA;
	float SchizzoTempo = 0.f;
	float SchizzoAlfa = 0.f;
	bool InPassaggio() const { return TempoVarco >= 0.f || TempoArrivo >= 0.f || InUscita(); }

	// Per le prove automatiche (Strumenti/prova): dove si lavora, da che parte si sta, dove si esce.
	UFUNCTION(BlueprintCallable, Category = "Prova")
	TArray<FVector> PuntiProva() const { return Punti; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	TArray<FVector> VersiProva() const { return Uscite; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	TArray<bool> GuastiProva() const { TArray<bool> R; for (const TObjectPtr<APointLight>& G : Guasti) { R.Add(G != nullptr); } return R; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	int32 TurnoProva() const { return AccesoOra; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	int32 RiparatiProva() const { return Riparati; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	void CompletaProva(int32 Quale) { if (Progresso.IsValidIndex(Quale) && Progresso[Quale] < 1.f) { Progresso[Quale] = 1.f; Finito(Quale); } }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	FVector VarcoProva() const { return PuntoVarco >= 0 ? Punti[PuntoVarco] : FVector::ZeroVector; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	FVector VarcoVersoProva() const { return VarcoAvanti; }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	FString ObiettivoProva() const { return Obiettivo + TEXT(" | ") + FString::Join(AiutiOra, TEXT(" / ")); }
	UFUNCTION(BlueprintCallable, Category = "Prova")
	bool ParlaProva() const { return StaRecitando(); }

protected:
	// Chi arriva dal buio di solito riapre gli occhi in fretta; da svenuto, piano.
	virtual bool ArrivaSvenuto() const { return false; }
	// Da dove si sbuca, rispetto a dove si comincia a camminare. Chi cade dall'alto lo dice qui.
	// La notte e gia sogno per conto suo.
	virtual bool SognaConVera() const { return true; }
	// Tiene acceso il sogno: quanto cambiano i colori, e se c'e la candelina accanto.
	void SognaSempre(float Quanto, bool bCandelina) { RestaSogno = 1.f; SognoMassimo = Quanto; bSenzaCandelina = !bCandelina; }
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

	// Un dialogo: ogni battuta aspetta che la precedente sia finita, piu la sua pausa in secondi.
	struct FBattuta { float Pausa; FString Testo; float Durata = 2.f; };
	void Recita(const TArray<FBattuta>& Battute);
	bool StaRecitando() const { return Copione.Num() > 0 || TempoTesto > 0.f; }
	// Un blocco che si tocca e non si vede: la forma vera e un pezzo modellato.
	AStaticMeshActor* Solido(const FVector& Centro, const FVector& Misure, float Yaw = 0.f, const TCHAR* Mesh = Forme::Cubo);
	// Chi cade torna su in volo, senza che il gioco si fermi.
	void Riporta(const FVector& Dove, const FVector& Via, const FVector& Osserva, float Durata = 1.8f, const TCHAR* Suono = TEXT("scatto"));
	// Un consiglio che resta in vista qualche secondo, quando non c'e altro da toccare.
	void Consiglia(const FString& Testo, float Secondi) { Consiglio = Testo; TempoConsiglio = Secondi; }
	// Con CTRL, C o la levetta destra premuta si cammina accucciati: piano e senza rumore. Da chiamare ogni fotogramma.
	void PassoPiano();
	// Il metallo si arroventa: da 0 (spento) a 1 (arancio). Vale per i pezzi con i materiali del motore.
	void Scalda(AStaticMeshActor* Chi, float Quanto);
	// Un faro che guarda un punto, per torce e lampade di chi sta fuori.
	class ASpotLight* Faro(const FVector& Da, const FVector& A, const FLinearColor& Colore, float Intensita, float Apertura, float Raggio, float Nebbia = 3.f);
	// Sparge un punto di luce senza ombre: costa poco, serve a riempire.
	APointLight* Chiarore(const FVector& Posizione, const FLinearColor& Colore, float Intensita, float Raggio);

	// L'aria del posto, che si muove da sola attorno a chi cammina: vapore dal pavimento, gocce dal soffitto, braci che salgono.
	enum class EAria : uint8 { Vapore, Gocce, Braci };
	void Aria(EAria Cosa, float Quanta = 1.f);
	void Nebbia(float Quanta); // moltiplica quella della mappa
	void TintaCielo(const FLinearColor& Colore); // il colore in fondo, dove finiscono le cose
	// Dietro ai luoghi aperti c'e la stanza vera, ingrandita: mai un colore piatto.
	void Fondale(const FVector& Origine, float Yaw, float Alzata, bool bAuto = true);

	// Un punto su cui tenere premuto E. Guasto: luce rossa che diventa verde, gesto con la chiave, scintille.
	int32 Punto(const FVector& Dove, const FVector& Uscita, float Durata, const FString& Invito, bool bGuasto);
	virtual bool Attivo(int32 Quale) const { return true; }
	virtual void Riparato(int32 Quale) {}
	// I guasti si stringono con la chiave; gli altri punti, se il capitolo non dice altro, si guardano soltanto.
	virtual EGesto GestoPer(int32 Quale) const { return Guasti[Quale] ? EGesto::Stringe : EGesto::Niente; }
	// Una cosa per volta: l'obiettivo di questo momento, con i suggerimenti separati da "|", dal piu leggero al piu preciso.
	void Adesso(const FString& Cosa, const FString& Come);
	// Il compito legato a un guasto: diventa l'obiettivo quando tocca a lui.
	void Compito(int32 Quale, const TCHAR* Cosa, const TCHAR* Come);
	// Il guasto acceso adesso. I successivi restano spenti finche non e riparato e chi parlava non ha finito.
	int32 Turno() const { return AccesoOra; }
	// I guasti si riparano nell'ordine in cui sono stati messi. Dove l'ordine e libero, il capitolo risponde falso.
	virtual bool InOrdine() const { return true; }
	bool TocaA(int32 Quale) const;
	// Un getto che sbarra la strada finche il guasto non e a posto e chi parla non ha finito: chi corre non si perde niente.
	// Centro e misure sono quelli dello sbarramento; Perche si legge avvicinandosi. bSubito: si apre appena riparato.
	void Sbarra(int32 Quale, const FVector& Centro, const FVector& Misure, const TCHAR* Perche, bool bSubito = false, bool bScintille = false);
	bool Libero(int32 Quale) const { return Progresso.IsValidIndex(Quale) && Progresso[Quale] >= 1.f; }
	void AggiornaRiparazioni(float Delta);
	void EffettiRiparazioni(float Delta, bool bVapore);
	void SuoniRiparazioni(float Delta);

	// L'uscita verso il prossimo luogo: ci si aggrappa al bordo con due mani e ci si infila. Avanti e verso dove si entra.
	void Varco(const FVector& Bordo, const FVector& Avanti, const TCHAR* Mappa, const TCHAR* Invito = TEXT("infilati"));
	// Lo schermo si fa nero, lo schizzo mostra la strada, poi comincia l'altra mappa.
	void VaiA(const FString& Mappa, float Durata = 1.f);
	bool InUscita() const { return !Prossima.IsEmpty(); }
	// Il gioco e finito: titolo, quale finale, e chi l'ha fatto.
	void Titoli(int32 Quale);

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
	void Finito(int32 Quale);
	void MettiRicordo();
	void AggiornaRicordo(float Delta);
	int32 PuntoRicordo = -1;
	bool bRicordoMesso = false;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Foglietto;
	UPROPERTY() TObjectPtr<APointLight> LuceRicordo;
	struct FGetto { int32 Quale; FVector Centro, Misure; FString Perche; bool bSubito, bScintille; float Attesa, Pausa; };
	TArray<FGetto> Getti;
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> MuriGetti;
	UPROPERTY()
	TArray<TObjectPtr<UAudioComponent>> SuoniGetti;
	UPROPERTY()
	TArray<TObjectPtr<APointLight>> LuciGetti;
	void AggiornaGetti(float Delta);
	struct FAria { EAria Cosa; float Quanta, Pausa; };
	TArray<FAria> Arie;
	void AggiornaAria(float Delta);
	// Il sogno: finche parla Vera, attorno a Elia restano sospese le gocce di quella sera e una candelina di compleanno.
	void AggiornaSogno(float Delta);
	UPROPERTY() TObjectPtr<AStaticMeshActor> Candelina;
	UPROPERTY() TObjectPtr<APointLight> LuceCandelina;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> GocceSogno;
	TArray<FVector> PostiGocce;
	float RestaSogno = 0.f, Sogno_ = 0.f, SognoMassimo = 1.f;
	bool bSenzaCandelina = false;
	UPROPERTY()
	TObjectPtr<APointLight> LuceVarco;
	float AttesaRichiamo = 0.f;
	void ApriParete(const FVector& Bordo, const FVector& Avanti);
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
	TArray<FBattuta> Copione;
	float Attesa = 0.f;
	FString Consiglio;
	float TempoConsiglio = 0.f;
	// Chi non va avanti da un po' riceve un aiuto piu preciso dell'obiettivo.
	void AggiornaAiuto(float Delta);
	void AggiornaTurno(float Delta);
	struct FCompito { FString Cosa, Come; };
	TMap<int32, FCompito> Compiti;
	TArray<FString> AiutiOra;
	FString AiutiPer;         // l'obiettivo a cui si riferiscono
	int32 Visti = 0;
	double UltimoAiuto = -1000.0;
	int32 AccesoOra = -1;
	float AttesaTurno = 0.f;
	float AttesaUscita = 0.f;
	int32 InCoda = 0;         // battute messe davanti alla fila perche qualcuno stava parlando
	FString ObiettivoPrima;
	int32 RiparatiPrima = 0;
	float TempoFermo_ = 0.f;
	float AttesaVapore = 0.f;
	float AttesaScintille = 0.f;
	float AttesaChiave = 0.f;
};
