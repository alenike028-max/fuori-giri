#include "NotteGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gigante.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Rottura = 3400.f;   // dove la strada e crollata
	constexpr float Ripresa = 5200.f;   // dove ricomincia
	constexpr float Termine = 9000.f;   // il guardrail in fondo
	constexpr float AltaPioggia = 700.f;
	constexpr float Mattonella = 1000.f;
	const FVector Sos(1800.f, -450.f, 0.f);
	const FVector Ferma(7500.f, 40.f, 0.f); // dove si ferma l'auto di Vera
	const FVector Sospeso(8300.f, 0.f, 520.f);
	const FLinearColor Luna(0.42f, 0.58f, 1.f);
	// Sette candeline, una per anno: segnano la strada.
	const FVector Candeline[] = { { 620.f, 210.f, 150.f }, { 1350.f, -190.f, 165.f }, { 2550.f, 160.f, 150.f }, { 3950.f, 260.f, 330.f }, { 5560.f, -170.f, 160.f }, { 6500.f, 220.f, 155.f }, { 8450.f, -160.f, 170.f } };
	const FLinearColor Sodio(1.f, 0.62f, 0.26f);
	const FLinearColor Abbagliante(1.f, 0.92f, 0.78f);
	const float Lati[] = { 290.f, 0.f, -290.f, 290.f, -290.f, 0.f, -290.f, 0.f };
	const float Scarti[] = { -60.f, 120.f, -100.f, 90.f, -120.f, 40.f };
	const TCHAR* Pezzi[] = { TEXT("notte_cofano"), TEXT("notte_porta"), TEXT("notte_vetro"), TEXT("notte_ruota"), TEXT("notte_cofano"), TEXT("notte_porta") };
	FVector DoveSospeso(int32 i, float Caduta) { return FVector(Rottura + 257.f * (i + 1), Scarti[i], 60.f + 45.f * i - 55.f * Caduta); }
}

void ANotteGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(160.f, 0.f, 100.f)));
}

void ANotteGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { Pioggia = S->Ciclo(TEXT("ciclo_pioggia"), 0.f); Canzone = S->Ciclo(TEXT("canzone_vera"), 0.1f); }
	Adesso(TEXT("Scendi lungo la statale"), TEXT("Il tempo va avanti solo se ti muovi.|Segui la strada in discesa. Se qualcosa ti viene addosso, fermati: si ferma anche lui."));
	Consiglia(TEXT("Il tempo va avanti solo se ti muovi"), 9.f);
	Recita({ { 2.5f, TEXT("ELIA: Questa strada. No. Non questa.") }, { 1.8f, TEXT("VERA: Ore dieci e quaranta. Piove. La radio passa quella canzone.") } });
}

// Le auto vere dell'officina, a grandezza naturale: qui Elia e alto come una persona.
AStaticMeshActor* ANotteGameMode::Auto(const TCHAR* Nome, const FVector& Dove, float Yaw)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Motore/%s.%s"), Nome, Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) { return nullptr; }
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(Dove, FRotator(0.f, Yaw, 0.f));
	A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const FVector Mezza = Mesh->GetBounds().BoxExtent;
	A->SetActorScale3D(FVector(225.f / FMath::Max(1.f, FMath::Max(Mezza.X, Mezza.Y))));
	return A;
}

