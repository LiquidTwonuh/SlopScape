#pragma once

#include "CoreMinimal.h"

class UWorld;
class AActor;

// World-space cm, boot rotation relative to the upright bind pose (+X toe, +Z up).
// Contact is the weight of the source animation's support phase, from 0 to 1.
struct FRoadFootLeg
{
    FVector Hip = FVector::ZeroVector;
    FVector Knee = FVector::ZeroVector;
    FVector Ankle = FVector::ZeroVector;
    FQuat Boot = FQuat::Identity;
    float Contact = 0.f;
};

// Keep one instance per hero. Only modifies the supplied visual pose, never the capsule.
struct FRoadFootPlant
{
    // Supply a fresh pose each frame, right leg then left. Apply the returned Z offset
    // to the pelvis and upper body. The solved leg positions already include it.
    float Solve(UWorld* World, AActor* Body, const FVector& Feet, float Speed, float Dt,
                FRoadFootLeg Legs[2], float Alpha = 1.f);
    void Reset();

private:
    struct FFoot
    {
        FVector Anchor = FVector::ZeroVector;
        FVector Up = FVector::UpVector;
        FVector Heading = FVector::ForwardVector;
        FVector Pole = FVector::ZeroVector;
        FVector Offset = FVector::ZeroVector;
        FQuat Tilt = FQuat::Identity;
        bool bLocked = false;
        bool bReleasing = false;
    };
    FFoot Foot[2];
    FVector PreviousFeet = FVector::ZeroVector;
    double PelvisZ = 0.;
    bool bInitialized = false;
};
