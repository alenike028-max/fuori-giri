#include "ParabrezzaGameMode.h"

#include "Components/InstancedStaticMeshComponent.h"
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
	constexpr float Pendenza = 24.f;
	constexpr float Lunga = 2280.f;      // fin dove arriva la spazzola
	constexpr float Basso = 6.f, Alto = 96.f;
	constexpr int32 Spicchi = 12;
	constexpr float AltaPioggia = 700.f;
	const float Perni[] = { 2300.f, -100.f };
	const FVector Traverso(0.f, -1.f, 0.f); // da che parte sono stese le spazzole a riposo: si guida a sinistra
	constexpr float Guida = 1350.f;       // dove siede chi guida; l'altro sedile sta dall'altra parte
	const FLinearColor Nuvole(0.62f, 0.74f, 0.92f);
	const FLinearColor Quadro(1.f, 0.72f, 0.42f);
	const FLinearColor Sodio(1.f, 0.62f, 0.26f);
	const FVector Uscita(52.f, -620.f, 107.f); // sotto il bordo del cofano: da li si torna nel motore

	const FVector Su = FRotator(Pendenza, 0.f, 0.f).Vector();
	const FVector Fuori = FRotator(Pendenza + 90.f, 0.f, 0.f).Vector();
	/** Un punto del vetro: quanto in su, quanto di lato, quanto staccato. */
	FVector Vetro(float S, float Y, float H = 0.f) { return FVector(600.f, Y, 0.f) + Su * S + Fuori * H; }
	FRotator SulVetro(float Gradi)
	{
		const FVector Asse = Traverso * FMath::Cos(FMath::DegreesToRadians(Gradi)) + Su * FMath::Sin(FMath::DegreesToRadians(Gradi));
		return FRotationMatrix::MakeFromXZ(Asse, Fuori).Rotator();
	}
	struct FAppiglio { float S, Y, Mezzo; };
	// Dove si sta in piedi: accanto al rametto, in alto a destra, e davanti a Sara, in alto al centro. Li le spazzole si fermano.
	const FAppiglio Appigli[] = { { 1700.f, 2120.f, 330.f }, { 1880.f, -130.f, 360.f } };
}

void AParabrezzaGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator(0.f, -30.f, 0.f), FVector(260.f, 2650.f, 100.f)));
}

void AParabrezzaGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this)) { S->Ciclo(TEXT("ciclo_pioggia"), 0.42f); S->Ciclo(TEXT("ciclo_aria"), 0.3f); S->Ciclo(TEXT("ciclo_motore"), 0.14f); }
	Adesso(TEXT("Guarda dove sei"), TEXT("Sei fuori, sotto il parabrezza: l'auto corre e piove.|Dentro ci sono Bruno e Sara. Il primo guasto è vicino a te: cerca la luce rossa."));
	Recita({ { 1.6f, TEXT("ELIA: Fuori. Siamo fuori, sulla statale.") }, { 1.6f, TEXT("VERA: Sul vetro bagnato si scivola. Fatti portare dalla spazzola.") } });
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
		AStaticMeshActor* Braccio = Pezzo(TEXT("vetro_tergi"), Vetro(-40.f, Y, 25.f));
		if (Braccio) { Braccio->SetActorScale3D(FVector(1.f, -1.f, 1.f)); } // allo specchio: la gomma resta dal lato alto
		Spazzole.Add(Braccio);
		for (int32 k = 0; k < Spicchi; ++k)
		{
			AStaticMeshActor* V = Pezzo(TEXT("vetro_velo"), Vetro(-40.f, Y, 1.f));
			if (V) { V->SetActorRotation(SulVetro(Basso + 7.5f * k)); V->SetActorScale3D(FVector(1.f, -1.f, 1.f)); }
			Veli.Add(V);
			Asciutto.Add(99.f);
		}
	}
	for (int32 k = 0; k < 46; ++k)
	{
		Schiera(k % 2 ? TEXT("vetro_gocce_0") : TEXT("vetro_gocce_1"), FTransform(FRotator(Pendenza, 0.f, 0.f), Vetro(Caso.FRandRange(200.f, 2500.f), Caso.FRandRange(-2750.f, 2750.f), 0.5f)));
	}
	for (const FAppiglio& A : Appigli)
	{
		if (AStaticMeshActor* P = Pezzo(TEXT("vetro_adesivo"), Vetro(A.S, A.Y, 2.f))) { P->SetActorRotation(FRotator(Pendenza, 0.f, 0.f)); P->SetActorScale3D(FVector(1.5f, 1.5f, 1.f)); }
		Chiarore(Vetro(A.S, A.Y, 330.f), Nuvole, 26.f, 950.f);
	}
	for (int32 k = 0; k < 2; ++k) { Fanali.Add(Faro(FVector(-9000.f, 0.f, 300.f), Vetro(1200.f, 0.f), FLinearColor(1.f, 0.95f, 0.86f), 0.f, 30.f, 15000.f, 1.f)); }

	Punto(FVector(500.f, Perni[0] + 60.f, 135.f), -FVector::ForwardVector, 2.8f, TEXT("stringi il dado"), true);
	Rametto = Pezzo(TEXT("vetro_rametto"), Vetro(1760.f, 1960.f, 14.f));
	if (Rametto) { Rametto->SetActorRotation(FRotator(Pendenza, -65.f, 0.f)); }
	Punto(Vetro(1690.f, 1990.f) + FVector(0.f, 0.f, 112.f), -FVector::ForwardVector, 3.f, TEXT("strappa il rametto"), true);
	Specchietto = Pezzo(TEXT("vetro_specchio"), Vetro(2420.f, -700.f, 2.f));
	if (Specchietto) { Specchietto->SetActorRotation(FRotator(Pendenza, 0.f, 0.f)); }
	Punto(Vetro(1960.f, -130.f) + FVector(0.f, 0.f, 100.f), -FVector::ForwardVector, 3.2f, TEXT("bussa sul vetro"), true);
	Compito(0, TEXT("Stringi il dado del tergicristallo"), TEXT("Il braccio balla, e la spazzola non parte.|Il dado è alla base del braccio, sulla griglia davanti a te: luce rossa, tieni premuto E."));
	Compito(1, TEXT("Aggrappati alla spazzola e fatti portare su"), TEXT("La spazzola parte dal basso, si ferma un momento in alto a destra, poi torna.|Quando è giù, avvicinati alla gomma e tieni premuto E: non mollare finché non si ferma in alto. Lì il rametto è accanto a te: tieni premuto E di nuovo."));
	Compito(2, TEXT("Raggiungi Sara: prendi l'altra spazzola"), TEXT("Tolto il rametto, si muove anche la seconda spazzola, quella al centro.|Scendi con la prima o lasciati scivolare. Aggrappati alla seconda quando è giù: si ferma in alto, davanti a Sara. Lì tieni premuto E e bussa."));
	Pezzo(TEXT("vetro_spruzzo"), FVector(330.f, 300.f, 0.f));

	Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f);
	if (Bruno) { Bruno->bOccupato = true; Bruno->VersoGomito = FVector(-0.35f, -0.25f, -1.f); } // tiene il volante, con il gomito basso
	Sara = AGigante::Nasci(GetWorld(), TEXT("sara"), 45.f);
	// L'interno dell'auto (Strumenti/crea_interno.py): i pezzi sono gia al loro posto, basta metterli nell'origine. Il sedile serve due volte.
	for (const TCHAR* Nome : { TEXT("vetro_interno_plancia"), TEXT("vetro_interno_volante"), TEXT("vetro_interno_tetto"), TEXT("vetro_interno_fianchi"), TEXT("vetro_interno_dietro") }) { Pezzo(Nome, FVector::ZeroVector); }
	for (const float Y : { -Guida, Guida }) { Pezzo(TEXT("vetro_interno_sedile"), FVector(0.f, Y, 0.f)); }
	// Dentro: la luce del quadro sui visi. Fuori: il cielo grigio, da davanti, che passa sotto il bordo del tetto.
	// Il quadro strumenti li illumina dal basso, sui visi: non sulla camicia.
	Faro(FVector(3080.f, 1880.f, 520.f), FVector(3700.f, Guida, 580.f), Quadro, 120.f, 40.f, 2200.f, 0.f);
	Faro(FVector(3080.f, -1880.f, 480.f), FVector(3700.f, -Guida, 520.f), Quadro, 120.f, 40.f, 2200.f, 0.f);
	Faro(FVector(1200.f, 900.f, 1500.f), FVector(3700.f, Guida, 600.f), Nuvole, 1200.f, 22.f, 4600.f, 0.f);
	Faro(FVector(1200.f, -900.f, 1500.f), FVector(3700.f, -Guida, 540.f), Nuvole, 1200.f, 22.f, 4600.f, 0.f);
	for (const float Y : { 1700.f, -1200.f }) { Faro(FVector(-1300.f, Y, 2600.f), Vetro(1100.f, Y), Nuvole, 11000.f, 56.f, 6000.f, 0.15f); }
	for (const float Y : { 1900.f, 400.f, -1100.f }) { Chiarore(FVector(430.f, Y, 460.f), Nuvole, 46.f, 1500.f); } // i bracci e le gomme si devono vedere
	Chiarore(FVector(3300.f, 0.f, 1000.f), Nuvole, 160.f, 3200.f);

	// Gli abeti lungo la strada, lontani e grandi, che scorrono.
	for (int32 k = 0; k < 22; ++k)
	{
		AStaticMeshActor* A = Pezzo(*FString::Printf(TEXT("vero_abete%d"), k % 4), FVector(-14000.f + 1700.f * k, (k % 2 ? 1.f : -1.f) * Caso.FRandRange(7500.f, 13000.f), -1500.f), Caso.FRandRange(0.f, 360.f));
		if (A) { A->SetActorScale3D(FVector(Caso.FRandRange(58.f, 90.f))); }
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
	const bool bMetti = TempoFine >= 0.f;
	bool bMuove_[2] = { false, false };
	for (int32 w = 0; w < 2; ++w)
	{
		const float Prima = Angoli[w];
		const bool bViva = Riparati > w; // la prima dopo il dado, la seconda dopo il rametto
		if (Soste[w] > 0.f) { Soste[w] -= Delta; }
		else if (bViva && !(bMetti && Angoli[w] <= Basso + 0.1f))
		{
			// Porta qualcuno: va un poco piu piano.
			Angoli[w] = FMath::Clamp(Angoli[w] + Versi[w] * (Preso == w ? 27.f : 34.f) * Delta, Basso, Alto);
			if (Angoli[w] >= Alto || Angoli[w] <= Basso)
			{
				Versi[w] = Angoli[w] >= Alto ? -1.f : 1.f;
				Soste[w] = Angoli[w] >= Alto ? 3.2f : 2.6f;
				if (S) { S->Suona(TEXT("toc"), Vetro(200.f, Perni[w]), 0.7f, 0.f, 0.5f); }
			}
			else if (FMath::IsNearlyEqual(Prima, Versi[w] > 0.f ? Basso : Alto, 0.01f) && S) { S->Suona(TEXT("soffio"), Vetro(900.f, Qui.Y), 0.7f, 0.f, 0.6f); }
		}
		bMuove_[w] = !FMath::IsNearlyEqual(Prima, Angoli[w], 0.001f);
	}
	for (int32 w = 0; w < UE_ARRAY_COUNT(Perni); ++w)
	{
		const float Angolo = Angoli[w];
		const bool bMuove = bMuove_[w];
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
		const FVector Asse = Traverso * FMath::Cos(A) + Su * FMath::Sin(A);
		const float Lungo = FVector::DotProduct(Da, Asse), Stacco = FVector::DotProduct(Da, Fuori), Largo = FMath::Abs(FVector::DotProduct(Da, FVector::CrossProduct(Fuori, Asse)) - 75.f); // la gomma sta di lato al braccio
		if (bMuove && Preso < 0 && !Lui->InTrasporto() && !Lui->StaRiparando() && Lungo > 250.f && Lungo < Lunga && Largo < 50.f && Stacco < 150.f)
		{
			// Chi non si aggrappa viene spinto giu, sulla griglia: non succede niente, si riprova.
			const FVector Giu(330.f, FMath::Clamp(Qui.Y, -2500.f, 2500.f), 100.f);
			Riporta(Giu, (Qui + Giu) / 2.f + FVector(-150.f, 0.f, 330.f), Vetro(1500.f, Giu.Y), 1.3f, TEXT("schiacciato"));
			if (++Colpi == 1) { Consiglia(TEXT("Tieni premuto E quando ti arriva vicino: ti aggrappi"), 6.f); }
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
	bTiene |= Preso >= 0;
	Scivola = FMath::FInterpTo(Scivola, bTiene || !Lui->GetCharacterMovement()->IsMovingOnGround() ? 0.f : 460.f, Delta, bTiene ? 9.f : 2.2f);
	if (Scivola > 5.f) { Lui->AddActorWorldOffset(-Su * Scivola * Delta + FVector(0.f, 0.f, 1.f), true); }
	if (Qui.Z < -300.f) { Riporta(Sicuro, Sicuro + FVector(0.f, 0.f, 500.f), Vetro(1500.f, Sicuro.Y), 1.6f, TEXT("tuffo")); }
}

void AParabrezzaGameMode::AggiornaPresa(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const FVector Qui = Lui->GetActorLocation();
	auto Asse = [this](int32 w) { const float A = FMath::DegreesToRadians(Angoli[w]); return FVector(Traverso * FMath::Cos(A) + Su * FMath::Sin(A)); };
	const bool bVuole = Lui->StaRiparando() && InRiparazione < 0 && !Lui->InTrasporto() && !InPassaggio() && TempoFine < 0.f;
	if (Preso < 0)
	{
		for (int32 w = 0; w < 2; ++w)
		{
			if (Riparati <= w) { continue; }
			const FVector Da = Qui - Vetro(-40.f, Perni[w]), A = Asse(w);
			const float Lungo = FVector::DotProduct(Da, A), Largo = FMath::Abs(FVector::DotProduct(Da, FVector::CrossProduct(Fuori, A)) - 75.f);
			// Ferma in basso sta quasi due metri sopra il bordo: la si raggiunge con un balzo, basta tenere premuto.
			if (Lungo < 420.f || Lungo > Lunga + 60.f || Largo > (Soste[w] > 0.f ? 380.f : 230.f) || FVector::DotProduct(Da, Fuori) > 300.f) { continue; }
			if (Suggerimento.IsEmpty()) { Suggerimento = TEXT("tieni premuto E: aggrappati"); }
			if (bVuole) { Preso = w; LungoPresa = FMath::Clamp(Lungo, 700.f, Lunga - 180.f); if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("gancio"), Qui, 0.8f, 0.05f, 1.1f); } break; }
		}
	}
	if (Preso < 0) { return; }
	if (!bVuole) { Preso = -1; Lui->Appendi(nullptr); return; }
	// Verso l'alto si va in punta: piu lontano dal perno si arriva piu su.
	LungoPresa = FMath::FInterpConstantTo(LungoPresa, 1820.f, Delta, 260.f);
	const FVector A = Asse(Preso), Lato = FVector::CrossProduct(Fuori, A);
	const FVector Presa = Vetro(-40.f, Perni[Preso], 116.f) + A * LungoPresa + Lato * 78.f;
	Lui->Appendi(&Presa, -Lato);
	Lui->Scossa(0.05f);
	if (FMath::FRand() < 16.f * Delta) { Effetti->Sbuffo(Presa - Fuori * 90.f + A * FMath::FRandRange(-260.f, 260.f), -Lato * Versi[Preso] * 160.f + FVector(0.f, 0.f, 120.f), 34.f, 0.6f, 0.4f); } // gli spruzzi della gomma
	if (!bPortato && Angoli[Preso] > 40.f) { bPortato = true; Di(TEXT("ELIA: Tieni. Tieni, tieni."), 1.6f); }
	Suggerimento = Angoli[Preso] >= Alto - 0.5f ? TEXT("lascia E") : TEXT("tieni");
}

