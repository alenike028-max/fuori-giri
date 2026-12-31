#include "ParabrezzaGameMode.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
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
	constexpr float Pendenza = 24.f;
	constexpr float Lunga = 2280.f;      // fin dove arriva la spazzola
	constexpr float Basso = 6.f, Alto = 96.f;
	constexpr int32 Spicchi = 12;
	constexpr float AltaPioggia = 700.f;
	const float Perni[] = { -2300.f, 100.f };
	const FLinearColor Nuvole(0.62f, 0.74f, 0.92f);
	const FLinearColor Quadro(1.f, 0.72f, 0.42f);
	const FLinearColor Sodio(1.f, 0.62f, 0.26f);
	const FVector Uscita(300.f, 2700.f, 107.f);

	const FVector Su = FRotator(Pendenza, 0.f, 0.f).Vector();
	const FVector Fuori = FRotator(Pendenza + 90.f, 0.f, 0.f).Vector();
	/** Un punto del vetro: quanto in su, quanto di lato, quanto staccato. */
	FVector Vetro(float S, float Y, float H = 0.f) { return FVector(600.f, Y, 0.f) + Su * S + Fuori * H; }
	FRotator SulVetro(float Gradi)
	{
		const FVector Asse = FVector::RightVector * FMath::Cos(FMath::DegreesToRadians(Gradi)) + Su * FMath::Sin(FMath::DegreesToRadians(Gradi));
		return FRotationMatrix::MakeFromXZ(Asse, Fuori).Rotator();
	}
	struct FAppiglio { float S, Y, Mezzo; };
	const FAppiglio Appigli[] = { { 760.f, -1500.f, 150.f }, { 1380.f, -620.f, 160.f }, { 1700.f, 420.f, 150.f }, { 2300.f, 1080.f, 170.f } };
}

void AParabrezzaGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, 30.f, 0.f), FVector(260.f, -2650.f, 100.f)));
}

void AParabrezzaGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_pioggia"), 0.5f); S->Ciclo(TEXT("ciclo_aria"), 0.45f); S->Ciclo(TEXT("ciclo_motore"), 0.14f); }
	Adesso(TEXT("Guarda la spazzola"), TEXT("Dove è appena passata il vetro tiene; poi torna l'acqua e si scivola.|Il primo guasto è vicino a te: cerca la luce rossa."));
	Consiglia(TEXT("Dove è passata la spazzola il vetro tiene. Poi torna l'acqua"), 10.f);
	Recita({ { 1.6f, TEXT("ELIA: Fuori. Siamo fuori, sulla statale.") }, { 1.6f, TEXT("VERA: Segui la spazzola. Dove passa lei, per un po' si sta in piedi.") } });
}

