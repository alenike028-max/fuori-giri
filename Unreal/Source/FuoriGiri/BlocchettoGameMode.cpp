#include "BlocchettoGameMode.h"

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
	constexpr float Lungo = 5200.f, Mezzo = 300.f; // il corridoio, e meta del suo lato
	constexpr float Disco0 = 1700.f, Disco1 = 3400.f;
	constexpr float Dritta = 6.5f, Girata = 6.5f;  // quanto la chiave resta ferma, da una parte e dall'altra
	// Dove stanno i perni nel soffitto, e i fermi da spingere: sul pavimento, sulla parete che diventa pavimento, di nuovo sul pavimento.
	const float PerniX[] = { 900.f, 1350.f, 2150.f, 2900.f, 3800.f, 4600.f };
	const FVector FermiP[] = { FVector(1200.f, -200.f, -Mezzo), FVector(3060.f, Mezzo, -150.f), FVector(4700.f, 200.f, -Mezzo) };
	const FVector FermiV[] = { FVector(0.f, 0.f, 1.f), FVector(0.f, -1.f, 0.f), FVector(0.f, 0.f, 1.f) };
	// Le fessure nella parete di destra: innocue finche e una parete.
	const FVector2D Fessure[] = { FVector2D(2050.f, 2260.f), FVector2D(2560.f, 2790.f) };
	const FLinearColor Giorno(0.86f, 0.93f, 1.f);
	const FLinearColor Calda(1.f, 0.76f, 0.46f);
	const FLinearColor Quadro(1.f, 0.55f, 0.16f);
}

void ABlocchettoGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(4.f, 178.f, 0.f), FVector(620.f, -40.f, -200.f)));
}

void ABlocchettoGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_fondo"), 0.3f); SuonoGiro = S->Ciclo(TEXT("ciclo_motore"), 0.f); if (SuonoGiro) { SuonoGiro->SetPitchMultiplier(0.45f); } }
	Adesso(TEXT("Guarda dalla serratura"), TEXT("Sei dentro il blocchetto dell'accensione.|Oltre la fessura c'è chi tiene la chiave."));
	Recita({ { 1.6f, TEXT("ELIA: Il blocchetto della chiave.") }, { 1.f, TEXT("SARA: Accendi solo il quadro. Vediamo se è elettrico.") }, { 0.7f, TEXT("BRUNO (davanti): Un attimo. È pieno di polvere.") },
		{ 3.2f, TEXT("ELIA: Se gira la chiave, poi partono. I perni: devo bloccare i perni.") } });
}

AStaticMeshActor* ABlocchettoGameMode::Attacca(AStaticMeshActor* A)
{
	if (A) { A->SetMobility(EComponentMobility::Movable); A->AttachToActor(Radice, FAttachmentTransformRules::KeepWorldTransform); }
	return A;
}

