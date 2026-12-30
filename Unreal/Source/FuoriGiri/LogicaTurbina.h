#pragma once

// Regole della turbina in C++ puro. Due giranti sullo stesso albero: si passa tra una pala e l'altra quando girano piano.
// Dal lato caldo il pavimento si arroventa a ondate, una vampata per scoppio; da quello freddo cadono ghiaccioli.
// Misure in centimetri, tempi in secondi.
#include <cmath>

namespace Turbina
{
	constexpr float Pi = 3.14159265f;
	constexpr float AltezzaAsse = 432.f;
	constexpr float MezzaPala = 105.f;   // mezza lunghezza di una pala lungo l'asse
	constexpr float Torsione = 0.0006f;  // radianti per centimetro lungo l'asse
	constexpr float Ingombro = 46.f;     // mezzo spessore della pala piu mezza persona
	constexpr int PaleCalde = 7;
	constexpr int PaleFredde = 7;
	constexpr float GiroCalma = 0.42f;
	constexpr float GiroGas = 2.6f;
	constexpr float DurataCalma = 8.f;
	constexpr float DurataAvviso = 1.4f;
	constexpr float DurataGas = 4.5f;

	constexpr float Periodo = 5.f;       // tra una vampata e l'altra
	constexpr float Ritardo = 0.22f;     // da una piastra alla successiva
	constexpr float Avverte = 3.f;
	constexpr float Brucia = 4.f;

	constexpr float Corre = 650.f;

	// Vero se nel punto (dx lungo l'asse dal centro della girante, y, z sopra il pavimento) passa una pala.
	inline bool Colpisce(float Angolo, int Pale, float dx, float y, float z)
	{
		if (std::fabs(dx) > MezzaPala + 20.f) { return false; }
		const float Basso = AltezzaAsse - z, R = std::sqrt(y * y + Basso * Basso), Passo = 2.f * Pi / Pale;
		float D = std::fmod(std::atan2(y, Basso) - Angolo - Torsione * dx, Passo);
		if (D < 0.f) { D += Passo; }
		if (D > Passo / 2.f) { D = Passo - D; }
		return D * R < Ingombro;
	}

	// Tempo dentro il ciclo della piastra i.
	inline float Istante(float Tempo, int i) { const float T = std::fmod(Tempo - Ritardo * i, Periodo); return T < 0.f ? T + Periodo : T; }
	inline bool Rovente(float Tempo, int i) { return Istante(Tempo, i) >= Brucia; }
	// Quanto e acceso il ferro, da 0 a 1.
	inline float Calore(float Tempo, int i)
	{
		const float T = Istante(Tempo, i);
		if (T >= Brucia) { return 1.f; }
		if (T >= Avverte) { return 0.18f + 0.42f * (T - Avverte) / (Brucia - Avverte); }
		return 0.18f + 0.82f * std::exp(-3.2f * T);
	}
}
