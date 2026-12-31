#include "SospensioneGameMode.h"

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
	constexpr float Raggio = 620.f, Filo = 62.f, Passo = 330.f, Base = 60.f, Giri = 7.f;
	constexpr float Preavviso = 1.5f, Ciclo_ = 5.4f;
	// La molla e girata cosi: dal lato del braccio, dove si arriva, il filo passa gia sopra la testa.
	constexpr float Fase = 200.f;
	// I segni gialli e le staffe dove si viene lanciati, in gradi lungo il filo: due giri piu su, l'ultima uno.
	const float SegniA[] = { 30.f, 990.f, 1760.f };
	const float StaffeA[] = { 750.f, 1710.f, 2120.f };
	const FVector VisoBruno(760.f, 2750.f, 1150.f); // guarda dal lato della seconda staffa: li non ci si puo nascondere
	const FVector CentroRuota(1500.f, 0.f, 300.f);
	const FLinearColor Sodio(1.f, 0.58f, 0.22f);
	const FLinearColor Fredda(0.55f, 0.70f, 1.f);
	const FLinearColor Calda(1.f, 0.76f, 0.46f);

	float Quota(float G) { return Base + Passo * G / 360.f; } // dove si appoggiano i piedi
	FVector Verso(float G) { return FRotator(0.f, G + Fase, 0.f).Vector(); }
}

void ASospensioneGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(8.f, 0.f, 0.f), FVector(-1180.f, 0.f, 100.f)));
}

void ASospensioneGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { SuonoStrada = S->Ciclo(TEXT("ciclo_motore"), 0.35f); S->Ciclo(TEXT("ciclo_pioggia"), 0.16f); S->Ciclo(TEXT("ciclo_aria"), 0.2f); }
	Adesso(TEXT("Sali sulla molla, sul segno giallo"), TEXT("A ogni buca la molla si schiaccia e scatta.|Passa sotto il filo, accanto all'ammortizzatore: le tre fasce gialle, a sinistra, sono il punto buono: saltaci sopra e aspetta la buca.|Sara lo dice un attimo prima."));
	Consiglia(TEXT("Resta sul segno giallo quando senti «buca»"), 12.f);
	Recita({ { 1.8f, TEXT("ELIA: L'ammortizzatore. Da qui si arriva al vetro.") }, { 0.8f, TEXT("SARA: Piano, che è tutta buche.") } });
}