void ABlocchettoGameMode::Costruisci()
{
	Radice = GetWorld()->SpawnActor<AActor>();
	USceneComponent* Centro = NewObject<USceneComponent>(Radice);
	Centro->SetMobility(EComponentMobility::Movable);
	Radice->SetRootComponent(Centro);
	Centro->RegisterComponent();

	for (int32 k = 0; k < 13; ++k) { Attacca(Pezzo(k % 2 ? TEXT("bloc_tratto_1") : TEXT("bloc_tratto_0"), FVector(200.f + 400.f * k, 0.f, 0.f))); }
	Attacca(Pezzo(TEXT("bloc_disco_0"), FVector(Disco0, 0.f, 0.f)));
	Attacca(Pezzo(TEXT("bloc_disco_1"), FVector(Disco1, 0.f, 0.f)));
	Attacca(Pezzo(TEXT("bloc_contatti"), FVector(Lungo, 0.f, 0.f)));
	Pezzo(TEXT("bloc_bocca"), FVector::ZeroVector);
	for (const float X : PerniX)
	{
		Attacca(Pezzo(TEXT("bloc_sede"), FVector(X, 0.f, Mezzo)));
		Perni.Add(Attacca(Pezzo(TEXT("bloc_perno"), FVector(X, 0.f, 90.f))));
	}
	// I muri che si toccano: quattro lati, con le fessure a destra, e i dischi attorno alle porte.
	auto Muro = [this](const FVector& C, const FVector& M) { Attacca(Solido(C, M)); };
	Muro(FVector(Lungo / 2.f, 0.f, -Mezzo - 30.f), FVector(Lungo + 100.f, 740.f, 60.f));
	Muro(FVector(Lungo / 2.f, 0.f, Mezzo + 30.f), FVector(Lungo + 100.f, 740.f, 60.f));
	Muro(FVector(Lungo / 2.f, -Mezzo - 30.f, 0.f), FVector(Lungo + 100.f, 60.f, 660.f));
	float Da = -50.f;
	for (const FVector2D& F : Fessure) { Muro(FVector((Da + F.X) / 2.f, Mezzo + 30.f, 0.f), FVector(F.X - Da, 60.f, 660.f)); Da = F.Y; }
	Muro(FVector((Da + Lungo + 50.f) / 2.f, Mezzo + 30.f, 0.f), FVector(Lungo + 50.f - Da, 60.f, 660.f));
	for (const FVector2D& F : Fessure)
	{
		// In fondo alla fessura c'e il buio della canna: quattro sponde scure davanti all'ottone.
		Attacca(Forma(Cubo, FVector((F.X + F.Y) / 2.f, Mezzo - 1.f, 0.f), FVector(F.Y - F.X, 6.f, 596.f), FLinearColor(0.004f, 0.004f, 0.005f)))->SetActorEnableCollision(false);
		for (const float X : { F.X, F.Y }) { if (AStaticMeshActor* B = Attacca(Forma(Cubo, FVector(X, Mezzo - 5.f, 0.f), FVector(26.f, 22.f, 600.f), FLinearColor(0.34f, 0.03f, 0.02f)))) { B->SetActorEnableCollision(false); } }
	}
	Muro(FVector(Disco0, 0.f, -120.f), FVector(50.f, 600.f, 360.f));
	Muro(FVector(Disco0, -120.f, 180.f), FVector(50.f, 360.f, 240.f));
	Muro(FVector(Disco1, 0.f, 120.f), FVector(50.f, 600.f, 360.f));
	Muro(FVector(Disco1, 120.f, -180.f), FVector(50.f, 360.f, 240.f));
	Muro(FVector(Lungo + 20.f, 0.f, 0.f), FVector(60.f, 700.f, 700.f));
	Solido(FVector(-40.f, 0.f, 0.f), FVector(60.f, 900.f, 900.f));

	for (int32 k = 0; k < 3; ++k)
	{
		AStaticMeshActor* F = Pezzo(TEXT("bloc_fermo"), FermiP[k]);
		if (F) { F->SetActorRotation(FRotationMatrix::MakeFromZ(FermiV[k]).Rotator()); }
		Fermi.Add(Attacca(F));
		Punto(FermiP[k] + FermiV[k] * 74.f, FermiV[k], 2.6f, TEXT("spingi giù il fermo"), true);
	}
	Compito(0, TEXT("Blocca il primo perno"), TEXT("Con i perni bloccati la chiave non gira.|Il primo fermo è di rame, a terra sul lato sinistro, poco più avanti.|Tieni premuto E quando la stanza è diritta."));
	Compito(1, TEXT("Oltre il disco: il secondo fermo"), TEXT("La porta rossa del disco è in alto a destra: da qui non ci arrivi.|Quando girano la chiave la stanza fa un quarto di giro, e la parete di destra diventa il pavimento. Corri con lei.|Oltre la porta salta le fessure: il fermo è lì in fondo, prima del secondo disco. Tieni premuto E."));
	Compito(2, TEXT("Oltre il secondo disco: l'ultimo fermo"), TEXT("Questa porta è in basso a sinistra, quando la stanza è diritta.|Aspetta che la chiave torni indietro, poi passa.|L'ultimo fermo è a terra, a destra, quasi in fondo: tieni premuto E."));

	// Il giorno entra dalla serratura; i contatti, in fondo, aspettano.
	Faro(FVector(-900.f, 60.f, 160.f), FVector(2400.f, 0.f, -260.f), Giorno, 5200.f, 24.f, 5200.f, 2.4f);
	for (int32 k = 0; k < 6; ++k) { APointLight* L = Chiarore(FVector(700.f + 850.f * k, 0.f, 40.f), k % 2 ? Calda : FLinearColor(1.f, 0.86f, 0.66f), 15.f, 900.f); L->AttachToActor(Radice, FAttachmentTransformRules::KeepWorldTransform); }
	for (int32 k = 0; k < 3; ++k)
	{
		const float A = 120.f * k + 90.f;
		APointLight* L = Chiarore(FVector(Lungo - 70.f, 210.f * FMath::Cos(FMath::DegreesToRadians(A)), 210.f * FMath::Sin(FMath::DegreesToRadians(A))), Quadro, 2.f, 900.f);
		L->AttachToActor(Radice, FAttachmentTransformRules::KeepWorldTransform);
		Contatti.Add(L);
	}
	Nebbia(1.f);
	TintaCielo(FLinearColor(0.30f, 0.34f, 0.40f));

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	if (Bruno) { Bruno->Accosto = 0.f; }
	Faro(FVector(-420.f, -520.f, 520.f), FVector(-900.f, 40.f, 60.f), Giorno, 60.f, 50.f, 1600.f, 0.f);
}