void ANotteGameMode::Costruisci()
{
	FRandomStream Caso(2240);
	auto Strada = [this, &Caso](float Da, int32 Quanti)
	{
		for (int32 k = 0; k < Quanti; ++k)
		{
			const float X = Da + 400.f + 800.f * k;
			Schiera(*FString::Printf(TEXT("notte_strada_%d"), Caso.RandRange(0, 2)), FTransform(FRotator(0.f, k % 2 ? 180.f : 0.f, 0.f), FVector(X, 0.f, 0.f)));
			for (const float G : { 0.f, 180.f })
			{
				const float L = G > 0.f ? 1.f : -1.f;
				Schiera(TEXT("notte_bordo"), FTransform(FRotator(0.f, G, 0.f), FVector(X, 0.f, 0.f)));
				for (const float D : { -200.f, 200.f }) { Schiera(TEXT("notte_guardrail"), FTransform(FRotator(0.f, G, 0.f), FVector(X + D, L * 490.f, 0.f))); }
				for (int32 j = 0; j < 4; ++j) { const float A = Caso.FRandRange(7.5f, 14.f); Schiera(*FString::Printf(TEXT("vero_abete%d"), Caso.RandRange(0, 3)), FTransform(FRotator(0.f, Caso.FRandRange(0.f, 360.f), 0.f), FVector(X + Caso.FRandRange(-400.f, 400.f), L * Caso.FRandRange(950.f + 260.f * j, 1200.f + 330.f * j), -150.f), FVector(A, A, A * Caso.FRandRange(0.9f, 1.2f)))); }
			}
		}
	};
	Strada(0.f, 4);
	Strada(Ripresa + 200.f, 5);
	Pezzo(TEXT("notte_ciglio"), FVector(Rottura, 0.f, 0.f));
	Pezzo(TEXT("notte_ciglio"), FVector(Ripresa, 0.f, 0.f), 180.f);
	for (const float L : { -1.f, 1.f })
	{
		Pezzo(TEXT("notte_rail_rotto"), FVector(Rottura - 90.f, L * 490.f, 0.f), L > 0.f ? 180.f : 0.f);
		Pezzo(TEXT("notte_rail_rotto"), FVector(Ripresa + 90.f, L * 490.f, 0.f), L > 0.f ? 0.f : 180.f);
		Solido(FVector(Termine / 2.f, L * 500.f, 500.f), FVector(Termine + 400.f, 60.f, 1800.f));
	}
	Solido(FVector(Rottura / 2.f - 50.f, 0.f, -100.f), FVector(Rottura + 100.f, 1000.f, 200.f));
	Solido(FVector((Ripresa + 9600.f) / 2.f, 0.f, -100.f), FVector(9600.f - Ripresa, 1000.f, 200.f));
	Solido(FVector(-20.f, 0.f, 400.f), FVector(60.f, 1100.f, 1200.f));
	Solido(FVector(Termine + 60.f, 0.f, 400.f), FVector(40.f, 1100.f, 1200.f));
	Pezzo(TEXT("varco_acciaio"), FVector(4.f, 0.f, 107.f), 180.f);
	Forma(Cubo, FVector(-60.f, 0.f, 300.f), FVector(80.f, 1000.f, 900.f), FLinearColor(0.02f, 0.02f, 0.025f));

	// I lampioni: caldi, radi, con il buio in mezzo.
	for (const float X : { 700.f, 2300.f, 6000.f, 7650.f })
	{
		const float L = X < 1000.f || X > 7000.f ? 1.f : -1.f;
		Pezzo(TEXT("notte_lampione"), FVector(X, L * 540.f, 0.f), L > 0.f ? 180.f : 0.f);
		Faro(FVector(X, L * 345.f, 715.f), FVector(X, L * 200.f, 0.f), Sodio, 900.f, 58.f, 1500.f, 3.f);
	}
	Pezzo(TEXT("notte_curva"), FVector(3050.f, 430.f, 0.f), 0.f);
	Pezzo(TEXT("notte_curva"), FVector(8850.f, -400.f, 0.f), 0.f);
	Vicina = Chiarore(FVector(160.f, 0.f, 300.f), Luna, 16.f, 1300.f);
	Lampo = Chiarore(FVector(900.f, 300.f, 1500.f), Luna, 0.f, 6000.f);
	Chiarore(FVector(4300.f, -500.f, -200.f), Luna, 40.f, 1900.f);
	Chiarore(FVector(4500.f, 600.f, 700.f), Luna, 40.f, 2000.f);

	// Le visioni.
	LunaBullone = Pezzo(TEXT("notte_luna"), FVector(15500.f, 1500.f, 4700.f));
	if (LunaBullone) { LunaBullone->SetActorScale3D(FVector(34.f)); LunaBullone->GetStaticMeshComponent()->SetCastShadow(false); }
	LuceLuna = Faro(FVector(6500.f, -5500.f, 9900.f), FVector(15500.f, 1500.f, 4700.f), FLinearColor(0.72f, 0.82f, 1.f), 900000.f, 22.f, 30000.f, 0.f);
	LuceLuna->SpotLightComponent->SetCastShadows(false);
	for (const FVector& P : Candeline)
	{
		Cere.Add(Pezzo(TEXT("notte_cera"), P));
		if (Cere.Last()) { Cere.Last()->SetActorScale3D(FVector(8.f)); }
		Fiamme.Add(Pezzo(TEXT("notte_fiamma"), P));
		if (Fiamme.Last()) { Fiamme.Last()->SetActorHiddenInGame(true); }
		LuciCere.Add(Chiarore(P, FLinearColor(1.f, 0.60f, 0.24f), 0.f, 900.f));
		Accese.Add(0.f);
	}
	for (int32 k = 0; k < 3; ++k)
	{
		Saette.Add(Pezzo(*FString::Printf(TEXT("notte_saetta_%d"), k), FVector(9000.f + 2600.f * k, k % 2 ? -5200.f : 4300.f, 7600.f), 70.f * k));
		if (Saette.Last()) { Saette.Last()->SetActorHiddenInGame(true); Saette.Last()->SetActorScale3D(FVector(1.15f)); }
	}
	for (int32 k = 0; k < 16; ++k)
	{
		const float L = k % 2 ? 1.f : -1.f;
		const FVector P(Rottura - 300.f + 165.f * k, L * Caso.FRandRange(1050.f, 2600.f), Caso.FRandRange(-900.f, 1700.f));
		AStaticMeshActor* A = Pezzo(k % 5 == 4 ? TEXT("notte_lampione") : k % 5 == 3 ? TEXT("notte_guardrail") : *FString::Printf(TEXT("notte_strada_%d"), k % 3), P);
		if (!A) { continue; }
		A->SetActorRotation(FRotator(Caso.FRandRange(-70.f, 70.f), Caso.FRandRange(0.f, 360.f), Caso.FRandRange(-160.f, 160.f)));
		A->SetActorScale3D(FVector(Caso.FRandRange(0.45f, 1.f)));
		Relitti.Add(A);
		CasaRelitti.Add(P);
	}
	Chiarore(FVector(4300.f, 1500.f, 900.f), Luna, 90.f, 3000.f);
	Chiarore(FVector(4300.f, -1500.f, 300.f), Luna, 90.f, 3000.f);

	// La pioggia: una mattonella che si ripete, a due piani, cosi scende senza finire mai.
	TArray<FVector> Punte;
	for (int32 k = 0; k < 190; ++k) { Punte.Add(FVector(Caso.FRandRange(0.f, Mattonella), Caso.FRandRange(-1000.f, 1000.f), Caso.FRandRange(0.f, AltaPioggia))); }
	for (int32 m = -2; m < 5; ++m) { for (const FVector& P : Punte) { for (const float Z : { 0.f, AltaPioggia }) { Schiera(TEXT("notte_goccia"), FTransform(FRotator(4.f, 0.f, 0.f), P + FVector(Mattonella * m, 0.f, Z))); } } }

	for (int32 k = 0; k < 3; ++k)
	{
		Traffico.Add(Auto(k % 2 ? TEXT("vera_coupe") : TEXT("vera_berlina"), FVector(0.f, 0.f, -900.f), 0.f));
		Fari.Add(Faro(FVector(0.f, 0.f, -900.f), FVector(-900.f, 0.f, -950.f), Abbagliante, 0.f, 22.f, 2600.f, 4.f));
		Corsie.Add(0.f);
		Avanti.Add(-1.f);
		if (Traffico[k]) { Traffico[k]->SetActorHiddenInGame(true); }
	}
	for (int32 i = 0; i < UE_ARRAY_COUNT(Scarti); ++i)
	{
		const FVector P = DoveSospeso(i, 0.f);
		Sospesi.Add(Pezzo(Pezzi[i], P, 25.f * i));
		AStaticMeshActor* A = Solido(P - FVector(0.f, 0.f, 15.f), FVector(225.f, 215.f, 30.f));
		if (A) { A->SetMobility(EComponentMobility::Movable); }
		Appoggi.Add(A);
		if (i % 2) { Chiarore(P + FVector(0.f, 160.f, 180.f), Luna, 12.f, 620.f); }
	}

	Pezzo(TEXT("notte_sos"), Sos);
	Squilla = Chiarore(Sos + FVector(-70.f, 0.f, 150.f), FLinearColor(1.f, 0.55f, 0.35f), 6.f, 330.f);
	Punto(Sos + FVector(-40.f, 5.f, 122.f), -FVector::ForwardVector, 2.4f, TEXT("rispondi"), true);
	Compito(0, TEXT("Rispondi al telefono"), TEXT("Squilla una colonnina, sul ciglio della strada.|È quella arancione, accesa: avvicinati e tieni premuto E.|È prima del punto dove la strada manca: se l'hai passata, torna indietro."));

	if (AStaticMeshActor* M = Pezzo(TEXT("notte_specchio"), Sospeso, 180.f)) { M->SetActorRotation(FRotator(0.f, 180.f, 0.f)); }
	Specchio = Chiarore(Sospeso + FVector(-150.f, 0.f, 10.f), FLinearColor(1.f, 0.72f, 0.42f), 0.f, 700.f);
	for (const float Y : { -200.f, 200.f }) { Sbarre.Add(Pezzo(TEXT("notte_guardrail"), FVector(Termine, Y, 0.f), 90.f)); }
}