void ASospensioneGameMode::Costruisci()
{
	Molla = Pezzo(TEXT("sosp_molla"), FVector::ZeroVector, Fase);
	Pezzo(TEXT("sosp_stelo"), FVector::ZeroVector);
	Pezzo(TEXT("sosp_piatto"), FVector::ZeroVector);
	auto Sotto = [this](AStaticMeshActor* A) { if (A) { A->SetMobility(EComponentMobility::Movable); Basso.Add(A); CasaBasso.Add(A->GetActorLocation()); } };
	Sotto(Pezzo(TEXT("sosp_corpo"), FVector::ZeroVector));
	Sotto(Pezzo(TEXT("sosp_braccio"), FVector::ZeroVector));
	Sotto(Solido(FVector(-960.f, 0.f, -20.f), FVector(960.f, 350.f, 40.f)));
	Sotto(Solido(FVector(0.f, 0.f, -50.f), FVector(1500.f, 1500.f, 60.f), 0.f, Tondo));
	Sotto(Solido(FVector(0.f, 0.f, 600.f), FVector(480.f, 480.f, 1320.f), 0.f, Tondo));
	Solido(FVector(0.f, 0.f, 1800.f), FVector(330.f, 330.f, 1400.f), 0.f, Tondo);
	for (const float Y : { -1.f, 1.f }) { Solido(FVector(-1000.f, 205.f * Y, 60.f), FVector(900.f, 30.f, 200.f)); }
	// Il filo: tante assi in fila, che seguono la molla.
	const int32 Quanti = FMath::RoundToInt32(Giri * 16.f);
	for (int32 k = 0; k < Quanti; ++k)
	{
		const float G = 22.5f * (k + 0.5f);
		AStaticMeshActor* A = Solido(Verso(G) * Raggio + FVector(0.f, 0.f, Quota(G) - 30.f), FVector(262.f, 156.f, 60.f), G + Fase + 90.f); // un poco piu largo del filo: ci si cammina senza scivolare
		if (A) { A->SetMobility(EComponentMobility::Movable); A->SetActorRotation(FRotator(4.84f, G + Fase + 90.f, 0.f)); }
		Gradini.Add(A);
	}
	for (int32 k = 0; k < 3; ++k)
	{
		Segni.Add(Pezzo(TEXT("sosp_riga"), FVector(0.f, 0.f, Quota(SegniA[k]) - Filo), SegniA[k] + Fase));
		LuciSegni.Add(Chiarore(Verso(SegniA[k]) * Raggio + FVector(0.f, 0.f, Quota(SegniA[k]) + 90.f), Calda, 0.f, 420.f));
		const FVector D = Verso(StaffeA[k]), P = D * 905.f + FVector(0.f, 0.f, Quota(StaffeA[k]));
		Pezzo(TEXT("sosp_staffa"), P, StaffeA[k] + Fase + 180.f);
		Solido(P - FVector(0.f, 0.f, 15.f), FVector(300.f, 320.f, 30.f), StaffeA[k] + Fase);
		Forma(Cubo, D * 1370.f + FVector(0.f, 0.f, P.Z - 70.f), FVector(680.f, 46.f, 60.f), FLinearColor(0.05f, 0.05f, 0.055f), StaffeA[k] + Fase);
		Chiarore(P + FVector(0.f, 0.f, 300.f), Calda, 26.f, 900.f);
	}
	// In cima la staffa continua fino alla lamiera, dove c'e il passaggio per il vetro.
	{
		const FVector D = Verso(StaffeA[2]);
		for (const float R : { 1205.f, 1505.f }) { const FVector P = D * R + FVector(0.f, 0.f, Quota(StaffeA[2])); Pezzo(TEXT("sosp_staffa"), P, StaffeA[2] + Fase + 180.f); Solido(P - FVector(0.f, 0.f, 15.f), FVector(302.f, 320.f, 30.f), StaffeA[2] + Fase); }
	}
	// Tre guasti, uno per staffa: stanno sul bordo esterno, di fronte alla molla.
	const FVector D0 = Verso(StaffeA[0]), D1 = Verso(StaffeA[1]), D2 = Verso(StaffeA[2]);
	const FVector P0 = D0 * 1030.f + FVector(0.f, 0.f, Quota(StaffeA[0])), P1 = D1 * 1030.f + FVector(0.f, 0.f, Quota(StaffeA[1]));
	const FVector Lato2(-D2.Y, D2.X, 0.f), P2 = D2 * 1000.f + Lato2 * 118.f + FVector(0.f, 0.f, Quota(StaffeA[2]) + 118.f);
	Pezzo(TEXT("sosp_biella"), P0, StaffeA[0] + Fase + 180.f);
	Punto(P0 - D0 * 66.f + FVector(0.f, 0.f, 115.f), -D0, 2.8f, TEXT("stringi la biella"), true);
	Pezzo(TEXT("distr_lembo"), P1, StaffeA[1] + Fase);
	Punto(P1 - D1 * 45.f + FVector(0.f, 0.f, 112.f), -D1, 3.f, TEXT("spingi la gomma al suo posto"), true);
	Pezzo(TEXT("sosp_duomo"), P2, StaffeA[2] + Fase - 90.f);
	Punto(P2 - Lato2 * 104.f, -Lato2, 3.4f, TEXT("stringi il dado dell'ammortizzatore"), true);
	Compito(0, TEXT("Sali sulla molla, sul segno giallo"), TEXT("A ogni buca la molla si schiaccia e scatta.|Le tre fasce gialle sul filo sono il punto buono: saltaci sopra e aspetta la buca.|Sulla staffa dove arrivi tieni premuto E davanti alla biella."));
	Compito(1, TEXT("Il prossimo segno giallo è più su, lungo la molla"), TEXT("La ruota solleva acqua: quando dicono «pozzanghera» arriva un'ondata.|Dietro l'ammortizzatore, dalla parte opposta alla ruota, non ti prende.|Poi corri al segno giallo e aspetta la buca. Sulla staffa tieni premuto E."));
	Compito(2, TEXT("L'ultimo segno giallo: in cima, al dado"), TEXT("Il segno è appena più giù di dove ti sei nascosto.|Aspetta la buca. In cima il dado è sul fianco della staffa: tieni premuto E."));

	// La ruota accanto, la strada sotto, il passaruota attorno.
	Ruota = Pezzo(TEXT("sosp_ruota"), CentroRuota);
	Disco = Pezzo(TEXT("sosp_disco"), CentroRuota);
	Scalda(Disco, 0.22f);
	for (int32 k = 0; k < 5; ++k) { Asfalti.Add(Pezzo(TEXT("sosp_asfalto"), FVector(300.f, 2400.f * (k - 2), -1700.f))); }
	for (int32 k = 0; k < 7; ++k) { for (int32 z = -1; z < 4; ++z) { Schiera(*FString::Printf(TEXT("sosp_passaruota_%d"), (k + z + 1) % 2), FTransform(FRotator(0.f, 105.f + 25.f * k + 90.f, 0.f), Verso(105.f + 25.f * k - Fase) * 1700.f + FVector(0.f, 0.f, 800.f * z))); } }
	for (int32 k = 0; k < 7; ++k) { Solido(Verso(105.f + 25.f * k - Fase) * 1725.f + FVector(0.f, 0.f, 1000.f), FVector(50.f, 820.f, 4200.f), 105.f + 25.f * k); }
	Forma(Cubo, FVector(-100.f, 0.f, 2760.f), FVector(3500.f, 3900.f, 60.f), FLinearColor(0.028f, 0.028f, 0.03f));

	for (int32 k = 0; k < 2; ++k) { Lampioni.Add(Faro(FVector(-300.f, 3000.f, -700.f), FVector(0.f, 0.f, 900.f), Sodio, 0.f, 44.f, 5200.f, 1.4f)); }
	Faro(FVector(-900.f, 2600.f, -500.f), FVector(-100.f, 200.f, 900.f), Fredda, 900.f, 40.f, 4600.f, 1.2f);
	for (const FVector& P : { FVector(-950.f, 520.f, 460.f), FVector(-980.f, -480.f, 1250.f), FVector(-700.f, 700.f, 2050.f), FVector(420.f, -900.f, 700.f), FVector(420.f, 900.f, 1650.f) }) { Chiarore(P, Fredda, 34.f, 1700.f); }
	Chiarore(CentroRuota + FVector(-420.f, 0.f, 0.f), FLinearColor(1.f, 0.36f, 0.12f), 9.f, 1300.f); // il disco ancora caldo
	Aria(EAria::Gocce, 1.f);
	Aria(EAria::Vapore, 0.5f);
	Nebbia(1.4f);
	TintaCielo(FLinearColor(0.014f, 0.020f, 0.036f));
}

