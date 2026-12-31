#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EliaCharacter.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

// Cosa fanno le mani su un punto (Strumenti/crea_gesti.py). Niente: resta fermo a guardare.
enum class EGesto : uint8 { Niente, Stringe, Preme, Tocca, Aggrappa, Strappa, Spinge };

// Si gioca con gli occhi di Elia: corsa, doppio salto e scatto. Il corpo c'e: guardando in giu si vedono mani e piedi.
UCLASS()
class FUORIGIRI_API AEliaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEliaCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnJumped_Implementation() override;
	// Appena oltre il bordo vale ancora come salto da terra, e resta il doppio salto.
	virtual bool CanJumpWhileFalling() const override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

	bool StaRiparando() const { return bRipara; }

	// Si mette davanti al punto e ci lavora: con la chiave, con un dito, con due mani; nullo per smettere.
	// Fuori: da che parte guarda il pezzo. Se ci arriva di lato, fa un passo e gli si mette davanti; se e basso si china, se e alto si allunga.
	void LavoraSu(const FVector* Dado, EGesto Come = EGesto::Stringe, const FVector* Fuori = nullptr);
	// Aggrappato a qualcosa che si muove: le mani restano su quel punto e il corpo segue. Nullo: lascia la presa, con la spinta che aveva.
	void Appendi(const FVector* Presa, const FVector& Verso = FVector::ForwardVector);
	FVector GuardaLavoro = FVector::ZeroVector; // dove guarda mentre lavora, se non e il pezzo
	// Chi spinge qualcosa di grande che gira cammina con lei.
	void SpingeVerso(const FVector& Verso, const FVector& Guarda = FVector::ZeroVector) { if (bLavora) { GuardaLavoro = Guarda; VersoLavoro = Verso.GetSafeNormal2D(); const FVector Qui = GetActorLocation(); PostoPrima = FVector(Qui.X, Qui.Y, PostoPrima.Z); PostoTorna = PostoPrima; } }
	bool Appeso() const { return bAppeso; }
	// Durante una scena guidata le braccia si vedono solo se richieste: gesto, istante in secondi, quanto sono alzate (0 fuori vista).
	void ManiInScena(const TCHAR* Gesto, float Secondi, float Quanto);
	static UAnimSequenceBase* CaricaGesto(const TCHAR* Nome);

	// L'aria del condotto: InAria e la velocita a cui porta chi salta, ATerra quanto trascina chi sta in piedi.
	void SoffiaVento(const FVector& InAria, const FVector& ATerra) { VentoInAria = InAria; VentoATerra = ATerra; }

	// Quanto il pavimento tiene: 1 normale, vicino a zero sul ghiaccio.
	float Tenuta = 1.f;

	// Colpo che si sente negli occhi: la visuale trema e i colori si separano. Da 0 a 1.
	void Scossa(float Quanto) { Tremito = FMath::Max(Tremito, Quanto); }
	void Lampo(float Quanto) { Bagliore = FMath::Max(Bagliore, Quanto); }
	// Quando parla Vera il mondo prende i colori di quella notte. Da 0 a 1.
	void Sogna(float Quanto);
	// Un battito di palpebre: buio di colpo, poi si riaprono.
	void Batti() { Palpebre = 1.f; }
	// Riapre gli occhi da terra e si rialza.
	void Risveglia(bool bDaSvenuto = false);
	bool Svenuto() const { return bSvenuto && TempoRisveglio < DurataSvenuto; }
	// Lo schermo si avvita verso il centro. Da 0 a 1.
	// Gira gli occhi verso un punto, insieme al corpo.
	void Guarda(const FRotator& Verso);

	// La regia prende gli occhi di Elia: posto, sguardo, campo in gradi, distanza a fuoco in cm (zero: tutto nitido).
	void Regia(const FVector& Dove, const FRotator& Verso, float Gradi, float Fuoco = 0.f);
	void FineRegia();
	bool InRegia() const { return bRegia; }
	// L'aria che gli passa accanto, per la polvere: la corrente piu forte tra quella in volo e quella a terra.
	FVector Corrente() const { return VentoInAria.SizeSquared() > VentoATerra.SizeSquared() ? VentoInAria : VentoATerra; }
	FVector Occhi() const;

	// Una folata lo porta in volo fino ad Arrivo, passando vicino a Via: il gioco non si ferma e gli occhi restano aperti.
	void Trasporta(const FVector& Arrivo, const FVector& Via, float Durata, const FVector& Osserva);
	bool InTrasporto() const { return TempoVolo >= 0.f; }

	// Gli occhi mettono a fuoco a questa distanza in cm e il resto si sfoca. Va chiesto a ogni fotogramma; Forza cresce con la scala.
	void MettiAFuoco(float Distanza, float Forza = 1.f) { FuocoVoluto = Distanza; ForzaFuoco = Forza; }

	virtual void OnStartCrouch(float Alza, float AlzaScalato) override;
	virtual void OnEndCrouch(float Alza, float AlzaScalato) override;

	// Allarga il campo, per mostrare il soffitto che arriva.
	void VistaLarga(bool bLarga) { bVistaLarga = bLarga; }

