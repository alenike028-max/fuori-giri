#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CilindroHUD.generated.h"

UCLASS()
class FUORIGIRI_API ACilindroHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Centrato(const FString& Testo, float Y, float Scala, const FLinearColor& Colore);
};
