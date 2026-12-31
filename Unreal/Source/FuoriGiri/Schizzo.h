#pragma once

#include "CoreMinimal.h"

// Lo schizzo a penna dell'auto che accompagna il passaggio da un luogo all'altro.
// Vista di fianco, muso a sinistra: X da 0 (muso) a 1 (coda), Y da 0 (tetto) verso il basso, con la stessa unita.
namespace Schizzo
{
	struct FLuogo { const TCHAR* Mappa; const TCHAR* Nome; float X, Y; };

	// Nell'ordine del cammino.
	inline const FLuogo Luoghi[] = {
		{ TEXT("a1_officina"), TEXT("il vano motore"), 0.215f, 0.128f },
		{ TEXT("a2_aspirazione"), TEXT("il condotto dell'aria"), 0.150f, 0.158f },
		{ TEXT("a3_cilindri"), TEXT("il primo cilindro"), 0.232f, 0.205f },
		{ TEXT("c1_testata"), TEXT("la testata"), 0.236f, 0.160f },
		{ TEXT("e1_turbina"), TEXT("la turbina"), 0.276f, 0.200f },
		{ TEXT("a4_coppa_dell_olio"), TEXT("la coppa dell'olio"), 0.240f, 0.268f },
		{ TEXT("a5_raffreddamento"), TEXT("il radiatore"), 0.088f, 0.205f },
		{ TEXT("d3_ventola"), TEXT("la ventola"), 0.112f, 0.195f },
		{ TEXT("c2_serbatoio"), TEXT("il serbatoio"), 0.800f, 0.215f },
		{ TEXT("a6_impianto_elettrico"), TEXT("i fusibili"), 0.330f, 0.150f },
		{ TEXT("f1_radio"), TEXT("la radio"), 0.385f, 0.150f },
		{ TEXT("a9_autostrada"), TEXT("quella notte"), 0.500f, -0.075f },
		{ TEXT("d4_il_banco"), TEXT("il banco, tre anni fa"), 0.640f, -0.075f },
		{ TEXT("d6_blocchetto"), TEXT("la chiave"), 0.445f, 0.135f },
		{ TEXT("c4_abitacolo"), TEXT("sotto i sedili"), 0.530f, 0.205f },
		{ TEXT("d1_cambio"), TEXT("il cambio"), 0.365f, 0.235f },
		{ TEXT("d2_freni"), TEXT("il freno davanti"), 0.190f, 0.255f },
		{ TEXT("d5_sospensioni"), TEXT("le sospensioni"), 0.200f, 0.190f },
		{ TEXT("f2_parabrezza"), TEXT("il parabrezza"), 0.370f, 0.085f },
		{ TEXT("a7_distribuzione"), TEXT("la distribuzione"), 0.188f, 0.185f },
		{ TEXT("a8_il_bullone_e_lo_scarico"), TEXT("il bullone"), 0.262f, 0.236f },
	};

	// Una riga per ogni luogo, per il menu.
	inline const TCHAR* Frase(int32 Quale)
	{
		static const TCHAR* const Frasi[] = {
			TEXT("Piove. L'ultima macchina è già sul ponte."),
			TEXT("Il motore respira, e tu sei nel respiro."),
			TEXT("Di sopra provano ad avviare. Tu sei sotto."),
			TEXT("Le valvole battono il tempo di qualcun altro."),
			TEXT("Ghisa rovente, e un vento che non si ferma."),
			TEXT("Un lago nero, e una bocca che lo beve."),
			TEXT("Acqua calda, poi ghiaccio. Poi di nuovo calda."),
			TEXT("Pale ferme. Per ora."),
			TEXT("Si galleggia, finché nessuno apre il tappo."),
			TEXT("Tre circuiti, tre colori, una strada sola."),
			TEXT("Questa canzone la conosci."),
			TEXT("Il tempo si muove solo se ti muovi tu."),
			TEXT("Il bullone era qui. C'eri anche tu."),
			TEXT("Qualcuno gira la chiave, e il muro diventa pavimento."),
			TEXT("Due torce frugano nel buio. Cercano te."),
			TEXT("A ogni marcia il mondo gira al contrario."),
			TEXT("Il disco corre, la pinza aspetta."),
			TEXT("Ogni buca della strada passa da qui."),
			TEXT("Pioggia, vetro, e una lama che torna sempre."),
			TEXT("Fuori è strada. La cinghia non può sbagliare."),
			TEXT("Manca un quarto di giro."),
		};
		return Quale >= 0 && Quale < UE_ARRAY_COUNT(Frasi) ? Frasi[Quale] : TEXT("");
	}

	// Fin dove il gioco e costruito: i luoghi dopo esistono solo sullo schizzo.
	constexpr int32 Costruiti = 21;

	inline int32 Numero(const FString& Mappa)
	{
		for (int32 k = 0; k < UE_ARRAY_COUNT(Luoghi); ++k) { if (Mappa.EndsWith(Luoghi[k].Mappa)) { return k; } }
		return INDEX_NONE;
	}

