#include "RaffreddamentoGameMode.h"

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
	// Lungo X: i passaggi attorno ai cilindri, la vaschetta, il manicotto con il termostato.
	constexpr float FineCorridoio = 3600.f;
	constexpr float InizioVasca = 3700.f;
	constexpr float FineVasca = 6100.f;
	constexpr float FineTubo = 7300.f;
	constexpr float Gradino = 460.f;   // il muro che separa i passaggi dalla vaschetta
	constexpr float Pelo = 620.f;      // l'acqua nella vaschetta
	constexpr float AsseTubo = 370.f;
	constexpr float DurataAria = 27.f;
	constexpr float GiroPompa = 7.f;   // un'ondata ogni sette secondi
	constexpr float DuraOnda = 2.6f;
	const FVector Collo(4900.f, 0.f, 1140.f);
	const FVector Colonne[] = { { 520.f, 120.f, 0.f }, { 1700.f, 190.f, 0.f }, { 2760.f, -150.f, 0.f }, { 3420.f, 170.f, 0.f }, { 6420.f, 0.f, 10.f } };
	const FLinearColor Verde(0.20f, 0.80f, 0.55f);
	const FLinearColor Azzurro(0.30f, 0.66f, 1.f);
	const FLinearColor Ambra(1.f, 0.62f, 0.30f);
	const FLinearColor Rosso(1.f, 0.16f, 0.05f);
}

void ARaffreddamentoGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(220.f, 0.f, 100.f)));
}

void ARaffreddamentoGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		SuonoAcqua = S->Ciclo(TEXT("ciclo_acqua"), 0.34f);
		SuonoCorrente = S->Ciclo(TEXT("ciclo_aria"), 0.f);
		SuonoVapore = S->Ciclo(TEXT("ciclo_vapore"), 0.f);
	}
	Adesso(TEXT("Avanza controcorrente"), TEXT("Le bolle sono aria: fermati dentro una colonna per respirare.|Quando senti il brontolio arriva un'ondata: riparati dietro una canna, poi riparti."));
	Recita({ { 2.2f, TEXT("ELIA: Acqua. Gira attorno ai cilindri, e porta via il calore.") }, { 1.f, TEXT("ELIA: L'aria è nelle bolle. Da una colonna all'altra.") } });
}