// Le auto che vengono incontro: due fari crescono, spazzano il vetro bagnato, e se ne vanno.
void AParabrezzaGameMode::AggiornaFanali(float Delta)
{
	TempoFanali += Delta;
	const float T = FMath::Fmod(TempoFanali, 9.5f), U = T / 2.4f;
	const bool bGalleria = TempoFine > 2.f;
	for (int32 k = 0; k < Fanali.Num(); ++k)
	{
		if (!Fanali[k]) { continue; }
		const FVector Da(FMath::Lerp(-13000.f, -900.f, FMath::Min(U * U, 1.f)), 2600.f + 1400.f * U - 520.f * k, 260.f);
		Fanali[k]->SetActorLocationAndRotation(Da, (Vetro(1200.f, FMath::Lerp(400.f, 2600.f, U)) - Da).Rotation());
		Fanali[k]->SpotLightComponent->SetIntensity(U < 1.f && !bGalleria ? 26000.f * FMath::SmoothStep(0.f, 0.5f, U) : 0.f);
	}
	if (T < Delta && !bGalleria) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), FVector(-1200.f, 3500.f, 400.f), 0.9f, 0.05f, 0.42f); } }
}

// Bruno lava il vetro: tre getti, ognuno dove Elia stava un attimo prima.
void AParabrezzaGameMode::AggiornaSpruzzo(float Delta)
{
	if (TempoSpruzzo < 0.f) { return; }
	const float Prima = FMath::Fmod(TempoSpruzzo, 2.8f);
	TempoSpruzzo += Delta;
	const float P = FMath::Fmod(TempoSpruzzo, 2.8f);
	const FVector Ugello(365.f, 300.f, 60.f);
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
		Bruno->Viso = FVector(3700.f, Guida, 560.f + 6.f * FMath::Sin(1.7f * Ora));
		Bruno->Verso = FRotator(0.f, 180.f, 0.f);
		Bruno->Osserva(bCerca ? Occhi : FVector(-9000.f, 900.f, 900.f), bCerca);
		Bruno->Allunga(FVector(2317.f, 492.f, -696.f), FVector(-0.96f, 0.1f, -0.26f), 1.f, FVector(-0.4f, 0.3f, 0.87f)); // impugna la corona di lato, lontano dal viso
		Bruno->Stringi(0.8f);
	}
	if (Sara)
	{
		const bool bVede = Riparati > 0;
		const bool bCentro = Riparati >= 2 && Occhi.Z > 520.f && FMath::Abs(Occhi.Y + 130.f) < 700.f; // Elia e arrivato davanti a lei
		const float Vicina = TempoFine >= 0.f ? 1.f : bCentro ? 0.8f : bVede ? 0.4f : 0.f;
		Sara->Viso = FMath::VInterpTo(Sara->Viso, FVector(3700.f - 640.f * Vicina, FMath::Lerp(-Guida, -110.f, bCentro || TempoFine >= 0.f ? 1.f : 0.f), 480.f + 420.f * (Vicina > 0.7f ? 1.f : 0.15f * Vicina) + 6.f * FMath::Sin(1.3f * Ora)), Delta, 1.7f);
		Sara->Verso = FRotator(4.f * Vicina, 180.f, 0.f);
		Sara->Piega = -7.f * Vicina;
		Sara->Osserva(bVede ? Occhi : FVector(-4000.f, -5000.f, 500.f), bVede);
		// Il palmo dall'altra parte del vetro, contro quello di Elia.
		const float Appoggia = TempoFine >= 0.f ? FMath::SmoothStep(1.2f, 3.2f, TempoFine) : 0.f;
		Sara->Allunga(Vetro(1960.f, -300.f, FMath::Lerp(-420.f, -95.f, Appoggia)), Fuori, bCentro || TempoFine >= 0.f ? 0.95f : 0.f);
		Sara->Stringi(0.15f);
	}
}

