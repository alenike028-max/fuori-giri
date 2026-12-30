#pragma once

// Il Battito nella coppa dell'olio, in C++ puro. Non vede: ascolta. Va dove ha sentito l'ultimo rumore, si ferma, tende l'orecchio;
// se li vicino sente ancora qualcosa, batte tre colpi e colpisce. Chi sta fermo non esiste.
// Misure in centimetri, tempi in secondi.
#include <cmath>

namespace Coppa
{
	enum class Stato { Vaga, Cerca, Ascolta, Colpisce };

	constexpr float PassoVaga = 130.f;
	constexpr float PassoCerca = 430.f;   // meno di chi corre
	constexpr float DurataAscolto = 3.2f;
	constexpr float DurataColpo = 1.1f;   // tre colpi, poi arriva
	constexpr float RaggioColpo = 270.f;
	constexpr float Vicino = 380.f;       // sentito qui mentre ascolta: attacca

	// Da quanto lontano si sente chi si muove cosi. Nell'olio ogni passo e uno sciacquio.
	inline float Rumore(float Velocita, bool bNellOlio)
	{
		if (Velocita < 40.f) { return 0.f; }
		if (Velocita < 300.f) { return bNellOlio ? 380.f : 90.f; }
		return bNellOlio ? 1500.f : 950.f;
	}
	constexpr float RumoreAtterra = 1100.f;
	constexpr float RumoreLavoro = 700.f;
	constexpr float RumoreVite = 4000.f;

	struct Orecchio
	{
		float X = 1750.f, Y = -250.f;
		float MetaX = 1750.f, MetaY = -250.f;
		Stato Ora = Stato::Vaga;
		float Tempo = 0.f;
		int Giro = 0;
		float Sordo = 0.f; // dopo un colpo, o mentre va verso una vite

		// Forza: da quanto lontano si sente quel rumore. Una vite che cade copre i passi per un po'.
		bool Sente(float Qx, float Qy, float Forza, bool bVite = false)
		{
			const float D = std::hypot(Qx - X, Qy - Y);
			if (D > Forza || Ora == Stato::Colpisce || (Sordo > 0.f && !bVite)) { return false; }
			MetaX = Qx; MetaY = Qy;
			if (bVite) { Sordo = 6.f; Ora = Stato::Cerca; Tempo = 0.f; return true; }
			if (Ora == Stato::Ascolta && D < Vicino && Tempo > 0.5f) { Ora = Stato::Colpisce; Tempo = 0.f; return true; }
			if (Ora == Stato::Vaga || Ora == Stato::Cerca) { Ora = Stato::Cerca; }
			return true;
		}

		// Vero nell'istante in cui il colpo arriva.
		bool Avanza(float Delta)
		{
			Tempo += Delta;
			Sordo -= Delta;
			if (Ora == Stato::Colpisce)
			{
				if (Tempo < DurataColpo) { return false; }
				Ora = Stato::Vaga; Tempo = 0.f; Sordo = 4.f; Prossimo();
				return true;
			}
			if (Ora == Stato::Ascolta)
			{
				if (Tempo >= DurataAscolto) { Ora = Stato::Vaga; Tempo = 0.f; Prossimo(); }
				return false;
			}
			const float D = std::hypot(MetaX - X, MetaY - Y), Passo = (Ora == Stato::Cerca ? PassoCerca : PassoVaga) * Delta;
			if (D <= Passo + 60.f)
			{
				if (Ora == Stato::Cerca) { Ora = Stato::Ascolta; Tempo = 0.f; } else { Prossimo(); }
				return false;
			}
			X += (MetaX - X) / D * Passo; Y += (MetaY - Y) / D * Passo;
			return false;
		}

		void Prossimo()
		{
			// Un giro lento attorno al lago, che passa vicino a dove c'e da lavorare.
			static const float Ronda[][2] = { { 2300.f, -900.f }, { 3400.f, -350.f }, { 4900.f, 700.f }, { 3900.f, 1000.f }, { 2200.f, 700.f }, { 900.f, 200.f } };
			Giro = (Giro + 1) % 6; MetaX = Ronda[Giro][0]; MetaY = Ronda[Giro][1];
		}
	};
}