void ARaffreddamentoGameMode::Costruisci()
{
	// Il corridoio di fonderia, con le schiene di due cilindri: dietro, la corrente non arriva.
	for (int32 k = 0; k < 9; ++k)
	{
		const float X = 200.f + 400.f * k;
		Schiera(TEXT("raffr_fondo"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("raffr_volta"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(k % 2 ? TEXT("raffr_parete_1") : TEXT("raffr_parete_0"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(k % 2 ? TEXT("raffr_parete_0") : TEXT("raffr_parete_1"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 0.f, 0.f)));
	}
	Solido(FVector(FineCorridoio / 2.f, 0.f, -25.f), FVector(FineCorridoio + 200.f, 900.f, 50.f));
	Solido(FVector(FineCorridoio / 2.f, 0.f, 920.f), FVector(FineCorridoio + 200.f, 900.f, 60.f));
	for (const float Lato : { -1.f, 1.f }) { Solido(FVector(FineCorridoio / 2.f, Lato * 425.f, 450.f), FVector(FineCorridoio + 200.f, 80.f, 960.f)); }
	Forma(Cubo, FVector(-50.f, 0.f, 450.f), FVector(80.f, 900.f, 960.f), FLinearColor(0.05f, 0.05f, 0.05f));
	Pezzo(TEXT("varco_alluminio"), FVector(4.f, 0.f, 107.f), 180.f);
	for (const FVector& C : { FVector(1050.f, 540.f, 0.f), FVector(2150.f, -540.f, 0.f) })
	{
		Pezzo(TEXT("raffr_canna"), C);
		Solido(C + FVector(0.f, 0.f, 450.f), FVector(645.f, 645.f, 900.f), 0.f, Tondo);
	}
	Pezzo(TEXT("raffr_ripiano"), FVector(2620.f, 270.f, 215.f));
	Solido(FVector(2620.f, 270.f, 190.f), FVector(330.f, 250.f, 50.f));
	Pezzo(TEXT("raffr_ripiano"), FVector(2980.f, -270.f, 340.f), 180.f);
	Solido(FVector(2980.f, -270.f, 315.f), FVector(330.f, 250.f, 50.f));
	Forma(Cubo, FVector((FineCorridoio + InizioVasca) / 2.f, 0.f, Gradino / 2.f), FVector(InizioVasca - FineCorridoio, 1400.f, Gradino), FLinearColor(0.09f, 0.09f, 0.09f));
	Forma(Cubo, FVector((FineCorridoio + InizioVasca) / 2.f, 0.f, 1130.f), FVector(InizioVasca - FineCorridoio, 1400.f, 470.f), FLinearColor(0.09f, 0.09f, 0.09f));
	for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, FVector((FineCorridoio + InizioVasca) / 2.f, Lato * 560.f, 680.f), FVector(InizioVasca - FineCorridoio, 330.f, 460.f), FLinearColor(0.09f, 0.09f, 0.09f)); }

	// La vaschetta, mezza piena: sopra il pelo si respira, ma dal collo guarda qualcuno.
	for (int32 k = 0; k < 6; ++k)
	{
		const float X = InizioVasca + 200.f + 400.f * k;
		for (const float Giro : { 0.f, 180.f }) { Schiera(TEXT("raffr_vasca"), FTransform(FRotator(0.f, Giro, 0.f), FVector(X, 0.f, 0.f))); }
		Schiera(TEXT("raffr_vasca_volta"), FTransform(FVector(X, 0.f, -1140.f)));
		Schiera(TEXT("raffr_pelo"), FTransform(FVector(X, 0.f, Pelo)));
		if (FMath::Abs(X - Collo.X) > 390.f) { Schiera(TEXT("raffr_vasca_volta"), FTransform(FVector(X, 0.f, 0.f))); }
	}
	Pezzo(TEXT("raffr_collo"), FVector(Collo.X, 0.f, 0.f));
	Tappo = Pezzo(TEXT("raffr_tappo_vasca"), Collo + FVector(0.f, 0.f, 20.f));
	Solido(FVector((InizioVasca + FineVasca) / 2.f, 0.f, -25.f), FVector(FineVasca - InizioVasca + 40.f, 1500.f, 50.f));
	for (const float Lato : { -1.f, 1.f }) { Solido(FVector((InizioVasca + FineVasca) / 2.f, Lato * 700.f, 550.f), FVector(FineVasca - InizioVasca, 80.f, 1200.f)); }

	// Il manicotto. Il fondo e tondo: si cammina su gradini bassi che non si vedono.
	const FLinearColor Bianco(0.55f, 0.55f, 0.52f);
	Forma(Cubo, FVector(FineVasca + 20.f, 0.f, 950.f), FVector(60.f, 1500.f, 430.f), Bianco);
	for (const float Lato : { -1.f, 1.f }) { Forma(Cubo, FVector(FineVasca + 20.f, Lato * 540.f, 370.f), FVector(60.f, 360.f, 760.f), Bianco); }
	for (int32 k = 0; k < 3; ++k) { Schiera(TEXT("raffr_manicotto"), FTransform(FVector(FineVasca + 200.f + 400.f * k, 0.f, AsseTubo))); }
	Pezzo(TEXT("raffr_fascetta"), FVector(FineVasca + 90.f, 0.f, AsseTubo));
	// Da ogni punto della vasca si legge quanto manca: a 88 gradi la valvola si apre.
	Pezzo(TEXT("raffr_termometro"), FVector(FineVasca - 24.f, -535.f, 40.f));
	Mercurio = Pezzo(TEXT("raffr_mercurio"), FVector(FineVasca - 30.f, -535.f, 40.f + 45.f));
	LuceTermometro = Chiarore(FVector(FineVasca - 260.f, -480.f, 420.f), Azzurro, 26.f, 800.f);
	const float Lungo = FineTubo - FineVasca + 260.f, Mezzo = FineVasca + Lungo / 2.f;
	for (const FVector2D& G : { FVector2D(0.f, 12.f), FVector2D(140.f, 36.f), FVector2D(200.f, 70.f), FVector2D(250.f, 108.f), FVector2D(290.f, 150.f) })
	{
		for (const float Lato : { -1.f, 1.f }) { Solido(FVector(Mezzo, Lato * (G.X + 40.f), G.Y - 100.f), FVector(Lungo, G.X > 0.f ? 90.f : 240.f, 200.f)); }
	}
	for (const float Lato : { -1.f, 1.f }) { Solido(FVector(Mezzo, Lato * 385.f, 370.f), FVector(Lungo, 60.f, 800.f)); }
	Solido(FVector(Mezzo, 0.f, 760.f), FVector(Lungo, 800.f, 60.f));
	Pezzo(TEXT("raffr_termostato"), FVector(FineTubo + 60.f, 0.f, AsseTubo));
	Piattello = Pezzo(TEXT("raffr_piattello"), FVector(FineTubo + 60.f, 0.f, AsseTubo));
	Solido(FVector(FineTubo + 90.f, 0.f, 370.f), FVector(40.f, 800.f, 800.f));

	Punto(FVector(1500.f, -366.f, 126.f), FVector::RightVector, 2.6f, TEXT("premi la guarnizione sul tappo"), true);
	Punto(FVector(2980.f, -372.f, 452.f), FVector::RightVector, 3.f, TEXT("stringi la fascetta"), true);
	Punto(FVector(5700.f, 646.f, 126.f), -FVector::RightVector, 2.8f, TEXT("chiudi la crepa"), true);
	Compito(0, TEXT("Chiudi il tappo che perde"), TEXT("È sulla parete di sinistra, dopo la prima canna.|Respira nella seconda colonna di bolle, poi raggiungi la luce rossa a sinistra e tieni premuto E."));
	Compito(1, TEXT("Sali sui ripiani e stringi la fascetta"), TEXT("La fascetta è in alto, a sinistra: qui sotto pesi poco, i salti sono lunghi.|Dal ripiano di destra salta a quello di sinistra, più su: davanti alla luce rossa tieni premuto E."));
	Compito(2, TEXT("Nella vaschetta, chiudi la crepa"), TEXT("Il corridoio finisce contro un muro: dal ripiano della fascetta saltaci sopra, in avanti.|Di là c'è una vasca con l'acqua ferma, piena a metà: si respira in superficie.|La crepa è sulla parete di destra, verso il fondo della vasca: luce rossa, tieni premuto E."));
	for (int32 i = 0; i < 3; ++i)
	{
		AStaticMeshActor* A = Pezzo(i == 1 ? TEXT("guasto_fascetta_gomma") : TEXT("raffr_tappo"), Punti[i], i == 2 ? 90.f : -90.f);
		if (A && i != 1) { A->SetActorLocationAndRotation(Punti[i] - Uscite[i] * 16.f, FRotationMatrix::MakeFromZ(Uscite[i]).Rotator()); }
	}

	// Luce verde che filtra dai fori della volta, chiara nella vaschetta, ambra nel tubo.
	auto Mette = [this](const FVector& Dove, const FLinearColor& C, float Forza, float Raggio) { Luci.Add(Chiarore(Dove, C, Forza, Raggio)); Colori.Add(C); };
	// I fari passano dall'acqua che si muove: la rete di luce corre sul fondo e sulle pareti.
	UMaterialInterface* Onde = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Motore/Sala/MI_caustica.MI_caustica"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	auto Increspa = [Onde](ASpotLight* L) { if (L && Onde) { L->SpotLightComponent->SetLightFunctionMaterial(Onde); } };
	for (int32 k = 0; k < 5; ++k) { Increspa(Faro(FVector(200.f + 800.f * k, 0.f, 1300.f), FVector(260.f + 800.f * k, k % 2 ? 60.f : -60.f, 0.f), Verde, 1150.f, 38.f, 1900.f, 3.f)); }
	for (int32 k = 0; k < 4; ++k) { Mette(FVector(600.f + 900.f * k, 0.f, 420.f), Verde, 15.f, 1200.f); }
	Mette(FVector(4300.f, 0.f, 380.f), Azzurro, 10.f, 1500.f);
	for (const float X : { 4500.f, 5400.f }) { Increspa(Faro(FVector(X, 180.f, 1080.f), FVector(X + 40.f, -40.f, 0.f), Azzurro, 1100.f, 50.f, 1700.f, 1.5f)); }
	Mette(FVector(5500.f, 0.f, 380.f), Azzurro, 10.f, 1500.f);
	Mette(FVector(4900.f, 300.f, 900.f), Azzurro, 14.f, 1300.f);
	Mette(FVector(6500.f, 0.f, 480.f), Ambra, 6.f, 900.f);
	Mette(FVector(7150.f, 0.f, 480.f), Ambra, 9.f, 900.f);

	// Le bolle: cinque colonne, che salgono dal fondo.
	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Motore/Sala/raffr_bolla.raffr_bolla"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		AActor* Portatore = GetWorld()->SpawnActor<AActor>();
		FormeBolle = NewObject<UInstancedStaticMeshComponent>(Portatore);
		FormeBolle->SetStaticMesh(Mesh);
		FormeBolle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FormeBolle->SetCastShadow(false);
		Portatore->SetRootComponent(FormeBolle);
		FormeBolle->RegisterComponent();
		for (int32 i = 0; i < 260; ++i)
		{
			FBolla B;
			B.Colonna = i % UE_ARRAY_COUNT(Colonne);
			B.Sale = FMath::FRand();
			B.Misura = 0.04f + 0.24f * FMath::Pow(FMath::FRand(), 3.f);
			B.Fase = FMath::FRandRange(0.f, 6.28f);
			Bolle.Add(B);
			FormeBolle->AddInstance(FTransform::Identity, true);
		}
	}
}

bool ARaffreddamentoGameMode::SottAcqua(const FVector& Punto) const
{
	return !(Punto.X > FineCorridoio && Punto.X < FineVasca && Punto.Z > Pelo);
}

void ARaffreddamentoGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Recita({ { 0.6f, TEXT("SARA: Bruno, qui c'è un segno giallo. È quello di Elia.") }, { 0.8f, TEXT("BRUNO: L'ha già vista, allora.") }, { 0.8f, TEXT("ELIA: Non la ricordo.") } });
	}
	else if (Quale == 1)
	{
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Punti[1] + FVector(0.f, -200.f, 0.f), 1.f); }
		Elia()->Scossa(0.5f);
		Recita({ { 0.7f, TEXT("ELIA: Ho detto che non la ricordo!") } });
	}
	else
	{
		TempoCaldo = 0.f;
		Recita({ { 0.6f, TEXT("BRUNO: La lancetta sale. Lasciala andare un attimo.") }, { 0.5f, TEXT("ELIA: Un attimo per te.") } });
		// Tre cose da capire, dette subito: la strada e chiusa da una valvola, il caldo la apre, e intanto si aspetta dove c'e aria.
		Adesso(TEXT("Aspetta nel tubo che l'acqua si scaldi"), TEXT("Il tubo è in fondo alla vasca, al centro. Appena dentro ci sono le bolle per respirare.|Una valvola chiude il tubo: si apre da sola quando l'acqua è calda. Non devi premere niente.|Quanto manca lo dice il termometro in fondo alla vasca: quando il rosso arriva a APRE, si passa."));
		Consiglia(TEXT("L'acqua si scalda, e il caldo apre la valvola: aspetta nel tubo in fondo, tra le bolle"), 10.f);
	}
}

