#include "CilindroController.h"

#include "CapitoloGameMode.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameUserSettings.h"
#include "Gigante.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Schizzo.h"
#include "Suoni.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void ACilindroController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	GConfig->GetBool(TEXT("FuoriGiri"), TEXT("Sottotitoli"), bSottotitoli, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("FuoriGiri"), TEXT("Volume"), Volume, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("FuoriGiri"), TEXT("Mouse"), Sensibile, GGameUserSettingsIni);
	Applica();
#if UE_BUILD_SHIPPING
	// Lasciato aperto dietro altre finestre non deve impegnare la scheda video.
	if (IConsoleVariable* Riposo = IConsoleManager::Get().FindConsoleVariable(TEXT("t.IdleWhenNotForeground"))) { Riposo->Set(1); }
#endif
	const bool bSubito = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) || UGameplayStatics::HasOption(GetWorld()->GetAuthGameMode()->OptionsString, TEXT("subito"));
	bContinua = UGameplayStatics::HasOption(GetWorld()->GetAuthGameMode()->OptionsString, TEXT("continua"));
	Capitolo = Attuale();
	if (bSubito) { GConfig->SetInt(TEXT("FuoriGiri"), TEXT("Capitolo"), Capitolo, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	else
	{
		// Si riparte dal capitolo a cui si era arrivati.
		int32 Arrivato = 0;
		if (!bContinua && GConfig->GetInt(TEXT("FuoriGiri"), TEXT("Capitolo"), Arrivato, GGameUserSettingsIni)) { Capitolo = FMath::Clamp(Arrivato, 0, Schizzo::Costruiti - 1); }
		Menu = EMenu::Inizio;
		Mostra(EPagina::Principale);
		SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
		bShowMouseCursor = true;
		// Un attimo di gioco: Elia tocca terra e la visuale va al suo posto dietro la schermata.
		FTimerHandle Attesa;
		GetWorldTimerManager().SetTimer(Attesa, FTimerDelegate::CreateWeakLambda(this, [this]() { const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>(); if (Menu == EMenu::Inizio && !(Gioco && Gioco->HaVetrina())) { SetPause(true); } }), 1.2f, false);
	}
	FString File;
	if (FParse::Value(FCommandLine::Get(), TEXT("autoprova="), File)) { AvviaProva(File); }
}

void ACilindroController::EndPlay(const EEndPlayReason::Type Motivo)
{
	FTSTicker::GetCoreTicker().RemoveTicker(Orologio);
	Super::EndPlay(Motivo);
}

void ACilindroController::SetupInputComponent()
{
	Super::SetupInputComponent();
	auto Lega = [this](const FKey& Quale, void (ACilindroController::*Cosa)())
	{
		FInputKeyBinding& B = InputComponent->BindKey(Quale, IE_Pressed, this, Cosa);
		B.bExecuteWhenPaused = true;
		B.bConsumeInput = false; // lo stesso pulsante del controller serve anche a saltare
	};
	Lega(EKeys::LeftMouseButton, &ACilindroController::Clic);
	Lega(EKeys::Enter, &ACilindroController::Conferma);
	Lega(EKeys::Gamepad_FaceButton_Bottom, &ACilindroController::Conferma);
	Lega(EKeys::Escape, &ACilindroController::Indietro);
	Lega(EKeys::Gamepad_Special_Right, &ACilindroController::Indietro);
	Lega(EKeys::Up, &ACilindroController::Su);
	Lega(EKeys::Gamepad_DPad_Up, &ACilindroController::Su);
	Lega(EKeys::Down, &ACilindroController::Giu);
	Lega(EKeys::Gamepad_DPad_Down, &ACilindroController::Giu);
	Lega(EKeys::Left, &ACilindroController::Sinistra);
	Lega(EKeys::Gamepad_DPad_Left, &ACilindroController::Sinistra);
	Lega(EKeys::Right, &ACilindroController::Destra);
	Lega(EKeys::Gamepad_DPad_Right, &ACilindroController::Destra);
}

bool ACilindroController::SulTitolo() const
{
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	return Gioco && Gioco->bTitolo;
}

void ACilindroController::Vai(EMenu Nuovo)
{
	Menu = Nuovo;
	const bool bMenu = Nuovo != EMenu::Gioco;
	if (bMenu) { Mostra(EPagina::Principale); SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)); }
	else { SetInputMode(FInputModeGameOnly()); }
	bShowMouseCursor = bMenu;
	SetPause(bMenu);
}

