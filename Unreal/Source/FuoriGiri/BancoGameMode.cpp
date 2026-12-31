#include "BancoGameMode.h"

#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Scala = 45.f;
	constexpr float Metro = 4500.f;     // un metro dell'Elia di allora, nel gioco
	constexpr float Ritardo = 6.f;      // di quanto l'ombra resta indietro
	constexpr float AltoCatalogo = 430.f;
	constexpr float Perno = 130.f;      // l'altezza a cui sta in bilico il righello
	const FVector Base(2700.f, 1420.f, -4185.f); // i piedi dell'Elia di allora: il banco gli arriva alla vita
	const FVector PernoTesta(0.09f, 0.f, 1.45f);
	const FVector PernoSpalla(0.085f, 0.297f, 1.258f);
	const FVector Dita(0.365f, -0.027f, -0.218f); // dalla spalla alla punta delle dita, com'e nel modello
	const FVector ScattoA(800.f, -250.f, 0.f);
	const FVector ScattoB(1300.f, 330.f, 0.f);
	const FVector Custodia(1700.f, -640.f, 0.f);
	const FVector Fulcro(2580.f, -100.f, 0.f);
	const FVector Telefono(5300.f, -300.f, 0.f);
	const FVector Uscita(5735.f, 330.f, 107.f);
	const FLinearColor Calda(1.f, 0.78f, 0.50f);
	const FLinearColor Fredda(0.45f, 0.62f, 1.f);
}

void ABancoGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(160.f, 0.f, 100.f)));
}

void ABancoGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_fondo"), 0.25f); }
	Adesso(TEXT("Attraversa il banco"), TEXT("Un pulsante alza una rampa, ma solo finché qualcuno ci sta sopra.|Resta tre secondi sul primo pulsante, poi vai sul secondo e aspetta: l'ombra rifà i tuoi passi e sale sul primo."));
	Consiglia(TEXT("La tua ombra rifà i tuoi passi, sei secondi dopo. E pesa"), 10.f);
	Recita({ { 2.2f, TEXT("ELIA: Il mio banco. Tre anni fa.") }, { 1.2f, TEXT("ELIA (davanti): Ancora una. Poi vado a casa.") } });
}

