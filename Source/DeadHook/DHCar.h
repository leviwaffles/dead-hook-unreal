#pragma once
#include "GameFramework/Pawn.h"
#include "DHCar.generated.h"
class UBoxComponent; class UStaticMeshComponent; class USpotLightComponent; class UPointLightComponent; class UStaticMesh;

/** A car: four sprung wheels under a box. Numbers are in metres in the car's old space: x right, y up, nose to -z. */
UCLASS()
class ADHCar : public APawn
{
	GENERATED_BODY()
public:
	ADHCar();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Sets it down on the ground at a place, nose towards Forward. */
	UFUNCTION(BlueprintCallable, Category = "Car") void Place(FVector Ground, FVector Forward);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FString Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> BodyMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> SteeringMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> WheelMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> TwinMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector2D Axles = FVector2D(-1.5, 1.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector2D Roof = FVector2D(-.6, .8);
	/** Length, half width, height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector Size = FVector(5., .95, 1.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector SteeringAt = FVector(0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector DriverAt = FVector(0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector HeadAt = FVector(.7, .7, -2.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector TailAt = FVector(.7, .8, 2.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Track = .8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float TrackBack = .8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Dual = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float WheelRadius = .33f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Belt = .95f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Rock = .24f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FLinearColor Paint = FLinearColor(.02f, .03f, .05f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Age = .35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Dirt = .5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") bool bLightsOn = false;

	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UBoxComponent> Hull;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UBoxComponent> Cabin;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<USceneComponent> Visual;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UStaticMeshComponent> Steering;
	UPROPERTY(VisibleAnywhere, Category = "Car") TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY(VisibleAnywhere, Category = "Car") TArray<TObjectPtr<USpotLightComponent>> Heads;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UPointLightComponent> Tail;

	float Throttle = 0.f, Brake = 0.f, Steer = 0.f; bool bHandbrake = false, bDriven = false;
	/** Forward speed in metres a second. */
	float Speed = 0.f;
	/** From the car's old space to the ground space of this actor, in centimetres. */
	FVector Spot(const FVector& P) const { return FVector(-P.Z, P.X, P.Y) * 100. - FVector(0, 0, HullZ()); }
private:
	double HullZ() const { return ((Belt + Rock) * .5 + .05) * 100.; }
	void Show(); void Lamps(float BrakeNow); void Drive(float Dt);
	float SteerNow = 0.f, Mass = 1680.f, Push = 11200.f, Top = 60.f, Spin[4] = {}, Comp[4] = { .14f, .14f, .14f, .14f }, Turn[4] = {}, Path = 0.f; FVector LastV = FVector(0); int32 Idle = 0;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HeadMat; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TailMat;
};
