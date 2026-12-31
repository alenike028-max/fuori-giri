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
	void Capitoli(ACilindroController& Regia, float X, float Y, float S, float Passo);
	void Righe(ACilindroController& Regia, float X, float Y, float S, float Passo);
	void Comandi(float X, float Y, float S);
	void DisegnaSchizzo(const ACapitoloGameMode& Gioco, float W, float H, float S);
	// Un segmento a penna, con i bordi morbidi.
	void Penna(const FVector2D& Da, const FVector2D& A, float Peso, const FLinearColor& Colore);
	void Invito(const ACapitoloGameMode& Gioco, float W, float H, float S, float Delta);

	TArray<float> Accese;  // quanto e illuminata ogni riga del menu
	int32 PaginaPrima = -1;
	float MenuDa = 0.f, MenuOra = 0.f, Lancetta = 0.f;

	FVector2D Posto = FVector2D::ZeroVector; // dove sta il contagiri: insegue il punto senza scatti
	FString Voce;
	float Presenza = 0.f;
	float Giri = 0.f;
	float Compiuto = 1.f;   // da 0 a 1 dopo aver finito: l'anello si apre e svanisce
	int32 Ultimo = -1;
	FString ConsiglioOra, ObiettivoOra;
	float ConsiglioAlfa = 0.f, ObiettivoAlfa = 0.f, ObiettivoDa = 0.f;
};
