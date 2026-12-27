#include "DHHud.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"

void ADHHud::DrawHUD()
{
	Super::DrawHUD(); const ADHNick* N = Cast<ADHNick>(GetOwningPawn()); if (!N || !Canvas || FCString::Strifind(FCommandLine::Get(), TEXT("Shots="))) return;
	const float S = Canvas->SizeY / 1080.f * 1.7f; UFont* F = GEngine->GetLargeFont();
	if (N->Car) DrawText(FString::Printf(TEXT("%d MPH"), FMath::RoundToInt(FMath::Abs(N->Car->Speed) * 2.237f)), FLinearColor(.75f, .72f, .62f, .85f), Canvas->SizeX - 190.f * S, Canvas->SizeY - 80.f * S, F, 1.6f * S);
	else if (!N->Hint.IsEmpty()) DrawText(N->Hint, FLinearColor(.85f, .82f, .72f, .9f), Canvas->SizeX * .5f - 55.f * S, Canvas->SizeY * .72f, F, 1.4f * S);
	const ADHCity* C = ADHCity::Get(this); if (!C) return; auto Middle = [&](const FString& T, float Y, float Big, FLinearColor Q) { float W = 0.f, H = 0.f; GetTextSize(T, W, H, F, Big * S); DrawText(T, FLinearColor(0, 0, 0, Q.A * .7f), (Canvas->SizeX - W) * .5f + 2.f, Canvas->SizeY * Y + 2.f, F, Big * S); DrawText(T, Q, (Canvas->SizeX - W) * .5f, Canvas->SizeY * Y, F, Big * S); };
	if (C->Fade > 0.f) DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(FMath::Min((4.f - C->Fade) / 1.6f, C->Fade / 1.2f), 0.f, 1.f)), 0, 0, Canvas->SizeX, Canvas->SizeY);
	if (C->MessageFor > 0.f) Middle(C->Message, .16f, C->Fade > 0.f ? 3.f : 1.5f, FLinearColor(.88f, .84f, .74f, FMath::Min(1.f, C->MessageFor)));
	if (N->Car && !N->Hint.IsEmpty()) Middle(N->Hint, .72f, 1.4f, FLinearColor(.85f, .82f, .72f, .9f));
	DrawText(FString::Printf(TEXT("$%d"), C->Money), FLinearColor(.62f, .74f, .52f, .9f), 46.f * S, 40.f * S, F, 1.6f * S);
	for (int32 I = 0; I < 3 && C->Wanted > 0; I++) { const bool bOn = I < C->Wanted, bBlink = C->bSeen && FMath::Fmod(GetWorld()->GetTimeSeconds(), .7f) < .35f; DrawRect(bOn ? (bBlink ? FLinearColor(.25f, .4f, 1.f, .95f) : FLinearColor(.95f, .12f, .08f, .95f)) : FLinearColor(.2f, .2f, .2f, .5f), Canvas->SizeX - (180.f - I * 46.f) * S, 44.f * S, 34.f * S, 14.f * S); }
	if (C->Wanted > 0) DrawText(TEXT("WANTED"), FLinearColor(.9f, .86f, .76f, .9f), Canvas->SizeX - 180.f * S, 66.f * S, F, 1.f * S);
}
