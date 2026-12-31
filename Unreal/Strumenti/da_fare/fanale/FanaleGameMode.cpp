// BOZZA: scritta senza Unreal, non compilata e non provata. Progetto: docs/superpowers/specs/2026-12-31-capitolo-fanale-design.md
#include "FanaleGameMode.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Gigante.h"
#include "LogicaFanale.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	const FVector Filamento(Fanale::LampadaX, 0.f, Fanale::LampadaZ);
	const FVector Uscita(2250.f, -1215.f, 707.f);
	constexpr float Terra = Fanale::LampadaZ - 2900.f;                     // l'asfalto, sessantacinque centimetri veri piu sotto
	constexpr float Muro = Fanale::Vetro + Fanale::Nebbia * Fanale::Metro; // il muro di nebbia
	constexpr float Giro = Muro - Fanale::Vetro + 6000.f;                  // quello che passa sotto l'auto ricompare dietro la nebbia
	constexpr float Bordo = 1230.f;                                        // meta della larghezza del fanale
	constexpr float Colpi[] = { 0.6f, 1.3f, 2.0f };
	const FLinearColor Alogena(1.f, 0.86f, 0.64f);
	const FLinearColor Notte(0.30f, 0.40f, 0.62f);
}

void AFanaleGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, 78.f, 0.f), FVector(110.f, -860.f, 300.f)));
}

void AFanaleGameMode::StartPlay()
{
	Costruisci();
	CostruisciStrada();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_motore"), 0.25f); S->Ciclo(TEXT("ciclo_aria"), 0.2f); }
	Adesso(TEXT("Stringi la ghiera della lampada"), TEXT("La luce trema: la lampada balla nel suo anello.|Sali un gradino per volta, dal connettore, fino al fianco della lampada.|L'anello è alla base della lampada, alla tua sinistra: luce rossa, tieni premuto E."));
	Nebbia(0.35f);
	TintaCielo(FLinearColor(0.020f, 0.026f, 0.040f));
	Recita({ { 1.4f, TEXT("ELIA: Il fanale. Da qui si vede la strada.") }, { 1.f, TEXT("BRUNO: Il faro balla. Con questa nebbia, poi.") } });
}

