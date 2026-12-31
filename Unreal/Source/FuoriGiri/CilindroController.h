#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CilindroController.generated.h"

enum class EMenu : uint8 { Inizio, Gioco, Pausa };
enum class EPagina : uint8 { Principale, Capitoli, Impostazioni, Suggerimenti };
enum class EAzione : uint8 { Gioca, Nuova, Capitoli, Impostazioni, Ricomincia, MenuIniziale, Esci, Indietro, Apri, Sottotitoli, Volume, Mouse, Schermo, Suggerimenti, Mostra };

// Una riga del menu. Il controller dice cosa c'e, CilindroHUD la disegna e segna dove si puo cliccare.
struct FVoceMenu
{
	FString Testo, Nota;
	EAzione Azione = EAzione::Indietro;
	int32 Numero = 0;       // quale capitolo
	float Valore = -1.f;    // da 0 a 1 per le barre; negativo: non e una barra
	FBox2D Dove = FBox2D(ForceInit);
	FBox2D Barra = FBox2D(ForceInit);
};

// Schermata iniziale, pausa, ricomincia ed esci. La grafica la disegna CilindroHUD.
UCLASS()
class FUORIGIRI_API ACilindroController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	virtual void SetupInputComponent() override;
	virtual void AddYawInput(float Val) override { Super::AddYawInput(Val * Sensibile); }
	virtual void AddPitchInput(float Val) override { Super::AddPitchInput(Val * Sensibile); }

	EMenu Menu = EMenu::Gioco;
	EPagina Pagina = EPagina::Principale;
	TArray<FVoceMenu> Voci;
	int32 Scelta = 0;          // la riga illuminata
	int32 Capitolo = 0;        // quello da cui si riparte
	float Volume = 1.f, Sensibile = 1.f;
	// Chiamata dall'HUD a ogni fotogramma, anche in pausa: il mouse illumina la riga e trascina le barre.
	void AggiornaMouse();
	// Da 0 a 1 mentre la scelta fatta porta via dal menu: il motore sale di giri, poi si apre il capitolo.
	float Partenza() const;
	FVector2D ClicDove = FVector2D::ZeroVector;
	float ClicQuando = 0.f;
	bool bContinua = false;    // si arriva dall'ultimo capitolo costruito
	bool bSottotitoli = false; // le battute si ascoltano; chi vuole leggerle le accende dal menu

private:
	void Vai(EMenu Nuovo);
	void Mostra(EPagina Nuova, int32 Riga = 0);
	void Componi();
	void Conferma();
	void Clic();
	void Indietro();
	void Su() { Scorri(-1, true); }
	void Giu() { Scorri(1, true); }
	void Sinistra() { Scorri(-1, false); }
	void Destra() { Scorri(1, false); }
	void Scorri(int32 Quanto, bool bVerticale);
	void Fai(const FVoceMenu& Voce);
	void Regola(EAzione Quale, float Valore);
	void Applica();
	void Salva();
	void ApriCapitolo(int32 Quale, const TCHAR* Opzioni = TEXT("subito"));
	void Esci();
	void Parti(int32 Quale, const TCHAR* Opzioni = TEXT("subito"));
	void Suona(float Tono) const;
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
	FVector2D MouseDa = FVector2D(-1.f, -1.f);
	bool bTrascina = false;
	float PartenzaDa = -1.f;
	bool bAperto = false;
	int32 PartenzaVerso = 0;
	FString PartenzaCome;
};