void ANotteGameMode::AggiornaVisioni(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	SognaSempre(0.55f, false);
	// La luna e la testa di un bullone. A ogni cosa messa a posto fa un quarto di giro.
	if (Riparati != QuartiLuna) { QuartiLuna = Riparati; VoltaLuna = 90.f * Riparati; if (S) { S->Suona(TEXT("quarto"), Qui + FVector(600.f, 100.f, 500.f), 1.f, 0.f, 0.42f); S->Suona(TEXT("svita"), Qui + FVector(900.f, 100.f, 700.f), 0.6f, 0.f, 0.4f); } Lui->Scossa(0.35f); }
	GiroLuna = FMath::FInterpTo(GiroLuna, VoltaLuna, Delta, 1.1f);
	if (LunaBullone)
	{
		const FVector Dove(Qui.X + 15500.f, 1500.f, 4700.f);
		LunaBullone->SetActorLocationAndRotation(Dove, (Dove - Lui->Occhi()).Rotation() + FRotator(0.f, 0.f, GiroLuna));
		if (LuceLuna) { const FVector Da = Dove + FVector(-9000.f, -7000.f, 5200.f); LuceLuna->SetActorLocationAndRotation(Da, (Dove - Da).Rotation()); }
	}
	for (int32 k = 0; k < Cere.Num(); ++k)
	{
		if (!Cere[k]) { continue; }
		const FVector P = Candeline[k] + FVector(0.f, 0.f, 9.f * FMath::Sin(0.7f * Ora + 1.3f * k));
		Cere[k]->SetActorLocationAndRotation(P, FRotator(5.f * FMath::Sin(0.6f * Ora + k), 0.f, 5.f * FMath::Cos(0.5f * Ora + k)));
		if (Accese[k] <= 0.f && TempoFine < 0.f && FMath::Abs(Qui.X - P.X) < 420.f)
		{
			Accese[k] = 0.01f;
			if (S) { S->Suona(*FString::Printf(TEXT("nota_%d"), 1 + (k * 2) % 5), P, 0.7f); S->Suona(TEXT("carta"), P, 0.2f, 0.f, 1.7f); }
		}
		// Alla fine si spengono insieme, come con un soffio.
		if (TempoFine > 8.6f) { if (Accese[k] >= 1.f && k == 0 && S) { S->Suona(TEXT("respiro"), Lui->Occhi(), 1.f, 0.f, 0.9f); } Accese[k] = FMath::Max(0.f, Accese[k] - 3.f * Delta); }
		else if (Accese[k] > 0.f) { Accese[k] = FMath::Min(1.f, Accese[k] + 1.4f * Delta); }
		const float A = Accese[k] * (0.88f + 0.12f * FMath::PerlinNoise1D(8.f * Ora + 9.f * k));
		if (Fiamme[k]) { Fiamme[k]->SetActorHiddenInGame(A < 0.02f); Fiamme[k]->SetActorLocation(P + FVector(0.f, 0.f, 8.f * 8.2f)); Fiamme[k]->SetActorScale3D(FVector(8.f * A, 8.f * A, 8.f * A * (1.f + 0.18f * FMath::PerlinNoise1D(11.f * Ora + k)))); }
		if (LuciCere[k]) { LuciCere[k]->SetActorLocation(P + FVector(0.f, 0.f, 95.f)); LuciCere[k]->PointLightComponent->SetIntensity(15.f * A); }
	}
	// Il fulmine resta appeso quanto dura il lampo: e il lampo dura quanto lui si muove.
	for (int32 k = 0; k < Saette.Num(); ++k) { if (Saette[k]) { Saette[k]->SetActorHiddenInGame(Bagliore < 0.22f || k != FMath::FloorToInt32(Notte / 8.f) % Saette.Num()); } }
	// Quello che resta della strada galleggia intorno, e gira solo mentre il tempo passa.
	for (int32 k = 0; k < Relitti.Num(); ++k)
	{
		if (!Relitti[k]) { continue; }
		Relitti[k]->AddActorLocalRotation(FRotator(1.4f, 2.1f, 0.9f) * ((k % 2 ? 1.f : -1.f) * Scorre * Delta));
		Relitti[k]->SetActorLocation(CasaRelitti[k] + FVector(0.f, 0.f, 45.f * FMath::Sin(0.25f * Notte + k)));
	}
	if (Canzone) { Canzone->SetPitchMultiplier(FMath::Max(0.12f, FMath::Min(1.f, Scorre))); Canzone->SetVolumeMultiplier(0.10f + 0.34f * FMath::Min(1.f, Scorre)); }
}

