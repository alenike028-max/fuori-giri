#include "CilindroHUD.h"

#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "CapitoloGameMode.h"
#include "CilindroController.h"
#include "EliaCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "LogicaMovenze.h"
#include "Ricordi.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/SlateRenderer.h"
#include "Schizzo.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor Ambra(1.f, 0.60f, 0.24f);
	const FLinearColor Latte(0.93f, 0.92f, 0.89f);
	const FLinearColor Fumo(0.62f, 0.63f, 0.64f);
	const FLinearColor Notte(0.006f, 0.0045f, 0.0035f);
	const FLinearColor Rosso(0.95f, 0.13f, 0.05f);
	FLinearColor Con(const FLinearColor& C, float Alfa) { return FLinearColor(C.R, C.G, C.B, Alfa); }

	// Forme a triangoli, ognuno con i suoi colori: sfumature, metallo e linee senza scalini in un colpo solo.
	using FLista = TArray<FCanvasUVTri>;
	FVector2D Raggio(float Gradi) { const float G = FMath::DegreesToRadians(Gradi); return FVector2D(FMath::Cos(G), FMath::Sin(G)); }
	void Tre(FLista& L, const FVector2D& A, const FLinearColor& Ca, const FVector2D& B, const FLinearColor& Cb, const FVector2D& C, const FLinearColor& Cc)
	{
		FCanvasUVTri T;
		T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C;
		T.V0_UV = T.V1_UV = T.V2_UV = FVector2D::ZeroVector;
		T.V0_Color = Ca; T.V1_Color = Cb; T.V2_Color = Cc;
		L.Add(T);
	}
	void Quattro(FLista& L, const FVector2D& A, const FLinearColor& Ca, const FVector2D& B, const FLinearColor& Cb, const FVector2D& C, const FLinearColor& Cc, const FVector2D& D, const FLinearColor& Cd)
	{
		Tre(L, A, Ca, B, Cb, C, Cc);
		Tre(L, A, Ca, C, Cc, D, Cd);
	}
	void Tratto(FLista& L, const FVector2D& A, const FVector2D& B, float Peso, const FLinearColor& Ca, const FLinearColor& Cb)
	{
		const FVector2D D = (B - A).GetSafeNormal();
		if (D.IsNearlyZero()) { return; }
		const FVector2D N(-D.Y, D.X);
		const float M = FMath::Max(0.25f, Peso / 2.f - 0.5f), F = M + 1.2f;
		const FLinearColor Va = Con(Ca, 0.f), Vb = Con(Cb, 0.f);
		Quattro(L, A + N * F, Va, B + N * F, Vb, B + N * M, Cb, A + N * M, Ca);
		Quattro(L, A + N * M, Ca, B + N * M, Cb, B - N * M, Cb, A - N * M, Ca);
		Quattro(L, A - N * M, Ca, B - N * M, Cb, B - N * F, Vb, A - N * F, Va);
	}
	void Cerchio(FLista& L, const FVector2D& C, float R, float Da, float A, float Peso, const FLinearColor& Colore, int32 Passi)
	{
		for (int32 k = 0; k < Passi; ++k) { Tratto(L, C + Raggio(FMath::Lerp(Da, A, float(k) / Passi)) * R, C + Raggio(FMath::Lerp(Da, A, float(k + 1) / Passi)) * R, Peso, Colore, Colore); }
	}
	// Una corona piena: il colore sfuma dal raggio dentro a quello fuori.
	void Corona(FLista& L, const FVector2D& C, float R0, const FLinearColor& C0, float R1, const FLinearColor& C1, float Da = 0.f, float A = 360.f, int32 Passi = 60)
	{
		for (int32 k = 0; k < Passi; ++k)
		{
			const FVector2D D0 = Raggio(FMath::Lerp(Da, A, float(k) / Passi)), D1 = Raggio(FMath::Lerp(Da, A, float(k + 1) / Passi));
			Quattro(L, C + D0 * R0, C0, C + D0 * R1, C1, C + D1 * R1, C1, C + D1 * R0, C0);
		}
	}
	// Carattere disegnato alla grandezza giusta: ingrandire quello del motore lo sgrana.
	FSlateFontInfo Carattere(float Corpo, const TCHAR* Peso) { return FCoreStyle::GetDefaultFontStyle(Peso, FMath::Max(6, FMath::RoundToInt(Corpo))); }
}

#include "OcchioInAlto.inl"

void ACilindroHUD::Disegna(EModo Modo, float X, float Y, float W, float H, float Alfa, float Riempi, const FLinearColor& Colore)
{
	if (Alfa <= 0.003f) { return; }
	if (!Fogli.IsValidIndex(Usati))
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Motore/Sala/MI_quadrante.MI_quadrante"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Base) { return; }
		Fogli.SetNum(Usati + 1);
		Fogli[Usati] = UMaterialInstanceDynamic::Create(Base, this);
	}
	UMaterialInstanceDynamic* M = Fogli[Usati++];
	M->SetScalarParameterValue(TEXT("Modo"), float(Modo));
	M->SetScalarParameterValue(TEXT("Riempi"), Riempi);
	M->SetScalarParameterValue(TEXT("Alfa"), Alfa);
	M->SetVectorParameterValue(TEXT("Colore"), Colore);
	FCanvasTileItem Voce_(FVector2D(X, Y), M->GetRenderProxy(), FVector2D(W, H));
	Voce_.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Voce_);
}

float ACilindroHUD::Largo(const FString& Testo, float Corpo, const TCHAR* Peso, float Aria) const
{
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Testo, Carattere(Corpo, Peso)).X + Aria * FMath::Max(0, Testo.Len() - 1);
}

float ACilindroHUD::Scrivi(const FString& Testo, float X, float Y, float Corpo, const FLinearColor& Colore, const TCHAR* Peso, float Aria)
{
	if (Testo.IsEmpty() || Colore.A <= 0.01f) { return 0.f; }
	if (!Contenitore)
	{
		Contenitore = NewObject<UFont>(this);
		Contenitore->FontCacheType = EFontCacheType::Runtime;
	}
	const FSlateFontInfo Lettere = Carattere(Corpo, Peso);
	auto Pezzo = [&](const FString& T, float Dove)
	{
		FCanvasTextItem Voce_(FVector2D(Dove, Y), FText::FromString(T), Lettere, Colore);
		Voce_.Font = Contenitore;
		Voce_.BlendMode = SE_BLEND_Translucent;
		Voce_.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.45f * Colore.A));
		Canvas->DrawItem(Voce_);
	};
	if (Aria <= 0.f) { Pezzo(Testo, X); }
	else { for (int32 i = 0; i < Testo.Len(); ++i) { if (Testo[i] != TEXT(' ')) { Pezzo(Testo.Mid(i, 1), X + Largo(Testo.Left(i), Corpo, Peso) + Aria * i); } } }
	return Largo(Testo, Corpo, Peso, Aria);
}

float ACilindroHUD::Comando(const FString& Nome, const FString& Cosa, float X, float Y, float S, float Alfa)
{
	const float Alto = 26.f * S, Corpo = 10.f * S;
	const float Lungo = FMath::Max(Alto, Largo(Nome, Corpo, TEXT("Bold")) + 18.f * S);
	Disegna(Tasto, X, Y, Lungo, Alto, Alfa, Lungo / Alto, Latte);
	Scrivi(Nome, X + (Lungo - Largo(Nome, Corpo, TEXT("Bold"))) / 2.f, Y + 5.5f * S, Corpo, Con(Latte, Alfa), TEXT("Bold"));
	return X + Lungo + 12.f * S + Scrivi(Cosa, X + Lungo + 12.f * S, Y + 3.5f * S, 12.f * S, Con(Latte, 0.8f * Alfa));
}

// ---------------------------------------------------------------- il menu
// Tutto nasce dal titolo: il quadrante di un contagiri, e al centro un bullone che a ogni scelta fa un quarto di giro.

void ACilindroHUD::Stendi(TArray<FCanvasUVTri>& Lista, bool bLuce)
{
	if (Lista.IsEmpty()) { return; }
	FCanvasTriangleItem Forma(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, GWhiteTexture);
	Forma.TriangleList = MoveTemp(Lista);
	Forma.BlendMode = bLuce ? SE_BLEND_Additive : SE_BLEND_Translucent;
	Canvas->DrawItem(Forma);
	Lista.Reset();
}

void ACilindroHUD::Girata(const FVector2D& Perno, float Gradi, TFunctionRef<void()> Cosa)
{
	FCanvas* Tela = Canvas->Canvas;
	Tela->PushRelativeTransform(FTranslationMatrix(FVector(-Perno.X, -Perno.Y, 0.0)) * FRotationMatrix(FRotator(0.0, Gradi, 0.0)) * FTranslationMatrix(FVector(Perno.X, Perno.Y, 0.0)));
	Cosa();
	Tela->PopTransform();
}

// Una manciata di scintille da un punto, come dalla mola.
void ACilindroHUD::Favilla(const FVector2D& Da, int32 Quante, float S)
{
	for (int32 k = 0; k < Quante && Braci.Num() < 220; ++k)
	{
		FBrace B;
		B.Dove = Da;
		B.Via = Raggio(FMath::FRandRange(0.f, 360.f)) * FMath::FRandRange(50.f, 420.f) * S + FVector2D(0.f, -90.f * S);
		B.Durata = FMath::FRandRange(0.3f, 1.1f);
		B.Peso = FMath::FRandRange(0.9f, 2.4f);
		Braci.Add(B);
	}
}

void ACilindroHUD::AggiornaBraci(float Passo, float W, float H, float S, float Alfa)
{
	AttesaBrace -= Passo;
	if (AttesaBrace <= 0.f)
	{
		AttesaBrace = 0.075f;
		FBrace B;
		B.Dove = FVector2D(FMath::FRandRange(W * 0.36f, W), H + 8.f * S);
		B.Via = FVector2D(FMath::FRandRange(-26.f, 12.f), FMath::FRandRange(-125.f, -46.f)) * S;
		B.Durata = FMath::FRandRange(3.f, 7.f);
		B.Peso = FMath::FRandRange(0.7f, 1.9f);
		Braci.Add(B);
	}
	TArray<FCanvasUVTri> L;
	for (int32 i = Braci.Num() - 1; i >= 0; --i)
	{
		FBrace& B = Braci[i];
		B.Eta += Passo;
		if (B.Eta >= B.Durata) { Braci.RemoveAtSwap(i); continue; }
		const bool bSale = B.Durata > 2.f;
		if (bSale) { B.Via.X += FMath::PerlinNoise1D(B.Eta * 0.9f + B.Peso * 37.f) * 95.f * S * Passo; }
		else { B.Via *= FMath::Exp(-1.7f * Passo); B.Via.Y += 640.f * S * Passo; }
		B.Dove += B.Via * Passo;
		const float Vita = 1.f - B.Eta / B.Durata;
		const FLinearColor C = FMath::Lerp(Rosso, FLinearColor(1.f, 0.82f, 0.50f), Vita);
		const FVector2D Coda = B.Via.GetSafeNormal() * FMath::Clamp(float(B.Via.Size()) * 0.035f, 2.f * S, 18.f * S);
		Tratto(L, B.Dove - Coda, B.Dove, B.Peso * S, Con(C, 0.f), Con(C, Alfa * FMath::Min(1.f, Vita * 1.7f) * (bSale ? 0.7f : 1.f)));
	}
	Stendi(L, true);
}