void ABancoGameMode::Costruisci()
{
	for (int32 k = 0; k < 8; ++k)
	{
		const float X = 400.f + 800.f * k;
		Schiera(*FString::Printf(TEXT("banco_piano_%d"), k % 2), FTransform(FRotator(0.f, k % 3 ? 0.f : 180.f, 0.f), FVector(X, -450.f, 0.f)));
		Schiera(TEXT("banco_bordo"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, -440.f, 0.f)));
		Schiera(TEXT("banco_parete"), FTransform(FVector(X, -1420.f, 0.f)));
	}
	Solido(FVector(3200.f, -300.f, -50.f), FVector(6600.f, 2200.f, 100.f));
	Solido(FVector(3200.f, -1130.f, 700.f), FVector(6600.f, 60.f, 1600.f));
	Solido(FVector(3200.f, 670.f, 700.f), FVector(6600.f, 60.f, 1600.f));
	Solido(FVector(-20.f, 0.f, 700.f), FVector(60.f, 2400.f, 1600.f));
	Solido(FVector(6000.f, 0.f, 700.f), FVector(60.f, 2400.f, 1600.f));
	// Si arriva dal guardrail: qui e un giocattolo, posato sul banco.
	for (const float Y : { -330.f, 330.f }) { Pezzo(TEXT("notte_guardrail"), FVector(40.f, Y, 0.f), 90.f); }
	Pezzo(TEXT("banco_scheda"), FVector(620.f, 420.f, 2.f), 74.f);

	// La custodia e i suoi due scatti.
	Pezzo(TEXT("banco_custodia"), Custodia);
	Solido(Custodia + FVector(0.f, 0.f, 75.f), FVector(1500.f, 540.f, 150.f));
	Coperchio = Pezzo(TEXT("banco_coperchio"), Custodia + FVector(0.f, -270.f, 150.f));
	for (const FVector& P : { ScattoA, ScattoB })
	{
		Scatti.Add(Pezzo(TEXT("banco_scatto"), P));
		LuciScatti.Add(Chiarore(P + FVector(0.f, 0.f, 60.f), Calda, 6.f, 360.f));
	}
	Punto(Custodia + FVector(-560.f, 325.f, 122.f), FVector::RightVector, 2.6f, TEXT("spingi la chiave verso di lui"), true);
	if (Guasti.Last()) { Guasti.Last()->PointLightComponent->SetLightColor(Calda); } // e un ricordo, non un guasto: niente rosso

	// L'altalena davanti al catalogo.
	if (AStaticMeshActor* D = Pezzo(TEXT("banco_dado"), Fulcro + FVector(0.f, 0.f, 60.f))) { D->SetActorScale3D(FVector(0.5f)); }
	Righello = Pezzo(TEXT("banco_righello"), Fulcro + FVector(0.f, 0.f, Perno));
	for (const float L : { -1.f, 1.f })
	{
		AStaticMeshActor* A = Solido(Fulcro + FVector(0.f, L * 420.f, Perno - 8.f), FVector(200.f, 230.f, 20.f));
		if (A) { A->SetMobility(EComponentMobility::Movable); }
		Capi.Add(A);
		Chiarore(Fulcro + FVector(-60.f, L * 440.f, 330.f), Calda, 6.f, 620.f);
	}
	Pezzo(TEXT("banco_catalogo"), FVector(3190.f, -200.f, 0.f));
	Solido(FVector(3190.f, -200.f, AltoCatalogo / 2.f), FVector(850.f, 2140.f, AltoCatalogo));

	// Dopo il catalogo: il piano dove cade la mano.
	Filo = Pezzo(TEXT("banco_filo"), FVector(4180.f, -700.f, 0.f));
	Pezzo(TEXT("banco_lampada"), FVector(4100.f, -760.f, 1250.f));
	Punto(FVector(4180.f, -636.f, 70.f), FVector::RightVector, 3.f, TEXT("strappa il filo"), true);
	Pezzo(TEXT("banco_tazza"), FVector(3950.f, -930.f, 0.f), 40.f);
	Pezzo(TEXT("banco_matita"), FVector(4350.f, 430.f, 34.f), 78.f);
	Pezzo(TEXT("banco_pennarello"), FVector(3850.f, 520.f, 62.f), 84.f);
	Solido(FVector(3850.f, 520.f, 60.f), FVector(720.f, 120.f, 120.f));
	Pezzo(TEXT("banco_scatola"), FVector(4500.f, -900.f, 0.f), 12.f);
	Solido(FVector(4500.f, -900.f, 90.f), FVector(440.f, 330.f, 180.f), 12.f);
	Avviso = Chiarore(FVector(3300.f, 0.f, 120.f), FLinearColor(1.f, 0.35f, 0.15f), 0.f, 420.f);

	// Il telefono: la tastiera si sale a gradini.
	Pezzo(TEXT("banco_telefono"), Telefono, 90.f);
	Cornetta = Pezzo(TEXT("banco_cornetta"), Telefono + FVector(270.f, 0.f, 400.f), 90.f);
	const float Gradini[] = { 128.f, 165.f, 208.f, 255.f };
	for (int32 k = 0; k < 4; ++k) { Solido(Telefono + FVector(-390.f + 140.f * k, 0.f, Gradini[k] / 2.f), FVector(140.f, 880.f, Gradini[k])); }
	Solido(Telefono + FVector(310.f, 0.f, 230.f), FVector(300.f, 880.f, 460.f));
	Punto(Telefono + FVector(128.f, 0.f, 392.f), -FVector::ForwardVector, 2.4f, TEXT("solleva la cornetta"), true);

	// Lui. Il corpo e fermo, la testa e le braccia no.
	Corpo = Pezzo(TEXT("banco_elia_corpo"), Base, -90.f);
	Testa = Pezzo(TEXT("banco_elia_testa"), Base, -90.f);
	Destro = Pezzo(TEXT("banco_elia_destro"), Base, -90.f);
	Sinistro = Pezzo(TEXT("banco_elia_sinistro"), Base, -90.f);
	for (AStaticMeshActor* A : { Corpo.Get(), Testa.Get(), Destro.Get(), Sinistro.Get() }) { if (A) { A->SetActorScale3D(FVector(Scala)); } }

	Lampade.Add(Faro(FVector(4100.f, -700.f, 1240.f), FVector(3950.f, -50.f, 0.f), Calda, 3000.f, 62.f, 3600.f, 1.f));
	Lampade.Add(Faro(FVector(900.f, -950.f, 1700.f), FVector(1350.f, -50.f, 0.f), Calda, 3000.f, 38.f, 3800.f, 1.f));
	Lampade.Add(Faro(FVector(5200.f, 300.f, 1600.f), FVector(5350.f, -150.f, 0.f), Calda, 2400.f, 50.f, 3200.f, 1.f));
	Faro(FVector(2500.f, -700.f, 900.f), FVector(2700.f, 1050.f, 2350.f), FLinearColor(1.f, 0.86f, 0.68f), 9000.f, 44.f, 5200.f, 0.f);
	Chiarore(FVector(2700.f, 2500.f, 2700.f), Fredda, 300.f, 2600.f);
	Chiarore(FVector(3190.f, -200.f, AltoCatalogo + 330.f), Calda, 26.f, 1100.f);
	Chiarore(FVector(2100.f, 250.f, 420.f), Calda, 22.f, 1000.f);
	Chiarore(Custodia + FVector(-420.f, 560.f, 260.f), Calda, 16.f, 620.f);
	// Un filo di luce fredda di taglio: fa leggere venature e graffi.
	Faro(FVector(250.f, 1500.f, 620.f), FVector(1500.f, -400.f, 0.f), Fredda, 2600.f, 48.f, 3600.f, 0.f);
}

