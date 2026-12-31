#include "CilindroHUD.h"

#include "CanvasItem.h"
#include "CapitoloGameMode.h"
#include "CilindroController.h"
#include "EliaCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/SlateRenderer.h"
#include "Schizzo.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor Ambra(1.f, 0.60f, 0.24f);
	const FLinearColor Latte(0.93f, 0.92f, 0.89f);
	const FLinearColor Fumo(0.62f, 0.63f, 0.64f);
	FLinearColor Con(const FLinearColor& C, float Alfa) { return FLinearColor(C.R, C.G, C.B, Alfa); }
	// Carattere disegnato alla grandezza giusta: ingrandire quello del motore lo sgrana.
	FSlateFontInfo Carattere(float Corpo, const TCHAR* Peso) { return FCoreStyle::GetDefaultFontStyle(Peso, FMath::Max(6, FMath::RoundToInt(Corpo))); }
}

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

void ACilindroHUD::Menu(ACilindroController& Regia, float W, float H, float S)
{
	const bool bInizio = Regia.Menu == EMenu::Inizio;
	const float Ora = GetWorld()->GetRealTimeSeconds(), Passo = FMath::Clamp(Ora - MenuOra, 0.f, 0.05f);
	const int32 Foglio = int32(Regia.Menu) * 10 + int32(Regia.Pagina);
	if (Foglio != PaginaPrima || Ora - MenuOra > 0.5f) { PaginaPrima = Foglio; MenuDa = Ora; Accese.Reset(); }
	MenuOra = Ora;
	Regia.AggiornaMouse();
	const float Entra = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((Ora - MenuDa) / 0.45f, 0.f, 1.f), 3.f);

	// Il buio sta dalla parte delle scritte: a destra si vede il gioco.
	const FLinearColor Notte(0.006f, 0.0045f, 0.0035f);
	const bool bPrima = Regia.Pagina == EPagina::Principale;
	for (int32 k = 0; k < 64; ++k)
	{
		const float T = (k + 0.5f) / 64.f, Curva = FMath::SmoothStep(0.18f, 0.80f, T);
		DrawRect(Con(Notte, FMath::Lerp(0.94f, bPrima ? (bInizio ? 0.10f : 0.42f) : 0.80f, Curva)), FMath::RoundToFloat(W * k / 64.f), 0.f, FMath::RoundToFloat(W * (k + 1) / 64.f) - FMath::RoundToFloat(W * k / 64.f), H);
	}
	for (int32 k = 0; k < 24; ++k) { DrawRect(Con(Notte, 0.70f * FMath::Square(k / 23.f)), 0.f, FMath::RoundToFloat(H * (0.72f + 0.28f * k / 24.f)), W, FMath::RoundToFloat(H * (0.72f + 0.28f * (k + 1) / 24.f)) - FMath::RoundToFloat(H * (0.72f + 0.28f * k / 24.f))); }

	// Il contagiri: la lancetta va sulla riga scelta e trema come un motore acceso.
	const float Quale = Regia.Voci.Num() > 1 ? float(Regia.Scelta) / (Regia.Voci.Num() - 1) : 0.f;
	Lancetta = FMath::FInterpTo(Lancetta, 0.12f + 0.62f * Quale, Passo, 7.f);
	const float Grande = 560.f * S;
	if (bPrima) { Disegna(Contagiri, W - Grande * 0.86f, H - Grande * 0.80f, Grande, Grande, 0.55f * Entra, Lancetta + 0.006f * FMath::Sin(Ora * 23.f) + 0.010f * FMath::PerlinNoise1D(Ora * 1.3f)); }

	const float X = 104.f * S, Alto = 92.f * S;
	DrawRect(Con(Ambra, Entra), X - 26.f * S, Alto, 3.f * S, 128.f * S * Entra);
	Scrivi(TEXT("SERRA GARAGE"), X, Alto - 2.f * S, 10.f * S, Con(Ambra, Entra), TEXT("Bold"), 4.f * S);
	const TCHAR* Titolo = Regia.Pagina == EPagina::Capitoli ? TEXT("Capitoli") : Regia.Pagina == EPagina::Impostazioni ? TEXT("Impostazioni") : bInizio ? TEXT("A Quarter Turn") : TEXT("In pausa");
	Scrivi(Titolo, X - 3.f * S, Alto + 18.f * S, 50.f * S, Con(Latte, Entra), TEXT("Light"));
	const FString Sotto = bInizio && Regia.bContinua ? FString(TEXT("Fin qui, per ora. Il resto della strada è in costruzione.")) : bPrima && bInizio ? FString(TEXT("Un quarto di giro. Un rumore da niente.")) : !bInizio && bPrima ? FString(Schizzo::Luoghi[FMath::Max(0, Schizzo::Numero(GetWorld()->GetMapName()))].Nome) : Regia.Pagina == EPagina::Capitoli ? FString(TEXT("Scegli da dove ripartire.")) : FString(TEXT("Si salvano da sole."));
	Scrivi(Sotto, X, Alto + 100.f * S, 14.f * S, Con(Fumo, Entra), TEXT("Italic"));

	const float Righe_ = Alto + 186.f * S;
	if (Regia.Pagina == EPagina::Capitoli) { Capitoli(Regia, X, Righe_ - 18.f * S, S, Passo); }
	else { Righe(Regia, X + (1.f - Entra) * -24.f * S, Righe_, S, Passo); }
	if (Regia.Pagina == EPagina::Impostazioni) { Comandi(W * 0.62f, Righe_ - 6.f * S, S); }

	Scrivi(TEXT("di Alessandro Fina"), X, H - 58.f * S, 9.5f * S, Con(Fumo, 0.9f * Entra));
	const FString Guida = TEXT("Mouse o frecce per scegliere   ·   Clic o Invio per confermare   ·   Esc per tornare");
	Scrivi(Guida, W - 60.f * S - Largo(Guida, 9.5f * S), H - 58.f * S, 9.5f * S, Con(Fumo, 0.9f * Entra));
}