// Un bullone visto di fronte: rondella, sei smussi che prendono la luce uno alla volta, brugola e il segno giallo di Elia.
void ACilindroHUD::Bullone(const FVector2D& C, float R, float Gradi, float S, float Alfa)
{
	const FVector2D Sole(-0.55f, -0.83f);
	auto Ferro = [Alfa](float Q) { return FLinearColor(Q * 1.02f, Q * 0.985f, Q * 0.94f, Alfa); };
	TArray<FCanvasUVTri> L;
	Corona(L, C + FVector2D(5.f, 9.f) * S, R * 0.8f, FLinearColor(0.f, 0.f, 0.f, 0.6f * Alfa), R * 1.34f, FLinearColor(0.f, 0.f, 0.f, 0.f));
	auto Tondo = [&](float R0, float R1, float Base, float Forza, float Verso)
	{
		for (int32 k = 0; k < 60; ++k)
		{
			const FVector2D A = Raggio(6.f * k), B = Raggio(6.f * (k + 1));
			const float La = Base + Forza * float(FMath::Max(0.0, (A | Sole) * Verso)), Lb = Base + Forza * float(FMath::Max(0.0, (B | Sole) * Verso));
			Quattro(L, C + A * R0, Ferro(La), C + B * R0, Ferro(Lb), C + B * R1, Ferro(Lb), C + A * R1, Ferro(La));
		}
	};
	Tondo(0.f, R * 0.985f, 0.040f, 0.055f, 1.f);          // la rondella
	Tondo(R * 0.955f, R, 0.05f, 0.62f, 1.f);              // il suo bordo, che brilla in alto a sinistra
	Cerchio(L, C, R * 0.90f, 0.f, 360.f, 0.8f * S, Con(Latte, 0.06f * Alfa), 60);
	const float Re = R * 0.80f, Rc = Re * 0.845f;
	Corona(L, C + FVector2D(3.f, 5.f) * S, Re * 0.80f, FLinearColor(0.f, 0.f, 0.f, 0.7f * Alfa), Re * 1.14f, FLinearColor(0.f, 0.f, 0.f, 0.f));
	for (int32 k = 0; k < 6; ++k)
	{
		const float G = Gradi + 60.f * k;
		const FVector2D A = Raggio(G) * Re, B = Raggio(G + 60.f) * Re;
		const float Luce = float(FMath::Max(0.0, Raggio(G + 30.f) | Sole));
		const FLinearColor Fuori = Ferro(0.022f + 0.34f * Luce * Luce), Dentro = Ferro(0.055f + 0.62f * Luce * Luce);
		for (int32 j = 0; j < 8; ++j)
		{
			Quattro(L, C + FMath::Lerp(A, B, j / 8.f), Fuori, C + FMath::Lerp(A, B, (j + 1) / 8.f), Fuori, C + Raggio(G + 7.5f * (j + 1)) * Rc, Dentro, C + Raggio(G + 7.5f * j) * Rc, Dentro);
		}
		Tratto(L, C + A, C + B, 1.2f * S, Ferro(0.08f + 0.8f * Luce), Ferro(0.08f + 0.8f * Luce));
	}
	Tondo(0.f, Rc, 0.105f, 0.13f, 1.f);
	for (const float Q : { 0.94f, 0.80f, 0.66f, 0.54f }) { Cerchio(L, C, Rc * Q, 0.f, 360.f, 0.8f * S, Con(Latte, 0.055f * Alfa), 60); }
	// due riflessi a ventaglio, fermi mentre la testa gira: e quello che fa sembrare metallo il tornito
	for (const float Verso : { 236.f, 56.f })
	{
		for (int32 k = -6; k < 6; ++k)
		{
			auto Q = [&](int32 n) { return Con(Latte, 0.20f * Alfa * FMath::Square(1.f - FMath::Abs(n) / 6.f) * (Verso > 180.f ? 1.f : 0.45f)); };
			Tre(L, C, Con(Latte, 0.f), C + Raggio(Verso + 5.f * k) * Rc * 0.97f, Q(k), C + Raggio(Verso + 5.f * (k + 1)) * Rc * 0.97f, Q(k + 1));
		}
	}
	const float Rb = R * 0.285f;
	for (int32 k = 0; k < 6; ++k)
	{
		const float G = Gradi + 30.f + 60.f * k;
		const FVector2D A = Raggio(G), B = Raggio(G + 60.f);
		const float Luce = float(FMath::Max(0.0, -(Raggio(G + 30.f) | Sole)));
		Quattro(L, C + A * Rb, Ferro(0.03f + 0.42f * Luce), C + B * Rb, Ferro(0.03f + 0.42f * Luce), C + B * Rb * 0.80f, Ferro(0.012f + 0.16f * Luce), C + A * Rb * 0.80f, Ferro(0.012f + 0.16f * Luce));
		Tre(L, C, Ferro(0.010f), C + A * Rb * 0.80f, Ferro(0.018f), C + B * Rb * 0.80f, Ferro(0.018f));
		Tratto(L, C + A * Rb, C + B * Rb, 1.1f * S, Ferro(0.06f + 0.5f * Luce), Ferro(0.06f + 0.5f * Luce));
	}
	// il segno giallo: un tratto sulla testa e uno, fermo, sulla rondella. Allineati vuol dire stretto.
	auto Vernice = [&](float G, float Da, float A)
	{
		const FVector2D D = Raggio(G), N(-D.Y, D.X);
		const float Larghi[] = { 3.2f, 5.0f, 4.3f, 5.4f, 4.6f, 3.4f };
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector2D P = C + D * R * FMath::Lerp(Da, A, k / 5.f), Q = C + D * R * FMath::Lerp(Da, A, (k + 1) / 5.f);
			const FLinearColor Ca(0.86f, 0.60f, 0.03f, Alfa), Cb(0.96f, 0.74f, 0.08f, Alfa);
			Quattro(L, P + N * Larghi[k] * S, Ca, Q + N * Larghi[k + 1] * S, Ca, Q - N * Larghi[k + 1] * S, Cb, P - N * Larghi[k] * S, Cb);
		}
	};
	Vernice(Gradi - 90.f, 0.40f, 0.70f);
	Vernice(-90.f, 0.84f, 0.985f);
	Stendi(L);
	Girata(C, Gradi, [&]() { Scrivi(TEXT("8.8"), C.X - Largo(TEXT("8.8"), 9.f * S, TEXT("Bold")) / 2.f, C.Y + R * 0.365f, 9.f * S, Con(Latte, 0.42f * Alfa), TEXT("Bold")); });
}

