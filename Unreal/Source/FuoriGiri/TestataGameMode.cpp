#include "TestataGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	// Quattro cavalletti di sei metri e, in mezzo, tre campate con otto punterie ciascuna.
	constexpr float Mezza = 700.f;
	constexpr float LatoFila = 230.f;
	constexpr float AltezzaAlbero = 705.f;
	constexpr float Fondo = -950.f;
	constexpr float Imposta = 1050.f;
	constexpr float Fine = 7200.f;
	const float Cavalletti[] = { 300.f, 2500.f, 4700.f, 6900.f };
	constexpr float PrimaPunteria = 800.f; // la prima di una campata, dal bordo di partenza
	constexpr float Campata = 2200.f;

	const FVector Mensola(3950.f, -590.f, Testata::Passerella);
	const FVector Foro(5620.f, 0.f, Imposta + 460.f);

	const FLinearColor Ambrato(1.f, 0.66f, 0.34f);
	const FLinearColor Freddo(0.42f, 0.62f, 1.f);
	const FLinearColor Alluminio(0.40f, 0.41f, 0.42f);
}

void ATestataGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(160.f, 0.f, 100.f)));
}

void ATestataGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		SuonoFondo = S->Ciclo(TEXT("ciclo_fondo"), 0.4f);
		SuonoMotore = S->Ciclo(TEXT("ciclo_motore"), 0.15f);
		SuonoOlio = S->Ciclo(TEXT("ciclo_olio"), 0.f, &Foro);
	}
	Adesso(TEXT("Attraversa la navata"), TEXT("Le punterie salgono e scendono a tempo.|Salta su quelle che stanno per salire, non su quelle che scendono."));
	Recita({ { 2.6f, TEXT("ELIA: L'albero a camme. Sembra il soffitto di una cattedrale.") }, { 1.5f, TEXT("ELIA: Le molle salgono e scendono. Devo prendere il ritmo.") } });
}