// L'ombra e Elia, osso per osso, sei secondi fa.
void ABancoGameMode::AggiornaOmbra(float Delta)
{
	AEliaCharacter* Lui = Elia();
	USkeletalMeshComponent* Suo = Lui->GetMesh();
	const float Ora = GetWorld()->GetTimeSeconds();
	if (!Eco)
	{
		if (!Suo->GetSkeletalMeshAsset()) { return; }
		AActor* Portatore = GetWorld()->SpawnActor<AActor>();
		Eco = NewObject<UPoseableMeshComponent>(Portatore);
		Portatore->SetRootComponent(Eco);
		Eco->SetSkinnedAssetAndUpdate(Suo->GetSkeletalMeshAsset());
		Eco->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Nero = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Motore/Sala/MI_nylon.MI_nylon"), nullptr, LOAD_NoWarn | LOAD_Quiet)) { for (int32 i = 0; i < Eco->GetNumMaterials(); ++i) { Eco->SetMaterial(i, Nero); } }
		Eco->RegisterComponent();
		Eco->SetVisibility(false);
	}
	Registra -= Delta;
	if (Registra <= 0.f)
	{
		Registra = 1.f / 30.f;
		FPasso& P = Passi.AddDefaulted_GetRef();
		P.Quando = Ora;
		P.Dove = Suo->GetComponentTransform();
		P.Passo = Lui->InTrasporto() ? 0.f : Lui->GetVelocity().Size2D();
		P.Ossa = Suo->GetBoneSpaceTransforms();
	}
	while (Passi.Num() > 1 && Passi[1].Quando <= Ora - Ritardo) { Passi.RemoveAt(0, EAllowShrinking::No); }
	if (!Passi.Num() || Passi[0].Quando > Ora - Ritardo) { return; }
	const FPasso& P = Passi[0];
	Eco->SetVisibility(!InPassaggio() && !bOmbraSotto);
	Eco->SetWorldTransform(P.Dove);
	if (Eco->BoneSpaceTransforms.Num() == P.Ossa.Num()) { Eco->BoneSpaceTransforms = P.Ossa; Eco->MarkRefreshTransformDirty(); }
	DoveOmbra = P.Dove.GetLocation() + FVector(0.f, 0.f, 90.f);
	PassoOmbra = P.Passo;
	if (PassoOmbra > 80.f && FMath::FRand() < 5.f * Delta) { Effetti->Sbuffo(DoveOmbra - FVector(0.f, 0.f, 70.f), FVector(0.f, 0.f, 25.f), 22.f, 1.f, 0.12f); }
}

