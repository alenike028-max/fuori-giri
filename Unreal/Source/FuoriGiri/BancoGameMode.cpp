#include "BancoGameMode.h"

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
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Scala = 45.f;
	constexpr float Metro = 4500.f;       // un metro dell'Elia di allora, nel gioco
	constexpr float Lungo = 9600.f;
	constexpr float Dietro = -2480.f, Davanti = 1840.f;
	constexpr float Piedi = -4185.f;      // il pavimento dell'officina: il banco gli arriva alla vita
	constexpr float Manico = 1130.f;      // dal pugno alla testa del martello
	constexpr float Battente = 305.f;     // quanto la testa sporge sotto il manico
	constexpr float AltoCatalogo = 430.f;
	const FVector PernoTesta(0.09f, 0.f, 1.45f);
	const FVector PernoSpalla(0.085f, 0.297f, 1.258f);
	const FVector Dita(0.365f, -0.027f, -0.218f); // dalla spalla alla punta delle dita, com'e nel modello
	const FVector Custodia(3700.f, -1700.f, 0.f);
	const FVector Catalogo(5700.f, -250.f, 0.f);
	const FVector DoveFilo(7260.f, -1600.f, 0.f);
	const FVector Telefono(8700.f, -300.f, 0.f);
	const FVector Uscita(9135.f, 330.f, 107.f);
	const FLinearColor Calda(1.f, 0.78f, 0.50f);
	const FLinearColor Fredda(0.45f, 0.62f, 1.f);
	const FQuat Gira(FRotator(0.f, -90.f, 0.f)); // guarda il banco, verso -Y
}

void ABancoGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, -6.f, 0.f), FVector(200.f, 60.f, 100.f)));
}

bool ABancoGameMode::Attivo(int32 Quale) const
{
	const AEliaCharacter* Lui = Elia();
	if (!Lui) { return false; }
	const float X = Lui->GetActorLocation().X;
	return Quale == Chiave ? X > 900.f : Quale == Filo ? TempoChiave > 15.f : X > 7300.f && Penombra >= 0.f;
}

void ABancoGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_fondo"), 0.25f); }
	Adesso(TEXT("Cammina sul tuo banco"), TEXT("È il banco dell'officina, tre anni fa. Quello che ci lavora sei tu.|Vai avanti tra gli attrezzi. Quando lui si ferma e si gira, mettiti dietro a qualcosa, o resta immobile."));
	Recita({ { 2.2f, TEXT("ELIA: Il mio banco. Tre anni fa.") }, { 1.2f, TEXT("ELIA (davanti): Ancora una. Poi vado a casa.") } });
}