void ATestataGameMode::Costruisci()
{
	// Il guscio, a sezioni di quattro metri.
	for (float X = 0.f; X <= Fine + 1.f; X += 400.f)
	{
		Schiera(TEXT("testata_parete"), FTransform(FRotator::ZeroRotator, FVector(X, 0.f, 0.f)));
		Schiera(TEXT("testata_parete"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 0.f, 0.f)));
		Schiera(FMath::IsNearlyEqual(X, 5600.f) ? TEXT("testata_foro") : TEXT("testata_volta"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("testata_fondo"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("testata_pozza"), FTransform(FVector(X, 0.f, 0.f)));
		for (const float Lato : { -1.f, 1.f }) { Alberi.Add(Pezzo(TEXT("testata_albero"), FVector(X, LatoFila * Lato, AltezzaAlbero))); }
	}
	Solido(FVector(Fine / 2.f, Mezza + 50.f, 100.f), FVector(Fine + 800.f, 100.f, 2300.f));
	Solido(FVector(Fine / 2.f, -Mezza - 50.f, 100.f), FVector(Fine + 800.f, 100.f, 2300.f));
	Solido(FVector(Fine / 2.f, 0.f, Fondo + 5.f), FVector(Fine + 800.f, 1500.f, 60.f));

	// Le due testate della navata, con il bordo da cui si arriva e quello da cui si esce.
	for (const bool bFine : { false, true })
	{
		const float X = bFine ? Fine + 45.f : -45.f;
		Forma(Cubo, FVector(X, 0.f, (Fondo + 98.f) / 2.f), FVector(60.f, 1500.f, 98.f - Fondo), Alluminio);
		Forma(Cubo, FVector(X, 0.f, (232.f + 1560.f) / 2.f), FVector(60.f, 1500.f, 1560.f - 232.f), Alluminio);
		for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, FVector(X, Lato * 420.f, 165.f), FVector(60.f, 660.f, 140.f), Alluminio); }
		Pezzo(TEXT("varco_alluminio"), FVector(bFine ? Fine + 14.f : -14.f, 0.f, 107.f), bFine ? 0.f : 180.f);
		Solido(FVector(X, 0.f, 165.f), FVector(50.f, 400.f, 200.f));
	}

	for (const float X : Cavalletti)
	{
		Pezzo(TEXT("testata_cavalletto"), FVector(X, 0.f, 0.f));
		Solido(FVector(X, 0.f, -80.f), FVector(600.f, 2.f * Mezza, 160.f));
		for (const float Lato : { -1.f, 1.f }) { Solido(FVector(X, LatoFila * Lato, 300.f), FVector(150.f, 200.f, 600.f)); }
	}

	for (int32 C = 0; C < 3; ++C)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			for (int32 Fila = 0; Fila < 2; ++Fila)
			{
				const FVector Dove(PrimaPunteria + Campata * C + Testata::TraPunterie * i, Fila ? LatoFila : -LatoFila, 0.f);
				FPunteria P;
				P.Disco = Solido(Dove - FVector(0.f, 0.f, 15.f), FVector(2.f * Testata::RaggioPunteria, 2.f * Testata::RaggioPunteria, 30.f), 0.f, Tondo);
				P.Piattello = Pezzo(TEXT("testata_piattello"), Dove);
				P.Molla = Pezzo(TEXT("testata_molla"), FVector(Dove.X, Dove.Y, Fondo + 50.f));
				P.Mollina = Pezzo(TEXT("testata_mollina"), FVector(Dove.X, Dove.Y, Fondo + 50.f));
				P.Camma = Pezzo(TEXT("testata_camma"), FVector(Dove.X, Dove.Y, AltezzaAlbero));
				P.Colonna = i + 4 * C;
				P.Fila = Fila;
				for (AStaticMeshActor* A : { P.Disco.Get(), P.Piattello.Get(), P.Molla.Get(), P.Mollina.Get(), P.Camma.Get() }) { Vivi.Add(A); }
				Punterie.Add(P);
			}
		}
	}

	// La canalina alta: ci si arriva lanciati, e si prosegue fino al cavalletto dopo.
	Pezzo(TEXT("testata_mensola"), Mensola, 180.f);
	Solido(Mensola - FVector(0.f, 0.f, 18.f), FVector(1000.f, 220.f, 35.f));

	Tappo = Pezzo(TEXT("testata_tappo"), Foro + FVector(0.f, 0.f, 80.f));
	Colata = Pezzo(TEXT("testata_colata"), FVector(Foro.X, 0.f, Fondo));
	if (Colata) { Colata->SetActorHiddenInGame(true); }

	const float Durata = 3.f;
	Punto(FVector(2500.f, -655.f, 118.f), FVector::RightVector, Durata, TEXT("stringi il cappello"), true);
	Punto(FVector(Mensola.X - 60.f, -665.f, Mensola.Z + 112.f), FVector::RightVector, Durata, TEXT("un quarto di giro al registro"), true);
	Punto(FVector(6900.f, 660.f, 118.f), -FVector::RightVector, 2.4f, TEXT("strappa il fango dal foro dell'olio"), true);
	Compito(Cappello, TEXT("Stringi il cappello che balla"), TEXT("È sul secondo cavalletto, contro la parete di sinistra.|Attraversa la prima fila di punterie, poi vai verso la luce rossa a sinistra e tieni premuto E."));
	Compito(Registro, TEXT("Sali alla mensola e regola la punteria"), TEXT("La mensola è in alto, sulla sinistra: da terra non ci arrivi.|Mettiti su una punteria vicino alla parete sinistra. Quando Bruno dà gas la molla ti lancia: salta ancora, in volo.|Sulla mensola vai alla luce rossa e tieni premuto E."));
	Compito(Filtrino, TEXT("Strappa il fango dal foro dell'olio"), TEXT("È in fondo alla navata, sulla parete di destra.|Sull'ultimo cavalletto, a destra: tieni premuto E finché il fango si stacca."));
	Sbarra(Cappello, FVector(2830.f, 0.f, 330.f), FVector(60.f, 1360.f, 660.f), TEXT("il cappello sfiata: prima stringilo"));
	Sbarra(Registro, FVector(4780.f, 0.f, 330.f), FVector(60.f, 1360.f, 660.f), TEXT("prima la punteria, sulla mensola"));
	Pezzo(TEXT("guasto_cappello"), Punti[Cappello], -90.f);
	Pezzo(TEXT("guasto_registro"), Punti[Registro], -90.f);
	Aria(EAria::Vapore, 0.8f);
	Aria(EAria::Gocce, 0.8f);
	Fango = Pezzo(TEXT("testata_fango"), Punti[Filtrino] + FVector(0.f, 14.f, 0.f), 90.f);
	Pezzo(TEXT("testata_filtrino"), Punti[Filtrino] + FVector(0.f, 34.f, 0.f), 90.f);

	// Luce: calda sui cavalletti, come da lampade; fredda dai fori delle pareti; dal basso il riflesso dell'olio.
	for (const float X : Cavalletti)
	{
		Pezzo(TEXT("sala_lampada"), FVector(X, 0.f, Imposta + 432.f));
		Navata.Add(Luce(FVector(X, 0.f, 980.f), Ambrato, 95.f));
	}
	for (int32 C = 0; C < 3; ++C)
	{
		const float X = PrimaPunteria + Campata * C + 600.f;
		Navata.Add(Chiarore(FVector(X, 560.f, 640.f), Freddo, 34.f, 1700.f));
		Navata.Add(Chiarore(FVector(X, -560.f, 560.f), Freddo, 22.f, 1500.f));
		Navata.Add(Chiarore(FVector(X, 0.f, Fondo + 240.f), FLinearColor(1.f, 0.46f, 0.12f), 26.f, 1300.f));
	}
	Navata.Add(Chiarore(Mensola + FVector(0.f, 40.f, 210.f), Ambrato, 9.f, 700.f));
	for (const APointLight* L : Navata) { NavataBase.Add(L->PointLightComponent->Intensity); }
}