void ACilindroHUD::Quadrante(ACilindroController& Regia, const FVector2D& C, float R, float S, float Passo, float Alfa)
{
	const float Ora = GetWorld()->GetRealTimeSeconds(), Parte = Regia.Partenza();
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	const float Colpo = Gioco ? Gioco->Battito : 0.f;
	// La lancetta indica davvero la riga scelta; quando si parte sale fino al rosso.
	float Vuole = 180.f;
	if (Regia.Voci.IsValidIndex(Regia.Scelta) && Regia.Voci[Regia.Scelta].Dove.bIsValid)
	{
		const FBox2D& B = Regia.Voci[Regia.Scelta].Dove;
		Vuole = FMath::RadiansToDegrees(FMath::Atan2(float((B.Min.Y + B.Max.Y) / 2.0 - C.Y), float(B.Max.X - C.X)));
		if (Vuole < 0.f) { Vuole += 360.f; }
	}
	if (Parte > 0.f) { Vuole = FMath::Lerp(Vuole, 103.f, FMath::Square(FMath::Min(1.f, Parte * 1.35f))); }
	Vuole += 1.2f * FMath::PerlinNoise1D(Ora * 1.7f) + (0.22f + 1.8f * Parte) * FMath::Sin(Ora * 61.f) - 9.f * Colpo;
	AngoloVia += ((Vuole - Angolo) * 190.f - AngoloVia * 16.f) * Passo;
	Angolo += AngoloVia * Passo;
	// Il bullone: un quarto di giro a ogni scelta, con un filo di rimbalzo in fondo.
	DadoVia += ((DadoVerso - Dado) * 270.f - DadoVia * 19.f) * Passo;
	Dado += DadoVia * Passo;
	if (Alfa <= 0.01f) { return; }

	// La ghiera gira di un quarto quando si cambia pagina.
	const float T = FMath::Clamp((Ora - MenuDa) / 0.85f, 0.f, 1.f);
	const float Ghiera = -90.f * FMath::Pow(1.f - T, 3.f) * (1.f + 1.6f * T);
	TArray<FCanvasUVTri> L;
	Corona(L, C, 0.f, Con(Notte, 0.70f * Alfa), R * 0.80f, Con(Notte, 0.56f * Alfa));
	Corona(L, C, R * 0.80f, Con(Notte, 0.56f * Alfa), R * 1.20f, Con(Notte, 0.f));
	Cerchio(L, C, R, 0.f, 360.f, 1.4f * S, Con(Latte, 0.32f * Alfa), 120);
	Cerchio(L, C, R * 0.80f, 0.f, 360.f, 1.f * S, Con(Latte, 0.12f * Alfa), 96);
	Cerchio(L, C, R * 1.035f, 97.f, 124.f, 4.f * S, Con(Rosso, (0.55f + 0.45f * Parte) * Alfa), 16);
	Cerchio(L, C, R * 1.075f, 150.f + Ghiera, 262.f + Ghiera, 0.9f * S, Con(Ambra, 0.30f * Alfa), 48);
	for (int32 k = 0; k < 120; ++k)
	{
		const float A = 3.f * k;
		const bool bGrande = k % 5 == 0, bScala = A >= 97.f && A <= 262.f;
		float Acceso = 0.f;
		if (bScala) { Acceso = A >= Angolo ? FMath::Lerp(0.30f, 1.f, FMath::Exp(-(A - Angolo) / 24.f)) : FMath::Exp(-FMath::Square((Angolo - A) / 3.5f)); }
		const FLinearColor Colore = FMath::Lerp(Con(bScala && A < 126.f ? Rosso : Latte, (bScala ? 0.34f : 0.14f) * Alfa), Con(A < 126.f ? Rosso : Ambra, Alfa), Acceso);
		const FVector2D D = Raggio(A + Ghiera);
		const float Fuori = R * (0.972f + 0.022f * Acceso * Colpo);
		Tratto(L, C + D * R * (bGrande ? 0.878f : 0.925f), C + D * Fuori, (bGrande ? 2.8f : 1.5f) * S, Colore, Colore);
	}
	// La scia, piu lunga quanto piu la lancetta corre.
	const float Scia = FMath::Clamp(AngoloVia * 0.05f, -40.f, 40.f);
	for (int32 k = 0; k < 12; ++k)
	{
		const FVector2D D0 = Raggio(Angolo - Scia * k / 12.f), D1 = Raggio(Angolo - Scia * (k + 1) / 12.f);
		const float Q0 = 0.26f * Alfa * (1.f - k / 12.f), Q1 = 0.26f * Alfa * (1.f - (k + 1) / 12.f);
		Quattro(L, C + D0 * R * 0.40f, Con(Ambra, 0.f), C + D0 * R * 0.95f, Con(Ambra, Q0), C + D1 * R * 0.95f, Con(Ambra, Q1), C + D1 * R * 0.40f, Con(Ambra, 0.f));
	}
	const FVector2D D = Raggio(Angolo), N(-D.Y, D.X);
	const FLinearColor Punta(1.f, 0.90f, 0.74f, Alfa);
	Quattro(L, C + D * R * 0.34f + N * 4.6f * S, Con(Ambra, 0.95f * Alfa), C + D * R * 0.97f + N * 0.8f * S, Punta, C + D * R * 0.97f - N * 0.8f * S, Punta, C + D * R * 0.34f - N * 4.6f * S, Con(FLinearColor(0.55f, 0.24f, 0.06f), 0.95f * Alfa));
	Tratto(L, C + D * R * 0.34f + N * 4.6f * S, C + D * R * 0.97f, 1.2f * S, Con(Ambra, 0.7f * Alfa), Punta);
	Tratto(L, C + D * R * 0.34f - N * 4.6f * S, C + D * R * 0.97f, 1.2f * S, Con(Ambra, 0.5f * Alfa), Punta);
	Stendi(L);
	const float Alone = (150.f + 60.f * Parte + 40.f * Colpo) * S;
	Disegna(Velo, C.X + D.X * R * 0.93f - Alone / 2.f, C.Y + D.Y * R * 0.93f - Alone / 2.f, Alone, Alone, 0.42f * Alfa, 0.f, Parte > 0.4f ? Rosso : Ambra);
	for (int32 k = 0; k <= 8; ++k)
	{
		const float A = 252.f - 17.5f * k;
		const FString Cifra = FString::FromInt(k);
		const FVector2D Q = C + Raggio(A + Ghiera * 0.4f) * R * 0.725f;
		const float Vicina = FMath::Exp(-FMath::Square((A - Angolo) / 11.f));
		Scrivi(Cifra, Q.X - Largo(Cifra, 14.f * S, TEXT("Light")) / 2.f, Q.Y - 14.f * S * 0.76f, 14.f * S, Con(FMath::Lerp(k >= 7 ? Rosso : Latte, k >= 7 ? Rosso : Ambra, Vicina), (0.34f + 0.66f * Vicina) * Alfa * T), TEXT("Light"));
	}
	Bullone(C, R * 0.305f, Dado, S, Alfa);

	// Sotto il bullone, cosa si trova dietro la riga scelta.
	FString Testa, Testo;
	Didascalia(Regia, Testa, Testo);
	const float Nuovo = FMath::Clamp((Ora - SceltaDa) / 0.35f, 0.f, 1.f) * Alfa * (1.f - Parte);
	Scrivi(Testa, C.X - Largo(Testa, 14.5f * S) / 2.f, C.Y + R * 0.375f, 14.5f * S, Con(Latte, Nuovo));
	Centrato(Testo, C.X, C.Y + R * 0.375f + 31.f * S, 292.f * S, 10.5f * S, Con(Fumo, Nuovo));
}

void ACilindroHUD::Didascalia(const ACilindroController& Regia, FString& Testa, FString& Testo) const
{
	if (!Regia.Voci.IsValidIndex(Regia.Scelta)) { return; }
	const FVoceMenu& V = Regia.Voci[Regia.Scelta];
	const bool bInizio = Regia.Menu == EMenu::Inizio;
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	auto Maiuscola = [](FString N) { if (!N.IsEmpty()) { N[0] = FChar::ToUpper(N[0]); } return N; };
	const int32 Luogo = bInizio ? Regia.Capitolo : FMath::Max(0, Schizzo::Numero(UGameplayStatics::GetCurrentLevelName(this)));
	switch (V.Azione)
	{
	case EAzione::Gioca:
		Testa = Maiuscola(Schizzo::Luoghi[Luogo].Nome);
		Testo = bInizio ? FString(Schizzo::Frase(Luogo)) : Gioco && !Gioco->Obiettivo.IsEmpty() ? Gioco->Obiettivo : FString(TEXT("Il motore ti aspetta."));
		break;
	case EAzione::Nuova: Testa = TEXT("Dall'inizio"); Testo = TEXT("Piove. L'ultima macchina della sera è già sul ponte."); break;
	case EAzione::Capitoli: Testa = FString::Printf(TEXT("%d luoghi"), Schizzo::Costruiti); Testo = TEXT("Tutta la strada, dal cofano alla coda."); break;
	case EAzione::Impostazioni: Testa = TEXT("Regolazioni"); Testo = TEXT("Volume, mouse, sottotitoli, schermo."); break;
	case EAzione::Suggerimenti: Testa = TEXT("Una dritta"); Testo = TEXT("Per quando non sai dove andare. Una alla volta."); break;
	case EAzione::Ricomincia: Testa = Maiuscola(Schizzo::Luoghi[Luogo].Nome); Testo = TEXT("Si riparte dall'ingresso di questo luogo."); break;
	case EAzione::MenuIniziale: Testa = TEXT("Torna in officina"); Testo = TEXT("Il gioco ricorda dove sei arrivato."); break;
	case EAzione::Esci: Testa = TEXT("Spegni la luce"); Testo = TEXT("Il rumore, però, resta qui."); break;
	default: break;
	}
}

// "A Quarter Turn": la Q e il dado del titolo, e ogni tanto fa il suo quarto di giro.
void ACilindroHUD::Insegna(float X, float Y, float Corpo, float Alfa)
{
	const float Ora = GetWorld()->GetRealTimeSeconds() / 5.5f, T = FMath::Clamp(FMath::Frac(Ora) * 5.5f / 0.75f, 0.f, 1.f);
	const float Gradi = 90.f * (FMath::FloorToFloat(Ora) + 1.f - FMath::Pow(1.f - T, 3.f) * (1.f - 1.4f * T));
	Scrivi(TEXT("A"), X, Y, Corpo, Con(Latte, Alfa), TEXT("Light"));
	const float Q = X + Largo(TEXT("A "), Corpo, TEXT("Light")), Lq = Largo(TEXT("Q"), Corpo, TEXT("Light"));
	const FVector2D Perno(Q + Lq / 2.f, Y + 0.770f * Corpo);
	Disegna(Velo, Perno.X - Corpo * 1.3f, Perno.Y - Corpo * 1.3f, Corpo * 2.6f, Corpo * 2.6f, 0.22f * Alfa, 0.f, Ambra);
	Girata(Perno, Gradi, [&]() { Scrivi(TEXT("Q"), Q, Y, Corpo, Con(Ambra, Alfa), TEXT("Light")); });
	Scrivi(TEXT("uarter Turn"), Q + Lq, Y, Corpo, Con(Latte, Alfa), TEXT("Light"));
}