	inline const FLuogo* Trova(const FString& Mappa)
	{
		for (const FLuogo& L : Luoghi) { if (Mappa.EndsWith(L.Mappa)) { return &L; } }
		return nullptr;
	}

	// Un tratto di penna: Tondo > 0 e un cerchio con centro nel primo punto, se no una curva che passa per i punti.
	struct FTratto { float Tondo; float Peso; TArray<FVector2f> Punti; };

	inline const TArray<FTratto>& Auto()
	{
		static const TArray<FTratto> Tratti = {
			// carrozzeria: cofano, parabrezza, tetto, coda, sotto
			{ 0.f, 1.5f, { { 0.040f, 0.215f }, { 0.036f, 0.175f }, { 0.060f, 0.140f }, { 0.140f, 0.118f }, { 0.240f, 0.108f }, { 0.325f, 0.106f }, { 0.375f, 0.068f }, { 0.430f, 0.030f }, { 0.520f, 0.010f }, { 0.620f, 0.014f }, { 0.710f, 0.045f }, { 0.790f, 0.092f }, { 0.880f, 0.104f }, { 0.945f, 0.112f }, { 0.965f, 0.150f }, { 0.958f, 0.205f }, { 0.930f, 0.245f } } },
			{ 0.f, 1.3f, { { 0.040f, 0.215f }, { 0.050f, 0.250f }, { 0.105f, 0.258f } } },
			{ 0.f, 1.3f, { { 0.278f, 0.262f }, { 0.420f, 0.268f }, { 0.580f, 0.268f }, { 0.712f, 0.262f } } },
			{ 0.f, 1.3f, { { 0.888f, 0.254f }, { 0.930f, 0.245f } } },
			// passaruota e ruote
			{ 0.f, 1.1f, { { 0.102f, 0.258f }, { 0.112f, 0.200f }, { 0.150f, 0.166f }, { 0.192f, 0.160f }, { 0.236f, 0.168f }, { 0.270f, 0.202f }, { 0.280f, 0.262f } } },
			{ 0.f, 1.1f, { { 0.710f, 0.262f }, { 0.720f, 0.200f }, { 0.758f, 0.166f }, { 0.800f, 0.160f }, { 0.844f, 0.168f }, { 0.878f, 0.202f }, { 0.890f, 0.254f } } },
			{ 0.074f, 1.4f, { { 0.190f, 0.255f } } }, { 0.050f, 0.9f, { { 0.190f, 0.255f } } }, { 0.012f, 0.9f, { { 0.190f, 0.255f } } },
			{ 0.074f, 1.4f, { { 0.800f, 0.255f } } }, { 0.050f, 0.9f, { { 0.800f, 0.255f } } }, { 0.012f, 0.9f, { { 0.800f, 0.255f } } },
			// vetri e porta
			{ 0.f, 0.9f, { { 0.352f, 0.106f }, { 0.398f, 0.066f }, { 0.446f, 0.040f }, { 0.530f, 0.026f }, { 0.618f, 0.030f }, { 0.690f, 0.058f }, { 0.742f, 0.096f }, { 0.560f, 0.106f }, { 0.352f, 0.106f } } },
			{ 0.f, 0.9f, { { 0.540f, 0.026f }, { 0.548f, 0.106f }, { 0.556f, 0.190f }, { 0.540f, 0.256f } } },
			{ 0.f, 0.8f, { { 0.330f, 0.110f }, { 0.322f, 0.180f }, { 0.338f, 0.262f } } },
			{ 0.f, 0.8f, { { 0.500f, 0.132f }, { 0.530f, 0.131f } } },
			// fari
			{ 0.f, 0.8f, { { 0.052f, 0.150f }, { 0.088f, 0.142f }, { 0.094f, 0.158f }, { 0.056f, 0.168f }, { 0.052f, 0.150f } } },
			{ 0.f, 0.8f, { { 0.962f, 0.146f }, { 0.926f, 0.140f }, { 0.924f, 0.160f }, { 0.962f, 0.166f } } },
			// quello che c'e sotto la pelle: radiatore, motore, cambio, scarico, serbatoio
			{ 0.f, 0.6f, { { 0.080f, 0.176f }, { 0.080f, 0.236f }, { 0.096f, 0.236f }, { 0.096f, 0.176f }, { 0.080f, 0.176f } } },
			{ 0.f, 0.6f, { { 0.204f, 0.142f }, { 0.268f, 0.142f }, { 0.268f, 0.246f }, { 0.204f, 0.246f }, { 0.204f, 0.142f } } },
			{ 0.f, 0.6f, { { 0.268f, 0.200f }, { 0.330f, 0.206f }, { 0.410f, 0.226f }, { 0.410f, 0.246f }, { 0.268f, 0.246f } } },
			{ 0.f, 0.6f, { { 0.410f, 0.240f }, { 0.560f, 0.246f }, { 0.700f, 0.240f }, { 0.830f, 0.232f }, { 0.948f, 0.236f } } },
			{ 0.f, 0.6f, { { 0.752f, 0.196f }, { 0.850f, 0.196f }, { 0.850f, 0.226f }, { 0.752f, 0.226f }, { 0.752f, 0.196f } } },
		};
		return Tratti;
	}
}
