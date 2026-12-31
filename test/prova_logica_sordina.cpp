// Regole di come l'ambiente si abbassa sotto le voci, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_sordina.cpp
#ifndef LOGICA
#define LOGICA "../Unreal/Source/FuoriGiri/LogicaSordina.h"
#endif
#include LOGICA
#include <cstdio>
using namespace Sordina;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }
int main()
{
	const float Elia = -18.9f, Vera = -20.4f, Vento = -14.5f, Pioggia = -18.5f, Fondo = -27.f;
	Prova(Quanto(Fondo, 0.45f, Elia) == 1.f, "il fondo della sala e gia basso: non si tocca");
	Prova(Quanto(Vento, 0.f, Elia) == 1.f, "un rumore spento non si tocca");
	const float V = Quanto(Vento, 0.75f, Elia), N = Quanto(Pioggia, 0.77f, Vera);
	Prova(V > 0.2f && V < 0.5f, "il vento della Ventola cala molto");
	Prova(std::fabs(Vento + Decibel(0.75f * V) - (Elia - Stacco)) < 0.1f, "e arriva giusto sotto la voce");
	Prova(N > 0.3f && N < 0.8f, "la pioggia del sogno cala, ma resta");
	Prova(Quanto(Vento, 1.1f, Vera) >= Resta && Quanto(0.f, 1.f, -60.f) == Resta, "niente si spegne del tutto");
	Prova(Quanto(Vento, 0.4f, Elia) > Quanto(Vento, 0.8f, Elia), "piu e forte, piu cala");
	std::printf(Errori ? "%d errori\n" : "Tutto a posto\n", Errori);
	return Errori;
}