void ACilindroHUD::Righe(ACilindroController& Regia, float X, float Y, float S, float Passo)
{
	Accese.SetNumZeroed(Regia.Voci.Num());
	const bool bOpzioni = Regia.Pagina == EPagina::Impostazioni;
	const float Alta = 58.f * S, Lunga = (bOpzioni ? 620.f : 560.f) * S;
	for (int32 k = 0; k < Regia.Voci.Num(); ++k, Y += Alta)
	{
		FVoceMenu& V = Regia.Voci[k];
		float& Luce = Accese[k];
		Luce = FMath::FInterpTo(Luce, k == Regia.Scelta ? 1.f : 0.f, Passo, 14.f);
		if (bOpzioni && V.Azione == EAzione::Indietro) { Y += 22.f * S; }
		V.Dove = FBox2D(FVector2D(X - 26.f * S, Y), FVector2D(X + Lunga, Y + Alta));
		// La riga scelta: una lama di luce che sfuma verso destra.
		for (int32 i = 0; i < 20 && Luce > 0.01f; ++i) {
			const float Da = FMath::RoundToFloat(X - 26.f * S + Lunga * i / 20.f), Al = FMath::RoundToFloat(X - 26.f * S + Lunga * (i + 1) / 20.f);
			DrawRect(Con(Ambra, 0.20f * Luce * FMath::Square(1.f - i / 20.f)), Da, Y + 4.f * S, Al - Da, Alta - 8.f * S);
		}
		DrawRect(Con(Ambra, Luce), X - 26.f * S, Y + 4.f * S, 3.f * S, Alta - 8.f * S);
		const float Corpo = (bOpzioni ? 17.f : 22.f) * S, Qui = X + 10.f * S * Luce;
		const float Testo_ = Scrivi(V.Testo, Qui, Y + Alta / 2.f - Corpo * 0.92f, Corpo, FMath::Lerp(Con(Latte, 0.66f), Con(FLinearColor(1.f, 0.97f, 0.92f), 1.f), Luce), Luce > 0.5f ? TEXT("Regular") : TEXT("Light"));
		if (V.Valore >= 0.f)
		{
			// Venti tacche come sul quadrante, le ultime rosse.
			const float Da = X + 290.f * S, Larga = 230.f * S;
			V.Barra = FBox2D(FVector2D(Da, Y), FVector2D(Da + Larga, Y + Alta));
			for (int32 i = 0; i < 20; ++i)
			{
				const bool bPiena = (i + 0.5f) / 20.f < V.Valore;
				const float Su = (12.f + 10.f * i / 19.f) * S;
				DrawRect(bPiena ? (i > 16 ? FLinearColor(0.9f, 0.16f, 0.06f, 0.95f) : Con(Ambra, 0.75f + 0.25f * Luce)) : Con(Fumo, 0.28f), Da + Larga * i / 20.f, Y + Alta / 2.f + 11.f * S - Su, Larga / 20.f - 4.f * S, Su);
			}
			Scrivi(V.Nota, Da + Larga + 18.f * S, Y + Alta / 2.f - 11.f * S, 12.f * S, Con(Latte, 0.6f + 0.4f * Luce));
		}
		else if (!V.Nota.IsEmpty() && bOpzioni) { Scrivi(V.Nota, X + 290.f * S, Y + Alta / 2.f - 15.f * S, 16.f * S, Con(FMath::Lerp(Latte, Ambra, Luce), 0.7f + 0.3f * Luce)); }
		else if (!V.Nota.IsEmpty()) { Scrivi(V.Nota, Qui + Testo_ + 20.f * S, Y + Alta / 2.f - 7.f * S, 11.f * S, Con(Fumo, 0.5f + 0.5f * Luce)); }
	}
}

