// Regole del fanale, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_fanale.cpp
#include "../Unreal/Strumenti/da_fare/fanale/LogicaFanale.h"
#include <algorithm>
#include <cstdio>
using namespace Fanale;
static int Errori = 0;
static void Vedi(bool Ok, const char* Cosa, float V) { std::printf("%s %s: %.2f\n", Ok ? "OK    " : "ERRORE", Cosa, V); Errori += !Ok; }

// Elia, come in EliaCharacter.cpp: un salto solo, di corsa, con il corpo che non deve sporgere dal bordo.
constexpr float Corre = 650.f, Salto = 630.f, Peso = 1568.f, Corpo = 35.f;
static float Vuoto(const Piano& A, const Piano& B)
{
	const float X = std::max(0.f, std::fabs(A.X - B.X) - (A.LungoX + B.LungoX) / 2.f), Y = std::max(0.f, std::fabs(A.Y - B.Y) - (A.LungoY + B.LungoY) / 2.f);
	return std::sqrt(X * X + Y * Y);
}
static float Gittata(float Sale) { const float D = Salto * Salto - 2.f * Peso * Sale; return D < 0.f ? -1.f : Corre * (Salto + std::sqrt(D)) / Peso; }
static bool Dentro(const Piano& P, float x, float y, float Margine = Corpo) { return std::fabs(x - P.X) <= P.LungoX / 2.f - Margine && std::fabs(y - P.Y) <= P.LungoY / 2.f - Margine; }