AStaticMeshActor* ABancoGameMode::Vero(const TCHAR* Nome, const FVector& Dove, float Yaw)
{
	AStaticMeshActor* P = Pezzo(Nome, Dove, Yaw);
	if (P) { P->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll")); P->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
	return P;
}

void ABancoGameMode::Costruisci()
{
	for (int32 k = 0; k < 12; ++k)
	{
		const float X = 400.f + 800.f * k;
		for (const float Y : { -1475.f, 775.f }) { Schiera(*FString::Printf(TEXT("banco_piano_%d"), (k + (Y > 0.f)) % 2), FTransform(FRotator(0.f, (k + (Y > 0.f)) % 3 ? 0.f : 180.f, 0.f), FVector(X, Y, 0.f))); }
		Schiera(TEXT("banco_bordo"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 760.f, 0.f)));
		Schiera(TEXT("banco_parete"), FTransform(FVector(X, -2580.f, 0.f)));
	}
	Solido(FVector(Lungo / 2.f, -330.f, -50.f), FVector(Lungo + 400.f, 4700.f, 100.f));
	for (const float Y : { Dietro, Davanti }) { Solido(FVector(Lungo / 2.f, Y, 900.f), FVector(Lungo + 400.f, 60.f, 2400.f)); }
	for (const float X : { -20.f, Lungo + 20.f }) { Solido(FVector(X, -330.f, 900.f), FVector(60.f, 4700.f, 2400.f)); }

	// Si arriva dal guardrail: qui e un giocattolo, posato sul banco.
	for (const float Y : { -330.f, 330.f }) { Pezzo(TEXT("notte_guardrail"), FVector(40.f, Y, 0.f), 90.f); }
	Pezzo(TEXT("banco_scheda"), FVector(760.f, 900.f, 2.f), 74.f);
	Pezzo(TEXT("banco_orologio"), FVector(900.f, -1280.f, 0.f), 28.f);
	Lancetta = Pezzo(TEXT("banco_lancetta"), FVector(900.f, -1280.f, 56.f), 28.f);

	// Attrezzi grandi come case: strada e riparo.
	Vero(TEXT("banco_batteria"), FVector(1180.f, 1180.f, 0.f), 62.f);
	Vero(TEXT("banco_bussole"), FVector(1800.f, -560.f, 0.f), 58.f);
	Vero(TEXT("banco_foto"), FVector(1950.f, -2060.f, 0.f));
	Pezzo(TEXT("banco_matita"), FVector(1560.f, 1060.f, 34.f), 70.f);
	Vero(TEXT("banco_tazza"), FVector(2450.f, 760.f, 0.f), 40.f);
	Vero(TEXT("banco_straccio"), FVector(2830.f, -480.f, 0.f), 14.f);
	Vero(TEXT("banco_oliatore"), FVector(3250.f, 1230.f, 0.f), 205.f);
	Vero(TEXT("banco_nastro"), FVector(4230.f, 380.f, 0.f));
	Vero(TEXT("banco_morsa"), FVector(4750.f, 1310.f, 0.f), 90.f);
	Vero(TEXT("banco_scatola"), FVector(4950.f, -1560.f, 0.f), 12.f);
	Vero(TEXT("banco_fiammiferi"), FVector(5010.f, -160.f, 0.f), 96.f);
	Vero(TEXT("banco_batteria"), FVector(5120.f, -640.f, 0.f), 88.f);
	Vero(TEXT("banco_radiolina"), FVector(6420.f, -2130.f, 0.f));
	Vero(TEXT("banco_pennarello"), FVector(6650.f, 760.f, 62.f), 64.f);
	Vero(TEXT("banco_nastro"), FVector(7050.f, -420.f, 0.f), 130.f);
	Vero(TEXT("banco_tazza"), FVector(7750.f, 1050.f, 0.f), 200.f);
	Vero(TEXT("banco_scatola"), FVector(8000.f, -1250.f, 0.f), -24.f);
	Vero(TEXT("banco_batteria"), FVector(7900.f, 200.f, 0.f), 20.f);
	Vero(TEXT("banco_morsa"), FVector(9120.f, -1760.f, 0.f), 30.f);

	// Attorno al banco c'e l'officina intera, con la macchina sul ponte: il banco vero resta appena sotto questo.
	Fondale(FVector(-10950.f, 19900.f, -4325.f), 180.f, 95.f);
	Nebbia(0.05f);

	Pezzo(TEXT("banco_custodia"), Custodia);
	Solido(Custodia + FVector(0.f, 0.f, 75.f), FVector(1500.f, 540.f, 150.f));
	Coperchio = Pezzo(TEXT("banco_coperchio"), Custodia + FVector(0.f, -270.f, 150.f));
	if (Coperchio) { Coperchio->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(104.f))); }
	Punto(Custodia + FVector(-560.f, 325.f, 122.f), FVector::RightVector, 2.6f, TEXT("spingi la chiave verso di lui"), true);
	Pezzo(TEXT("banco_catalogo"), Catalogo);
	Solido(Catalogo + FVector(0.f, 0.f, AltoCatalogo / 2.f), FVector(850.f, 2140.f, AltoCatalogo));
	PezzoFilo = Pezzo(TEXT("banco_filo"), DoveFilo);
	Pezzo(TEXT("banco_lampada"), DoveFilo + FVector(-80.f, -60.f, 1250.f));
	Punto(DoveFilo + FVector(0.f, 64.f, 70.f), FVector::RightVector, 3.f, TEXT("strappa il filo"), true);

	// Il telefono: la tastiera si sale a gradini.
	Pezzo(TEXT("banco_telefono"), Telefono, 90.f);
	PezzoCornetta = Pezzo(TEXT("banco_cornetta"), Telefono + FVector(270.f, 0.f, 400.f), 90.f);
	const float Gradini[] = { 128.f, 165.f, 208.f, 255.f };
	for (int32 k = 0; k < 4; ++k) { Solido(Telefono + FVector(-390.f + 140.f * k, 0.f, Gradini[k] / 2.f), FVector(140.f, 880.f, Gradini[k])); }
	Solido(Telefono + FVector(310.f, 0.f, 230.f), FVector(300.f, 880.f, 460.f));
	Punto(Telefono + FVector(128.f, 0.f, 392.f), -FVector::ForwardVector, 2.4f, TEXT("solleva la cornetta"), true);
	for (const TObjectPtr<APointLight>& G : Guasti) { if (G) { G->PointLightComponent->SetLightColor(Calda); } } // sono ricordi, non guasti: niente rosso
	Compito(Chiave, TEXT("Fagli vedere la dinamometrica"), TEXT("È nella custodia aperta, in fondo a sinistra, contro la parete.|Passa dietro le bussole e lo straccio: lui vede solo chi si muove allo scoperto. Poi tieni premuto E per spingerla."));
	Compito(Filo, TEXT("Spegni la lampada: strappa il filo"), TEXT("Con la luce spenta non potrà cercarti.|Oltre il catalogo, contro la parete, il filo della lampada è scoperto. Il catalogo si aggira, o si scavalca salendo sulla scatola dei fiammiferi. Al filo tieni premuto E."));
	Compito(Cornetta, TEXT("Rispondi tu"), TEXT("Il telefono squilla in fondo al banco.|Sali sui tasti come su una scala e tieni premuto E davanti alla cornetta."));

	// Le cose piccole: a ogni colpo saltano, e nei ricordi si alzano da sole.
	FRandomStream Sorte(17);
	const TCHAR* Piccole[] = { TEXT("banco_rondella"), TEXT("banco_vitina"), TEXT("banco_dadino"), TEXT("banco_mollina") };
	const float Alte[] = { 0.f, 28.f, 13.f, 23.f };
	for (int32 k = 0; k < 84; ++k)
	{
		const int32 Q = Sorte.RandRange(0, 3);
		const FVector Dove(Sorte.FRandRange(420.f, Lungo - 300.f), FMath::Lerp(-2200.f, 1650.f, Sorte.FRand()), Alte[Q]);
		if (FMath::Abs(Dove.X - Custodia.X) < 820.f && FMath::Abs(Dove.Y - Custodia.Y) < 420.f) { continue; }
		if (FMath::Abs(Dove.X - Catalogo.X) < 480.f && FMath::Abs(Dove.Y - Catalogo.Y) < 1120.f) { continue; }
		if (FMath::Abs(Dove.X - Telefono.X) < 520.f && FMath::Abs(Dove.Y - Telefono.Y) < 520.f) { continue; }
		if (FVector::Dist2D(Dove, Uscita) < 780.f) { continue; } // davanti all'uscita non passa niente
		AStaticMeshActor* A = Pezzo(Piccole[Q], Dove, Sorte.FRandRange(0.f, 360.f));
		if (!A) { continue; }
		A->SetActorScale3D(FVector(Sorte.FRandRange(0.8f, 1.6f)));
		FBallo B;
		B.Casa = B.Dove = Dove; B.Via = FVector::ZeroVector; B.Posa = B.Giro = A->GetActorRotation(); B.Gira = FRotator::ZeroRotator; B.Alto = Sorte.FRandRange(70.f, 420.f);
		Balli.Add(B);
		Cose.Add(A);
	}

	// Lui. Il corpo e in quattro pezzi mossi dal codice; il martello sta sul banco finche non lo prende.
	Corpo = Pezzo(TEXT("banco_elia_corpo"), FVector::ZeroVector, -90.f);
	Testa = Pezzo(TEXT("banco_elia_testa"), FVector::ZeroVector, -90.f);
	Destro = Pezzo(TEXT("banco_elia_destro"), FVector::ZeroVector, -90.f);
	Sinistro = Pezzo(TEXT("banco_elia_sinistro"), FVector::ZeroVector, -90.f);
	for (AStaticMeshActor* A : { Corpo.Get(), Testa.Get(), Destro.Get(), Sinistro.Get() }) { if (A) { A->SetActorScale3D(FVector(Scala)); } }
	Martello = Pezzo(TEXT("banco_martello"), FVector(3100.f, 1500.f, 70.f));
	Avviso = Chiarore(FVector(3300.f, 0.f, 120.f), FLinearColor(1.f, 0.35f, 0.15f), 0.f, 520.f);

	auto Lampada = [this](const FVector& Da, const FVector& A, const FLinearColor& Colore, float Forza, float Apre, float Raggio, float Nebbia) { Lampade.Add(Faro(Da, A, Colore, Forza, Apre, Raggio, Nebbia)); LampadeBase.Add(Forza); };
	Lampada(DoveFilo + FVector(-80.f, 0.f, 1240.f), FVector(6900.f, -650.f, 0.f), Calda, 3200.f, 64.f, 3800.f, 1.f);
	Lampada(FVector(1100.f, -1500.f, 1900.f), FVector(1700.f, -250.f, 0.f), Calda, 4200.f, 44.f, 4300.f, 1.f);
	Lampada(FVector(3600.f, -900.f, 2000.f), FVector(3500.f, -700.f, 0.f), Calda, 4600.f, 52.f, 4300.f, 1.f);
	Lampada(FVector(5400.f, 500.f, 2100.f), FVector(5300.f, -100.f, 0.f), Calda, 3600.f, 44.f, 4300.f, 1.f);
	Lampada(FVector(8500.f, 300.f, 1900.f), FVector(8750.f, -200.f, 0.f), Calda, 3400.f, 46.f, 3900.f, 1.f);
	Chiarore(FVector(1950.f, -1720.f, 560.f), Calda, 34.f, 1000.f);            // la fotografia
	Lampada(FVector(500.f, 1000.f, 1700.f), FVector(620.f, 60.f, 0.f), Calda, 3400.f, 50.f, 3600.f, 1.f); // dove si arriva
	Chiarore(FVector(700.f, 100.f, 520.f), Calda, 46.f, 1700.f);
	// La parete degli attrezzi e l'officina dietro: penombra, mai nero.
	for (const float X : { 1500.f, 4400.f, 7300.f }) { Chiarore(FVector(X, -2150.f, 1250.f), Calda, 90.f, 2300.f); }
	for (const float X : { 0.f, 9000.f }) { Chiarore(FVector(X, 11000.f, 3600.f), Fredda, 5200.f, 16000.f); }
	Chiarore(FVector(3000.f, 300.f, 700.f), Calda, 40.f, 1700.f);
	Chiarore(FVector(7600.f, -300.f, 700.f), Calda, 34.f, 1700.f);
	Chiarore(Custodia + FVector(-420.f, 560.f, 260.f), Calda, 16.f, 620.f);
	Chiarore(Catalogo + FVector(0.f, 0.f, AltoCatalogo + 330.f), Calda, 26.f, 1100.f);
	Chiarore(FVector(6420.f, -1780.f, 320.f), FLinearColor(1.f, 0.62f, 0.30f), 14.f, 760.f); // la radiolina accesa
	// Due lame fredde di taglio: fanno leggere venature, graffi e polvere.
	Faro(FVector(-300.f, 1700.f, 900.f), FVector(2600.f, -600.f, 0.f), Fredda, 4200.f, 50.f, 5200.f, 0.f);
	Faro(FVector(9900.f, 1700.f, 1000.f), FVector(7000.f, -400.f, 0.f), Fredda, 4200.f, 50.f, 5200.f, 0.f);
}