bool ASospensioneGameMode::SullaMolla(const FVector& Qui, float& Giro) const
{
	if (FMath::Abs(Qui.Size2D() - Raggio) > 100.f) { return false; }
	const float A = FRotator::ClampAxis(FMath::RadiansToDegrees(FMath::Atan2(Qui.Y, Qui.X)) - Fase), Piedi = Qui.Z - 92.f;
	for (float G = A; G < 360.f * Giri; G += 360.f) { if (FMath::Abs(Piedi - Lega(Quota(G))) < 70.f) { Giro = G; return true; } }
	return false;
}

// Tutto quello che sta attaccato alla ruota sale e scende; la cima resta ferma con l'auto.
void ASospensioneGameMode::Molleggia(float Delta)
{
	if (TempoBuca >= 0.f)
	{
		TempoBuca += Delta;
		const float T = TempoBuca;
		Stretta = T < 0.10f ? 1.f - 1.2f * T : 1.f - 0.12f * FMath::Exp(-3.2f * (T - 0.10f)) * FMath::Cos(16.f * (T - 0.10f));
		if (T > 2.2f) { TempoBuca = -1.f; }
	}
	else { Stretta = 1.f - 0.004f * Corre * FMath::Sin(7.3f * Strada) - 0.003f * Corre * FMath::Sin(17.f * Strada); }
	if (FMath::Abs(Stretta - StrettaPrima) < 0.0004f) { return; }
	StrettaPrima = Stretta;
	const float Su = Cima * (1.f - Stretta);
	if (Molla) { Molla->SetActorLocation(FVector(0.f, 0.f, Su)); Molla->SetActorScale3D(FVector(1.f, 1.f, Stretta)); }
	for (int32 k = 0; k < Gradini.Num(); ++k)
	{
		const float G = 22.5f * (k + 0.5f);
		if (Gradini[k]) { Gradini[k]->SetActorLocation(Verso(G) * Raggio + FVector(0.f, 0.f, Lega(Quota(G)) - 30.f)); }
	}
	for (int32 k = 0; k < Segni.Num(); ++k) { if (Segni[k]) { Segni[k]->SetActorLocation(FVector(0.f, 0.f, Lega(Quota(SegniA[k]) - Filo))); } }
	for (int32 k = 0; k < Basso.Num(); ++k) { Basso[k]->SetActorLocation(CasaBasso[k] + FVector(0.f, 0.f, Su)); }
}

