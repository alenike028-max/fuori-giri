#include "BulloneGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Gigante.h"
#include "Kismet/GameplayStatics.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Raggio = 1000.f, Alta = 1200.f;
	constexpr float Leva = 772.f;       // dal centro del bullone alla punta della chiave
	constexpr float Parte = 160.f;      // l'angolo della chiave quando il bullone e lento
	constexpr float InizioTubo = 985.f, FineTubo = InizioTubo + 6400.f;
	constexpr float Corre = 2300.f;     // l'ondata, centimetri al secondo
	const float Setti[] = { 2500.f, 4050.f, 5600.f };
	const FLinearColor Calda(1.f, 0.76f, 0.46f);
	const FLinearColor Fredda(0.55f, 0.70f, 1.f);
	const FLinearColor Rossa(1.f, 0.16f, 0.05f);
	const FLinearColor Vernice(1.f, 0.80f, 0.42f);
}

void ABulloneGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(-830.f, 0.f, 100.f)));
}

void ABulloneGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.3f);
		const FVector Bocca(0.f, InizioTubo + 300.f, 190.f);
		SuonoScarico = S->Ciclo(TEXT("ciclo_vapore"), 0.f, &Bocca);
	}
	Adesso(TEXT("Guarda da vicino il bullone"), TEXT("I colpi vengono da qui. Avvicinati.|Davanti a te c'è una riga di vernice gialla, sul blocco: toccala tenendo premuto E."));
	Recita({ { 2.6f, TEXT("ELIA: Eri tu.") }, { 1.6f, TEXT("ELIA: Un quarto di giro, e un rumore da niente.") } });
}

bool ABulloneGameMode::Attivo(int32 Quale) const
{
	switch (Quale)
	{
	case Riga: return !bScelta;
	case Chiave: return bScelta && Finale.IsEmpty();
	case Verita: return TempoStretto > 0.f && Finale.IsEmpty() && !StaRecitando();
	default: return true;
	}
}

