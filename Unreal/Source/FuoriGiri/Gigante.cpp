#include "Gigante.h"
#include "Suoni.h"

#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FVector Avanti = FVector::YAxisVector;
	constexpr float Polpastrelli = 14.f; // dal polso al punto dove le dita si chiudono

	// Rotazione che porta lo sguardo verso un punto, al massimo di tanti gradi.
	FQuat Volgi(const FQuat& Padre, const FVector& Da, const FVector& A, float Peso, float Massimo)
	{
		const FVector D = Padre.UnrotateVector(A - Da).GetSafeNormal();
		if (D.IsNearlyZero()) { return FQuat::Identity; }
		FVector Asse;
		float Angolo;
		FQuat::FindBetweenNormals(Avanti, D).ToAxisAndAngle(Asse, Angolo);
		return FQuat(Asse, FMath::Min(FMath::Abs(Angolo) * Peso, FMath::DegreesToRadians(Massimo)) * FMath::Sign(Angolo));
	}
	FQuat AttornoA(const FVector& Asse, float Gradi) { return FQuat(Asse, FMath::DegreesToRadians(Gradi)); }
	FVector Molla(const FVector& Ora, const FVector& Meta, FVector& Via, float Tempo, float Dt)
	{
		float V[3] = { float(Via.X), float(Via.Y), float(Via.Z) };
		// Si insegue lo scarto, non il posto: le stanze sono grandi e i numeri con la virgola perdono i decimali.
		const FVector D = Ora - Meta;
		const FVector R(Movenze::Molla(D.X, 0.f, V[0], Tempo, Dt), Movenze::Molla(D.Y, 0.f, V[1], Tempo, Dt), Movenze::Molla(D.Z, 0.f, V[2], Tempo, Dt));
		Via = FVector(V[0], V[1], V[2]);
		return Meta + R;
	}
	// Un'oscillazione che non si ripete mai uguale, piu o meno tra -1 e 1.
	float Caso(float Tempo, float Riga) { return 1.8f * FMath::PerlinNoise1D(Tempo + 37.3f * Riga); }
	FQuat Terna(const FVector& Dita, const FVector& Pollice) { return FRotationMatrix::MakeFromXZ(Dita, Pollice).ToQuat(); }
}

AGigante::AGigante()
{
	PrimaryActorTick.bCanEverTick = true;
	Corpo = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Corpo"));
	RootComponent = Corpo;
	Corpo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Corpo->SetBoundsScale(4.f); // le ossa si muovono molto: non deve sparire ai bordi della vista
}

AGigante* AGigante::Nasci(UWorld* Mondo, const TCHAR* Chi, float Scala)
{
	USkeletalMesh* Modello = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Motore/Giganti/SKM_%s.SKM_%s"), Chi, Chi));
	if (!Modello) { return nullptr; }
	AGigante* G = Mondo->SpawnActor<AGigante>();
	G->Corpo->SetSkinnedAssetAndUpdate(Modello);
	G->SetActorScale3D(FVector(Scala));
	G->Persona = Chi;
	G->Seme = FMath::FRandRange(0.f, 100.f);
	if (Scala > 5.f)
	{
		// Un viso grande come una casa: la luce entra nella pelle in proporzione.
		if (UMaterialInterface* Pelle = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Motore/Giganti/MI_%s_pelle_grande.MI_%s_pelle_grande"), Chi, Chi), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			const TArray<FName> Fette = G->Corpo->GetMaterialSlotNames();
			for (int32 i = 0; i < Fette.Num(); ++i) { if (Fette[i].ToString().Contains(TEXT("pelle"))) { G->Corpo->SetMaterial(i, Pelle); } }
		}
	}
	const FReferenceSkeleton& S = Modello->GetRefSkeleton();
	for (int32 i = 0; i < S.GetNum(); ++i)
	{
		const int32 P = S.GetParentIndex(i);
		G->Padri.Add(P);
		G->Nomi.Add(S.GetBoneName(i));
		G->Prima.Add(P < 0 ? S.GetRefBonePose()[i] : S.GetRefBonePose()[i] * G->Prima[P]);
	}
	G->Giro.SetNum(S.GetNum());
	G->Posto.SetNum(S.GetNum());
	return G;
}

int32 AGigante::Osso(const TCHAR* Nome) const { return Nomi.IndexOfByKey(FName(Nome)); }

