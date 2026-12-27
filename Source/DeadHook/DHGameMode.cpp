#include "DHGameMode.h"
#include "DHHud.h"
#include "DHNick.h"
#include "DHTown.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

ADHGameMode::ADHGameMode() { PrimaryActorTick.bCanEverTick = true; DefaultPawnClass = ADHNick::StaticClass(); HUDClass = ADHHud::StaticClass(); }

void ADHGameMode::BeginPlay()
{
	Super::BeginPlay(); FString File; TArray<FString> Lines;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Shots="), File) || !FFileHelper::LoadFileToStringArray(Lines, *File)) return;
	Folder = FPaths::GetPath(File); FParse::Value(FCommandLine::Get(), TEXT("Settle="), Settle);
	for (const FString& L : Lines)
	{
		TArray<FString> P; L.ParseIntoArrayWS(P); if (P.Num() < 7) continue; auto N = [&P](int32 I) { return FCString::Atof(*P[I]); };
		Shots.Add({ P[0], FVector(N(1), N(3), N(2)) * 100., FRotator(N(4), N(5), 0.), N(6) });
	}
	Cam = GetWorld()->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
}

void ADHGameMode::Tick(float Dt)
{
	Super::Tick(Dt); if (!Cam) return;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return;
	if (Now < 0 || Frames > Settle + 3)
	{
		if (Now >= 0) UE_LOG(LogTemp, Display, TEXT("SHOT %s %.1f ms a frame"), *Shots[Now].Name, (Since) * 1000. / FMath::Max(1, Counted));
		if (++Now >= Shots.Num()) { UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, true); Cam = nullptr; return; }
		Cam->SetActorLocationAndRotation(Shots[Now].At, Shots[Now].Look); Cam->GetCameraComponent()->SetFieldOfView(Shots[Now].Fov); PC->SetViewTarget(Cam); Frames = 0; Since = 0.; Counted = 0;
	}
	if (ADHTown* T = ADHTown::Get(this)) if (Frames > 0 && Frames < 5 && !T->Settled() && ++Waits < 3000) return; Waits = 0;
	if (++Frames == Settle) FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Shots[Now].Name + TEXT(".png")), false, false);
	if (Frames == Settle - 12 && FParse::Param(FCommandLine::Get(), TEXT("Profile"))) UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("ProfileGPU"));
	if (Frames > Settle / 2 && Frames < Settle) { Since += FApp::GetDeltaTime(); Counted++; }
}
