#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CilindroController.generated.h"

enum class EMenu : uint8 { Inizio, Gioco, Pausa };

// Schermata iniziale, pausa, ricomincia ed esci. La grafica la disegna CilindroHUD.
UCLASS()
class FUORIGIRI_API ACilindroController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	virtual void SetupInputComponent() override;

	EMenu Menu = EMenu::Gioco;
	bool bSottotitoli = false; // le battute si ascoltano; chi vuole leggerle le accende dal menu

private:
	void Vai(EMenu Nuovo);
	void Conferma();
	void Indietro();
	void Ricomincia();
	void Esci();
	void CambiaSottotitoli();
	bool SulTitolo() const;

	// Con -autoprova=file il gioco si prova da solo, anche impacchettato, e scrive com'e andata.
	void AvviaProva(const FString& File);
	bool Prova(float Delta);
	void Tasto(const FKey& Quale, bool bGiu);

	FTSTicker::FDelegateHandle Orologio;
	FString FileProva;
	FString Rapporto;
	TArray<float> Fotogrammi;
	float TempoProva = 0.f;
	int32 Tappa = 0;
};
