// Regole di come si muovono i giganti, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_movenze.cpp
#ifndef LOGICA
#define LOGICA "../Unreal/Source/FuoriGiri/LogicaMovenze.h"
#endif
#include LOGICA
#include <cstdio>
using namespace Movenze;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }
int main()
{
	for (const float Dt : { 1.f / 30.f, 1.f / 60.f, 1.f / 144.f })
	{
		float X = 0.f, V = 0.f, Prima = 0.f, Massima = 0.f, PrimoPasso = -1.f, Oltre = 0.f;
		for (float T = 0.f; T < 5.f; T += Dt) { X = Molla(X, 1000.f, V, 0.8f, Dt); if (PrimoPasso < 0.f) { PrimoPasso = (X - Prima) / Dt; } Massima = std::max(Massima, (X - Prima) / Dt); Oltre = std::max(Oltre, X - 1000.f); Prima = X; }
		Prova(std::fabs(X - 1000.f) < 2.f, "la testa arriva dove deve");
		Prova(Oltre < 1.f, "e non passa oltre");
		Prova(PrimoPasso < 0.25f * Massima, "parte piano, non di scatto");
	}
	{
		// Uno schiaffo: 390 unita in tre decimi, gigante di scala 45. La mano che si vede deve essere quasi arrivata quando il gioco conta il colpo.
		float X = 420.f, V = 0.f, M = 420.f, MPrima = 420.f; const float Dt = 1.f / 60.f;
		for (float T = 0.75f; T < 1.05f; T += Dt) { M = 420.f - 390.f * Dolce(0.75f, 1.05f, T); X = Molla(X, M, V, RitardoMano(std::fabs(M - MPrima) / Dt / 45.f, 45.f), Dt); MPrima = M; }
		std::printf("       schiaffo: scarto %.0f unita su 390\n", X - M);
		Prova(X - M < 90.f, "lo schiaffo si vede quando colpisce");
	}
	Curiosita C; bool bDestro = false, bSinistro = false; float Massimo = 0.f, Salto = 0.f, Prima = 0.f, SorpresaA = 0.f; const float Dt = 1.f / 60.f;
	for (float T = 0.f; T < 16.f; T += Dt)
	{
		C.Avanza(true, Dt);
		if (T < 0.6f) { SorpresaA = std::max(SorpresaA, C.Sorpresa); }
		bDestro |= C.Occhio < -0.8f; bSinistro |= C.Occhio > 0.8f; Massimo = std::max(Massimo, C.Vicino); Salto = std::max(Salto, std::fabs(C.Vicino - Prima) / Dt); Prima = C.Vicino;
	}
	Prova(SorpresaA > 0.8f, "chi vede qualcosa si sorprende subito");
	Prova(bDestro && bSinistro, "si accosta prima con un occhio e poi con l'altro");
	Prova(Massimo > 0.9f, "arriva davvero vicino");
	Prova(Salto < 1.2f, "si avvicina con calma");
	for (float T = 0.f; T < 4.f; T += Dt) { C.Avanza(false, Dt); }
	Prova(C.Vicino < 0.02f && std::fabs(C.Occhio) < 0.02f && C.Strizza < 0.02f, "quando perde interesse torna su");
	std::printf(Errori ? "\n%d ERRORI\n" : "\nTutto a posto\n", Errori);
	return Errori;
}
