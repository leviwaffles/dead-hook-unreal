#pragma once
#include "AnimSequencerInstance.h"
#include "AnimSequencerInstanceProxy.h"
#include "DHPose.generated.h"

/** What the body does on top of the recorded movements. Hands are in metres from between the feet: right, up, ahead. */
struct FDHPose { FVector L = FVector(0), R = FVector(0); FVector FL = FVector(0), FR = FVector(0); /** Legs of a man in a fight: where the hips go (right, up, ahead), how far they turn, how much of it. */ FVector Hips = FVector(0); float HipTurn = 0.f, Stand = 0.f; /** Lies there: every bone in the frame of its parent, and nothing else counts. */ TSharedPtr<TArray<FTransform>> Lie; float WF = 0.f, WL = 0.f, WR = 0.f, Twist = 0.f, Lean = 0.f, Tilt = 0.f, Pin = 0.f, FistL = 0.f, FistR = 0.f, Reach = 1.f; /** Which way the fingers and the thumb go, in the frame of the mesh; nothing: in line with the arm. */ FVector AlongL = FVector(0), AlongR = FVector(0), ThumbL = FVector(0), ThumbR = FVector(0); };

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
