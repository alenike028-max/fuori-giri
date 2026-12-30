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
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Suoni.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void ACilindroController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	GConfig->GetBool(TEXT("FuoriGiri"), TEXT("Sottotitoli"), bSottotitoli, GGameUserSettingsIni);
#if UE_BUILD_SHIPPING
	// Lasciato aperto dietro altre finestre non deve impegnare la scheda video.
	if (IConsoleVariable* Riposo = IConsoleManager::Get().FindConsoleVariable(TEXT("t.IdleWhenNotForeground"))) { Riposo->Set(1); }
#endif
	const bool bSubito = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) || UGameplayStatics::HasOption(GetWorld()->GetAuthGameMode()->OptionsString, TEXT("subito"));
	if (!bSubito)
	{
		Menu = EMenu::Inizio;
		// Un attimo di gioco: Elia tocca terra e la visuale va al suo posto dietro la schermata.
		FTimerHandle Attesa;
		GetWorldTimerManager().SetTimer(Attesa, FTimerDelegate::CreateWeakLambda(this, [this]() { if (Menu == EMenu::Inizio) { SetPause(true); } }), 1.2f, false);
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
	Lega(EKeys::Enter, &ACilindroController::Conferma);
	Lega(EKeys::Gamepad_FaceButton_Bottom, &ACilindroController::Conferma);
	Lega(EKeys::Escape, &ACilindroController::Indietro);
	Lega(EKeys::Gamepad_Special_Right, &ACilindroController::Indietro);
	Lega(EKeys::R, &ACilindroController::Ricomincia);
	Lega(EKeys::Q, &ACilindroController::Esci);
	Lega(EKeys::T, &ACilindroController::CambiaSottotitoli);
	Lega(EKeys::Gamepad_FaceButton_Top, &ACilindroController::CambiaSottotitoli);
	Lega(EKeys::Gamepad_Special_Left, &ACilindroController::Esci);
}

bool ACilindroController::SulTitolo() const
{
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	return Gioco && Gioco->bTitolo;
}

void ACilindroController::Vai(EMenu Nuovo)
{
	Menu = Nuovo;
	SetPause(Nuovo != EMenu::Gioco);
}

