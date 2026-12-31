#include "FreniGameMode.h"

#include "Components/PointLightComponent.h"
#include "EffettiSala.h"
#include "EliaCharacter.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Tratto = 800.f;     // un pezzo di disco
	constexpr float Avviso = 1.5f;      // il piede si muove prima di premere: si fa in tempo a salire
	constexpr float Frenata = 2.4f;
	constexpr float Passo = 3.4f;       // un colpo di scarpa: segue, cade, resta, si alza
	const FVector Bracci[] = { FVector(900.f, 240.f, 0.f), FVector(1900.f, -240.f, 0.f), FVector(2900.f, 240.f, 0.f), FVector(3900.f, -240.f, 0.f), FVector(4900.f, 240.f, 0.f) };
	const FVector Arrivo(5700.f, 0.f, 0.f);
	const FVector Uscita(5700.f, -742.f, 148.f);
	const FLinearColor Calda(1.f, 0.74f, 0.44f);
	const FLinearColor Giorno(0.72f, 0.84f, 1.f);
	const FLinearColor Brace(1.f, 0.22f, 0.04f);
}

void AFreniGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, -8.f, 0.f), FVector(830.f, 220.f, 140.f)));
}

void AFreniGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_motore"), 0.22f); S->Ciclo(TEXT("ciclo_aria"), 0.4f); }
	Adesso(TEXT("Guarda il disco"), TEXT("Il disco gira verso la pinza e ti trascina con sé.|I bracci di metallo ai lati sono fermi: lì non scotta e non si muove niente."));
	Consiglia(TEXT("Quando frena il disco scotta: aspetta sui bracci fermi"), 10.f);
	Recita({ { 1.8f, TEXT("ELIA: La ruota davanti. Ogni volta che frena, passa tutto da qui.") }, { 1.6f, TEXT("VERA: Guarda il suo piede. Te lo dice prima.") } });
}

