#pragma once

// Regole della testata in C++ puro, senza Unreal: si possono provare anche fuori dal motore.
// Le camme spingono giu le punterie. Quando Bruno da gas l'albero accelera, e la punteria che risale lancia in alto chi ci sta sopra.
// Misure in centimetri, tempi in secondi.
#include <cmath>

namespace Testata
{
	enum class Fase { Calma, Avviso, Gas };

	constexpr float DurataCalma = 7.f;
	constexpr float DurataAvviso = 1.4f; // si sente il motore prendere fiato
	constexpr float DurataGas = 5.f;

	constexpr float Corsa = 200.f;       // quanto scende una punteria sotto la camma
	constexpr float GiroCalma = 1.35f;   // radianti al secondo
	constexpr float GiroGas = 4.2f;
	constexpr float Sfasa = 0.9f;        // da una colonna alla successiva: l'onda corre in avanti

	constexpr float RaggioPunteria = 150.f;
	constexpr float TraPunterie = 400.f; // da centro a centro, lungo la navata
	constexpr float VelocitaLancio = 600.f;  // sopra questa velocita di salita la punteria lancia
	constexpr float SpintaLancio = 1250.f;
	constexpr float Passerella = 400.f;  // la riparazione in alto: ci si arriva solo lanciati

	// Movimenti di Elia, uguali a quelli in EliaCharacter.cpp.
	constexpr float Corre = 650.f;
	constexpr float Salto = 630.f;
	constexpr float Gravita = 980.f * 1.6f;

	// Altezza del piano della punteria per un angolo dell'albero: zero a riposo, -Corsa in fondo.
	inline float Altezza(float Angolo)
	{
		const float C = std::cos(Angolo);
		return C > 0.f ? -Corsa * C * C * (3.f - 2.f * C) : 0.f;
	}

	inline float Velocita(float Angolo, float Giro)
	{
		const float C = std::cos(Angolo);
		return C > 0.f ? Corsa * 6.f * C * (1.f - C) * std::sin(Angolo) * Giro : 0.f;
	}

	struct Albero
	{
		Fase Corrente = Fase::Calma;
		float Tempo = 0.f;
		float Angolo = 0.f;
		float Giro = GiroCalma;

		float Durata() const { return Corrente == Fase::Calma ? DurataCalma : Corrente == Fase::Avviso ? DurataAvviso : DurataGas; }
		float AngoloDi(int Colonna, int Fila) const { return Angolo - Sfasa * Colonna + (Fila ? 1.6f : 0.f); }

		// Vero quando la fase cambia. L'albero ha un peso: accelera e rallenta, non scatta.
		bool Avanza(float Delta)
		{
			const float Voluto = Corrente == Fase::Gas ? GiroGas : GiroCalma;
			const float Passo = 4.f * Delta;
			Giro += Voluto - Giro > Passo ? Passo : Voluto - Giro < -Passo ? -Passo : Voluto - Giro;
			Angolo += Giro * Delta;
			Tempo += Delta;
			if (Tempo < Durata()) { return false; }
			Tempo -= Durata();
			Corrente = Corrente == Fase::Calma ? Fase::Avviso : Corrente == Fase::Avviso ? Fase::Gas : Fase::Calma;
			return true;
		}
	};
}
