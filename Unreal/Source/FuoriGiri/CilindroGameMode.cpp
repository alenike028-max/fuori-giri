#include "CilindroGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Gigante.h"
#include "Kismet/GameplayStatics.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	const FVector Nicchia(1230.f, 0.f, 100.f);
	constexpr float SpessorePistone = 1100.f;
	constexpr float DurataRiparazione = 4.f;
	constexpr float Visita = 14.f; // Bruno guarda dal foro: il finale aspetta
	constexpr float LuceLampade = 45.f;
	constexpr float LuceLampadeVicine = 12.f; // con il pistone in alto si e a un metro dalle lampade
	constexpr int32 Lati = 32;
	constexpr float GradiLato = 360.f / Lati;
	constexpr int32 LatoVarco = 8; // nella camera della candela, l'apertura verso la testata
	constexpr float AltezzaNicchia = 350.f;
	constexpr float PianoCamera = Cilindro::AltezzaTestata + Cilindro::SpessoreTestata;

	// Nicchie scavate nella parete: a quale lato, a che altezza.
	struct FNicchia { int32 Lato; float Base; };
	const FNicchia Nicchie[] = { { 0, 0.f }, { 8, 0.f }, { 19, Cilindro::AltezzaNicchiaAlta } };

	// Caldo il motore, azzurro dove si e al sicuro.
	const FLinearColor Metallo(0.62f, 0.28f, 0.11f);
	const FLinearColor Bordo(0.80f, 0.42f, 0.14f);
	const FLinearColor Sicuro(0.12f, 0.36f, 0.55f);
	const FLinearColor Piano(0.40f, 0.36f, 0.34f);

	FVector Polare(float Gradi, float Distanza, float Z)
	{
		const float Rad = FMath::DegreesToRadians(Gradi);
		return FVector(FMath::Cos(Rad) * Distanza, FMath::Sin(Rad) * Distanza, Z);
	}
}

void ACilindroGameMode::StartPlay()
{
	CostruisciStanza();
	Super::StartPlay();
	AvviaSuoni();
	Di(TEXT("ELIA: Sono... dentro il cilindro."), 5.f);
}

void ACilindroGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, 180.f, 0.f), Nicchia));
}

// Anello di blocchi: pareti e soffitto forato.
void ACilindroGameMode::Anello(float Interno, float Esterno, float Da, float A, const FLinearColor& Colore)
{
	const float Larghezza = 2.f * PI * Esterno / Lati + 10.f;
	for (int32 i = 0; i < Lati; ++i)
	{
		Forma(Cubo, Polare(GradiLato * i, (Interno + Esterno) / 2.f, (Da + A) / 2.f), FVector(Esterno - Interno, Larghezza, A - Da), Colore, GradiLato * i);
	}
}

void ACilindroGameMode::CostruisciNicchia(float Gradi, float Base, const FLinearColor& Colore)
{
	const FVector Fuori = Polare(Gradi, 1.f, 0.f);
	const FVector DiLato = Polare(Gradi + 90.f, 1.f, 0.f);
	auto Blocco = [&](float Distanza, float Lato, float Z, const FVector& Misure, const FLinearColor& Tinta)
	{
		Forma(Cubo, Fuori * Distanza + DiLato * Lato + FVector(0.f, 0.f, Base + Z), Misure, Tinta, Gradi);
	};
	// Cinque centimetri dietro la parete, per non sbucare dal metallo.
	Blocco(1280.f, 0.f, -50.f, FVector(550.f, 700.f, 100.f), Colore);
	Blocco(1280.f, 0.f, AltezzaNicchia + 50.f, FVector(550.f, 700.f, 100.f), Colore);
	Blocco(1575.f, 0.f, 175.f, FVector(50.f, 700.f, 550.f), Colore);
	Blocco(1300.f, 325.f, 175.f, FVector(500.f, 50.f, 550.f), Colore);
	Blocco(1300.f, -325.f, 175.f, FVector(500.f, 50.f, 550.f), Colore);
}

