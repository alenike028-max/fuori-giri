// Regole della testata, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_testata.cpp
#include "../Unreal/Source/FuoriGiri/LogicaTestata.h"
#include <cstdio>
using namespace Testata;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }
int main()
{
	Albero A; Fase Prima = A.Corrente; int Volte = 0; bool bAnnunciato = true; float LentoMax = 0.f, GasMax = 0.f, Basso = 0.f, Alto = -999.f;
	for (float T = 0.f; T < 60.f; T += 0.01f)
	{
		if (A.Avanza(0.01f)) { if (A.Corrente == Fase::Gas) { ++Volte; bAnnunciato &= Prima == Fase::Avviso; } Prima = A.Corrente; }
		const float H = Altezza(A.AngoloDi(0, 0)), V = Velocita(A.AngoloDi(0, 0), A.Giro);
		if (H < Basso) { Basso = H; }
		if (H > Alto) { Alto = H; }
		if (A.Giro < GiroCalma + 0.01f && V > LentoMax) { LentoMax = V; }
		if (A.Corrente == Fase::Gas && V > GasMax) { GasMax = V; }
	}
	Prova(Volte >= 3 && bAnnunciato && DurataAvviso >= 1.f, "il gas e sempre annunciato almeno un secondo prima");
	Prova(Basso < -Corsa + 2.f && Alto == 0.f, "la punteria fa tutta la corsa e torna a zero");
	Prova(LentoMax < VelocitaLancio * 0.7f, "al minimo nessuna punteria lancia");
	Prova(GasMax > VelocitaLancio * 1.15f, "con il gas la punteria lancia");
	// La velocita dichiarata e davvero quella del movimento.
	float Scarto = 0.f;
	for (float G = 0.f; G < 6.283f; G += 0.01f) { const float D = (Altezza(G + 0.0005f) - Altezza(G - 0.0005f)) / 0.001f - Velocita(G, 1.f); if (std::fabs(D) > Scarto) { Scarto = std::fabs(D); } }
	Prova(Scarto < 2.f, "velocita e altezza vanno d'accordo");
	// Il lancio parte appena la punteria supera la velocita giusta, quando e ancora in basso.
	float Parte = 0.f;
	for (float G = 0.f; G < 3.1416f; G += 0.001f) { if (Velocita(G, GiroGas) > VelocitaLancio) { Parte = Altezza(G); break; } }
	const float Doppio = 2.f * Salto * Salto / (2.f * Gravita), Lancio = Parte + (SpintaLancio * SpintaLancio + Salto * Salto) / (2.f * Gravita);
	std::printf("salti: %.0f doppio, lanciato da %.0f fino a %.0f\n", Doppio, Parte, Lancio);
	Prova(Doppio < Passerella - 60.f, "senza lancio la passerella non si raggiunge");
	Prova(Lancio > Passerella + 40.f, "lanciati, con il secondo salto, si arriva alla passerella con agio");
	Prova(Doppio > Corsa, "anche da una punteria in fondo si risale sulla vicina con il doppio salto");
	Prova(TraPunterie - 2.f * RaggioPunteria < Corre * 2.f * Salto / Gravita * 0.5f, "tra due punterie basta un salto corto");
	// Al minimo, ogni punteria resta su abbastanza da aspettarci sopra.
	float Su = 0.f; for (float T = 0.f; T < 6.2832f / GiroCalma; T += 0.01f) { if (Altezza(GiroCalma * T) > -40.f) { Su += 0.01f; } }
	Prova(Su > 2.f, "al minimo una punteria resta alta almeno due secondi");
	return Errori;
}