void ASospensioneGameMode::Buca()
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	float Giro = 0.f;
	const bool bMolla = SullaMolla(Qui, Giro);
	TempoBuca = 0.f;
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("colpo_pistone"), FVector(600.f, 0.f, -400.f), 1.f, 0.04f, 0.6f); S->Suona(TEXT("molla"), FVector(0.f, 0.f, Qui.Z), 0.9f, 0.05f, 0.55f); }
	Lui->Scossa(0.8f);
	for (int32 k = 0; k < 16; ++k) { Effetti->Sbuffo(FVector(FMath::FRandRange(700.f, 1300.f), FMath::FRandRange(-900.f, 900.f), -1500.f), FVector(-200.f, 0.f, 420.f), FMath::FRandRange(60.f, 130.f), 1.6f, 0.4f); }
	if (Lui->InTrasporto() || !Lui->GetCharacterMovement()->IsMovingOnGround()) { return; }
	const int32 k = FMath::Min(Riparati, 2);
	if (bMolla && FMath::Abs(Giro - SegniA[k]) < 12.f && (k < 2 || TempoSosta > 21.f))
	{
		// Il lancio: su, oltre il filo, fino alla staffa.
		const FVector A = Verso(StaffeA[k]) * 890.f + FVector(0.f, 0.f, Quota(StaffeA[k]) + 96.f);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), Qui, 0.9f, 0.05f, 0.9f); }
		Lui->Trasporta(A, (Qui + A) / 2.f + Verso(StaffeA[k]) * 160.f + FVector(0.f, 0.f, 620.f), 1.6f, Verso(StaffeA[k]) * 1500.f + FVector(0.f, 0.f, A.Z));
		return;
	}
	if (bMolla || Qui.Z < 180.f)
	{
		// Chi e altrove sulla molla fa un salto sul posto.
		Lui->Trasporta(Qui, Qui + FVector(0.f, 0.f, bMolla ? 420.f : 260.f), 0.85f, Qui + Lui->GetControlRotation().Vector() * 600.f);
		if (bMolla && ++Mancate == 2) { Consiglia(TEXT("Solo le fasce gialle ti lanciano fino alla staffa"), 6.f); }
	}
}