void AParabrezzaGameMode::Riparato(int32 Quale)
{
	if (Quale == 0)
	{
		Recita({ { 0.6f, TEXT("SARA: Lì. Sul vetro. L'hai visto?") }, { 1.2f, TEXT("BRUNO: È una foglia.") } });
	}
	else if (Quale == 1)
	{
		if (Rametto) { Rametto->SetActorHiddenInGame(true); }
		Effetti->Sbuffo(Punti[1], FVector(-300.f, 0.f, 260.f), 60.f, 1.2f, 0.4f);
		TempoSpruzzo = 0.f;
		Consiglia(TEXT("Il getto cade dove sei adesso: spostati"), 6.f);
		Recita({ { 0.4f, TEXT("SARA: Le foglie non si arrampicano, Bruno.") }, { 0.6f, TEXT("BRUNO: Adesso la lavo via.") } });
	}
	else
	{
		TempoFine = 0.f;
		TempoSpruzzo = -1.f;
		Obiettivo.Empty();
		// La galleria: la pioggia smette di colpo e restano le lampade che passano, e due mani contro lo stesso vetro.
		Recita({ { 1.2f, TEXT("SARA (davanti): Tre colpi. Li hai sentiti?") }, { 0.9f, TEXT("SARA (davanti): Ti vedo.") }, { 1.4f, TEXT("ELIA: Il motore, Sara. Digli di fermarsi.") }, { 1.4f, TEXT("SARA: Bruno, accosta.") }, { 0.8f, TEXT("BRUNO: Dopo la curva.") } });
	}
}