FVector ABancoGameMode::DalCorpo(const FVector& Metri) const
{
	// Si piega dal bacino, e intanto flette le gambe: sotto il bordo del banco non si vede.
	const FVector Base(Lungo_, 2560.f - 420.f * Chino, Piedi - 980.f * Chino);
	const FVector Bacino = Base + FVector(0.f, 0.f, 0.95f * Metro);
	return Bacino + FQuat(FVector::ForwardVector, FMath::DegreesToRadians(27.f * Chino)).RotateVector(Base + Gira.RotateVector(Metri * Metro) - Bacino);
}

void ABancoGameMode::Braccio(AStaticMeshActor* Quale, float Lato, const FVector& Punta)
{
	if (!Quale) { return; }
	const FVector Spalla = DalCorpo(FVector(PernoSpalla.X, Lato * PernoSpalla.Y, PernoSpalla.Z));
	const FVector Com = Gira.RotateVector(FVector(Dita.X, Lato * Dita.Y, Dita.Z)), Va = Punta - Spalla;
	Quale->SetActorLocationAndRotation(Spalla, FQuat::FindBetweenVectors(Com, Va) * Gira);
	Quale->SetActorScale3D(FVector(Scala * FMath::Clamp(Va.Size() / (Com.Size() * Metro), 0.86f, 1.20f)));
}