void AFreniGameMode::Costruisci()
{
	for (int32 k = 0; k < 10; ++k)
	{
		Dischi.Add(Pezzo(TEXT("freni_disco"), FVector(Tratto * k, 0.f, 0.f)));
		Schiera(TEXT("freni_riparo"), FTransform(FVector(Tratto * k, -760.f, 0.f)));
	}
	Solido(FVector(3600.f, 0.f, -50.f), FVector(8000.f, 940.f, 100.f));
	Solido(FVector(3600.f, -790.f, 400.f), FVector(8000.f, 60.f, 1500.f));
	Pezzo(TEXT("freni_pinza"), FVector(100.f, 0.f, 0.f));

	// I bracci fermi escono dai lati, uno di qua e uno di la.
	for (const FVector& B : Bracci)
	{
		const float Lato = B.Y > 0.f ? 1.f : -1.f;
		Pezzo(TEXT("freni_isola"), B, Lato > 0.f ? 180.f : 0.f);
		Solido(B + FVector(0.f, 0.f, 15.f), FVector(300.f, 300.f, 52.f));
		Solido(B + FVector(0.f, Lato * 360.f, 12.f), FVector(150.f, 500.f, 50.f));
		Chiarore(B + FVector(0.f, 0.f, 420.f), Calda, 30.f, 1000.f);
	}
	// L'arrivo: tre bracci affiancati, fino al riparo di lamiera dove si esce.
	Pezzo(TEXT("freni_isola"), Arrivo, 180.f);
	for (const float Y : { -300.f, -600.f }) { Pezzo(TEXT("freni_isola"), Arrivo + FVector(0.f, Y, 0.f), 90.f); }
	Solido(Arrivo + FVector(0.f, -300.f, 15.f), FVector(300.f, 900.f, 52.f));
	Chiarore(Arrivo + FVector(-60.f, -250.f, 430.f), Calda, 40.f, 1200.f);

	Pezzo(TEXT("freni_spurgo"), FVector(985.f, 235.f, 41.f));
	Solido(FVector(985.f, 235.f, 150.f), FVector(90.f, 80.f, 220.f));
	Punto(FVector(985.f, 330.f, 165.f), FVector::RightVector, 2.8f, TEXT("chiudi lo spurgo"), true);
	Sasso = Pezzo(TEXT("freni_sasso"), FVector(2985.f, 240.f, 30.f), 25.f);
	Punto(FVector(2890.f, 240.f, 150.f), -FVector::ForwardVector, 3.f, TEXT("strappa il sasso"), true);
	Pezzo(TEXT("freni_pistone"), FVector(5835.f, 0.f, 41.f));
	Solido(FVector(5880.f, 0.f, 170.f), FVector(70.f, 300.f, 260.f));
	Punto(FVector(5785.f, 0.f, 166.f), -FVector::ForwardVector, 3.2f, TEXT("rimetti in sede il pistoncino"), true);
	Aria(EAria::Braci, 0.9f);
	Aria(EAria::Vapore, 0.6f);
	Compito(0, TEXT("Chiudi lo spurgo"), TEXT("È proprio accanto a te, sul primo braccio.|Accostati alla vite che sfiata, a destra, e tieni premuto E."));
	Compito(1, TEXT("Strappa il sasso dal braccio di destra"), TEXT("Risali il disco, un braccio alla volta: destra, sinistra, destra.|Quando il pedale arretra Bruno sta per frenare: sali su un braccio e aspetta. Il sasso è sul terzo."));
	Compito(2, TEXT("Rimetti in sede il pistoncino"), TEXT("È in fondo, sotto il pedale.|La scarpa di Bruno scende dalla tua parte: passa dall'altra metà del disco, poi sull'ultimo braccio tieni premuto E."));
	Sbarra(0, FVector(1190.f, 0.f, 340.f), FVector(50.f, 1000.f, 640.f), TEXT("lo spurgo sfiata: prima chiudilo"));
	Sbarra(1, FVector(3190.f, 0.f, 340.f), FVector(50.f, 1000.f, 640.f), TEXT("prima il sasso, sul braccio di destra"), true);

	Pedale = Pezzo(TEXT("freni_pedale"), FVector(6400.f, 0.f, 600.f));
	Scarpa = Pezzo(TEXT("freni_scarpa"), Suola);
	Cerchio = Pezzo(TEXT("freni_cerchio"), FVector(3200.f, 1750.f, 400.f));

	// La luce del giorno entra tra le razze che girano, e le loro ombre corrono sul disco.
	for (const float X : { 1700.f, 4300.f }) { Faro(FVector(X + 300.f, 3300.f, 1900.f), FVector(X, 0.f, 0.f), Giorno, 26000.f, 40.f, 6500.f, 0.8f); }
	Faro(FVector(4700.f, -500.f, 1900.f), FVector(5950.f, 0.f, 900.f), Calda, 14000.f, 38.f, 3600.f, 0.3f);
	Faro(FVector(1400.f, 0.f, 1000.f), FVector(0.f, 0.f, 250.f), Calda, 7000.f, 44.f, 2600.f, 0.4f);
	for (int32 k = 0; k < 6; ++k) { Braci.Add(Chiarore(FVector(500.f + 1100.f * k, 0.f, 130.f), Brace, 0.f, 900.f)); }
}

// Il ritmo: corre, il piede avvisa, frena. Mentre il piede cerca altrove, nessuno frena.
void AFreniGameMode::AggiornaFrenata(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	const float Corsa = 8.f - 0.8f * Riparati;
	const float Prima = Ciclo;
	const bool bCerca = TempoCerca >= 0.f, bFermo = TempoFine >= 0.f;
	if (bCerca || bFermo) { Ciclo = 0.f; } else { Ciclo += Delta; }
	const bool bFrena = Ciclo > Corsa;
	if (Prima <= Corsa - Avviso && Ciclo > Corsa - Avviso && S) { S->Suona(TEXT("molla"), Elia()->GetActorLocation() + FVector(500.f, 0.f, 400.f), 0.9f, 0.f, 0.5f); }
	if (Prima <= Corsa && bFrena)
	{
		if (S) { S->Suona(TEXT("stridio"), Elia()->GetActorLocation() + FVector(-350.f, 0.f, 100.f), 0.8f, 0.f, 0.8f); }
		Elia()->Scossa(0.45f);
	}
	if (Ciclo > Corsa + Frenata) { Ciclo = 0.f; }
	Premuto = FMath::FInterpTo(Premuto, bFrena ? 1.f : Ciclo > Corsa - Avviso ? -0.35f : 0.f, Delta, bFrena ? 9.f : 5.f);
	Velocita = FMath::FInterpTo(Velocita, bFrena || bFermo ? 0.f : 220.f + 45.f * Riparati, Delta, bFrena ? 4.f : 1.4f);
	Calore = FMath::FInterpConstantTo(Calore, bFrena ? 1.f : 0.f, Delta, bFrena ? 1.5f : Riparati ? 0.55f : 0.9f);
	AttesaFaville -= Delta;
	if (bFrena && AttesaFaville <= 0.f) { AttesaFaville = 0.06f; Effetti->Scintille(FVector(130.f, FMath::FRandRange(-420.f, 420.f), 10.f), FVector(0.8f, 0.f, 0.6f), 8); }
}

