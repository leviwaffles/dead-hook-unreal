#include "DHHud.h"
#include "DHCar.h"
#include "DHNick.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"

void ADHHud::DrawHUD()
{
	Super::DrawHUD(); const ADHNick* N = Cast<ADHNick>(GetOwningPawn()); if (!N || !Canvas || FCString::Strifind(FCommandLine::Get(), TEXT("Shots="))) return;
	const float S = Canvas->SizeY / 1080.f; UFont* F = GEngine->GetLargeFont();
	if (N->Car) DrawText(FString::Printf(TEXT("%d MPH"), FMath::RoundToInt(FMath::Abs(N->Car->Speed) * 2.237f)), FLinearColor(.75f, .72f, .62f, .85f), Canvas->SizeX - 190.f * S, Canvas->SizeY - 80.f * S, F, 1.6f * S);
	else if (!N->Hint.IsEmpty()) DrawText(N->Hint, FLinearColor(.85f, .82f, .72f, .9f), Canvas->SizeX * .5f - 55.f * S, Canvas->SizeY * .72f, F, 1.4f * S);
}
