#include "SerbatoioGameMode.h"

#include "Components/AudioComponent.h"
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
#include "GameFramework/PlayerController.h"
#include "Gigante.h"
#include "InputCoreTypes.h"
#include "Suoni.h"

namespace
{
	using namespace Forme;
	constexpr float Lungo = 4400.f;
	constexpr float Meta = 1100.f;
	constexpr float Alto = 1300.f;
	constexpr float Colmo = 900.f;       // dove si ferma la benzina
	constexpr float InizioVersa = 10.f;
	constexpr float FineVersa = 40.f;
	const float Paratie[] = { 1200.f, 2800.f };
	const FVector Bocca(2000.f, 0.f, Alto);
	const FVector Spugna(4060.f, 320.f, 0.f);
	const FVector Uscita(Lungo - 20.f, 320.f, Colmo + 45.f + 107.f);
	struct FSacca { FVector Centro; float Raggio; };
	const FSacca Sacche[] = { { FVector(1780.f, -420.f, 0.f), 360.f }, { FVector(2380.f, 640.f, 0.f), 400.f } };
	const FLinearColor Suono(0.42f, 0.66f, 1.f);
	const FLinearColor Ambra(1.f, 0.62f, 0.20f);
	const FLinearColor Giorno(1.f, 0.94f, 0.82f);
}

void ASerbatoioGameMode::RestartPlayer(AController* NewPlayer)
{
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector(220.f, 0.f, 100.f)));
}

void ASerbatoioGameMode::StartPlay()
{
	Costruisci();
	Super::StartPlay();
	if (const USuoni* S = USuoni::Di(this))
	{
		S->Ciclo(TEXT("ciclo_fondo"), 0.3f);
		SuonoVapore = S->Ciclo(TEXT("ciclo_vapore"), 0.f);
		SuonoBenzina = S->Ciclo(TEXT("ciclo_olio"), 0.f, &Bocca);
	}
	Adesso(TEXT("Batti la chiave e ascolta"), TEXT("Al buio la lamiera risponde: premi F.|L'eco disegna le pareti per un attimo. Il guasto goccia: segui il suono."));
	Consiglia(TEXT("Premi F per battere la chiave: l'eco ti fa vedere"), 14.f);
	Recita({ { 2.f, TEXT("ELIA: Benzina. Niente torcia: basta una scintilla.") }, { 1.2f, TEXT("ELIA: Ma la lamiera risponde. Se ascolto, la vedo.") } });
}

