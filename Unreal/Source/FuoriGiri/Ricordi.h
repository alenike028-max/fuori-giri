#pragma once

#include "CoreMinimal.h"

// Un foglietto nascosto in ogni luogo, un po' fuori strada. Due righe ciascuno: insieme raccontano di Vera, di Nina e di quella notte.
// Scarto: in avanti e a destra rispetto a dove si comincia, in centimetri. Se li non c'e posto, si cerca attorno.
namespace Ricordi
{
	struct FFoglio { const TCHAR* Mappa; FVector2D Scarto; const TCHAR* Cosa; const TCHAR* Testo; };
	inline const FFoglio Tutti[] = {
		{ TEXT("a2_aspirazione"), FVector2D(320.f, -170.f), TEXT("Scontrino di un distributore"), TEXT("Dietro, a penna: «Valigie nel baule, finestrini giù. Va benissimo. V.»") },
		{ TEXT("a3_cilindri"), FVector2D(620.f, 380.f), TEXT("Biglietto da visita, Serra Garage"), TEXT("Sul retro, un'altra mano: «Mi hanno detto che lei è il più bravo.»") },
		{ TEXT("c1_testata"), FVector2D(60.f, -170.f), TEXT("Angolo di una cartolina"), TEXT("«Mamma, la macchina adesso canta. L'ha messa a posto uno che ci appoggia l'orecchio.»") },
		{ TEXT("e1_turbina"), FVector2D(-70.f, 190.f), TEXT("Scheda di lavoro, bruciata da un lato"), TEXT("Distribuzione: rifatta. Firma: Elia. La casella «coppia di serraggio» è vuota.") },
		{ TEXT("a4_coppa_dell_olio"), FVector2D(330.f, 0.f), TEXT("Foglio unto, piegato in quattro"), TEXT("«La cliente dice che fa un rumore. Io non lo sento. Torni se peggiora.» Non è tornata.") },
		{ TEXT("a5_raffreddamento"), FVector2D(430.f, 190.f), TEXT("Fotografia sbiadita dall'acqua"), TEXT("Una bambina sul sedile dietro, la fronte contro il finestrino. Sul bordo: «Nina, 6 anni».") },
		{ TEXT("d3_ventola"), FVector2D(330.f, 330.f), TEXT("Ritaglio di giornale"), TEXT("Il meccanico della Salita del Passo vende l'auto che lo ha fatto vincere: «Va a una persona che la tratterà bene».") },
		{ TEXT("c2_serbatoio"), FVector2D(180.f, -430.f), TEXT("Ricevuta del pieno"), TEXT("24 ottobre, ore 22:10. Quaranta litri. Ne ha usati tre.") },
		{ TEXT("a6_impianto_elettrico"), FVector2D(260.f, -260.f), TEXT("Etichetta su un fusibile"), TEXT("«Se salta questo, chiama Elia.» Il numero è stato cancellato con cura.") },
		{ TEXT("f1_radio"), FVector2D(220.f, 300.f), TEXT("Cassetta senza custodia"), TEXT("Sul cartoncino: «Per il viaggio, lato B». La stessa canzone, sette volte.") },
		{ TEXT("a9_autostrada"), FVector2D(520.f, 330.f), TEXT("Candelina da torta, ancora nella carta"), TEXT("È un sette. Non l'ha accesa nessuno.") },
		{ TEXT("d4_il_banco"), FVector2D(260.f, -520.f), TEXT("Foglietto staccato dalla custodia"), TEXT("«Prima la coppia, poi la riga. MAI il contrario.» È la tua scrittura.") },
		{ TEXT("d6_blocchetto"), FVector2D(360.f, 160.f), TEXT("Portachiavi di stoffa"), TEXT("Due lettere cucite a mano, una V e una N. Quando la chiave gira, si toccano.") },
		{ TEXT("c4_abitacolo"), FVector2D(-60.f, 380.f), TEXT("Lista della spesa"), TEXT("«Torta. Candeline. Il regalo di Nina. Macchina dal meccanico (fatto).»") },
		{ TEXT("d1_cambio"), FVector2D(30.f, -130.f), TEXT("Foglietto di Sara, mai consegnato"), TEXT("«Perché Elia non firma più le schede? Sono tre anni.»") },
		{ TEXT("d2_freni"), FVector2D(-160.f, -190.f), TEXT("Copia di un verbale"), TEXT("Una riga sola, sottolineata: «Nessuna traccia di frenata».") },
		{ TEXT("d5_sospensioni"), FVector2D(-130.f, 95.f), TEXT("Pezzo di un cippo chilometrico"), TEXT("Chilometro 14, dove la strada piega. Ogni ottobre qualcuno ci lascia dei fiori.") },
		{ TEXT("f2_parabrezza"), FVector2D(-60.f, -160.f), TEXT("Tagliando dell'assicurazione"), TEXT("Scaduto il 24 ottobre di tre anni fa. Nessuno lo ha rinnovato.") },
		{ TEXT("a7_distribuzione"), FVector2D(-40.f, 100.f), TEXT("Fattura, pagata in contanti"), TEXT("Distribuzione, cinghia, manodopera. In fondo: «Grazie di cuore. V.»") },
	};
	constexpr int32 Quanti = UE_ARRAY_COUNT(Tutti);
	inline int32 Numero(const FString& Mappa)
	{
		for (int32 k = 0; k < Quanti; ++k) { if (Mappa.EndsWith(Tutti[k].Mappa)) { return k; } }
		return INDEX_NONE;
	}
}