void ACilindroHUD::Menu(ACilindroController& Regia, float W, float H, float S)
{
	const bool bInizio = Regia.Menu == EMenu::Inizio, bPrima = Regia.Pagina == EPagina::Principale;
	const float Ora = GetWorld()->GetRealTimeSeconds(), Passo = FMath::Clamp(Ora - MenuOra, 0.f, 0.05f), Parte = Regia.Partenza();
	const FVector2D Centro(W - 276.f * S, 402.f * S);
	const float Raggio_ = 300.f * S;
	const int32 Foglio = int32(Regia.Menu) * 10 + int32(Regia.Pagina);
	if (Foglio != PaginaPrima || Ora - MenuOra > 0.5f)
	{
		if (Ora - MenuOra > 0.5f) { Braci.Reset(); }
		PaginaPrima = Foglio;
		MenuDa = SceltaDa = Ora;
		SceltaPrima = -1;
		Accese.Reset();
		DadoVerso += 90.f;
		if (bPrima) { Favilla(Centro, 34, S); }
	}
	MenuOra = Ora;
	Regia.AggiornaMouse();
	if (SceltaPrima != Regia.Scelta)
	{
		if (SceltaPrima >= 0) { DadoVerso += Regia.Scelta > SceltaPrima ? 90.f : -90.f; SceltaDa = Ora; }
		SceltaPrima = Regia.Scelta;
	}
	if (Regia.ClicQuando > ClicVisto) { ClicVisto = Regia.ClicQuando; Favilla(Regia.ClicDove, 30, S); }
	if (Parte > 0.05f && Parte < 0.8f) { Favilla(Centro + Raggio(Angolo) * Raggio_, 3, S * 1.3f); }
	const float Entra = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((Ora - MenuDa) / 0.5f, 0.f, 1.f), 3.f) * (1.f - FMath::SmoothStep(0.05f, 0.5f, Parte));
	Ombra = FMath::FInterpTo(Ombra, bPrima ? (bInizio ? 0.06f : 0.46f) : 0.82f, Passo, 6.f);
	GrandeAlfa = FMath::FInterpTo(GrandeAlfa, bPrima ? 1.f : Regia.Pagina == EPagina::Impostazioni ? 0.10f : 0.f, Passo, 8.f);

	// Il buio sta dalla parte delle scritte: a destra si vede l'officina, o il punto in cui ci si e fermati.
	TArray<FCanvasUVTri> L;
	auto Colonna = [&](float X0, float A0, float X1, float A1) { Quattro(L, FVector2D(X0, 0.f), Con(Notte, A0), FVector2D(X1, 0.f), Con(Notte, A1), FVector2D(X1, H), Con(Notte, A1), FVector2D(X0, H), Con(Notte, A0)); };
	Colonna(0.f, 0.94f, W * 0.20f, 0.90f);
	Colonna(W * 0.20f, 0.90f, W * 0.40f, FMath::Lerp(0.52f, 0.90f, Ombra));
	Colonna(W * 0.40f, FMath::Lerp(0.52f, 0.90f, Ombra), W * 0.62f, Ombra);
	Colonna(W * 0.62f, Ombra, W, Ombra);
	Quattro(L, FVector2D(0.f, H * 0.70f), Con(Notte, 0.f), FVector2D(W, H * 0.70f), Con(Notte, 0.f), FVector2D(W, H), Con(Notte, 0.82f), FVector2D(0.f, H), Con(Notte, 0.82f));
	Quattro(L, FVector2D(0.f, 0.f), Con(Notte, 0.6f), FVector2D(W, 0.f), Con(Notte, 0.6f), FVector2D(W, H * 0.18f), Con(Notte, 0.f), FVector2D(0.f, H * 0.18f), Con(Notte, 0.f));
	Stendi(L);
	// Una lama di luce attraversa lo schermo quando si cambia pagina.
	const float Lama = FMath::Clamp((Ora - MenuDa) / 0.9f, 0.f, 1.f);
	Disegna(Velo, FMath::Lerp(-W * 0.45f, W * 0.95f, Lama), -H * 0.35f, W * 0.55f, H * 1.7f, 0.20f * FMath::Sin(Lama * PI), 0.f, Ambra);

	AggiornaBraci(Passo, W, H, S, 1.f - Parte);
	Quadrante(Regia, Centro, Raggio_, S, Passo, GrandeAlfa * FMath::Clamp((Ora - MenuDa) / 0.3f, 0.f, 1.f));

	const float X = 104.f * S, Alto = 92.f * S;
	DrawRect(Con(Ambra, Entra), X - 26.f * S, Alto, 3.f * S, 128.f * S * Entra);
	Scrivi(TEXT("SERRA GARAGE"), X, Alto - 2.f * S, 10.f * S, Con(Ambra, Entra), TEXT("Bold"), 4.f * S);
	const TCHAR* Titolo = Regia.Pagina == EPagina::Capitoli ? TEXT("Capitoli") : Regia.Pagina == EPagina::Impostazioni ? TEXT("Impostazioni") : Regia.Pagina == EPagina::Suggerimenti ? TEXT("Suggerimenti") : TEXT("In pausa");
	const float Entrata = X - 3.f * S - (1.f - Entra) * 30.f * S;
	if (bInizio && bPrima) { Insegna(Entrata, Alto + 14.f * S, 54.f * S, Entra); }
	else { Scrivi(Titolo, Entrata, Alto + 18.f * S, 50.f * S, Con(Latte, Entra), TEXT("Light")); }
	const int32 Qui = FMath::Clamp(Regia.Voci.IsValidIndex(Regia.Scelta) && Regia.Voci[Regia.Scelta].Azione == EAzione::Apri ? Regia.Voci[Regia.Scelta].Numero : Regia.Capitolo, 0, Schizzo::Costruiti - 1);
	const FString Sotto = Regia.Pagina == EPagina::Capitoli ? FString(Schizzo::Frase(Qui)) : bInizio && Regia.bContinua ? FString(TEXT("Fin qui, per ora. Il resto della strada è in costruzione.")) : bPrima && bInizio ? FString(TEXT("Un quarto di giro. Un rumore da niente."))
		: Regia.Pagina == EPagina::Suggerimenti ? FString(TEXT("Uno per volta, quando servono.")) : !bInizio && bPrima ? FString(Schizzo::Frase(FMath::Max(0, Schizzo::Numero(UGameplayStatics::GetCurrentLevelName(this))))) : FString(TEXT("Si salvano da sole."));
	Scrivi(Sotto, X, Alto + 102.f * S, 14.f * S, Con(Fumo, Entra), TEXT("Italic"));

	const float Righe_ = Alto + 186.f * S;
	if (Regia.Pagina == EPagina::Capitoli)
	{
		Strada(Regia, FVector2D(W - 700.f * S, 66.f * S), 610.f * S, S, Passo, Entra);
		Capitoli(Regia, X, Righe_ - 18.f * S, S, Passo);
	}
	else { Righe(Regia, X, Righe_, S, Passo, Centro, Raggio_); }
	if (Regia.Pagina == EPagina::Suggerimenti) { Suggerimenti(W * 0.50f, Righe_ - 6.f * S, W * 0.42f, S); }
	if (Regia.Pagina == EPagina::Impostazioni) { Comandi(W * 0.62f, Righe_ - 6.f * S, S); }

	Scrivi(TEXT("di Alessandro Fina"), X, H - 58.f * S, 9.5f * S, Con(Fumo, 0.9f * Entra));
	const FString Guida = TEXT("Mouse o frecce per scegliere   ·   Clic o Invio per confermare   ·   Esc per tornare");
	Scrivi(Guida, W - 60.f * S - Largo(Guida, 9.5f * S), H - 58.f * S, 9.5f * S, Con(Fumo, 0.9f * Entra));

	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	if (Gioco && Gioco->Fulmine > 0.02f) { DrawRect(FLinearColor(0.62f, 0.76f, 1.f, 0.10f * Gioco->Fulmine), 0.f, 0.f, W, H); }
	if (Parte > 0.f)
	{
		DrawRect(Con(FLinearColor(1.f, 0.72f, 0.40f), 0.5f * FMath::Exp(-FMath::Square((Parte - 0.62f) / 0.09f))), 0.f, 0.f, W, H);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, FMath::SmoothStep(0.60f, 0.92f, Parte)), 0.f, 0.f, W, H);
	}
}

void ACilindroHUD::Righe(ACilindroController& Regia, float X, float Y, float S, float Passo, const FVector2D& Centro, float Raggio_)
{
	Accese.SetNumZeroed(Regia.Voci.Num());
	const float Ora = GetWorld()->GetRealTimeSeconds(), Parte = Regia.Partenza();
	const bool bOpzioni = Regia.Pagina == EPagina::Impostazioni, bPrima = Regia.Pagina == EPagina::Principale;
	const float Alta = (Regia.Voci.Num() > 6 ? 52.f : 60.f) * S, Lunga = (bOpzioni ? 620.f : 540.f) * S;
	for (int32 k = 0; k < Regia.Voci.Num(); ++k, Y += Alta)
	{
		FVoceMenu& V = Regia.Voci[k];
		float& Luce = Accese[k];
		Luce = FMath::FInterpTo(Luce, k == Regia.Scelta ? 1.f : 0.f, Passo, 13.f);
		if (bOpzioni && V.Azione == EAzione::Indietro) { Y += 22.f * S; }
		V.Dove = FBox2D(FVector2D(X - 26.f * S, Y), FVector2D(X + Lunga, Y + Alta));
		// Le righe entrano una dopo l'altra, e quando si parte se ne vanno tutte tranne quella scelta.
		const float E = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((Ora - MenuDa - 0.055f * k) / 0.45f, 0.f, 1.f), 3.f) * (1.f - FMath::SmoothStep(0.f, k == Regia.Scelta ? 0.75f : 0.25f, Parte));
		const float Sx = X - 26.f * S - (1.f - E) * 60.f * S, Mezzo = Y + Alta / 2.f, L_ = Luce * E;
		TArray<FCanvasUVTri> L;
		Quattro(L, FVector2D(Sx, Y + 4.f * S), Con(Ambra, 0.34f * L_), FVector2D(Sx + Lunga * 0.92f, Y + 4.f * S), Con(Ambra, 0.f), FVector2D(Sx + Lunga * 0.92f, Y + Alta - 4.f * S), Con(Ambra, 0.f), FVector2D(Sx, Y + Alta - 4.f * S), Con(Ambra, 0.22f * L_));
		const float G = FMath::Frac(Ora * 0.42f), Px = Sx + Lunga * 0.85f * G, Pl = 90.f * S;
		const FLinearColor Riflesso = Con(FLinearColor(1.f, 0.86f, 0.62f), 0.26f * L_ * FMath::Sin(G * PI)), Niente = Con(Riflesso, 0.f);
		const float Su = Y + 4.f * S, Giu_ = Y + Alta - 4.f * S, Pende = 18.f * S;
		Quattro(L, FVector2D(FMath::Max(Sx, Px - Pl + Pende), Su), Niente, FVector2D(Px + Pende, Su), Riflesso, FVector2D(Px, Giu_), Riflesso, FVector2D(FMath::Max(Sx, Px - Pl), Giu_), Niente);
		Quattro(L, FVector2D(Px + Pende, Su), Riflesso, FVector2D(Px + Pl * 0.4f + Pende, Su), Niente, FVector2D(Px + Pl * 0.4f, Giu_), Niente, FVector2D(Px, Giu_), Riflesso);
		Stendi(L);
		DrawRect(Con(Ambra, L_), Sx, Y + 4.f * S, (3.f + 2.f * Luce) * S, Alta - 8.f * S);
		const float Corpo = (bOpzioni ? 17.f : FMath::Lerp(22.f, 27.f, Luce)) * S, Qui = Sx + 26.f * S + 14.f * S * Luce;
		const float Testo_ = Scrivi(V.Testo, Qui, Mezzo - Corpo * 0.92f, Corpo, FMath::Lerp(Con(Latte, 0.62f * E), Con(FLinearColor(1.f, 0.97f, 0.92f), E), Luce), Luce > 0.5f ? TEXT("Regular") : TEXT("Light"));
		float Fine = Qui + Testo_;
		if (V.Valore >= 0.f)
		{
			// Venti tacche come sul quadrante, le ultime rosse.
			const float Da = X + 290.f * S, Larga = 230.f * S;
			V.Barra = FBox2D(FVector2D(Da, Y), FVector2D(Da + Larga, Y + Alta));
			for (int32 i = 0; i < 20; ++i)
			{
				const bool bPiena = (i + 0.5f) / 20.f < V.Valore;
				const float Alza = (12.f + 10.f * i / 19.f) * S;
				DrawRect(bPiena ? (i > 16 ? FLinearColor(0.9f, 0.16f, 0.06f, 0.95f * E) : Con(Ambra, (0.75f + 0.25f * Luce) * E)) : Con(Fumo, 0.28f * E), Da + Larga * i / 20.f, Mezzo + 11.f * S - Alza, Larga / 20.f - 4.f * S, Alza);
			}
			Scrivi(V.Nota, Da + Larga + 18.f * S, Mezzo - 11.f * S, 12.f * S, Con(Latte, (0.6f + 0.4f * Luce) * E));
		}
		else if (!V.Nota.IsEmpty() && bOpzioni) { Scrivi(V.Nota, X + 290.f * S, Mezzo - 15.f * S, 16.f * S, Con(FMath::Lerp(Latte, Ambra, Luce), (0.7f + 0.3f * Luce) * E)); }
		else if (!V.Nota.IsEmpty()) { Fine += 20.f * S + Scrivi(V.Nota, Fine + 20.f * S, Mezzo - 7.f * S, 11.f * S, Con(Fumo, (0.5f + 0.5f * Luce) * E)); }
		// Come nei disegni tecnici: una linea di richiamo porta dalla riga alla lancetta.
		if (bPrima && L_ > 0.05f)
		{
			const FVector2D Tacca = Centro + Raggio(Angolo) * Raggio_ * 1.045f, Da_(Fine + 20.f * S, Mezzo + 2.f * S);
			const FVector2D Gomito(FMath::Max(Da_.X, Tacca.X - 46.f * S), Da_.Y);
			const float Corre = FMath::Clamp((Ora - SceltaDa) / 0.28f, 0.f, 1.f);
			Tratto(L, Da_, FMath::Lerp(Da_, Gomito, Corre), 1.3f * S, Con(Ambra, 0.15f * L_), Con(Ambra, 0.85f * L_));
			if (Corre >= 1.f) { Tratto(L, Gomito, Tacca, 1.3f * S, Con(Ambra, 0.85f * L_), Con(Ambra, 0.85f * L_)); }
			Tratto(L, Da_ - FVector2D(0.f, 5.f * S), Da_ + FVector2D(0.f, 5.f * S), 1.3f * S, Con(Ambra, 0.8f * L_), Con(Ambra, 0.8f * L_));
			Stendi(L);
			if (Corre >= 1.f) { Disegna(PuntoTondo, Tacca.X - 6.f * S, Tacca.Y - 6.f * S, 12.f * S, 12.f * S, L_, 0.f, Ambra); }
		}
	}
}