bool ABancoGameMode::Preme(const FVector& Dove, float Raggio) const
{
	auto Sopra = [&](const FVector& P) { return FVector::Dist2D(P, Dove) < Raggio && FMath::Abs(P.Z - 90.f - Dove.Z) < 70.f; };
	return Sopra(Elia()->GetActorLocation()) || Sopra(DoveOmbra);
}

void ABancoGameMode::AggiornaCustodia(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	int32 Giu = 0;
	for (int32 k = 0; k < Scatti.Num(); ++k)
	{
		const FVector P = k ? ScattoB : ScattoA;
		const bool bGiu = Aperta > 0.f || Preme(P, 125.f);
		if (bGiu) { ++Giu; }
		if (Scatti[k]) { Scatti[k]->SetActorLocation(P - FVector(0.f, 0.f, bGiu ? 9.f : 0.f)); }
		if (LuciScatti[k]) { LuciScatti[k]->PointLightComponent->SetIntensity(bGiu ? 18.f : 6.f); LuciScatti[k]->PointLightComponent->SetLightColor(bGiu ? FLinearColor(0.45f, 1.f, 0.55f) : Calda); }
	}
	if (Giu > Premuti && S) { S->Suona(TEXT("pulsante"), Elia()->GetActorLocation(), 0.8f, 0.04f, 0.7f); }
	Premuti = Giu;
	if (Aperta <= 0.f && Giu >= 2)
	{
		Aperta = 0.01f;
		if (S) { S->Suona(TEXT("scatto"), Custodia, 1.f, 0.f, 0.6f); }
		Elia()->Scossa(0.4f);
		Adesso(TEXT("La dinamometrica: fagliela vedere"), TEXT("La chiave è nella custodia aperta, a sinistra.|Raggiungi la custodia, accostati alla chiave e tieni premuto E per spingerla verso di lui."));
		Recita({ { 1.f, TEXT("ELIA (davanti): La dinamometrica è nella custodia. Lassù. Faccio a mano, è uguale.") }, { 0.7f, TEXT("ELIA: Non è uguale. Prendila. È lì, prendila!") } });
	}
	if (Aperta > 0.f && Aperta < 1.f) { Aperta = FMath::Min(1.f, Aperta + Delta / 1.6f); }
	if (Coperchio) { Coperchio->SetActorRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(104.f * FMath::InterpEaseInOut(0.f, 1.f, Aperta, 2.f)))); }
}

void ABancoGameMode::AggiornaAltalena(float Delta)
{
	auto Sul = [](const FVector& P, float L) { return FMath::Abs(P.X - Fulcro.X) < 125.f && FMath::Abs(P.Y - Fulcro.Y - L * 420.f) < 140.f && P.Z < 420.f; };
	const FVector Qui = Elia()->GetActorLocation();
	// L'ombra pesa di piu: si porta dietro tre anni.
	const float Voluta = Sul(DoveOmbra, -1.f) ? -1.f : Sul(DoveOmbra, 1.f) ? 1.f : Sul(Qui, -1.f) ? -1.f : Sul(Qui, 1.f) ? 1.f : 0.f;
	const float Prima = Pende;
	Pende = FMath::FInterpConstantTo(Pende, Voluta, Delta, 1.5f);
	if (Prima != Pende && Pende == Voluta && Voluta != 0.f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Fulcro + FVector(0.f, 420.f * Voluta, 0.f), 0.7f, 0.05f, 1.2f); } }
	const float Angolo = FMath::Asin((Perno - 8.f) / 440.f) * Pende; // positivo: scende il capo verso +Y
	if (Righello) { Righello->SetActorRotation(FQuat(FVector::ForwardVector, -Angolo)); }
	for (int32 k = 0; k < Capi.Num(); ++k) { const float L = k ? 1.f : -1.f; if (Capi[k]) { Capi[k]->SetActorLocation(Fulcro + FVector(0.f, L * 420.f, Perno - 6.f - L * 420.f * FMath::Sin(Angolo))); } }
}