void AFanaleGameMode::Costruisci()
{
	// Il guscio nero, e la parabola: due gusci di metallo lucido, uno sopra e uno sotto. Nella fessura in mezzo passa Elia.
	Pezzo(TEXT("fanale_guscio"), FVector::ZeroVector);
	Pezzo(TEXT("fanale_parabola"), FVector::ZeroVector);
	Pezzo(TEXT("fanale_lente"), FVector(Fanale::Vetro, 0.f, 0.f));
	for (const float Y : { -Bordo - 30.f, Bordo + 30.f }) { Solido(FVector(1300.f, Y, 750.f), FVector(3000.f, 60.f, 2300.f)); }
	for (const float X : { -130.f, Fanale::Vetro + 30.f }) { Solido(FVector(X, 0.f, 750.f), FVector(60.f, 2600.f, 2300.f)); }

	// Dove si cammina: i piani sono quelli della prova (LogicaFanale.h).
	const TCHAR* const Vestiti[] = { TEXT("fanale_tappo"), TEXT("fanale_connettore"), TEXT("fanale_centralina"), TEXT("fanale_mensola"), TEXT("fanale_passerella"), TEXT("fanale_lamina"),
		TEXT("fanale_mensola"), TEXT("fanale_mensola"), TEXT("fanale_mensola"), TEXT("fanale_mensola") };
	for (int32 k = 0; k < UE_ARRAY_COUNT(Fanale::Piani); ++k)
	{
		const Fanale::Piano& P = Fanale::Piani[k];
		const FVector C(P.X, P.Y, P.Z);
		AStaticMeshActor* A = Pezzo(Vestiti[k], C);
		if (A && FString(Vestiti[k]) == TEXT("fanale_mensola")) { A->SetActorScale3D(FVector(P.LungoX / 300.f, P.LungoY / 300.f, 1.f)); }
		Solido(C - FVector(0.f, 0.f, 20.f), FVector(P.LungoX, P.LungoY, 40.f));
		if (k != 4 && k != 5) { Chiarore(C + FVector(0.f, 0.f, 360.f), k < 4 ? Notte : Alogena, 24.f, 900.f); }
	}

	// La lampada: il filamento e il punto da cui parte ogni ombra.
	Lampada = Pezzo(TEXT("fanale_lampada"), Filamento);
	Pezzo(TEXT("fanale_ghiera"), FVector(500.f, 0.f, Fanale::LampadaZ));
	Solido(FVector(500.f, 0.f, Fanale::LampadaZ), FVector(220.f, 220.f, 260.f));
	Solido(FVector(810.f, 0.f, Fanale::LampadaZ), FVector(420.f, 130.f, 130.f));
	Fascio = Faro(Filamento + FVector(30.f, 0.f, 0.f), FVector(Fanale::Vetro, 0.f, Fanale::LampadaZ), Alogena, 0.f, 44.f, 3400.f, 0.8f);
	Bagliore_ = Chiarore(Filamento + FVector(-120.f, 0.f, 170.f), Alogena, 0.f, 1700.f);

	Ragnatela = Pezzo(TEXT("fanale_ragnatela"), FVector(1560.f, 0.f, Fanale::LampadaZ));
	MuroTela = Solido(FVector(1580.f, 0.f, 900.f), FVector(40.f, 2.f * Bordo, 1500.f));
	Corpo = Pezzo(TEXT("fanale_falena"), FVector(1540.f, 0.f, Fanale::LampadaZ + 60.f));
	for (const float Lato : { 1.f, -1.f })
	{
		AStaticMeshActor* A = Pezzo(TEXT("fanale_ala"), FVector(1540.f, 0.f, Fanale::LampadaZ + 60.f));
		if (A) { A->SetActorScale3D(FVector(1.f, Lato, 1.f)); }
		Ali.Add(A);
	}
	Registro = Pezzo(TEXT("fanale_registro"), FVector(1900.f, Bordo - 60.f, Fanale::Guasti[2].Z));

	const TCHAR* const Inviti_[] = { TEXT("stringi la ghiera"), TEXT("strappa la ragnatela"), TEXT("spingi il registro") };
	for (int32 k = 0; k < 3; ++k)
	{
		const Fanale::Guasto& G = Fanale::Guasti[k];
		Punto(FVector(G.X, G.Y, G.Z), FVector(G.FuoriX, G.FuoriY, 0.f), k == 1 ? 2.6f : 3.f, Inviti_[k], true);
	}
	Compito(0, TEXT("Stringi la ghiera della lampada"), TEXT("La luce trema: la lampada balla nel suo anello.|Sali un gradino per volta, dal connettore, fino al fianco della lampada.|L'anello è alla base della lampada, alla tua sinistra: luce rossa, tieni premuto E."));
	Compito(1, TEXT("Libera la falena"), TEXT("È presa in una ragnatela, davanti alla lampada.|Passa di fianco alla lampada e vai avanti sulla lamina: la ragnatela sbarra la strada.|Avvicinati e tieni premuto E: i fili si strappano."));
	Compito(2, TEXT("Raddrizza il fascio di luce"), TEXT("Il fascio è troppo basso: la tua ombra cade sull'asfalto, dove nessuno guarda.|Il registro è la grossa vite sulla parete di destra: dalla lamina salta sulle due mensole.|Mettiti davanti alla vite e tieni premuto E: mentre spingi, l'ombra si alza."));
}