void ABulloneGameMode::Costruisci()
{
	Pezzo(TEXT("bull_piano"), FVector::ZeroVector);
	Testa = Pezzo(TEXT("bull_testa"), FVector::ZeroVector, 90.f); // la sua riga: un quarto di giro prima di quella sul blocco
	Pezzo(TEXT("bull_riga"), FVector::ZeroVector, 180.f);
	Attrezzo = Pezzo(TEXT("bull_chiave"), FVector::ZeroVector, Parte);
	Pezzo(TEXT("bull_volta"), FVector(0.f, 0.f, Alta));
	Solido(FVector(0.f, 0.f, -35.f), FVector(2200.f, 2200.f, 50.f));
	Solido(FVector(0.f, 0.f, 14.f), FVector(630.f, 630.f, 28.f), 0.f, Tondo);
	Solido(FVector(0.f, 0.f, 68.f), FVector(520.f, 520.f, 136.f), 0.f, Tondo);
	for (int32 k = 0; k < 12; ++k)
	{
		if (k == 3) { continue; } // a destra di chi entra si apre lo scarico
		const float A = 30.f * k;
		const FVector P = FRotator(0.f, A, 0.f).Vector() * Raggio;
		if (k != 6) { Pezzo(k % 2 ? TEXT("bull_parete_1") : TEXT("bull_parete_0"), P, A + 90.f); }
		Solido(P + FRotator(0.f, A, 0.f).Vector() * 30.f + FVector(0.f, 0.f, 600.f), FVector(60.f, 560.f, 1300.f), A);
	}
	// Da dove si arriva: la parete con il cunicolo.
	Pezzo(TEXT("varco_acciaio"), FVector(-985.f, 0.f, 107.f), 180.f);
	for (const float Y : { -1.f, 1.f }) { Forma(Cubo, FVector(-1012.f, 188.f * Y, 600.f), FVector(50.f, 176.f, 1300.f), FLinearColor(0.20f, 0.20f, 0.21f)); }
	Forma(Cubo, FVector(-1012.f, 0.f, 735.f), FVector(50.f, 210.f, 1030.f), FLinearColor(0.20f, 0.20f, 0.21f));

	// Lo scarico: otto tubi in fila, tre setti con le lamiere forate, la bocca cromata.
	Pezzo(TEXT("bull_flangia"), FVector(0.f, InizioTubo - 8.f, 0.f));
	for (int32 k = 0; k < 8; ++k) { Tubi.Add(Pezzo(TEXT("bull_tubo"), FVector(0.f, InizioTubo + 800.f * (k + 1), 0.f))); }
	Pezzo(TEXT("bull_bocca"), FVector(0.f, FineTubo + 128.f, 0.f));
	Solido(FVector(0.f, (InizioTubo + FineTubo) / 2.f, -25.f), FVector(420.f, FineTubo - InizioTubo + 300.f, 50.f));
	for (const float L : { -1.f, 1.f }) { Solido(FVector(L * 235.f, (InizioTubo + FineTubo) / 2.f, 220.f), FVector(50.f, FineTubo - InizioTubo, 440.f)); }
	for (const float Y : Setti)
	{
		Pezzo(TEXT("bull_setto"), FVector(0.f, Y, 0.f));
		for (const float L : { -1.f, 1.f }) { Solido(FVector(L * 205.f, Y, 220.f), FVector(150.f, 26.f, 440.f)); }
	}

	Punto(FVector(-410.f, 0.f, 12.f), -FVector::ForwardVector, 1.6f, TEXT("tocca la riga gialla"), false);
	Punto(FVector::ZeroVector, FVector::ForwardVector, 11.f, TEXT("spingi: un quarto di giro"), true);
	Punto(FVector(-410.f, 0.f, 12.f), -FVector::ForwardVector, 3.4f, TEXT("togli la tua riga: racconta la verità"), false);
	MettiChiave();
	Compito(Chiave, TEXT("Scegli: il bullone o l'uscita"), TEXT("Il bullone è lento: la riga sul blocco e quella sul bullone non combaciano.|Un quarto di giro lo ferma: prendi il fondo della chiave e tieni premuto E finché le due righe si toccano.|Oppure lo scarico, a destra: in fondo c'è la luce dell'officina. Ma il bullone resta com'è."));
	if (Guasti[Chiave]) { Guasti[Chiave]->PointLightComponent->SetLightColor(Vernice); }

	Sotto = Chiarore(FVector(0.f, 0.f, 26.f), Rossa, 0.f, 900.f);
	LuceFondo = Chiarore(FVector(0.f, FineTubo - 120.f, 210.f), Calda, 90.f, 2600.f);
	Vampa = Chiarore(FVector(0.f, InizioTubo, 190.f), FLinearColor(1.f, 0.42f, 0.12f), 0.f, 1100.f);
	for (int32 k = 0; k < 3; ++k) { Chiarore(FVector(0.f, 2100.f + 1700.f * k, 330.f), Calda, 7.f, 1100.f); }
	// Dall'alto, dove il coperchio e aperto, entra la luce dell'officina: di taglio sul bullone.
	Faro(FVector(760.f, -420.f, 2100.f), FVector(-60.f, 40.f, 0.f), Calda, 5200.f, 26.f, 4200.f, 1.6f);
	Faro(FVector(260.f, 820.f, 1700.f), FVector(-300.f, -260.f, 0.f), Fredda, 1500.f, 34.f, 3600.f, 0.8f);
	Chiarore(FVector(-520.f, -420.f, 560.f), Fredda, 58.f, 1700.f);
	Chiarore(FVector(420.f, 300.f, 620.f), Calda, 70.f, 1800.f);
	Chiarore(FVector(-560.f, 470.f, 420.f), Calda, 26.f, 1200.f);
	Aria(EAria::Vapore, 0.6f);
	Aria(EAria::Braci, 0.4f);
	Nebbia(0.4f);
	TintaCielo(FLinearColor(0.016f, 0.022f, 0.040f));
}