void AFreniGameMode::AggiornaDisco(float Delta)
{
	Strada += Velocita * Delta;
	const float Scorre = FMath::Fmod(Strada, Tratto), Ora = GetWorld()->GetTimeSeconds();
	for (int32 k = 0; k < Dischi.Num(); ++k)
	{
		if (!Dischi[k]) { continue; }
		Dischi[k]->SetActorLocation(FVector(Tratto * k - Scorre, 0.f, 0.f));
		Scalda(Dischi[k], Calore * Calore);
	}
	for (const TObjectPtr<APointLight>& B : Braci) { if (B) { B->PointLightComponent->SetIntensity(26.f * Calore * Calore * (1.f + 0.12f * FMath::Sin(17.f * Ora + B->GetActorLocation().X))); } }
	if (Cerchio) { Cerchio->SetActorRotation(FQuat(FVector::RightVector, -Strada / 700.f)); }

	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	const float Piedi = Qui.Z - 92.f;
	if (Lui->InTrasporto()) { Scotta = 0.f; return; }
	const bool bSulDisco = Piedi < 20.f && Piedi > -20.f && Lui->GetCharacterMovement()->IsMovingOnGround();
	if (bSulDisco) { Lui->AddActorWorldOffset(FVector(-Velocita * Delta, 0.f, 0.f), true); }
	for (const FVector& B : Bracci) { if (FMath::Abs(Qui.X - B.X) < 150.f && FMath::Abs(Qui.Y - B.Y) < 150.f && Piedi > 30.f && Piedi < 60.f) { Sicuro = B + FVector(-60.f, 0.f, 136.f); } }
	if (FMath::Abs(Qui.X - Arrivo.X) < 150.f && Qui.Y < 150.f && Piedi > 30.f && Piedi < 60.f) { Sicuro = Arrivo + FVector(-60.f, -60.f, 136.f); }

	Scotta = bSulDisco && Calore > 0.6f ? Scotta + Delta : 0.f;
	const FVector Alto = FVector(0.f, 0.f, 420.f), Avanti = Sicuro + FVector(900.f, 0.f, 0.f);
	if (Scotta > 0.3f)
	{
		Effetti->Sbuffo(Qui - FVector(0.f, 0.f, 80.f), FVector(0.f, 0.f, 160.f), 60.f, 1.4f, 0.5f);
		Riporta(Sicuro, (Qui + Sicuro) / 2.f + Alto, Avanti, 1.4f, TEXT("scintille"));
		if (++Bruciature == 2) { Consiglia(TEXT("Se il pedale arretra, sta per frenare: sali su un braccio"), 6.f); }
	}
	else if (Qui.X < 230.f) { Riporta(Sicuro, (Qui + Sicuro) / 2.f + Alto, Avanti, 1.7f, TEXT("schiacciato")); }
	else if (Qui.Z < -160.f) { Riporta(Sicuro, FVector(Sicuro.X, Sicuro.Y, 620.f), Avanti, 1.7f, TEXT("soffio")); }
}