void ANotteGameMode::AggiornaPioggia(float Delta)
{
	const FVector Qui = Elia()->GetActorLocation();
	Goccia = FMath::Fmod(Goccia + 950.f * Scorre * Delta, AltaPioggia);
	if (const TObjectPtr<UInstancedStaticMeshComponent>* G = Schiere.Find(TEXT("notte_goccia"))) { if (*G) { (*G)->SetWorldLocation(FVector(Mattonella * FMath::FloorToFloat(Qui.X / Mattonella), 0.f, -Goccia)); } }
	if (Pioggia) { Pioggia->SetVolumeMultiplier(0.02f + 0.75f * Scorre); Pioggia->SetPitchMultiplier(0.35f + 0.65f * FMath::Min(1.f, Scorre)); }
	if (Vicina) { Vicina->SetActorLocation(Qui + FVector(-60.f, 60.f, 210.f)); }
	// Un lampo ogni tanto: se Elia si ferma, resta acceso con lui.
	if (FMath::FloorToInt32(Notte / 8.f) != FMath::FloorToInt32(Era / 8.f)) { Bagliore = 1.f; if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("colpo_pistone"), Qui + FVector(1500.f, 500.f, 900.f), 0.5f, 0.05f, 0.35f); } }
	Bagliore = FMath::Max(0.f, Bagliore - 1.6f * Scorre * Delta);
	if (Lampo) { Lampo->SetActorLocation(Qui + FVector(1100.f, 350.f, 1400.f)); Lampo->PointLightComponent->SetIntensity(420.f * Bagliore * Bagliore); }
}

