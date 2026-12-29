#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EliaCharacter.generated.h"

class UCameraComponent;
class USpotLightComponent;

UCLASS()
class FUORIGIRI_API AEliaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEliaCharacter();
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

	bool StaRiparando() const { return bRipara; }

private:
	void Avanti(float Valore);
	void Lato(float Valore);
	void IniziaRiparazione();
	void FineRiparazione();
	void Torcia();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpotLightComponent> LuceTorcia;

	bool bRipara = false;
};