void AGigante::Calcola()
{
	const FTransform Mondo = Corpo->GetComponentTransform();
	const FVector Testa = Mondo.InverseTransformPosition(MiraTesta);
	const FVector Occhi = Mondo.InverseTransformPosition(MiraOcchi);
	const float Ora = GetWorld()->GetTimeSeconds() + Seme, Largo = GetActorScale3D().X;
	const float Respiro = FMath::Sin(Ora * 1.5f) + 1.6f * Slancio;
	// Chi parla non tiene ferma la testa: annuisce sulle parole forti e la inclina un poco, mai due volte uguale.
	const FQuat Foga = AttornoA(FVector::XAxisVector, -3.2f * Slancio + 1.1f * Bocca) * AttornoA(Avanti, 2.2f * Slancio * FMath::PerlinNoise1D(TempoVoce * 0.9f));
	const float Palpebra = Movenze::Battito(TempoBattito, Largo > 5.f ? 0.34f : 0.22f);
	auto Rif = [this](int32 i) { return Prima[i].GetTranslation(); };

	const int32 Braccio = Osso(TEXT("upperarm_r")), Gomito = Osso(TEXT("lowerarm_r")), Mano = Osso(TEXT("hand_r"));
	const int32 Nocca = Osso(TEXT("medio_1_r")), Pollice = Osso(TEXT("pollice_1_r"));
	FVector PostoGomito = FVector::ZeroVector, PostoPolso = FVector::ZeroVector;

	for (int32 i = 0; i < Nomi.Num(); ++i)
	{
		const int32 P = Padri[i];
		const FQuat Sopra = P < 0 ? FQuat::Identity : Giro[P];
		Posto[i] = P < 0 ? Rif(i) : Posto[P] + Sopra.RotateVector(Rif(i) - Rif(P));
		FQuat Q = FQuat::Identity;
		const FString Nome = Nomi[i].ToString();
		if (Nome.StartsWith(TEXT("spine")))
		{
			// Il peso passa da un piede all'altro; chi allunga la mano porta avanti anche la spalla.
			Q = AttornoA(FVector::ZAxisVector, -4.f * StesoOra + 0.8f * Caso(0.13f * Ora, 1.f)) * AttornoA(Avanti, 0.7f * Caso(0.17f * Ora, 2.f)) * AttornoA(FVector::XAxisVector, -0.5f * ChinoOra - 0.6f * Respiro);
		}
		else if (Nome == TEXT("neck")) { Q = Volgi(Sopra, Posto[i], Testa, 0.45f, 35.f) * AttornoA(Avanti, 0.4f * PiegaOra); }
		else if (Nome == TEXT("head")) { Q = Volgi(Sopra, Posto[i] + Sopra.RotateVector(FVector(0.f, 9.f, 7.f)), Testa, 0.92f, 50.f) * AttornoA(Avanti, 0.6f * PiegaOra) * Foga; }
		else if (Nome == TEXT("mandibola")) { Q = AttornoA(FVector::XAxisVector, -8.5f * Bocca); }
		else if (Nome == TEXT("fronte")) { Q = AttornoA(FVector::XAxisVector, 3.f * Slancio + 4.f * Curioso.Sorpresa - 2.2f * Curioso.Strizza + (bFisso ? 1.f : 0.f)); }
		else if (Nome.StartsWith(TEXT("occhio"))) { Q = Volgi(Sopra, Posto[i], Occhi, 1.f, 30.f); }
		else if (Nome.StartsWith(TEXT("palpebra")))
		{
			// La palpebra accompagna l'occhio quando guarda in basso, e si apre di piu se ha visto qualcosa.
			const FVector D = Sopra.UnrotateVector(Occhi - Posto[i]).GetSafeNormal();
			const float Giu = FMath::Clamp(-FMath::RadiansToDegrees(FMath::Asin(D.Z)) * 0.55f, -6.f, 14.f) - (bFisso ? 2.f : 0.f) - 5.f * Curioso.Sorpresa;
			// Da vicino si guarda con un occhio solo: quello si spalanca, l'altro si strizza.
			const float Lato = Nome.EndsWith(TEXT("_l")) ? 1.f : -1.f;
			const float Chiude = Curioso.Strizza * FMath::Clamp(-Lato * Curioso.Occhio, -0.25f, 1.f) * 17.f;
			Q = AttornoA(FVector::XAxisVector, -FMath::Lerp(Giu + Chiude, 33.f, Palpebra));
		}
		else if (i == Braccio && StesoOra > 0.001f)
		{
			// Braccio: spalla, gomito e polso formano un triangolo; il gomito va di lato e indietro.
			const FVector Dita = Mondo.InverseTransformVectorNoScale(DitaOra).GetSafeNormal();
			const FVector ARiposo = Posto[i] + Sopra.RotateVector(Rif(Mano) - Rif(i));
			PostoPolso = FMath::Lerp(ARiposo, Mondo.InverseTransformPosition(PresaOra) - Dita * Polpastrelli, StesoOra);
			const float A = (Rif(Gomito) - Rif(Braccio)).Size(), B = (Rif(Mano) - Rif(Gomito)).Size();
			const FVector Dir = (PostoPolso - Posto[i]).GetSafeNormal();
			const float Lungo = FMath::Clamp((PostoPolso - Posto[i]).Size(), FMath::Abs(A - B) + 1.f, A + B - 0.5f);
			PostoPolso = Posto[i] + Dir * Lungo;
			const FVector Fuori = FMath::Lerp(Sopra.RotateVector(Rif(Gomito) - Rif(i)).GetSafeNormal(), FVector(-0.6f, -0.8f, -0.3f), StesoOra);
			const float Lungi = (A * A - B * B + Lungo * Lungo) / (2.f * Lungo);
			PostoGomito = Posto[i] + Dir * Lungi + FVector::VectorPlaneProject(Fuori, Dir).GetSafeNormal() * FMath::Sqrt(FMath::Max(0.f, A * A - Lungi * Lungi));
			Giro[i] = FQuat::FindBetweenVectors(Rif(Gomito) - Rif(i), PostoGomito - Posto[i]);
			continue;
		}
		else if (i == Gomito && StesoOra > 0.001f)
		{
			Giro[i] = FQuat::FindBetweenVectors(Rif(Mano) - Rif(i), PostoPolso - Posto[i]);
			continue;
		}
		else if (i == Mano && StesoOra > 0.001f)
		{
			const FVector Dita = Mondo.InverseTransformVectorNoScale(DitaOra).GetSafeNormal();
			const FQuat Voluta = Terna(Dita, Mondo.InverseTransformVectorNoScale(PolliceOra)) * Terna(Rif(Nocca) - Rif(i), Rif(Pollice) - Rif(Nocca)).Inverse();
			Giro[i] = FQuat::Slerp(Sopra, Voluta, StesoOra);
			continue;
		}
		else if (Nome.EndsWith(TEXT("_r")) || Nome.EndsWith(TEXT("_l")))
		{
			const bool bPollice = Nome.StartsWith(TEXT("pollice"));
			if (bPollice || Nome.StartsWith(TEXT("indice")) || Nome.StartsWith(TEXT("medio")) || Nome.StartsWith(TEXT("anulare")) || Nome.StartsWith(TEXT("mignolo")))
			{
				// Protesa, la mano si apre; poi le dita si chiudono.
				const float Lato = Nome.EndsWith(TEXT("_r")) ? -1.f : 1.f;
				const bool bIndice = Nome.StartsWith(TEXT("indice"));
				float Chiuso = 14.f; // a riposo le dita non sono mai dritte
				float Giu = 0.f;
				if (Lato < 0.f && bPizzica)
				{
					Chiuso = bPollice ? FMath::Lerp(2.f, 12.f, PugnoOra) : bIndice ? FMath::Lerp(12.f, 30.f, PugnoOra) : Nome.StartsWith(TEXT("medio")) ? 40.f : 50.f;
					Giu = bPollice ? FMath::Lerp(2.f, 14.f, PugnoOra) : 0.f;
				}
				else if (Lato < 0.f) { Chiuso = FMath::Lerp(FMath::Lerp(14.f, -5.f, StesoOra), bPollice ? 16.f : 48.f, PugnoOra); }
				// Le dita non stanno mai ferme tutte insieme: ognuna ha il suo piccolo ritardo.
				if (!bOccupato || Lato > 0.f) { Chiuso += 3.f * Caso(0.5f * Ora, 5.f + 0.61f * (GetTypeHash(Nome) % 64)); }
				Q = AttornoA(FVector::XAxisVector, -Giu) * AttornoA(FVector::ZAxisVector, Lato * Chiuso);
			}
			else if (Nome.StartsWith(TEXT("upperarm"))) { Q = AttornoA(FVector::XAxisVector, 1.6f * Caso(0.16f * Ora, 9.f)); }
			else if (Nome.StartsWith(TEXT("lowerarm"))) { Q = AttornoA(FVector::XAxisVector, 2.2f * Caso(0.21f * Ora, 11.f)); }
		}
		Giro[i] = Sopra * Q;
	}
}