void ANotteGameMode::AggiornaTraffico(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	if (Qui.X > 450.f && Qui.X < 2900.f && Notte > Prossima)
	{
		for (int32 k = 0; k < Traffico.Num(); ++k)
		{
			if (Avanti[k] >= 0.f) { continue; }
			Avanti[k] = FMath::Min(Qui.X + 2700.f, Rottura - 280.f);
			Corsie[k] = Lati[Passate++ % UE_ARRAY_COUNT(Lati)];
			Prossima = Notte + (Passate < 4 ? 1.7f : 1.25f);
			break;
		}
	}
	for (int32 k = 0; k < Traffico.Num(); ++k)
	{
		const bool bViva = Avanti[k] >= 0.f;
		if (Traffico[k]) { Traffico[k]->SetActorHiddenInGame(!bViva); }
		if (!bViva) { Fari[k]->SpotLightComponent->SetIntensity(0.f); continue; }
		const float Prima = Avanti[k];
		Avanti[k] -= 1350.f * Scorre * Delta;
		const float Storta = FMath::Sin(Avanti[k] / 330.f + k);
		const FVector P(Avanti[k], Corsie[k] + 38.f * Storta, 0.f);
		if (Traffico[k]) { Traffico[k]->SetActorLocationAndRotation(P, FRotator(0.f, 7.f * FMath::Cos(Avanti[k] / 330.f + k), 0.f)); }
		Fari[k]->SetActorLocation(P + FVector(-245.f, 0.f, 68.f));
		Fari[k]->SetActorRotation(FRotator(-4.f, 180.f + 5.f * Storta, 0.f));
		Fari[k]->SpotLightComponent->SetIntensity(260.f * FMath::Clamp((Qui.X + 2700.f - P.X) / 500.f, 0.15f, 1.f) * FMath::Clamp((P.X - Qui.X) / 700.f, 0.12f, 1.f)); // da vicino non deve accecare
		if (Prima > Qui.X && Avanti[k] <= Qui.X && S) { S->Suona(TEXT("soffio"), P + FVector(0.f, 0.f, 80.f), 0.9f, 0.05f, 0.6f); }
		if (Prima > Qui.X + 1100.f && Avanti[k] <= Qui.X + 1100.f && FMath::Abs(P.Y - Qui.Y) < 190.f && S) { S->Suona(TEXT("clacson"), P + FVector(0.f, 0.f, 80.f), 0.7f, 0.04f, 0.85f); }
		if (FMath::Abs(P.X - Qui.X) < 255.f && FMath::Abs(P.Y - Qui.Y) < 122.f && Qui.Z < 230.f && !Lui->InTrasporto() && !Lui->StaRiparando())
		{
			const FVector A(FMath::Max(220.f, Qui.X - 620.f), 0.f, 100.f);
			Lui->Batti();
			Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 260.f), P + FVector(0.f, 0.f, 90.f), 1.3f, TEXT("schiacciato"));
			for (float& X : Avanti) { X = -1.f; }
			Prossima = Notte + 0.8f;
			if (++Urti == 1) { Di(TEXT("ELIA: Se sto fermo, si ferma tutto."), 2.f); }
			return;
		}
		if (Avanti[k] < FMath::Max(60.f, Qui.X - 700.f)) { Avanti[k] = -1.f; }
	}
	// Il telefono squilla finche qualcuno non risponde, ma solo se il tempo passa.
	const bool bZitto = Uscite.Num() > 0 && Progresso.IsValidIndex(0) && Progresso[0] >= 1.f;
	if (!bZitto && FMath::FloorToInt32(Notte / 2.6f) != FMath::FloorToInt32(Era / 2.6f) && S) { S->Suona(TEXT("squillo"), Sos + FVector(0.f, 0.f, 120.f), 0.8f); }
	if (Squilla) { Squilla->PointLightComponent->SetIntensity(bZitto ? 0.7f : FMath::Frac(Notte / 2.6f) < 0.45f ? 3.2f : 0.9f); }
}