private:
	void Avanti(float Valore);
	void Lato(float Valore);
	void GuardaPadX(float Valore);
	void GuardaPadY(float Valore);
	float Rinviene(float Prima);
	void Salta();
	void Scatta();
	void IniziaRiparazione();
	void FineRiparazione();
	void Torcia();
	void Passi();
	void Sguardo(float Delta);
	void Vola(float Delta);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpotLightComponent> LuceTorcia;

	// Sagoma semplice, usata solo se manca il manichino di Epic.
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Sagoma;

	// Il corpo che si gioca non ha testa, per non averla davanti agli occhi: l'ombra intera la fa questa copia.
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Ombra;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Visione;

	// La chiave in mano: si vede solo mentre ripara.
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Chiave;

	// Un secondo corpo che segue gli occhi nelle scene guidate, quando quello vero resta indietro.
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Comparsa;
	FName GestoComparsa;
	bool bComparsa = false;

	UPROPERTY()
	TMap<FName, TObjectPtr<UAnimSequenceBase>> Gesti;
	EGesto GestoOra = EGesto::Niente;
	FVector PostoPrima = FVector::ZeroVector; // da dove si e sporto: li torna, se intanto e finito dentro qualcosa
	FVector PostoTorna = FVector::ZeroVector;
	FVector ViaAppeso = FVector::ZeroVector;
	bool bAppeso = false;
	FVector VersoLavoro = FVector::ForwardVector;
	float AlzaLavoro = 0.f;
	bool bTorna = false;

	UPROPERTY()
	TObjectPtr<UAnimMontage> GestoInCorso;

	FVector VentoInAria = FVector::ZeroVector;
	FVector VentoATerra = FVector::ZeroVector;
	FVector DadoAttuale = FVector::ZeroVector;
	bool bLavora = false;
	bool bPiedeAlzato[2] = { false, false };
	int32 PassiFatti = 0;
	FVector DirezioneScatto = FVector::ZeroVector;
	float TempoScatto = 0.f;
	float PausaScatto = 0.f;
	float TempoInAria = 0.f;
	float SaltoInAttesa = 0.f;
	bool bScattoInAria = false;
	bool bVistaLarga = false;
	bool bRipara = false;
	bool bRegia = false;
	float TempoVolo = -1.f;
	float DurataVolo = 1.f;
	FVector VoloDa = FVector::ZeroVector;
	FVector VoloVia = FVector::ZeroVector;
	FVector VoloA = FVector::ZeroVector;
	FVector VoloOsserva = FVector::ZeroVector;
	float FuocoVoluto = 0.f;
	float ForzaFuoco = 1.f;
	float DistanzaFuoco = 60.f;
	float QuantoFuoco = 0.f;
	float Tremito = 0.f;
	float Bagliore = 0.f;
	float Palpebre = 0.f;
	float Vortice = 0.f;
	float ForzaVento = 0.f;
	float TempoRisveglio = 100.f;
	static constexpr float DurataSvenuto = 12.6f;
	bool bSvenuto = false;      // si riprende piano e si guarda intorno, prima di potersi muovere
	float YawRisveglio = 0.f;
	float Passeggio = 0.f;   // fase dell'ondeggiare del passo
	float Ampiezza = 0.f;
	float Molla = 0.f;       // abbassamento dopo un atterraggio, in cm
	float MollaRapida = 0.f; // quanto in fretta si muove la molla: al ritorno supera un poco il segno
	float Inclina = 0.f;
	float Fiato = 0.f;       // sale correndo e cala piano: il respiro muove lo sguardo
	float FaseFiato = 0.f;
	float Slancio = 0.f;     // la testa resta indietro quando si parte e va avanti quando ci si ferma
	float VelocitaPrima = 0.f;
	float YawPrima = 0.f;
	float Piega = 0.f;       // girandosi in fretta la testa si piega verso la curva
	float Campo = 95.f;
};
