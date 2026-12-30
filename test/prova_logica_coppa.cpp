// Regole del Battito, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_coppa.cpp
#include "../Unreal/Source/FuoriGiri/LogicaCoppa.h"
#include <cstdio>
using namespace Coppa;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }

int main()
{
	const float D = 1.f / 60.f;
	{ // Fermo sulla sua strada: gli passa accanto e se ne va.
		Orecchio B; bool Colpo = false;
		for (int i = 0; i < 60 * 60; ++i) { Colpo |= B.Avanza(D); }
		Prova(!Colpo, "chi sta fermo non viene mai colpito");
	}
	{ // Chi continua a correre avanti e indietro nello stesso posto viene preso.
		Orecchio B; bool Colpo = false; float T = 0.f;
		for (; T < 30.f && !Colpo; T += D) { B.Sente(B.X > 2300.f ? 2000.f : 2010.f, 0.f, Rumore(650.f, false)); Colpo = B.Avanza(D); }
		Prova(Colpo && T > 2.f, "chi fa rumore sul posto viene preso, ma non subito");
	}
	{ // Sentito una volta, chi si ferma si salva.
		Orecchio B; B.Sente(2000.f, 400.f, 1000.f); bool Colpo = false;
		for (int i = 0; i < 60 * 12; ++i) { Colpo |= B.Avanza(D); }
		Prova(!Colpo && B.Ora == Stato::Vaga, "un rumore solo, poi silenzio: si allontana");
	}
	{ // La vite lo porta via e copre chi corre.
		Orecchio B; B.X = 2600.f; B.Y = 500.f; B.Sente(5000.f, 0.f, RumoreVite, true); bool Sentito = false;
		for (int i = 0; i < 60 * 4; ++i) { Sentito |= B.Sente(B.X, B.Y - 300.f, Rumore(650.f, false)); B.Avanza(D); }
		Prova(!Sentito && B.X > 4000.f, "la vite lo attira e copre i passi");
	}
	Prova(Rumore(260.f, false) < 100.f && Rumore(650.f, true) > Rumore(650.f, false), "piano non si sente; nell'olio si sente di piu");
	Prova(PassoCerca < 650.f, "chi corre e piu svelto di lui");
	std::printf("%s\n", Errori ? "CI SONO ERRORI" : "tutto bene");
	return Errori;
}