// La strada: la ruota gira, l'asfalto corre, i lampioni passano. Le voci dicono buca o pozzanghera un attimo prima.
void ASospensioneGameMode::AggiornaStrada(float Delta)
{
	const bool bFerma = TempoSosta >= 0.f && TempoSosta < 20.f;
	Corre = FMath::FInterpConstantTo(Corre, bFerma ? 0.f : 1.f, Delta, 0.32f);
	Strada += Corre * Delta;
	GiroRuota += 74.f * Corre * Delta;
	for (AStaticMeshActor* A : { Ruota.Get(), Disco.Get() }) { if (A) { A->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(GiroRuota))); A->SetActorLocation(CentroRuota + FVector(0.f, 0.f, Cima * (1.f - Stretta))); } }
	for (int32 k = 0; k < Asfalti.Num(); ++k) { if (Asfalti[k]) { Asfalti[k]->SetActorLocation(FVector(300.f, FMath::Fmod(2400.f * k + 12000.f - FMath::Fmod(2700.f * Strada, 12000.f), 12000.f) - 6000.f, -1700.f)); } }
	for (int32 k = 0; k < Lampioni.Num(); ++k)
	{
		if (!Lampioni[k]) { continue; }
		const float U = FMath::Frac(Strada / 2.9f + 0.5f * k);
		const FVector Da(-420.f, FMath::Lerp(3900.f, -3900.f, U), -640.f);
		Lampioni[k]->SetActorLocationAndRotation(Da, (FVector(0.f, 0.35f * Da.Y, 1300.f) - Da).Rotation());
		Lampioni[k]->SpotLightComponent->SetIntensity((Corre > 0.05f ? 1.f : 0.6f) * 2600.f * FMath::Square(FMath::Sin(UE_PI * U)));
	}
	if (SuonoStrada) { SuonoStrada->SetVolumeMultiplier(0.35f * Corre); }
	if (Corre > 0.3f && FMath::FRand() < 14.f * Corre * Delta) { Effetti->Sbuffo(FVector(FMath::FRandRange(1000.f, 1500.f), FMath::FRandRange(-1300.f, -500.f), -1500.f), FVector(-120.f, -900.f, 380.f), FMath::FRandRange(50.f, 120.f), 1.2f, 0.28f); }

	if (Corre < 0.9f || (TempoEvento < 0.f && StaRecitando())) { return; }
	const float Prima = TempoEvento;
	TempoEvento += Delta;
	const bool bAcqua = Evento % 3 == 1 && Riparati > 0;
	if (Prima < 0.f && TempoEvento >= 0.f)
	{
		const TCHAR* Buche[] = { TEXT("SARA: Buca."), TEXT("SARA: Un'altra buca."), TEXT("BRUNO: Tieniti, buca.") };
		const TCHAR* Acque[] = { TEXT("SARA: Pozzanghera."), TEXT("BRUNO: Qui c'è acqua.") };
		Di(bAcqua ? Acque[(Evento / 3) % 2] : Buche[Evento % 3], 0.9f);
	}
	if (Prima < Preavviso && TempoEvento >= Preavviso) { if (bAcqua) { TempoOnda = 0.f; } else { Buca(); } }
	if (TempoEvento > Ciclo_) { TempoEvento = -0.4f; ++Evento; }
}

// L'acqua sollevata dalla ruota attraversa la molla: dietro l'ammortizzatore non arriva.
void ASospensioneGameMode::AggiornaOnda(float Delta)
{
	if (TempoOnda < 0.f) { return; }
	const float Prima = TempoOnda;
	TempoOnda += Delta;
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	if (Prima <= 0.f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("tuffo"), FVector(900.f, 0.f, Qui.Z), 1.f, 0.05f, 0.7f); S->Suona(TEXT("soffio"), FVector(900.f, 0.f, Qui.Z), 0.8f, 0.05f, 0.7f); } }
	if (TempoOnda < 0.9f)
	{
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector P(FMath::Lerp(1050.f, -500.f, TempoOnda / 0.9f) + FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-800.f, 800.f), Qui.Z + FMath::FRandRange(-350.f, 420.f));
			if (P.X < 0.f && FMath::Abs(P.Y) < 330.f) { continue; } // l'ombra dell'ammortizzatore resta asciutta
			Effetti->Sbuffo(P, FVector(-1500.f, FMath::FRandRange(-160.f, 160.f), 160.f), FMath::FRandRange(50.f, 130.f), 0.7f, 0.5f);
			Effetti->Goccia(P);
		}
	}
	float Giro = 0.f;
	if (Prima < 0.42f && TempoOnda >= 0.42f && !Lui->InTrasporto() && SullaMolla(Qui, Giro) && !Riparo(Qui))
	{
		Lui->Batti();
		Lui->Scossa(0.5f);
		Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(-160.f, 0.f, 300.f), FVector(0.f, 0.f, Sicuro.Z + 100.f), 1.4f, TEXT("tuffo"));
		if (++Bagnato == 1) { Consiglia(TEXT("Quando dicono pozzanghera, mettiti dietro l'ammortizzatore"), 7.f); }
	}
	if (TempoOnda > 1.2f) { TempoOnda = -1.f; }
}