void ARaffreddamentoGameMode::AggiornaAcqua(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	UCharacterMovementComponent* Mov = Lui->GetCharacterMovement();
	if (!bMisurato) { bMisurato = true; Passo0 = Mov->MaxWalkSpeed; Salto0 = Mov->JumpZVelocity; Peso0 = Mov->GravityScale; }
	const FVector Qui = Lui->GetActorLocation(), Occhi = Lui->Occhi();
	const bool bCorpo = SottAcqua(Qui), bTesta = SottAcqua(Occhi);
	Mov->GravityScale = bCorpo ? Peso0 * 0.27f : Peso0;
	Mov->JumpZVelocity = bCorpo ? Salto0 * 0.74f : Salto0;
	Mov->MaxWalkSpeed = bCorpo ? Passo0 * 0.68f : Passo0;
	if (bCorpo && !Lui->InTrasporto() && Mov->Velocity.Z < -230.f) { Mov->Velocity.Z = FMath::FInterpTo(Mov->Velocity.Z, -230.f, Delta, 6.f); }

	// La pompa: un'ondata contro chi avanza, preceduta da un brontolio. Dietro le canne non si sente.
	TempoPompa += Delta;
	const float T = FMath::Fmod(TempoPompa, GiroPompa) - (GiroPompa - DuraOnda);
	const bool bOnda = T > 0.f && Qui.X < FineCorridoio;
	const bool bRiparo = (Qui.X < 1050.f && Qui.X > 640.f && Qui.Y > 130.f) || (Qui.X < 2150.f && Qui.X > 1740.f && Qui.Y < -130.f);
	float Voluta = bOnda && !bRiparo ? -FMath::Sin(PI * T / DuraOnda) * (Qui.Z > 270.f ? 0.12f : 1.f) : 0.f; // sui ripiani, vicino al soffitto, la corrente passa sotto
	if (T > -0.9f && T - Delta <= -0.9f && Qui.X < FineCorridoio) { if (S) { S->Suona(TEXT("colpo_pistone"), Qui + FVector(900.f, 0.f, 200.f), 0.5f, 0.05f, 0.5f); } Lui->Scossa(0.2f); }
	// Aperto il termostato, tutto scorre verso il radiatore.
	const float Aperto = FMath::SmoothStep(18.f, 21.f, TempoCaldo);
	if (Aperto > 0.f) { Voluta = 1.5f * Aperto; }
	Spinta = FMath::FInterpTo(Spinta, Voluta, Delta, 4.f);
	const FVector Corre(620.f * Spinta, Aperto > 0.f && Qui.X > InizioVasca ? -0.9f * Qui.Y * Aperto : 0.f, 0.f);
	Lui->SoffiaVento(Corre, Corre * 0.62f);
	if (SuonoCorrente) { SuonoCorrente->SetVolumeMultiplier(0.8f * FMath::Min(1.f, FMath::Abs(Spinta))); SuonoCorrente->SetPitchMultiplier(0.55f); }
	if (SuonoAcqua) { SuonoAcqua->SetVolumeMultiplier(bTesta ? 0.5f : 0.15f); }

	// Il fiato.
	int32 Dentro = -1;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Colonne); ++i) { if (FVector::Dist2D(Qui, Colonne[i]) < 120.f) { Dentro = i; } }
	const float Prima = Aria;
	if (!bTesta || Dentro >= 0 || bUscita || Lui->InTrasporto() || StaRecitando()) { Aria = FMath::Min(1.f, Aria + (bTesta && Dentro < 0 ? 0.f : 1.4f) * Delta); }
	else { Aria -= Delta / DurataAria; }
	if (Dentro >= 0) { UltimaColonna = Dentro; }
	if (Prima < 0.55f && Aria >= 0.55f && S) { S->Suona(TEXT("respiro"), Occhi, 0.8f, 0.05f); }
	if (!InPassaggio()) { Buio = FMath::Clamp((0.32f - Aria) / 0.32f, 0.f, 1.f) * 0.85f; }
	if (Prima >= 0.32f && Aria < 0.32f) { Lui->Scossa(0.3f); Consiglia(TEXT("Respira in una colonna di bolle"), 5.f); }
	if (Aria <= 0.f)
	{
		Aria = 0.35f;
		const FVector C = Colonne[UltimaColonna];
		Riporta(C + FVector(0.f, 0.f, 110.f), (Qui + C) / 2.f + FVector(0.f, 0.f, 260.f), C + FVector(400.f, 0.f, 200.f), 2.f, TEXT("respiro"));
		if (++Affogato == 1) { Di(TEXT("ELIA: Aria. Mi serve aria."), 2.f); }
	}
}