// La punta della chiave, e da che parte la si spinge: in senso orario, visto da sopra.
void ABulloneGameMode::MettiChiave()
{
	const float A = Parte + 90.f * Giro;
	const FVector Braccio = FRotator(0.f, A, 0.f).Vector(), Verso(-Braccio.Y, Braccio.X, 0.f);
	if (Attrezzo) { Attrezzo->SetActorRotation(FRotator(0.f, A, 0.f)); }
	Punti[Chiave] = Braccio * (Leva - 70.f) + FVector(0.f, 0.f, 104.f) - Verso * 34.f;
	Uscite[Chiave] = -Verso;
	if (Guasti[Chiave]) { Guasti[Chiave]->SetActorLocation(Punti[Chiave] + FVector(0.f, 0.f, 70.f)); }
}

void ABulloneGameMode::AggiornaChiave(float Delta)
{
	if (TempoStretto >= 0.f || !Progresso.IsValidIndex(Chiave)) { return; }
	const float Prima = Giro;
	// Parte duro, poi cede: all'inizio quasi non si muove.
	Giro = FMath::Pow(FMath::Clamp(Progresso[Chiave], 0.f, 1.f), 1.35f);
	if (Giro <= Prima) { return; }
	MettiChiave();
	AEliaCharacter* Lui = Elia();
	if (InRiparazione == Chiave)
	{
		// Guarda avanti, oltre il manico, con il bullone in un angolo dell'occhio: si vede tutto girare.
		const FVector Verso = -Uscite[Chiave];
		Lui->SpingeVerso(Verso, Punti[Chiave] + Verso * 560.f - FRotator(0.f, Parte + 90.f * Giro, 0.f).Vector() * 330.f + FVector(0.f, 0.f, 26.f));
	}
	const USuoni* S = USuoni::Di(this);
	AttesaPasso -= Delta;
	if (AttesaPasso <= 0.f && S)
	{
		AttesaPasso = FMath::Lerp(0.95f, 0.6f, Giro);
		S->Suona(*FString::Printf(TEXT("passo_%d"), 1 + FMath::RandRange(0, 3)), Lui->GetActorLocation() - FVector(0.f, 0.f, 90.f), 0.5f, 0.06f, 0.8f);
		S->Suona(TEXT("stridio"), FVector(0.f, 0.f, 60.f), 0.16f, 0.05f, 0.42f + 0.1f * Giro);
		Lui->Scossa(0.06f);
	}
	// Chi spinge con lui.
	if (Dette == 0 && Giro > 0.22f) { ++Dette; Di(TEXT("VERA: Piano. Un quarto di giro."), 2.6f); }
	else if (Dette == 1 && Giro > 0.55f) { ++Dette; Di(TEXT("ELIA: Dovevo farlo allora."), 2.2f); }
	else if (Dette == 2 && Giro > 0.80f) { ++Dette; Di(TEXT("VERA: Ancora un poco."), 2.f); }
}

// Toc, toc, toc: sempre piu piano, mentre il bullone si stringe.
void ABulloneGameMode::AggiornaColpi(float Delta)
{
	const float Forza = TempoStretto >= 0.f ? 0.f : FMath::Square(1.f - Giro);
	const float Prima = TempoColpi;
	TempoColpi += Delta;
	Salto = FMath::FInterpTo(Salto, 0.f, Delta, 9.f);
	for (const float T : { 0.2f, 0.62f, 1.04f })
	{
		if (Forza < 0.02f || StaRecitando() || !(Prima < T && TempoColpi >= T)) { continue; }
		Salto = Forza;
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), FVector(0.f, 0.f, 60.f), 0.95f * FMath::Sqrt(Forza), 0.02f, 0.62f); }
		Elia()->Scossa(0.22f * Forza);
		for (int32 k = 0; k < 9; ++k)
		{
			const FVector V = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
			Effetti->Sbuffo(V * 325.f + FVector(0.f, 0.f, 14.f), V * 130.f + FVector(0.f, 0.f, 40.f), 26.f, 1.f, 0.35f * Forza);
		}
		if (FMath::FRand() < 0.7f) { const FVector V = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector(); Effetti->Scintille(V * 318.f + FVector(0.f, 0.f, 12.f), V, 5); }
	}
	if (TempoColpi > 3.4f) { TempoColpi = 0.f; }
	if (Testa)
	{
		Testa->SetActorLocation(FVector(0.f, 0.f, 5.f * Salto));
		Testa->SetActorRotation(FRotator(0.f, 90.f + 90.f * Giro - 1.6f * Salto, 0.6f * Salto));
	}
	if (Sotto) { Sotto->PointLightComponent->SetIntensity(3.f * Forza + 26.f * Salto); }
}

