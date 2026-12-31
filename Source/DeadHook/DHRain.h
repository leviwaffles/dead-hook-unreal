#pragma once
#include "GameFramework/Actor.h"
#include "DHRain.generated.h"

/** The falling rain. The material moves the drops round the camera; this only keeps the mesh there so it is never cut out of view. */
UCLASS()
class ADHRain : public AActor
{
	GENERATED_BODY()
public:
	ADHRain();
	virtual void Tick(float Dt) override;
	UPROPERTY(VisibleAnywhere, Category = "Dead Hook") TObjectPtr<class UStaticMeshComponent> Drops; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Mat; bool bRoofed = false;
};