void ACilindroHUD::Capitoli(ACilindroController& Regia, float X, float Y, float S, float Passo)
{
	Accese.SetNumZeroed(Regia.Voci.Num());
	const float Larga = 372.f * S, Alta = 54.f * S, Vuoto = 10.f * S;
	for (int32 k = 0; k < Regia.Voci.Num(); ++k)
	{
		FVoceMenu& V = Regia.Voci[k];
		float& Luce = Accese[k];
		Luce = FMath::FInterpTo(Luce, k == Regia.Scelta ? 1.f : 0.f, Passo, 14.f);
		const float Qx = X - 26.f * S + (k % 3) * (Larga + Vuoto), Qy = Y + (k / 3) * (Alta + Vuoto);
		V.Dove = FBox2D(FVector2D(Qx, Qy), FVector2D(Qx + Larga, Qy + Alta));
		DrawRect(FMath::Lerp(FLinearColor(0.05f, 0.042f, 0.036f, 0.72f), FLinearColor(0.20f, 0.115f, 0.045f, 0.92f), Luce), Qx, Qy, Larga, Alta);
		DrawRect(Con(Ambra, 0.18f + 0.82f * Luce), Qx, Qy, 3.f * S, Alta);
		const bool bLuogo = V.Azione == EAzione::Apri;
		if (bLuogo) { Scrivi(V.Nota, Qx + 20.f * S, Qy + 11.f * S, 20.f * S, Con(FMath::Lerp(Fumo, Ambra, Luce), 0.6f + 0.4f * Luce), TEXT("Light")); }
		FString Nome = V.Testo;
		if (!Nome.IsEmpty()) { Nome[0] = FChar::ToUpper(Nome[0]); }
		Scrivi(Nome, Qx + (bLuogo ? 78.f : 22.f) * S, Qy + 16.f * S, 13.f * S, Con(Latte, 0.72f + 0.28f * Luce));
		if (bLuogo && k == Regia.Capitolo) { Scrivi(TEXT("SEI QUI"), Qx + Larga - 62.f * S, Qy + 20.f * S, 7.f * S, Ambra, TEXT("Bold"), 2.f * S); }
	}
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
	if (Regia && Regia->Menu != EMenu::Gioco) { Menu(*Regia, W, H, S); return; }
	if (Gioco->bTitolo)
	{
		DrawRect(FLinearColor::Black, 0.f, 0.f, W, H);
		const float Aria = 14.f * S, Corpo = 58.f * S;
		Scrivi(TEXT("A QUARTER TURN"), (W - Largo(TEXT("A QUARTER TURN"), Corpo, TEXT("Light"), Aria)) / 2.f, H * 0.40f, Corpo, Latte, TEXT("Light"), Aria);
		Disegna(Filo, W / 2.f - 210.f * S, H * 0.55f, 420.f * S, FMath::Max(1.f, 1.5f * S), 0.8f, 0.f, Ambra);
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
