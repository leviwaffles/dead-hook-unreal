#pragma once
#include "AnimSequencerInstance.h"
#include "AnimSequencerInstanceProxy.h"
#include "DHPose.generated.h"

/** What the body does on top of the recorded movements. Hands are in metres from between the feet: right, up, ahead. */
struct FDHPose { FVector L = FVector(0), R = FVector(0); FVector FL = FVector(0), FR = FVector(0); float WF = 0.f, WL = 0.f, WR = 0.f, Twist = 0.f, Lean = 0.f, Tilt = 0.f, Pin = 0.f, FistL = 0.f, FistR = 0.f, Reach = 1.f; };

struct FDHPoseProxy : public FAnimSequencerInstanceProxy
{
	FDHPose Pose; using FAnimSequencerInstanceProxy::FAnimSequencerInstanceProxy;
	virtual void PreUpdate(UAnimInstance* In, float Dt) override; virtual bool Evaluate(FPoseContext& Out) override;
};
UCLASS(transient)
class UDHPoseAnim : public UAnimSequencerInstance
{
	GENERATED_BODY()
public:
	UDHPoseAnim(const FObjectInitializer& O) : Super(O) {} FDHPose Pose; protected: virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FDHPoseProxy(this); }
};