bool ABancoGameMode::Nascosto() const
{
	const AEliaCharacter* Lui = Elia();
	FHitResult Urto;
	FCollisionQueryParams Io(NAME_None, false, Lui);
	const FVector Occhi = Lui->Occhi();
	return GetWorld()->LineTraceSingleByChannel(Urto, DalCorpo(PernoTesta + FVector(0.12f, 0.f, 0.10f)), Occhi, ECC_Visibility, Io) && FVector::Dist(Urto.ImpactPoint, Occhi) > 60.f;
}

FVector ABancoGameMode::Vicino(const FVector& Dove) const
{
	for (const FVector2D& V : { FVector2D(-620.f, -520.f), FVector2D(-750.f, 0.f), FVector2D(0.f, -760.f), FVector2D(640.f, -520.f), FVector2D(-420.f, -1000.f), FVector2D(700.f, 200.f) })
	{
		const FVector A(FMath::Clamp(Dove.X + V.X, 250.f, Lungo - 400.f), FMath::Clamp(Dove.Y + V.Y, -2150.f, 1500.f), 102.f);
		if (!GetWorld()->OverlapBlockingTestByChannel(A + FVector(0.f, 0.f, 8.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(45.f, 90.f))) { return A; }
	}
	return FVector(FMath::Clamp(Dove.X - 600.f, 250.f, Lungo - 400.f), -1000.f, 260.f);
}

void ABancoGameMode::Colpisce(const FVector& Dove, float Forza)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	if (S)
	{
		S->Suona(TEXT("atterra"), Dove, 1.f, 0.03f, 0.42f);
		S->Suona(TEXT("schiacciato"), Dove, 1.f, 0.04f, 0.55f);
		S->Suona(TEXT("colpo_pistone"), Dove, 0.8f, 0.04f, 0.6f);
	}
	Trema = Forza;
	Ritmo = 0.22f; // il mondo resta appeso un istante
	for (int32 k = 0; k < 30; ++k)
	{
		const float A = 0.2094f * k, R = 150.f + 60.f * (k % 3);
		const FVector Fuori(FMath::Cos(A), FMath::Sin(A), 0.f);
		Effetti->Sbuffo(Dove + Fuori * R + FVector(0.f, 0.f, 14.f), Fuori * (420.f + 90.f * (k % 4)) * Forza + FVector(0.f, 0.f, 70.f), 85.f, 1.5f, 0.34f);
	}
	Effetti->Scintille(Dove + FVector(0.f, 0.f, 20.f), FVector::UpVector, 70);
	for (FBallo& B : Balli)
	{
		const FVector Via = B.Dove - Dove;
		const float A = Forza * FMath::Exp(-Via.Size2D() / 1700.f);
		if (A < 0.05f) { continue; }
		B.Via += Via.GetSafeNormal2D() * 260.f * A + FVector(0.f, 0.f, FMath::FRandRange(620.f, 1050.f) * A);
		B.Gira = FRotator(FMath::FRandRange(-620.f, 620.f), FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-620.f, 620.f)) * A;
		B.bFermo = false;
	}
	const FVector Qui = Lui->GetActorLocation(), Via = Qui - Dove;
	const float Lontano = Via.Size2D(), A = Forza * FMath::Exp(-Lontano / 1500.f);
	Lui->Scossa(FMath::Min(1.f, 0.3f + A));
	Lui->Lampo(0.35f * A);
	if (Lui->InTrasporto() || InPassaggio()) { return; }
	if (Lontano < 250.f && Qui.Z < 330.f)
	{
		// Proprio li: la spinta d'aria lo fa volare via, girando su tutto il banco.
		const FVector Al = Vicino(Dove);
		Riporta(Al, (Qui + Al) / 2.f + FVector(0.f, 0.f, 1050.f), Dove, 2.4f, TEXT("gancio"));
		++Presi;
		if (Presi == 1) { Consiglia(TEXT("Vede solo chi si muove allo scoperto: riparati, o resta fermo"), 8.f); }
	}
	else if (A > 0.12f && Lui->GetCharacterMovement()->IsMovingOnGround())
	{
		Lui->LaunchCharacter(Via.GetSafeNormal2D() * (180.f + 520.f * A) + FVector(0.f, 0.f, 380.f + 640.f * A), true, true); // rimbalza anche lui
	}
}