void ATestataGameMode::Riparato(int32 Quale)
{
	if (Quale == Cappello)
	{
		Recita({ { 0.6f, TEXT("ELIA: Il cappello ballava. Adesso no.") }, { 1.2f, TEXT("ELIA: Il prossimo è lassù. Da solo non ci arrivo.") } });
	}
	else if (Quale == Registro)
	{
		Recita({ { 0.5f, TEXT("ELIA: Un quarto di giro. Basta un quarto di giro, e cambia tutto.") } });
		Adesso(TEXT("Prosegui verso il fondo"), TEXT("Oltre il terzo cavalletto si sta aprendo qualcosa, in alto.|Vai avanti lungo la navata, da un cavalletto all'altro."));
	}
	else
	{
		bRicordo = true;
		if (Fango) { Fango->SetActorHiddenInGame(true); }
		Obiettivo.Empty();
		// Il motore tace: restano due voci di tre anni fa.
		Recita({ { 2.2f, TEXT("VERA: Lei sente i motori, vero? Mi hanno detto che li sente.") }, { 1.6f, TEXT("ELIA: Li sentivo.") } });
	}
}

void ATestataGameMode::CambioFase()
{
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	if (Orologio.Corrente == Testata::Fase::Avviso)
	{
		if (S && Lui) { S->Suona(TEXT("avviamento"), Lui->GetActorLocation() + FVector(0.f, 0.f, 500.f), 0.8f, 0.f, 0.8f); }
		if (++Gas == 1) { Di(TEXT("BRUNO: Adesso un po' di gas. Senti come canta."), 2.5f); }
		else if (Gas == 3) { Di(TEXT("BRUNO: Ancora un filo."), 2.f); }
	}
	else if (Orologio.Corrente == Testata::Fase::Gas && Gas == 1) { Consiglia(TEXT("La molla che risale ti lancia: salta ancora, in volo"), 8.f); }
}

