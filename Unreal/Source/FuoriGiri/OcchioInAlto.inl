// L'occhio in alto: chi e grande e vicino, e cosa sta facendo. Va incluso in CilindroHUD.cpp dopo gli attrezzi di disegno.
// Socchiuso e inquieto: cerca. Aperto e ambra: guarda proprio Elia. Spalancato e rosso: allunga la mano.
namespace
{
	// C: centro. R: mezza larghezza. Aperto: 0 chiuso, 1 spalancato. Verso: dove guarda, da -1 a 1. Allarme: da 0 a 1.
	void Occhio(FLista& L, const FVector2D& C, float R, float Aperto, const FVector2D& Verso, float Allarme, float Tempo, float Alfa)
	{
		const FLinearColor Tinta = Allarme < 0.7f ? FMath::Lerp(Latte, Ambra, FMath::Clamp((Allarme - 0.35f) / 0.35f, 0.f, 1.f)) : FMath::Lerp(Ambra, Rosso, FMath::Clamp((Allarme - 0.7f) / 0.25f, 0.f, 1.f));
		auto Tono = [&](float Q, float A) { return FLinearColor(Tinta.R * Q, Tinta.G * Q, Tinta.B * Q, A * Alfa); };
		auto Sopra = [&](float X) { return -R * 0.60f * Aperto * FMath::Pow(FMath::Max(0.f, 1.f - X * X), 0.85f); };
		auto Sotto = [&](float X) { return R * 0.40f * Aperto * FMath::Pow(FMath::Max(0.f, 1.f - X * X), 1.05f); };
		// Tutto quello che sta dentro finisce alle palpebre.
		auto Dentro = [&](const FVector2D& P)
		{
			const float X = FMath::Clamp(float(P.X - C.X) / R, -1.f, 1.f);
			return FVector2D(C.X + X * R, C.Y + FMath::Clamp(float(P.Y - C.Y), Sopra(X), Sotto(X)));
		};
		constexpr int32 Passi = 36;

		// Il bulbo: vetro scuro, piu chiaro nel mezzo.
		for (int32 k = 0; k < Passi; ++k)
		{
			const float X0 = -1.f + 2.f * k / Passi, X1 = -1.f + 2.f * (k + 1) / Passi;
			auto Bulbo = [&](float X, float Q) { const float V = Q * (1.f - 0.55f * X * X); return FLinearColor(0.20f * V, 0.185f * V, 0.17f * V, 0.88f * Alfa); };
			const FVector2D A0(C.X + X0 * R, C.Y + Sopra(X0)), A1(C.X + X1 * R, C.Y + Sopra(X1)), M0(C.X + X0 * R, C.Y), M1(C.X + X1 * R, C.Y), B0(C.X + X0 * R, C.Y + Sotto(X0)), B1(C.X + X1 * R, C.Y + Sotto(X1));
			Quattro(L, A0, Bulbo(X0, 0.15f), A1, Bulbo(X1, 0.15f), M1, Bulbo(X1, 1.f), M0, Bulbo(X0, 1.f));
			Quattro(L, M0, Bulbo(X0, 1.f), M1, Bulbo(X1, 1.f), B1, Bulbo(X1, 0.55f), B0, Bulbo(X0, 0.55f));
		}

		// L'iride, con le sue fibre; la pupilla si stringe quando la mano parte.
		const FVector2D I = C + FVector2D(Verso.X * R * 0.40f, Verso.Y * R * 0.13f);
		const float Ri = R * 0.43f, Rp = Ri * FMath::Lerp(0.50f, 0.30f, FMath::Clamp((Allarme - 0.6f) / 0.4f, 0.f, 1.f));
		auto Anello = [&](float R0, const FLinearColor& C0, float R1, const FLinearColor& C1)
		{
			for (int32 k = 0; k < 48; ++k)
			{
				const FVector2D D0 = Raggio(7.5f * k), D1 = Raggio(7.5f * (k + 1));
				Quattro(L, Dentro(I + D0 * R0), C0, Dentro(I + D0 * R1), C1, Dentro(I + D1 * R1), C1, Dentro(I + D1 * R0), C0);
			}
		};
		Anello(0.f, FLinearColor(0.f, 0.f, 0.f, Alfa), Rp, FLinearColor(0.f, 0.f, 0.f, Alfa));
		Anello(Rp, Tono(0.30f, 1.f), Ri * 0.68f, Tono(0.95f, 1.f));
		Anello(Ri * 0.68f, Tono(0.95f, 1.f), Ri, Tono(0.16f, 1.f));
		Anello(Ri, Tono(0.05f, 0.9f), Ri * 1.10f, Tono(0.05f, 0.f));
		for (int32 k = 0; k < 30; ++k)
		{
			const FVector2D D = Raggio(12.f * k + 5.f * FMath::Sin(9.7f * k));
			const float Q = k % 3 == 0 ? 1.35f : 0.35f;
			Tratto(L, Dentro(I + D * Rp * 1.08f), Dentro(I + D * Ri * (k % 2 ? 0.86f : 0.74f)), R * 0.018f, Tono(Q, 0.5f), Tono(Q, 0.f));
		}
		// L'ombra della palpebra e un riflesso di finestra.
		for (int32 k = 0; k < Passi; ++k)
		{
			const float X0 = -1.f + 2.f * k / Passi, X1 = -1.f + 2.f * (k + 1) / Passi, Alta = R * 0.24f * Aperto;
			const FVector2D A0(C.X + X0 * R, C.Y + Sopra(X0)), A1(C.X + X1 * R, C.Y + Sopra(X1));
			Quattro(L, A0, FLinearColor(0.f, 0.f, 0.f, 0.75f * Alfa), A1, FLinearColor(0.f, 0.f, 0.f, 0.75f * Alfa), Dentro(A1 + FVector2D(0.f, Alta)), FLinearColor(0.f, 0.f, 0.f, 0.f), Dentro(A0 + FVector2D(0.f, Alta)), FLinearColor(0.f, 0.f, 0.f, 0.f));
		}
		if (Aperto > 0.35f)
		{
			const FVector2D Z = I + FVector2D(-Ri * 0.34f, -Ri * 0.36f);
			Corona(L, Z, 0.f, FLinearColor(1.f, 1.f, 1.f, 0.85f * Alfa), Ri * 0.17f, FLinearColor(1.f, 1.f, 1.f, 0.f), 0.f, 360.f, 18);
		}

		// Le palpebre: piu spesse nel mezzo, sottili agli angoli. E la piega sopra.
		for (int32 k = 0; k < Passi; ++k)
		{
			const float X0 = -1.f + 2.f * k / Passi, X1 = -1.f + 2.f * (k + 1) / Passi, M = (X0 + X1) / 2.f, Peso = 1.f - 0.75f * M * M;
			Tratto(L, FVector2D(C.X + X0 * R, C.Y + Sopra(X0)), FVector2D(C.X + X1 * R, C.Y + Sopra(X1)), R * 0.095f * Peso, Tono(1.f, 1.f), Tono(1.f, 1.f));
			Tratto(L, FVector2D(C.X + X0 * R, C.Y + Sotto(X0)), FVector2D(C.X + X1 * R, C.Y + Sotto(X1)), R * 0.05f * Peso, Tono(0.8f, 0.7f), Tono(0.8f, 0.7f));
			if (FMath::Abs(M) < 0.8f) { const float A = 0.4f * (1.f - M * M / 0.64f); Tratto(L, FVector2D(C.X + X0 * R, C.Y + Sopra(X0 * 0.95f) - R * 0.17f), FVector2D(C.X + X1 * R, C.Y + Sopra(X1 * 0.95f) - R * 0.17f), R * 0.035f, Tono(0.8f, A), Tono(0.8f, A)); }
		}

		// Un contagiri anche qui: le tacche si accendono quanto piu Elia e in vista.
		for (int32 k = 0; k < 11; ++k)
		{
			const float F = k / 10.f;
			const FVector2D D = Raggio(-152.f + 124.f * F);
			const bool bAccesa = Allarme >= 0.12f + 0.80f * F;
			const FLinearColor Q = bAccesa ? Con(F < 0.62f ? Latte : F < 0.85f ? Ambra : Rosso, 0.95f * Alfa) : Con(Latte, 0.16f * Alfa);
			const FVector2D P = C + FVector2D(0.f, R * 0.12f);
			Tratto(L, P + D * R * 1.22f, P + D * R * (k % 5 == 0 ? 1.42f : 1.34f), R * 0.05f, Q, Q);
		}
		// La mano parte: due onde rosse.
		if (Allarme > 0.9f)
		{
			for (int32 k = 0; k < 2; ++k)
			{
				const float F = FMath::Frac(1.3f * Tempo + 0.5f * k);
				Cerchio(L, C, R * (1.5f + 0.9f * F), 0.f, 360.f, R * 0.05f, Con(Rosso, 0.55f * FMath::Square(1.f - F) * Alfa), 48);
			}
		}
	}
}