// L'auto disegnata di fianco, con tutta la strada: ogni punto e un luogo, quello scelto pulsa.
void ACilindroHUD::Strada(ACilindroController& Regia, const FVector2D& O, float Lato, float S, float Passo, float Alfa)
{
	const float Ora = GetWorld()->GetRealTimeSeconds(), Eta = Ora - MenuDa;
	auto Qui = [&](const FVector2f& P) { return O + FVector2D(P.X, P.Y) * Lato; };
	TArray<FCanvasUVTri> L;
	const TArray<Schizzo::FTratto>& Tratti = Schizzo::Auto();
	const float Fatto = FMath::Clamp(Eta / 1.1f, 0.f, 1.f) * (Tratti.Num() + 3.f);
	for (int32 i = 0; i < Tratti.Num(); ++i)
	{
		const Schizzo::FTratto& R = Tratti[i];
		const float Quanto = FMath::Clamp((Fatto - i) / 3.f, 0.f, 1.f);
		const FLinearColor C = Con(Latte, Alfa * (R.Peso < 0.7f ? 0.24f : 0.62f));
		const int32 Passi = R.Tondo > 0.f ? 40 : (R.Punti.Num() - 1) * 7;
		FVector2D Prima = FVector2D::ZeroVector;
		for (int32 k = 0; k <= FMath::RoundToInt(Passi * Quanto) && Quanto > 0.f; ++k)
		{
			FVector2f P;
			if (R.Tondo > 0.f) { const float G = 2.f * PI * k / Passi; P = R.Punti[0] + FVector2f(FMath::Cos(G), FMath::Sin(G)) * R.Tondo; }
			else
			{
				const int32 n = FMath::Min(k / 7, R.Punti.Num() - 2);
				const FVector2f P1 = R.Punti[n], P2 = R.Punti[n + 1], P0 = n > 0 ? R.Punti[n - 1] : P1, P3 = n + 2 < R.Punti.Num() ? R.Punti[n + 2] : P2;
				const float F = k / 7.f - n;
				P = R.Peso < 0.7f ? FMath::Lerp(P1, P2, F) : FMath::CubicInterp(P1, (P2 - P0) * 0.42f, P2, (P3 - P1) * 0.42f, F);
			}
			const FVector2D Adesso_ = Qui(P);
			if (k > 0) { Tratto(L, Prima, Adesso_, R.Peso * 1.1f * S, C, C); }
			Prima = Adesso_;
		}
	}
	const float Strade = FMath::Clamp((Eta - 0.5f) / 1.0f, 0.f, 1.f) * (Schizzo::Costruiti - 1);
	auto Posto_ = [&](int32 k) { return FVector2f(Schizzo::Luoghi[k].X, Schizzo::Luoghi[k].Y); };
	auto Arco = [&](int32 k, float F)
	{
		const FVector2f A = Posto_(k), B = Posto_(k + 1), M = (A + B) / 2.f - FVector2f(0.f, 0.02f + 0.20f * FVector2f::Distance(A, B));
		return FMath::Lerp(FMath::Lerp(A, M, F), FMath::Lerp(M, B, F), F);
	};
	for (int32 k = 0; k + 1 < Schizzo::Costruiti; ++k)
	{
		const FLinearColor C = k < Regia.Capitolo ? Con(Ambra, 0.65f * Alfa) : Con(Fumo, 0.30f * Alfa);
		const int32 Punte = FMath::Clamp(FMath::RoundToInt(FVector2f::Distance(Posto_(k), Posto_(k + 1)) * 70.f), 5, 26);
		for (int32 n = 0; n < Punte; ++n) { if (k + (n + 0.6f) / Punte < Strade) { Tratto(L, Qui(Arco(k, float(n) / Punte)), Qui(Arco(k, (n + 0.6f) / Punte)), 1.5f * S, C, C); } }
	}
	// Una luce percorre la strada fatta fin qui.
	if (Regia.Capitolo > 0)
	{
		const float T = FMath::Fmod(Ora * 1.4f, float(Regia.Capitolo)), F = FMath::Frac(T);
		const FVector2D P = Qui(Arco(FMath::FloorToInt(T), F));
		Corona(L, P, 0.f, Con(FLinearColor(1.f, 0.85f, 0.6f), Alfa), 9.f * S, Con(Ambra, 0.f), 0.f, 360.f, 20);
	}
	const int32 Scelto = Regia.Voci.IsValidIndex(Regia.Scelta) && Regia.Voci[Regia.Scelta].Azione == EAzione::Apri ? Regia.Voci[Regia.Scelta].Numero : -1;
	for (int32 k = 0; k < Schizzo::Costruiti; ++k)
	{
		const float Nasce = FMath::Clamp((Eta - 0.35f - 0.035f * k) / 0.25f, 0.f, 1.f);
		const FLinearColor C = k <= Regia.Capitolo ? Ambra : Fumo;
		Corona(L, Qui(Posto_(k)), 0.f, Con(C, Alfa * Nasce), 3.6f * S, Con(C, Alfa * Nasce), 0.f, 360.f, 16);
	}
	if (Scelto >= 0)
	{
		const FVector2D Vuole = Qui(Posto_(Scelto));
		Segnale = Eta < 0.1f ? Vuole : FMath::Vector2DInterpTo(Segnale, Vuole, Passo, 10.f);
		for (int32 n = 0; n < 3; ++n)
		{
			const float F = FMath::Frac(Ora * 0.65f + n / 3.f);
			Cerchio(L, Segnale, (6.f + 30.f * F) * S, 0.f, 360.f, 1.6f * S, Con(Ambra, Alfa * 0.8f * FMath::Square(1.f - F)), 40);
		}
		// il mirino: quattro tacche che girano di un quarto a ogni scelta
		for (int32 n = 0; n < 4; ++n) { const FVector2D D = Raggio(Dado + 90.f * n); Tratto(L, Segnale + D * 13.f * S, Segnale + D * 21.f * S, 2.f * S, Con(Latte, Alfa), Con(Latte, Alfa)); }
	}
	Stendi(L);
	if (Scelto >= 0) { Disegna(Velo, Segnale.X - 60.f * S, Segnale.Y - 60.f * S, 120.f * S, 120.f * S, 0.45f * Alfa, 0.f, Ambra); }
}

void ACilindroHUD::Capitoli(ACilindroController& Regia, float X, float Y, float S, float Passo)
{
	const FString Raccolta = FString::Printf(TEXT("RICORDI TROVATI  %d DI %d"), FMath::CountBits(static_cast<uint64>(ACapitoloGameMode::RicordiTrovati())), Ricordi::Quanti);
	Scrivi(Raccolta, X - 26.f * S, Y - 22.f * S, 7.f * S, Con(Ambra, 0.9f), TEXT("Bold"), 2.f * S);
	Accese.SetNumZeroed(Regia.Voci.Num());
	const float Ora = GetWorld()->GetRealTimeSeconds(), Parte = Regia.Partenza();
	// Piu capitoli, righe piu basse: l'ultima non deve finire sulle scritte in fondo.
	const int32 File_ = FMath::Max(1, (Regia.Voci.Num() + 2) / 3);
	const float Vuoto = FMath::Min(10.f, 60.f / File_) * S, Alta = FMath::Min(54.f * S, 392.f * S / File_ - Vuoto), Giu = (Alta - 54.f * S) / 2.f, Larga = 372.f * S;
	for (int32 k = 0; k < Regia.Voci.Num(); ++k)
	{
		FVoceMenu& V = Regia.Voci[k];
		float& Luce = Accese[k];
		Luce = FMath::FInterpTo(Luce, k == Regia.Scelta ? 1.f : 0.f, Passo, 14.f);
		const float E = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((Ora - MenuDa - 0.022f * k) / 0.4f, 0.f, 1.f), 3.f) * (1.f - FMath::SmoothStep(0.f, k == Regia.Scelta ? 0.8f : 0.3f, Parte));
		const float Qx = X - 26.f * S + (k % 3) * (Larga + Vuoto), Qy = Y + (k / 3) * (Alta + Vuoto) + (1.f - E) * 26.f * S;
		V.Dove = FBox2D(FVector2D(Qx, Qy), FVector2D(Qx + Larga, Qy + Alta));
		const bool bLuogo = V.Azione == EAzione::Apri, bFatto = bLuogo && V.Numero <= Regia.Capitolo;
		TArray<FCanvasUVTri> L;
		const FLinearColor Sx = FMath::Lerp(FLinearColor(0.055f, 0.046f, 0.039f, 0.80f * E), FLinearColor(0.42f, 0.22f, 0.07f, 0.95f * E), Luce), Dx = FMath::Lerp(FLinearColor(0.030f, 0.026f, 0.023f, 0.62f * E), FLinearColor(0.12f, 0.065f, 0.025f, 0.86f * E), Luce);
		Quattro(L, FVector2D(Qx, Qy), Sx, FVector2D(Qx + Larga, Qy), Dx, FVector2D(Qx + Larga, Qy + Alta), Dx, FVector2D(Qx, Qy + Alta), Sx);
		const float G = FMath::Frac(Ora * 0.55f), Px = Qx + Larga * G;
		const FLinearColor Riflesso = Con(FLinearColor(1.f, 0.86f, 0.62f), 0.24f * Luce * E * FMath::Sin(G * PI)), Niente = Con(Riflesso, 0.f);
		Quattro(L, FVector2D(FMath::Max(Qx, Px - 80.f * S), Qy), Niente, FVector2D(Px, Qy), Riflesso, FVector2D(Px, Qy + Alta), Riflesso, FVector2D(FMath::Max(Qx, Px - 80.f * S), Qy + Alta), Niente);
		Stendi(L);
		DrawRect(Con(bFatto ? Ambra : Fumo, (0.25f + 0.75f * Luce) * E), Qx, Qy, (3.f + 2.f * Luce) * S, Alta);
		if (bLuogo) { Scrivi(V.Nota, Qx + 20.f * S, Qy + Giu + 11.f * S, 20.f * S, Con(FMath::Lerp(Fumo, Ambra, Luce), (0.6f + 0.4f * Luce) * E), TEXT("Light")); }
		FString Nome = V.Testo;
		if (!Nome.IsEmpty()) { Nome[0] = FChar::ToUpper(Nome[0]); }
		Scrivi(Nome, Qx + (bLuogo ? 78.f : 22.f) * S + 6.f * S * Luce, Qy + Giu + 16.f * S, 13.f * S, Con(Latte, (0.72f + 0.28f * Luce) * E));
		if (bLuogo)
		{
			// Un foglietto accanto ai luoghi in cui il ricordo e stato trovato.
			const int32 Suo = Ricordi::Numero(Schizzo::Luoghi[FMath::Clamp(V.Numero, 0, UE_ARRAY_COUNT(Schizzo::Luoghi) - 1)].Mappa);
			if (Suo != INDEX_NONE && ((ACapitoloGameMode::RicordiTrovati() >> Suo) & 1))
			{
				const FVector2D O(Qx + Larga - 82.f * S, Qy + Alta / 2.f);
				const FLinearColor Carta(0.80f, 0.72f, 0.57f, 0.9f * E);
				TArray<FCanvasUVTri> F;
				Quattro(F, O + FVector2D(-6.f, -7.f) * S, Carta, O + FVector2D(6.f, -5.f) * S, Carta, O + FVector2D(5.f, 7.f) * S, Con(Carta, 0.7f * E), O + FVector2D(-7.f, 6.f) * S, Con(Carta, 0.7f * E));
				Stendi(F);
			}
		}
		if (bLuogo && k == Regia.Capitolo) { Scrivi(TEXT("SEI QUI"), Qx + Larga - 62.f * S, Qy + Giu + 20.f * S, 7.f * S, Con(Ambra, E), TEXT("Bold"), 2.f * S); }
	}
}

