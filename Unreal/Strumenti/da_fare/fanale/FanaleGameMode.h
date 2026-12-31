#pragma once

#include "CapitoloGameMode.h"
#include "CoreMinimal.h"
#include "FanaleGameMode.generated.h"

class AGigante;
class ASpotLight;

// Il fanale. Davanti alla lampada l'ombra di Elia finisce enorme sulla nebbia: per una volta il gigante e lui.
// Una lampada che trema, una falena nella ragnatela, il fascio troppo basso. Poi Elia si mette davanti alla luce,
// Sara vede un uomo sulla strada e Bruno frena: al bivio, dove qualcuno lascia dei fiori.
UCLASS()
class FUORIGIRI_API AFanaleGameMode : public ACapitoloGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Riparato(int32 Quale) override;
	virtual EGesto GestoPer(int32 Quale) const override { return Quale == 0 ? EGesto::Stringe : Quale == 1 ? EGesto::Strappa : EGesto::Spinge; }

private:
	enum class EPasso : uint8 { Ripara, Mostrati, Frenata, Fiori, Bussa, Uscita };

	void Costruisci();
	void CostruisciStrada();
	void AggiornaLuce(float Delta);
	void AggiornaFalena(float Delta);
	void AggiornaElia(float Delta);
	void AggiornaOmbra(AStaticMeshActor* Quale, const FVector& Piedi, bool bSiVede) const;
	void AggiornaStrada(float Delta);
	void AggiornaStoria(float Delta);
	void AggiornaBruno(float Delta);
	void ApriUscita();

	UPROPERTY() TObjectPtr<AStaticMeshActor> Lampada;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Ragnatela;
	UPROPERTY() TObjectPtr<AStaticMeshActor> MuroTela; // la tela arriva da parete a parete: non ci si gira intorno
	UPROPERTY() TObjectPtr<AStaticMeshActor> Registro;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Corpo;    // la falena
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Ali;
	UPROPERTY() TObjectPtr<AStaticMeshActor> OmbraElia;
	UPROPERTY() TObjectPtr<AStaticMeshActor> OmbraFalena;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Strisce;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Paracarri;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Cartello;
	UPROPERTY() TObjectPtr<ASpotLight> Fascio;         // dentro: dalla lampada alla lente
	UPROPERTY() TObjectPtr<ASpotLight> Basso;          // fuori: dove arriva finche e storto
	UPROPERTY() TObjectPtr<ASpotLight> Alto;           // fuori: sulla nebbia
	UPROPERTY() TObjectPtr<ASpotLight> SuiFiori;
	UPROPERTY() TObjectPtr<ASpotLight> SulViso;
	UPROPERTY() TObjectPtr<APointLight> Bagliore_;
	UPROPERTY() TObjectPtr<AGigante> Bruno;

	EPasso Passo = EPasso::Ripara;
	FVector Sicuro = FVector(150.f, -800.f, 300.f);
	float Tempo = 0.f;
	float Luce_ = 0.4f;      // quanto e accesa la lampada, da 0 a 1
	float Alzata = 0.f;      // 0 il fascio cade sull'asfalto, 1 arriva sulla nebbia
	float Calore = 0.f;
	float Visto = 0.f;       // quanto manca perche Sara si accorga dell'ombra
	float Corsa = 0.f;       // strada passata, in centimetri di gioco
	float TempoFalena = 0.f; // da quando e libera
	float TempoFrena = -1.f;
	float TempoBruno = -1.f;
	float TempoColpi = -1.f;
	float Va = 0.f;          // quanto Bruno si e gia allontanato
	int32 Bruciature = 0;
	bool bChiama = false;
	bool bSaluta = false;
};
