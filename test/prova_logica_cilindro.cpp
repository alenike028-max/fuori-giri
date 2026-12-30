// Regole del cilindro, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_cilindro.cpp
#include "../Unreal/Source/FuoriGiri/LogicaCilindro.h"
#include <cstdio>
using namespace Cilindro;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }
int main()
{
	Prova(AltezzaPistone(0.f) == 0.f && AltezzaPistone(DurataEffetto) == 0.f, "il pistone parte e finisce in basso");
	float Massimo = 0.f, Passaggio = 0.f;
	for (float T = 0.f; T < DurataEffetto; T += 0.01f)
	{
		const float H = AltezzaPistone(T);
		if (H > Massimo) { Massimo = H; }
		if (Passaggio == 0.f && H >= AltezzaNicchiaAlta) { Passaggio = (H - AltezzaPistone(T - 0.01f)) / 0.01f; }
	}
	Prova(Massimo > 995.f && Massimo <= Corsa + 1.f, "arriva in cima");
	Prova(Passaggio > 100.f && Passaggio < 500.f, "al primo giro si riesce a scendere nella nicchia alta");
	Prova(Schiacciato(500.f, 980.f, 180.f, 980.f), "in cima, fuori dal foro, si viene schiacciati");
	Prova(!Schiacciato(500.f, 900.f, 180.f, 900.f), "poco sotto la cima si e ancora salvi");
	Prova(!Schiacciato(50.f, 1000.f, 180.f, 1000.f), "sotto il foro si passa");
	Prova(!Schiacciato(500.f, 1000.f, 180.f, AltezzaTestata + SpessoreTestata), "nella camera della candela si e salvi");
	Prova(!Schiacciato(1200.f, 1000.f, 180.f, 0.f), "in nicchia si e salvi");
	Orologio O; float T = 0.f; bool Effetto = false;
	while (T < 60.f && O.Avviamenti < 2) { O.Avanza(0.02f); T += 0.02f; Effetto |= O.Corrente == Fase::Effetto; }
	Prova(Effetto && O.Avviamenti == 2, "dopo la calma il motore riparte da solo");
	O.Ferma(); Prova(!O.Avanza(100.f) && O.Pistone() == 0.f, "dopo il finale resta fermo");
	return Errori;
}
