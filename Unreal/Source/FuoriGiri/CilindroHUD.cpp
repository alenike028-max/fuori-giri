#include "CilindroHUD.h"

#include "CilindroGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void ACilindroHUD::Centrato(const FString& Testo, float Y, float Scala, const FLinearColor& Colore)
{
	float Larghezza = 0.f;
	float Altezza = 0.f;
	GetTextSize(Testo, Larghezza, Altezza, GEngine->GetLargeFont(), Scala);
	DrawText(Testo, Colore, (Canvas->ClipX - Larghezza) / 2.f, Y, GEngine->GetLargeFont(), Scala);
}

void ACilindroHUD::DrawHUD()
{
	Super::DrawHUD();
	const ACilindroGameMode* Gioco = GetWorld()->GetAuthGameMode<ACilindroGameMode>();
	if (!Gioco || !Canvas) { return; }

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	if (Gioco->bTitolo)
	{
		DrawRect(FLinearColor::Black, 0.f, 0.f, W, H);
		Centrato(TEXT("FUORI GIRI"), H * 0.44f, 4.f, FLinearColor(1.f, 0.45f, 0.15f));
		return;
	}

	Centrato(Gioco->Sottotitolo, H * 0.84f, 1.5f, FLinearColor::White);
	Centrato(Gioco->Suggerimento, H * 0.58f, 1.2f, FLinearColor::White);
	DrawText(Gioco->Obiettivo, FLinearColor::White, 40.f, 40.f, GEngine->GetLargeFont(), 1.2f);
	if (Gioco->AvanzamentoRiparazione > 0.f)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), W / 2.f - 150.f, H * 0.63f, 300.f, 12.f);
		DrawRect(FLinearColor(1.f, 0.45f, 0.15f), W / 2.f - 150.f, H * 0.63f, 300.f * Gioco->AvanzamentoRiparazione, 12.f);
	}
}