// La strada manca. Quello che resta dell'auto e fermo in aria: cade solo mentre lui si muove.
void ANotteGameMode::AggiornaVuoto(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const bool bSopra = Qui.X > Rottura + 40.f && Qui.X < Ripresa - 40.f && !Lui->InTrasporto();
	if (bSopra) { Caduta += Scorre * Delta; }
	else if (Qui.X <= Rottura + 40.f || Lui->InTrasporto()) { Caduta = FMath::FInterpConstantTo(Caduta, 0.f, Delta, 5.f); } // indietro, come un nastro
	for (int32 i = 0; i < Sospesi.Num(); ++i)
	{
		const FVector P = DoveSospeso(i, Caduta);
		if (Sospesi[i]) { Sospesi[i]->SetActorLocationAndRotation(P, FRotator(3.f * FMath::Sin(0.7f * Caduta + i), 25.f * i + 2.f * Caduta, 3.f * FMath::Sin(0.9f * Caduta + 2.f * i))); }
		if (Appoggi[i]) { Appoggi[i]->SetActorLocation(P - FVector(0.f, 0.f, 15.f)); }
	}
	if (bSopra && Qui.Z < -330.f)
	{
		const FVector A(Rottura - 160.f, 0.f, 100.f);
		Riporta(A, FVector(Rottura - 60.f, 0.f, 420.f), FVector(4300.f, 0.f, 60.f), 1.7f, TEXT("sintonia"));
		if (++Voli == 1) { Di(TEXT("ELIA: Cadono quando mi muovo. Un salto, e poi fermo."), 2.2f); }
	}
}

