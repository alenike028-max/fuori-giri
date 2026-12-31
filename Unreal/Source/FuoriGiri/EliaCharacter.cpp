#include "EliaCharacter.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "LogicaVento.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Suoni.h"

namespace
{
	constexpr float Tolleranza = 0.15f; // secondi concessi prima e dopo il momento giusto del salto
	constexpr float DurataScatto = 0.18f;
	constexpr float VelocitaScatto = 1500.f;
	constexpr float AttesaScatto = 0.5f;
	constexpr float Frenata = 3000.f;
	constexpr float AttritoFrenata = 2.f;
	constexpr float AltezzaOcchi = 72.f; // dal centro del corpo
	constexpr float AvantiOcchi = 14.f;  // davanti al collo
	constexpr float CampoNormale = 95.f;
	constexpr float MossoNormale = 0.5f;
	constexpr float GradiPad = 60.f;

	constexpr float LungaChiave = 26.7f; // dal pugno al centro del dado: Strumenti/crea_sala.py
	// Per ogni gesto: il file, quanto sta lontano il punto dal corpo, a che altezza da terra lavorano le mani, se si ripete. Come in Strumenti/crea_gesti.py.
	struct FGesto { const TCHAR* Nome; float Distanza, Alto; bool bCiclo; };
	const FGesto TuttiGesti[] = { { TEXT(""), 60.f, 120.f, false }, { TEXT("Ripara"), 47.f, 120.f, true }, { TEXT("Preme"), 50.f, 138.f, false }, { TEXT("Tocca"), 56.f, 118.f, false }, { TEXT("Aggrappa"), 45.f, 107.f, false }, { TEXT("Strappa"), 50.f, 122.f, true }, { TEXT("Spinge"), 56.f, 128.f, false } };
}

AEliaCharacter::AEliaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);
	bUseControllerRotationYaw = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(AvantiOcchi, 0.f, AltezzaOcchi));
	Camera->SetFieldOfView(CampoNormale);
	// Come una ripresa vera: chi si muove in fretta lascia la scia, le luci forti non bruciano e i bordi dell'obiettivo separano appena i colori.
	FPostProcessSettings& Obiettivo = Camera->PostProcessSettings;
	Obiettivo.bOverride_MotionBlurAmount = Obiettivo.bOverride_MotionBlurMax = Obiettivo.bOverride_MotionBlurTargetFPS = true;
	Obiettivo.MotionBlurAmount = MossoNormale;
	Obiettivo.MotionBlurMax = 4.f;
	Obiettivo.MotionBlurTargetFPS = 30;
	Obiettivo.bOverride_LocalExposureHighlightContrastScale = Obiettivo.bOverride_LocalExposureShadowContrastScale = true;
	Obiettivo.LocalExposureHighlightContrastScale = 0.75f;
	Obiettivo.LocalExposureShadowContrastScale = 0.88f;
	Obiettivo.bOverride_SceneFringeIntensity = true;
	Obiettivo.SceneFringeIntensity = 0.25f;

	LuceTorcia = CreateDefaultSubobject<USpotLightComponent>(TEXT("Torcia"));
	LuceTorcia->SetupAttachment(GetCapsuleComponent());
	LuceTorcia->SetRelativeLocation(FVector(34.f, -24.f, 52.f)); // sulla spalla: di taglio si leggono i rilievi
	LuceTorcia->SetSourceRadius(3.f);
	LuceTorcia->SetSpecularScale(0.45f);
	// Illumina senza accecare, anche a pochi passi da una parete.
	LuceTorcia->SetIntensityUnits(ELightUnits::Candelas);
	LuceTorcia->SetIntensity(6.f);
	LuceTorcia->SetInnerConeAngle(6.f);
	LuceTorcia->SetVolumetricScatteringIntensity(0.1f);
	LuceTorcia->SetAttenuationRadius(3000.f);
	LuceTorcia->SetOuterConeAngle(28.f);
	LuceTorcia->SetVisibility(false);

	Sagoma = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sagoma"));
	Sagoma->SetupAttachment(GetCapsuleComponent());
	Sagoma->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));
	Sagoma->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Chiave = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chiave"));
	Chiave->SetupAttachment(GetMesh());
	Chiave->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Chiave->SetVisibility(false);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));

	GetMesh()->SetCastShadow(false);
	Ombra = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Ombra"));
	Ombra->SetupAttachment(GetMesh());
	Ombra->SetHiddenInGame(true);
	Ombra->bCastHiddenShadow = true;
	Ombra->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Comparsa = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Comparsa"));
	Comparsa->SetupAttachment(GetCapsuleComponent());
	Comparsa->SetUsingAbsoluteLocation(true);
	Comparsa->SetUsingAbsoluteRotation(true);
	Comparsa->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comparsa->SetCastShadow(false);
	Comparsa->SetVisibility(false);

	JumpMaxCount = 2;
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->MaxWalkSpeed = 650.f;
	Mov->MaxAcceleration = 3500.f;
	Mov->BrakingDecelerationWalking = Frenata;
	Mov->BrakingFrictionFactor = AttritoFrenata;
	Mov->GravityScale = 1.6f;
	Mov->JumpZVelocity = 630.f; // due salti: circa 2,5 metri
	Mov->AirControl = 0.7f;
	Mov->GetNavAgentPropertiesRef().bCanCrouch = true;
	Mov->SetCrouchedHalfHeight(55.f); // tra pistone e soffitto restano 150 cm
	Mov->MaxWalkSpeedCrouched = 260.f;
}

void AEliaCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Motore/Sala/MI_visione.MI_visione"), nullptr, LOAD_NoWarn | LOAD_Quiet)) { Visione = UMaterialInstanceDynamic::Create(M, this); }
	// Elia lo crea Strumenti/crea_elia.py; se manca si usa il manichino di Epic, e senza neanche quello una sagoma.
	USkeletalMesh* Corpo = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Elia/SKM_Elia.SKM_Elia"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Corpo) { Corpo = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"), nullptr, LOAD_NoWarn | LOAD_Quiet); }
	if (!Corpo)
	{
		Sagoma->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		return;
	}
	GetMesh()->SetSkeletalMesh(Corpo);
	Ombra->SetSkeletalMesh(Corpo);
	Ombra->SetLeaderPoseComponent(GetMesh());
	GetMesh()->HideBoneByName(TEXT("neck_01"), PBO_None);
	GetMesh()->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
	Comparsa->SetSkeletalMesh(Corpo);
	Comparsa->HideBoneByName(TEXT("neck_01"), PBO_None);
	for (const TCHAR* Nome : { TEXT("Ripara"), TEXT("Preme"), TEXT("Tocca"), TEXT("Aggrappa"), TEXT("Strappa"), TEXT("Spinge"), TEXT("Solleva") }) { if (UAnimSequenceBase* G = CaricaGesto(Nome)) { Gesti.Add(Nome, G); } }
	Chiave->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Motore/Sala/sala_chiave.sala_chiave"), nullptr, LOAD_NoWarn | LOAD_Quiet));
}

void AEliaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (LuceTorcia->IsVisible())
	{
		// Da vicino il fascio si allarga e si abbassa, come fa l'occhio che si abitua: altrimenti il metallo diventa una macchia bianca.
		FHitResult Davanti;
		const FVector Da = Occhi(), Verso = GetControlRotation().Vector();
		const float Quanto = GetWorld()->LineTraceSingleByChannel(Davanti, Da, Da + Verso * 420.f, ECC_Visibility, FCollisionQueryParams(NAME_None, false, this)) ? FMath::Max(45.f, Davanti.Distance) : bLavora ? 60.f : 420.f;
		const float Vicino = FMath::Clamp(Quanto / 360.f, 0.12f, 1.f);
		LuceTorcia->SetIntensity(FMath::FInterpTo(LuceTorcia->Intensity, 6.f * Vicino * Vicino, DeltaSeconds, 6.f));
		LuceTorcia->SetInnerConeAngle(FMath::Lerp(20.f, 6.f, Vicino));
		LuceTorcia->SetOuterConeAngle(FMath::Lerp(44.f, 28.f, Vicino));
	}
	Passi();
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	if (InTrasporto()) { Vola(DeltaSeconds); Sguardo(DeltaSeconds); return; }

	TempoInAria = Mov->IsFalling() ? TempoInAria + DeltaSeconds : 0.f;
	PausaScatto -= DeltaSeconds;
	SaltoInAttesa -= DeltaSeconds;
	if (SaltoInAttesa > 0.f && Mov->IsMovingOnGround()) { Salta(); }

	if (TempoScatto > 0.f)
	{
		TempoScatto -= DeltaSeconds;
		// Durante lo scatto niente attrito: stessa distanza a terra e in aria.
		Mov->BrakingDecelerationWalking = TempoScatto > 0.f ? 0.f : Frenata * Tenuta;
		Mov->BrakingFrictionFactor = TempoScatto > 0.f ? 0.f : AttritoFrenata;
		// Finito lo scatto si torna alla velocita di corsa, senza scivolare.
		// In aria il vento piu veloce dello scatto continua a portarlo.
		const float Portato = Mov->IsFalling() ? static_cast<float>(VentoInAria | DirezioneScatto) : 0.f;
		Mov->Velocity = DirezioneScatto * FMath::Max(Portato, TempoScatto > 0.f ? VelocitaScatto : Mov->MaxWalkSpeed);
	}

	if (Mov->IsFalling() && !VentoInAria.IsNearlyZero())
	{
		// Il vento porta con se chi e in volo, anche subito dopo uno scatto.
		const FVector Verso = VentoInAria.GetSafeNormal();
		const float Manca = VentoInAria.Size() - (Mov->Velocity | Verso);
		if (Manca > 0.f) { Mov->Velocity += Verso * FMath::Min(Manca, Vento::SpintaInAria * DeltaSeconds); }
	}
	else if (Mov->IsMovingOnGround() && !VentoATerra.IsNearlyZero()) 
	{
		// Come un passo, non come uno spostamento secco: altrimenti chi sta incollato a una parete non viene trascinato.
		FHitResult Urto;
		Mov->SafeMoveUpdatedComponent(VentoATerra * DeltaSeconds, GetActorQuat(), true, Urto);
	}

	if (bLavora)
	{
		// Un passo fino al dado, poi fermo.
		// Se davanti c'e un ostacolo, come il muso dell'auto, ci si sporge sopra: il busto passa, non si resta con le mani a mezz'aria.
		FVector Posto = DadoAttuale - VersoLavoro * TuttiGesti[static_cast<int32>(GestoOra)].Distanza;
		if ((Posto - PostoPrima).Size2D() > 240.f) { Posto = PostoPrima + (Posto - PostoPrima).GetSafeNormal2D() * 240.f; }
		Posto.Z = PostoPrima.Z + AlzaLavoro;
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Posto, DeltaSeconds, 7.f), false);
		// Gli occhi vanno sul dado da soli, un po' sopra per vedere anche le mani.
		if (Controller) { Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), ((GuardaLavoro.IsZero() ? DadoAttuale + FVector(0.f, 0.f, 6.f) : GuardaLavoro) - Occhi()).Rotation(), DeltaSeconds, 7.f)); }
		// Il manico passa al centro del pugno: la media delle dita che lo avvolgono, come in crea_gesti.py.
		FVector Pugno = FVector::ZeroVector;
		for (const TCHAR* Dito : { TEXT("middle"), TEXT("ring") })
		{
			const FVector Due = GetMesh()->GetBoneLocation(*FString::Printf(TEXT("%s_02_r"), Dito)), Tre = GetMesh()->GetBoneLocation(*FString::Printf(TEXT("%s_03_r"), Dito));
			Pugno += (GetMesh()->GetBoneLocation(*FString::Printf(TEXT("%s_01_r"), Dito)) + Due + Tre * 2.f + (Tre - Due) * 0.8f) / 8.f;
		}
		const FVector Manico = (DadoAttuale - Pugno).GetSafeNormal();
		Chiave->SetWorldLocationAndRotation(DadoAttuale - Manico * LungaChiave, FRotationMatrix::MakeFromZY(Manico, GetActorForwardVector()).Rotator());
	}
	else if (bTorna)
	{
		SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), PostoTorna, DeltaSeconds, 320.f), false);
		bTorna = FVector::Dist(GetActorLocation(), PostoTorna) > 1.f;
		if (!bTorna) { Mov->SetMovementMode(MOVE_Walking); }
	}

	Sguardo(DeltaSeconds);
	LuceTorcia->SetWorldRotation(GetControlRotation());
}

void AEliaCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	// Si vede da vicino: le mani a pochi centimetri, e un motore a misura di un Elia alto un dito.
	OutResult.PerspectiveNearClipPlane = bRegia ? 0.15f : 3.f;
}

FVector AEliaCharacter::Occhi() const { return GetActorLocation() + GetActorForwardVector() * AvantiOcchi + FVector(0.f, 0.f, AltezzaOcchi); }

void AEliaCharacter::OnStartCrouch(float Alza, float AlzaScalato)
{
	Super::OnStartCrouch(Alza, AlzaScalato);
	Molla = -Alza; // gli occhi scendono piano, non di colpo
}

void AEliaCharacter::OnEndCrouch(float Alza, float AlzaScalato)
{
	Super::OnEndCrouch(Alza, AlzaScalato);
	Molla = Alza;
}

void AEliaCharacter::Trasporta(const FVector& Arrivo, const FVector& Via, float Durata, const FVector& Osserva)
{
	if (InTrasporto()) { return; }
	LavoraSu(nullptr);
	bTorna = false;
	bRipara = false;
	TempoScatto = 0.f;
	TempoVolo = 0.f;
	DurataVolo = Durata;
	VoloDa = GetActorLocation();
	VoloVia = Via;
	VoloA = Arrivo;
	VoloOsserva = Osserva;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}

void AEliaCharacter::Vola(float Delta)
{
	TempoVolo += Delta;
	const float T = FMath::Clamp(TempoVolo / DurataVolo, 0.f, 1.f);
	const float K = FMath::InterpEaseInOut(0.f, 1.f, T, 1.5f);
	SetActorLocation(FMath::Square(1.f - K) * VoloDa + 2.f * K * (1.f - K) * VoloVia + K * K * VoloA);
	// Prima lo sguardo va a chi o a cosa lo ha preso, poi di nuovo alla strada.
	if (Controller)
	{
		const FRotator Mira = T < 0.55f ? (VoloOsserva - Occhi()).Rotation() : FRotator::ZeroRotator;
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Mira, Delta, 3.2f));
	}
	if (T < 1.f) { return; }
	TempoVolo = -1.f;
	bScattoInAria = false;
	TempoInAria = 0.4f;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	GetCharacterMovement()->Velocity = FVector(120.f, 0.f, -150.f);
}

void AEliaCharacter::Risveglia(bool bDaSvenuto)
{
	TempoRisveglio = 0.f;
	Palpebre = 1.f;
	bSvenuto = bDaSvenuto;
	YawRisveglio = GetControlRotation().Yaw;
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (PC && bSvenuto) { PC->SetIgnoreMoveInput(true); PC->SetIgnoreLookInput(true); }
}