void ABancoGameMode::Braccio(AStaticMeshActor* Quale, float Lato, const FVector& Punta)
{
	if (!Quale) { return; }
	const FQuat Gira(FRotator(0.f, -90.f, 0.f));
	const FVector Spalla = Base + Gira.RotateVector(FVector(PernoSpalla.X, Lato * PernoSpalla.Y, PernoSpalla.Z) * Metro);
	const FVector Com = Gira.RotateVector(FVector(Dita.X, Lato * Dita.Y, Dita.Z)), Va = Punta - Spalla;
	const float Lungo = Va.Size() / (Com.Size() * Metro);
	Quale->SetActorLocationAndRotation(Spalla, FQuat::FindBetweenVectors(Com, Va) * Gira);
	Quale->SetActorScale3D(FVector(Scala * FMath::Clamp(Lungo, 0.88f, 1.14f)));
}

// Vede solo cio che si muove. Se la mano prende l'ombra, per un po' resta li: e il momento di passare.
void ABancoGameMode::AggiornaGigante(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const USuoni* S = USuoni::Di(this);
	const float Ora = GetWorld()->GetTimeSeconds();
	const bool bZona = Qui.X > 3640.f && Qui.X < 4830.f && Qui.Z < 300.f && TempoFine < 0.f && !Lui->InTrasporto();
	const float Mio = Lui->StaRiparando() ? 0.f : Lui->GetVelocity().Size2D();
	const bool bOmbraQui = DoveOmbra.X > 3640.f && DoveOmbra.X < 4830.f;
	FVector Voluta(3500.f + 160.f * FMath::Sin(0.7f * Ora), 330.f, 520.f + 50.f * FMath::Sin(1.9f * Ora));
	float Fretta = 2.4f, Rosso = 0.f;
	if (Ciclo <= 0.f)
	{
		// In agguato: la mano segue chi si muove di piu.
		if (bZona && (Mio > 120.f || (bOmbraQui && PassoOmbra > 120.f)))
		{
			Bersaglio = bOmbraQui && PassoOmbra > Mio ? FVector(DoveOmbra.X, DoveOmbra.Y, 25.f) : FVector(Qui.X, Qui.Y, 25.f);
			TempoMira(Delta);
		}
	}
	if (Ciclo > 0.f)
	{
		Ciclo += Delta;
		if (Ciclo < 1.3f)
		{
			// Si alza sopra il bersaglio: c'e il tempo di fermarsi, e lui cambia idea.
			const bool bOmbraDiPiu = bOmbraQui && PassoOmbra > Mio;
			if (bOmbraDiPiu) { Bersaglio = FVector(DoveOmbra.X, DoveOmbra.Y, 25.f); } else if (Mio > 120.f && bZona) { Bersaglio = FVector(Qui.X, Qui.Y, 25.f); }
			Voluta = FVector(Bersaglio.X, Bersaglio.Y, 470.f); Fretta = 6.f; Rosso = Ciclo / 1.3f;
		}
		else if (Ciclo < 3.6f) { Voluta = Bersaglio; Fretta = 16.f; Rosso = 0.5f; }
		else { Ciclo = 0.f; bOmbraSotto = false; Aspetta = 1.1f; }
		if (Ciclo >= 1.55f && Ciclo - Delta < 1.55f)
		{
			if (S) { S->Suona(TEXT("schiacciato"), Bersaglio, 1.f, 0.04f, 0.7f); }
			Lui->Scossa(0.6f);
			for (int32 k = 0; k < 14; ++k) { const float A = 0.449f * k; Effetti->Sbuffo(Bersaglio + FVector(190.f * FMath::Cos(A), 190.f * FMath::Sin(A), 12.f), FVector(150.f * FMath::Cos(A), 150.f * FMath::Sin(A), 40.f), 45.f, 1.1f, 0.3f); }
			bOmbraSotto = bOmbraQui && FVector::Dist2D(DoveOmbra, Bersaglio) < 220.f;
			if (bZona && FVector::Dist2D(Qui, Bersaglio) < 215.f && Mio > 60.f)
			{
				const FVector A(3740.f, -150.f, 100.f);
				Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 420.f), Bersaglio + FVector(0.f, 0.f, 100.f), 1.7f, TEXT("gancio"));
				if (++Colpi == 1) { Di(TEXT("ELIA (davanti): Una falena."), 1.8f); Consiglia(TEXT("Vede solo chi si muove: fermati, e lascia che insegua l'ombra"), 8.f); }
			}
			else if (bOmbraSotto && Colpi < 9) { Colpi = 9; Di(TEXT("ELIA (davanti): Presa. No."), 1.2f); }
		}
	}
	Mano = FMath::VInterpTo(Mano, Voluta, Delta, Fretta);
	Braccio(Destro, 1.f, Mano);
	const bool bLavora = Ora - FMath::FloorToFloat(Ora / 6.f) * 6.f < 4.f;
	Braccio(Sinistro, -1.f, FVector(1900.f + (bLavora ? 60.f * FMath::Sin(4.2f * Ora) : 0.f), 420.f, 330.f + 60.f * FMath::Sin(0.8f * Ora)));
	if (Avviso) { Avviso->SetActorLocation(Bersaglio + FVector(0.f, 0.f, 70.f)); Avviso->PointLightComponent->SetIntensity(26.f * Rosso); }

	// La testa segue la mano, il telefono, o chi si muove. Mai Elia: non puo vederlo davvero.
	const FQuat Gira(FRotator(0.f, -90.f, 0.f));
	const FVector Collo = Base + Gira.RotateVector(PernoTesta * Metro);
	const FVector Guarda = TempoFine >= 0.f && TempoFine < 9.f ? Telefono + FVector(0.f, 0.f, 200.f) : bRisponde && Squillo < 1.2f ? Telefono : Mano;
	const FVector Avanti = Gira.RotateVector(FVector(0.83f, 0.f, -0.56f));
	FQuat Volta = FQuat::FindBetweenVectors(Avanti, Guarda - Collo - FVector(0.f, 0.f, 300.f));
	const float Quanto = Volta.GetAngle(), Tetto = FMath::DegreesToRadians(42.f);
	if (Quanto > Tetto) { Volta = FQuat::Slerp(FQuat::Identity, Volta, Tetto / Quanto); }
	Sguardo = FMath::QInterpTo(Sguardo, Volta, Delta, 2.2f);
	const float Respiro = 5.f * FMath::Sin(1.4f * Ora);
	if (Testa) { Testa->SetActorLocationAndRotation(Collo + FVector(0.f, 0.f, Respiro), Sguardo * Gira); }
	if (Corpo) { Corpo->SetActorScale3D(FVector(Scala * (1.f + 0.002f * FMath::Sin(1.4f * Ora)), Scala, Scala)); }
}

