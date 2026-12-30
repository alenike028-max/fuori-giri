#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "LogicaVento.h"
#include "AspirazioneGameMode.generated.h"

class AGigante;

// Il condotto che respira: filtro, strappo, volo e farfalla. Si avanza lungo X, verso il cilindro.
UCLASS()
class FUORIGIRI_API AAspirazioneGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

protected:
	virtual bool Attivo(int32 Quale) const override;
	virtual void Riparato(int32 Quale) override;
	virtual bool ArrivaSvenuto() const override { return true; }

private:
	enum class ETratto { Filtro, Strappo, Volo, Farfalla };

	void Blocco(float DaX, float AX, float DaY, float AY, float DaZ, float AZ, const FLinearColor& Colore);
	void Costruisci();
	ETratto Dove(float X) const;
	bool Aperto() const { return Riparati < 3; } // lo strappo
	void AggiornaVento(float Delta);
	void AggiornaFarfalla(float Delta);
	void AggiornaVentola(float Delta);
	void Racconta(float X);
	void AggiornaBruno(float Delta);
	bool AlRiparo(const FVector& Qui) const;
	// Niente ripartenze: la folata riporta Elia all'ultimo punto sicuro, in volo e a occhi aperti.
	void Rilancia(const FString& Testo, const FVector& Via, float Durata, const FVector& Osserva);
	void Vesti();
	void Fila(const TCHAR* Nome, float Da, float A, float Passo, float Yaw, float Y = 0.f, float Z = 0.f);

	Vento::Respiro Respiro;
	ETratto Tratto = ETratto::Filtro;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Farfalla;
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> Toppa; // chiude lo strappo quando le tre fascette sono strette
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Pale;
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> VesteToppa;
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> VesteFarfalla;
	bool bVestito = false;       // ci sono i pezzi modellati: i blocchi restano solo per i piedi
	bool bVistaValvola = false;
	float TempoFondo = 0.f;
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Scie; // fili d'aria avvitati lungo il condotto
	float CorsaScie = 0.f;
	UPROPERTY()
	TObjectPtr<APointLight> LuceVentola;
	float GiroVentola = 0.f;     // gradi
	float VelocitaVentola = 20.f; // gradi al secondo
	bool bDesto = false;
	bool bAccesa = false;        // parte quando Elia si incammina
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoAria;
	UPROPERTY()
	TObjectPtr<UAudioComponent> SuonoFondo;

	UPROPERTY()
	TObjectPtr<AGigante> Bruno;
	UPROPERTY()
	TObjectPtr<APointLight> LuceBruno;
	float Presenza = 0.f;   // 0: lontana, 1: con il viso allo strappo
	float Steso = 0.f;
	float Pugno = 0.f;
	float VisoX = 0.f;
	FVector Presa = FVector::ZeroVector;
	int32 Tentativi = 0;    // ondate in cui la mano e gia entrata: la prima volta fa solo paura
	bool bToccato = false;  // in questa ondata la mano e gia arrivata
	int32 FraseBruno = 0;

	int32 Ripresa = 0;    // ultimo riparo raggiunto
	int32 Perno = -1;
	int32 Frase = 0;
	float TempoPerno = -1.f; // da quando il perno tiene aperta la farfalla; negativo: non la tiene
	float AttesaPolvere = 0.f;
	float VolumeAria = 0.f;
};
