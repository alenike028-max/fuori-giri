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
#include "Gigante.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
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
#if UE_BUILD_SHIPPING
	// Lasciato aperto dietro altre finestre non deve impegnare la scheda video.
	if (IConsoleVariable* Riposo = IConsoleManager::Get().FindConsoleVariable(TEXT("t.IdleWhenNotForeground"))) { Riposo->Set(1); }
#endif
	const bool bSubito = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) || UGameplayStatics::HasOption(GetWorld()->GetAuthGameMode()->OptionsString, TEXT("subito"));
	bContinua = UGameplayStatics::HasOption(GetWorld()->GetAuthGameMode()->OptionsString, TEXT("continua"));
	Scelta = Attuale();
	if (bSubito) { GConfig->SetInt(TEXT("FuoriGiri"), TEXT("Capitolo"), Scelta, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	else
	{
		// Si riparte dal capitolo a cui si era arrivati.
		int32 Ultimo = 0;
		if (!bContinua && GConfig->GetInt(TEXT("FuoriGiri"), TEXT("Capitolo"), Ultimo, GGameUserSettingsIni)) { Scelta = FMath::Clamp(Ultimo, 0, Schizzo::Costruiti - 1); }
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
	Lega(EKeys::Left, &ACilindroController::Precedente);
	Lega(EKeys::Gamepad_DPad_Left, &ACilindroController::Precedente);
	Lega(EKeys::Right, &ACilindroController::Seguente);
	Lega(EKeys::Gamepad_DPad_Right, &ACilindroController::Seguente);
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
	if (Menu != EMenu::Gioco && Scelta != Attuale()) { UGameplayStatics::OpenLevel(this, *FString::Printf(TEXT("/Game/Mappe/%s"), Schizzo::Luoghi[Scelta].Mappa), true, TEXT("subito")); }
	else if (Menu != EMenu::Gioco) { Vai(EMenu::Gioco); }
	else if (SulTitolo()) { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina")); }
}

void ACilindroController::Indietro()
{
	if (Menu == EMenu::Inizio || SulTitolo()) { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }
	else { Scelta = Attuale(); Vai(Menu == EMenu::Pausa ? EMenu::Gioco : EMenu::Pausa); }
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

int32 ACilindroController::Attuale() const
{
	return FMath::Max(0, Schizzo::Numero(UGameplayStatics::GetCurrentLevelName(this)));
}

void ACilindroController::Scorri(int32 Quanto)
{
	if (Menu != EMenu::Gioco) { Scelta = (Scelta + Quanto + Schizzo::Costruiti) % Schizzo::Costruiti; }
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
		if (TempoProva > 4.f && !bFoto) { bFoto = true; Foto(TEXT("prova_menu.png")); }
		if (TempoProva < 5.f) { return true; }
		Rapporto += FString::Printf(TEXT("menu in pausa: %s") LINE_TERMINATOR, IsPaused() ? TEXT("si") : TEXT("NO"));
		Giro = 0;
		Apri(Giro);
		return false;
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
