#pragma once

#include <algorithm>
#include <cmath>

// Come si muove una persona, senza Unreal. Niente parte o si ferma di colpo, gli occhi arrivano prima della testa,
// e chi e curioso si avvicina a tappe: guarda, si accosta con un occhio solo, si ritira, ci ripensa.
namespace Movenze
{
	inline float Fra(float X, float A, float B) { return std::min(B, std::max(A, X)); }
	inline float Dolce(float A, float B, float X) { const float T = Fra((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	// Molla che non rimbalza. Tempo: piu o meno quanto resta indietro rispetto a chi insegue.
	inline float Molla(float Ora, float Meta, float& Via, float Tempo, float Dt)
	{
		if (Dt <= 0.f) { return Ora; }
		const float W = 2.f / std::max(0.02f, Tempo), X = W * Dt, E = 1.f / (1.f + X + 0.48f * X * X + 0.235f * X * X * X);
		const float D = Ora - Meta, T = (Via + W * D) * Dt;
		Via = (Via - W * T) * E;
		return Meta + (D + T) * E;
	}

	// Chi e grande quanto una casa impiega di piu a fare lo stesso gesto.
	inline float Lentezza(float Scala) { return Scala < 5.f ? 0.45f : 1.f; }

	// La mano resta indietro quando va piano; se il gesto e uno schiaffo, no: deve arrivare quando il gioco dice che arriva.
	inline float RitardoMano(float VelocitaCm, float Scala) { return 0.24f * Lentezza(Scala) + (0.045f - 0.24f * Lentezza(Scala)) * Fra(VelocitaCm / 24.f, 0.f, 1.f); }

	// Il battito di ciglia: si chiude in fretta e si riapre con calma. Rende da 0 (aperto) a 1 (chiuso).
	inline float Battito(float Tempo, float Durata)
	{
		const float T = Tempo / Durata;
		return T < 0.f || T >= 1.f ? 0.f : T < 0.35f ? Dolce(0.f, 0.35f, T) : 1.f - Dolce(0.45f, 1.f, T);
	}

	// Chi ha visto qualcosa: prima si sorprende, poi strizza gli occhi, si accosta con un occhio, si ritira, e ricomincia con l'altro.
	struct Curiosita
	{
		float Tempo = 0.f;      // da quanto fissa
		float Vicino = 0.f;     // 0 lontano, 1 il piu vicino possibile
		float Occhio = 0.f;     // -1 si accosta con il destro, 1 con il sinistro, 0 con tutti e due
		float Sorpresa = 0.f;
		float Strizza = 0.f;
		float ViaVicino = 0.f, ViaOcchio = 0.f, ViaSorpresa = 0.f, ViaStrizza = 0.f;

		void Avanza(bool bFissa, float Dt)
		{
			Tempo = bFissa ? Tempo + Dt : 0.f;
			// Un giro dura sette secondi: due per capire, tre e mezzo da vicino, uno e mezzo per tirarsi indietro.
			const float Giro = std::fmod(std::max(0.f, Tempo - 1.1f), 7.f);
			const bool bAltro = std::fmod(std::max(0.f, Tempo - 1.1f), 14.f) >= 7.f;
			const bool bDaVicino = bFissa && Tempo > 1.1f && Giro > 1.f && Giro < 4.6f;
			Vicino = Molla(Vicino, !bFissa ? 0.f : bDaVicino ? 1.f : Tempo > 1.1f ? 0.32f : 0.f, ViaVicino, 0.75f, Dt);
			Occhio = Molla(Occhio, bDaVicino ? (bAltro ? 1.f : -1.f) : 0.f, ViaOcchio, 0.6f, Dt);
			Sorpresa = Molla(Sorpresa, bFissa && Tempo < 0.9f ? 1.f : 0.f, ViaSorpresa, bFissa && Tempo < 0.9f ? 0.1f : 0.45f, Dt);
			Strizza = Molla(Strizza, bDaVicino ? 1.f : 0.f, ViaStrizza, 0.4f, Dt);
		}
	};
}