// Fuori dal vetro, a grandezza vera: asfalto, strisce, paracarri che escono dalla nebbia, e il muro di nebbia su cui cadono le ombre.
void AFanaleGameMode::CostruisciStrada()
{
	Forma(Cubo, FVector(Fanale::Vetro + 22000.f, 0.f, Terra - 50.f), FVector(43000.f, 60000.f, 100.f), FLinearColor(0.035f, 0.036f, 0.040f));
	Forma(Cubo, FVector(Muro + 150.f, 0.f, 9000.f), FVector(100.f, 90000.f, 26000.f), FLinearColor(0.42f, 0.44f, 0.47f));
	for (int32 k = 0; k < 4; ++k) { Strisce.Add(Forma(Cubo, FVector(Fanale::Vetro, -7200.f, Terra + 2.f), FVector(6500.f, 540.f, 6.f), FLinearColor(0.55f, 0.55f, 0.52f))); }
	for (int32 k = 0; k < 6; ++k) { Paracarri.Add(Pezzo(TEXT("fanale_paracarro"), FVector(Fanale::Vetro, k % 2 ? 8600.f : -21000.f, Terra))); }
	Cartello = Pezzo(TEXT("fanale_cartello"), FVector(Muro + 900.f, 3300.f, Terra));
	if (Cartello) { Cartello->SetActorHiddenInGame(true); }
	OmbraElia = Pezzo(TEXT("fanale_ombra"), FVector(Muro, 0.f, Terra));
	OmbraFalena = Pezzo(TEXT("fanale_ombra_falena"), FVector(Muro, 0.f, Terra));
	for (AStaticMeshActor* A : { OmbraElia.Get(), OmbraFalena.Get() })
	{
		if (A) { A->GetStaticMeshComponent()->SetCastShadow(false); A->SetActorHiddenInGame(true); }
	}
	// La luce sulla nebbia parte gia fuori: se partisse dalla lampada, i pezzi qui dentro farebbero ombra due volte.
	Basso = Faro(FVector(Fanale::Vetro + 200.f, 0.f, 650.f), FVector(9800.f, 0.f, Terra), Alogena, 0.f, 40.f, 14000.f, 0.6f);
	Alto = Faro(FVector(26000.f, 0.f, 9000.f), FVector(Muro, 0.f, 1500.f), Alogena, 0.f, 62.f, 30000.f, 0.f);
	SuiFiori = Faro(FVector(Fanale::Vetro + 200.f, 700.f, 700.f), FVector(Fanale::Vetro + Fanale::Metro, 3300.f, 1300.f), Alogena, 0.f, 30.f, 8000.f, 0.4f);
	SulViso = Faro(FVector(Fanale::Vetro + 120.f, 0.f, 620.f), FVector(4700.f, -500.f, 780.f), Alogena, 0.f, 48.f, 4200.f, 0.2f);
}

void AFanaleGameMode::AggiornaLuce(float Delta)
{
	Tempo += Delta;
	const bool bFerma = Passo >= EPasso::Frenata;
	const float Vuole = Riparati < 1 ? Fanale::Tremolio(Tempo) : bFerma && TempoFrena > Fanale::Ferma() ? 0.55f : 1.f; // a macchina ferma Bruno abbassa i fari
	Luce_ = Riparati < 1 ? Vuole : FMath::FInterpTo(Luce_, Vuole, Delta, 2.5f);
	// Mentre spinge il registro il fascio si alza sotto le sue mani: non e un premio alla fine.
	Alzata = Riparati >= 3 ? FMath::FInterpTo(Alzata, 1.f, Delta, 3.f) : Riparati == 2 && Progresso.IsValidIndex(2) ? 0.85f * FMath::SmoothStep(0.f, 1.f, Progresso[2]) : 0.f;
	if (Fascio) { Fascio->SpotLightComponent->SetIntensity(9000.f * Luce_); }
	if (Bagliore_) { Bagliore_->PointLightComponent->SetIntensity(70.f * Luce_); }
	if (Basso) { Basso->SpotLightComponent->SetIntensity(26000.f * Luce_ * (1.f - 0.7f * Alzata)); }
	if (Alto) { Alto->SpotLightComponent->SetIntensity(140000.f * Luce_ * (0.12f + 0.88f * Alzata)); }
	if (SuiFiori) { SuiFiori->SpotLightComponent->SetIntensity(TempoFrena < 0.f ? 0.f : 22000.f * FMath::SmoothStep(1.2f, 3.f, TempoFrena)); }
	if (Lampada) { Scalda(Lampada, 0.9f * Luce_); }
	if (Registro) { Registro->SetActorRotation(FQuat(FVector::RightVector, 1.6f * Alzata)); }
}