void AGigante::Parla(float DeltaSeconds)
{
	const USuoni* Suoni = USuoni::Di(this);
	const float Ora = Suoni ? Suoni->Volume(*Persona) : 0.f;
	// Si misura sul punto piu forte sentito da poco: cosi anche un sussurro muove le labbra.
	VoceMassima = FMath::Max3(VoceMassima * FMath::Exp(-0.35f * DeltaSeconds), Ora, 0.02f);
	const float Vuole = FMath::Pow(FMath::Clamp((Ora / VoceMassima - 0.08f) / 0.8f, 0.f, 1.f), 0.8f);
	Bocca = FMath::FInterpTo(Bocca, Vuole, DeltaSeconds, Vuole > Bocca ? 28.f : 17.f);
	Slancio = FMath::FInterpTo(Slancio, Vuole, DeltaSeconds, 3.5f);
	TempoVoce += DeltaSeconds;
}

void AGigante::Muovi(float DeltaSeconds)
{
	const float Dt = FMath::Min(DeltaSeconds, 0.1f), Scala = GetActorScale3D().X, Lento = Movenze::Lentezza(Scala), Ora = GetWorld()->GetTimeSeconds() + Seme;

	// Chi cerca si ferma su un punto, poi salta al prossimo; ogni tanto guarda piu lontano. Chi ha visto resta li.
	AttesaVaga -= Dt;
	if (AttesaVaga <= 0.f)
	{
		const bool bLontano = FMath::FRand() < 0.3f;
		AttesaVaga = bLontano ? FMath::FRandRange(1.2f, 2.6f) : FMath::FRandRange(0.45f, 1.3f);
		Vaga = FMath::VRand() * FVector(1.f, 1.f, 0.5f) * (bFisso ? 0.15f : bLontano ? 13.f : 5.f) * Scala;
	}
	Curioso.Avanza(bFisso, Dt);

	// Il viso: dove lo vuole il capitolo, piu la curiosita, piu il respiro di chi sta in piedi.
	const FQuat Voluto = Verso.Quaternion();
	const FVector Lato = Voluto.GetRightVector();
	FVector Meta = Viso;
	if (Accosto > 0.f)
	{
		const FVector A = Mira - Viso;
		const FVector Dritto = A.GetSafeNormal();
		Meta += Dritto * (FMath::Min(Accosto * Scala, 0.35f * float(A.Size())) * Curioso.Vicino - 0.8f * Scala * Curioso.Sorpresa);
		// Di mezzo viso di lato: cosi davanti a quello che guarda c'e un occhio solo.
		Meta += Lato * (3.1f * Scala * Curioso.Occhio * Curioso.Vicino * FMath::Min(1.f, Accosto / 2.5f));
	}
	Meta += Scala * (Lato * (0.45f * Caso(0.16f * Ora, 3.f)) + FVector::UpVector * (0.12f * FMath::Sin(1.5f * Ora) + 0.2f * Caso(0.2f * Ora, 4.f)));

	const bool bAppare = !bNato || IsHidden() || FVector::Dist(VisoOra, Meta) > 90.f * Scala;
	if (bAppare)
	{
		bNato = true;
		VisoOra = Meta; VersoOra = Voluto; ChinoOra = Chino; PiegaOra = Piega;
		MiraTesta = MiraOcchi = Mira;
		ViaViso = ViaTesta = FVector::ZeroVector;
		ViaChino = ViaPiega = 0.f;
		StesoOra = Steso; PugnoOra = Pugno; ViaSteso = ViaPugno = 0.f;
		PresaOra = PresaPrima = Presa; ViaPresa = FVector::ZeroVector;
		DitaOra = VersoMano; PolliceOra = VersoPollice;
	}
	VisoOra = Molla(VisoOra, Meta, ViaViso, 0.42f * Lento, Dt);
	VersoOra = FQuat::Slerp(VersoOra, Voluto, 1.f - FMath::Exp(-3.f / Lento * Dt));
	ChinoOra = Movenze::Molla(ChinoOra, Chino, ViaChino, 0.5f * Lento, Dt);
	PiegaOra = Movenze::Molla(PiegaOra, Piega + 7.f * Curioso.Occhio * FMath::Min(1.f, Accosto / 2.5f), ViaPiega, 0.45f * Lento, Dt);

	// Prima saltano gli occhi, poi arriva la testa. Se il salto e grande, in mezzo c'e un battito di ciglia.
	const FVector Punto = Mira + Vaga;
	if (((Punto - VisoOra).GetSafeNormal() | (MiraOcchi - VisoOra).GetSafeNormal()) < 0.966f && TempoBattito > 1.f) { Batti(); }
	MiraOcchi = FMath::VInterpTo(MiraOcchi, Punto, Dt, 20.f);
	MiraTesta = Molla(MiraTesta, Mira + 0.6f * Vaga, ViaTesta, (bFisso ? 0.32f : 0.62f) * FMath::Max(0.6f, Lento), Dt);
	TempoBattito += Dt;
	AttesaBattito -= Dt;
	if (AttesaBattito <= 0.f) { AttesaBattito = bFisso ? FMath::FRandRange(3.f, 5.5f) : FMath::FRandRange(1.8f, 4.5f); Batti(); }

	// La mano. Uno schiaffo resta uno schiaffo; tutto il resto parte piano, trema un poco e si posa.
	const float Va = Dt > 0.f ? float((Presa - PresaPrima).Size()) / Dt / Scala : 0.f;
	PresaPrima = Presa;
	VeloceMano = Va > VeloceMano ? Va : FMath::FInterpTo(VeloceMano, Va, Dt, 4.f);
	if (bOccupato || StesoOra < 0.03f) { PresaOra = Presa; ViaPresa = FVector::ZeroVector; }
	else
	{
		const FVector Trema(Caso(0.9f * Ora, 6.f), Caso(0.8f * Ora, 7.f), Caso(1.f * Ora, 8.f));
		PresaOra = Molla(PresaOra, Presa + 0.35f * Scala * Trema, ViaPresa, Movenze::RitardoMano(VeloceMano, Scala), Dt);
	}
	StesoOra = bOccupato ? Steso : Movenze::Molla(StesoOra, Steso, ViaSteso, 0.2f * Lento, Dt);
	PugnoOra = bOccupato ? Pugno : Movenze::Molla(PugnoOra, Pugno, ViaPugno, 0.12f * Lento, Dt);
	// Il polso e morbido: mentre la mano viaggia, le dita restano un poco indietro.
	const FVector Scia = bOccupato ? FVector::ZeroVector : (ViaPresa / (Scala * -70.f)).GetClampedToMaxSize(0.28f);
	DitaOra = FMath::VInterpTo(DitaOra, VersoMano.GetSafeNormal() + Scia, Dt, 7.f);
	PolliceOra = FMath::VInterpTo(PolliceOra, VersoPollice.GetSafeNormal(), Dt, 7.f);
}