void ABancoGameMode::AggiornaBalli(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	const bool bSu = Galleggia > 0.f;
	if (bSu) { Galleggia -= Delta; if (Galleggia <= 0.f && S) { S->Suona(TEXT("soffio"), Elia()->Occhi(), 0.6f, 0.f, 0.6f); } }
	int32 Rumori = 0;
	for (int32 k = 0; k < Balli.Num(); ++k)
	{
		FBallo& B = Balli[k];
		if (B.bFermo && !bSu) { continue; }
		B.bFermo = false;
		if (bSu)
		{
			// Il ricordo non pesa: le cose si staccano dal banco e girano piano, a mezz'aria.
			B.Via = FVector(12.f * FMath::Sin(0.6f * Ora + k), 12.f * FMath::Cos(0.5f * Ora + 2.f * k), (B.Casa.Z + B.Alto + 14.f * FMath::Sin(0.9f * Ora + 1.3f * k) - B.Dove.Z) * 0.9f);
			B.Gira = FRotator(22.f * FMath::Sin(k * 1.7f), 16.f, 24.f * FMath::Cos(k * 2.3f));
		}
		else { B.Via.Z -= 1150.f * Delta; }
		B.Dove += B.Via * Delta;
		B.Giro += B.Gira * Delta;
		if (B.Dove.Z <= B.Casa.Z && B.Via.Z < 0.f && !bSu)
		{
			B.Dove.Z = B.Casa.Z;
			if (B.Via.Z < -150.f)
			{
				if (S && ++Rumori < 3) { S->Suona(k % 3 ? TEXT("tic") : TEXT("chiave_2"), B.Dove, 0.35f, 0.25f, k % 3 ? 0.7f : 1.5f); }
				B.Via = FVector(B.Via.X * 0.55f, B.Via.Y * 0.55f, -0.40f * B.Via.Z);
				B.Gira *= 0.5f;
			}
			else { B.bFermo = true; B.Via = FVector::ZeroVector; B.Giro = FRotator(B.Posa.Pitch, B.Giro.Yaw, B.Posa.Roll); }
		}
		if (Cose[k]) { Cose[k]->SetActorLocationAndRotation(B.Dove, B.Giro); }
	}
}

void ABancoGameMode::Comincia(EFa Nuovo) { Fa = Nuovo; TempoFa = 0.f; }