// Chi sta davanti alla lampada ha un'ombra. Con il fascio basso e stesa sull'asfalto; quando il fascio si alza si mette in piedi sulla nebbia.
void AFanaleGameMode::AggiornaOmbra(AStaticMeshActor* Quale, const FVector& Piedi, bool bSiVede) const
{
	if (!Quale) { return; }
	Quale->SetActorHiddenInGame(!bSiVede);
	if (!bSiVede) { return; }
	const float K = Fanale::Grandezza(Piedi.X);
	const FVector InPiedi(Muro, Piedi.Y * K, Fanale::LampadaZ + (Piedi.Z - Fanale::LampadaZ) * K);
	const FVector Stesa(9000.f, Piedi.Y * 8.f, Terra + 12.f);
	Quale->SetActorLocationAndRotation(FMath::Lerp(Stesa, InPiedi, Alzata), FRotator(-90.f * (1.f - Alzata), 0.f, 0.f));
	Quale->SetActorScale3D(FVector(1.f, FMath::Lerp(0.35f * K, K, Alzata), FMath::Lerp(0.35f * K, K, Alzata)));
}

void AFanaleGameMode::AggiornaFalena(float Delta)
{
	const bool bLibera = Riparati >= 2;
	FVector P(1540.f, 0.f, Fanale::LampadaZ + 60.f);
	FVector Verso = FVector::UpVector;
	float Battito_ = 0.f;
	if (bLibera)
	{
		TempoFalena += Delta;
		float X, Y, Z, X2, Y2, Z2;
		Fanale::Falena(TempoFalena, X, Y, Z);
		Fanale::Falena(TempoFalena + 0.05f, X2, Y2, Z2);
		// Dalla tela al suo giro ci arriva volando, non di scatto.
		P = FMath::Lerp(P + FVector(0.f, 0.f, 260.f * FMath::Min(1.f, TempoFalena)), FVector(X, Y, Z), FMath::SmoothStep(0.f, 2.4f, TempoFalena));
		Verso = FVector(X2 - X, Y2 - Y, Z2 - Z).GetSafeNormal();
		Battito_ = 52.f * FMath::Sin(36.f * TempoFalena);
	}
	else
	{
		// Presa: sta ferma, poi prova a liberarsi, poi si ferma di nuovo.
		const float Prova = FMath::Max(0.f, FMath::Sin(1.9f * Tempo));
		Battito_ = 12.f + 26.f * Prova * FMath::Sin(41.f * Tempo);
	}
	const FQuat Gira = bLibera ? FQuat(Verso.Rotation()) : FQuat(FRotator(80.f, 0.f, 0.f));
	if (Corpo) { Corpo->SetActorLocationAndRotation(P, Gira); }
	for (int32 k = 0; k < Ali.Num(); ++k)
	{
		if (Ali[k]) { Ali[k]->SetActorLocationAndRotation(P, Gira * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(k ? -Battito_ : Battito_))); }
	}
	AggiornaOmbra(OmbraFalena, P, Riparati >= 1 && Passo < EPasso::Frenata && Fanale::NelFascio(P.X, P.Y, P.Z));
}