// Il piede di Bruno: sul pedale, oppure a tentoni sul disco, a pestare quello che vibra.
void AFreniGameMode::AggiornaPiede(float Delta)
{
	const USuoni* S = USuoni::Di(this);
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	FVector Voluto(5790.f + 95.f * Premuto, 0.f, 960.f - 45.f * Premuto);
	float Piega = 38.f, Fretta = 9.f;
	if (TempoFine >= 0.f) { Voluto = FVector(5250.f, 0.f, 1500.f); Fretta = 1.2f; }
	if (TempoCerca >= 0.f)
	{
		const float Prima = FMath::Fmod(TempoCerca, Passo);
		TempoCerca += Delta;
		const float P = FMath::Fmod(TempoCerca, Passo);
		const bool bGiu = P > 2.1f && P < 2.8f;
		Piega = P < 1.7f ? 10.f : 0.f;
		// Lo segue dall'alto, poi si ferma e cade: da quel momento si passa dall'altra meta del disco.
		const float Lato = Qui.Y > 0.f ? 225.f : -225.f;
		if (P < 1.6f) { Voluto = FVector(FMath::Clamp(Qui.X + 60.f, 3760.f, 4650.f), Lato, 560.f); Fretta = 3.f; }
		else { Voluto = FVector(Suola.X, Suola.Y > 0.f ? 225.f : -225.f, bGiu ? 44.f : P < 2.1f ? 620.f : 560.f); Fretta = bGiu ? 26.f : 5.f; }
		if (Prima <= 2.2f && P > 2.2f)
		{
			if (S) { S->Suona(TEXT("atterra"), FVector(Suola.X, Suola.Y, 40.f), 1.f, 0.f, 0.4f); }
			Lui->Scossa(0.8f);
			for (const float X : { -500.f, 0.f, 450.f }) { Effetti->Sbuffo(FVector(Suola.X + X, Suola.Y, 20.f), FVector(0.f, Suola.Y > 0.f ? -160.f : 160.f, 60.f), 90.f, 1.3f, 0.35f); }
			++Passi;
		}
		if (P > 2.18f && P < 2.75f && !Lui->InTrasporto() && Qui.X > Suola.X - 700.f && Qui.X < Suola.X + 610.f && FMath::Abs(Qui.Y - Suola.Y) < 255.f)
		{
			Riporta(Sicuro.X > 3000.f ? FVector(2850.f, 240.f, 136.f) : Sicuro, FVector(Qui.X - 300.f, 0.f, 620.f), Suola, 1.5f, TEXT("schiacciato"));
		}
		if (Passi >= 3 && P > 3.1f) { TempoCerca = -1.f; }
	}
	Suola = FMath::VInterpTo(Suola, Voluto, Delta, Fretta);
	Inclina = FMath::FInterpTo(Inclina, Piega, Delta, 6.f);
	if (Scarpa) { Scarpa->SetActorLocationAndRotation(Suola, FRotator(-Inclina, 0.f, 0.f)); }
	if (Pedale) { Pedale->SetActorLocation(FVector(6400.f + 95.f * FMath::Max(Premuto, 0.f), 0.f, 600.f - 45.f * FMath::Max(Premuto, 0.f))); }
}

void AFreniGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Recita({ { 0.6f, TEXT("ELIA: Chiuso. Niente aria nel tubo.") }, { 1.8f, TEXT("BRUNO: Senti che pedale. Duro, bello pieno.") } });
	}
	else if (Quale == 1)
	{
		if (Sasso) { Sasso->SetActorHiddenInGame(true); }
		Effetti->Scintille(FVector(2985.f, 240.f, 70.f), FVector::UpVector, 26);
		TempoCerca = 0.f;
		Passi = 0;
		Consiglia(TEXT("La scarpa scende dalla tua parte: passa dall'altra metà"), 7.f);
		Recita({ { 0.5f, TEXT("BRUNO: Cos'è che vibra, qui sotto?") }, { 5.f, TEXT("SARA: Guarda la strada, non i piedi.") } });
	}
	if (Riparati >= 3)
	{
		// Il piede si alza e il disco rallenta: per un momento si sente solo il vento.
		TempoFine = 0.f;
		TempoCerca = -1.f;
		Obiettivo.Empty();
		Recita({ { 3.2f, TEXT("ELIA: I freni sono sani. Non erano loro. Non sono mai stati loro.") }, { 1.6f, TEXT("VERA: Finché il motore gira, frena. È quando si spegne…") },
			{ 1.f, TEXT("ELIA: …che i freni diventano di pietra. Lo so. Lo sapevo.") }, { 2.f, TEXT("BRUNO: Prendiamo la statale, così la tiro un po'.") } });
	}
}

void AFreniGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	TempoFine += Delta;
	if (TempoFine > 9.f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_gomma"), Uscita, -90.f);
		Chiarore(Uscita + FVector(0.f, 170.f, 70.f), Giorno, 16.f, 560.f);
		Adesso(TEXT("Su per il passaruota, verso il parabrezza"), TEXT("Nel riparo di lamiera, a sinistra dell'ultimo braccio, c'è un passaggio.|Cammina sui bracci affiancati verso la lamiera, accostati al bordo e tieni premuto E."));
		Varco(Uscita, -FVector::RightVector, TEXT("/Game/Mappe/d5_sospensioni"));
	}
}

void AFreniGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Dischi.Num() || !Elia()) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	AggiornaFrenata(DeltaSeconds);
	AggiornaDisco(DeltaSeconds);
	AggiornaPiede(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
