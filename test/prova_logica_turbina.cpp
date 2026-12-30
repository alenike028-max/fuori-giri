// Regole della turbina, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_turbina.cpp
#include "../Unreal/Source/FuoriGiri/LogicaTurbina.h"
#include <cstdio>
using namespace Turbina;
static int Errori = 0;
static void Vedi(bool Ok, const char* Cosa, float V) { std::printf("%s %s: %.2f\n", Ok ? "OK    " : "ERRORE", Cosa, V); Errori += !Ok; }

// Per quanti secondi, a ogni passaggio di pala, si puo partire e attraversare di corsa senza essere presi.
static float Finestra(int Pale, float Giro, float Verso)
{
	const float Tra = 2.f * Pi / Pale / Giro; int Buoni = 0; const int N = 400;
	for (int i = 0; i < N; ++i)
	{
		bool Preso = false; const float T0 = Tra * i / N;
		for (float x = -150.f; x < 150.f && !Preso; x += 5.f)
		{
			const float A = Verso * Giro * (T0 + (x + 150.f) / Corre);
			Preso = Colpisce(A, Pale, x, 0.f, 25.f) || Colpisce(A, Pale, x, 0.f, 95.f) || Colpisce(A, Pale, x, 0.f, 165.f);
		}
		Buoni += !Preso;
	}
	return Tra * Buoni / N;
}

int main()
{
	const float Calda = Finestra(PaleCalde, GiroCalma, 1.f), Fredda = Finestra(PaleFredde, GiroCalma, 1.f), Ritorno = Finestra(PaleFredde, GiroCalma, -1.f);
	Vedi(Calda > 0.55f, "finestra della girante calda, piano", Calda);
	Vedi(Fredda > 0.35f, "finestra di quella fredda, piano", Fredda);
	Vedi(Ritorno > 0.2f, "finestra al ritorno", Ritorno);
	Vedi(Finestra(PaleCalde, GiroGas, 1.f) < 0.1f, "col gas non si passa", Finestra(PaleCalde, GiroGas, 1.f));
	// Quattro secondi di ferro scuro: tanti metri di corsa, piu della distanza tra due scudi.
	Vedi(Corre * Brucia > 1500.f, "strada tra due vampate", Corre * Brucia);
	Vedi(!Rovente(0.f, 0) && Rovente(4.5f, 0) && !Rovente(5.1f, 0), "la piastra scotta solo alla fine del ciclo", 1.f);
	Vedi(Calore(3.5f, 0) > Calore(2.9f, 0), "prima di scottare avverte", Calore(3.5f, 0));
	std::printf("%s\n", Errori ? "CI SONO ERRORI" : "tutto bene");
	return Errori;
}
