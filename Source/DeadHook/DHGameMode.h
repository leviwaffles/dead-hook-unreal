#pragma once
#include "GameFramework/GameModeBase.h"
#include "DHGameMode.generated.h"

/** With -Shots=<file> it takes the pictures listed there and closes: name x y z pitch yaw fov, in metres as in the old game (y up). */
UCLASS()
class ADHGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ADHGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
private:
	struct FShot { FString Name; FVector At; FRotator Look; float Fov; };
	TArray<FShot> Shots; int32 Now = -1; int32 Waits = 0, Frames = 0; int32 Settle = 150; FString Folder; double Since = 0.; int32 Counted = 0;
	UPROPERTY() TObjectPtr<class ACameraActor> Cam;
};
