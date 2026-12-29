#include "EliaCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AEliaCharacter::AEliaCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Camera->bUsePawnControlRotation = true;

	LuceTorcia = CreateDefaultSubobject<USpotLightComponent>(TEXT("Torcia"));
	LuceTorcia->SetupAttachment(Camera);
	LuceTorcia->SetIntensity(60000.f);
	LuceTorcia->SetAttenuationRadius(3000.f);
	LuceTorcia->SetOuterConeAngle(28.f);

	GetCharacterMovement()->MaxWalkSpeed = 480.f;
	GetCharacterMovement()->JumpZVelocity = 450.f;
}

void AEliaCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis(TEXT("Avanti"), this, &AEliaCharacter::Avanti);
	Input->BindAxis(TEXT("Lato"), this, &AEliaCharacter::Lato);
	Input->BindAxis(TEXT("GuardaX"), this, &APawn::AddControllerYawInput);
	Input->BindAxis(TEXT("GuardaY"), this, &APawn::AddControllerPitchInput);
	Input->BindAction(TEXT("Salta"), IE_Pressed, this, &ACharacter::Jump);
	Input->BindAction(TEXT("Ripara"), IE_Pressed, this, &AEliaCharacter::IniziaRiparazione);
	Input->BindAction(TEXT("Ripara"), IE_Released, this, &AEliaCharacter::FineRiparazione);
	Input->BindAction(TEXT("Torcia"), IE_Pressed, this, &AEliaCharacter::Torcia);
}

void AEliaCharacter::Avanti(float Valore) { AddMovementInput(GetActorForwardVector(), Valore); }
void AEliaCharacter::Lato(float Valore) { AddMovementInput(GetActorRightVector(), Valore); }
void AEliaCharacter::IniziaRiparazione() { bRipara = true; }
void AEliaCharacter::FineRiparazione() { bRipara = false; }
void AEliaCharacter::Torcia() { LuceTorcia->ToggleVisibility(); }