void AFanaleGameMode::AggiornaElia(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const FVector Piedi = Qui - FVector(0.f, 0.f, 92.f);
	const bool bFascio = Fanale::NelFascio(Qui.X, Qui.Y, Qui.Z);
	// La sua ombra si vede da quando la ragnatela non c'e piu: prima c'e quella della falena.
	AggiornaOmbra(OmbraElia, Piedi, Riparati >= 2 && bFascio && !(TempoFrena > Fanale::Ferma()));
	if (Lui->InTrasporto()) { return; }

	for (const Fanale::Piano& P : Fanale::Piani)
	{
		if (FMath::Abs(Qui.X - P.X) < P.LungoX / 2.f && FMath::Abs(Qui.Y - P.Y) < P.LungoY / 2.f && FMath::Abs(Piedi.Z - P.Z) < 20.f)
		{
			// Si torna un poco dentro al bordo, mai proprio dove si e caduti.
			const float DentroX = FMath::Max(0.f, P.LungoX / 2.f - 80.f), DentroY = FMath::Max(0.f, P.LungoY / 2.f - 80.f);
			Sicuro = FVector(FMath::Clamp(Qui.X, P.X - DentroX, P.X + DentroX), FMath::Clamp(Qui.Y, P.Y - DentroY, P.Y + DentroY), P.Z + 100.f);
		}
	}
	if (Piedi.Z < Sicuro.Z - 100.f - 380.f || Piedi.Z < -60.f)
	{
		Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(0.f, 0.f, 420.f), Filamento, 1.5f, TEXT("soffio"));
		return;
	}

	Calore = Fanale::Riscalda(Calore, bFascio && Passo < EPasso::Frenata, Qui.X, Luce_, Delta);
	if (Calore > 0.45f)
	{
		Lui->Lampo(0.4f * (Calore - 0.45f));
		if (FMath::FRand() < 5.f * Delta) { Effetti->Sbuffo(Qui + FVector(FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-20.f, 20.f), 20.f), FVector(0.f, 0.f, 70.f), 14.f, 1.1f, 0.3f); }
	}
	if (Calore >= 1.f)
	{
		Calore = 0.f;
		const FVector Ombra(620.f, 430.f, Fanale::Piani[4].Z + 100.f);
		Riporta(Ombra, (Qui + Ombra) / 2.f + FVector(0.f, 160.f, 260.f), FVector(1500.f, 0.f, 650.f), 1.2f, TEXT("soffio"));
		if (++Bruciature <= 3) { Consiglia(TEXT("Davanti al vetro scotta: spostati di lato e si raffredda"), 6.f); }
	}
}

void AFanaleGameMode::AggiornaStrada(float Delta)
{
	const float Va_ = TempoFrena < 0.f ? Fanale::Andatura : Fanale::Velocita(TempoFrena);
	Corsa += Va_ * Fanale::Metro * Delta;
	auto Scorre = [&](float Inizio) { float X = FMath::Fmod(Inizio - Corsa, Giro); return Fanale::Vetro + (X < 0.f ? X + Giro : X); };
	for (int32 k = 0; k < Strisce.Num(); ++k) { if (Strisce[k]) { Strisce[k]->SetActorLocation(FVector(Scorre(Giro / Strisce.Num() * k), -7200.f, Terra + 2.f)); } }
	for (int32 k = 0; k < Paracarri.Num(); ++k)
	{
		if (Paracarri[k]) { Paracarri[k]->SetActorLocation(FVector(Scorre(Giro / 3.f * (k / 2)), k % 2 ? 8600.f : -21000.f, Terra)); }
	}
	if (Cartello && TempoFrena >= 0.f) { Cartello->SetActorHiddenInGame(false); Cartello->SetActorLocation(FVector(Fanale::Vetro + Fanale::Distanza(TempoFrena) * Fanale::Metro, 3300.f, Terra)); }
}