void ATestataGameMode::AggiornaPunterie(float Delta)
{
	using namespace Testata;
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const bool bMano = TempoSara >= 0.f;
	// Con il tappo aperto il motore e spento: Bruno gira l'albero a mano, a strappi.
	if (bRicordo) {}
	else if (bMano)
	{
		Orologio.Corrente = Fase::Calma;
		Orologio.Tempo = 0.f;
		const float Strappo = FMath::Square(FMath::Max(0.f, FMath::Sin(GetWorld()->GetTimeSeconds() * 1.9f)));
		Orologio.Angolo += Delta * 2.1f * Strappo;
		Orologio.Giro = 2.1f * Strappo;
	}
	else if (Orologio.Avanza(Delta)) { CambioFase(); }

	const FHitResult& Sotto = Lui->GetCharacterMovement()->CurrentFloor.HitResult;
	const AActor* Appoggio = Lui->GetCharacterMovement()->IsMovingOnGround() ? Sotto.GetActor() : nullptr;
	for (FPunteria& P : Punterie)
	{
		const float Angolo = Orologio.AngoloDi(P.Colonna, P.Fila), H = Altezza(Angolo);
		const FVector Dove(P.Disco->GetActorLocation().X, P.Disco->GetActorLocation().Y, H);
		P.Disco->SetActorLocation(Dove - FVector(0.f, 0.f, 15.f));
		if (P.Piattello) { P.Piattello->SetActorLocation(Dove); }
		if (P.Camma) { P.Camma->SetActorRotation(FQuat(FVector::XAxisVector, -Angolo)); }
		const float Lunga = (H - 32.f - Fondo - 50.f) / 100.f;
		if (P.Molla) { P.Molla->SetActorScale3D(FVector(1.f, 1.f, Lunga)); }
		if (P.Mollina) { P.Mollina->SetActorScale3D(FVector(1.f, 1.f, Lunga)); }

		// Il colpo secco quando la camma prende la punteria.
		if (P.Prima > -6.f && H <= -6.f && S && FVector::Dist2D(Dove, Lui->GetActorLocation()) < 1500.f) { S->Suona(TEXT("punteria"), Dove + FVector(0.f, 0.f, 620.f), 0.4f, 0.12f, Orologio.Giro > 3.f ? 1.2f : 1.f); }
		P.Prima = H;
		P.Pausa -= Delta;
		if (Appoggio == P.Disco && P.Pausa <= 0.f && Orologio.Corrente == Fase::Gas && Velocita(Angolo, Orologio.Giro) > VelocitaLancio)
		{
			P.Pausa = 1.f;
			Lui->LaunchCharacter(FVector(0.f, 0.f, SpintaLancio), false, true);
			Lui->Scossa(0.45f);
			if (S) { S->Suona(TEXT("molla"), Dove, 1.f, 0.05f); }
		}
	}
	for (AStaticMeshActor* A : Alberi) { if (A) { A->SetActorRotation(FQuat(FVector::XAxisVector, -Orologio.Angolo)); } }
	if (SuonoMotore)
	{
		SuonoMotore->SetVolumeMultiplier(bMano || bRicordo ? 0.f : 0.14f + 0.16f * (Orologio.Giro - GiroCalma) / (GiroGas - GiroCalma));
		SuonoMotore->SetPitchMultiplier(0.6f + 0.25f * Orologio.Giro / GiroCalma * 0.5f);
	}
	if (Orologio.Corrente != Fase::Calma && !bMano) { Lui->Scossa(Orologio.Corrente == Fase::Gas ? 0.10f : 0.05f); }
}