// Come Paragrafo, ma ogni riga sta al centro.
void ACilindroHUD::Centrato(const FString& Testo, float Mezzo, float Y, float Largo_, float Corpo, const FLinearColor& Colore)
{
	TArray<FString> Parole;
	Testo.ParseIntoArray(Parole, TEXT(" "));
	FString Riga;
	auto Posa = [&]() { Scrivi(Riga, Mezzo - Largo(Riga, Corpo) / 2.f, Y, Corpo, Colore); Y += Corpo * 1.95f; };
	for (const FString& P : Parole)
	{
		const FString Prova = Riga.IsEmpty() ? P : Riga + TEXT(" ") + P;
		if (!Riga.IsEmpty() && Largo(Prova, Corpo) > Largo_) { Posa(); Riga = P; }
		else { Riga = Prova; }
	}
	if (!Riga.IsEmpty()) { Posa(); }
}

// Scrive andando a capo tra una parola e l'altra. Risponde dove finisce.
float ACilindroHUD::Paragrafo(const FString& Testo, float X, float Y, float Largo_, float Corpo, const FLinearColor& Colore, const TCHAR* Peso)
{
	TArray<FString> Parole;
	Testo.ParseIntoArray(Parole, TEXT(" "));
	FString Riga;
	for (const FString& P : Parole)
	{
		const FString Prova = Riga.IsEmpty() ? P : Riga + TEXT(" ") + P;
		if (!Riga.IsEmpty() && Largo(Prova, Corpo) > Largo_) { Scrivi(Riga, X, Y, Corpo, Colore, Peso); Y += Corpo * 1.95f; Riga = P; }
		else { Riga = Prova; }
	}
	if (!Riga.IsEmpty()) { Scrivi(Riga, X, Y, Corpo, Colore, Peso); Y += Corpo * 1.95f; }
	return Y;
}

void ACilindroHUD::Suggerimenti(float X, float Y, float Largo_, float S)
{
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	if (!Gioco) { return; }
	Scrivi(TEXT("ADESSO"), X, Y, 9.f * S, Ambra, TEXT("Bold"), 3.4f * S);
	Y = Paragrafo(Gioco->Obiettivo.IsEmpty() ? FString(TEXT("Guarda cosa succede")) : Gioco->Obiettivo, X, Y + 24.f * S, Largo_, 21.f * S, Latte, TEXT("Light")) + 22.f * S;
	for (int32 k = 0; k < Gioco->AiutiVisti() && k < Gioco->Aiuti().Num(); ++k)
	{
		const float Da = Y;
		Y = Paragrafo(Gioco->Aiuti()[k], X + 22.f * S, Y, Largo_ - 22.f * S, 13.f * S, Con(Latte, 0.88f));
		DrawRect(Con(Ambra, 0.85f), X, Da + 2.f * S, 2.f * S, Y - Da - 8.f * S);
		Y += 16.f * S;
	}
	if (!Gioco->Aiuti().Num()) { Scrivi(TEXT("Qui non serve: vai avanti."), X, Y, 13.f * S, Con(Fumo, 1.f)); }
}

void ACilindroHUD::Comandi(float X, float Y, float S)
{
	Scrivi(TEXT("COMANDI"), X, Y, 9.f * S, Ambra, TEXT("Bold"), 3.4f * S);
	Y += 32.f * S;
	const TCHAR* Tasti[][2] = { { TEXT("W A S D"), TEXT("Camminare") }, { TEXT("Spazio"), TEXT("Saltare, anche due volte") }, { TEXT("Maiusc"), TEXT("Scattare") }, { TEXT("Ctrl"), TEXT("Passo piano") }, { TEXT("E"), TEXT("Tieni premuto per toccare e riparare") }, { TEXT("F"), TEXT("Torcia") } };
	for (const auto& T : Tasti)
	{
		DrawRect(Con(Fumo, 0.16f), X, Y + 34.f * S, 430.f * S, 1.f);
		Scrivi(T[0], X, Y + 6.f * S, 12.f * S, Latte);
		Scrivi(T[1], X + 120.f * S, Y + 6.f * S, 12.f * S, Con(Fumo, 1.f));
		Y += 40.f * S;
	}
}

void ACilindroHUD::Invito(const ACapitoloGameMode& Gioco, float W, float H, float S, float Delta)
{
	const int32 Ora = Gioco.InvitoAttivo;
	if (Ora < 0 && Ultimo >= 0 && Presenza > 0.3f && Giri > 0.93f) { Compiuto = 0.f; }
	if (Ora >= 0)
	{
		const FVector Vista = Project(Gioco.DovePunto(Ora), false);
		FVector2D Mira(W / 2.f + 150.f * S, H * 0.52f);
		if (Vista.Z > 0.f) { Mira = FVector2D(FMath::Clamp(Vista.X + 120.f * S, W * 0.25f, W * 0.70f), FMath::Clamp(Vista.Y - 10.f * S, H * 0.28f, H * 0.70f)); }
		Posto = Presenza < 0.02f || Ora != Ultimo ? Mira : FMath::Vector2DInterpTo(Posto, Mira, Delta, 14.f);
		if (Ora != Ultimo) { Giri = 0.f; Compiuto = 1.f; }
		Voce = Gioco.Suggerimento;
		Giri = FMath::FInterpTo(Giri, FMath::Min(1.f, Gioco.AvanzamentoRiparazione), Delta, 18.f);
	}
	Ultimo = Ora;
	Presenza = FMath::FInterpTo(Presenza, Ora >= 0 ? 1.f : 0.f, Delta, Ora >= 0 ? 7.f : 12.f);
	if (Compiuto < 1.f)
	{
		Compiuto = FMath::Min(1.f, Compiuto + Delta / 0.55f);
		const float Largo_ = 92.f * S * (1.f + 0.55f * FMath::InterpEaseOut(0.f, 1.f, Compiuto, 3.f));
		Disegna(Contagiri, Posto.X - Largo_ / 2.f, Posto.Y - Largo_ / 2.f, Largo_, Largo_, FMath::Square(1.f - Compiuto), 1.f);
		return;
	}
	if (Presenza < 0.02f) { return; }
	// Verso la zona rossa vibra, come un motore tirato.
	const bool bPreme = Giri > 0.002f;
	const float Trema = FMath::Square(Giri) * 1.6f * S;
	const float Tempo = GetWorld()->GetTimeSeconds();
	const FVector2D Qui = Posto + FVector2D(FMath::Sin(Tempo * 71.f), FMath::Cos(Tempo * 83.f)) * Trema;
	const float Lato = 92.f * S * (0.86f + 0.14f * Presenza);
	Disegna(Velo, Qui.X - 90.f * S, Qui.Y - 80.f * S, 430.f * S, 160.f * S, 0.38f * Presenza, 0.f, FLinearColor::Black);
	Disegna(Contagiri, Qui.X - Lato / 2.f, Qui.Y - Lato / 2.f, Lato, Lato, Presenza, Giri);
	const float Corpo = 21.f * S;
	Scrivi(TEXT("E"), Qui.X - Largo(TEXT("E"), Corpo) / 2.f, Qui.Y - Corpo * 0.82f, Corpo, Con(Latte, Presenza));
	const float X = Qui.X + 62.f * S;
	Scrivi(Voce, X, Qui.Y - 19.f * S, 16.f * S, Con(Latte, Presenza));
	Scrivi(bPreme ? TEXT("ANCORA") : TEXT("TIENI PREMUTO"), X + 1.f * S, Qui.Y + 9.f * S, 7.5f * S, Con(bPreme ? Ambra : Fumo, Presenza), TEXT("Bold"), 2.2f * S);
}

void ACilindroHUD::Penna(const FVector2D& Da, const FVector2D& A, float Peso, const FLinearColor& Colore)
{
	for (const auto& [Largo_, Alfa] : { TPair<float, float>(Peso + 1.8f, 0.22f), TPair<float, float>(Peso, 0.9f) })
	{
		FCanvasLineItem Linea(Da, A);
		Linea.LineThickness = Largo_;
		Linea.BlendMode = SE_BLEND_Translucent;
		Linea.SetColor(Con(Colore, Colore.A * Alfa));
		Canvas->DrawItem(Linea);
	}
}