void ABancoGameMode::TempoMira(float Delta)
{
	Aspetta -= Delta;
	if (Aspetta <= 0.f) { Ciclo = 0.001f; Aspetta = 1.1f; }
}

void ABancoGameMode::AggiornaTelefono(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	if (TempoFine < 0.f && (bRisponde || Lui->GetActorLocation().X > 3700.f))
	{
		Squillo += Delta;
		if (Squillo > 3.2f) { Squillo = 0.f; if (S) { S->Suona(TEXT("squillo"), Telefono + FVector(0.f, 0.f, 200.f), 1.f, 0.f, 0.8f); } if (Cornetta) { Effetti->Sbuffo(Telefono + FVector(-300.f, 0.f, 170.f), FVector(0.f, 0.f, 40.f), 26.f, 0.8f, 0.1f); } }
		if (Cornetta) { Cornetta->SetActorLocation(Telefono + FVector(270.f, 0.f, 400.f + (Squillo < 0.95f ? 2.5f * FMath::Abs(FMath::Sin(70.f * Squillo)) : 0.f))); }
		if (!bRisponde && Lui->GetActorLocation().X > 4500.f) { bRisponde = true; Adesso(TEXT("Rispondi tu"), TEXT("Il telefono squilla in fondo al banco.|Sali sui tasti come su una scala e tieni premuto E davanti alla cornetta.")); Di(TEXT("ELIA (davanti): A quest'ora? Richiameranno."), 2.f); }
	}
	Penombra = FMath::Max(0.f, Penombra - Delta / 3.4f);
	const float Buia = Penombra > 0.f ? (Penombra > 0.8f ? (FMath::Sin(60.f * Penombra) > 0.f ? 0.5f : 0.1f) : FMath::Lerp(1.f, 0.14f, Penombra / 0.8f)) : 1.f;
	const float Intere[] = { 3000.f, 3000.f, 2400.f };
	for (int32 k = 0; k < Lampade.Num(); ++k) { if (Lampade[k]) { Lampade[k]->SpotLightComponent->SetIntensity(Intere[k] * Buia); } }
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	// La cornetta scivola giu dalla forcella e si ferma in piedi, con l'ascolto verso Elia.
	const float A = FMath::SmoothStep(0.2f, 2.2f, TempoFine);
	if (Cornetta)
	{
		const FVector Da = Telefono + FVector(270.f, 0.f, 400.f), Al(Uscita.X + 60.f, Uscita.Y, Uscita.Z + 430.f);
		Cornetta->SetActorLocationAndRotation(FMath::Lerp(Da, Al, A) + FVector(0.f, 0.f, 260.f * FMath::Sin(PI * A)), FQuat::Slerp(FQuat(FRotator(0.f, 90.f, 0.f)), FQuat(FRotator(-90.f, 0.f, 0.f)), A));
	}
	if (Prima < 2.2f && TempoFine >= 2.2f) { if (S) { S->Suona(TEXT("toc"), Uscita, 1.f, 0.f, 0.9f); } Lui->Scossa(0.5f); Chiarore(Uscita + FVector(-170.f, 0.f, 60.f), FLinearColor(1.f, 0.72f, 0.42f), 16.f, 620.f); }
	if (TempoFine > 9.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_plastica"), Uscita + FVector(4.f, 0.f, 0.f), 0.f);
		Adesso(TEXT("La voce viene dalla cornetta"), TEXT("La voce è in fondo al banco, dentro la cornetta.|Infilati in uno dei fori: accostati e tieni premuto E."));
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/c4_abitacolo"));
	}
}