// Sara sente che il ticchettio e cambiato, apre il tappo e versa. Lei guarda davvero dentro: Bruno no.
void ATestataGameMode::AggiornaSara(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	if (TempoSara < 0.f)
	{
		if (Riparati < 2 || Qui.X < 4420.f || Qui.Z > 380.f) { return; }
		TempoSara = 0.f;
		Adesso(TEXT("Passa oltre la colata d'olio"), TEXT("La colata si sposta da una parte all'altra, e ogni tanto smette.|Aspetta che Sara smetta di versare, poi corri dall'altra parte. Se arriva, spostati dal lato opposto."));
		Recita({ { 0.3f, TEXT("SARA: Il ticchettio è diminuito. Ma non lo sta toccando nessuno.") }, { 0.4f, TEXT("BRUNO: È secco, mettici un goccio d'olio. Io lo giro a mano.") } });
	}
	const float Prima = TempoSara;
	TempoSara += Delta;
	const float T = TempoSara;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	if (TempoFuori < 0.f && Qui.X > 6620.f && T > 14.f) { TempoFuori = 0.f; }
	if (TempoFuori >= 0.f) { TempoFuori += Delta; }
	const float Via = TempoFuori < 0.f ? 0.f : FMath::SmoothStep(9.f, 11.f, TempoFuori); // richiude

	for (const float Giro : { 5.2f, 6.f, 6.8f })
	{
		if (Passa(Giro)) { if (S) { S->Suona(TEXT("svita"), Foro, 1.f, 0.05f); } Lui->Scossa(0.3f); }
	}
	if (Tappo)
	{
		const float Gira = FMath::Clamp((T - 5.2f) / 2.2f, 0.f, 1.f), Apre = FMath::SmoothStep(7.4f, 9.f, T) * (1.f - Via);
		Tappo->SetActorLocationAndRotation(Foro + FVector(900.f * Apre, 0.f, 80.f + 60.f * Gira * (1.f - Via) + 500.f * Apre), FRotator(0.f, -400.f * Gira, 0.f));
	}
	if (!Raggio && T > 7.f)
	{
		Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 45.f);
		LuceSara = Chiarore(Foro + FVector(-300.f, 260.f, 620.f), FLinearColor(1.f, 0.86f, 0.7f), 0.f, 2200.f);
		Raggio = GetWorld()->SpawnActor<ASpotLight>(Foro + FVector(120.f, -60.f, 700.f), FRotator(-90.f, 0.f, 0.f));
		Raggio->SetMobility(EComponentMobility::Movable);
		USpotLightComponent* L = Raggio->SpotLightComponent;
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetAttenuationRadius(4200.f);
		L->SetInnerConeAngle(8.f);
		L->SetOuterConeAngle(17.f);
		L->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
		L->SetVolumetricScatteringIntensity(3.f);
	}
	const float Luce_ = FMath::SmoothStep(7.6f, 9.2f, T) * (1.f - Via);
	if (Raggio) { Raggio->SpotLightComponent->SetIntensity(420.f * Luce_); }
	if (LuceSara) { LuceSara->PointLightComponent->SetIntensity(46.f * Luce_); }

	// Versa a bicchieri: sei secondi e mezzo si, tre no. Nella pausa si passa sicuri; ma anche la colata si muove, e si schiva.
	const float Ciclo = FMath::Fmod(FMath::Max(0.f, T - 12.5f), 9.5f);
	const bool bVersa = T > 12.5f && TempoFuori < 0.f && Ciclo < 6.5f;
	Versa = FMath::FInterpConstantTo(Versa, bVersa ? 1.f : 0.f, Delta, bVersa ? 1.8f : 2.6f);
	const FVector Cade(Foro.X + 170.f * FMath::Sin(T * 0.55f), 250.f * FMath::Sin(T * 0.8f), 0.f);
	if (Colata)
	{
		Colata->SetActorHiddenInGame(Versa < 0.02f);
		const float Largo = 0.62f * FMath::Sqrt(Versa) * (1.f + 0.05f * FMath::Sin(T * 23.f));
		// Comincia dal foro e finisce sul fondo; quando smette, la coda cade.
		const float Cima = bVersa || Versa > 0.95f ? Foro.Z + 60.f : FMath::Lerp(Fondo + 60.f, Foro.Z + 60.f, Versa);
		const float Coda = bVersa ? FMath::Lerp(Foro.Z, Fondo + 30.f, FMath::Min(1.f, Versa * 1.6f)) : Fondo + 30.f;
		Colata->SetActorLocation(FVector(Cade.X, Cade.Y, Coda));
		Colata->SetActorScale3D(FVector(Largo, Largo, FMath::Max(0.1f, (Cima - Coda) / 100.f)));
		Colata->AddActorWorldRotation(FRotator(0.f, 60.f * Delta, 0.f));
		if (Versa > 0.5f)
		{
			for (int32 i = 0; i < 2; ++i) { const FVector Lato = FVector(FMath::VRand().GetSafeNormal2D()); Effetti->Sbuffo(FVector(Cade.X, Cade.Y, Fondo + 50.f) + Lato * 60.f, Lato * 190.f + FVector(0.f, 0.f, 220.f), 26.f, 0.7f, 0.35f); }
		}
	}
	if (!LuceOlio) { LuceOlio = Chiarore(FVector(Foro.X, 0.f, 200.f), FLinearColor(1.f, 0.55f, 0.12f), 0.f, 1500.f); }
	LuceOlio->SetActorLocation(FVector(Cade.X - 160.f, Cade.Y, 160.f));
	LuceOlio->PointLightComponent->SetIntensity(30.f * Versa);
	if (SuonoOlio) { SuonoOlio->SetVolumeMultiplier(Versa); SuonoOlio->SetPitchMultiplier(0.9f + 0.12f * FMath::Sin(T * 3.f)); }
	if (Versa > 0.6f && !Lui->InTrasporto() && FVector::Dist2D(Qui, Cade) < 105.f && Qui.X < 6560.f)
	{
		// Pesa quintali: lo trascina giu, e la molla lo rilancia.
		if (S) { S->Suona(TEXT("tuffo"), Qui, 1.f, 0.05f); }
		Lui->Batti();
		Riporta(FVector(4700.f, 0.f, 110.f), FVector(Qui.X, Qui.Y * 0.5f, 520.f), Foro, 2.f, TEXT("molla"));
	}

	if (!Sara) { return; }
	const float Scende = FMath::SmoothStep(9.f, 11.f, T) * (1.f - Via);
	const float Cerca = TempoFuori < 0.f ? 0.f : FMath::SmoothStep(1.2f, 3.f, TempoFuori) * (1.f - FMath::SmoothStep(7.f, 8.6f, TempoFuori));
	Sara->Viso = Foro + FVector(-40.f, 0.f, FMath::Lerp(2600.f, 720.f - 210.f * Cerca, Scende));
	Sara->Verso = FRotator(-76.f, 0.f, 0.f);
	Sara->Chino = 8.f;
	Sara->Piega = 9.f * Cerca + 4.f * FMath::Sin(T * 0.5f);
	const bool bVede = Cerca > 0.1f || (T > 15.f && !bVersa);
	Sara->Osserva(bVede ? Lui->Occhi() : FVector(Cade.X, Cade.Y, 0.f), bVede);
	if (Passa(11.f)) { Di(TEXT("SARA (davanti): Piano. Un filo d'olio alla volta."), 2.5f); }
	if (T > 15.f && bVede && !bVistoPrima && TempoFuori < 0.f) { bVistoPrima = true; Di(TEXT("SARA (davanti): Si è mosso qualcosa."), 2.f); }
	if (TempoFuori >= 0.f)
	{
		const float F = TempoFuori, FP = F - Delta;
		auto Dopo = [F, FP](float Istante) { return FP < Istante && F >= Istante; };
		if (Dopo(1.4f)) { Di(TEXT("SARA (davanti): Aspetta. Ti ho visto."), 2.5f); }
		if (Dopo(6.2f)) { Di(TEXT("BRUNO: Sara, chiudi. Ci va dentro la polvere."), 2.5f); }
		if (Dopo(10.4f)) { Lui->Scossa(0.5f); if (S) { S->Suona(TEXT("svita"), Foro, 1.f, 0.f, 0.8f); } Di(TEXT("ELIA: Lei guarda. Lui no. È sempre stato così."), 3.f); }
		// Due dita entrano dal foro e arrivano fin dove possono.
		Sara->Allunga(FMath::Lerp(Foro + FVector(100.f, 0.f, 200.f), FVector(6250.f, FMath::Clamp(Qui.Y, -200.f, 200.f), 330.f), Cerca), FVector(0.55f, 0.f, -0.83f), Cerca);
		Sara->Stringi(0.25f + 0.35f * FMath::Sin(F * 2.4f), true);
	}
	Sara->SetActorHiddenInGame(Via >= 1.f);
}

void ATestataGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Punterie.Num() || !Lui) { return; }
	AggiornaPunterie(DeltaSeconds);
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, true);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaSara(DeltaSeconds);

	const FVector Qui = Lui->GetActorLocation();
	if (Qui.Z < Fondo + 260.f && !Lui->InTrasporto())
	{
		// Si finisce nell'olio, tra le molle: quella piu vicina si distende e lo ributta su, all'ultimo cavalletto raggiunto.
		if (TempoFondo <= 0.f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("tuffo"), Qui, 1.f, 0.05f); } Lui->Scossa(0.5f); }
		TempoFondo += DeltaSeconds;
		if (TempoFondo > 0.6f)
		{
			float Su = Cavalletti[0];
			for (const float X : Cavalletti) { if (Qui.X > X) { Su = X; } }
			Riporta(FVector(Su, 0.f, 110.f), FVector((Qui.X + Su) / 2.f, Qui.Y * 0.4f, 520.f), FVector(Su + 1200.f, 0.f, 100.f), 1.9f, TEXT("molla"));
			TempoFondo = 0.f;
			if (++Cadute == 1) { Di(TEXT("ELIA: La molla mi ributta su!"), 2.f); }
		}
	}
	else { TempoFondo = 0.f; }

	// Il ricordo: tutto si ferma, le luci calde si abbassano e resta quella fredda di una strada di notte.
	if (bRicordo)
	{
		const bool bAncora = StaRecitando();
		Ricorda = FMath::FInterpTo(Ricorda, bAncora ? 1.f : 0.f, DeltaSeconds, 1.6f);
		for (int32 i = 0; i < Navata.Num(); ++i) { Navata[i]->PointLightComponent->SetIntensity(NavataBase[i] * (1.f - 0.86f * Ricorda)); }
		if (!bAncora && Obiettivo.IsEmpty())
		{
			if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), FVector(Fine + 200.f, 0.f, -200.f), 1.f); }
			Lui->Scossa(0.5f);
			Recita({ { 1.4f, TEXT("ELIA: Viene da sotto. Dallo scarico.") } });
			Adesso(TEXT("Scendi per la valvola di scarico"), TEXT("In fondo alla navata, al centro, c'è un'apertura illuminata.|Accostati al bordo e tieni premuto E."));
			Varco(FVector(Fine, 0.f, 108.f), FVector::ForwardVector, TEXT("/Game/Mappe/e1_turbina"));
		}
	}
}