void ACilindroGameMode::CostruisciStanza()
{
	using namespace Cilindro;

	Pistone = Forma(Tondo, FVector(0.f, 0.f, -SpessorePistone / 2.f), FVector(2.f * Raggio, 2.f * Raggio, SpessorePistone), Piano);
	if (AStaticMeshActor* Cielo = Pezzo(TEXT("sala_pistone"), FVector::ZeroVector))
	{
		// La forma semplice resta come collisione; sotto il cielo scolpito c'e il mantello.
		Pistone->SetActorHiddenInGame(true);
		AStaticMeshActor* Mantello = Forma(Tondo, FVector(0.f, 0.f, -650.f), FVector(1970.f, 1970.f, 900.f), Piano);
		Mantello->SetActorEnableCollision(false);
		for (AStaticMeshActor* A : { Cielo, Mantello }) { A->AttachToActor(Pistone, FAttachmentTransformRules::KeepWorldTransform); }
	}
	Pezzo(TEXT("sala_parete"), FVector::ZeroVector);
	Pezzo(TEXT("sala_guarnizione"), FVector::ZeroVector);
	Pezzo(TEXT("sala_bocca"), FVector(0.f, 0.f, AltezzaTestata));
	for (int32 i = 0; i < 4; ++i) { Pezzo(TEXT("sala_valvola"), Polare(45.f + 90.f * i, 470.f, AltezzaTestata)); }

	// Parete, con le aperture delle nicchie.
	const float Larghezza = 2.f * PI * (Raggio + 50.f) / Lati + 20.f;
	for (int32 i = 0; i < Lati; ++i)
	{
		auto Tratto = [&](float Da, float A, const FLinearColor& Colore)
		{
			if (A > Da) { Forma(Cubo, Polare(GradiLato * i, Raggio + 50.f, (Da + A) / 2.f), FVector(100.f, Larghezza, A - Da), Colore, GradiLato * i); }
		};
		const FNicchia* Apertura = nullptr;
		for (const FNicchia& N : Nicchie)
		{
			const int32 Distacco = FMath::Abs(i - N.Lato);
			if (FMath::Min(Distacco, Lati - Distacco) <= 1) { Apertura = &N; }
		}
		if (!Apertura) { Tratto(-200.f, AltezzaTestata, Metallo); continue; }
		if (Apertura->Base > 0.f) { Tratto(-200.f, Apertura->Base - 40.f, Metallo); Tratto(Apertura->Base - 40.f, Apertura->Base - 1.f, Bordo); }
		Tratto(Apertura->Base + AltezzaNicchia - 1.f, Apertura->Base + AltezzaNicchia + 40.f, Bordo);
		Tratto(Apertura->Base + AltezzaNicchia + 40.f, AltezzaTestata, Metallo);
	}
	for (const FNicchia& N : Nicchie)
	{
		const float Gradi = GradiLato * N.Lato;
		CostruisciNicchia(Gradi, N.Base, Sicuro);
		Pezzo(TEXT("sala_cornice"), FVector(0.f, 0.f, N.Base), Gradi);
		Pezzo(TEXT("sala_tubo"), Polare(Gradi, 1532.f, N.Base + 312.f), Gradi);
		Pezzo(TEXT("sala_lampada"), Polare(Gradi, 1350.f, N.Base + AltezzaNicchia), Gradi);
		Pezzo(TEXT("sala_bullone"), Polare(Gradi + 9.f, 1480.f, N.Base), Gradi + 20.f);
		Pezzo(TEXT("sala_bullone"), Polare(Gradi + 7.5f, 1500.f, N.Base), Gradi + 47.f);
	}

	// Soffitto con il foro, e sopra la camera della candela.
	Anello(RaggioForo, Raggio + 100.f, AltezzaTestata, PianoCamera, Bordo);
	// La parete ha un varco: la guida di una valvola, da cui si sale nella testata.
	for (int32 i = 0; i < Lati; ++i)
	{
		const bool bVarco = FMath::Abs(i - LatoVarco) <= 1;
		auto Fascia = [&](float Da, float A) { Forma(Cubo, Polare(GradiLato * i, 675.f, PianoCamera + (Da + A) / 2.f), FVector(50.f, 2.f * PI * 700.f / Lati + 10.f, A - Da), Sicuro, GradiLato * i); };
		if (!bVarco) { Fascia(0.f, 450.f); continue; }
		Fascia(0.f, 100.f);
		Fascia(226.f, 450.f);
	}
	Pezzo(TEXT("varco_alluminio"), Polare(GradiLato * LatoVarco, 656.f, PianoCamera + 107.f), GradiLato * LatoVarco);
	for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, Polare(GradiLato * LatoVarco + Lato * 14.6f, 672.f, PianoCamera + 163.f), FVector(50.f, 152.f, 128.f), Sicuro, GradiLato * LatoVarco + Lato * 14.6f); }
	Luce(Polare(GradiLato * LatoVarco, 900.f, PianoCamera + 160.f), FLinearColor(1.f, 0.72f, 0.36f), 2.f);
	Coperchio = Forma(Tondo, FVector(0.f, 0.f, PianoCamera + 475.f), FVector(1500.f, 1500.f, 50.f), Metallo);
	Forma(Tondo, Polare(180.f, 560.f, PianoCamera + 17.f), FVector(230.f, 230.f, 34.f), Bordo)->SetActorEnableCollision(false);
	AStaticMeshActor* Candela = Forma(Tondo, Polare(180.f, 560.f, PianoCamera + 170.f), FVector(190.f, 190.f, 340.f), FLinearColor(0.85f, 0.82f, 0.75f));
	if (Pezzo(TEXT("sala_candela"), Polare(180.f, 560.f, PianoCamera + 34.f))) { Candela->SetActorHiddenInGame(true); }

	for (int32 i = 0; i < 4; ++i)
	{
		Pezzo(TEXT("sala_lampada"), Polare(90.f * i, 780.f, AltezzaTestata));
		Lampade.Add(Luce(Polare(90.f * i, 780.f, AltezzaTestata - 75.f), FLinearColor(1.f, 0.62f, 0.32f), LuceLampade));
	}
	Luce(FVector(0.f, 0.f, PianoCamera + 380.f), FLinearColor(0.45f, 0.7f, 1.f), 22.f);
	for (const FNicchia& N : Nicchie) { Luce(Polare(GradiLato * N.Lato, 1350.f, N.Base + 290.f), FLinearColor(0.35f, 0.6f, 1.f), 5.f); }

	const FString Invito = TEXT("Riparare");
	for (int32 i = 1; i <= 2; ++i)
	{
		const float Gradi = GradiLato * Nicchie[i].Lato;
		Punto(Polare(Gradi, 1480.f, Nicchie[i].Base + 120.f), -Polare(Gradi, 1.f, 0.f), DurataRiparazione, Invito, true);
		Pezzo(TEXT("sala_guasto"), Punti.Last(), Gradi);
	}
	Punto(Polare(180.f, 480.f, PianoCamera + 110.f), FVector::ForwardVector, DurataRiparazione, Invito, true);
	Aria(EAria::Vapore, 0.7f);
	Aria(EAria::Braci, 0.35f);
	Compito(0, TEXT("Chiudi la perdita nella nicchia"), TEXT("Il vapore esce da una nicchia della parete, al piano del pistone.|Uscendo dalla nicchia dove ti sei svegliato è a sinistra: raggiungi il vapore e tieni premuto E. Nelle nicchie azzurre sei al sicuro."));
	Compito(1, TEXT("Raggiungi la nicchia in alto"), TEXT("È quasi di fronte alla nicchia dove ti sei svegliato, ma più in alto: ti serve il pistone.|Quando avviano, resta sul pistone vicino alla nicchia alta: ti porta su lui. Salta dentro mentre sale e tieni premuto E."));
	Compito(2, TEXT("Sali alla candela"), TEXT("Al centro del soffitto c'è un foro.|Mettiti al centro del pistone e aspetta che avviino: salendo passi dal foro. La perdita è accanto alla candela: tieni premuto E."));
}