// Chi tiene la chiave: gira, aspetta, torna. Le voci lo dicono un attimo prima, e un cigolio lo conferma.
void ABlocchettoGameMode::AggiornaChiave(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	if (TempoFine < 0.f)
	{
		if (Progresso.IsValidIndex(0) && Progresso[0] >= 1.f)
		{
			const float Prima = TempoChiave;
			if (TempoChiave > 0.f || !StaRecitando()) { TempoChiave += Delta; }
			const float Ferma = bGirata ? Girata : Dritta;
			if (Prima < Ferma - 1.2f && TempoChiave >= Ferma - 1.2f)
			{
				const TCHAR* Avanti[] = { TEXT("BRUNO: Quadro."), TEXT("BRUNO: Ancora."), TEXT("BRUNO: Dai, gira.") };
				const TCHAR* Indietro[] = { TEXT("SARA: Torna indietro."), TEXT("SARA: Riprova.") };
				Di(bGirata ? Indietro[(Mosse / 2) % 2] : Avanti[(Mosse / 2) % 3], 0.9f);
			}
			if (TempoChiave >= Ferma) { bGirata = !bGirata; Meta = bGirata ? 90.f : 0.f; TempoChiave = 0.f; ++Mosse; if (S) { S->Suona(TEXT("scatto"), FVector(300.f, 0.f, 0.f), 1.f, 0.05f, 0.5f); } }
		}
	}
	// Parte piano, corre, si ferma con un colpo.
	const float Manca = Meta - Giro;
	const float Vuole = FMath::Abs(Manca) < 0.05f ? 0.f : FMath::Sign(Manca) * FMath::Min(TempoFine >= 0.f ? 130.f : 21.f, 6.f + 3.2f * FMath::Abs(Manca));
	Rapido = FMath::FInterpTo(Rapido, Vuole, Delta, 3.5f);
	const float Era = Giro;
	Giro = FMath::Abs(Manca) < 0.4f ? Meta : Giro + Rapido * Delta;
	if ((Rapido > 0.f && Giro > Meta) || (Rapido < 0.f && Giro < Meta)) { Giro = Meta; }
	const bool bMuove = !FMath::IsNearlyEqual(Era, Giro, 0.0001f);
	if (!FMath::IsNearlyEqual(Era, Meta, 0.01f) && Giro == Meta)
	{
		Rapido = 0.f;
		if (S) { S->Suona(TEXT("gancio"), FVector(Elia()->GetActorLocation().X, 0.f, 0.f), 0.9f, 0.04f, 0.6f); }
		Elia()->Scossa(0.3f);
	}
	if (SuonoGiro) { SuonoGiro->SetVolumeMultiplier(FMath::FInterpTo(SuonoGiro->VolumeMultiplier, bMuove ? 0.4f : 0.f, Delta, 6.f)); }
	if (Radice) { Radice->SetActorRotation(FRotator(0.f, 0.f, Giro)); }
	for (int32 k = 0; k < 3; ++k)
	{
		Punti[k] = Mondo(FermiP[k] + FermiV[k] * 74.f);
		Uscite[k] = Mondo(FermiV[k]);
		if (Guasti[k]) { Guasti[k]->SetActorLocation(Punti[k] + Uscite[k] * 30.f); }
		const float Giu = Progresso[k];
		if (Fermi[k]) { Fermi[k]->SetActorRelativeLocation(FermiP[k] - FermiV[k] * 34.f * Giu); }
	}
	// I perni seguono i denti: tremano quando la chiave gira, scendono quando il loro fermo e bloccato.
	for (int32 k = 0; k < Perni.Num(); ++k)
	{
		const bool bSceso = Riparati * 2 > k;
		const float Su = (bSceso && TempoFine < 4.6f ? 20.f : 90.f) + (bMuove ? 9.f * FMath::Sin(21.f * GetWorld()->GetTimeSeconds() + 1.7f * k) : 0.f);
		if (Perni[k]) { const FVector P = Perni[k]->GetRootComponent()->GetRelativeLocation(); Perni[k]->SetActorRelativeLocation(FVector(PerniX[k], 0.f, FMath::FInterpTo(P.Z, Su, Delta, 7.f))); }
	}
	if (bMuove && FMath::FRand() < 26.f * Delta)
	{
		// La polvere di anni si stacca dalle pareti e cade, sempre verso il basso.
		const float X = Elia()->GetActorLocation().X + FMath::FRandRange(-200.f, 900.f);
		Effetti->Sbuffo(FVector(X, FMath::FRandRange(-240.f, 240.f), 250.f), FVector(0.f, 0.f, -130.f), FMath::FRandRange(8.f, 26.f), 1.7f, 0.35f);
	}
}