void AParabrezzaGameMode::Costruisci()
{
	FRandomStream Caso(77);
	for (int32 k = 0; k < 10; ++k)
	{
		const float Y = -2700.f + 600.f * k;
		Schiera(TEXT("vetro_griglia"), FTransform(FVector(300.f, Y, 0.f)));
		Schiera(TEXT("vetro_bordo"), FTransform(FRotator(Pendenza, 0.f, 0.f), Vetro(2690.f, Y)));
	}
	for (int32 k = 0; k < 6; ++k) { Schiera(TEXT("vetro_cofano"), FTransform(FVector(0.f, -3750.f + 1500.f * k, 0.f))); }
	for (const float L : { -1.f, 1.f }) { for (int32 k = 0; k < 5; ++k) { Schiera(TEXT("vetro_bordo"), FTransform(FRotationMatrix::MakeFromXZ(FVector(0.f, L, 0.f), Fuori).Rotator(), Vetro(300.f + 600.f * k, L * 2960.f))); } }

	Solido(FVector(300.f, 0.f, -50.f), FVector(640.f, 6000.f, 100.f));
	if (AStaticMeshActor* A = Solido(Vetro(1400.f, 0.f, -50.f), FVector(2900.f, 6000.f, 100.f)))
	{
		A->SetMobility(EComponentMobility::Movable);
		A->SetActorRotation(FRotator(Pendenza, 0.f, 0.f));
	}
	Solido(FVector(-40.f, 0.f, 500.f), FVector(60.f, 6200.f, 1400.f));
	Solido(Vetro(2700.f, 0.f, 400.f), FVector(80.f, 6200.f, 1600.f));
	for (const float Y : { -2970.f, 2970.f }) { Solido(FVector(1600.f, Y, 800.f), FVector(3600.f, 60.f, 2400.f)); }

	for (const float Y : Perni)
	{
		Pezzo(TEXT("vetro_perno"), Vetro(-40.f, Y));
		Solido(Vetro(-40.f, Y, 90.f), FVector(170.f, 170.f, 220.f), 0.f, Tondo);
		Spazzole.Add(Pezzo(TEXT("vetro_tergi"), Vetro(-40.f, Y, 25.f)));
		for (int32 k = 0; k < Spicchi; ++k)
		{
			AStaticMeshActor* V = Pezzo(TEXT("vetro_velo"), Vetro(-40.f, Y, 1.f));
			if (V) { V->SetActorRotation(SulVetro(Basso + 7.5f * k)); }
			Veli.Add(V);
			Asciutto.Add(99.f);
		}
	}
	for (int32 k = 0; k < 46; ++k)
	{
		Schiera(k % 2 ? TEXT("vetro_gocce_0") : TEXT("vetro_gocce_1"), FTransform(FRotator(Pendenza, 0.f, 0.f), Vetro(Caso.FRandRange(200.f, 2500.f), Caso.FRandRange(-2750.f, 2750.f), 0.5f)));
	}
	for (int32 k = 0; k < UE_ARRAY_COUNT(Appigli); ++k)
	{
		const FAppiglio& A = Appigli[k];
		if (k < 3) { if (AStaticMeshActor* P = Pezzo(k == 1 ? TEXT("vetro_adesivo") : TEXT("vetro_bollo"), Vetro(A.S, A.Y, 2.f))) { P->SetActorRotation(FRotator(Pendenza, 0.f, 0.f)); } }
		Chiarore(Vetro(A.S, A.Y, 330.f), Nuvole, 22.f, 900.f);
	}

	Punto(FVector(500.f, Perni[0] - 60.f, 135.f), -FVector::ForwardVector, 2.8f, TEXT("stringi il dado"), true);
	Rametto = Pezzo(TEXT("vetro_rametto"), Vetro(1470.f, -620.f, 14.f));
	if (Rametto) { Rametto->SetActorRotation(FRotator(Pendenza, 90.f, 0.f)); }
	Punto(Vetro(1430.f, -620.f) + FVector(0.f, 0.f, 105.f), -FVector::ForwardVector, 3.f, TEXT("strappa il rametto"), true);
	Specchietto = Pezzo(TEXT("vetro_specchio"), Vetro(2420.f, 1080.f, 2.f));
	if (Specchietto) { Specchietto->SetActorRotation(FRotator(Pendenza, 14.f, 0.f)); }
	Solido(Vetro(2450.f, 1080.f, 110.f), FVector(110.f, 210.f, 260.f));
	Punto(Vetro(2375.f, 1080.f) + FVector(0.f, 0.f, 120.f), -FVector::ForwardVector, 3.2f, TEXT("raddrizza la base dello specchietto"), true);
	Compito(0, TEXT("Stringi il dado del tergicristallo"), TEXT("Il braccio balla: il dado è alla sua base.|Raggiungi il perno, davanti a te sulla griglia, e tieni premuto E."));
	Compito(1, TEXT("Sali sul vetro fino al rametto"), TEXT("Si sale solo sul vetro appena asciugato.|Parti subito dopo la spazzola, fermati sul bollo o sull'adesivo, poi riparti: il rametto è a sinistra. Quando la spazzola torna, saltala."));
	Compito(2, TEXT("Raggiungi la base dello specchietto"), TEXT("È in alto, al centro del vetro.|Sali con la spazzola, da un punto fermo all'altro. Il getto cade dove sei: spostati."));
	Pezzo(TEXT("vetro_spruzzo"), FVector(330.f, -300.f, 0.f));

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 45.f);
	// Dentro: la luce del quadro sui visi. Fuori: il cielo grigio, da davanti e dall'alto.
	Faro(FVector(2300.f, -900.f, 150.f), FVector(3700.f, -1350.f, 560.f), Quadro, 30000.f, 44.f, 4600.f, 0.f);
	Faro(FVector(2300.f, 1000.f, 150.f), FVector(3700.f, 1350.f, 500.f), Quadro, 30000.f, 44.f, 4600.f, 0.f);
	for (const float Y : { -1700.f, 1200.f }) { Faro(FVector(-1300.f, Y, 2600.f), Vetro(1100.f, Y), Nuvole, 22000.f, 56.f, 6000.f, 0.15f); }
	Chiarore(FVector(3300.f, 0.f, 1000.f), Nuvole, 160.f, 3200.f);

	// Gli abeti lungo la strada, lontani e grandi, che scorrono.
	for (int32 k = 0; k < 22; ++k)
	{
		AStaticMeshActor* A = Pezzo(TEXT("notte_abete"), FVector(-14000.f + 1700.f * k, (k % 2 ? 1.f : -1.f) * Caso.FRandRange(7500.f, 13000.f), -1500.f), Caso.FRandRange(0.f, 360.f));
		if (A) { A->SetActorScale3D(FVector(Caso.FRandRange(6.f, 9.f))); }
		Alberi.Add(A);
	}
	for (int32 k = 0; k < 9; ++k)
	{
		AStaticMeshActor* V = Pezzo(TEXT("vetro_volta"), FVector(0.f, 0.f, -900.f));
		if (V) { V->SetActorHiddenInGame(true); }
		Volte.Add(V);
		if (k % 3 == 0) { Lampade.Add(Chiarore(FVector(0.f, 0.f, 2500.f), Sodio, 0.f, 4200.f)); }
	}
	for (int32 k = 0; k < 420; ++k)
	{
		const FVector P(Caso.FRandRange(-600.f, 3200.f), Caso.FRandRange(-2900.f, 2900.f), Caso.FRandRange(0.f, AltaPioggia));
		for (const float Z : { 0.f, AltaPioggia, 2.f * AltaPioggia }) { Schiera(TEXT("notte_goccia"), FTransform(FRotator(-34.f, 0.f, 0.f), P + FVector(0.f, 0.f, Z))); }
	}
}

