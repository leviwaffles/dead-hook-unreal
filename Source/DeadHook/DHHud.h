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
	struct FItem { FString Left, Right, Under; bool bOn = true; TFunction<void()> Do; TFunction<void(int32)> Turn; };
	enum EFace { Plain, Bold, Big, Neon }; UPROPERTY() TObjectPtr<class UFont> Faces[4]; UPROPERTY() TArray<TObjectPtr<UObject>> Hold; UPROPERTY() TObjectPtr<class ACameraActor> Cam; UPROPERTY() TObjectPtr<class UAudioComponent> Music; FString Playing, Back; int32 Station = 0, Track = 0; float DialFor = 0.f;
	float S = 1.f, Since = 0.f, Scroll = 0.f, Zoom = 1.f; int32 Sel = 0; double Rep = 0.; uint64 RepFrame = 0; FVector2D WasMouse = FVector2D(0); FVector2D Text(const FString& T, float X, float Y, float Size, FLinearColor C, EFace F = Plain, float Align = 0.f, float Wide = 0.f); FVector2D Size(const FString& T, float Sz, EFace F); void Box(float X, float Y, float W, float H, FLinearColor C) { DrawRect(C, X, Y, W, H); }
	void Build(TArray<FItem>& I, FString& Title, FString& Foot); void Menu(); void Map(); void Play(); void Mood(); TArray<FString> Wrap(const FString& T, float Sz, EFace F, float Wide); void Start(int32 Night, int32 From);
};