void ARaffreddamentoGameMode::AggiornaBolle(float Delta)
{
	if (!FormeBolle) { return; }
	const float Ora = GetWorld()->GetTimeSeconds(), Bolle_ = FMath::SmoothStep(3.f, 14.f, TempoCaldo);
	for (int32 i = 0; i < Bolle.Num(); ++i)
	{
		FBolla& B = Bolle[i];
		const FVector C = Colonne[B.Colonna];
		const float Alto = B.Colonna == 4 ? 660.f : 880.f;
		B.Sale += Delta * (150.f + 420.f * B.Misura) / Alto;
		if (B.Sale > 1.f) { B.Sale -= 1.f; }
		const float Z = C.Z + Alto * B.Sale, Largo = 24.f + 60.f * B.Sale + 160.f * Bolle_;
		const FVector Dove(C.X + Largo * FMath::Sin(B.Fase + 2.1f * Ora * (0.4f + B.Misura)) + 90.f * Spinta * B.Sale, C.Y + Largo * FMath::Cos(B.Fase * 1.7f + 1.7f * Ora), Z);
		FormeBolle->UpdateInstanceTransform(i, FTransform(FQuat::Identity, Dove, FVector(B.Misura * (0.6f + 0.5f * B.Sale))), true, i == Bolle.Num() - 1, true);
	}
}