// Le spazzole: un passaggio, una sosta, il ritorno. Ogni riparazione le fa andare piu in fretta.
void AParabrezzaGameMode::AggiornaSpazzole(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Prima = Angolo;
	const bool bMetti = TempoFine >= 0.f;
	if (Sosta > 0.f) { Sosta -= Delta; }
	else if (!(bMetti && Angolo <= Basso + 0.1f))
	{
		Angolo = FMath::Clamp(Angolo + Verso * (30.f + 5.f * Riparati) * Delta, Basso, Alto);
		if (Angolo >= Alto || Angolo <= Basso)
		{
			Verso = Angolo >= Alto ? -1.f : 1.f;
			Sosta = 2.6f - 0.5f * Riparati;
			if (S) { S->Suona(TEXT("toc"), Vetro(200.f, Perni[0]), 0.7f, 0.f, 0.5f); }
		}
		else if (FMath::IsNearlyEqual(Prima, Verso > 0.f ? Basso : Alto, 0.01f) && S) { S->Suona(TEXT("soffio"), Vetro(900.f, Qui.Y), 0.7f, 0.f, 0.6f); }
	}
	const bool bMuove = !FMath::IsNearlyEqual(Prima, Angolo, 0.001f);
	for (int32 w = 0; w < UE_ARRAY_COUNT(Perni); ++w)
	{
		// Finche il dado e lento la prima spazzola balla.
		const float Balla = w == 0 && Riparati == 0 ? 1.6f * FMath::Sin(23.f * GetWorld()->GetTimeSeconds()) : 0.f;
		if (Spazzole[w]) { Spazzole[w]->SetActorRotation(SulVetro(Angolo + Balla)); }
		for (int32 k = 0; k < Spicchi; ++k)
		{
			const int32 i = w * Spicchi + k;
			const float Mezzo = Basso + 7.5f * (k + 0.5f);
			Asciutto[i] = bMuove && FMath::Abs(Angolo - Mezzo) < 5.f ? 0.f : Asciutto[i] + Delta;
			if (Veli[i]) { Veli[i]->SetActorHiddenInGame(TempoFine > 2.f || Asciutto[i] < 2.7f); }
		}
		// La gomma che arriva addosso: la si salta, altrimenti porta via.
		const FVector Da = Qui - Vetro(-40.f, Perni[w]);
		const float A = FMath::DegreesToRadians(Angolo);
		const FVector Asse = FVector::RightVector * FMath::Cos(A) + Su * FMath::Sin(A);
		const float Lungo = FVector::DotProduct(Da, Asse), Stacco = FVector::DotProduct(Da, Fuori), Largo = FMath::Abs(FVector::DotProduct(Da, FVector::CrossProduct(Asse, Fuori)) - 75.f); // la gomma sta di lato al braccio
		if (bMuove && !Lui->InTrasporto() && Lungo > 250.f && Lungo < Lunga && Largo < 50.f && Stacco < 150.f)
		{
			Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(-200.f, 0.f, 520.f), Vetro(1500.f, Sicuro.Y + 500.f), 1.5f, TEXT("schiacciato"));
			if (++Colpi == 2) { Consiglia(TEXT("Quando la spazzola arriva, saltala"), 5.f); }
		}
	}
}