// L'auto vista di fianco, disegnata a mano; una linea d'inchiostro ambra va da dove si era a dove si arriva.
void ACilindroHUD::DisegnaSchizzo(const ACapitoloGameMode& Gioco, float W, float H, float S)
{
	const float T = Gioco.SchizzoTempo, Alfa = Gioco.SchizzoAlfa;
	const Schizzo::FLuogo* Da = Schizzo::Trova(Gioco.SchizzoDa);
	const Schizzo::FLuogo* A = Schizzo::Trova(Gioco.SchizzoA);
	if (Alfa <= 0.01f) { return; }
	const float Lato = 860.f * S;
	const FVector2D Origine((W - Lato) / 2.f, H * 0.33f);
	// Il tratto trema appena e cambia sei volte al secondo, come un disegno rifatto a mano; da finito sta fermo.
	const int32 Posa = FMath::FloorToInt(FMath::Min(T, 2.9f) * 6.f);
	auto Posto_ = [&](const FVector2f& P, int32 Seme)
	{
		const float K = P.X * 9.f + Seme * 3.1f, Q = P.Y * 9.f + Posa * 1.7f;
		return Origine + FVector2D(P.X + 0.0016f * FMath::PerlinNoise2D(FVector2D(K, Q)), P.Y + 0.0016f * FMath::PerlinNoise2D(FVector2D(K + 40.f, Q))) * Lato;
	};
	const TArray<Schizzo::FTratto>& Tratti = Schizzo::Auto();
	const float Fatto = FMath::Clamp(T / 1.5f, 0.f, 1.f) * (Tratti.Num() + 3.f); // un tratto dopo l'altro, un po' sovrapposti
	for (int32 i = 0; i < Tratti.Num(); ++i)
	{
		const Schizzo::FTratto& R = Tratti[i];
		const float Quanto = FMath::Clamp((Fatto - i) / 3.f, 0.f, 1.f);
		if (Quanto <= 0.f) { continue; }
		const FLinearColor Inchiostro = Con(Latte, Alfa * (R.Peso < 0.7f ? 0.32f : 0.72f));
		const int32 Passi = R.Tondo > 0.f ? 40 : (R.Punti.Num() - 1) * 7;
		FVector2D Prima;
		for (int32 k = 0; k <= FMath::RoundToInt(Passi * Quanto); ++k)
		{
			FVector2f P;
			if (R.Tondo > 0.f)
			{
				const float G = -1.2f + 2.f * PI * 1.03f * k / Passi; // il cerchio a mano si chiude oltre l'inizio
				P = R.Punti[0] + FVector2f(FMath::Cos(G), FMath::Sin(G)) * R.Tondo;
			}
			else
			{
				const int32 n = FMath::Min(k / 7, R.Punti.Num() - 2);
				const FVector2f& P1 = R.Punti[n];
				const FVector2f& P2 = R.Punti[n + 1];
				const FVector2f P0 = n > 0 ? R.Punti[n - 1] : P1, P3 = n + 2 < R.Punti.Num() ? R.Punti[n + 2] : P2;
				// I disegni chiusi tecnici (peso leggero) hanno gli spigoli vivi.
				const float F = k / 7.f - n;
				P = R.Peso < 0.7f ? FMath::Lerp(P1, P2, F) : FMath::CubicInterp(P1, (P2 - P0) * 0.42f, P2, (P3 - P1) * 0.42f, F);
			}
			const FVector2D Ora = Posto_(P, i);
			if (k > 0) { Penna(Prima, Ora, R.Peso * 1.25f * S, Inchiostro); }
			Prima = Ora;
		}
	}
	if (!A) { return; }

	// La strada: un arco tratteggiato, poi un cerchietto e il nome del luogo.
	const FVector2f Verso(A->X, A->Y), Parte = Da ? FVector2f(Da->X, Da->Y) : Verso;
	const float Lontano = FVector2f::Distance(Parte, Verso);
	const FVector2f Colmo = (Parte + Verso) / 2.f - FVector2f(0.f, 0.045f + Lontano * 0.22f);
	const float Strada = FMath::SmoothStep(1.1f, 2.1f, T);
	const int32 Punte = FMath::Max(10, FMath::RoundToInt(Lontano * 90.f));
	auto Arco = [&](float F) { return FMath::Lerp(FMath::Lerp(Parte, Colmo, F), FMath::Lerp(Colmo, Verso, F), F); };
	if (Da) { Disegna(PuntoTondo, Origine.X + Parte.X * Lato - 6.f * S, Origine.Y + Parte.Y * Lato - 6.f * S, 12.f * S, 12.f * S, 0.7f * Alfa * FMath::Clamp(T - 0.8f, 0.f, 1.f), 0.f, Ambra); }
	for (int32 k = 0; k < Punte; ++k)
	{
		if ((k + 0.6f) / Punte > Strada) { break; }
		Penna(Posto_(Arco(float(k) / Punte), 90), Posto_(Arco((k + 0.6f) / Punte), 90), 2.2f * S, Con(Ambra, Alfa));
	}
	const float Arrivo = FMath::Clamp((T - 2.f) / 0.4f, 0.f, 1.f);
	FVector2D Prima = Posto_(Verso + FVector2f(0.013f, 0.f), 91);
	for (int32 k = 1; k <= FMath::RoundToInt(28 * Arrivo); ++k)
	{
		const float G = 2.f * PI * 1.08f * k / 28.f;
		const FVector2D Ora = Posto_(Verso + FVector2f(FMath::Cos(G), FMath::Sin(G)) * (0.013f + 0.0012f * k / 28.f), 91);
		Penna(Prima, Ora, 2.2f * S, Con(Ambra, Alfa));
		Prima = Ora;
	}
	const FString Nome = A->Nome;
	const float Corpo = 26.f * S, Aria = 2.5f * S;
	Scrivi(Nome, (W - Largo(Nome, Corpo, TEXT("Light"), Aria)) / 2.f, H * 0.76f, Corpo, Con(Latte, Alfa * FMath::Clamp((T - 1.9f) / 0.5f, 0.f, 1.f)), TEXT("Light"), Aria);
}

// Il ricordo appena raccolto: un foglietto storto, piegato in due, che resta il tempo di leggerlo.
void ACilindroHUD::Foglietto(const ACapitoloGameMode& Gioco, float W, float H, float S)
{
	if (Gioco.RicordoLetto < 0 || Gioco.RicordoLetto >= Ricordi::Quanti) { return; }
	const Ricordi::FFoglio& R = Ricordi::Tutti[Gioco.RicordoLetto];
	const float T = Gioco.TempoRicordo, A = FMath::SmoothStep(0.f, 0.45f, T) * (1.f - FMath::SmoothStep(10.f, 11.f, T));
	const float Mezza = 262.f * S, Alta = 84.f * S, G = FMath::DegreesToRadians(-1.4f + 1.6f * (1.f - A));
	const FVector2D C(W / 2.f, H * 0.70f + (1.f - A) * 34.f * S);
	auto P = [&](float X, float Y) { return FVector2D(C.X + X * FMath::Cos(G) - Y * FMath::Sin(G), C.Y + X * FMath::Sin(G) + Y * FMath::Cos(G)); };
	auto Tinta = [A](float Q) { return FLinearColor(0.80f * Q, 0.72f * Q, 0.57f * Q, 0.97f * A); };
	Disegna(Velo, C.X - Mezza * 1.35f, C.Y - Alta * 1.5f, Mezza * 2.7f, Alta * 3.3f, 0.62f * A, 0.f, FLinearColor::Black);
	FLista L;
	// Due meta con la piega in mezzo: una prende piu luce dell'altra; i bordi sono piu scuri.
	Quattro(L, P(-Mezza, -Alta), Tinta(0.80f), P(-2.f * S, -Alta * 0.985f), Tinta(0.97f), P(-2.f * S, Alta), Tinta(0.92f), P(-Mezza * 0.995f, Alta * 1.01f), Tinta(0.70f));
	Quattro(L, P(-2.f * S, -Alta * 0.985f), Tinta(0.78f), P(4.f * S, -Alta * 0.985f), Tinta(1.04f), P(4.f * S, Alta), Tinta(0.98f), P(-2.f * S, Alta), Tinta(0.72f));
	Quattro(L, P(4.f * S, -Alta * 0.985f), Tinta(1.04f), P(Mezza, -Alta * 0.96f), Tinta(0.90f), P(Mezza * 0.99f, Alta * 0.98f), Tinta(0.78f), P(4.f * S, Alta), Tinta(0.98f));
	Stendi(L);
	const FLinearColor Inchiostro(0.055f, 0.045f, 0.075f, A), Stampa(0.30f, 0.17f, 0.08f, A);
	const FString Sopra = FString(R.Cosa).ToUpper(), Conto_ = FString::Printf(TEXT("RICORDO %d DI %d"), FMath::CountBits(static_cast<uint64>(ACapitoloGameMode::RicordiTrovati())), Ricordi::Quanti);
	Scrivi(Sopra, C.X - Mezza + 26.f * S, C.Y - Alta + 18.f * S, 7.f * S, Stampa, TEXT("Bold"), 1.8f * S);
	Paragrafo(R.Testo, C.X - Mezza + 26.f * S, C.Y - Alta + 46.f * S, 2.f * Mezza - 52.f * S, 14.5f * S, Inchiostro, TEXT("Italic"));
	Scrivi(Conto_, C.X + Mezza - 26.f * S - Largo(Conto_, 6.f * S, TEXT("Bold"), 1.8f * S), C.Y + Alta - 22.f * S, 6.f * S, Con(Stampa, 0.8f * A), TEXT("Bold"), 1.8f * S);
}