// Buio, uno spiraglio sfocato, di nuovo buio. Poi ci si tira su, si guarda di qua, di la e alle spalle.
float AEliaCharacter::Rinviene(float Prima)
{
	struct FChiave { float Quando, Valore; };
	auto Segui = [](TConstArrayView<FChiave> Chiavi, float T)
	{
		for (int32 i = 1; i < Chiavi.Num(); ++i)
		{
			if (T < Chiavi[i].Quando) { return FMath::Lerp(Chiavi[i - 1].Valore, Chiavi[i].Valore, FMath::SmoothStep(Chiavi[i - 1].Quando, Chiavi[i].Quando, T)); }
		}
		return Chiavi.Last().Valore;
	};
	static const FChiave Occhi_[] = { { 0.f, 1.f }, { 1.6f, 1.f }, { 2.5f, 0.6f }, { 3.2f, 1.f }, { 3.9f, 1.f }, { 5.f, 0.35f }, { 5.5f, 0.95f }, { 6.6f, 0.f }, { 8.9f, 0.f }, { 9.05f, 1.f }, { 9.25f, 0.f } };
	static const FChiave Giro[] = { { 0.f, 0.f }, { 6.8f, 0.f }, { 7.8f, -42.f }, { 8.4f, -42.f }, { 10.2f, 168.f }, { 11.4f, 172.f }, { 12.6f, 0.f } };
	static const FChiave Su[] = { { 0.f, 0.f }, { 8.4f, 4.f }, { 10.2f, 16.f }, { 11.4f, 18.f }, { 12.6f, 0.f } };
	const float T = TempoRisveglio;
	Palpebre = Segui(Occhi_, T);

	// La messa a fuoco torna piano.
	FPostProcessSettings& P = Camera->PostProcessSettings;
	const float Nitido = FMath::SmoothStep(5.2f, 8.f, T);
	P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = Nitido < 1.f;
	P.DepthOfFieldFocalDistance = FMath::Lerp(25.f, 900.f, Nitido);
	P.DepthOfFieldFstop = FMath::Lerp(1.2f, 16.f, Nitido);
	// Dopo il buio la prima luce abbaglierebbe.
	P.bOverride_ColorGain = T < 6.6f;
	const float Luce = FMath::Lerp(0.22f, 1.f, FMath::SmoothStep(5.f, 6.6f, T));
	P.ColorGain = FVector4(Luce, Luce, Luce, 1.f);

	if (Controller) { Controller->SetControlRotation(FRotator(Segui(Su, T), YawRisveglio + Segui(Giro, T), 0.f)); }
	const USuoni* S = USuoni::Di(this);
	for (const float Cuore : { 0.5f, 0.8f, 1.9f, 2.2f, 3.4f, 3.7f, 5.f, 5.3f })
	{
		if (S && Prima < Cuore && T >= Cuore) { S->Suona(TEXT("toc"), GetActorLocation(), 0.55f, 0.f, 0.45f); }
	}
	if (T >= DurataSvenuto)
	{
		P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = false;
		if (APlayerController* PC = Cast<APlayerController>(Controller)) { PC->SetIgnoreMoveInput(false); PC->SetIgnoreLookInput(false); }
	}
	return 1.f - FMath::SmoothStep(5.6f, 8.f, T);
}

void AEliaCharacter::Guarda(const FRotator& Verso)
{
	if (Controller) { Controller->SetControlRotation(Verso); }
	SetActorRotation(FRotator(0.f, Verso.Yaw, 0.f));
}

void AEliaCharacter::Regia(const FVector& Dove, const FRotator& Verso, float Gradi, float Fuoco)
{
	if (!bRegia)
	{
		bRegia = true;
		bRipara = false;
		GetCharacterMovement()->StopMovementImmediately();
		Camera->SetUsingAbsoluteLocation(true);
		Camera->SetUsingAbsoluteRotation(true);
	}
	const float T = GetWorld()->GetTimeSeconds() * 31.f;
	const float L = T * 0.022f; // la mano di chi riprende non e mai del tutto ferma
	const FRotator Trema(FMath::PerlinNoise1D(T) * 5.f * Tremito + FMath::PerlinNoise1D(L) * 0.5f, FMath::PerlinNoise1D(T + 40.f) * 5.f * Tremito + FMath::PerlinNoise1D(L + 40.f) * 0.5f, FMath::PerlinNoise1D(T + 80.f) * 7.f * Tremito + FMath::PerlinNoise1D(L + 80.f) * 0.7f);
	Camera->SetWorldLocationAndRotation(Dove, Verso + Trema);
	Camera->SetFieldOfView(Gradi);
	FPostProcessSettings& P = Camera->PostProcessSettings;
	P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = Fuoco > 0.f;
	P.DepthOfFieldFocalDistance = Fuoco;
	P.DepthOfFieldFstop = 2.8f;
	P.bOverride_DepthOfFieldSensorWidth = Fuoco > 0.f;
	P.DepthOfFieldSensorWidth = 24.576f * 1.1f;
	QuantoFuoco = 0.f;
}

void AEliaCharacter::FineRegia()
{
	if (!bRegia) { return; }
	bRegia = false;
	Camera->SetUsingAbsoluteLocation(false);
	Camera->SetUsingAbsoluteRotation(false);
	Camera->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = Camera->PostProcessSettings.bOverride_DepthOfFieldFstop = false;
	Campo = CampoNormale;
	YawPrima = GetControlRotation().Yaw;
}

