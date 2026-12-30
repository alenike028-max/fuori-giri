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
	int32 Scelta = 0;          // il capitolo scelto nel menu
	bool bContinua = false;    // si arriva dall'ultimo capitolo costruito
	bool bSottotitoli = false; // le battute si ascoltano; chi vuole leggerle le accende dal menu

private:
	void Vai(EMenu Nuovo);
	void Conferma();
	void Indietro();
	void Ricomincia();
	void Esci();
	void CambiaSottotitoli();
	void Precedente() { Scorri(-1); }
	void Seguente() { Scorri(1); }
	void Scorri(int32 Quanto);
	int32 Attuale() const;
	bool SulTitolo() const;

	// Con -autoprova=file il gioco visita da solo tutti i capitoli, anche impacchettato, e scrive com'e andata.
	void AvviaProva(const FString& File);
	bool Prova(float Delta);

	FTSTicker::FDelegateHandle Orologio;
	FString FileProva;
	TArray<float> Fotogrammi;
	float TempoProva = 0.f;
	bool bFoto = false;
};