// Loro lo vedono, ma non ci arrivano: ci vorrebbe una mano piu piccola.
void ABulloneGameMode::AggiornaBruno(float Delta)
{
	if (!Bruno) { return; }
	const float T = TempoLuogo;
	Bruno->Viso = FVector(860.f, -300.f + 20.f * FMath::Sin(0.5f * T), 2160.f);
	Bruno->Verso = FRotator(-50.f, 162.f, 0.f);
	const bool bVede = FMath::Fmod(T, 17.f) > 12.f && TempoStretto < 0.f;
	Bruno->Osserva(bVede ? Elia()->Occhi() : FVector(0.f, 0.f, 120.f), bVede);
	const float Vuole = bScelta && TempoStretto < 0.f && Finale.IsEmpty() ? 0.55f + 0.45f * FMath::Sin(0.42f * T) : 0.f;
	Cerca = FMath::FInterpTo(Cerca, FMath::Max(0.f, Vuole), Delta, 0.9f);
	Bruno->Allunga(FMath::Lerp(FVector(620.f, -160.f, 1500.f), FVector(230.f + 40.f * FMath::Sin(0.9f * T), -110.f + 60.f * FMath::Cos(0.7f * T), 470.f), Cerca), FVector(-0.32f, 0.08f, -0.94f), FMath::Max(0.02f, Cerca));
	Bruno->Stringi(0.3f + 0.25f * FMath::Sin(1.9f * T), true);
	if (Torcia)
	{
		const FVector Da(560.f, 260.f, 2050.f);
		Torcia->SetActorLocationAndRotation(Da, (FVector(60.f * FMath::Sin(0.6f * T), 50.f * FMath::Cos(0.8f * T), 60.f) - Da).Rotation());
		const float Accesa = Finale.IsEmpty() ? FMath::SmoothStep(0.f, 1.5f, TempoLuogo) * (TempoStretto > 7.f ? FMath::Max(0.f, 1.f - (TempoStretto - 7.f) / 3.f) : 1.f) : 0.f;
		Torcia->SpotLightComponent->SetIntensity(9000.f * Accesa);
	}
}