void AEliaCharacter::Sguardo(float Delta)
{
	// Quello che gli occhi sentono si spegne da solo.
	Tremito = FMath::FInterpTo(Tremito, 0.f, Delta, 5.f);
	Bagliore = FMath::FInterpTo(Bagliore, 0.f, Delta, 6.f);
	const UCharacterMovementComponent* Mov = GetCharacterMovement();
	const float Aria = FMath::Clamp(FMath::Max(VentoInAria.Size(), VentoATerra.Size()) / Vento::VelocitaVolo, 0.f, 1.f);
	// In volo il vento riempie la vista, a terra la sfiora.
	ForzaVento = FMath::FInterpTo(ForzaVento, InTrasporto() ? 0.85f : Aria * (Mov->IsFalling() ? 1.f : 0.4f), Delta, 4.f);

	const bool bRinviene = Svenuto();
	const float PrimaRisveglio = TempoRisveglio;
	TempoRisveglio += Delta;
	float Sdraiato = 0.f;
	if (bRinviene) { Sdraiato = Rinviene(PrimaRisveglio); }
	else if (TempoRisveglio < 3.f)
	{
		// Si apre uno spiraglio, si richiude, poi gli occhi si aprono e ci si rialza.
		const float T = TempoRisveglio;
		Palpebre = T < 0.4f ? 1.f : T < 0.9f ? 1.f - 0.45f * (T - 0.4f) / 0.5f : T < 1.2f ? 0.55f + 0.45f * (T - 0.9f) / 0.3f : FMath::Max(0.f, 1.f - (T - 1.2f) / 0.7f);
		Sdraiato = 1.f - FMath::SmoothStep(1.f, 2.8f, T);
	}
	else { Palpebre = FMath::FInterpConstantTo(Palpebre, 0.f, Delta, 2.5f); }

	if (Visione)
	{
		const float Tutto = FMath::Max(FMath::Max3(Vortice, ForzaVento, Palpebre), FMath::Max(Tremito, Bagliore));
		Visione->SetScalarParameterValue(TEXT("Risucchio"), Vortice);
		Visione->SetScalarParameterValue(TEXT("Vento"), ForzaVento);
		Visione->SetScalarParameterValue(TEXT("Colpo"), Tremito);
		Visione->SetScalarParameterValue(TEXT("Lampo"), Bagliore);
		Visione->SetScalarParameterValue(TEXT("Palpebre"), Palpebre);
		Camera->PostProcessSettings.AddBlendable(Visione, Tutto > 0.004f ? 1.f : 0.f);
	}
	// Con i colpi e il vento forte la scia si allunga.
	Camera->PostProcessSettings.MotionBlurAmount = MossoNormale + 0.25f * FMath::Clamp(ForzaVento + Vortice + Tremito, 0.f, 1.f);
	GetMesh()->SetVisibility(!bRegia && !bIsCrouched, false);
	Chiave->SetVisibility(bLavora && !bRegia && GestoOra == EGesto::Stringe);
	Comparsa->SetVisibility(bRegia && bComparsa);
	bComparsa = false; // va chiesta a ogni fotogramma
	if (bRegia) { return; }

	// Quello che si guarda da vicino e nitido, dietro tutto si ammorbidisce.
	if (!bRinviene)
	{
		if (bLavora && FuocoVoluto <= 0.f) { MettiAFuoco(FVector::Dist(DadoAttuale, Occhi()), 2.f); }
		QuantoFuoco = FMath::FInterpTo(QuantoFuoco, FuocoVoluto > 0.f ? 1.f : 0.f, Delta, 3.f);
		if (FuocoVoluto > 0.f) { DistanzaFuoco = QuantoFuoco < 0.05f ? FuocoVoluto : FMath::FInterpTo(DistanzaFuoco, FuocoVoluto, Delta, 6.f); }
		FPostProcessSettings& P = Camera->PostProcessSettings;
		P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldSensorWidth = QuantoFuoco > 0.02f;
		P.DepthOfFieldFocalDistance = DistanzaFuoco;
		// Il diaframma resta quello di sempre, perche cambia anche la luminosita: la sfocatura si regola con la misura del sensore.
		P.DepthOfFieldFstop = 4.f;
		P.DepthOfFieldSensorWidth = 24.576f * ForzaFuoco * FMath::Max(0.02f, FMath::Square(QuantoFuoco));
		FuocoVoluto = 0.f;
	}

	const FVector Corre = GetVelocity();
	const float Velocita = Corre.Size2D();
	const bool bATerra = Mov->IsMovingOnGround();
	Passeggio += Delta * Velocita * 0.0135f;
	Ampiezza = FMath::FInterpTo(Ampiezza, bATerra && !bLavora ? FMath::Clamp(Velocita / 650.f, 0.f, 1.f) : 0.f, Delta, 8.f);
	// Come le ginocchia: cede, risale e si assesta.
	FMath::SpringDamperSmoothing(Molla, MollaRapida, 0.f, 0.f, Delta, 0.13f, 0.55f);
	// Il respiro: calmo da fermi, affannato dopo una corsa, trattenuto mentre si stringe un dado.
	Fiato = FMath::FInterpTo(Fiato, Velocita > 400.f || !bATerra ? 1.f : 0.f, Delta, Velocita > 400.f ? 0.35f : 0.18f);
	FaseFiato = FMath::Fmod(FaseFiato + Delta * FMath::Lerp(1.5f, 3.4f, Fiato), UE_TWO_PI * 2.f);
	const float Respiro = FMath::Sin(FaseFiato) * FMath::Lerp(0.22f, 0.55f, Fiato) * (bLavora ? 0.5f : 1.f);
	if (Delta > UE_SMALL_NUMBER)
	{
		const float InAvanti = static_cast<float>(Corre | GetActorForwardVector());
		Slancio = FMath::FInterpTo(Slancio, bATerra ? FMath::Clamp((InAvanti - VelocitaPrima) / Delta / 3500.f, -1.f, 1.f) : 0.f, Delta, 7.f);
		VelocitaPrima = InAvanti;
		const float Yaw = GetControlRotation().Yaw;
		Piega = FMath::FInterpTo(Piega, FMath::Clamp(FMath::FindDeltaAngleDegrees(YawPrima, Yaw) / Delta, -200.f, 200.f) * 0.009f, Delta, 5.f);
		YawPrima = Yaw;
	}
	// Ci si piega un poco di lato e ci si inclina con il vento.
	const float DiLato = static_cast<float>(Corre | GetActorRightVector()) / 650.f;
	Inclina = FMath::FInterpTo(Inclina, FMath::Clamp(DiLato, -2.f, 2.f) * 1.6f + static_cast<float>(VentoInAria | GetActorRightVector()) * 0.013f, Delta, 6.f);
	const float Largo = CampoNormale + (bVistaLarga ? 8.f : 0.f) + (TempoScatto > 0.f ? 13.f : 0.f) + 16.f * ForzaVento + 30.f * Vortice - (bLavora ? 20.f : 0.f);
	Campo = FMath::FInterpTo(Campo, Largo, Delta, TempoScatto > 0.f ? 16.f : 6.f);

	const float T = GetWorld()->GetTimeSeconds() * 31.f;
	const float Trema = Tremito + 0.12f * ForzaVento;
	const FRotator Mira = GetControlRotation();
	// Un'oscillazione lentissima, come di chi sta in piedi.
	const float L = T * 0.02f;
	const float Beccheggio = Respiro + 1.3f * Slancio - 0.16f * Molla + 0.35f * FMath::PerlinNoise1D(L) + 0.35f * Ampiezza * FMath::Cos(2.f * Passeggio);
	const float Deriva = 0.35f * FMath::PerlinNoise1D(L + 40.f) + 0.3f * Ampiezza * FMath::Cos(Passeggio);
	const float Rollio = Inclina + Piega + 0.55f * Ampiezza * FMath::Sin(Passeggio) + 0.4f * FMath::PerlinNoise1D(L + 80.f);
	Camera->SetFieldOfView(Campo);
	// Guardando in giu la testa si sporge: altrimenti si vedrebbe dentro il colletto.
	const float Sporge = 20.f * FMath::SmoothStep(15.f, 60.f, -static_cast<float>(FRotator::NormalizeAxis(Mira.Pitch)));
	Camera->SetRelativeLocation(FVector(AvantiOcchi + Sporge, FMath::Sin(Passeggio) * 1.6f * Ampiezza + 30.f * Sdraiato, AltezzaOcchi - FMath::Abs(FMath::Sin(Passeggio)) * 2.8f * Ampiezza - Molla + 0.9f * Respiro - 125.f * Sdraiato));
	Camera->SetWorldRotation(FRotator(FMath::Clamp(FRotator::NormalizeAxis(Mira.Pitch) + Beccheggio, -89.f, 89.f) + FMath::PerlinNoise1D(T) * 4.f * Trema + 14.f * Sdraiato, Mira.Yaw + Deriva + FMath::PerlinNoise1D(T + 40.f) * 4.f * Trema, Rollio + FMath::PerlinNoise1D(T + 80.f) * 5.f * Trema + 62.f * Sdraiato));
}

void AEliaCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (TempoInAria > 0.15f)
	{
		MollaRapida += FMath::Clamp(TempoInAria * 260.f, 70.f, 260.f); // le gambe cedono, poi tornano su
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("atterra"), GetActorLocation(), FMath::Clamp(TempoInAria, 0.35f, 0.9f), 0.06f); }
	}
	bScattoInAria = false;
}

void AEliaCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	// Il secondo salto suona piu acuto.
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("salto"), GetActorLocation(), 0.7f, 0.05f, JumpCurrentCount > 1 ? 1.3f : 1.f); }
}

// Un passo quando il piede, dopo essersi alzato, torna a terra: cosi segue l'animazione a ogni velocita.
void AEliaCharacter::Passi()
{
	const float Velocita = GetVelocity().Size2D();
	const bool bCammina = GetCharacterMovement()->IsMovingOnGround() && Velocita > 60.f && !bLavora && GetMesh()->GetSkeletalMeshAsset();
	const float Terra = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FName Piedi[] = { TEXT("foot_l"), TEXT("foot_r") };
	for (int32 i = 0; i < 2; ++i)
	{
		if (!bCammina) { bPiedeAlzato[i] = false; continue; }
		const float Alto = GetMesh()->GetBoneLocation(Piedi[i]).Z - Terra;
		if (Alto > 22.f) { bPiedeAlzato[i] = true; }
		else if (bPiedeAlzato[i] && Alto < 15.f)
		{
			bPiedeAlzato[i] = false;
			MollaRapida += 26.f * FMath::Clamp(Velocita / 650.f, 0.f, 1.f); // il peso arriva insieme al piede
			PassiFatti = (PassiFatti + FMath::RandRange(1, 3)) % 4; // mai due volte lo stesso
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(*FString::Printf(TEXT("passo_%d"), PassiFatti + 1), GetActorLocation() - FVector(0.f, 0.f, 90.f), FMath::GetMappedRangeValueClamped(FVector2f(60.f, 650.f), FVector2f(0.2f, 0.5f), Velocita), 0.06f); }
		}
	}
}

void AEliaCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis(TEXT("Avanti"), this, &AEliaCharacter::Avanti);
	Input->BindAxis(TEXT("Lato"), this, &AEliaCharacter::Lato);
	Input->BindAxis(TEXT("GuardaX"), this, &APawn::AddControllerYawInput);
	Input->BindAxis(TEXT("GuardaY"), this, &APawn::AddControllerPitchInput);
	Input->BindAxis(TEXT("GuardaPadX"), this, &AEliaCharacter::GuardaPadX);
	Input->BindAxis(TEXT("GuardaPadY"), this, &AEliaCharacter::GuardaPadY);
	Input->BindAction(TEXT("Salta"), IE_Pressed, this, &AEliaCharacter::Salta);
	Input->BindAction(TEXT("Scatto"), IE_Pressed, this, &AEliaCharacter::Scatta);
	Input->BindAction(TEXT("Ripara"), IE_Pressed, this, &AEliaCharacter::IniziaRiparazione);
	Input->BindAction(TEXT("Ripara"), IE_Released, this, &AEliaCharacter::FineRiparazione);
	Input->BindAction(TEXT("Torcia"), IE_Pressed, this, &AEliaCharacter::Torcia);
}