void ACilindroController::Mostra(EPagina Nuova, int32 Riga)
{
	Pagina = Nuova;
	Scelta = Riga;
	Componi();
}

void ACilindroController::Componi()
{
	Voci.Reset();
	auto Voce = [this](EAzione Azione, const FString& Testo, const FString& Nota = FString(), int32 Numero = 0, float Valore = -1.f)
	{
		FVoceMenu V;
		V.Azione = Azione; V.Testo = Testo; V.Nota = Nota; V.Numero = Numero; V.Valore = Valore;
		Voci.Add(V);
	};
	const bool bInizio = Menu == EMenu::Inizio;
	if (Pagina == EPagina::Capitoli)
	{
		for (int32 k = 0; k < Schizzo::Costruiti; ++k) { Voce(EAzione::Apri, Schizzo::Luoghi[k].Nome, FString::Printf(TEXT("%02d"), k + 1), k); }
		Voce(EAzione::Indietro, TEXT("Indietro"));
	}
	else if (Pagina == EPagina::Suggerimenti)
	{
		const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
		const int32 Restano = Gioco ? Gioco->Aiuti().Num() - Gioco->AiutiVisti() : 0;
		const int32 Secondi = Gioco ? FMath::CeilToInt(Gioco->AttesaAiuto()) : 0;
		Voce(EAzione::Mostra, TEXT("Dammi un suggerimento"), Restano <= 0 ? FString(TEXT("non ce ne sono altri")) : Secondi > 0 ? FString::Printf(TEXT("tra %d secondi"), Secondi) : FString::Printf(TEXT("%d disponibili"), Restano));
		Voce(EAzione::Indietro, TEXT("Indietro"));
	}
	else if (Pagina == EPagina::Impostazioni)
	{
		const UGameUserSettings* U = GEngine->GetGameUserSettings();
		Voce(EAzione::Volume, TEXT("Volume"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(100.f * Volume)), 0, Volume);
		Voce(EAzione::Mouse, TEXT("Sensibilità del mouse"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(100.f * Sensibile)), 0, Sensibile / 2.f);
		Voce(EAzione::Sottotitoli, TEXT("Sottotitoli"), bSottotitoli ? TEXT("Sì") : TEXT("No"));
		Voce(EAzione::Schermo, TEXT("Schermo intero"), U && U->GetFullscreenMode() != EWindowMode::Windowed ? TEXT("Sì") : TEXT("No"));
		Voce(EAzione::Indietro, TEXT("Indietro"));
	}
	else if (bInizio)
	{
		if (Capitolo > 0) { Voce(EAzione::Gioca, TEXT("Continua"), FString::Printf(TEXT("%02d  %s"), Capitolo + 1, Schizzo::Luoghi[Capitolo].Nome)); }
		Voce(EAzione::Nuova, TEXT("Nuova partita"));
		Voce(EAzione::Capitoli, TEXT("Capitoli"));
		Voce(EAzione::Impostazioni, TEXT("Impostazioni"));
		Voce(EAzione::Esci, TEXT("Esci"));
	}
	else
	{
		Voce(EAzione::Gioca, TEXT("Riprendi"));
		Voce(EAzione::Suggerimenti, TEXT("Suggerimenti"));
		Voce(EAzione::Ricomincia, TEXT("Ricomincia il capitolo"), Schizzo::Luoghi[Attuale()].Nome);
		Voce(EAzione::Capitoli, TEXT("Capitoli"));
		Voce(EAzione::Impostazioni, TEXT("Impostazioni"));
		Voce(EAzione::MenuIniziale, TEXT("Menu iniziale"));
		Voce(EAzione::Esci, TEXT("Esci dal gioco"));
	}
	Scelta = FMath::Clamp(Scelta, 0, Voci.Num() - 1);
}

void ACilindroController::Suona(float Tono) const
{
	const USuoni* S = USuoni::Di(this);
	if (!S) { return; }
	if (Tono > 2.f) { S->Tocco(TEXT("tic"), 0.5f, 0.92f + 0.05f * Scelta); } // il mouse passa su una riga
	else { S->Tocco(TEXT("quarto"), 0.42f, Tono / 1.5f); }                       // si sceglie: la chiave a cricco
}