void AParabrezzaGameMode::AggiornaFine(float Delta)
{
	if (TempoFine < 0.f) { return; }
	const float Prima = TempoFine;
	TempoFine += Delta;
	if (Prima < 2.f && TempoFine >= 2.f) { if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("soffio"), Elia()->GetActorLocation(), 1.f, 0.f, 0.4f); } Elia()->Scossa(0.25f); }
	auto Passa = [Prima, this](float Istante) { return Prima < Istante && TempoFine >= Istante; };
	// Tre colpi, da sotto il cofano: molto piu forti dei suoi.
	for (const float C : { 17.f, 17.7f, 18.4f })
	{
		if (!Passa(C)) { continue; }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Uscita, 1.f, 0.02f, 0.8f); S->Suona(TEXT("schiacciato"), Uscita, 0.5f, 0.02f, 0.6f); }
		Elia()->Scossa(0.75f);
		for (int32 k = 0; k < 10; ++k) { Effetti->Sbuffo(FVector(120.f, -620.f + 60.f * (k - 5), 60.f), FVector(160.f, 0.f, 140.f), 40.f, 0.9f, 0.3f); }
	}
	if (Passa(19.4f)) { Di(TEXT("ELIA: Viene da sotto. È la distribuzione."), 2.4f); }
	if (TempoFine > 19.6f && !bUscita)
	{
		bUscita = true;
		Pezzo(TEXT("varco_plastica"), Uscita, 180.f);
		Chiarore(Uscita + FVector(170.f, 0.f, 70.f), FLinearColor(1.f, 0.5f, 0.2f), 16.f, 560.f);
		Adesso(TEXT("Torna nel motore, sotto il cofano"), TEXT("La pioggia è finita: il vetro asciutto tiene, si scende camminando.|In fondo al vetro, sotto il bordo del cofano, c'è un'apertura illuminata. Accostati e tieni premuto E."));
		Varco(Uscita, -FVector::ForwardVector, TEXT("/Game/Mappe/a7_distribuzione"));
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
	AggiornaPresa(DeltaSeconds);
	AggiornaFanali(DeltaSeconds);
	AggiornaElia(DeltaSeconds);
	// Bussa: un colpo a ogni terzo del tempo, e l'acqua sul vetro salta via in un cerchio.
	const float Era = Bussate;
	Bussate = Progresso.IsValidIndex(2) ? Progresso[2] : 0.f;
	for (const float Q : { 0.22f, 0.54f, 0.86f })
	{
		if (Era >= Q || Bussate < Q) { continue; }
		if (const USuoni* S = USuoni::Di(this)) { S->Suona(TEXT("toc"), Punti[2], 1.f, 0.02f, 1.5f); S->Suona(TEXT("vetro"), Punti[2], 0.25f, 0.05f, 0.7f); }
		Elia()->Scossa(0.2f);
		for (int32 k = 0; k < 14; ++k) { const float A = 0.4488f * k; Effetti->Sbuffo(Punti[2] - FVector(0.f, 0.f, 60.f), (FVector::RightVector * FMath::Cos(A) + Su * FMath::Sin(A)) * 260.f, 30.f, 0.8f, 0.35f); }
	}
	AggiornaSpruzzo(DeltaSeconds);
	AggiornaMondo(DeltaSeconds);
	AggiornaFine(DeltaSeconds);
}