void AParabrezzaGameMode::AggiornaElia(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	if (Lui->InTrasporto()) { Scivola = 0.f; return; }
	const float S = FVector::DotProduct(Qui - FVector(600.f, 0.f, 0.f), Su);
	bool bTiene = S < 60.f || Pioggia < 0.3f || InRiparazione >= 0;
	for (int32 k = 0; k < UE_ARRAY_COUNT(Appigli); ++k)
	{
		if (FMath::Abs(S - Appigli[k].S) < Appigli[k].Mezzo + 45.f && FMath::Abs(Qui.Y - Appigli[k].Y) < Appigli[k].Mezzo)
		{
			bTiene = true;
			if (Lui->GetCharacterMovement()->IsMovingOnGround()) { Sicuro = Vetro(Appigli[k].S - 40.f, Appigli[k].Y) + FVector(0.f, 0.f, 112.f); }
		}
	}
	for (int32 w = 0; w < UE_ARRAY_COUNT(Perni) && !bTiene; ++w)
	{
		const float X = Qui.Y - Perni[w], Y = S + 40.f, R = FMath::Sqrt(X * X + Y * Y), A = FMath::RadiansToDegrees(FMath::Atan2(Y, X));
		const int32 k = FMath::FloorToInt32((A - Basso) / 7.5f);
		bTiene = R < Lunga + 60.f && k >= 0 && k < Spicchi && Asciutto[w * Spicchi + k] < 3.3f;
	}
	Scivola = FMath::FInterpTo(Scivola, bTiene || !Lui->GetCharacterMovement()->IsMovingOnGround() ? 0.f : 520.f, Delta, bTiene ? 9.f : 2.2f);
	if (Scivola > 5.f) { Lui->AddActorWorldOffset(-Su * Scivola * Delta + FVector(0.f, 0.f, 1.f), true); }
	if (Qui.Z < -300.f) { Riporta(Sicuro, Sicuro + FVector(0.f, 0.f, 500.f), Vetro(1500.f, Sicuro.Y), 1.6f, TEXT("tuffo")); }
}