float ACilindroController::Partenza() const { return PartenzaDa < 0.f ? 0.f : FMath::Clamp((GetWorld()->GetRealTimeSeconds() - PartenzaDa) / 1.35f, 0.f, 1.f); }

void ACilindroController::Parti(int32 Quale, const TCHAR* Opzioni)
{
	if (PartenzaDa >= 0.f) { return; }
	PartenzaDa = GetWorld()->GetRealTimeSeconds();
	PartenzaVerso = Quale;
	PartenzaCome = Opzioni;
	if (const USuoni* S = USuoni::Di(this)) { S->Tocco(TEXT("giri"), 0.75f); }
}

void ACilindroController::ApriCapitolo(int32 Quale, const TCHAR* Opzioni)
{
	UGameplayStatics::OpenLevel(this, *FString::Printf(TEXT("/Game/Mappe/%s"), Schizzo::Luoghi[Quale].Mappa), true, Opzioni);
}

void ACilindroController::Fai(const FVoceMenu& Voce)
{
	if (PartenzaDa >= 0.f) { return; }
	Suona(1.5f);
	switch (Voce.Azione)
	{
	case EAzione::Gioca: if (Menu == EMenu::Inizio) { Parti(Capitolo); } else { Vai(EMenu::Gioco); } break;
	case EAzione::Nuova: Parti(0, TEXT("subito?ingresso")); break;
	case EAzione::Apri: Parti(Voce.Numero, Voce.Numero == 0 ? TEXT("subito?ingresso") : TEXT("subito")); break;
	case EAzione::Ricomincia: Parti(Attuale()); break;
	case EAzione::MenuIniziale: UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina")); break;
	case EAzione::Capitoli: Mostra(EPagina::Capitoli, Menu == EMenu::Pausa ? Attuale() : Capitolo); break;
	case EAzione::Impostazioni: Mostra(EPagina::Impostazioni); break;
	case EAzione::Suggerimenti: Mostra(EPagina::Suggerimenti); break;
	case EAzione::Mostra:
		if (ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>()) { if (Gioco->ChiediAiuto()) { Suona(1.1f); } }
		Componi();
		break;
	case EAzione::Indietro: Indietro(); break;
	case EAzione::Esci: Esci(); break;
	case EAzione::Sottotitoli: bSottotitoli = !bSottotitoli; Salva(); Componi(); break;
	case EAzione::Schermo:
		if (UGameUserSettings* U = GEngine->GetGameUserSettings())
		{
			U->SetFullscreenMode(U->GetFullscreenMode() == EWindowMode::Windowed ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
			U->ApplySettings(false);
		}
		Componi();
		break;
	default: break;
	}
}

void ACilindroController::Regola(EAzione Quale, float Valore)
{
	// A passi di cinque: si legge meglio e non trema sotto il mouse.
	if (Quale == EAzione::Volume) { Volume = FMath::Clamp(FMath::RoundToFloat(Valore * 20.f) / 20.f, 0.f, 1.f); }
	if (Quale == EAzione::Mouse) { Sensibile = FMath::Clamp(FMath::RoundToFloat(Valore * 40.f) / 20.f, 0.1f, 2.f); }
	Applica();
	Componi();
}

void ACilindroController::Applica() { FApp::SetVolumeMultiplier(Volume); }

void ACilindroController::Salva()
{
	GConfig->SetBool(TEXT("FuoriGiri"), TEXT("Sottotitoli"), bSottotitoli, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("FuoriGiri"), TEXT("Volume"), Volume, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("FuoriGiri"), TEXT("Mouse"), Sensibile, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void ACilindroController::AggiornaMouse()
{
	float X = 0.f, Y = 0.f;
	if (PartenzaDa >= 0.f)
	{
		if (Partenza() >= 1.f) { PartenzaDa = GetWorld()->GetRealTimeSeconds() - 1.35f; if (!bAperto) { bAperto = true; ApriCapitolo(PartenzaVerso, *PartenzaCome); } }
		return;
	}
	if (Menu != EMenu::Gioco && Pagina == EPagina::Suggerimenti) { Componi(); } // i secondi scorrono
	if (Menu == EMenu::Gioco || !GetMousePosition(X, Y)) { return; }
	const FVector2D Qui(X, Y);
	if (bTrascina && !IsInputKeyDown(EKeys::LeftMouseButton)) { bTrascina = false; Salva(); }
	if (bTrascina && Voci.IsValidIndex(Scelta) && Voci[Scelta].Barra.bIsValid)
	{
		const FBox2D& B = Voci[Scelta].Barra;
		Regola(Voci[Scelta].Azione, (X - B.Min.X) / FMath::Max(1.f, B.Max.X - B.Min.X));
		return;
	}
	// Solo se il mouse si muove: altrimenti toglierebbe la riga scelta con le frecce.
	if (Qui.Equals(MouseDa, 0.5f)) { return; }
	MouseDa = Qui;
	for (int32 k = 0; k < Voci.Num(); ++k) { if (Voci[k].Dove.bIsValid && Voci[k].Dove.IsInside(Qui) && k != Scelta) { Scelta = k; Suona(2.2f); break; } }
}

void ACilindroController::Clic()
{
	float X = 0.f, Y = 0.f;
	if (Menu == EMenu::Gioco || !GetMousePosition(X, Y)) { return; }
	for (int32 k = 0; k < Voci.Num(); ++k)
	{
		if (!Voci[k].Dove.bIsValid || !Voci[k].Dove.IsInside(FVector2D(X, Y))) { continue; }
		Scelta = k;
		ClicDove = FVector2D(X, Y);
		ClicQuando = GetWorld()->GetRealTimeSeconds();
		if (Voci[k].Valore >= 0.f) { bTrascina = Voci[k].Barra.bIsValid && X > Voci[k].Barra.Min.X - 12.f; }
		else { const FVoceMenu Voce = Voci[k]; Fai(Voce); }
		return;
	}
}

void ACilindroController::Conferma()
{
	if (Menu != EMenu::Gioco && Voci.IsValidIndex(Scelta)) { const FVoceMenu Voce = Voci[Scelta]; Fai(Voce); }
	else if (Menu == EMenu::Gioco && SulTitolo()) { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina")); }
}

void ACilindroController::Indietro()
{
	if (PartenzaDa >= 0.f) { return; }
	if (Menu != EMenu::Gioco && Pagina != EPagina::Principale) { Mostra(EPagina::Principale); }
	else if (Menu == EMenu::Pausa) { Vai(EMenu::Gioco); }
	else if (Menu == EMenu::Gioco && SulTitolo()) { Esci(); }
	else if (Menu == EMenu::Gioco) { Vai(EMenu::Pausa); }
	else { Scelta = Voci.Num() - 1; } // nel menu iniziale ESC indica "Esci", non chiude di colpo
}

void ACilindroController::Esci() { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }

int32 ACilindroController::Attuale() const
{
	return FMath::Max(0, Schizzo::Numero(UGameplayStatics::GetCurrentLevelName(this)));
}

void ACilindroController::Scorri(int32 Quanto, bool bVerticale)
{
	if (Menu == EMenu::Gioco || Voci.IsEmpty() || PartenzaDa >= 0.f) { return; }
	const FVoceMenu& V = Voci[Scelta];
	if (!bVerticale && V.Valore >= 0.f) { Regola(V.Azione, V.Valore + 0.05f * Quanto); Salva(); return; }
	if (!bVerticale && Pagina != EPagina::Capitoli) { return; }
	const int32 Passo = bVerticale && Pagina == EPagina::Capitoli ? 3 * Quanto : Quanto; // i capitoli stanno su tre colonne
	Scelta = Passo == Quanto ? (Scelta + Quanto + Voci.Num()) % Voci.Num() : FMath::Clamp(Scelta + Passo, 0, Voci.Num() - 1);
	Suona(2.2f);
}

namespace
{
	// Restano da una mappa all'altra: il controller rinasce in ogni capitolo.
	int32 Giro = INDEX_NONE;
	FString Rapporto;
}

void ACilindroController::AvviaProva(const FString& File)
{
	FileProva = File;
	Orologio = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACilindroController::Prova));
}

bool ACilindroController::Prova(float Delta)
{
	TempoProva += FMath::Min(Delta, 0.1f); // il caricamento non conta
	const ACharacter* Elia = GetCharacter();
	if (!Elia) { return true; }
	auto Apri = [this](int32 Quale) { UGameplayStatics::OpenLevel(this, *FString::Printf(TEXT("/Game/Mappe/%s"), Schizzo::Luoghi[Quale].Mappa), true, TEXT("subito")); };
	auto Foto = [this](const FString& Nome) { FScreenshotRequest::RequestScreenshot(FPaths::GetPath(FileProva) / Nome, true, false); };
	if (Giro == INDEX_NONE) // la schermata iniziale, che tiene fermo il gioco
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("menuprova"))) // fotografa le pagine del menu e chiude
		{
			// Quale pagina, quale riga: la ripresa ha il tempo di arrivare prima della foto.
			static int32 Foglio = 0;
			const EPagina Pagine[] = { EPagina::Principale, EPagina::Principale, EPagina::Principale, EPagina::Principale, EPagina::Capitoli, EPagina::Impostazioni, EPagina::Principale, EPagina::Suggerimenti };
			const int32 Righe[] = { 0, 1, 2, 3, 8, 1, 1, 0 };
			const float Da = 3.f + 3.2f * Foglio;
			if (TempoProva < Da) { return true; }
			if (!bFoto) { bFoto = true; if (Foglio == 6) { Menu = EMenu::Pausa; } Mostra(Pagine[Foglio], Righe[Foglio]); return true; }
			if (TempoProva < Da + 2.8f) { return true; }
			Foto(FString::Printf(TEXT("menu_%d.png"), Foglio)); bFoto = false;
			if (++Foglio < UE_ARRAY_COUNT(Righe)) { return true; }
			Giro = -2;
			ApriCapitolo(0, TEXT("subito?ingresso"));
			return false;
		}
		if (TempoProva > 4.f && !bFoto) { bFoto = true; Foto(TEXT("prova_menu.png")); }
		if (TempoProva < 5.f) { return true; }
		Rapporto += FString::Printf(TEXT("menu iniziale: %s") LINE_TERMINATOR, Menu == EMenu::Inizio && Voci.Num() > 0 ? TEXT("si") : TEXT("NO"));
		Giro = 0;
		Apri(Giro);
		return false;
	}
	if (Giro == -2) // la scena della porta, una foto ogni quattro decimi
	{
		static int32 Scatto = 0;
		if (TempoProva < 0.5f + 0.42f * Scatto) { return true; }
		if (Scatto > 23) { Esci(); return false; }
		Foto(FString::Printf(TEXT("porta_%02d.png"), Scatto++));
		return true;
	}
	if (TempoProva > 3.f) { Fotogrammi.Add(Delta); }
	if (TempoProva > 5.f && !bFoto) { bFoto = true; Foto(FString::Printf(TEXT("prova_%02d.png"), Giro + 1)); }
	if (TempoProva < 8.f) { return true; }

	int32 Pezzi = 0, Giganti = 0;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMesh* M = It->GetStaticMeshComponent()->GetStaticMesh();
		if (M && M->GetPathName().Contains(TEXT("/Motore/Sala/"))) { ++Pezzi; }
	}
	for (TActorIterator<AGigante> It(GetWorld()); It; ++It) { ++Giganti; }
	float Somma = 0.f;
	for (const float F : Fotogrammi) { Somma += F; }
	Fotogrammi.Sort();
	const USuoni* S = USuoni::Di(this);
	const USkeletalMesh* Corpo = Elia->GetMesh()->GetSkeletalMeshAsset();
	Rapporto += FString::Printf(TEXT("%2d %s: chiesto %s, pezzi %d, giganti %d, suoni %d, corpo %s, altezza %.0f, media %.0f fps, 1%% peggiore %.0f") LINE_TERMINATOR, Giro + 1, *UGameplayStatics::GetCurrentLevelName(this),
		Schizzo::Luoghi[Giro].Mappa, Pezzi, Giganti, S ? S->Quanti() : 0, Corpo && Elia->GetMesh()->GetAnimInstance() ? TEXT("si") : TEXT("MANCA"), Elia->GetActorLocation().Z, Fotogrammi.Num() / Somma, 1.f / Fotogrammi[FMath::FloorToInt32(Fotogrammi.Num() * 0.99f)]);
	if (++Giro < Schizzo::Costruiti) { Apri(Giro); return false; }
	Rapporto += TEXT("prova finita");
	FFileHelper::SaveStringToFile(Rapporto, *FileProva);
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	return false;
}