// Lo scarico: finche il bullone batte, il motore ci soffia dentro a ondate. Dietro le lamiere forate non si viene presi.
void ABulloneGameMode::AggiornaScarico(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const bool bStretto = TempoStretto >= 0.f;
	const float Dentro = FMath::Clamp((Qui.Y - InizioTubo) / (FineTubo - InizioTubo), 0.f, 1.f);
	// Chi ha riparato e se ne va in silenzio: la luce in fondo si spegne prima che ci arrivi.
	if (LuceFondo) { LuceFondo->PointLightComponent->SetIntensity(90.f * (bStretto ? 1.f - FMath::SmoothStep(0.30f, 0.72f, Dentro) : 1.f)); }
	if (Finale.IsEmpty() && bScelta && Qui.Y > FineTubo - 190.f) { Finisce(bStretto ? TEXT("b") : TEXT("a")); return; }
	if (bScelta && !bStretto && !InviatoAvviso && Qui.Y > InizioTubo + 60.f) { InviatoAvviso = true; Adesso(TEXT("Corri verso la luce"), TEXT("Il motore soffia dentro lo scarico a ondate calde.|Quando senti arrivare il soffio, mettiti dietro una delle lamiere forate, contro la parete. Poi corri fino alla prossima.|Puoi ancora tornare indietro e stringere il bullone.")); }

	const USuoni* S = USuoni::Di(this);
	for (int32 k = 0; k < Tubi.Num(); ++k)
	{
		const float Y = InizioTubo + 800.f * k + 400.f;
		const float Vicina = Onda >= 0.f && !bStretto ? FMath::Exp(-FMath::Square((InizioTubo + Onda - Y) / 900.f)) : 0.f;
		Scalda(Tubi[k], bStretto ? 0.f : 0.12f + 0.46f * Vicina);
	}
	if (SuonoScarico) { SuonoScarico->SetVolumeMultiplier(bStretto ? 0.f : 0.12f + 0.3f * Dentro); }
	if (bStretto || !Finale.IsEmpty()) { if (Vampa) { Vampa->PointLightComponent->SetIntensity(0.f); } return; }
	if (Onda < 0.f)
	{
		const float Prima = Attesa;
		Attesa -= Delta;
		if (Vampa) { Vampa->SetActorLocation(FVector(0.f, InizioTubo + 60.f, 190.f)); Vampa->PointLightComponent->SetIntensity(16.f * FMath::Clamp(1.f - Attesa, 0.f, 1.f)); }
		if (Prima > 1.1f && Attesa <= 1.1f && Qui.Y > InizioTubo - 500.f && S) { S->Suona(TEXT("basso"), FVector(0.f, FMath::Min(Qui.Y, InizioTubo + 500.f), 190.f), 0.8f, 0.04f, 0.8f); }
		if (Attesa > 0.f) { return; }
		Onda = 0.f;
		if (Qui.Y > InizioTubo - 500.f && S) { S->Suona(TEXT("soffio"), FVector(0.f, InizioTubo + 200.f, 190.f), 1.f, 0.05f, 0.6f); }
	}
	Onda += Corre * Delta;
	const float Fronte = InizioTubo + Onda;
	if (Vampa) { Vampa->SetActorLocation(FVector(0.f, Fronte, 190.f)); Vampa->PointLightComponent->SetIntensity(34.f); }
	if (Qui.Y > InizioTubo - 900.f)
	{
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector P(FMath::FRandRange(-150.f, 150.f), Fronte - FMath::FRandRange(0.f, 420.f), FMath::FRandRange(40.f, 380.f));
			Effetti->Sbuffo(P, FVector(0.f, 900.f, 40.f), FMath::FRandRange(50.f, 110.f), 0.8f, 0.5f);
			Effetti->Brace(P, FVector(FMath::FRandRange(-60.f, 60.f), 1100.f, FMath::FRandRange(-40.f, 120.f)));
		}
	}
	bool bRiparo = Qui.Y < InizioTubo + 40.f;
	for (const float Y : Setti)
	{
		if (FMath::Abs(Qui.X) > 105.f && Qui.Y > Y && Qui.Y < Y + 210.f) { bRiparo = true; }
		if (Qui.Y > Y + 20.f && !Lui->InTrasporto()) { Sicuro = FVector(-165.f, Y + 95.f, 100.f); }
	}
	if (!bRiparo && !Lui->InTrasporto() && FMath::Abs(Fronte - Qui.Y) < 130.f)
	{
		Lui->Batti();
		Lui->Scossa(0.7f);
		const FVector A = Qui.Y < Setti[0] + 20.f ? FVector(0.f, InizioTubo - 120.f, 100.f) : Sicuro;
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 120.f), FVector(0.f, A.Y + 900.f, 170.f), 1.1f, TEXT("schiacciato"));
		if (++Bruciature == 1) { Consiglia(TEXT("Dietro le lamiere forate, contro la parete, il soffio non arriva"), 6.f); }
	}
	if (Fronte > FineTubo + 500.f) { Onda = -1.f; Attesa = 2.3f; }
}