// Farsi vedere, la frenata, i fiori, le nocche di Bruno: ogni passo comincia quando chi parlava ha finito.
void AFanaleGameMode::AggiornaStoria(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	if (Passo == EPasso::Ripara)
	{
		if (Riparati < 3 || StaRecitando()) { return; }
		Passo = EPasso::Mostrati;
		Calore = FMath::Min(Calore, Fanale::CalorePartenza);
		Adesso(TEXT("Fai vedere la tua ombra: mettiti davanti alla lampada"), TEXT("Più sei vicino alla luce, più la tua ombra è grande.|Torna sulla lamina, vai verso la lampada e fermati davanti al vetro acceso.|Resta lì qualche secondo. Se scotta, spostati di lato e poi torna."));
	}
	else if (Passo == EPasso::Mostrati)
	{
		const FVector Qui = Lui->GetActorLocation();
		const bool bFascio = Fanale::NelFascio(Qui.X, Qui.Y, Qui.Z) && !Lui->InTrasporto();
		Visto = Fanale::Vede(Visto, bFascio, Qui.X, Delta);
		if (bFascio && Fanale::Grandezza(Qui.X) < Fanale::Soglia) { Consiglia(TEXT("Ancora più vicino alla lampada"), 0.4f); }
		if (Visto < 1.f) { return; }
		Passo = EPasso::Frenata;
		TempoFrena = 0.f;
		Calore = 0.f;
		Adesso(TEXT("Tieniti"), TEXT("Ti hanno visto: Bruno sta frenando."));
		Recita({ { 0.f, TEXT("SARA: Frena! C'è un uomo!") } });
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->SetActorHiddenInGame(true); Bruno->bOccupato = true; Bruno->Accosto = 0.f; }
	}
	else if (Passo == EPasso::Frenata)
	{
		const float Prima = TempoFrena;
		TempoFrena += Delta;
		if (Prima < Fanale::Reazione && TempoFrena >= Fanale::Reazione)
		{
			if (S) { S->Suona(TEXT("stridio"), FVector(Fanale::Vetro, 0.f, 0.f), 0.9f, 0.f, 0.6f); }
			Lui->Scossa(0.7f);
		}
		if (Prima < Fanale::Ferma() && TempoFrena >= Fanale::Ferma()) { Lui->Scossa(0.35f); if (S) { S->Suona(TEXT("molla"), Filamento, 0.6f, 0.f, 0.6f); } }
		if (TempoFrena < Fanale::Ferma() + 1.f || StaRecitando()) { return; }
		Passo = EPasso::Fiori;
		Adesso(TEXT("Guarda fuori, oltre il vetro"), TEXT("La macchina è ferma a un metro da un cartello.|Guarda in basso sul palo, a destra: qualcuno ci ha legato dei fiori."));
		Recita({ { 0.6f, TEXT("BRUNO: Dove?") }, { 0.6f, TEXT("SARA: Lì. Grande come una casa.") }, { 0.9f, TEXT("BRUNO: È la falena nel fanale.") }, { 0.8f, TEXT("SARA: Le falene non hanno le mani.") },
			{ 2.f, TEXT("SARA: E quei fiori?") }, { 0.8f, TEXT("BRUNO: Li lasciano qui, al bivio. Sulla statale non ci si può fermare.") }, { 1.4f, TEXT("VERA: Li porta Nina. Ogni ottobre.") }, { 1.6f, TEXT("ELIA: Adesso ne ha dieci.") } });
	}
	else if (Passo == EPasso::Fiori)
	{
		TempoFrena += Delta;
		if (StaRecitando()) { return; }
		Passo = EPasso::Bussa;
		TempoBruno = 0.f;
		Adesso(TEXT("Aspetta: Bruno è sceso"), TEXT("È venuto a guardare il fanale. Con la luce negli occhi non può vederti.|Bussa sul vetro e poi se ne va: resta dove sei."));
	}
	else if (Passo == EPasso::Bussa) { TempoFrena += Delta; }
}

