#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CilindroHUD.generated.h"

class ACapitoloGameMode;
class UMaterialInstanceDynamic;

// L'interfaccia nasce dal titolo: un contagiri. Le forme le disegna il materiale MI_quadrante (importa_sala.py).
UCLASS()
class FUORIGIRI_API ACilindroHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	enum EModo { Contagiri, Velo, Tasto, PuntoTondo, Filo };

	// Senza un UFont "a tempo reale" Unreal scarta il testo in silenzio, anche se il carattere e un altro.
	UPROPERTY() TObjectPtr<class UFont> Contenitore;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Fogli;
	int32 Usati = 0; // quanti fogli in questo fotogramma: ognuno tiene i suoi valori

	void Disegna(EModo Modo, float X, float Y, float W, float H, float Alfa, float Riempi = 0.f, const FLinearColor& Colore = FLinearColor::White);
	// Aria: spazio in piu tra le lettere. Rende la larghezza.
	float Scrivi(const FString& Testo, float X, float Y, float Corpo, const FLinearColor& Colore, const TCHAR* Peso = TEXT("Regular"), float Aria = 0.f);
	float Largo(const FString& Testo, float Corpo, const TCHAR* Peso = TEXT("Regular"), float Aria = 0.f) const;
	// Un tasto con accanto cosa fa. Rende dove finisce.
	float Comando(const FString& Nome, const FString& Cosa, float X, float Y, float S, float Alfa);
	void Menu(class ACilindroController& Regia, float W, float H, float S);
	void Quadrante(ACilindroController& Regia, const FVector2D& C, float R, float S, float Passo, float Alfa);
	void Bullone(const FVector2D& C, float R, float Gradi, float S, float Alfa);
	void Didascalia(const ACilindroController& Regia, FString& Testa, FString& Testo) const;
	void Insegna(float X, float Y, float Corpo, float Alfa);
	void Strada(ACilindroController& Regia, const FVector2D& O, float Lato, float S, float Passo, float Alfa);
	void Capitoli(ACilindroController& Regia, float X, float Y, float S, float Passo);
	void Righe(ACilindroController& Regia, float X, float Y, float S, float Passo, const FVector2D& Centro, float Raggio_);
	void Centrato(const FString& Testo, float Mezzo, float Y, float Largo_, float Corpo, const FLinearColor& Colore);
	// Disegna i triangoli raccolti e svuota la lista. Luce: si sommano a quello che c'e sotto.
	void Stendi(TArray<struct FCanvasUVTri>& Lista, bool bLuce = false);
	// Quello che si disegna dentro Cosa gira attorno al perno, scritte comprese.
	void Girata(const FVector2D& Perno, float Gradi, TFunctionRef<void()> Cosa);
	void Favilla(const FVector2D& Da, int32 Quante, float S);
	void AggiornaBraci(float Passo, float W, float H, float S, float Alfa);
	void Comandi(float X, float Y, float S);
	void Suggerimenti(float X, float Y, float Largo_, float S);
	float Paragrafo(const FString& Testo, float X, float Y, float Largo_, float Corpo, const FLinearColor& Colore, const TCHAR* Peso = TEXT("Regular"));
	void DisegnaSchizzo(const ACapitoloGameMode& Gioco, float W, float H, float S);
	// Un segmento a penna, con i bordi morbidi.
	void Penna(const FVector2D& Da, const FVector2D& A, float Peso, const FLinearColor& Colore);
	void Invito(const ACapitoloGameMode& Gioco, float W, float H, float S, float Delta);
	void OcchioInAlto(const ACapitoloGameMode& Gioco, float W, float S, float Delta);
	void Foglietto(const ACapitoloGameMode& Gioco, float W, float H, float S);

	TArray<float> Accese;  // quanto e illuminata ogni riga del menu
	int32 PaginaPrima = -1;
	float MenuDa = 0.f, MenuOra = 0.f;
	struct FBrace { FVector2D Dove = FVector2D::ZeroVector, Via = FVector2D::ZeroVector; float Eta = 0.f, Durata = 1.f, Peso = 1.f; };
	TArray<FBrace> Braci;                                   // le scintille del menu
	float AttesaBrace = 0.f, Ombra = 0.1f, GrandeAlfa = 0.f;
	float Angolo = 262.f, AngoloVia = 0.f;                  // la lancetta, che va a molla
	float Dado = 0.f, DadoVerso = 0.f, DadoVia = 0.f;       // il bullone al centro
	int32 SceltaPrima = -1;
	float SceltaDa = 0.f, ClicVisto = 0.f;
	FVector2D Segnale = FVector2D::ZeroVector;              // il mirino sull'auto disegnata

	FVector2D Posto = FVector2D::ZeroVector; // dove sta il contagiri: insegue il punto senza scatti
	FString Voce;
	float Presenza = 0.f;
	float Giri = 0.f;
	float Compiuto = 1.f;   // da 0 a 1 dopo aver finito: l'anello si apre e svanisce
	int32 Ultimo = -1;
	FString ConsiglioOra, ObiettivoOra;
	float ConsiglioAlfa = 0.f, ObiettivoAlfa = 0.f, ObiettivoDa = 0.f;
	int32 OcchioGrado = 0;                                  // 0 nessuno, 1 cerca, 2 guarda, 3 prende
	float OcchioDa = -9.f, OcchioAlfa = 0.f, OcchioAllarme = 0.f, OcchioAperto = 0.f, OcchioColpo = 0.f;
	FVector2D OcchioVerso = FVector2D::ZeroVector;
};