void ABulloneGameMode::Riparato(int32 Quale)
{
	if (Quale == Riga)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->Accosto = 3.f; }
		Torcia = Faro(FVector(560.f, 260.f, 2050.f), FVector(0.f, 0.f, 60.f), FLinearColor(0.92f, 0.96f, 1.f), 0.f, 11.f, 4200.f, 3.f);
		Faro(FVector(-100.f, -700.f, 1500.f), FVector(860.f, -300.f, 2160.f), Calda, 5200.f, 44.f, 2800.f, 0.f);
		TempoLuogo = 0.f;
		bScelta = true;
		Recita({ { 0.6f, TEXT("ELIA: La mia riga. La faccio a lavoro finito.") }, { 0.8f, TEXT("ELIA: Qui l'ho fatta prima. E poi non ho stretto.") },
			{ 1.2f, TEXT("SARA: Eccolo. Fai luce qui.") }, { 0.6f, TEXT("BRUNO (davanti): È lento. Ma con la mano non ci arrivo.") }, { 0.6f, TEXT("SARA: Ci vorrebbe qualcuno più piccolo.") } });
	}
	else if (Quale == Chiave)
	{
		Giro = 1.f;
		MettiChiave();
		TempoStretto = 0.f;
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scatto"), FVector(0.f, 0.f, 80.f), 1.f, 0.f, 0.6f); S->Suona(TEXT("quarto"), FVector(0.f, 0.f, 80.f), 0.9f); }
		Elia()->Scossa(0.3f);
		// Le due righe si toccano. Silenzio, finalmente.
		Recita({ { 1.8f, TEXT("ELIA: Coppia corretta.") }, { 3.2f, TEXT("SARA: È passato. Il rumore è passato.") }, { 0.8f, TEXT("BRUNO: Te l'ho detto. Era una cosa da niente.") }, { 0.9f, TEXT("SARA: No. Non credo.") } });
		Adesso(TEXT("Ascolta"), TEXT("Il bullone non batte più."));
	}
	else if (Quale == Verita)
	{
		Finale = TEXT("c");
		Adesso(TEXT("Ascolta"), TEXT("Hai tolto la tua riga."));
		SognaSempre(1.f, true);
		Recita({ { 0.8f, TEXT("ELIA: Ho sbagliato io. Tre anni fa. Un quarto di giro.") }, { 1.4f, TEXT("VERA (davanti): L'ha detto.") } });
	}
}

void ABulloneGameMode::Finisce(const TCHAR* Quale)
{
	Finale = Quale;
	Chiude = 0.f;
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(Finale == TEXT("a") ? TEXT("soffio") : TEXT("pulsante"), Elia()->GetActorLocation(), 1.f, 0.f, Finale == TEXT("a") ? 0.5f : 0.7f); }
}

void ABulloneGameMode::AggiornaFine(float Delta)
{
	if (Finale == TEXT("c") && Chiude < 0.f && !StaRecitando()) { Chiude = 0.f; }
	if (Chiude < 0.f) { return; }
	const float Prima = Chiude;
	Chiude += Delta;
	Buio = FMath::Clamp(Chiude / (Finale == TEXT("a") ? 0.8f : 2.2f), 0.f, 1.f);
	if (Prima < 3.2f && Chiude >= 3.2f)
	{
		const FString Come = FString::Printf(TEXT("subito?dalbuio?finale=%s"), *Finale);
		if (Finale == TEXT("b")) { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a1_officina"), true, TEXT("subito?finale=b")); }
		else { UGameplayStatics::OpenLevel(this, TEXT("/Game/Mappe/a9_autostrada"), true, Come + TEXT("?game=/Script/FuoriGiri.FinaleGameMode")); }
	}
}

void ABulloneGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Testa || !Elia() || !Progresso.IsValidIndex(Verita)) { return; }
	TempoLuogo += DeltaSeconds;
	if (Finale.IsEmpty())
	{
		AggiornaRiparazioni(DeltaSeconds);
		EffettiRiparazioni(DeltaSeconds, false);
		SuoniRiparazioni(DeltaSeconds);
	}
	if (TempoStretto >= 0.f)
	{
		const bool bPrima = StaRecitando();
		TempoStretto += DeltaSeconds;
		if (!bPrima && !bDetto && Finale.IsEmpty())
		{
			bDetto = true;
			Adesso(TEXT("Adesso tocca a te"), TEXT("Il bullone è stretto. Nessuno sa che eri stato tu.|La riga gialla è la tua firma: toglierla vuol dire raccontare com'è andata. Tieni premuto E sulla riga.|Oppure lo scarico, a destra: si esce senza dire niente."));
		}
	}
	AggiornaChiave(DeltaSeconds);
	AggiornaColpi(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
	AggiornaScarico(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