void ACilindroHUD::OcchioInAlto(const ACapitoloGameMode& Gioco, float W, float S, float Delta)
{
	const float Ora = GetWorld()->GetTimeSeconds(), Quanto = Gioco.InPassaggio() ? 0.f : Gioco.Attenzione();
	const int32 Grado = Quanto < 0.2f ? 0 : Quanto < 0.6f ? 1 : Quanto < 0.9f ? 2 : 3;
	// L'allarme scatta subito; per calmarsi aspetta un momento, altrimenti l'occhio sfarfalla.
	if (Grado > OcchioGrado || (Grado < OcchioGrado && Ora - OcchioDa > 0.8f))
	{
		if (Grado > OcchioGrado) { OcchioColpo = 1.f; }
		OcchioGrado = Grado;
		OcchioDa = Ora;
	}
	const float Meta[] = { 0.f, 0.35f, 0.7f, 1.f }, Apre[] = { 0.f, 0.42f, 0.86f, 1.12f }, Vede[] = { 0.f, 0.6f, 0.95f, 1.f };
	OcchioAlfa = FMath::FInterpTo(OcchioAlfa, Vede[OcchioGrado], Delta, OcchioGrado ? 7.f : 2.5f);
	if (OcchioAlfa < 0.01f) { OcchioAllarme = OcchioAperto = 0.f; return; }
	// Tra un grado e l'altro la lancetta sale piano con quello che succede davvero.
	OcchioAllarme = FMath::FInterpTo(OcchioAllarme, FMath::Max(Meta[OcchioGrado], OcchioGrado ? Quanto : 0.f), Delta, OcchioGrado == 3 ? 12.f : 5.f);
	OcchioColpo = FMath::FInterpTo(OcchioColpo, 0.f, Delta, 5.f);
	const float Ciglia = OcchioGrado < 3 ? Movenze::Battito(FMath::Fmod(Ora, 4.3f), 0.26f) : 0.f;
	OcchioAperto = FMath::FInterpTo(OcchioAperto, Apre[OcchioGrado], Delta, 9.f);
	// Chi cerca guarda qua e la, a scatti. Chi ha trovato fissa dritto.
	const float Fermo = FMath::FloorToFloat(Ora / 0.85f);
	OcchioVerso = FMath::Vector2DInterpTo(OcchioVerso, OcchioGrado == 1 ? FVector2D(0.85f * FMath::Sin(2.4f * Fermo), 0.5f * FMath::Cos(3.1f * Fermo)) : FVector2D::ZeroVector, Delta, 14.f);

	const FVector2D C(W / 2.f + (OcchioGrado == 3 ? 1.2f * S * FMath::Sin(47.f * Ora) : 0.f), 54.f * S);
	const float R = S * (24.f + 7.f * OcchioAllarme + 5.f * OcchioColpo);
	Disegna(Velo, C.X - 95.f * S, C.Y - 60.f * S, 190.f * S, 125.f * S, 0.42f * OcchioAlfa, 0.f, FLinearColor::Black);
	FLista L;
	Occhio(L, C, R, OcchioAperto * (1.f - 0.94f * Ciglia), OcchioVerso, OcchioAllarme, Ora, OcchioAlfa);
	Stendi(L);
	// Le parole solo quando cambia qualcosa: poi basta l'occhio.
	const TCHAR* Dice[] = { TEXT(""), TEXT("TI CERCA"), TEXT("TI GUARDA"), TEXT("VUOLE PRENDERTI") };
	const float Parole = OcchioAlfa * (1.f - FMath::SmoothStep(2.2f, 3.2f, Ora - OcchioDa));
	if (OcchioGrado && Parole > 0.02f)
	{
		const float Corpo = 6.5f * S, Aria = 2.4f * S;
		Scrivi(Dice[OcchioGrado], W / 2.f - Largo(Dice[OcchioGrado], Corpo, TEXT("Bold"), Aria) / 2.f, C.Y + R * 0.72f, Corpo, Con(OcchioGrado == 3 ? Rosso : OcchioGrado == 2 ? Ambra : Latte, Parole), TEXT("Bold"), Aria);
	}
}

void ACilindroHUD::DrawHUD()
{
	Super::DrawHUD();
	const ACapitoloGameMode* Gioco = GetWorld()->GetAuthGameMode<ACapitoloGameMode>();
	if (!Gioco || !Canvas) { return; }
	Usati = 0;
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float S = H / 720.f; // le scritte crescono con lo schermo
	const float Delta = GetWorld()->GetDeltaSeconds();
	ACilindroController* Regia = Cast<ACilindroController>(GetOwningPlayerController());
#if UE_BUILD_SHIPPING
	// Oltre un certo punto l'occhio non se ne accorge, ma la scheda video scalda e consuma: novanta giocando, sessanta nel menu.
	const float Tetto = Regia && Regia->Menu != EMenu::Gioco ? 60.f : 90.f;
	if (GEngine && !FMath::IsNearlyEqual(GEngine->GetMaxFPS(), Tetto)) { GEngine->SetMaxFPS(Tetto); }
#endif
	if (Regia && Regia->Menu != EMenu::Gioco) { Menu(*Regia, W, H, S); return; }
	if (Gioco->bTitolo)
	{
		DrawRect(FLinearColor::Black, 0.f, 0.f, W, H);
		const float Aria = 14.f * S, Corpo = 58.f * S;
		Scrivi(TEXT("A QUARTER TURN"), (W - Largo(TEXT("A QUARTER TURN"), Corpo, TEXT("Light"), Aria)) / 2.f, H * 0.40f, Corpo, Latte, TEXT("Light"), Aria);
		Disegna(Filo, W / 2.f - 210.f * S, H * 0.55f, 420.f * S, FMath::Max(1.f, 1.5f * S), 0.8f, 0.f, Ambra);
		if (Gioco->Epilogo > 0)
		{
			const TCHAR* Frasi[] = { TEXT("Un quarto di giro. Un rumore da niente."), TEXT("Il rumore è passato. Tu sei ancora lì dentro."), TEXT("Motore spento. Nessun colpo.") };
			const TCHAR* Nomi[] = { TEXT("SCAPPI"), TEXT("RIPARI"), TEXT("RACCONTI") };
			const int32 k = FMath::Clamp(Gioco->Epilogo, 1, 3) - 1, Quanti = FMath::CountBits(static_cast<uint64>(Gioco->FinaliVisti & 7));
			Scrivi(Frasi[k], (W - Largo(Frasi[k], 15.f * S)) / 2.f, H * 0.585f, 15.f * S, Latte);
			const FString Riga = FString::Printf(TEXT("FINALE %d DI 3  ·  %s  ·  %s"), k + 1, Nomi[k], Quanti >= 3 ? TEXT("LI HAI VISTI TUTTI") : *FString::Printf(TEXT("VISTI %d SU 3"), Quanti));
			Scrivi(Riga, (W - Largo(Riga, 7.5f * S, TEXT("Bold"), 2.4f * S)) / 2.f, H * 0.655f, 7.5f * S, Ambra, TEXT("Bold"), 2.4f * S);
			const TCHAR* Crediti[] = { TEXT("Un gioco di Alessandro Fina"), TEXT("Musica della radio: In Your Arms, Backbay Lounge, Cool Vibes, di Kevin MacLeod (incompetech.com), licenza Creative Commons Attribuzione 4.0") };
			for (int32 r = 0; r < 2; ++r) { Scrivi(Crediti[r], (W - Largo(Crediti[r], 8.f * S)) / 2.f, H * (0.715f + 0.030f * r), 8.f * S, Con(Latte, 0.6f)); }
		}
		Comando(TEXT("Esc"), TEXT("esci"), Comando(TEXT("Invio"), TEXT("torna all'inizio"), W / 2.f - 150.f * S, H * 0.82f, S, 0.8f) + 28.f * S, H * 0.82f, S, 0.8f);
		return;
	}
	if (Gioco->Buio > 0.f) { DrawRect(FLinearColor(0.f, 0.f, 0.f, Gioco->Buio), 0.f, 0.f, W, H); }
	DisegnaSchizzo(*Gioco, W, H, S);

	if (Regia && Regia->bSottotitoli && !Gioco->Sottotitolo.IsEmpty())
	{
		FString Chi, Cosa;
		if (!Gioco->Sottotitolo.Split(TEXT(": "), &Chi, &Cosa)) { Cosa = Gioco->Sottotitolo; }
		const float Lungo = Largo(Cosa, 15.f * S);
		Disegna(Velo, W / 2.f - Lungo * 0.8f, H * 0.80f, Lungo * 1.6f, 90.f * S, 0.5f, 0.f, FLinearColor::Black);
		Scrivi(Chi, (W - Largo(Chi, 7.5f * S, TEXT("Bold"), 2.4f * S)) / 2.f, H * 0.832f, 7.5f * S, Ambra, TEXT("Bold"), 2.4f * S);
		Scrivi(Cosa, (W - Lungo) / 2.f, H * 0.855f, 15.f * S, Latte);
	}
	const AEliaCharacter* Lui = Cast<AEliaCharacter>(GetOwningPawn());
	if (Lui && Lui->InRegia())
	{
		Presenza = 0.f;
		if (Compiuto < 1.f) { Invito(*Gioco, W, H, S, Delta); }
		if (!Gioco->InPassaggio()) { Comando(TEXT("Invio"), TEXT("salta"), W - 128.f * S, H - 48.f * S, S * 0.85f, 0.35f); }
		return;
	}
	if (Gioco->InvitoAttivo < 0) { Disegna(PuntoTondo, W / 2.f - 5.f * S, H / 2.f - 5.f * S, 10.f * S, 10.f * S, 0.55f); }
	Invito(*Gioco, W, H, S, Delta);
	OcchioInAlto(*Gioco, W, S, Delta);
	Foglietto(*Gioco, W, H, S);

	// Un consiglio, in basso: compare e svanisce piano.
	const FString Consiglio = Gioco->InvitoAttivo < 0 ? Gioco->Suggerimento : FString();
	if (ConsiglioOra != Consiglio && ConsiglioAlfa < 0.03f) { ConsiglioOra = Consiglio; }
	ConsiglioAlfa = FMath::FInterpTo(ConsiglioAlfa, ConsiglioOra == Consiglio && !Consiglio.IsEmpty() ? 1.f : 0.f, Delta, 6.f);
	if (!ConsiglioOra.IsEmpty())
	{
		const float Lungo = Largo(ConsiglioOra, 14.f * S), X = (W - Lungo) / 2.f, Y = H * 0.83f;
		Disegna(Velo, X - 120.f * S, Y - 28.f * S, Lungo + 240.f * S, 80.f * S, 0.45f * ConsiglioAlfa, 0.f, FLinearColor::Black);
		Disegna(Filo, W / 2.f - 60.f * S, Y - 10.f * S, 120.f * S, FMath::Max(1.f, 1.5f * S), 0.8f * ConsiglioAlfa, 0.f, Ambra);
		Scrivi(ConsiglioOra, X, Y, 14.f * S, Con(Latte, ConsiglioAlfa));
	}

	// Cosa fare: si legge quando cambia, poi resta appena accennato.
	if (ObiettivoOra != Gioco->Obiettivo && ObiettivoAlfa < 0.03f) { ObiettivoOra = Gioco->Obiettivo; ObiettivoDa = GetWorld()->GetTimeSeconds(); }
	const float Voluta = ObiettivoOra != Gioco->Obiettivo || ObiettivoOra.IsEmpty() ? 0.f : GetWorld()->GetTimeSeconds() - ObiettivoDa < 7.f ? 1.f : 0.38f;
	ObiettivoAlfa = FMath::FInterpTo(ObiettivoAlfa, Voluta, Delta, Voluta > 0.5f ? 4.f : 2.5f);
	if (!ObiettivoOra.IsEmpty())
	{
		const float X = 46.f * S, Y = 38.f * S;
		Disegna(Velo, X - 130.f * S, Y - 34.f * S, Largo(ObiettivoOra, 14.f * S) + 260.f * S, 100.f * S, 0.4f * ObiettivoAlfa, 0.f, FLinearColor::Black);
		DrawRect(Con(Ambra, 0.9f * ObiettivoAlfa), X - 14.f * S, Y + 2.f * S, FMath::Max(1.f, 2.f * S), 30.f * S);
		Scrivi(TEXT("ADESSO"), X, Y, 7.f * S, Con(Ambra, ObiettivoAlfa), TEXT("Bold"), 2.4f * S);
		Scrivi(ObiettivoOra, X, Y + 12.f * S, 14.f * S, Con(Latte, ObiettivoAlfa));
	}
}
