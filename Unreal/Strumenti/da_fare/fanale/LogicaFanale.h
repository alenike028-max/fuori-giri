#pragma once

// Regole del fanale in C++ puro. Una sola idea: davanti alla lampada l'ombra di Elia finisce sulla nebbia,
// e piu lui sta vicino alla luce, piu l'ombra e grande. La luce scalda: vicino si puo stare, ma non a lungo.
// Misure in centimetri di gioco (45 ogni centimetro vero), tempi in secondi. X in avanti, Y a destra, Z in alto.
#include <cmath>

namespace Fanale
{
	// Dove si cammina: il centro e la quota del piano, e quanto e largo.
	struct Piano { float X, Y, Z, LungoX, LungoY; };
	constexpr Piano Piani[] = {
		{ 150.f, -800.f, 200.f, 500.f, 460.f },   // 0 dietro il tappo di gomma: si arriva qui
		{ 200.f, -360.f, 280.f, 260.f, 220.f },   // 1 il connettore
		{ 200.f, 40.f, 360.f, 260.f, 240.f },     // 2 la centralina
		{ 200.f, 480.f, 440.f, 260.f, 260.f },    // 3 la staffa
		{ 760.f, 410.f, 520.f, 860.f, 500.f },    // 4 il portalampada, di fianco alla lampada
		{ 1840.f, 0.f, 520.f, 1440.f, 520.f },    // 5 la lamina, davanti alla lampada
		{ 1900.f, 560.f, 560.f, 240.f, 300.f },   // 6 verso il registro
		{ 1900.f, 1030.f, 600.f, 320.f, 340.f },  // 7 il registro del fascio
		{ 2250.f, -620.f, 560.f, 300.f, 340.f },  // 8 verso l'uscita
		{ 2250.f, -1080.f, 600.f, 320.f, 300.f }, // 9 il tubo dell'acqua
	};
	struct Tratto { int Da, A; };
	constexpr Tratto Strada[] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 6 }, { 6, 5 }, { 5, 8 }, { 8, 9 } };

	// Le tre riparazioni: il punto dove lavorano le mani, da che parte sta Elia, su quale piano.
	struct Guasto { float X, Y, Z, FuoriX, FuoriY; int Dove; };
	constexpr Guasto Guasti[] = {
		{ 500.f, 150.f, 640.f, 0.f, 1.f, 4 },     // la ghiera della lampada
		{ 1545.f, 0.f, 640.f, -1.f, 0.f, 5 },     // la ragnatela
		{ 1900.f, 1110.f, 715.f, 0.f, -1.f, 7 },  // il registro
	};

	// La lampada, e il cono in cui la luce arriva sulla strada: di lato e dietro non scalda.
	constexpr float LampadaX = 800.f, LampadaZ = 620.f;
	constexpr float Largo = 0.62f;          // quanto si apre il cono, per ogni centimetro in avanti
	constexpr float Vetro = 2700.f;         // la lente davanti
	constexpr float Metro = 4500.f;         // un metro vero sulla strada
	constexpr float Nebbia = 8.6f;          // metri veri tra il fanale e il muro di nebbia
	constexpr float Schermo = Vetro + Nebbia * Metro - LampadaX;

	inline bool NelFascio(float x, float y, float z)
	{
		const float D = x - LampadaX;
		return D > 60.f && x < Vetro && std::fabs(y) < Largo * D && std::fabs(z - LampadaZ) < 260.f;
	}
	// Quante volte l'ombra sulla nebbia e piu grande di chi la fa.
	inline float Grandezza(float x) { return Schermo / std::fmax(60.f, x - LampadaX); }

	// Farsi vedere: sotto una certa grandezza nessuno ci fa caso; piu e grande, prima se ne accorgono.
	constexpr float Soglia = Schermo / 640.f;
	constexpr float Accorge = 2.5f;
	inline float Vede(float Visto, bool bFascio, float x, float Delta)
	{
		const float G = Grandezza(x);
		return bFascio && G >= Soglia ? std::fmin(1.f, Visto + Delta * G / Soglia / Accorge) : std::fmax(0.f, Visto - 0.15f * Delta);
	}

	// Il calore: sale solo dentro la luce e solo da vicino, passa in fretta appena ci si sposta di lato.
	constexpr float Caldo = 640.f;
	constexpr float CalorePartenza = 0.3f;  // quando tocca farsi vedere si riparte al massimo da qui: c'e sempre il tempo
	inline float Scotta(float x) { return 0.45f * std::fmax(0.f, 1.f - (x - LampadaX) / Caldo); }
	inline float Riscalda(float Calore, bool bFascio, float x, float Luce, float Delta)
	{
		const float S = bFascio ? Scotta(x) * Luce : 0.f;
		return S > 0.f ? std::fmin(1.f, Calore + S * Delta) : std::fmax(0.f, Calore - 0.35f * Delta);
	}

	// La frenata, in metri e secondi veri: quanto manca al cartello, da quando Sara grida.
	constexpr float Andatura = 5.5f, Frena = 4.5f, Reazione = 0.8f, Margine = 1.f;
	inline float Ferma() { return Reazione + Andatura / Frena; }
	inline float Velocita(float T) { return T <= Reazione ? Andatura : std::fmax(0.f, Andatura - Frena * (T - Reazione)); }
	inline float Distanza(float T)
	{
		const float Tutta = Andatura * Reazione + Andatura * Andatura / (2.f * Frena) + Margine;
		if (T <= Reazione) { return Tutta - Andatura * T; }
		const float F = std::fmin(T, Ferma()) - Reazione;
		return Tutta - Andatura * Reazione - Andatura * F + 0.5f * Frena * F * F;
	}

	// La falena libera gira attorno alla lampada: a ogni giro la sua ombra attraversa la strada.
	inline void Falena(float T, float& x, float& y, float& z)
	{
		const float A = 1.35f * T;
		x = LampadaX + 180.f + 300.f * std::cos(A);
		y = 380.f * std::sin(A);
		z = LampadaZ + 190.f + 40.f * std::sin(2.3f * A);
	}

	// Con la ghiera lenta la luce trema: due ondeggiamenti che non vanno d'accordo, e qualche vuoto.
	inline float Tremolio(float T)
	{
		const float Q = 0.45f + 0.18f * std::sin(9.f * T) + 0.12f * std::sin(23.7f * T);
		return std::sin(1.7f * T) * std::sin(2.9f * T) > 0.55f ? 0.6f * Q : Q;
	}
}