void ACilindroController::Conferma()
{
	if (Menu != EMenu::Gioco) { Vai(EMenu::Gioco); }
	else if (SulTitolo()) { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina")); }
}

void ACilindroController::Indietro()
{
	if (Menu == EMenu::Inizio || SulTitolo()) { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }
	else { Vai(Menu == EMenu::Pausa ? EMenu::Gioco : EMenu::Pausa); }
}

void ACilindroController::Ricomincia()
{
	if (Menu == EMenu::Pausa) { UGameplayStatics::OpenLevel(this, *UGameplayStatics::GetCurrentLevelName(this), true, TEXT("subito")); }
}

void ACilindroController::Esci()
{
	if (Menu == EMenu::Pausa) { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }
}

void ACilindroController::CambiaSottotitoli()
{
	if (Menu == EMenu::Gioco) { return; }
	bSottotitoli = !bSottotitoli;
	GConfig->SetBool(TEXT("FuoriGiri"), TEXT("Sottotitoli"), bSottotitoli, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void ACilindroController::Tasto(const FKey& Quale, bool bGiu)
{
	InputKey(FInputKeyEventArgs::CreateSimulated(Quale, bGiu ? IE_Pressed : IE_Released, bGiu ? 1.f : 0.f));
}

void ACilindroController::AvviaProva(const FString& File)
{
	FileProva = File;
	Orologio = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ACilindroController::Prova));
}

bool ACilindroController::Prova(float Delta)
{
	TempoProva += Delta;
	const ACharacter* Elia = GetCharacter();
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	if (!Elia || !Gioco) { return true; }
	const float Dal = Elia->GetActorLocation().Size2D();
	auto Riga = [this](const FString& Testo) { Rapporto += Testo + LINE_TERMINATOR; };
	auto Foto = [this](const TCHAR* Nome) { FScreenshotRequest::RequestScreenshot(FPaths::GetPath(FileProva) / Nome, true, false); };
	if (Tappa >= 2)
	{
		Fotogrammi.Add(Delta);
		if (Delta > 0.035f) { Riga(FString::Printf(TEXT("  scatto a %.2f s: %.0f ms"), TempoProva, Delta * 1000.f)); }
	}

	switch (Tappa)
	{
	case 0: // la schermata iniziale tiene fermo il gioco
		if (TempoProva < 4.f || (!IsPaused() && TempoProva < 10.f)) { return true; }
		TempoProva = 4.f; // il caricamento non conta
		{
			int32 Pezzi = 0;
			for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
			{
				const UStaticMesh* M = It->GetStaticMeshComponent()->GetStaticMesh();
				if (M && M->GetPathName().Contains(TEXT("/Motore/Sala/"))) { ++Pezzi; }
			}
			const USuoni* S = USuoni::Di(this);
			const USkeletalMesh* Corpo = Elia->GetMesh()->GetSkeletalMeshAsset();
			Riga(FString::Printf(TEXT("pezzi della sala: %d"), Pezzi));
			Riga(FString::Printf(TEXT("suoni: %d su 24"), S ? S->Quanti() : 0));
			Riga(FString::Printf(TEXT("corpo: %s, animato: %s"), Corpo ? *Corpo->GetName() : TEXT("MANCA"), Elia->GetMesh()->GetAnimInstance() ? TEXT("si") : TEXT("NO")));
			for (const TCHAR* Nome : { TEXT("/Game/Characters/Elia/AS_Elia_Ripara.AS_Elia_Ripara"), TEXT("/Game/Motore/Sala/MI_mondo.MI_mondo"), TEXT("/Game/Motore/Sala/MI_scintilla.MI_scintilla"), TEXT("/Game/Motore/Sala/MI_nuvola.MI_nuvola") })
			{
				Riga(FString::Printf(TEXT("%s: %s"), Nome, LoadObject<UObject>(nullptr, Nome, nullptr, LOAD_NoWarn | LOAD_Quiet) ? TEXT("c'e") : TEXT("MANCA")));
			}
			Riga(FString::Printf(TEXT("schermata iniziale in pausa: %s"), IsPaused() ? TEXT("si") : TEXT("NO")));
		}
		Foto(TEXT("prova_1_inizio.png"));
		++Tappa;
		break;
	case 1:
		if (TempoProva < 5.f) { return true; }
		Tasto(EKeys::Enter, true);
		Tasto(EKeys::Enter, false);
		++Tappa;
		break;
	case 2:
		if (TempoProva < 7.f) { return true; }
		Riga(FString::Printf(TEXT("invio fa partire il gioco: %s"), IsPaused() ? TEXT("NO") : TEXT("si")));
		SetControlRotation(FRotator(-12.f, 180.f, 0.f));
		Tasto(EKeys::W, true);
		++Tappa;
		break;
	case 3:
		if (Dal > 80.f && TempoProva < 14.f) { return true; }
		SetControlRotation(FRotator(-12.f, 90.f, 0.f));
		++Tappa;
		break;
	case 4:
		if (Dal < 1330.f && TempoProva < 18.f) { return true; }
		Tasto(EKeys::W, false);
		Riga(FString::Printf(TEXT("arrivo al primo guasto: %.0f cm dal centro"), Dal));
		Tasto(EKeys::E, true);
		++Tappa;
		break;
	case 5:
		if (Gioco->QuantiRiparati() < 1 && TempoProva < 26.f) { return true; }
		Tasto(EKeys::E, false);
		Riga(FString::Printf(TEXT("riparati: %d"), Gioco->QuantiRiparati()));
		Foto(TEXT("prova_2_riparato.png"));
		SetControlRotation(FRotator(-5.f, -90.f, 0.f));
		++Tappa;
		break;
	case 6:
		if (TempoProva < 33.f) { return true; }
		Foto(TEXT("prova_3_motore.png"));
		++Tappa;
		break;
	case 7:
		if (TempoProva < 42.f) { return true; }
		Tasto(EKeys::Escape, true);
		Tasto(EKeys::Escape, false);
		++Tappa;
		break;
	case 8:
		if (TempoProva < 43.f) { return true; }
		Riga(FString::Printf(TEXT("esc mette in pausa: %s"), IsPaused() ? TEXT("si") : TEXT("NO")));
		Foto(TEXT("prova_4_pausa.png"));
		{
			float Somma = 0.f;
			int32 Lenti = 0;
			for (const float F : Fotogrammi) { Somma += F; Lenti += F > 0.035f ? 1 : 0; }
			Fotogrammi.Sort();
			FVector2D Schermo(0.f, 0.f);
			GEngine->GameViewport->GetViewportSize(Schermo);
			Riga(FString::Printf(TEXT("schermo %.0f x %.0f, media %.0f fps, 1%% peggiore %.0f fps, scatti oltre 35 ms: %d in %.0f s"), Schermo.X, Schermo.Y,
				Fotogrammi.Num() / Somma, 1.f / Fotogrammi[FMath::FloorToInt32(Fotogrammi.Num() * 0.99f)], Lenti, Somma));
		}
		++Tappa;
		break;
	default:
		if (TempoProva < 45.f) { return true; }
		Riga(TEXT("prova finita"));
		FFileHelper::SaveStringToFile(Rapporto, *FileProva);
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		return false;
	}
	return true;
}
