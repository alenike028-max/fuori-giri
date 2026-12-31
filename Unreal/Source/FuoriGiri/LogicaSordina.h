#pragma once

#include <algorithm>
#include <cmath>

// Mentre qualcuno parla l'ambiente si fa da parte: solo quanto serve a capire le parole, mai fino a sparire.
// Livelli in decibel, misurati tra 300 e 4000 Hz: e li che l'orecchio riconosce le parole.
namespace Sordina
{
	constexpr float Stacco = 9.f;      // di quanto la voce deve stare sopra ogni rumore
	constexpr float Resta = 0.2f;      // il minimo: il vento cala, non si spegne
	constexpr float Pausa = 0.45f;     // tra una battuta e l'altra non risale: sembrerebbe un respiro
	constexpr float Scende = 0.18f;
	constexpr float Risale = 1.3f;

	inline float Decibel(float Volume) { return 20.f * std::log10(std::max(Volume, 0.00001f)); }

	// Per quanto moltiplicare un rumore continuo. Livello: del file, a volume uno. Volume: quello che sente Elia adesso.
	inline float Quanto(float Livello, float Volume, float Voce)
	{
		const float Troppo = Livello + Decibel(Volume) - (Voce - Stacco);
		return Troppo <= 0.f ? 1.f : std::max(Resta, std::pow(10.f, -Troppo / 20.f));
	}
}
