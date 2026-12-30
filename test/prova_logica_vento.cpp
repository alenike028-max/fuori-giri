// Regole del vento, senza Unreal. Dal prompt di Visual Studio: cl /EHsc /std:c++17 test\prova_logica_vento.cpp
#include "../Unreal/Source/FuoriGiri/LogicaVento.h"
#include <cstdio>
using namespace Vento;
static int Errori = 0;
static void Prova(bool Ok, const char* Cosa) { std::printf("%s %s\n", Ok ? "OK    " : "ERRORE", Cosa); Errori += !Ok; }
int main()
{
	const Ritmo Ritmi[] = { RitmoFiltro, RitmoStrappo, RitmoVolo };
	for (const Ritmo& R : Ritmi)
	{
		Respiro A; A.R = R;
		bool bAnnunciata = true, bFuori = true; float Massimo = 0.f; int Ondate = 0; Fase Prima = A.Corrente;
		for (float T = 0.f; T < 40.f; T += 0.02f)
		{
			if (A.Avanza(0.02f)) { if (A.Corrente == Fase::Ondata) { ++Ondate; bAnnunciata &= Prima == Fase::Avviso; } Prima = A.Corrente; }
			if (A.Corrente != Fase::Ondata) { bFuori &= A.Forza() == 0.f; }
			if (A.Forza() > Massimo) { Massimo = A.Forza(); }
		}
		Prova(Ondate >= 4 && bAnnunciata && R.Avviso >= 1.f, "ogni ondata e annunciata almeno un secondo prima");
		Prova(bFuori && Massimo > 0.99f, "il vento soffia solo durante l'ondata");
	}
	const float Fermo = DistanzaSalto(0.f), Filtro = DistanzaSalto(VelocitaFiltro), Volo = DistanzaSalto(VelocitaVolo);
	std::printf("salti: %.0f senza vento, %.0f nel filtro, %.0f nel volo\n", Fermo, Filtro, Volo);
	Prova(Fermo + Scatto + Margine < VuotoFiltro, "senza vento il vuoto del filtro non si supera, neanche con lo scatto");
	Prova(Filtro > VuotoFiltro * 1.15f, "con il vento il vuoto del filtro si supera con agio");
	Prova(Filtro + Margine < VuotoVolo + 200.f && Volo > VuotoVolo * 1.15f, "il volo chiede il vento piu forte, con agio");
	Prova(Volo + Margine + Scatto < VuotoVolo + PedanaVolo, "chi prende tutta l'ondata non scavalca la pedana");
	Prova(SbandataTerra < Corsa * 0.6f, "la spirale sbanda ma si riesce a tenere la direzione");
	Prova(RitmoFiltro.Ondata > 1.6f && RitmoVolo.Ondata > 1.6f, "un'ondata dura piu di un doppio salto");
	Prova((RitmoStrappo.Calma + RitmoStrappo.Avviso) * Corsa > 2200.f, "tra due ondate si raggiunge il riparo successivo");
	const float Scatti = 3.f * (Scatto - 0.18f * Corsa); // quanto si guadagna scattando controvento
	Prova((TiroStrappo - Corsa) * (RitmoStrappo.Ondata - 0.35f) - Scatti > Larghezza, "senza riparo lo strappo vince, anche correndo e scattando dalla parete opposta");
	return Errori;
}
