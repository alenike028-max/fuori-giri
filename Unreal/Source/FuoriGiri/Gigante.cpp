#include "Gigante.h"

#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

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
	const float Respiro = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.5f);
	const float Palpebra = TempoBattito < 0.2f ? FMath::Sin(PI * TempoBattito / 0.2f) : 0.f;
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
		if (Nome.StartsWith(TEXT("spine"))) { Q = AttornoA(FVector::XAxisVector, -0.5f * Chino - 0.6f * Respiro); }
		else if (Nome == TEXT("neck")) { Q = Volgi(Sopra, Posto[i], Testa, 0.45f, 35.f) * AttornoA(Avanti, 0.4f * Piega); }
		else if (Nome == TEXT("head")) { Q = Volgi(Sopra, Posto[i] + Sopra.RotateVector(FVector(0.f, 9.f, 7.f)), Testa, 0.92f, 50.f) * AttornoA(Avanti, 0.6f * Piega); }
		else if (Nome.StartsWith(TEXT("occhio"))) { Q = Volgi(Sopra, Posto[i], Occhi, 1.f, 30.f); }
		else if (Nome.StartsWith(TEXT("palpebra")))
		{
			// La palpebra accompagna l'occhio quando guarda in basso, e si apre di piu se ha visto qualcosa.
			const FVector D = Sopra.UnrotateVector(Occhi - Posto[i]).GetSafeNormal();
			const float Giu = FMath::Clamp(-FMath::RadiansToDegrees(FMath::Asin(D.Z)) * 0.55f, -6.f, 14.f) - (bFisso ? 4.f : 0.f);
			Q = AttornoA(FVector::XAxisVector, -FMath::Lerp(Giu, 33.f, Palpebra));
		}
		else if (i == Braccio && Steso > 0.f)
		{
			// Braccio: spalla, gomito e polso formano un triangolo; il gomito va di lato e indietro.
			const FVector Dita = Mondo.InverseTransformVectorNoScale(VersoMano).GetSafeNormal();
			const FVector ARiposo = Posto[i] + Sopra.RotateVector(Rif(Mano) - Rif(i));
			PostoPolso = FMath::Lerp(ARiposo, Mondo.InverseTransformPosition(Presa) - Dita * Polpastrelli, Steso);
			const float A = (Rif(Gomito) - Rif(Braccio)).Size(), B = (Rif(Mano) - Rif(Gomito)).Size();
			const FVector Dir = (PostoPolso - Posto[i]).GetSafeNormal();
			const float Lungo = FMath::Clamp((PostoPolso - Posto[i]).Size(), FMath::Abs(A - B) + 1.f, A + B - 0.5f);
			PostoPolso = Posto[i] + Dir * Lungo;
			const FVector Fuori = FMath::Lerp(Sopra.RotateVector(Rif(Gomito) - Rif(i)).GetSafeNormal(), FVector(-0.6f, -0.8f, -0.3f), Steso);
			const float Lungi = (A * A - B * B + Lungo * Lungo) / (2.f * Lungo);
			PostoGomito = Posto[i] + Dir * Lungi + FVector::VectorPlaneProject(Fuori, Dir).GetSafeNormal() * FMath::Sqrt(FMath::Max(0.f, A * A - Lungi * Lungi));
			Giro[i] = FQuat::FindBetweenVectors(Rif(Gomito) - Rif(i), PostoGomito - Posto[i]);
			continue;
		}
		else if (i == Gomito && Steso > 0.f)
		{
			Giro[i] = FQuat::FindBetweenVectors(Rif(Mano) - Rif(i), PostoPolso - Posto[i]);
			continue;
		}
		else if (i == Mano && Steso > 0.f)
		{
			const FVector Dita = Mondo.InverseTransformVectorNoScale(VersoMano).GetSafeNormal();
			const FQuat Voluta = Terna(Dita, Mondo.InverseTransformVectorNoScale(VersoPollice)) * Terna(Rif(Nocca) - Rif(i), Rif(Pollice) - Rif(Nocca)).Inverse();
			Giro[i] = FQuat::Slerp(Sopra, Voluta, Steso);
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
					Chiuso = bPollice ? FMath::Lerp(2.f, 12.f, Pugno) : bIndice ? FMath::Lerp(12.f, 30.f, Pugno) : Nome.StartsWith(TEXT("medio")) ? 40.f : 50.f;
					Giu = bPollice ? FMath::Lerp(2.f, 14.f, Pugno) : 0.f;
				}
				else if (Lato < 0.f) { Chiuso = FMath::Lerp(FMath::Lerp(14.f, -5.f, Steso), bPollice ? 16.f : 48.f, Pugno); }
				Q = AttornoA(FVector::XAxisVector, -Giu) * AttornoA(FVector::ZAxisVector, Lato * Chiuso);
			}
		}
		Giro[i] = Sopra * Q;
	}
}

void AGigante::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Prima.IsEmpty()) { return; }

	// Chi non ha ancora visto niente guarda qua e la, a scatti; chi ha visto resta fermo.
	const float Scala = GetActorScale3D().X;
	AttesaVaga -= DeltaSeconds;
	if (AttesaVaga <= 0.f)
	{
		AttesaVaga = FMath::FRandRange(0.5f, 1.4f);
		Vaga = FMath::VRand() * FVector(1.f, 1.f, 0.5f) * (bFisso ? 0.15f : 9.f) * Scala;
	}
	if (!bNato) { bNato = true; MiraTesta = MiraOcchi = Mira; }
	MiraOcchi = FMath::VInterpTo(MiraOcchi, Mira + Vaga, DeltaSeconds, 16.f);
	MiraTesta = FMath::VInterpTo(MiraTesta, Mira + 0.6f * Vaga, DeltaSeconds, bFisso ? 4.f : 2.f);
	TempoBattito += DeltaSeconds;
	AttesaBattito -= DeltaSeconds;
	if (AttesaBattito <= 0.f) { AttesaBattito = bFisso ? FMath::FRandRange(3.f, 5.f) : FMath::FRandRange(1.5f, 4.f); Batti(); }

	// Il corpo guarda lungo +Y: lo si gira perche il davanti dell'attore sia +X.
	SetActorRotation(Verso.Quaternion() * FRotator(0.f, -90.f, 0.f).Quaternion());
	Calcola();
	const int32 S = Osso(TEXT("occhio_l")), D = Osso(TEXT("occhio_r"));
	if (S != INDEX_NONE && D != INDEX_NONE)
	{
		AddActorWorldOffset(Viso - Corpo->GetComponentTransform().TransformPosition((Posto[S] + Posto[D]) / 2.f));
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