// Il suo occhio riempie la serratura. Poi ci soffia dentro.
void ABlocchettoGameMode::AggiornaBruno(float Delta)
{
	const float Prima = TempoInizio;
	TempoInizio += Delta;
	const float T = TempoInizio;
	if (!Bruno) { return; }
	const float Vicino = FMath::SmoothStep(4.f, 6.4f, T) * (1.f - FMath::SmoothStep(16.5f, 19.f, T));
	Bruno->Viso = FMath::Lerp(FVector(-2600.f, -420.f, -120.f), FVector(-560.f, -150.f, 10.f), Vicino); // un occhio solo, davanti alla fessura
	Bruno->Verso = FRotator(0.f, 0.f, 0.f);
	Bruno->Osserva(T > 6.f && T < 16.f ? Elia()->Occhi() : FVector(900.f, 0.f, 0.f), T > 6.f && T < 16.f);
	Bruno->SetActorHiddenInGame(T > 60.f && TempoFine < 0.f);
	if (Prima < 10.8f && T >= 10.8f)
	{
		Soffio = 1.6f;
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), FVector(60.f, 0.f, 0.f), 1.f, 0.f, 0.7f); }
		Elia()->Scossa(0.5f);
	}
	if (Soffio > 0.f)
	{
		Soffio -= Delta;
		AEliaCharacter* Lui = Elia();
		const FVector Qui = Lui->GetActorLocation();
		if (Qui.X < Disco0 - 140.f && !Lui->InTrasporto()) { Lui->AddActorWorldOffset(FVector(560.f * FMath::Min(1.f, Soffio) * Delta, 0.f, 0.f), true); }
		for (int32 k = 0; k < 5; ++k) { Effetti->Sbuffo(FVector(FMath::FRandRange(20.f, 700.f), FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-220.f, 220.f)), FVector(1500.f, FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-60.f, 90.f)), FMath::FRandRange(14.f, 60.f), 1.3f, 0.35f); }
	}
}

void ABlocchettoGameMode::AggiornaElia(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation(), Dentro = Stanza(Qui);
	if (Lui->InTrasporto()) { return; }
	const bool bAterra = Lui->GetCharacterMovement()->IsMovingOnGround();
	if (bAterra && FMath::Abs(Dentro.Y) < Mezzo && FMath::Abs(Dentro.Z) < Mezzo) { Sicuro = FMath::Max(Sicuro, FMath::Min(Qui.X, Lungo - 200.f)); }
	// Fuori dal corridoio: e caduto in una fessura. Torna dov'era, un passo indietro.
	if (FMath::Abs(Dentro.Y) > Mezzo + 130.f || FMath::Abs(Dentro.Z) > Mezzo + 130.f || Qui.Z < -760.f)
	{
		float X = Qui.X;
		for (const FVector2D& F : Fessure) { if (X > F.X - 60.f && X < F.Y + 60.f) { X = F.X - 150.f; } }
		const FVector A(FMath::Clamp(X, 300.f, Lungo - 300.f), 0.f, -140.f);
		Riporta(A, FVector(A.X, 0.f, 60.f), FVector(A.X + 900.f, 0.f, -150.f), 1.2f, TEXT("gancio"));
		if (++Cadute == 1) { Consiglia(TEXT("Le fessure tra le strisce rosse sono vuote: saltale"), 6.f); }
	}
}