// Bruno svita il tappo e controlla il livello: chi sta sopra il pelo dell'acqua, lo vede.
void ARaffreddamentoGameMode::AggiornaBruno(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	if (TempoBruno < 0.f)
	{
		if (Qui.X < 3900.f) { return; }
		TempoBruno = 0.f;
		Di(TEXT("BRUNO: Fammi vedere il livello."), 2.f);
	}
	const float Prima = TempoBruno;
	TempoBruno += Delta;
	const float T = TempoBruno;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	for (const float G : { 1.8f, 2.5f, 3.2f }) { if (Passa(G)) { if (S) { S->Suona(TEXT("svita"), Collo, 1.f, 0.05f, 1.1f); } Lui->Scossa(0.25f); } }
	const float Via = FMath::SmoothStep(24.f, 26.f, T), Apre = FMath::SmoothStep(3.8f, 5.2f, T) * (1.f - Via);
	if (Tappo) { Tappo->SetActorLocationAndRotation(Collo + FVector(1100.f * Apre, 0.f, 20.f + 50.f * FMath::Clamp((T - 1.6f) / 2.f, 0.f, 1.f) * (1.f - Via) + 700.f * Apre), FRotator(0.f, -420.f * FMath::Clamp((T - 1.6f) / 2.f, 0.f, 1.f), 0.f)); }
	if (!Bruno && T > 3.6f)
	{
		Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
		if (Bruno) { Bruno->Accosto = 4.f; }
		Giorno = Faro(Collo + FVector(-160.f, 120.f, 1000.f), FVector(Collo.X, 0.f, 0.f), FLinearColor(0.95f, 0.97f, 1.f), 0.f, 15.f, 3000.f, 4.f);
	}
	if (!Bruno) { return; }
	Giorno->SpotLightComponent->SetIntensity(650.f * Apre);
	Bruno->SetActorHiddenInGame(T < 3.6f || Via >= 1.f);
	const float Scende = FMath::SmoothStep(5.f, 7.f, T) * (1.f - FMath::SmoothStep(22.f, 24.f, T));
	Bruno->Viso = Collo + FVector(-50.f, 0.f, FMath::Lerp(2200.f, 560.f, Scende));
	Bruno->Verso = FRotator(-78.f, 0.f, 0.f);
	Bruno->Chino = 8.f;
	const bool bFuori = !SottAcqua(Lui->Occhi()) && Qui.X > InizioVasca && Qui.X < FineVasca;
	Bruno->Osserva(bFuori ? Lui->Occhi() : FVector(Collo.X + 200.f * FMath::Sin(T), 0.f, Pelo), bFuori);
	if (Passa(8.f)) { Di(TEXT("BRUNO (davanti): Manca acqua. E questa, da dove esce?"), 3.f); }
	if (bFuori && Scende > 0.9f && !bPreso && !Lui->InTrasporto() && FVector::Dist2D(Qui, Collo) < 700.f)
	{
		bPreso = true;
		Di(TEXT("BRUNO (davanti): Oh! C'è qualcosa che galleggia."), 2.5f);
	}
	// Il dito entra solo se ha visto qualcosa: sott'acqua non lo trova.
	const float Dito = bPreso ? FMath::SmoothStep(5.f, 7.f, T) * (1.f - FMath::SmoothStep(22.f, 24.f, T)) : 0.f;
	const FVector Cerca(FMath::Clamp(Qui.X, Collo.X - 300.f, Collo.X + 300.f), FMath::Clamp(Qui.Y, -300.f, 300.f), Pelo + 20.f);
	Bruno->Allunga(FMath::Lerp(Collo + FVector(0.f, 0.f, 600.f), Cerca, Dito), FVector(0.1f, 0.f, -1.f), FMath::Max(0.02f, Dito));
	Bruno->Stringi(0.4f + 0.3f * FMath::Sin(3.f * T), true);
	if (Dito > 0.9f && bFuori && !Lui->InTrasporto() && FVector::Dist(Cerca, Qui) < 110.f)
	{
		Riporta(FVector(3960.f, 0.f, 110.f), Collo + FVector(-300.f, 0.f, -200.f), Collo, 2.2f, TEXT("gancio"));
	}
	if (Passa(22.f)) { Di(TEXT("BRUNO: Vabbè. Richiudi."), 1.5f); }
}