// Non corre addosso: sente, si gira, si china, guarda. Solo se vede muoversi qualcosa prende il martello.
void ABancoGameMode::AggiornaGigante(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const float Ora = GetWorld()->GetTimeSeconds(), Prima = TempoFa;
	TempoFa += Delta;
	const float T = TempoFa;
	auto Adesso_ = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	const bool bBuio = Penombra >= 0.f && Penombra < 14.f;
	const bool bLibero = TempoFine < 0.f && !InPassaggio() && !Lui->InTrasporto();
	const float Mosso = Lui->StaRiparando() ? 40.f : Lui->GetVelocity().Size2D();
	FVector Voluta(Lungo_ - 430.f + 70.f * FMath::Sin(2.1f * Ora), 1330.f, 330.f + 55.f * FMath::Abs(FMath::Sin(4.2f * Ora))), Seconda(Lungo_ + 420.f, 1350.f, 300.f + 30.f * FMath::Sin(0.8f * Ora));
	FVector Mira(Lungo_ - 60.f, 1250.f, 0.f);
	float Fretta = 3.f, AlzatoVoluto = 70.f, Rosso = 0.f;
	ChinoVoluto = 0.f;

	switch (Fa)
	{
	case EFa::Lavora:
		LungoVoluto = FMath::Clamp(Qui.X + 500.f, 1500.f, 8200.f);
		if (FMath::Abs(LungoVoluto - Lungo_) < 1100.f) { LungoVoluto = Lungo_; } // si sposta solo se l'altro e andato lontano
		if (T > Attesa && bLibero && !bBuio && !StaRecitando()) { Comincia(EFa::Nota); }
		break;
	case EFa::Nota:
		Voluta.Z = 380.f; Seconda.Z = 330.f; Mira = Qui;
		if (Adesso_(0.1f) && S) { S->Suona(TEXT("respiro"), DalCorpo(PernoTesta), 0.8f, 0.05f, 0.6f); }
		if (Adesso_(0.5f)) { Di(Sguardi == 0 ? TEXT("ELIA (davanti): Cos'era?") : Sguardi % 3 == 1 ? TEXT("ELIA (davanti): Ancora quella falena.") : TEXT("ELIA (davanti): Dove sei finita."), 1.6f); ++Sguardi; }
		if (T > 1.7f) { Visto = 0.f; Comincia(EFa::Guarda); }
		break;
	case EFa::Guarda:
	{
		// Il viso scende sul banco come una nave: il respiro smuove la polvere, gli occhi cercano.
		// Prima si china a meta e guarda in giro; solo dopo scende davvero, un occhio per volta.
		LungoVoluto = FMath::Clamp(Qui.X + 200.f * FMath::Sin(0.55f * T) + 0.031f * Scala * Curioso.Occhio, 900.f, 8900.f);
		ChinoVoluto = T < 1.7f ? 0.5f : 1.f + 0.12f * Curioso.Vicino;
		Voluta = FVector(Lungo_ - 900.f, 1420.f, 160.f); Seconda = FVector(Lungo_ + 900.f, 1420.f, 160.f); Fretta = 4.f;
		// Lo sguardo si ferma e poi salta, come quello di chi cerca qualcosa sul tavolo.
		const float Fermo = FMath::FloorToFloat(T / 0.95f), Largo = 1.f - 0.7f * Curioso.Vicino;
		Mira = FVector(Qui.X + 420.f * Largo * FMath::Sin(2.4f * Fermo), Qui.Y + 200.f * Largo * FMath::Cos(3.1f * Fermo), 0.f);
		const FVector Bocca = DalCorpo(PernoTesta + FVector(0.13f, 0.f, 0.02f));
		if (FMath::FRand() < 7.f * Delta) { Effetti->Sbuffo(FVector(Bocca.X + FMath::FRandRange(-300.f, 300.f), Bocca.Y - 500.f, 25.f), FVector(FMath::FRandRange(-60.f, 60.f), -230.f, 30.f), 70.f, 1.7f, 0.16f); }
		Lui->MettiAFuoco(FVector::Dist(Lui->Occhi(), Bocca), 6.f);
		const bool bVede = bLibero && !Nascosto();
		if (T > 2.4f && bVede && Mosso > 130.f) { Visto += Delta; } else { Visto = FMath::Max(0.f, Visto - 0.5f * Delta); }
		if (Visto > 0.45f) { Bersaglio = FVector(Qui.X, FMath::Max(Qui.Y, -760.f), 0.f); if (S) { S->Suona(TEXT("scatto"), Qui, 0.8f, 0.f, 0.35f); } Lui->Scossa(0.3f); Comincia(EFa::Alza); }
		else if (T > 8.2f) { if (Presi + Colpi < 9) { Di(TEXT("ELIA (davanti): Mah."), 1.f); } Comincia(EFa::Torna); }
		break;
	}
	case EFa::Alza:
		ChinoVoluto = 0.42f;
		LungoVoluto = FMath::Clamp(Bersaglio.X + 520.f, 900.f, 8900.f);
		if (T < 1.25f && bLibero) { Bersaglio = FMath::VInterpTo(Bersaglio, FVector(Qui.X, FMath::Max(Qui.Y, -760.f), 0.f), Delta, 5.f); }
		Mira = Bersaglio; Fretta = 7.f; Rosso = FMath::Clamp(T / 1.5f, 0.f, 1.f);
		if (Adesso_(1.3f)) { Ritmo = 0.4f; if (S) { S->Suona(TEXT("soffio"), Bersaglio + FVector(0.f, 0.f, 500.f), 1.f, 0.05f, 0.5f); } }
		if (T > 1.62f) { Comincia(EFa::Colpo); }
		break;
	case EFa::Colpo:
		ChinoVoluto = 0.55f; Mira = Bersaglio; Rosso = 1.f; Fretta = 30.f; AlzatoVoluto = -2.f;
		if (T > 0.15f) { Alzato = -2.f; ++Colpi; Colpisce(Bersaglio, 1.f); Comincia(EFa::Resta); }
		break;
	case EFa::Resta:
		ChinoVoluto = 0.6f; Mira = Bersaglio; Fretta = 12.f; AlzatoVoluto = T < 0.9f ? -2.f : 24.f;
		if (Adesso_(1.1f)) { Di(Colpi % 3 == 1 ? TEXT("ELIA (davanti): Presa. No.") : Colpi % 3 == 2 ? TEXT("ELIA (davanti): Dove sei finita.") : TEXT("ELIA (davanti): Una falena."), 1.4f); }
		if (T > 2.1f) { Comincia(EFa::Torna); }
		break;
	case EFa::Torna:
		if (T > 1.8f) { Attesa = FMath::FRandRange(8.f, 12.f); Comincia(EFa::Lavora); }
		break;
	case EFa::Scena: break;
	}
	if (Fa == EFa::Scena && TempoChiave >= 0.f)
	{
		// La custodia aperta sotto il naso, e la mano che la richiude.
		const float C = TempoChiave;
		LungoVoluto = Custodia.X + 350.f;
		ChinoVoluto = C < 9.6f ? 0.9f : 0.2f;
		Mira = Custodia; Fretta = 6.f;
		Voluta = C < 8.7f ? FVector(Custodia.X - 200.f, Custodia.Y + 700.f + 60.f * FMath::Sin(1.3f * C), 640.f) : C < 9.6f ? Custodia + FVector(-100.f, 60.f, 175.f) : FVector(Lungo_ - 430.f, 1330.f, 420.f);
		if (C > 8.7f) { Fretta = 22.f; }
	}

	// Un corpo cosi grande parte piano e si ferma piano.
	Curioso.Avanza(Fa == EFa::Guarda && T > 1.4f, Delta);
	Lungo_ = Movenze::Molla(Lungo_, LungoVoluto, ViaLungo, Fa == EFa::Lavora ? 1.2f : 0.6f, Delta);
	Chino = Movenze::Molla(Chino, ChinoVoluto, ViaChino, Fa == EFa::Guarda ? 0.65f : 0.5f, Delta);

	// Il martello: dal banco alla mano, su, e poi giu di colpo.
	const bool bArmato = Fa == EFa::Alza || Fa == EFa::Colpo || Fa == EFa::Resta || (Fa == EFa::Torna && T < 0.9f);
	Presa = FMath::FInterpConstantTo(Presa, bArmato ? 1.f : 0.f, Delta, bArmato ? 2.6f : 1.6f);
	Alzato = FMath::FInterpTo(Alzato, AlzatoVoluto, Delta, Fa == EFa::Colpo ? 34.f : 5.f);
	const FVector Spalla = DalCorpo(FVector(PernoSpalla.X, PernoSpalla.Y, PernoSpalla.Z));
	const FVector Verso = (Bersaglio - Spalla).GetSafeNormal2D();
	if (bArmato)
	{
		const float Su = FMath::Sin(FMath::DegreesToRadians(FMath::Max(0.f, Alzato)));
		Voluta = Bersaglio - Verso * (Manico + 220.f * Su) + FVector(0.f, 0.f, Battente + 620.f * Su);
		Seconda = FVector(Lungo_ + 820.f, 1430.f, 170.f);
	}
	auto Segue = [Delta](FVector& Ora_, const FVector& Meta, FVector& Via, float Tempo)
	{
		float V[3] = { float(Via.X), float(Via.Y), float(Via.Z) };
		Ora_ = FVector(Movenze::Molla(Ora_.X, Meta.X, V[0], Tempo, Delta), Movenze::Molla(Ora_.Y, Meta.Y, V[1], Tempo, Delta), Movenze::Molla(Ora_.Z, Meta.Z, V[2], Tempo, Delta));
		Via = FVector(V[0], V[1], V[2]);
	};
	Segue(Mano, Voluta, ViaMano, 1.25f / Fretta);
	Segue(Altra, Seconda, ViaAltra, 0.42f);
	Braccio(Destro, 1.f, Mano);
	Braccio(Sinistro, -1.f, Altra);
	if (Martello)
	{
		const FTransform Posato(FRotator(0.f, -168.f, 90.f), FVector(Lungo_ + 1500.f, 1560.f, 78.f));
		const FTransform InMano(FRotator(Alzato, Verso.Rotation().Yaw, 0.f), Mano - FVector(0.f, 0.f, 20.f));
		const float P = FMath::SmoothStep(0.f, 1.f, Presa);
		Martello->SetActorLocationAndRotation(FMath::Lerp(Posato.GetLocation(), InMano.GetLocation(), P) + FVector(0.f, 0.f, 260.f * FMath::Sin(PI * P)), FQuat::Slerp(Posato.GetRotation(), InMano.GetRotation(), P));
	}
	if (Avviso) { Avviso->SetActorLocation(Bersaglio + FVector(0.f, 0.f, 90.f)); Avviso->PointLightComponent->SetIntensity(20.f * Rosso * (0.7f + 0.3f * FMath::Sin(26.f * Ora))); }

	// La testa segue quello che cerca. Mai davvero Elia: non puo vederlo, e un ricordo.
	Osservato = FMath::VInterpTo(Osservato, Mira, Delta, 2.6f);
	const FVector Collo = DalCorpo(PernoTesta);
	const FQuat Schiena(FVector::ForwardVector, FMath::DegreesToRadians(27.f * Chino));
	FQuat Volta = FQuat::FindBetweenVectors(Schiena.RotateVector(Gira.RotateVector(FVector(0.83f, 0.f, -0.56f))), Osservato - Collo - FVector(0.f, 0.f, 300.f));
	const float Quanto = Volta.GetAngle(), Tetto = FMath::DegreesToRadians(46.f);
	if (Quanto > Tetto) { Volta = FQuat::Slerp(FQuat::Identity, Volta, Tetto / Quanto); }
	Sguardo = FMath::QInterpTo(Sguardo, Volta, Delta, 2.6f);
	if (Testa) { Testa->SetActorLocationAndRotation(Collo + FVector(0.f, 0.f, 5.f * FMath::Sin(1.4f * Ora)), Sguardo * FQuat((Schiena * Gira).RotateVector(FVector(0.83f, 0.f, -0.56f)), FMath::DegreesToRadians(8.f * Curioso.Occhio)) * Schiena * Gira); }
	if (Corpo) { Corpo->SetActorLocationAndRotation(DalCorpo(FVector::ZeroVector), Schiena * Gira); Corpo->SetActorScale3D(FVector(Scala * (1.f + 0.002f * FMath::Sin(1.4f * Ora)), Scala, Scala)); }

	// Il tempo rallenta un istante prima e dopo il colpo, come nel sogno.
	Ritmo = FMath::FInterpTo(Ritmo, 1.f, FApp::GetDeltaTime(), 3.2f);
	UGameplayStatics::SetGlobalTimeDilation(this, InPassaggio() ? 1.f : FMath::Clamp(Ritmo, 0.2f, 1.f));
	Trema = FMath::Max(0.f, Trema - 0.9f * Delta);
}