void ACilindroGameMode::CambioFase()
{
	if (AEliaCharacter* Lui = Elia()) { Lui->VistaLarga(Orologio.Corrente == Cilindro::Fase::Effetto); }
	if (Orologio.Corrente == Cilindro::Fase::Effetto)
	{
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("avviamento"), FVector(0.f, 0.f, 300.f), 0.8f, 0.03f); }
		if (AEliaCharacter* Lui = Elia()) { Lui->Scossa(0.45f); }
	}
	if (Orologio.Corrente == Cilindro::Fase::Avviso)
	{
		const TCHAR* Frasi[] = {
			TEXT("BRUNO: Vabbè, intanto proviamo. Gira la chiave."),
			TEXT("BRUNO: È il motore. Riprova."),
			TEXT("BRUNO: Metti in moto, sentiamo.") };
		Di(Frasi[Orologio.Avviamenti % 3], Cilindro::DurataAvviso);
	}
	else if (Orologio.Corrente == Cilindro::Fase::Calma && Orologio.Avviamenti == 1)
	{
		Di(TEXT("BRUNO: Strano. Sembrava una voce."), 5.f);
	}
}

void ACilindroGameMode::AggiornaEffetti(float Delta)
{
	auto Scocca = [Delta](float& Pausa, float Ogni)
	{
		Pausa -= Delta;
		if (Pausa > 0.f) { return false; }
		Pausa = Ogni;
		return true;
	};

	const float Vicino = Orologio.Pistone() / Cilindro::Corsa;
	for (APointLight* Lampada : Lampade) { Lampada->PointLightComponent->SetIntensity(FMath::Lerp(LuceLampade, LuceLampadeVicine, Vicino)); }

	EffettiRiparazioni(Delta, true);

	// Il motore gira: polvere dal soffitto e vapore lungo il bordo del pistone.
	const bool bGira = Orologio.Corrente == Cilindro::Fase::Effetto;
	if (bGira && Scocca(AttesaPolvere, 0.05f))
	{
		const float Gradi = FMath::FRandRange(0.f, 360.f);
		Effetti->Sbuffo(Polare(Gradi, 940.f, Orologio.Pistone() + 15.f), -Polare(Gradi, 60.f, 0.f), 170.f, 1.6f, 0.55f);
		Effetti->Sbuffo(Polare(Gradi + 140.f, FMath::FRandRange(300.f, 900.f), Cilindro::AltezzaTestata - 25.f), FVector(0.f, 0.f, -110.f), 110.f, 1.5f, 0.5f);
	}
}