void AEliaCharacter::Avanti(float Valore)
{
	if (bLavora || bRegia || InTrasporto()) { return; }
	AddMovementInput(FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector(), Valore);
}

void AEliaCharacter::Lato(float Valore)
{
	if (bLavora || bRegia || InTrasporto()) { return; }
	AddMovementInput(FRotator(0.f, GetControlRotation().Yaw + 90.f, 0.f).Vector(), Valore);
}

void AEliaCharacter::GuardaPadX(float Valore) { AddControllerYawInput(Valore * GradiPad * GetWorld()->GetDeltaSeconds()); }
void AEliaCharacter::GuardaPadY(float Valore) { AddControllerPitchInput(Valore * GradiPad * GetWorld()->GetDeltaSeconds()); }

bool AEliaCharacter::CanJumpWhileFalling() const { return TempoInAria < Tolleranza; }

void AEliaCharacter::Salta()
{
	if (bLavora || bRegia || InTrasporto() || Svenuto()) { return; }
	SaltoInAttesa = 0.f;
	if (CanJump())
	{
		Jump();
	}
	else
	{
		SaltoInAttesa = Tolleranza;
	}
}

void AEliaCharacter::Scatta()
{
	if (bLavora || bRegia || InTrasporto() || Svenuto()) { return; }
	const bool bInAria = GetCharacterMovement()->IsFalling();
	if (PausaScatto > 0.f || (bInAria && bScattoInAria)) { return; }
	const FVector Voluta = GetLastMovementInputVector().GetSafeNormal2D();
	DirezioneScatto = Voluta.IsZero() ? GetActorForwardVector() : Voluta;
	TempoScatto = DurataScatto;
	PausaScatto = AttesaScatto;
	bScattoInAria = bInAria;
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scatto"), GetActorLocation(), 0.7f, 0.06f); }
}