// Gliela mette sotto gli occhi. Lui la guarda, e chiude il coperchio.
void ABancoGameMode::AggiornaCustodia(float Delta)
{
	if (TempoChiave < 0.f) { return; }
	const float Prima = TempoChiave;
	TempoChiave += Delta;
	const float C = TempoChiave;
	auto Passa = [Prima, C](float Istante) { return Prima < Istante && C >= Istante; };
	const USuoni* S = USuoni::Di(this);
	if (C < 2.2f && Fa != EFa::Scena) { Comincia(EFa::Scena); }
	if (C < 9.f) { Elia()->MettiAFuoco(FVector::Dist(Elia()->Occhi(), DalCorpo(PernoTesta)), 5.f); }
	if (Coperchio) { Coperchio->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(104.f * (1.f - FMath::Square(FMath::Clamp((C - 8.9f) / 0.24f, 0.f, 1.f)))))); }
	if (Passa(9.14f))
	{
		Colpisce(Custodia + FVector(0.f, 120.f, 60.f), 0.95f);
		if (S) { S->Suona(TEXT("gancio"), Custodia, 1.f, 0.f, 0.6f); }
	}
	if (Passa(10.6f))
	{
		// Vera parla, e il ricordo smette di pesare.
		Galleggia = 7.5f;
		Recita({ { 0.4f, TEXT("VERA: Non può sentirla. È un ricordo.") }, { 0.9f, TEXT("ELIA: Lo so. Fammi provare lo stesso.") } });
	}
	if (Passa(11.4f)) { Attesa = 13.f; Comincia(EFa::Lavora); }
}

