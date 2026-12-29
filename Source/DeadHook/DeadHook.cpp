#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Modules/ModuleManager.h"
#include "MoviePlayer.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SLeafWidget.h"

extern double DHLoadStart;
/** The tow hook on its cable, swinging while a city is being loaded: this thread is busy then, so it is drawn by the other one. */
class SDHHook : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDHHook) {} SLATE_ARGUMENT(FSlateBrush*, Hook) SLATE_ARGUMENT(FSlateFontInfo, Font) SLATE_END_ARGS()
	void Construct(const FArguments& A) { Hook = A._Hook; Font = A._Font; SetCanTick(false); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920., 1080.); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const override
	{
		const FVector2D Sz = G.GetLocalSize(); const double S = Sz.Y / 1080., T = FPlatformTime::Seconds() - DHLoadStart; const float R1 = .17f * FMath::Cos(T * 2.5), R2 = R1 + .13f * FMath::Cos(T * 2.5 - .7); const FVector2D O(Sz.X * .5, 0.), D(-FMath::Sin(R1), FMath::Cos(R1)), At = O + D * 330. * S; const float A = FMath::Clamp((T - .1) * 4., 0., 1.);
		FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor::Black); TArray<FVector2D> P = { O - D * 40. * S, At + D * 4. * S }; FSlateDrawElement::MakeLines(Out, L + 1, G.ToPaintGeometry(), P, ESlateDrawEffect::None, FLinearColor(FColor(0xc9, 0xcc, 0xd0)).CopyWithNewOpacity(A), true, 5.f * S);
		if (Hook) { const FVector2D Z(384. * S, 300. * S), Pv(.5, 18. / 400.); FSlateDrawElement::MakeRotatedBox(Out, L + 2, G.ToPaintGeometry(Z, FSlateLayoutTransform(At - Z * Pv)), Hook, ESlateDrawEffect::None, R2, Z * Pv, FSlateDrawElement::RelativeToElement, FLinearColor(1, 1, 1, A)); }
		FSlateFontInfo F = Font; F.Size = 34.f * .75f * S; FSlateDrawElement::MakeText(Out, L + 2, G.ToPaintGeometry(FVector2D(900. * S, 60. * S), FSlateLayoutTransform(FVector2D(128. * S, Sz.Y - 169. * S))), TEXT("Rain since Tuesday."), F, ESlateDrawEffect::None, FLinearColor(.72f, .77f, .83f, .30f)); return L + 3;
	}
private:
	FSlateBrush* Hook = nullptr; FSlateFontInfo Font;
};
class FDeadHook : public FDefaultGameModuleImpl
{
	FSlateBrush Brush; TStrongObjectPtr<UTexture2D> Tex; TStrongObjectPtr<UFont> Font; TStrongObjectPtr<UFontFace> Face;
	virtual void StartupModule() override { if (!IsRunningDedicatedServer() && !IsRunningCommandlet()) FCoreUObjectDelegates::PreLoadMap.AddRaw(this, &FDeadHook::Show); }
	void Show(const FString&)
	{
		if (GIsEditor || !IsMoviePlayerEnabled() || !GetMoviePlayer()) return; if (!Tex) { Tex.Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Hook.Hook"))); Face.Reset(LoadObject<UFontFace>(nullptr, TEXT("/Game/Fonts/Face_BarlowCond.Face_BarlowCond"))); if (Tex) { Brush.SetResourceObject(Tex.Get()); Brush.ImageSize = FVector2D(512., 400.); Brush.DrawAs = ESlateBrushDrawType::Image; } if (Face) { Font.Reset(NewObject<UFont>()); Font->FontCacheType = EFontCacheType::Runtime; FCompositeFont* C = &Font->GetMutableInternalCompositeFont(); C->DefaultTypeface.Fonts.AddDefaulted_GetRef().Name = TEXT("Regular"); C->DefaultTypeface.Fonts[0].Font = FFontData(Face.Get()); } }
		if (DHLoadStart <= 0.) DHLoadStart = FPlatformTime::Seconds(); FLoadingScreenAttributes A; A.bAutoCompleteWhenLoadingCompletes = true; A.bMoviesAreSkippable = false; A.MinimumLoadingScreenDisplayTime = 0.f; A.WidgetLoadingScreen = SNew(SDHHook).Hook(Tex ? &Brush : nullptr).Font(Font ? FSlateFontInfo(Font.Get(), 25.f) : FCoreStyle::GetDefaultFontStyle("Regular", 24)); GetMoviePlayer()->SetupLoadingScreen(A);
	}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FDeadHook, DeadHook, "DeadHook");