void ARaffreddamentoGameMode::AggiornaTermostato(float Delta)
{
	if (TempoCaldo < 0.f) { return; }
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const float Prima = TempoCaldo;
	TempoCaldo += Delta;
	const float T = TempoCaldo;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	// L'acqua si scalda: il verde vira al rosso, il vapore fischia.
	const float Caldo = FMath::SmoothStep(2.f, 17.f, T) * (1.f - 0.6f * FMath::SmoothStep(20.f, 26.f, T));
	for (int32 i = 0; i < Luci.Num(); ++i) { Luci[i]->PointLightComponent->SetLightColor(FMath::Lerp(Colori[i], Rosso, 0.85f * Caldo)); }
	if (Piattello) { Scalda(Piattello, 0.35f * Caldo); }
	if (SuonoVapore) { SuonoVapore->SetVolumeMultiplier(0.35f * Caldo); }
	const float Apre = FMath::SmoothStep(18.f, 21.f, T);
	if (Piattello) { Piattello->SetActorLocation(FVector(FineTubo + 60.f + 170.f * Apre, 0.f, AsseTubo)); }
	if (Passa(9.f)) { Di(TEXT("ELIA: Il termostato si apre solo col caldo. Ancora un po'."), 2.5f); }
	if (Passa(18.f))
	{
		if (S) { S->Suona(TEXT("scatto"), FVector(FineTubo, 0.f, AsseTubo), 1.f, 0.f, 0.45f); }
		Lui->Scossa(0.8f);
		Adesso(TEXT("La valvola è aperta: vai in fondo al tubo"), TEXT("L'acqua corre tutta da quella parte: lasciati portare.|Il tubo è in fondo alla vasca, al centro. Arriva fino al disco di metallo, accostati e tieni premuto E."));
		Consiglia(TEXT("La valvola si è aperta: la corrente ti porta fuori"), 7.f);
	}
	if (T > 21.f && !bUscita && Lui->GetActorLocation().X > FineTubo - 420.f)
	{
		bUscita = true;
		Recita({ { 0.4f, TEXT("ELIA: Signora, è un rumore da niente. Viaggi tranquilla.") }, { 1.4f, TEXT("ELIA: Così le dissi.") } });
		Varco(FVector(FineTubo + 50.f, 0.f, 125.f), FVector::ForwardVector, TEXT("/Game/Mappe/d3_ventola"));
	}
}

void ARaffreddamentoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Luci.Num() || !Lui) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	// Il termometro: sale mentre l'acqua si scalda, e la luce passa dal freddo al caldo.
	const float Caldo_ = FMath::Clamp(TempoCaldo / 18.f, 0.f, 1.f), Gradi = FMath::Lerp(34.f, 88.f, Caldo_) + (TempoCaldo > 18.f ? FMath::Min(8.f, TempoCaldo - 18.f) : 0.f);
	if (Mercurio) { Mercurio->SetActorScale3D(FVector(1.f, 1.f, FMath::Max(0.1f, 0.25f + (Gradi - 20.f) * 0.052f + 0.02f * Caldo_ * FMath::Sin(9.f * GetWorld()->GetTimeSeconds())))); }
	if (LuceTermometro) { LuceTermometro->PointLightComponent->SetLightColor(FMath::Lerp(Azzurro, FLinearColor(1.f, 0.42f, 0.12f), Caldo_)); }
	AggiornaAcqua(DeltaSeconds);
	AggiornaBolle(DeltaSeconds);
	AggiornaBruno(DeltaSeconds);
	AggiornaTermostato(DeltaSeconds);
}