void ASerbatoioGameMode::Costruisci()
{
	for (int32 k = 0; k < 11; ++k)
	{
		const float X = 200.f + 400.f * k;
		Schiera(TEXT("serb_fondo"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("serb_parete"), FTransform(FVector(X, 0.f, 0.f)));
		Schiera(TEXT("serb_parete"), FTransform(FRotator(0.f, 180.f, 0.f), FVector(X, 0.f, 0.f)));
		Schiera(TEXT("serb_pelo"), FTransform(FVector(X, 0.f, 0.f)));
		if (FMath::Abs(X - Bocca.X) > 390.f) { Schiera(TEXT("serb_volta"), FTransform(FVector(X, 0.f, 0.f))); }
	}
	for (int32 j = -2; j < 3; ++j)
	{
		Schiera(TEXT("serb_parete"), FTransform(FRotator(0.f, -90.f, 0.f), FVector(Meta, 400.f * j, 0.f)));
		Schiera(TEXT("serb_parete"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(Lungo - Meta, 400.f * j, 0.f)));
	}
	Solido(FVector(Lungo / 2.f, 0.f, -25.f), FVector(Lungo + 200.f, 2.f * Meta + 200.f, 50.f));
	Solido(FVector(Lungo / 2.f, 0.f, Alto + 40.f), FVector(Lungo + 200.f, 2.f * Meta + 200.f, 60.f));
	for (const float Lato : { -1.f, 1.f })
	{
		Solido(FVector(Lungo / 2.f, Lato * (Meta + 20.f), Alto / 2.f), FVector(Lungo + 200.f, 60.f, Alto));
		Solido(FVector(Lungo / 2.f + Lato * (Lungo / 2.f + 20.f), 0.f, Alto / 2.f), FVector(60.f, 2.f * Meta, Alto));
	}
	// Le paratie con i tre fori: la collisione e fatta di blocchi attorno ai fori.
	for (const float X : Paratie)
	{
		Pezzo(TEXT("serb_paratia"), FVector(X, 0.f, 0.f));
		Solido(FVector(X, 0.f, 58.f), FVector(34.f, 2.f * Meta, 116.f));
		Solido(FVector(X, 0.f, (Alto + 455.f) / 2.f), FVector(34.f, 2.f * Meta, Alto - 455.f));
		for (const FVector2D& T : { FVector2D(-1100.f, -805.f), FVector2D(-495.f, -155.f), FVector2D(155.f, 495.f), FVector2D(805.f, 1100.f) })
		{
			Solido(FVector(X, (T.X + T.Y) / 2.f, 290.f), FVector(34.f, T.Y - T.X, 360.f));
		}
	}
	// Setti bassi: al buio fanno perdere la strada.
	auto Setto = [this](float X, float Y, float Yaw) { Pezzo(TEXT("serb_setto"), FVector(X, Y, 0.f), Yaw); Solido(FVector(X, Y, 180.f), FVector(400.f, 34.f, 360.f), Yaw); };
	Setto(600.f, -200.f, 90.f); Setto(600.f, 200.f, 90.f); Setto(950.f, -600.f, 0.f); Setto(900.f, 480.f, 30.f);
	Setto(1560.f, 200.f, 90.f); Setto(2050.f, 330.f, 0.f); Setto(2050.f, -760.f, 60.f); Setto(2480.f, -150.f, 90.f); Setto(2480.f, -550.f, 90.f);
	Setto(3150.f, 420.f, 90.f); Setto(3150.f, 820.f, 90.f);

	const FVector Pompa(3650.f, -350.f, 0.f);
	Pezzo(TEXT("serb_pompa"), Pompa);
	Pezzo(TEXT("serb_flangia"), Pompa);
	Solido(Pompa + FVector(0.f, 0.f, 190.f), FVector(560.f, 560.f, 230.f), 0.f, Tondo);
	Solido(Pompa + FVector(0.f, 0.f, 650.f), FVector(320.f, 320.f, 1300.f), 0.f, Tondo);
	Forma(Cubo, (Pompa + FVector(300.f, 40.f, Alto - 70.f) + Uscita) / 2.f + FVector(0.f, 0.f, 60.f), FVector(720.f, 14.f, 14.f), FLinearColor(0.012f, 0.012f, 0.012f), 48.f);
	Pezzo(TEXT("serb_collo"), FVector(Bocca.X, 0.f, 0.f));
	Tappo = Pezzo(TEXT("serb_tappo"), Bocca + FVector(0.f, 0.f, 340.f));
	Pistola = Pezzo(TEXT("serb_pistola"), Bocca + FVector(0.f, 0.f, 2600.f));
	Pezzo(TEXT("varco_acciaio"), FVector(-6.f, 0.f, 107.f), 180.f);
	Pezzo(TEXT("varco_acciaio"), Uscita, 0.f);
	Galleggiante = Pezzo(TEXT("serb_galleggiante"), Spugna + FVector(0.f, 0.f, 160.f));
	Zattera = Solido(Spugna + FVector(0.f, 0.f, 80.f), FVector(590.f, 390.f, 160.f));
	if (Zattera) { Zattera->SetMobility(EComponentMobility::Movable); }

	Calza = Pezzo(TEXT("serb_calza"), FVector(3250.f, -330.f, 0.f), 90.f);
	Punto(FVector(3150.f, -330.f, 112.f), -FVector::ForwardVector, 2.8f, TEXT("strappa lo sporco dal filtro"), true);
	Pezzo(TEXT("serb_perno"), FVector(3300.f, -Meta + 45.f, 82.f));
	Punto(FVector(3300.f, -Meta + 112.f, 128.f), FVector::RightVector, 3.f, TEXT("stringi il perno del galleggiante"), true);
	if (AStaticMeshActor* Perdita = Pezzo(TEXT("raffr_tappo"), FVector(2380.f, Meta - 20.f, 128.f))) { Perdita->SetActorRotation(FRotationMatrix::MakeFromZ(-FVector::RightVector).Rotator()); }
	Punto(FVector(2380.f, Meta - 44.f, 128.f), -FVector::RightVector, 2.6f, TEXT("premi la guarnizione"), true);
	Aria(EAria::Vapore, 0.5f);
	Compito(0, TEXT("Trova la prima goccia: il filtro"), TEXT("Goccia più avanti, oltre le due pareti forate.|Batti con F e segui la goccia: è in fondo, un po' a sinistra. Tieni premuto E."));
	Compito(1, TEXT("La goccia si è spostata: il perno"), TEXT("È vicino al filtro, sulla parete di sinistra.|Accostati alla parete di sinistra, dove l'eco disegna una leva, e tieni premuto E."));
	Compito(2, TEXT("L'ultima goccia: la guarnizione"), TEXT("Adesso goccia dalla parte opposta, a destra, tornando indietro.|È sulla parete di destra, tra le due pareti forate. Attento al soffio: lì c'è vapore, non battere.|Accostati alla parete dove cade la goccia e tieni premuto E."));

	for (const TObjectPtr<APointLight>& G : Guasti) { if (G) { G->PointLightComponent->SetIntensity(1.2f); G->PointLightComponent->SetAttenuationRadius(260.f); } } // qui si trovano a orecchio
	// Nessuna luce accesa: solo l'alone di chi ascolta, gli echi e, alla fine, il giorno.
	Alone = Chiarore(FVector(220.f, 0.f, 100.f), Suono, 0.35f, 330.f);
	Lampo = Chiarore(FVector::ZeroVector, Ambra, 0.f, 1400.f);
	for (int32 i = 0; i < 7; ++i)
	{
		FEco E;
		E.Luce = Chiarore(FVector::ZeroVector, Suono, 0.f, 600.f);
		if (E.Luce && i < 3) { E.Luce->PointLightComponent->SetCastShadows(true); }
		Fuochi.Add(E.Luce);
		Echi.Add(E);
	}
	for (int32 i = 0; i < 4; ++i) { Ambre.Add(Chiarore(FVector(600.f + 1080.f * i, i % 2 ? 350.f : -350.f, 300.f), Ambra, 0.f, 1500.f)); }
	Sole = Faro(Bocca + FVector(-420.f, 260.f, 2400.f), FVector(Bocca.X + 80.f, -40.f, 0.f), Giorno, 0.f, 9.f, 4800.f, 6.f);
}

int32 ASerbatoioGameMode::NelVapore(const FVector& Dove) const
{
	for (int32 i = 0; i < UE_ARRAY_COUNT(Sacche); ++i) { if (FVector::Dist2D(Dove, Sacche[i].Centro) < Sacche[i].Raggio) { return i; } }
	return -1;
}

// I primi tre echi, con le ombre, sono per i colpi di chiave; gli altri per gocce e passi.
void ASerbatoioGameMode::Eco(const FVector& Dove, float Forza, float Ampiezza, const FLinearColor& Colore)
{
	const int32 Da = Ampiezza > 1200.f ? 0 : 3, A = Ampiezza > 1200.f ? 3 : Echi.Num();
	int32 Scelto = Da;
	for (int32 i = Da; i < A; ++i) { if (Echi[i].Tempo > Echi[Scelto].Tempo) { Scelto = i; } }
	FEco& E = Echi[Scelto];
	if (!E.Luce) { return; }
	E.Tempo = 0.f;
	E.Forza = Forza;
	E.Ampiezza = Ampiezza;
	E.Luce->SetActorLocation(Dove);
	E.Luce->PointLightComponent->SetLightColor(Colore);
}

void ASerbatoioGameMode::Batti()
{
	AEliaCharacter* Lui = Elia();
	if (PausaColpo > 0.f || !Lui || Lui->InTrasporto() || InPassaggio() || Lui->StaRiparando()) { return; }
	PausaColpo = 0.75f;
	++Colpi;
	const USuoni* S = USuoni::Di(this);
	const FVector Mano = Lui->Occhi() + Lui->GetActorForwardVector() * 60.f - FVector(0.f, 0.f, 30.f);
	Lui->Scossa(0.16f);
	const int32 Sacca = TempoPieno < 0.f ? NelVapore(Mano) : -1;
	if (Sacca < 0)
	{
		if (S) { S->Suona(TEXT("chiave_2"), Mano, 1.f, 0.05f, 0.7f); S->Suona(TEXT("toc"), Mano, 0.4f, 0.05f, 1.6f); }
		Eco(Lui->Occhi() + FVector(0.f, 0.f, 25.f), 1.f, 1900.f, Suono);
		return;
	}
	// Una scintilla nel vapore: una vampata che lo ributta fuori.
	TempoLampo = 0.f;
	if (Lampo) { Lampo->SetActorLocation(Mano); }
	if (S) { S->Suona(TEXT("scintille"), Mano, 1.f, 0.05f); S->Suona(TEXT("colpo_pistone"), Mano, 0.9f, 0.05f, 0.7f); }
	for (int32 k = 0; k < 9; ++k) { Effetti->Sbuffo(Mano, FMath::VRand() * 260.f, 60.f, 1.2f, 0.5f); }
	const FVector Dove(Sacche[Sacca].Centro.X - Sacche[Sacca].Raggio - 90.f, FMath::Clamp(Sacche[Sacca].Centro.Y, -300.f, 60.f), 96.f);
	Riporta(Dove, (Mano + Dove) / 2.f + FVector(0.f, 0.f, 240.f), Sacche[Sacca].Centro, 1.6f, TEXT("vetro"));
	Consiglia(TEXT("Dove senti il soffio c'è vapore: lì non battere, segui le gocce"), 8.f);
	if (++Scoppi == 1) { Di(TEXT("ELIA: Il vapore! Qui niente colpi."), 2.f); }
}

void ASerbatoioGameMode::AggiornaEchi(float Delta)
{
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	for (FEco& E : Echi)
	{
		if (!E.Luce || E.Tempo > 4.f) { continue; }
		E.Tempo += Delta;
		// Il suono corre: prima si vede vicino, poi lontano, poi si spegne.
		E.Luce->PointLightComponent->SetAttenuationRadius(FMath::Lerp(200.f, E.Ampiezza, FMath::SmoothStep(0.f, 0.75f, E.Tempo)));
		E.Luce->PointLightComponent->SetIntensity(E.Tempo > 4.f ? 0.f : 19.f * E.Forza * FMath::Min(1.f, E.Tempo / 0.12f) * FMath::Exp(-1.15f * E.Tempo));
	}
	TempoLampo += Delta;
	if (Lampo) { Lampo->PointLightComponent->SetIntensity(TempoLampo < 1.5f ? 90.f * FMath::Exp(-5.f * TempoLampo) : 0.f); }
	if (Alone) { Alone->SetActorLocation(Lui->Occhi() + FVector(0.f, 0.f, 20.f)); }

	// Ogni guasto ancora aperto goccia, e a ogni goccia si mostra.
	PausaGoccia -= Delta;
	if (PausaGoccia <= 0.f && Turno() >= 0)
	{
		PausaGoccia = 1.5f;
		Goccia = Turno(); // una per volta: goccia solo quella da cercare adesso
		{
			const FVector Dove = Punti[Goccia] + Uscite[Goccia] * 70.f;
			if (S) { S->Suona(TEXT("tuffo"), Dove, 0.45f, 0.08f, 2.3f); }
			Eco(Dove, 0.55f, 620.f, Suono);
		}
	}
	// Il vapore: un soffio basso, e un tremolio pallido che si vede solo quando passa l'eco.
	float Vicino = 0.f;
	for (const FSacca& V : Sacche) { Vicino = FMath::Max(Vicino, 1.f - FMath::Clamp((FVector::Dist2D(Qui, V.Centro) - V.Raggio + 60.f) / 420.f, 0.f, 1.f)); }
	const float Resta = 1.f - FMath::Clamp(TempoPieno / 6.f, 0.f, 1.f);
	if (SuonoVapore) { SuonoVapore->SetVolumeMultiplier(0.55f * Vicino * Resta); }
	PausaFumo -= Delta;
	if (PausaFumo <= 0.f && Resta > 0.f)
	{
		PausaFumo = 0.10f;
		const FSacca& V = Sacche[FMath::RandRange(0, 1)];
		const float A = FMath::FRandRange(0.f, 6.28f), R = V.Raggio * FMath::Sqrt(FMath::FRand());
		Effetti->Sbuffo(V.Centro + FVector(R * FMath::Cos(A), R * FMath::Sin(A), FMath::FRandRange(20.f, 160.f)), FVector(0.f, 0.f, 22.f), 85.f, 2.6f, 0.16f);
	}
}

void ASerbatoioGameMode::Riparato(int32 Quale)
{
	const USuoni* S = USuoni::Di(this);
	Eco(Punti[Quale] + Uscite[Quale] * 60.f, 0.9f, 1100.f, Ambra);
	if (Quale == 0 && Calza) { Scalda(Calza, 0.f); if (S) { S->Suona(TEXT("tuffo"), Punti[0], 0.5f, 0.1f, 1.8f); } }
	if (Riparati == 1) { Di(TEXT("VERA: Avevo fatto il pieno. Dovevo solo tornare a casa."), 3.f); }
	else if (Riparati == 2) { Recita({ { 0.8f, TEXT("SARA: Bruno, ma il serbatoio era pieno anche prima?") }, { 0.8f, TEXT("BRUNO: Sì. Chi l'ha portata aveva fatto il pieno.") } }); }
	else
	{
		TempoPieno = 0.f;
		Adesso(TEXT("Qualcuno apre il tappo"), TEXT("La luce viene dall'alto: stanno per versare.|Allontanati dal centro e cerca qualcosa che galleggia, in fondo a destra."));
		Di(TEXT("BRUNO: Gliene metto ancora un po', così la proviamo."), 2.f);
	}
}

// Il tappo si apre come un sole, entra il becco della pistola, la benzina sale e porta su il galleggiante.
void ASerbatoioGameMode::AggiornaPieno(float Delta)
{
	if (TempoPieno < 0.f) { return; }
	AEliaCharacter* Lui = Elia();
	const USuoni* S = USuoni::Di(this);
	const FVector Qui = Lui->GetActorLocation();
	const float Prima = TempoPieno;
	TempoPieno += Delta;
	const float T = TempoPieno;
	auto Passa = [Prima, T](float Istante) { return Prima < Istante && T >= Istante; };
	for (const float G : { 1.4f, 2.2f, 3.f }) { if (Passa(G)) { if (S) { S->Suona(TEXT("svita"), Bocca, 1.f, 0.05f, 0.9f); } Lui->Scossa(0.3f); } }
	const float Apre = FMath::SmoothStep(3.6f, 5.4f, T);
	if (Tappo) { Tappo->SetActorLocationAndRotation(Bocca + FVector(1500.f * Apre, 300.f * Apre, 340.f + 60.f * FMath::Clamp((T - 1.4f) / 2.f, 0.f, 1.f) + 900.f * Apre), FRotator(40.f * Apre, -400.f * FMath::Clamp((T - 1.4f) / 2.f, 0.f, 1.f), 0.f)); }
	const float Becco = FMath::SmoothStep(6.5f, 9.f, T) * (1.f - FMath::SmoothStep(FineVersa, FineVersa + 2.5f, T));
	if (Sole) { Sole->SpotLightComponent->SetIntensity(1500.f * Apre * (1.f - 0.45f * Becco)); }

	if (!Bruno && T > 3.4f) { Bruno = AGigante::Nasci(GetWorld(), TEXT("bruno"), 45.f); }
	if (Bruno)
	{
		// Prima guarda dentro con un occhio, poi si sposta per infilare la pistola.
		const float Guarda = FMath::SmoothStep(3.8f, 5.f, T) * (1.f - FMath::SmoothStep(6.f, 7.f, T));
		Bruno->SetActorHiddenInGame(T > 8.f);
		Bruno->Viso = Bocca + FVector(-60.f, 0.f, FMath::Lerp(2300.f, 1250.f, Guarda));
		Bruno->Verso = FRotator(-80.f, 0.f, 0.f);
		Bruno->Osserva(Lui->Occhi(), true);
		Bruno->Allunga(Bocca + FVector(900.f, 300.f, 1500.f), FVector(0.f, 0.f, -1.f), 0.3f);
	}
	if (Passa(5.f)) { Di(TEXT("BRUNO (davanti): Cos'è che luccica, là in fondo?"), 2.f); }

	// Il becco cerca il centro, ma tasta in giro: chi sta nella luce viene spinto via.
	const FVector Cerca(Bocca.X + 90.f * FMath::Sin(0.9f * T), 90.f * FMath::Cos(0.7f * T), FMath::Max(330.f, Livello + 60.f));
	Punta = FMath::Lerp(Bocca + FVector(0.f, 0.f, 1700.f), Cerca, Becco);
	if (Pistola) { Pistola->SetActorLocation(Punta); }
	if (Becco > 0.5f && !Lui->InTrasporto() && FVector::Dist2D(Qui, Punta) < 170.f && Qui.Z > Punta.Z - 330.f)
	{
		Riporta(FVector(3000.f, 0.f, 100.f), FVector(2700.f, 0.f, 320.f), Bocca, 1.5f, TEXT("gancio"));
	}

	const float Sale = FMath::Clamp((T - InizioVersa) / (FineVersa - InizioVersa), 0.f, 1.f);
	Livello = T < InizioVersa ? -40.f : FMath::Lerp(0.f, Colmo, Sale);
	if (const TObjectPtr<UInstancedStaticMeshComponent>* Pelo = Schiere.Find(TEXT("serb_pelo"))) { if (*Pelo) { (*Pelo)->SetWorldLocation(FVector(0.f, 0.f, Livello)); } }
	const bool bVersa = T > InizioVersa && T < FineVersa;
	if (SuonoBenzina) { SuonoBenzina->SetVolumeMultiplier(bVersa ? 1.1f : 0.f); SuonoBenzina->SetPitchMultiplier(0.9f + 0.6f * Sale); }
	if (bVersa) { for (int32 k = 0; k < 2; ++k) { Effetti->Sbuffo(FVector(Punta.X, Punta.Y, FMath::Lerp(Livello, Punta.Z, FMath::FRand())), FVector(FMath::FRandRange(-50.f, 50.f), FMath::FRandRange(-50.f, 50.f), -500.f), 46.f, 0.5f, 0.5f); } }
	for (int32 i = 0; i < Ambre.Num(); ++i)
	{
		if (!Ambre[i]) { continue; }
		Ambre[i]->SetActorLocation(FVector(Ambre[i]->GetActorLocation().X, Ambre[i]->GetActorLocation().Y, Livello + 210.f + 25.f * FMath::Sin(1.4f * T + i)));
		Ambre[i]->PointLightComponent->SetIntensity(9.f * FMath::SmoothStep(InizioVersa, InizioVersa + 8.f, T) * (1.f + 0.12f * FMath::Sin(3.f * T + 2.f * i)));
	}
	if (Passa(InizioVersa)) { Adesso(TEXT("Sali sul galleggiante, in fondo"), TEXT("La benzina sale. Il galleggiante è in fondo, a destra.|Salici sopra e resta lì: ti porta su lui.")); if (S) { S->Suona(TEXT("tuffo"), Punta, 1.f); } }

	const float Cima = FMath::Max(160.f, Livello + 45.f) + (Livello > 115.f ? 3.f * FMath::Sin(1.1f * T) : 0.f);
	if (Galleggiante) { Galleggiante->SetActorLocation(FVector(Spugna.X, Spugna.Y, Cima)); }
	if (Zattera) { Zattera->SetActorLocation(FVector(Spugna.X, Spugna.Y, Cima - 80.f)); }
	const float Piedi = Qui.Z - 90.f;
	if (Livello > Piedi + 95.f && !Lui->InTrasporto() && !InPassaggio())
	{
		// Troppo tardi per nuotare: la benzina lo porta al galleggiante.
		const FVector A(Spugna.X, Spugna.Y, Cima + 130.f);
		Riporta(A, (Qui + A) / 2.f + FVector(0.f, 0.f, 260.f), Uscita, 2.f, TEXT("tuffo"));
	}
	if (Passa(FineVersa - 8.f)) { Di(TEXT("ELIA: È venuta fin qui da sola."), 3.f); }
	if (T > FineVersa + 0.5f && !bUscita)
	{
		bUscita = true;
		Adesso(TEXT("Esci da dove passa il cavo"), TEXT("Il livello è salito fino a un foro nella parete di fondo.|Dal galleggiante, davanti a te: accostati al bordo e tieni premuto E."));
		if (S) { S->Suona(TEXT("toc"), Uscita, 1.f); }
		Chiarore(Uscita + FVector(-170.f, 0.f, 90.f), Suono, 9.f, 700.f);
		Varco(Uscita, FVector::ForwardVector, TEXT("/Game/Mappe/a6_impianto_elettrico"));
	}
}

void ASerbatoioGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEliaCharacter* Lui = Elia();
	if (!Echi.Num() || !Lui) { return; }
	AggiornaRiparazioni(DeltaSeconds);
	EffettiRiparazioni(DeltaSeconds, false);
	SuoniRiparazioni(DeltaSeconds);
	PausaColpo -= DeltaSeconds;
	if (const APlayerController* Mani = Cast<APlayerController>(Lui->GetController()))
	{
		const bool bOra = Mani->IsInputKeyDown(EKeys::F) || Mani->IsInputKeyDown(EKeys::LeftMouseButton) || Mani->IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
		if (bOra && !bPremuto) { Batti(); }
		bPremuto = bOra;
	}
	AggiornaEchi(DeltaSeconds);
	AggiornaPieno(DeltaSeconds);
}
