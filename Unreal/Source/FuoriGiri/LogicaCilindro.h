#pragma once

// Regole del cilindro in C++ puro, senza Unreal: si possono provare anche fuori dal motore.
// Misure in centimetri, tempi in secondi.
#include <cmath>

namespace Cilindro
{
	enum class Fase { Calma, Avviso, Effetto, Finito };

	constexpr float Raggio = 1000.f;
	constexpr float Corsa = 1000.f;
	constexpr float AltezzaTestata = 1150.f;
	constexpr float SpessoreTestata = 50.f;
	constexpr float RaggioForo = 200.f;         // al centro del soffitto, porta alla candela
	constexpr float AltezzaNicchiaAlta = 450.f; // fuori portata del doppio salto: serve il pistone
	constexpr float DurataAvviso = 8.f;
	constexpr float DurataEffetto = 12.f;
	constexpr float DurataCalma = 16.f;
	constexpr float PrimaCalma = 14.f;
	constexpr int GiriPerAvviamento = 2;
	constexpr int RiparazioniTotali = 3;

	// Parte da fermo, accelera e torna sempre al punto piu basso alla fine.
	inline float AltezzaPistone(float TempoEffetto)
	{
		if (TempoEffetto <= 0.f || TempoEffetto >= DurataEffetto) { return 0.f; }
		const float Giri = GiriPerAvviamento * std::pow(TempoEffetto / DurataEffetto, 1.5f);
		return Corsa * 0.5f * (1.f - std::cos(6.2831853f * Giri));
	}

	// Salvi nelle nicchie (oltre il raggio), sotto il foro e nella camera della candela, sopra la testata.
	inline bool Schiacciato(float DistanzaDalCentro, float AltezzaPiano, float AltezzaPersona, float Piedi)
	{
		return DistanzaDalCentro < Raggio && DistanzaDalCentro > RaggioForo && Piedi < AltezzaTestata
			&& AltezzaPiano + AltezzaPersona > AltezzaTestata;
	}

	struct Orologio
	{
		Fase Corrente = Fase::Calma;
		float Tempo = 0.f;
		float Calma = PrimaCalma;
		int Avviamenti = 0;

		// Vero quando la fase cambia.
		bool Avanza(float Delta)
		{
			if (Corrente == Fase::Finito) { return false; }
			Tempo += Delta;
			const float Durata = Corrente == Fase::Calma ? Calma
				: Corrente == Fase::Avviso ? DurataAvviso : DurataEffetto;
			if (Tempo < Durata) { return false; }
			Tempo -= Durata;
			if (Corrente == Fase::Calma) { Corrente = Fase::Avviso; }
			else if (Corrente == Fase::Avviso) { Corrente = Fase::Effetto; ++Avviamenti; }
			else { Corrente = Fase::Calma; Calma = DurataCalma; }
			return true;
		}

		float Pistone() const { return Corrente == Fase::Effetto ? AltezzaPistone(Tempo) : 0.f; }
		void Ferma() { Corrente = Fase::Finito; Tempo = 0.f; }
	};
}