void ACilindroGameMode::AvviaSuoni()
{
	const USuoni* S = USuoni::Di(this);
	if (!S) { return; }
	SuonoFondo = S->Ciclo(TEXT("ciclo_fondo"), 0.45f);
	SuonoMotore = S->Ciclo(TEXT("ciclo_motore"), 0.f);
	SuonoAria = S->Ciclo(TEXT("ciclo_aria"), 0.f);
	for (const FVector& Punto : Punti) { SuoniVapore.Add(S->Ciclo(TEXT("ciclo_vapore"), 0.3f, &Punto)); }
}

void ACilindroGameMode::AggiornaSuoni(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	if (!S || Delta <= 0.f) { return; }

	const bool bGira = Orologio.Corrente == Cilindro::Fase::Effetto;
	const float Altezza = Orologio.Pistone();
	const float Velocita = (Altezza - AltezzaPrima) / Delta;
	// In cima il pistone inverte la corsa: colpo d'aria compressa.
	if (bGira && VelocitaPrima > 0.f && Velocita <= 0.f && Altezza > 0.9f * Cilindro::Corsa)
	{
		S->Suona(TEXT("colpo_pistone"), FVector(0.f, 0.f, Cilindro::AltezzaTestata), 0.9f, 0.04f);
		if (AEliaCharacter* Lui = Elia()) { Lui->Scossa(0.6f); }
	}
	AltezzaPrima = Altezza;
	VelocitaPrima = Velocita;

	const float Spinta = FMath::Clamp(FMath::Abs(Velocita) / 800.f, 0.f, 1.f);
	if (bGira && Elia()) { Elia()->Scossa(0.03f + 0.07f * Spinta); }
	ForzaMotore = FMath::FInterpTo(ForzaMotore, bGira ? 1.f : 0.f, Delta, bGira ? 1.2f : 2.5f);
	if (SuonoMotore)
	{
		SuonoMotore->SetVolumeMultiplier(0.65f * ForzaMotore);
		SuonoMotore->SetPitchMultiplier(0.75f + 0.2f * ForzaMotore + 0.3f * Spinta);
	}
	if (SuonoAria)
	{
		SuonoAria->SetVolumeMultiplier(0.6f * Spinta);
		SuonoAria->SetPitchMultiplier(0.8f + 0.4f * Spinta);
	}
	// Prima dei tre colpi cala il silenzio.
	ForzaFondo = FMath::FInterpConstantTo(ForzaFondo, TempoFinale > 6.f + Visita ? 0.f : 1.f, Delta, 0.25f);
	if (SuonoFondo) { SuonoFondo->SetVolumeMultiplier(0.45f * ForzaFondo); }

	SuoniRiparazioni(Delta);
}

