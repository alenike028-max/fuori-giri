#pragma once

// Regole del condotto di aspirazione in C++ puro, senza Unreal: si possono provare anche fuori dal motore.
// Misure in centimetri, tempi in secondi. Si avanza lungo X, verso il motore.
#include <cmath>

namespace Vento
{
	enum class Fase { Calma, Avviso, Ondata };

	struct Ritmo { float Calma, Avviso, Ondata; };
	constexpr Ritmo RitmoFiltro{ 2.4f, 1.2f, 3.4f }; // lunga: chi salta quando sente la spinta deve farcela
	constexpr Ritmo RitmoStrappo{ 3.2f, 1.2f, 2.2f };
	constexpr Ritmo RitmoVolo{ 1.2f, 1.f, 4.5f };

	// Quanto corre l'aria: chi salta viene portato fino a questa velocita.
	constexpr float VelocitaFiltro = 1500.f;
	constexpr float VelocitaVolo = 2000.f;
	constexpr float SpintaInAria = 4000.f;   // accelerazione di chi e in volo
	constexpr float TiroStrappo = 1750.f;    // a terra, verso lo strappo: piu della corsa, serve un riparo
	constexpr float SbandataTerra = 330.f;   // la spirale della ventola butta di qua e di la: meno della corsa
	constexpr float SbandataInAria = 420.f;
	constexpr float GiroSpirale = 1.9f;      // secondi per tornare dalla stessa parte
	constexpr float Larghezza = 900.f;       // da una parete all'altra

	// Vuoti da superare: troppo larghi per un salto normale, comodi con il vento.
	constexpr float VuotoFiltro = 1400.f;
	constexpr float VuotoVolo = 2000.f;
	constexpr float PedanaVolo = 1700.f;     // lunga: chi prende tutta l'ondata non deve scavalcarla

	// Movimenti di Elia, uguali a quelli in EliaCharacter.cpp.
	constexpr float Corsa = 650.f;
	constexpr float Salto = 630.f;
	constexpr float Gravita = 980.f * 1.6f;
	constexpr float Scatto = 270.f;
	constexpr float Margine = 0.15f * Corsa + 70.f; // salto in ritardo dal bordo e larghezza del corpo

	struct Respiro
	{
		Ritmo R = RitmoFiltro;
		Fase Corrente = Fase::Calma;
		float Tempo = 0.f;

		float Durata() const { return Corrente == Fase::Calma ? R.Calma : Corrente == Fase::Avviso ? R.Avviso : R.Ondata; }

		// Vero quando la fase cambia.
		bool Avanza(float Delta)
		{
			Tempo += Delta;
			if (Tempo < Durata()) { return false; }
			Tempo -= Durata();
			Corrente = Corrente == Fase::Calma ? Fase::Avviso : Corrente == Fase::Avviso ? Fase::Ondata : Fase::Calma;
			return true;
		}

		// Da 0 a 1: sale in fretta, tiene, cala dolcemente.
		float Forza() const
		{
			if (Corrente != Fase::Ondata) { return 0.f; }
			const float Sale = Tempo / 0.3f;
			const float Cala = (R.Ondata - Tempo) / 0.4f;
			const float F = Sale < Cala ? Sale : Cala;
			return F < 0.f ? 0.f : F > 1.f ? 1.f : F;
		}
	};

	// Quanto lontano porta un doppio salto fatto correndo, con l'aria che spinge a quella velocita (zero: aria ferma).
	inline float DistanzaSalto(float VelocitaAria)
	{
		float X = 0.f, Z = 0.f, Vx = Corsa, Vz = Salto;
		bool bSecondo = false;
		for (float T = 0.f; T < 5.f; T += 0.005f)
		{
			if (Vx < VelocitaAria) { Vx += SpintaInAria * 0.005f; }
			if (!bSecondo && Vz <= 0.f) { Vz = Salto; bSecondo = true; }
			Vz -= Gravita * 0.005f;
			X += Vx * 0.005f;
			Z += Vz * 0.005f;
			if (Z < 0.f) { break; }
		}
		return X;
	}
}