void ABancoGameMode::Riparato(int32 Quale)
{
	if (Quale == 0) { Recita({ { 0.8f, TEXT("VERA: Non può sentirla. È un ricordo.") }, { 0.9f, TEXT("ELIA: Lo so. Fammi provare lo stesso.") } }); Adesso(TEXT("Oltre il catalogo"), TEXT("Oltre il catalogo c'è un righello in bilico.|Resta due secondi sul capo sinistro, poi aspetta sul destro: l'ombra ti solleva.")); }
	else if (Quale == 1) { Penombra = 1.f; if (Filo) { Filo->SetActorScale3D(FVector(1.f, 1.f, 0.6f)); } Di(TEXT("ELIA (davanti): La lampadina. Domani la cambio."), 1.4f); }
	if (Riparati >= 3)
	{
		TempoFine = 0.f;
		Obiettivo.Empty();
		Recita({ { 2.4f, TEXT("VERA: Quella ero io.") }, { 1.f, TEXT("ELIA (davanti): Segno giallo. Finito.") }, { 1.f, TEXT("ELIA: Avrei potuto alzarmi. Erano quattro passi.") } });
	}
	else if (Quale == 2) { Di(TEXT("VERA: Non ancora. C'è altro, su questo banco."), 1.f); }
}

void ABancoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Scatti.Num() || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaOmbra(DeltaSeconds);
	AggiornaCustodia(DeltaSeconds);
	AggiornaAltalena(DeltaSeconds);
	AggiornaGigante(DeltaSeconds);
	AggiornaTelefono(DeltaSeconds);
}