float AGigante::Attenzione() const
{
	const APawn* Lui = UGameplayStatics::GetPlayerPawn(this, 0);
	const float Scala = GetActorScale3D().X;
	if (!Lui || Scala < 5.f || !bNato || IsHidden()) { return 0.f; }
	const FVector Qui = Lui->GetActorLocation();
	if (!bOccupato && StesoOra > 0.3f && FVector::Dist(PresaOra, Qui) < 10.f * Scala) { return 1.f; }
	if (bFisso && FVector::Dist(Mira, Qui) < 9.f * Scala) { return 0.7f; }
	return FVector::Dist(VisoOra, Qui) < 75.f * Scala ? 0.35f : 0.f;
}

void AGigante::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Prima.IsEmpty()) { return; }
	Muovi(DeltaSeconds);
	Parla(DeltaSeconds);

	// Il corpo guarda lungo +Y: lo si gira perche il davanti dell'attore sia +X.
	SetActorRotation(VersoOra * FRotator(0.f, -90.f, 0.f).Quaternion());
	Calcola();
	const int32 S = Osso(TEXT("occhio_l")), D = Osso(TEXT("occhio_r"));
	if (S != INDEX_NONE && D != INDEX_NONE)
	{
		AddActorWorldOffset(VisoOra - Corpo->GetComponentTransform().TransformPosition((Posto[S] + Posto[D]) / 2.f));
		Calcola();
	}

	if (Corpo->BoneSpaceTransforms.Num() != Nomi.Num()) { return; }
	auto Intero = [this](int32 i) { return FTransform(Giro[i] * Prima[i].GetRotation(), Posto[i], Prima[i].GetScale3D()); };
	for (int32 i = 0; i < Nomi.Num(); ++i)
	{
		Corpo->BoneSpaceTransforms[i] = Padri[i] < 0 ? Intero(i) : Intero(i).GetRelativeTransform(Intero(Padri[i]));
	}
	Corpo->MarkRefreshTransformDirty();
}