void ANotteGameMode::AggiornaVera(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	if (TempoAuto < 0.f)
	{
		if (Qui.X < 5900.f || Riparati < 1) { return; } // prima la telefonata
		TempoAuto = 0.f;
		AutoVera = Auto(TEXT("vera_berlina"), FVector(5350.f, 270.f, 0.f), 180.f);
		Di(TEXT("VERA: In discesa il motore si spegne. I freni diventano di pietra."), 0.4f);
		if (S) { S->Suona(TEXT("soffio"), FVector(5400.f, 270.f, 80.f), 1.f, 0.f, 0.45f); }
	}
	if (TempoAuto >= 1.f || !AutoVera) { return; }
	const float Prima = TempoAuto;
	TempoAuto = FMath::Min(1.f, TempoAuto + Scorre * Delta / 3.f);
	const float U = 1.f - FMath::Square(1.f - TempoAuto), Gira = FMath::SmoothStep(0.45f, 1.f, TempoAuto);
	const FVector P(FMath::Lerp(5350.f, Ferma.X, U), FMath::Lerp(270.f, Ferma.Y, Gira) + 40.f * FMath::Sin(PI * Gira), 0.f);
	AutoVera->SetActorLocationAndRotation(P, FRotator(0.f, 180.f + 80.f * Gira, 1.5f * FMath::Sin(PI * Gira)));
	if (Gira > 0.02f && Gira < 0.97f && Scorre > 0.1f && FMath::FRand() < 14.f * Delta) { Effetti->Sbuffo(P + FVector(-120.f, 0.f, 20.f), FVector(-60.f, 0.f, 60.f), 60.f, 1.4f, 0.25f); }
	if (Prima < 0.5f && TempoAuto >= 0.5f && S) { S->Suona(TEXT("stridio"), P, 0.9f, 0.f); }
	if (FMath::Abs(P.X - Qui.X) < 200.f && FMath::Abs(P.Y - Qui.Y) < 125.f && !Lui->InTrasporto())
	{
		const FVector A(Qui.X - 250.f, -330.f, 100.f);
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 140.f), P + FVector(0.f, 0.f, 80.f), 0.9f, TEXT("soffio"));
	}
	if (TempoAuto < 1.f) { return; }
	// Ferma, di traverso. Ora si puo toccare.
	if (S) { S->Suona(TEXT("toc"), P, 0.9f, 0.f, 0.6f); }
	Lui->Scossa(0.4f);
	Solido(Ferma + FVector(0.f, 0.f, 75.f), FVector(190.f, 440.f, 150.f), -10.f);
	Chiarore(Ferma + FVector(20.f, -20.f, 105.f), FLinearColor(1.f, 0.74f, 0.45f), 4.f, 230.f); // la luce dell'abitacolo
	Chiarore(Ferma + FVector(-230.f, 60.f, 210.f), Luna, 22.f, 620.f);
	const FVector Dado = Ferma + FVector(-112.f, 128.f, 46.f);
	Pezzo(TEXT("guasto_ruota"), Dado, 0.f);
	PuntoDado = Punto(Dado, -FVector::ForwardVector, 3.f, TEXT("stringi il dado"), true);
	PuntoVetro = Punto(Ferma + FVector(-135.f, -20.f, 128.f), -FVector::ForwardVector, 1.8f, TEXT("guarda dentro"), true);
	Compito(PuntoDado, TEXT("Va' alla macchina: stringi il dado"), TEXT("È ferma di traverso, più avanti.|La ruota davanti ha un dado allentato: luce rossa, tieni premuto E."));
	Compito(PuntoVetro, TEXT("Guarda dentro"), TEXT("Il finestrino è acceso.|Accostati al vetro dalla parte di chi guida e tieni premuto E."));
}

void ANotteGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	const float Accende = FMath::SmoothStep(2.f, 5.f, TempoFine), Apre = FMath::SmoothStep(9.f, 12.f, TempoFine);
	if (Specchio) { Specchio->PointLightComponent->SetIntensity(26.f * Accende); }
	for (int32 k = 0; k < Sbarre.Num(); ++k)
	{
		const float L = k ? 1.f : -1.f;
		if (Sbarre[k]) { Sbarre[k]->SetActorLocationAndRotation(FVector(Termine + 110.f * Apre, L * (200.f + 150.f * Apre), 0.f), FRotator(0.f, 90.f - L * 62.f * Apre, 0.f)); }
	}
	if (Prima < 9.f && TempoFine >= 9.f)
	{
		// Oltre il guardrail non c'e il bosco: c'e il banco, grande come una piazza, e lui che lavora.
		Forma(Cubo, FVector(Termine + 1700.f, 0.f, -60.f), FVector(3000.f, 5200.f, 60.f), FLinearColor(0.20f, 0.11f, 0.055f));
		if (AStaticMeshActor* C = Pezzo(TEXT("sala_chiave"), FVector(Termine + 900.f, 420.f, 20.f), 35.f)) { C->SetActorScale3D(FVector(16.f)); }
		Faro(FVector(Termine + 1100.f, -500.f, 1700.f), FVector(Termine + 1000.f, 0.f, 0.f), FLinearColor(1.f, 0.78f, 0.5f), 3600.f, 48.f, 4200.f, 3.f);
		Chiarore(FVector(Termine + 700.f, 300.f, 900.f), FLinearColor(1.f, 0.8f, 0.56f), 60.f, 2200.f);
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->bOccupato = true; }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("svita"), FVector(Termine, 0.f, 60.f), 0.9f, 0.f, 0.5f); }
		Elia()->Scossa(0.4f);
	}
	if (Bruno)
	{
		const float Ora = GetWorld()->GetTimeSeconds();
		Bruno->Viso = FVector(Termine + 1900.f, 300.f, 1250.f);
		Bruno->Verso = FRotator(-24.f, 180.f, 0.f);
		Bruno->Osserva(FVector(Termine + 1000.f, 200.f, 0.f), false);
		Bruno->Allunga(FVector(Termine + 1050.f + 60.f * FMath::Sin(1.3f * Ora), 260.f, 120.f + 30.f * FMath::Sin(2.1f * Ora)), FVector(-0.4f, 0.f, -1.f), 1.f);
		Bruno->Stringi(0.7f, true);
	}
	if (TempoFine > 12.f && !bUscita)
	{
		bUscita = true;
		Adesso(TEXT("Va' a vedere"), TEXT("Oltre il guardrail aperto non c'è il bosco.|Cammina verso la luce, oltre il bordo della strada, e tieni premuto E."));
		Varco(FVector(Termine + 10.f, 0.f, 107.f), FVector::ForwardVector, TEXT("/Game/Mappe/d4_il_banco"), TEXT("passa di là"));
	}
}

void ANotteGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Recita({ { 0.6f, TEXT("VERA: Provo a chiamarla. Sarà tardi. Lascio un messaggio.") }, { 1.4f, TEXT("ELIA: L'ho sentito squillare. Ero lì. Ero lì accanto.") } });
		Adesso(TEXT("Attraversa il vuoto e prosegui in discesa"), TEXT("Dove la strada manca restano sospesi i pezzi dell'auto.|Scendono solo mentre ti muovi: un salto sul pezzo dopo, poi fermati e guarda dove andare.|Dall'altra parte la strada ricomincia: vai avanti."));
	}
	else if (Quale == PuntoDado) { Di(TEXT("ELIA: Adesso è stretto. Adesso. Tre anni dopo."), 1.f); }
	else if (Quale == PuntoVetro) { Di(TEXT("ELIA: È vuota."), 0.8f); }
	if (Riparati >= 3)
	{
		TempoFine = 0.f;
		Obiettivo.Empty();
		Recita({ { 3.4f, TEXT("VERA (davanti): Certo. Io sono di là, con lei.") }, { 0.9f, TEXT("VERA (davanti): Vuole continuare a scappare, o vuole venire a vedere?") } });
	}
}

void ANotteGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Traffico.Num() || !Lui) { return; }
	const float Voluto = InPassaggio() ? 0.f : Lui->InTrasporto() ? 0.f : Lui->StaRiparando() ? 0.35f : FMath::Min(1.25f, Lui->GetVelocity().Size() / 650.f);
	Scorre = FMath::FInterpTo(Scorre, Voluto, DeltaSeconds, 9.f);
	if (Scorre < 0.01f) { Scorre = 0.f; }
	Era = Notte;
	Notte += Scorre * DeltaSeconds;
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaPioggia(DeltaSeconds);
	AggiornaVisioni(DeltaSeconds);
	AggiornaTraffico(DeltaSeconds);
	AggiornaVuoto(DeltaSeconds);
	AggiornaVera(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
