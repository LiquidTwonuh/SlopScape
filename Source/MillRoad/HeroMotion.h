#pragma once
#include "CoreMinimal.h"
#include "FootPlant.h"

// Current-hero component space after removing the captured floor root.
// Indices are the live rig's, not the source mannequin's.
struct FHeroFrame
{
    FTransform Bone[20];
    float Support[2]{};
    void Mix(const FHeroFrame& Other, float T);
};

struct FHeroMotion
{
    FHeroFrame Pose;
    FRoadFootPlant Plant;
    FString ClipName;
    float Weight = 0, Phase = 0, Contact[2]{};

    bool Advance(float Dt, FVector Origin, float Yaw, FVector Velocity, bool Reset,
                 bool Preview, bool Grounded, bool WantsSprint, bool Aiming);
private:
    FVector LastOrigin = FVector::ZeroVector;
    float LastYaw = 0, LastSpeed = 0, IdleTime = 0, TurnDebt = 0, TurnDelay = 0;
    float EventTime = 0, EventBegin = 0, EventLength = 0, EventRate = 1;
    float Direction = 0, Locomotion = 0, Cycles = 0, Peak = 0;
    bool SprintIntent = false;
    FString Event;
    FHeroFrame Previous;
    float Fade = 0;
    bool Initialized = false, Moving = false;
};