// Il coperchio si apre come un cielo: Bruno guarda giu con la torcia, e per un momento vede Elia.
void ACilindroGameMode::GuardaBruno(float Prima)
{
	const float T = TempoFinale;
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	if (!Lui || !Coperchio || T < 4.5f || T > 21.f) { if (Bruno && T > 21.f) { Bruno->SetActorHiddenInGame(true); } return; }

	const FVector Cielo(0.f, 0.f, PianoCamera + 475.f);
	const FVector Io = Lui->Occhi();
	for (const float Giro : { 4.6f, 5.4f, 6.2f, 18.8f })
	{
		// La candela che si svita, sentita da dentro.
		if (Passa(Giro)) { if (S) { S->Suona(TEXT("chiave_1"), Cielo, 1.f, 0.05f, 0.35f); } Lui->Scossa(0.45f); }
	}
	const float Apre = FMath::SmoothStep(6.4f, 8.4f, T) * (1.f - FMath::SmoothStep(17.2f, 18.8f, T));
	Coperchio->SetActorLocation(Cielo + FVector(1750.f * Apre, 0.f, 90.f * FMath::Min(1.f, 6.f * Apre)));
	if (!Bruno && T > 6.f)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (!Bruno) { return; }
		LuceBruno = Luce(Cielo + FVector(420.f, 0.f, 60.f), FLinearColor(0.75f, 0.85f, 1.f), 0.f);
		Torcia = GetWorld()->SpawnActor<ASpotLight>();
		Torcia->SetMobility(EComponentMobility::Movable);
		USpotLightComponent* L = Torcia->SpotLightComponent;
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetAttenuationRadius(3500.f);
		L->SetInnerConeAngle(7.f);
		L->SetOuterConeAngle(17.f);
		L->SetLightColor(FLinearColor(1.f, 0.95f, 0.85f));
		L->SetVolumetricScatteringIntensity(4.f);
	}
	if (!Bruno) { return; }

	const float Scende = FMath::SmoothStep(7.4f, 9.6f, T) * (1.f - FMath::SmoothStep(16.f, 17.8f, T));
	const float Curiosa = FMath::SmoothStep(11.f, 12.6f, T);
	const bool bVisto = T > 10.8f && T < 16.2f;
	Bruno->Viso = Cielo + FVector(-60.f, 0.f, FMath::Lerp(2600.f, 640.f - 130.f * Curiosa, Scende));
	Bruno->Verso = FRotator(-78.f, 180.f, 0.f);
	Bruno->Chino = 8.f;
	Bruno->Piega = 12.f * Curiosa;
	// Prima cerca con la torcia, poi il fascio trova Elia e si ferma.
	const FVector Cerca(260.f * FMath::Sin(1.7f * T), 300.f * FMath::Cos(1.3f * T), PianoCamera);
	Bruno->Osserva(bVisto ? Io : Cerca, bVisto);
	const FVector DaTorcia = Cielo + FVector(120.f, 430.f, 420.f);
	Torcia->SetActorLocation(DaTorcia);
	Torcia->SetActorRotation(FMath::RInterpTo(Torcia->GetActorRotation(), ((bVisto ? Io + FVector(70.f, 60.f, -60.f) : Cerca) - DaTorcia).Rotation(), GetWorld()->GetDeltaSeconds(), 5.f));
	Torcia->SpotLightComponent->SetIntensity(170.f * Scende * Apre);
	LuceBruno->PointLightComponent->SetIntensity(30.f * Scende);

	if (Scende > 0.4f && T < 16.5f) { Lui->MettiAFuoco(FVector::Dist(Bruno->Viso, Io), 10.f); }

	// Gli occhi di Elia vanno su da soli, poi si e di nuovo liberi di guardare.
	if (T > 6.8f && T < 9.2f) { Lui->Guarda(FMath::RInterpTo(Lui->GetControlRotation(), (Cielo + FVector(0.f, 0.f, 400.f) - Io).Rotation(), GetWorld()->GetDeltaSeconds(), 2.6f)); }
	if (Passa(6.6f)) { Di(TEXT("BRUNO: Fammi vedere la candela. Un secondo solo."), 3.f); }
	if (Passa(10.8f)) { Lui->Scossa(0.35f); Bruno->Batti(); if (S) { S->Suona(TEXT("scatto"), Io, 0.7f, 0.f, 0.3f); } }
	if (Passa(11.f)) { Di(TEXT("BRUNO (davanti): Ma... c'è qualcosa che luccica, qui dentro."), 3.2f); }
	if (Passa(15.3f)) { Di(TEXT("BRUNO (davanti): Un truciolo. Mah. Richiudo."), 2.6f); }
	if (Passa(15.6f)) { Bruno->Batti(); }
}