void ABancoGameMode::AggiornaTelefono(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	if (Lancetta) { Lancetta->SetActorRotation(FRotator(0.f, 28.f + 6.f * FMath::FloorToFloat(Ora), 0.f)); } // le nove, e un secondo alla volta
	if (TempoFine < 0.f && Penombra >= 0.f && (bRisponde || Lui->GetActorLocation().X > 7000.f || Penombra > 9.f))
	{
		Squillo += Delta;
		if (Squillo > 3.2f) { Squillo = 0.f; if (S) { S->Suona(TEXT("squillo"), Telefono + FVector(0.f, 0.f, 200.f), 1.f, 0.f, 0.8f); } }
		if (PezzoCornetta) { PezzoCornetta->SetActorLocation(Telefono + FVector(270.f, 0.f, 400.f + (Squillo < 0.95f ? 3.f * FMath::Abs(FMath::Sin(70.f * Squillo)) : 0.f))); }
		if (!bRisponde) { bRisponde = true; Di(TEXT("ELIA (davanti): A quest'ora? Richiameranno."), 2.f); }
	}
	if (Penombra >= 0.f) { Penombra += Delta; }
	// Strappato il filo, la lampada grande muore a scatti; le altre tremano a ogni colpo.
	for (int32 k = 0; k < Lampade.Num(); ++k)
	{
		if (!Lampade[k]) { continue; }
		const float Viva = k || Penombra < 0.f ? 1.f : Penombra < 0.8f ? (FMath::Sin(60.f * Penombra) > 0.f ? 0.6f : 0.05f) : 0.f;
		const float Scatta = 1.f - 0.55f * Trema * FMath::Clamp(FMath::PerlinNoise1D(Ora * 13.f + 7.f * k) + 0.5f, 0.f, 1.f);
		const float Ricordo = Galleggia > 0.f ? 0.45f : 1.f;
		Lampade[k]->SpotLightComponent->SetIntensity(FMath::FInterpTo(Lampade[k]->SpotLightComponent->Intensity, LampadeBase[k] * Viva * Scatta * Ricordo, Delta, k || Penombra < 0.f ? 9.f : 40.f));
		Lampade[k]->SpotLightComponent->SetLightColor(FMath::Lerp(Calda, Fredda, Galleggia > 0.f ? FMath::Min(0.7f, Galleggia) : 0.f));
	}
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	// La cornetta scivola giu dalla forcella e si ferma in piedi, con l'ascolto verso Elia.
	const float A = FMath::SmoothStep(0.2f, 2.2f, TempoFine);
	if (PezzoCornetta)
	{
		const FVector Da = Telefono + FVector(270.f, 0.f, 400.f), Al(Uscita.X + 60.f, Uscita.Y, Uscita.Z + 430.f);
		PezzoCornetta->SetActorLocationAndRotation(FMath::Lerp(Da, Al, A) + FVector(0.f, 0.f, 260.f * FMath::Sin(PI * A)), FQuat::Slerp(FQuat(FRotator(0.f, 90.f, 0.f)), FQuat(FRotator(-90.f, 0.f, 0.f)), A));
	}
	if (Prima < 2.2f && TempoFine >= 2.2f) { Colpisce(Uscita + FVector(-60.f, 0.f, -100.f), 0.45f); Galleggia = 9.f; Chiarore(Uscita + FVector(-170.f, 0.f, 60.f), FLinearColor(1.f, 0.72f, 0.42f), 16.f, 620.f); }
	if (TempoFine > 9.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_plastica"), Uscita + FVector(4.f, 0.f, 0.f), 0.f);
		Adesso(TEXT("La voce viene dalla cornetta"), TEXT("La cornetta è in piedi accanto al telefono, con una luce dentro.|Accostati al bordo e tieni premuto E."));
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/d6_blocchetto"));
	}
}

void ABancoGameMode::Riparato(int32 Quale)
{
	if (Quale == Chiave)
	{
		TempoChiave = 0.f;
		Comincia(EFa::Scena);
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("chiave_1"), Custodia, 1.f, 0.f, 0.4f); }
		Adesso(TEXT("Guarda che cosa fa"), TEXT("Lui la vede. Aspetta.|Tieniti lontano dal coperchio."));
		Recita({ { 1.f, TEXT("ELIA (davanti): La dinamometrica è nella custodia. Lassù. Faccio a mano, è uguale.") }, { 0.4f, TEXT("ELIA: Non è uguale. Prendila. È lì, prendila!") } });
	}
	else if (Quale == Filo)
	{
		Penombra = 0.f;
		if (PezzoFilo) { PezzoFilo->SetActorScale3D(FVector(1.f, 1.f, 0.6f)); }
		Comincia(EFa::Torna);
		Di(TEXT("ELIA (davanti): La lampadina. Domani la cambio."), 1.4f);
		Adesso(TEXT("Vai verso il telefono"), TEXT("Al buio non ti cerca più: è il momento di passare.|Il telefono rosso è in fondo al banco."));
	}
	else
	{
		TempoFine = 0.f;
		Obiettivo.Empty();
		Recita({ { 2.4f, TEXT("VERA: Quella ero io.") }, { 1.f, TEXT("ELIA (davanti): Segno giallo. Finito.") }, { 1.f, TEXT("ELIA: Avrei potuto alzarmi. Erano quattro passi.") } });
	}
}

void ABancoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Corpo || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaCustodia(DeltaSeconds);
	AggiornaGigante(DeltaSeconds);
	AggiornaBalli(DeltaSeconds);
	AggiornaTelefono(DeltaSeconds);
}

float ABancoGameMode::Attenzione() const
{
	switch (Fa)
	{
	case EFa::Nota: case EFa::Resta: return 0.35f;
	case EFa::Guarda: return FMath::Min(0.75f, 0.4f + 0.35f * Visto / 0.45f);
	case EFa::Alza: case EFa::Colpo: return 1.f;
	default: return 0.f;
	}
}