int main()
{
	// La strada a piedi: ogni salto riesce con un salto solo, e ne resta un pezzo.
	float Peggio = 9999.f;
	for (const Tratto& T : Strada)
	{
		const Piano &A = Piani[T.Da], &B = Piani[T.A];
		const float Resta = Gittata(B.Z - A.Z) - Vuoto(A, B) - 2.f * Corpo;
		if (Resta < 100.f) { std::printf("  tratto %d-%d: resta %.0f\n", T.Da, T.A, Resta); }
		Peggio = std::min(Peggio, Resta);
	}
	Vedi(Peggio >= 100.f, "il salto piu difficile: centimetri che avanzano", Peggio);

	// Chi ripara ha il pavimento sotto i piedi: sta a mezzo metro dal punto (EliaCharacter.cpp, TuttiGesti), dalla sua parte.
	for (const Guasto& G : Guasti)
	{
		const Piano& P = Piani[G.Dove]; const float x = G.X + 55.f * G.FuoriX, y = G.Y + 55.f * G.FuoriY, Alto = G.Z - P.Z;
		Vedi(Dentro(P, x, y, 10.f), "davanti al guasto c'e pavimento", x);
		Vedi(Alto > 80.f && Alto < 150.f, "il guasto e all'altezza delle mani", Alto);
		const float Q = NelFascio(x, y, P.Z + 92.f) ? Scotta(x) : 0.f; Vedi(Q < 0.05f, "chi ripara non si scotta", Q);
	}

	// L'ombra: piu ci si avvicina alla lampada, piu e grande.
	Vedi(Grandezza(1200.f) > Grandezza(1400.f) && Grandezza(1400.f) > Grandezza(2000.f), "avvicinandosi l'ombra cresce", Grandezza(1200.f) / Grandezza(2000.f));
	Vedi(!NelFascio(600.f, 400.f, 612.f) && !NelFascio(1900.f, 1010.f, 692.f), "di lato alla lampada non c'e luce", 0.f);

	// Ogni posto dove si puo stare davanti alla lampada: chi si fa vedere ci riesce prima di scottarsi.
	int Posti = 0; float Lento = 0.f, Caldo = 0.f, Presto = 99.f;
	for (int k : { 4, 5 }) { for (float x = 900.f; x < 2560.f; x += 10.f) { for (float y = -260.f; y <= 660.f; y += 10.f)
	{
		if (!Dentro(Piani[k], x, y) || !NelFascio(x, y, 612.f) || Grandezza(x) < Soglia) { continue; }
		++Posti; float Visto = 0.f, Calore = CalorePartenza, T = 0.f;
		while (Visto < 1.f && T < 20.f) { Visto = Vede(Visto, true, x, 1.f / 60.f); Calore = Riscalda(Calore, true, x, 1.f, 1.f / 60.f); T += 1.f / 60.f; }
		Lento = std::max(Lento, T); Presto = std::min(Presto, T); Caldo = std::max(Caldo, Calore);
	} } }
	Vedi(Posti > 200, "posti buoni per farsi vedere", static_cast<float>(Posti));
	Vedi(Lento < 3.2f, "nel posto peggiore ci vogliono secondi", Lento);
	Vedi(Presto > 1.f, "nel posto migliore non e un lampo", Presto);
	Vedi(Caldo < 0.75f, "calore massimo di chi si fa vedere", Caldo);

	// Il calore: chi attraversa di corsa non si scotta, chi si ferma a lungo si; di lato passa.
	{
		float C = 0.f, Punta = 0.f; for (float x = 1155.f; x < 1560.f; x += Corre / 60.f) { C = Riscalda(C, true, x, 1.f, 1.f / 60.f); Punta = std::max(Punta, C); }
		Vedi(Punta > 0.f && Punta < 0.2f, "attraversare di corsa la luce scalda, al massimo", Punta);
		float T = 0.f; C = 0.f; while (C < 1.f && T < 60.f) { C = Riscalda(C, true, 1155.f, 1.f, 1.f / 60.f); T += 1.f / 60.f; }
		Vedi(T > 3.5f && T < 9.f, "fermo davanti al vetro: secondi prima di scottarsi", T);
		T = 0.f; while (C > 0.f && T < 60.f) { C = Riscalda(C, false, 600.f, 1.f, 1.f / 60.f); T += 1.f / 60.f; }
		Vedi(T < 4.f, "di lato si raffredda in secondi", T);
	}

	// La frenata: il cartello esce dalla nebbia, l'auto si ferma prima, e resta ferma.
	Vedi(Distanza(0.f) > Nebbia, "quando Sara grida il cartello non si vede ancora", Distanza(0.f));
	Vedi(Distanza(Reazione) < Nebbia, "quando Bruno frena si vede", Distanza(Reazione));
	bool bScende = true, bToccato = false; for (float T = 0.f; T < 12.f; T += 0.02f) { bScende &= Distanza(T + 0.02f) <= Distanza(T) + 1e-4f; bToccato |= Distanza(T) < Margine - 0.01f; }
	Vedi(bScende && !bToccato, "si avvicina sempre e non lo tocca mai", Distanza(12.f));
	Vedi(std::fabs(Distanza(12.f) - Margine) < 0.01f && Velocita(12.f) == 0.f && Velocita(Ferma()) < 0.01f, "si ferma dopo secondi", Ferma());
	{
		const float dt = 0.001f; float Passata = 0.f; for (float T = 0.f; T < 12.f; T += dt) { Passata += Velocita(T + dt / 2.f) * dt; }
		Vedi(std::fabs(Passata - (Distanza(0.f) - Margine)) < 0.05f, "la strada passata torna con la velocita", Passata);
	}

	// La falena: gira attorno alla lampada senza toccarla, e a ogni giro passa davanti alla luce.
	float Vicina = 9999.f; int Davanti = 0; const int N = 6000;
	for (int i = 0; i < N; ++i)
	{
		float x, y, z; Falena(60.f * i / N, x, y, z);
		if (x > 390.f && x < 1010.f) { Vicina = std::min(Vicina, std::sqrt(y * y + (z - LampadaZ) * (z - LampadaZ))); }
		Davanti += NelFascio(x, y, z);
	}
	Vedi(Vicina > 60.f + 68.f, "la falena, ali comprese, resta fuori dal vetro della lampada", Vicina); // raggio del vetro piu mezza apertura
	Vedi(Davanti > N / 10 && Davanti < N * 6 / 10, "per quanta parte del giro fa ombra", 100.f * Davanti / N);

	// Prima di stringere la ghiera la luce trema, ma non si spegne mai del tutto.
	float Meno = 9.f, Piu = 0.f; for (float T = 0.f; T < 40.f; T += 0.01f) { Meno = std::min(Meno, Tremolio(T)); Piu = std::max(Piu, Tremolio(T)); }
	Vedi(Meno > 0.08f && Piu < 0.85f && Piu - Meno > 0.3f, "la luce trema tra poco e molto", Piu - Meno);
	std::printf("%s\n", Errori ? "CI SONO ERRORI" : "tutto bene");
	return Errori;
}