// Il viso arriva davanti alla lente, le nocche battono tre volte. Guarda proprio dove sta Elia, ma ha la luce negli occhi.
void AFanaleGameMode::AggiornaBruno(float Delta)
{
	if (TempoBruno < 0.f) { return; }
	const USuoni* S = USuoni::Di(this);
	TempoBruno += Delta;
	// Se il modello di Bruno manca, la strada si apre lo stesso.
	if (!Bruno) { if (Passo == EPasso::Bussa && TempoBruno > 2.f) { ApriUscita(); } return; }
	const float Arriva = FMath::SmoothStep(0.5f, 4.2f, TempoBruno);
	Bruno->SetActorHiddenInGame(TempoBruno < 0.3f || Va >= 1.f);
	Bruno->Viso = FMath::Lerp(FMath::Lerp(FVector(6400.f, -4600.f, 2600.f), FVector(4700.f, -500.f, 780.f), Arriva), FVector(6200.f, -5200.f, 2800.f), FMath::SmoothStep(0.f, 1.f, Va));
	Bruno->Verso = FRotator(0.f, 172.f, 0.f);
	Bruno->Chino = 22.f * Arriva * (1.f - Va);
	Bruno->Osserva(Filamento, false);
	if (SulViso) { SulViso->SpotLightComponent->SetIntensity(6500.f * Arriva * (1.f - Va)); }

	if (!bChiama && TempoBruno > 4.4f) { bChiama = true; Recita({ { 0.f, TEXT("BRUNO (davanti): Vieni fuori, falena.") } }); }
	else if (bChiama && TempoColpi < 0.f && !StaRecitando()) { TempoColpi = 0.f; }
	float Tocca = 0.f;
	if (TempoColpi >= 0.f)
	{
		const float Prima = TempoColpi;
		TempoColpi += Delta;
		for (const float T : Colpi)
		{
			Tocca = FMath::Max(Tocca, 1.f - FMath::Abs(TempoColpi - T) / 0.24f);
			if (Prima < T && TempoColpi >= T)
			{
				const FVector Dove(Fanale::Vetro, -420.f, 760.f);
				if (S) { S->Suona(TEXT("toc"), Dove, 1.f, 0.f, 0.6f); }
				Elia()->Scossa(0.35f);
				for (int32 k = 0; k < 10; ++k) { Effetti->Sbuffo(Dove + FVector(-30.f, FMath::FRandRange(-260.f, 260.f), FMath::FRandRange(-200.f, 260.f)), FVector(-60.f, 0.f, -40.f), FMath::FRandRange(8.f, 20.f), 1.4f, 0.3f); }
			}
		}
	}
	const float Mano = FMath::SmoothStep(3.4f, 5.f, TempoBruno) * (1.f - Va);
	Bruno->Allunga(FVector(FMath::Lerp(3150.f, 2790.f, Tocca), -420.f, 760.f), FVector(-1.f, 0.f, 0.f), Mano);
	Bruno->Stringi(1.f);
	if (!bSaluta && TempoColpi > 3.2f)
	{
		bSaluta = true;
		Recita({ { 0.f, TEXT("BRUNO (davanti): Con questa luce negli occhi non vedo niente.") }, { 1.2f, TEXT("ELIA: Tre colpi. Anche lui.") } });
	}
	else if (bSaluta && !StaRecitando()) { Va = FMath::Min(1.f, Va + Delta / 2.6f); if (Va >= 1.f && Passo == EPasso::Bussa) { ApriUscita(); } }
}

void AFanaleGameMode::ApriUscita()
{
	Passo = EPasso::Uscita;
	Adesso(TEXT("Segui il tubo dell'acqua, fino al vetro"), TEXT("È il tubo che lava i vetri: da qui sale fino al parabrezza.|Dalla lamina, guardando la strada, salta sulle due mensole di sinistra.|In fondo c'è l'imbocco del tubo: accostati e tieni premuto E."));
	Recita({ { 0.6f, TEXT("BRUNO: Una falena. Te l'avevo detto.") }, { 1.f, TEXT("ELIA: Il tubo dell'acqua. Sale fino al vetro.") } });
	Varco(Uscita, -FVector::RightVector, TEXT("/Game/Mappe/f2_parabrezza"));
}

void AFanaleGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Recita({ { 0.7f, TEXT("BRUNO: Oh. Si è ripreso.") }, { 1.f, TEXT("SARA: Cos'è quell'ombra, nella nebbia?") }, { 0.7f, TEXT("BRUNO: Una falena. È finita nel fanale.") } });
	}
	else if (Quale == 1)
	{
		if (Ragnatela) { Ragnatela->SetActorHiddenInGame(true); }
		if (MuroTela) { MuroTela->SetActorEnableCollision(false); }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("carta"), FVector(1545.f, 0.f, Fanale::LampadaZ), 0.8f, 0.05f, 1.3f); }
		Recita({ { 0.8f, TEXT("ELIA: Vai. Sei libera.") }, { 1.8f, TEXT("ELIA: Quell'ombra per terra. Sono io.") } });
	}
	else
	{
		Recita({ { 0.9f, TEXT("VERA: Da lontano si vedono solo i fari. Mai chi c'è dietro.") }, { 1.2f, TEXT("ELIA: Stavolta sì.") } });
	}
}

void AFanaleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Punti.Num() < 3 || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaLuce(DeltaSeconds);
	AggiornaFalena(DeltaSeconds);
	AggiornaElia(DeltaSeconds);
	AggiornaStrada(DeltaSeconds);
	AggiornaStoria(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
}