void ACilindroGameMode::Finale(float Delta)
{
	const float Prima = TempoFinale;
	TempoFinale += Delta;
	auto Passa = [Prima, this](float Istante) { return Prima < Istante && TempoFinale >= Istante; };

	if (Passa(1.f)) { Di(TEXT("BRUNO: Eccola! Gira come un orologio. Spegni, va'."), 4.f); }
	GuardaBruno(Prima);
	if (Passa(8.f + Visita)) { Di(TEXT("ELIA: È finita."), 3.f); }
	const USuoni* S = USuoni::Di(this);
	for (const float Colpo : { 13.f, 14.5f, 14.95f, 16.f, 16.45f, 16.9f })
	{
		if (!Passa(Colpo + Visita)) { continue; }
		if (S) { S->Suona(TEXT("toc"), FVector(-300.f, 0.f, PianoCamera - 200.f), 1.f, 0.02f); }
		if (AEliaCharacter* Lui = Elia()) { Lui->Scossa(0.5f); }
	}
	if (Passa(13.f + Visita)) { Di(TEXT("TOC."), 1.f); }
	if (Passa(14.5f + Visita)) { Di(TEXT("TOC. TOC."), 1.f); }
	if (Passa(16.f + Visita)) { Di(TEXT("TOC. TOC. TOC."), 1.5f); }
	if (Passa(18.f + Visita))
	{
		Di(TEXT("ELIA: No, non è finita. Bussa più in alto."), 3.5f);
		Adesso(TEXT("Segui i colpi, nella testata"), TEXT("I colpi vengono dalla parete della camera.|Nella parete c'è un'apertura con la luce calda dentro: accostati e tieni premuto E."));
		Varco(Polare(GradiLato * LatoVarco, 644.f, PianoCamera + 108.f), Polare(GradiLato * LatoVarco, 1.f, 0.f), TEXT("/Game/Mappe/c1_testata"));
	}
	if (TempoFinale > 18.f + Visita) { AggiornaRiparazioni(Delta); }
	// Il pistone non sale piu: chi cade dal foro resterebbe sotto per sempre, percio torna nella camera.
	AEliaCharacter* Caduto = Elia();
	if (Caduto && !InPassaggio() && !Caduto->InTrasporto() && Caduto->GetActorLocation().Z < PianoCamera)
	{
		const FVector A = Polare(60.f, 470.f, PianoCamera + 100.f);
		Riporta(A, FVector(0.f, 0.f, PianoCamera + 320.f), Polare(GradiLato * LatoVarco, 650.f, PianoCamera + 120.f), 1.8f, TEXT("soffio"));
	}
}

void ACilindroGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Pistone) { return; }

	if (Orologio.Corrente == Cilindro::Fase::Finito)
	{
		Finale(DeltaSeconds);
		AggiornaSuoni(DeltaSeconds);
		return;
	}

	if (Orologio.Avanza(DeltaSeconds)) { CambioFase(); }
	const float Altezza = Orologio.Pistone();
	Pistone->SetActorLocation(FVector(0.f, 0.f, Altezza - SpessorePistone / 2.f));

	AggiornaRiparazioni(DeltaSeconds);
	AggiornaEffetti(DeltaSeconds);
	AggiornaSuoni(DeltaSeconds);
	if (Riparati >= Cilindro::RiparazioniTotali && Orologio.Corrente == Cilindro::Fase::Calma)
	{
		Orologio.Ferma();
		InRiparazione = -1;
		if (AEliaCharacter* Fermo = Elia()) { Fermo->LavoraSu(nullptr); }
		Obiettivo.Empty();
		Suggerimento.Empty();
		InvitoAttivo = -1;
		AvanzamentoRiparazione = 0.f;
		return;
	}

	AEliaCharacter* Lui = Elia();
	if (!Lui) { return; }
	// Tra pistone e soffitto resta giusto lo spazio per accucciarsi: niente ripartenze, si passa a filo.
	const bool bBasso = Cilindro::Schiacciato(Lui->GetActorLocation().Size2D(), Altezza, 260.f, Lui->GetActorLocation().Z - 90.f);
	if (bBasso && !Lui->bIsCrouched)
	{
		Lui->Crouch();
		Lui->Scossa(0.7f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("schiacciato"), Lui->GetActorLocation(), 0.5f); }
		Di(TEXT("ELIA: Giù!"), 1.5f);
	}
	else if (!bBasso && Lui->bIsCrouched) { Lui->UnCrouch(); }
	if (bBasso) { Lui->Scossa(0.22f); }
}
