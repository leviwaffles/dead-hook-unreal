#pragma once
#include "GameFramework/HUD.h"
#include "Fonts/SlateFontInfo.h"
#include "DHHud.generated.h"

/** All that is drawn over the picture: prompts, words, the job, the map and every menu. */
UCLASS()
class ADHHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override; void Weapons(class ADHNick& N, class UDHState& Q); float RingIn = 0.f; UPROPERTY() TMap<FString, TObjectPtr<class UTexture2D>> Pics; virtual void BeginPlay() override; void Open(const FString& What); FString Page;
private:
	struct FItem { FString Left, Right, Under; bool bOn = true; TFunction<void()> Do; TFunction<void(int32)> Turn; /** A setting: what it says, how far along, and where the mouse puts it. */ FString Value; float Part = -1.f; TFunction<void(float)> Set; bool bHead = false, bOff = false, bEnd = false, bNews = false; };
	struct FLook { FString Title, Sub, Sub2; bool bSubLit = false; float TitleSize = 84.f, Row = 40.f, Dark = .78f, Gap = 14.f, High = 0.f, Bar = -1.f; FLinearColor Tint = FLinearColor(FColor(219, 227, 235)); TArray<TPair<FString, FString>> Facts; TArray<TArray<FString>> Grid; };
	enum EFace { Plain, Bold, Big, Neon, Lime }; void Paper1(); UPROPERTY() TObjectPtr<class UFont> Faces[5]; UPROPERTY() TArray<TObjectPtr<UObject>> Hold; UPROPERTY() TObjectPtr<class ACameraActor> Cam; UPROPERTY() TObjectPtr<class UAudioComponent> Music; FString Playing, Back; int32 Station = 0, Track = 0; float DialFor = 0.f;
	float S = 1.f, Since = 0.f, Scroll = 0.f; double Zoom = -1., Dragged = 0.; FVector2D Mid = FVector2D(0); bool bPlaces = true, bGrip = false; TArray<FVector2D> Way; int32 StaySel = -1; float StayScroll = 0.f; /** The name of the night, for the first few seconds; coming out of the black. */ float CardFor = 0.f, FadeIn = 1.f, Lit = 0.f, ShownHp = 100.f, CarFor = 0.f, Beat = 0.f; FString WasTask; int32 WasWanted = 0, LostCash = 0; bool bCarded = false, bBeaten = false; TWeakObjectPtr<class ADHCar> LastCar; int32 Sel = 0; double Rep = 0.; uint64 RepFrame = 0; FVector2D WasMouse = FVector2D(0); FVector2D Text(const FString& T, float X, float Y, float Size, FLinearColor C, EFace F = Plain, float Align = 0.f, float Wide = 0.f); FVector2D Size(const FString& T, float Sz, EFace F); void Box(float X, float Y, float W, float H, FLinearColor C) { DrawRect(C, X, Y, W, H); }
	void Build(TArray<FItem>& I, FLook& L); void Glow(const FString& T, float X, float Y, float Z, int32 Out, FLinearColor C); void Poly(const TArray<FVector2D>& P, FLinearColor C); void Hook(float A); void Diamond(const FVector& P, const FVector& Me, FLinearColor C); void Arrows(class ADHCity* C, class ADHNick* N); static TArray<FVector2D> Route(const FVector2D& A, const FVector2D& B); void Menu(); void Map(); /** Below the street: the loop on a sheet of its own, with every car of every train. */ void LineMap(); bool bStreet = false; void Play(); void Mood(); TArray<FString> Wrap(const FString& T, float Sz, EFace F, float Wide); void Start(int32 Night, int32 From);
};