// Accostano. Bruno infila la torcia nel passaruota e cerca un sasso: la luce passa sulla molla, le dita la seguono.
void ASospensioneGameMode::AggiornaSosta(float Delta)
{
	if (TempoSosta < 0.f) { return; }
	const float Prima = TempoSosta;
	TempoSosta += Delta;
	const float T = TempoSosta;
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	if (Prima < 0.5f && T >= 0.5f)
	{
		Recita({ { 0.f, TEXT("SARA: Accosta un attimo. Lo senti?") }, { 0.6f, TEXT("BRUNO: Sarà un sasso nella molla. Guardo.") } });
		Adesso(TEXT("Nasconditi dietro l'ammortizzatore"), TEXT("Si fermano: Bruno guarderà con la torcia.|Sali lungo la molla, mezzo giro: dalla parte opposta l'ammortizzatore ti copre.|Resta fermo dietro il tubo scuro finché se ne va."));
	}
	if (Prima < 4.f && T >= 4.f)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->Accosto = 6.f; }
		Torcia = Faro(VisoBruno + FVector(-500.f, -300.f, 200.f), Fascio, FLinearColor(0.92f, 0.96f, 1.f), 0.f, 9.f, 5200.f, 3.f);
		Faro(FVector(200.f, 1700.f, 500.f), VisoBruno, Calda, 160.f, 44.f, 2600.f, 0.f);
	}
	if (!Bruno || !Torcia) { return; }
	const float Dentro = FMath::SmoothStep(4.f, 6.5f, T) * (1.f - FMath::SmoothStep(18.5f, 20.5f, T));
	Bruno->Viso = VisoBruno + FVector(0.f, 900.f * (1.f - Dentro), -500.f * (1.f - Dentro));
	Bruno->Verso = FRotator(4.f, -98.f, 0.f);
	Bruno->SetActorHiddenInGame(T > 21.f);
	// Il fascio va su e giu lungo la molla, e si ferma dove vede qualcosa.
	const FVector Cerca(420.f * FMath::Sin(0.8f * T), 260.f - 240.f * FMath::Cos(0.63f * T), 1650.f + 230.f * FMath::Sin(0.47f * T));
	const FVector Da = VisoBruno + FVector(-420.f, -420.f, 240.f);
	const FVector Testa = Qui + FVector(0.f, 0.f, 40.f);
	FHitResult Urto;
	const bool bCoperto = GetWorld()->LineTraceSingleByChannel(Urto, Da, Testa, ECC_Visibility, FCollisionQueryParams(NAME_None, false, Lui));
	const bool bVede = T > 6.5f && T < 17.5f && !bCoperto && !Lui->InTrasporto();
	Fascio = FMath::VInterpTo(Fascio, bVede || Presa >= 0.f ? Testa : Cerca, Delta, bVede ? 3.2f : 1.5f);
	Torcia->SetActorLocationAndRotation(Da, (Fascio - Da).Rotation());
	Torcia->SpotLightComponent->SetIntensity(2400.f * Dentro);
	Visto = FMath::Clamp(Visto + (bVede && FVector::Dist(Fascio, Testa) < 170.f ? Delta / 0.9f : -0.7f * Delta), 0.f, 1.f);
	Bruno->Osserva(Fascio, bVede);
	if (Visto >= 1.f && Presa < 0.f) { Presa = 0.f; Di(TEXT("BRUNO (davanti): Eccolo, il sasso."), 1.4f); }
	float Mano = 0.f;
	if (Presa >= 0.f)
	{
		Presa += Delta;
		Mano = FMath::SmoothStep(0.f, 1.7f, Presa) * (1.f - FMath::SmoothStep(2.2f, 3.2f, Presa));
		if (Presa > 1.7f && !bPreso)
		{
			bPreso = true;
			if (!bCoperto && !Lui->InTrasporto()) { Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(0.f, 0.f, 360.f), VisoBruno, 1.5f, TEXT("gancio")); }
		}
		if (Presa > 3.4f) { Presa = -1.f; Visto = 0.f; bPreso = false; }
	}
	Bruno->Allunga(FMath::Lerp(FVector(520.f, 1500.f, 700.f), Presa >= 0.f ? Testa : Fascio, FMath::Max(Mano, 0.25f * Dentro)), FVector(-0.25f, -0.95f, 0.1f), FMath::Max(0.05f, FMath::Max(Mano, 0.6f * Dentro)));
	Bruno->Stringi(Presa >= 0.f ? 0.5f * Mano : 0.25f, true);
	if (Prima < 18.f && T >= 18.f) { Recita({ { 0.f, TEXT("BRUNO (davanti): Niente. Se n'è andato da solo.") }, { 0.5f, TEXT("SARA: Come il rumore, eh?") } }); Adesso(TEXT("L'ultimo segno giallo: in cima, al dado"), TEXT("Ripartono.|Il segno giallo è appena più giù di dove ti sei nascosto. Aspetta la buca.")); }
	if (T > 20.f && Torcia) { Torcia->SpotLightComponent->SetIntensity(0.f); }
}