void ABlocchettoGameMode::Riparato(int32 Quale)
{
	Elia()->Scossa(0.2f);
	if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("scatto"), Punti[Quale], 1.f, 0.f, 0.6f); }
	if (Quale == 0) { TempoChiave = -0.5f; Recita({ { 0.6f, TEXT("ELIA: Uno. Restano gli altri due.") } }); }
	else if (Quale == 1) { Recita({ { 0.6f, TEXT("BRUNO: È diventata dura.") } }); }
	else
	{
		TempoFine = 0.f;
		Meta = 0.f;
		bGirata = false;
		Adesso(TEXT("Ascolta"), TEXT("I perni sono scesi tutti. La chiave è ferma."));
		Recita({ { 1.2f, TEXT("ELIA: Ferma. Così non parte nessuno.") }, { 1.2f, TEXT("BRUNO: Non gira. Dammi una mano.") }, { 0.5f, TEXT("SARA: Al tre.") } });
	}
}

// Tengono la chiave in due. I perni cedono, e la stanza fa il suo quarto di giro tutto d'un colpo.
void ABlocchettoGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	const float Prima = TempoFine;
	if (TempoFine < 3.f && StaRecitando()) { TempoFine = FMath::Min(TempoFine + Delta, 2.9f); return; }
	TempoFine = FMath::Max(TempoFine, 3.f) + Delta;
	// Due strappi che non bastano, poi quello buono.
	for (const float Q : { 3.2f, 3.9f })
	{
		if (Prima < Q && TempoFine >= Q) { Meta = 7.f; Lui->Scossa(0.5f); if (S) { S->Suona(TEXT("stridio"), FVector(Lungo - 600.f, 0.f, 0.f), 0.8f, 0.04f, 0.5f); } }
		if (Prima < Q + 0.4f && TempoFine >= Q + 0.4f) { Meta = 0.f; }
	}
	if (Prima < 4.6f && TempoFine >= 4.6f)
	{
		Meta = 90.f;
		Lui->Scossa(1.f);
		if (S) { S->Suona(TEXT("schiacciato"), FVector(Lungo - 500.f, 0.f, 0.f), 1.f, 0.f, 0.7f); S->Suona(TEXT("quarto"), FVector(Lungo - 500.f, 0.f, 0.f), 1.f); }
		for (const float X : PerniX) { Effetti->Scintille(Mondo(FVector(X, 0.f, 120.f)), FVector(0.f, 0.f, -1.f), 9); }
		const FVector A(FMath::Clamp(Lui->GetActorLocation().X, Disco1 + 200.f, Lungo - 420.f), 0.f, -Mezzo + 100.f);
		Lui->Trasporta(A, FVector(A.X, -120.f, 190.f), 1.5f, FVector(Lungo, 0.f, 0.f));
	}
	const float Vivo = FMath::SmoothStep(5.4f, 6.2f, TempoFine);
	for (int32 k = 0; k < Contatti.Num(); ++k) { if (Contatti[k]) { Contatti[k]->PointLightComponent->SetIntensity(2.f + 60.f * Vivo * (0.8f + 0.2f * FMath::Sin(31.f * TempoFine + 2.f * k))); } }
	if (Vivo > 0.f && FMath::FRand() < 9.f * Delta) { const float A = FMath::FRandRange(0.f, 6.28f); Effetti->Scintille(FVector(Lungo - 30.f, 215.f * FMath::Cos(A), 215.f * FMath::Sin(A)), -FVector::ForwardVector, 7); }
	if (Prima < 6.2f && TempoFine >= 6.2f)
	{
		if (S) { S->Suona(TEXT("pulsante"), FVector(Lungo, 0.f, 0.f), 1.f, 0.f, 0.7f); }
		Recita({ { 0.4f, TEXT("BRUNO: Ecco. Quadro acceso.") }, { 0.8f, TEXT("ELIA: Un quarto di giro. Anche lei.") } });
	}
	if (TempoFine > 8.f && !bUscita)
	{
		bUscita = true;
		Adesso(TEXT("Segui la corrente, verso il cruscotto"), TEXT("I contatti si sono accesi: i cavi salgono al cruscotto.|In fondo al corridoio c'è un'apertura illuminata. Accostati al bordo e tieni premuto E."));
		Varco(FVector(Lungo - 32.f, 0.f, -Mezzo + 107.f), FVector::ForwardVector, TEXT("/Game/Mappe/c4_abitacolo"));
	}
}

void ABlocchettoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Radice || Fermi.Num() < 3 || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
	AggiornaChiave(DeltaSeconds);
	AggiornaElia(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