// Bruno lava il vetro: tre getti, ognuno dove Elia stava un attimo prima.
void AParabrezzaGameMode::AggiornaSpruzzo(float Delta)
{
	if (TempoSpruzzo < 0.f) { return; }
	const float Prima = FMath::Fmod(TempoSpruzzo, 2.8f);
	TempoSpruzzo += Delta;
	const float P = FMath::Fmod(TempoSpruzzo, 2.8f);
	const FVector Ugello(365.f, -300.f, 60.f);
	const FVector Qui = Elia()->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	if (TempoSpruzzo < 1.6f) { return; }
	if (P < Prima)
	{
		Bersaglio = Qui - FVector(0.f, 0.f, 80.f);
		if (S) { S->Suona(TEXT("soffio"), Ugello, 0.9f, 0.f, 1.6f); }
	}
	if (Bersaglio.IsZero()) { return; }
	const float Volo = 1.3f;
	if (P < Volo + 0.7f)
	{
		const float A = FMath::Min(P / Volo, 1.f);
		const FVector Dove = FMath::Lerp(Ugello, Bersaglio, A) + FVector(0.f, 0.f, 900.f * A * (1.f - A) * 2.f);
		Effetti->Sbuffo(Dove, FVector(0.f, 0.f, P < Volo ? 20.f : 140.f), P < Volo ? 55.f : 130.f, 0.7f, 0.5f);
		Effetti->Sbuffo(Bersaglio, FVector(0.f, 0.f, 30.f), 30.f + 50.f * A, 0.35f, 0.25f); // dove cadra
	}
	if (Prima < Volo && P >= Volo)
	{
		if (S) { S->Suona(TEXT("tuffo"), Bersaglio, 1.f, 0.f, 0.8f); }
		if (!Elia()->InTrasporto() && FVector::Dist(Qui - FVector(0.f, 0.f, 80.f), Bersaglio) < 210.f)
		{
			Riporta(Sicuro, (Qui + Sicuro) / 2.f + FVector(-250.f, 0.f, 420.f), Vetro(1700.f, Sicuro.Y), 1.5f, TEXT("schiacciato"));
		}
	}
	if (TempoSpruzzo > 11.f) { TempoSpruzzo = -1.f; }
}

void AParabrezzaGameMode::AggiornaMondo(float Delta)
{
	const float Ora = GetWorld()->GetTimeSeconds();
	const bool bGalleria = TempoFine > 2.f;
	Strada += 5200.f * Delta;
	Pioggia = FMath::FInterpConstantTo(Pioggia, bGalleria ? 0.f : 1.f, Delta, 2.5f);
	for (int32 k = 0; k < Alberi.Num(); ++k)
	{
		if (!Alberi[k]) { continue; }
		FVector P = Alberi[k]->GetActorLocation();
		P.X += 5200.f * Delta;
		if (P.X > 22000.f) { P.X -= 37400.f; }
		Alberi[k]->SetActorLocation(P);
		Alberi[k]->SetActorHiddenInGame(bGalleria);
	}
	for (int32 k = 0; k < Volte.Num(); ++k)
	{
		const float X = FMath::Fmod(Strada + 1200.f * k, 10800.f) - 4500.f;
		if (Volte[k]) { Volte[k]->SetActorLocation(FVector(X, 0.f, -900.f)); Volte[k]->SetActorHiddenInGame(!bGalleria); }
		if (k % 3 == 0 && Lampade[k / 3]) { Lampade[k / 3]->SetActorLocation(FVector(X, 0.f, 2300.f)); Lampade[k / 3]->PointLightComponent->SetIntensity(bGalleria ? 700.f : 0.f); }
	}
	Goccia = FMath::Fmod(Goccia + 1700.f * Delta, AltaPioggia);
	if (const TObjectPtr<UInstancedStaticMeshComponent>* G = Schiere.Find(TEXT("notte_goccia")))
	{
		if (*G) { (*G)->SetWorldLocation(FVector(0.f, 0.f, -Goccia)); (*G)->SetVisibility(Pioggia > 0.3f); }
	}
	// Lui guarda la strada, lei no.
	const FVector Occhi = Elia()->Occhi();
	const bool bCerca = TempoSpruzzo >= 0.f;
	if (Bruno)
	{
		Bruno->Viso = FVector(3700.f, -1350.f, 560.f + 6.f * FMath::Sin(1.7f * Ora));
		Bruno->Verso = FRotator(0.f, 180.f, 0.f);
		Bruno->Osserva(bCerca ? Occhi : FVector(-9000.f, -900.f, 900.f), bCerca);
		Bruno->Allunga(FVector(2950.f, -1150.f, 40.f), FVector(-0.3f, 0.f, -0.95f), 1.f);
		Bruno->Stringi(0.8f);
	}
	if (Sara)
	{
		const bool bVede = Riparati > 0;
		const float Vicina = TempoFine >= 0.f ? 1.f : bVede ? 0.45f : 0.f;
		Sara->Viso = FMath::VInterpTo(Sara->Viso, FVector(3700.f - 420.f * Vicina, 1350.f, 480.f + 60.f * Vicina + 6.f * FMath::Sin(1.3f * Ora)), Delta, 1.6f);
		Sara->Verso = FRotator(6.f * Vicina, 180.f, 0.f);
		Sara->Osserva(bVede ? Occhi : FVector(-4000.f, 5000.f, 500.f), bVede);
		// Un dito che segue da sotto il vetro, senza toccarlo.
		const float Tocca = FMath::Clamp(FVector::DotProduct(Occhi - FVector(600.f, 0.f, 0.f), Su), 1500.f, 2300.f);
		Sara->Allunga(Vetro(Tocca, FMath::Clamp(Occhi.Y, 300.f, 1900.f) + 250.f, -190.f), Fuori, bVede ? 0.9f : 0.f);
	}
}

void AParabrezzaGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Adesso(TEXT("Sali sul vetro fino al rametto"), TEXT("Si sale solo sul vetro appena asciugato.|Parti subito dopo la spazzola e fermati sul bollo o sull'adesivo."));
		Consiglia(TEXT("Il bollo e l'adesivo non scivolano"), 6.f);
		Recita({ { 0.6f, TEXT("SARA: Lì. Sul vetro. L'hai visto?") }, { 1.2f, TEXT("BRUNO: È una foglia.") } });
	}
	else if (Quale == 1)
	{
		if (Rametto) { Rametto->SetActorHiddenInGame(true); }
		Adesso(TEXT("Raggiungi la base dello specchietto"), TEXT("È in alto, al centro del vetro.|Sali con la spazzola, da un punto fermo all'altro."));
		TempoSpruzzo = 0.f;
		Consiglia(TEXT("Il getto cade dove sei adesso: spostati"), 6.f);
		Recita({ { 0.4f, TEXT("SARA: Le foglie non si arrampicano, Bruno.") }, { 0.6f, TEXT("BRUNO: Adesso la lavo via.") } });
	}
	else
	{
		if (Specchietto) { Specchietto->SetActorRotation(FRotator(Pendenza, 0.f, 0.f)); }
		TempoFine = 0.f;
		TempoSpruzzo = -1.f;
		Obiettivo.Empty();
		// La galleria: la pioggia smette di colpo e restano le lampade che passano.
		Recita({ { 4.2f, TEXT("SARA (davanti): Ti vedo.") }, { 1.8f, TEXT("ELIA: Il motore, Sara. Digli di fermarsi.") }, { 2.f, TEXT("SARA: Bruno, accosta.") }, { 1.f, TEXT("BRUNO: Dopo la curva.") } });
	}
}

void AParabrezzaGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	if (Prima < 2.f && TempoFine >= 2.f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), Elia()->GetActorLocation(), 1.f, 0.f, 0.4f); } Elia()->Scossa(0.25f); }
	if (TempoFine > 9.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_plastica"), Uscita, 90.f);
		Chiarore(Uscita + FVector(0.f, -170.f, 70.f), FLinearColor(1.f, 0.5f, 0.2f), 16.f, 560.f);
		Adesso(TEXT("Giù per lo scolo dell'acqua, in fondo alla griglia"), TEXT("L'acqua corre via da una parte: seguila.|In fondo alla griglia c'è lo scolo: accostati al bordo e tieni premuto E."));
		Varco(Uscita, FVector::RightVector, TEXT("/Game/Mappe/a7_distribuzione"));
	}
}

void AParabrezzaGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Spazzole.Num() < UE_ARRAY_COUNT(Perni) || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaSpazzole(DeltaSeconds);
	AggiornaElia(DeltaSeconds);
	AggiornaSpruzzo(DeltaSeconds);
	AggiornaMondo(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