UAnimSequenceBase* AEliaCharacter::CaricaGesto(const TCHAR* Nome)
{
	return LoadObject<UAnimSequenceBase>(nullptr, *FString::Printf(TEXT("/Game/Characters/Elia/AS_Elia_%s.AS_Elia_%s"), Nome, Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
}

void AEliaCharacter::ManiInScena(const TCHAR* Gesto, float Secondi, float Quanto)
{
	const TObjectPtr<UAnimSequenceBase>* Anim = Gesti.Find(Gesto);
	if (!Anim || Quanto <= 0.01f) { return; }
	if (GestoComparsa != Gesto)
	{
		GestoComparsa = Gesto;
		Comparsa->PlayAnimation(*Anim, false);
		Comparsa->SetPlayRate(0.f);
	}
	Comparsa->SetPosition(FMath::Clamp(Secondi, 0.f, (*Anim)->GetPlayLength() - 0.01f), false);
	// Il corpo sta sotto gli occhi della scena, girato come loro; da abbassato resta fuori dall'inquadratura.
	const FRotator Verso(0.f, Camera->GetComponentRotation().Yaw, 0.f);
	const FVector Occhi_ = Camera->GetComponentLocation();
	Comparsa->SetWorldLocationAndRotation(Occhi_ - Verso.Vector() * AvantiOcchi - FVector(0.f, 0.f, 90.f + AltezzaOcchi + 45.f * (1.f - Quanto)), Verso - FRotator(0.f, 90.f, 0.f));
	bComparsa = true;
}

void AEliaCharacter::LavoraSu(const FVector* Dado, EGesto Come, const FVector* Fuori)
{
	const bool bAdesso = Dado && !InTrasporto() && (bLavora || GetCharacterMovement()->IsMovingOnGround());
	if (bAdesso) { DadoAttuale = *Dado; }
	if (bAdesso == bLavora) { return; }
	bLavora = bAdesso;
	if (bLavora)
	{
		GestoOra = Come;
		GuardaLavoro = FVector::ZeroVector;
		if (!bTorna) { PostoPrima = GetActorLocation(); }
		bTorna = false;
		const FGesto& G = TuttiGesti[static_cast<int32>(Come)];
		const float Piedi = PostoPrima.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		FCollisionQueryParams Io(NAME_None, false, this);
		FHitResult Urto;
		auto Libero = [&](const FVector& Dove) { return !GetWorld()->OverlapBlockingTestByChannel(FVector(Dove.X, Dove.Y, Piedi + 105.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(26.f, 60.f), Io); };
		auto Terra = [&](const FVector& Dove) { return GetWorld()->LineTraceSingleByChannel(Urto, FVector(Dove.X, Dove.Y, Piedi + 60.f), FVector(Dove.X, Dove.Y, Piedi - 45.f), ECC_Pawn, Io); };
		// Di fronte al pezzo le mani arrivano dritte; se li non c'e posto si lavora da dove si e.
		VersoLavoro = (DadoAttuale - PostoPrima).GetSafeNormal2D();
		if (Fuori && !Fuori->GetSafeNormal2D().IsNearlyZero())
		{
			const FVector Davanti = -Fuori->GetSafeNormal2D();
			const FVector Li = DadoAttuale - Davanti * G.Distanza;
			if ((Davanti | VersoLavoro) < 0.93f && Libero(Li) && Terra(Li)) { VersoLavoro = Davanti; }
		}
		AlzaLavoro = FMath::Clamp(DadoAttuale.Z - Piedi - G.Alto, -56.f, 30.f);
		const FVector Posto = DadoAttuale - VersoLavoro * G.Distanza;
		PostoTorna = Libero(Posto) && Terra(Posto) ? FVector(Posto.X, Posto.Y, PostoPrima.Z) : PostoPrima;
		GetCharacterMovement()->DisableMovement(); // chino o sporto su un ostacolo, la fisica lo rimetterebbe dritto
	}
	else { bTorna = true; }
	Chiave->SetVisibility(bLavora && GestoOra == EGesto::Stringe);
	// La chiave passa dalla cintura alla mano.
	const TArray<FName> Materiali = GetMesh()->GetMaterialSlotNames();
	for (int32 i = 0; i < Materiali.Num(); ++i)
	{
		if (Materiali[i].ToString().Contains(TEXT("chiave"))) { GetMesh()->ShowMaterialSection(i, i, !bLavora, 0); }
	}
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const TObjectPtr<UAnimSequenceBase>* Gesto = Gesti.Find(TuttiGesti[static_cast<int32>(GestoOra)].Nome);
	if (!Anim || !Gesto) { return; }
	if (bLavora)
	{
		GetCharacterMovement()->StopMovementImmediately();
		TempoScatto = 0.f;
		GetCharacterMovement()->BrakingDecelerationWalking = Frenata;
		GetCharacterMovement()->BrakingFrictionFactor = AttritoFrenata;
		GestoInCorso = Anim->PlaySlotAnimationAsDynamicMontage(*Gesto, TEXT("DefaultSlot"), 0.2f, 0.25f, 1.f, TuttiGesti[static_cast<int32>(GestoOra)].bCiclo ? 1000 : 1, -1.f, 0.f);
		// Chi preme o si aggrappa resta cosi finche non lascia: il gesto si ferma al suo punto piu lontano.
		if (GestoInCorso && !TuttiGesti[static_cast<int32>(GestoOra)].bCiclo) { GestoInCorso->bEnableAutoBlendOut = false; }
	}
	else if (GestoInCorso) { Anim->Montage_Stop(0.25f, GestoInCorso); }
}

void AEliaCharacter::Sogna(float Q)
{
	FPostProcessSettings& P = Camera->PostProcessSettings;
	P.bOverride_ColorSaturation = P.bOverride_ColorGain = P.bOverride_VignetteIntensity = P.bOverride_BloomIntensity = Q > 0.005f;
	P.ColorSaturation = FVector4(1.f, 1.f, 1.f, FMath::Lerp(0.94f, 0.46f, Q));
	P.ColorGain = FVector4(FMath::Lerp(1.f, 0.80f, Q), FMath::Lerp(1.f, 0.95f, Q), FMath::Lerp(1.f, 1.24f, Q), 1.f);
	P.VignetteIntensity = FMath::Lerp(0.4f, 0.95f, Q);
	P.BloomIntensity = FMath::Lerp(0.3f, 1.05f, Q);
	P.SceneFringeIntensity = FMath::Lerp(0.25f, 2.2f, Q);
}

void AEliaCharacter::Appendi(const FVector* Presa, const FVector& Verso)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const FGesto& G = TuttiGesti[static_cast<int32>(EGesto::Aggrappa)];
	const float Delta = GetWorld()->GetDeltaSeconds();
	if (Presa && !InTrasporto())
	{
		if (!bAppeso)
		{
			bAppeso = true;
			bTorna = false;
			ViaAppeso = FVector::ZeroVector;
			GetCharacterMovement()->StopMovementImmediately();
			GetCharacterMovement()->DisableMovement();
			const TObjectPtr<UAnimSequenceBase>* Gesto = Gesti.Find(G.Nome);
			if (Anim && Gesto) { GestoInCorso = Anim->PlaySlotAnimationAsDynamicMontage(*Gesto, TEXT("DefaultSlot"), 0.15f, 0.25f, 1.4f, 1, -1.f, 0.f); if (GestoInCorso) { GestoInCorso->bEnableAutoBlendOut = false; } }
		}
		const FVector Prima = GetActorLocation(), Piano = Verso.GetSafeNormal2D();
		const FVector Posto = FMath::VInterpTo(Prima, *Presa - Piano * G.Distanza + FVector(0.f, 0.f, 90.f - G.Alto), Delta, 13.f);
		SetActorLocation(Posto, false);
		if (Delta > 0.f) { ViaAppeso = FMath::VInterpTo(ViaAppeso, (Posto - Prima) / Delta, Delta, 9.f); }
		if (Controller) { Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), (*Presa + Piano * 260.f + FVector(0.f, 0.f, 70.f) - Occhi()).Rotation(), Delta, 2.6f)); }
	}
	else if (bAppeso)
	{
		bAppeso = false;
		if (Anim && GestoInCorso) { Anim->Montage_Stop(0.25f, GestoInCorso); }
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		GetCharacterMovement()->Velocity = ViaAppeso.GetClampedToMaxSize(620.f) * 0.7f + FVector(0.f, 0.f, 260.f);
	}
}

void AEliaCharacter::IniziaRiparazione() { bRipara = !bRegia; }
void AEliaCharacter::FineRiparazione() { bRipara = false; }
void AEliaCharacter::Torcia() { LuceTorcia->ToggleVisibility(); }