void ASospensioneGameMode::AggiornaElia()
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	for (int32 k = 0; k < LuciSegni.Num(); ++k)
	{
		const bool bSuo = k == FMath::Min(Riparati, 2) && (k < 2 || TempoSosta > 18.f) && !bUscita;
		if (LuciSegni[k]) { LuciSegni[k]->PointLightComponent->SetIntensity(bSuo ? 3.f + 2.f * FMath::Sin(4.f * GetWorld()->GetTimeSeconds()) : 0.f); }
	}
	if (Lui->InTrasporto()) { return; }
	if (Lui->GetCharacterMovement()->IsMovingOnGround())
	{
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector P = Verso(StaffeA[k]) * 890.f + FVector(0.f, 0.f, Quota(StaffeA[k]) + 96.f);
			if (FVector::Dist2D(Qui, P) < 190.f && FMath::Abs(Qui.Z - P.Z) < 70.f) { Sicuro = P; }
		}
	}
	if (Qui.Z < Sicuro.Z - 480.f || Qui.Z < -420.f) { Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(-200.f, 0.f, 420.f), FVector(0.f, 0.f, Sicuro.Z + 120.f), 1.6f, TEXT("soffio")); }
}

void ASospensioneGameMode::Riparato(int32 Quale)
{
	if (Quale == 0) { Recita({ { 0.6f, TEXT("ELIA: La biella tiene. Adesso più su.") } }); TempoEvento = -1.5f; Evento = 0; }
	else if (Quale == 1) { TempoSosta = 0.f; TempoEvento = -1.5f; Evento = 0; } // quando ripartono, la prima buca ha di nuovo la sua voce
	else
	{
		bUscita = true;
		const FVector D = Verso(StaffeA[2]);
		Recita({ { 0.8f, TEXT("SARA: Adesso non balla più.") }, { 0.6f, TEXT("BRUNO: Te l'ho detto. Un sasso.") }, { 0.8f, TEXT("ELIA: Su, verso il vetro. Lei guarda da lì.") } });
		Adesso(TEXT("Sopra la ruota, verso il parabrezza"), TEXT("La staffa in cima arriva fino alla lamiera.|In fondo c'è un'apertura illuminata: accostati al bordo e tieni premuto E."));
		Varco(D * 1668.f + FVector(0.f, 0.f, Quota(StaffeA[2]) + 107.f), D, TEXT("/Game/Mappe/f2_parabrezza"));
	}
}

void ASospensioneGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Gradini.Num() < 100 || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	Molleggia(DeltaSeconds);
	AggiornaStrada(DeltaSeconds);
	AggiornaOnda(DeltaSeconds);
	AggiornaSosta(DeltaSeconds);
	AggiornaElia();
}
