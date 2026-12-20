#include "FootPlant.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
    struct FPlantTarget
    {
        FVector Ankle;
        double Support = 0.;
        double Thigh = 0.;
        double Calf = 0.;
    };

    // The ankle can reach a sphere centred at the hip. Its intersection
    // with the tilted ankle plane is a disk. Shorten a downhill step into
    // that disk *before* contact, without changing the recorded toe roll.
    FVector ReachablePoint(const FVector& Hip, double Radius, const FVector& Point,
                           const FVector& Normal, const FVector& Rocker)
    {
        const FVector Ankle = Point + Rocker;
        const double Height = FVector::DotProduct(Hip - Ankle, Normal);
        const FVector Lateral = Ankle - Hip + Normal * Height;
        const double RadiusSq = Radius * Radius - Height * Height;
        if (RadiusSq <= 0. || Lateral.SizeSquared() <= RadiusSq)
            return Point;
        return Point - Lateral * (1. - FMath::Sqrt(RadiusSq / Lateral.SizeSquared()));
    }

    // Preserve the captured plane of flexion even when the ground shifts the target.
    // Near full extension that plane is poorly conditioned. Use the previous pole
    // there, then hand control back to the recording as the knee bends.
    void FitLeg(FRoadFootLeg& Leg, const FPlantTarget& Goal, FVector& Pole,
                const FVector& Forward, double Pelvis, double Dt)
    {
        const FVector SourceAxis = (Leg.Ankle - Leg.Hip).GetSafeNormal();
        const FVector Bend = FVector::VectorPlaneProject(Leg.Knee - Leg.Hip, SourceAxis);
        const FVector Hip = Leg.Hip + FVector::UpVector * Pelvis;
        const FVector ToFoot = Goal.Ankle + FVector::UpVector * (Pelvis * (1. - Goal.Support)) - Hip;
        const double Distance = ToFoot.Size();
        if (Distance < .001)
            return;
        const FVector Axis = ToFoot / Distance;
        FVector SafePole = FVector::VectorPlaneProject(Pole, Axis).GetSafeNormal();
        if (SafePole.IsNearlyZero())
            SafePole = FVector::VectorPlaneProject(Forward, Axis).GetSafeNormal();
        FVector Captured = FVector::VectorPlaneProject(Bend, Axis).GetSafeNormal();
        if (Bend.SizeSquared() < 9. && FVector::DotProduct(Captured, SafePole) < 0.)
            Captured = -Captured;
        const double Response = Pole.IsNearlyZero() ? 1. : 1. - FMath::Exp(-52. * Dt);
        Pole = FMath::Lerp(SafePole, Captured, Response * FMath::SmoothStep(.6, 4., Bend.Size())).GetSafeNormal();
        if (Pole.IsNearlyZero())
        {
            Pole = SafePole;
            if (Pole.IsNearlyZero())
            {
                FVector OtherAxis;
                Axis.FindBestAxisVectors(Pole, OtherAxis);
            }
        }

        // Soften the last few millimetres of extension to avoid snapping straight.
        const double Limit = Goal.Thigh + Goal.Calf - .1;
        const double Peak = Limit - .5;
        const double Length = FMath::Max(FMath::Abs(Goal.Thigh - Goal.Calf) + .01,
            Distance > Peak ? Limit - .5 * FMath::Exp(-2. * (Distance - Peak)) : Distance);
        const double Along = (FMath::Square(Goal.Thigh) - FMath::Square(Goal.Calf) +
            FMath::Square(Length)) / (2. * Length);
        Leg.Hip = Hip;
        Leg.Knee = Hip + Axis * Along + Pole * FMath::Sqrt(FMath::Max(0., FMath::Square(Goal.Thigh) - FMath::Square(Along)));
        Leg.Ankle = Hip + Axis * Length;
    }
}

void FRoadFootPlant::Reset()
{
    *this = FRoadFootPlant{};
}

float FRoadFootPlant::Solve(UWorld* World, AActor* Body, const FVector& Feet, float Speed,
                           float Dt, FRoadFootLeg Legs[2], float Alpha)
{
    if (!World || !Body || !Legs || !FMath::IsFinite(Dt) || !FMath::IsFinite(Alpha) ||
        !FMath::IsFinite(Speed) || Alpha <= 0.f || Feet.ContainsNaN())
    {
        Reset();
        return 0.f;
    }

    FPlantTarget Goals[2];
    for (int32 I = 0; I < 2; ++I)
    {
        const FRoadFootLeg& Leg = Legs[I];
        if (Leg.Hip.ContainsNaN() || Leg.Knee.ContainsNaN() || Leg.Ankle.ContainsNaN() ||
            Leg.Boot.ContainsNaN() || Leg.Boot.SizeSquared() < .01 || !FMath::IsFinite(Leg.Contact))
        {
            Reset();
            return 0.f;
        }
        Goals[I].Thigh = FVector::Dist(Leg.Hip, Leg.Knee);
        Goals[I].Calf = FVector::Dist(Leg.Knee, Leg.Ankle);
        if (Goals[I].Thigh < 1. || Goals[I].Calf < 1.)
        {
            Reset();
            return 0.f;
        }
        // A Cartesian crossfade shortens segments even when neither source
        // does. Bound the variation about this hero's measured bind lengths.
        Goals[I].Thigh = FMath::Clamp(Goals[I].Thigh, 43.308, 44.308);
        Goals[I].Calf = FMath::Clamp(Goals[I].Calf, 41.194, 42.194);
    }

    const double Step = FMath::Clamp(double(Dt), 0., .1);
    const double Blend = FMath::Min(1., double(Alpha));
    const double Travel = FMath::Abs(double(Speed)) * Step;
    if (Dt > .15f || Dt < 0.f || FVector::Dist(Feet, PreviousFeet) > 45. + Travel * 1.5)
        Reset();
    PreviousFeet = Feet;

    const FVector Forward = Body->GetActorForwardVector().GetSafeNormal2D();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(RoadFootPlant), false, Body);
    double DesiredZ = 0., CeilingZ = 0.;
    for (int32 I = 0; I < 2; ++I)
    {
        FFoot& State = Foot[I];
        FRoadFootLeg& Leg = Legs[I];
        FPlantTarget& Goal = Goals[I];
        const FQuat Boot = Leg.Boot.GetNormalized();
        const FVector Toe = Boot.GetForwardVector();
        const FVector Heading = Toe.GetSafeNormal2D();
        // Anchor the flat footprint, not the ankle. The boot is allowed to rock
        // about its planted heel or toe while the point of contact stays fixed.
        const double Pivot = Toe.Z < 0. ? 19.4 : -7.1;
        const FVector Sole(Pivot, 0., -10.2);
        const FVector Base = Leg.Ankle + Boot.RotateVector(Sole) - Heading * Pivot;
        const double Clearance = Base.Z - Feet.Z;
        const double Contact = FMath::Clamp(double(Leg.Contact), 0., 1.);
        // A source pose can change under a loaded foot during a stop or
        // pivot. Its distance from the recording isn't a reason to unplant.
        const bool Lift = State.bLocked && Contact < .48;
        if (Lift)
        {
            State.bLocked = false;
            State.bReleasing = true;
        }

        FHitResult Hit;
        const FVector Probe(Base.X, Base.Y, Feet.Z);
        auto Trace = [&](FHitResult& Result, const FVector& Under)
        {
            return World->LineTraceSingleByChannel(Result, Under + FVector::UpVector * 36.,
                Under - FVector::UpVector * 42., ECC_Visibility, Query) && Result.ImpactNormal.Z > .72;
        };
        const bool Ground = !State.bLocked && !Heading.IsNearlyZero() &&
            (Clearance < 26. || Contact > .2) && Trace(Hit, Probe);

        FVector Offset = FVector::ZeroVector;
        FQuat Tilt = FQuat::Identity;
        if (State.bLocked || Ground)
        {
            FVector Up = State.bLocked ? State.Up : Hit.ImpactNormal.GetSafeNormal();
            FVector Point = State.bLocked ? State.Anchor : Hit.ImpactPoint;
            const FVector Facing = State.bLocked ? State.Heading : Heading;
            FQuat Slope = FQuat::FindBetweenNormals(FVector::UpVector, Up);
            const FQuat Yaw(FVector::UpVector, FMath::Atan2(FVector::CrossProduct(Heading, Facing).Z,
                                                          FVector::DotProduct(Heading, Facing)));
            const FVector Rocker = Facing * Pivot - (Yaw * Boot).RotateVector(Sole);
            if (Ground && Point.Z < Feet.Z - 1.)
            {
                const double Drop = FMath::Clamp(2. - PelvisZ, 3., 7.);
                const FVector Hip = Leg.Hip - FVector::UpVector * Drop;
                const FVector Fit = ReachablePoint(Hip, Goal.Thigh + Goal.Calf - 1., Point, Up, Slope.RotateVector(Rocker));
                if (FVector::DistSquared(Fit, Point) > .01)
                {
                    // A shorter step can land on a different triangle or stair.
                    FHitResult Adjusted;
                    if (Trace(Adjusted, FVector(Fit.X, Fit.Y, Feet.Z)))
                    {
                        Point = Adjusted.ImpactPoint;
                        Up = Adjusted.ImpactNormal.GetSafeNormal();
                        Slope = FQuat::FindBetweenNormals(FVector::UpVector, Up);
                    }
                }
            }
            if (Ground && Contact >= .55)
            {
                State.bLocked = true;
                State.bReleasing = false;
                State.Anchor = Point;
                State.Heading = Heading;
                State.Up = Up;
            }
            const double Load = State.bLocked ? 1. : FMath::SmoothStep(.05, .55, Contact);
            // Keep swing clearance from the clip. Begin matching the upcoming
            // ground before contact so the ankle does not snap at touchdown.
            const double Near = 1. - FMath::SmoothStep(1., 18., Clearance);
            const double Match = FMath::Max(Load, Near);
            const FVector Planted = Point + Slope.RotateVector(Rocker);
            Offset = (Planted - Leg.Ankle + FVector::UpVector * ((1. - Load) * Clearance)) * Match;
            Tilt = FQuat::Slerp(FQuat::Identity, Slope * Yaw, Match);
            if (!State.bLocked)
            {
                // Check the sole against the tilted plane, not a horizontal
                // plane at the probe height. On a grade those are different.
                const FVector SolePoint = Leg.Ankle + Offset + (Tilt * Boot).RotateVector(Sole);
                Offset.Z += FMath::Max(0., FVector::DotProduct(Point - SolePoint, Up) / Up.Z);
            }
            Goal.Support = Match;
        }
        // A planted foot must remain exact. Only damp the *correction* on
        // release, leaving the source animation's swing velocity intact.
        if (Lift)
        {
            // Begin the release on the old contact, including the new frame's
            // heel-to-toe pitch. Decay this residual instead of jumping back
            // to the source ankle on the first non-supporting frame.
            const FQuat Rise = FQuat::FindBetweenNormals(FVector::UpVector, State.Up);
            const FQuat Turn(FVector::UpVector, FMath::Atan2(FVector::CrossProduct(Heading, State.Heading).Z,
                                                           FVector::DotProduct(Heading, State.Heading)));
            State.Tilt = Rise * Turn;
            State.Offset = State.Anchor + Rise.RotateVector(State.Heading * Pivot) -
                (State.Tilt * Boot).RotateVector(Sole) - Leg.Ankle;
        }
        const double Rate = Lift ? 12. : State.bReleasing ? 24. : 38.;
        const double Response = State.bLocked || !bInitialized ? 1. : 1. - FMath::Exp(-Rate * Step);
        State.Offset = FMath::Lerp(State.Offset, Offset, Response);
        State.Tilt = FQuat::Slerp(State.Tilt, Tilt, Response);
        if (FVector::DistSquared(State.Offset, Offset) < 1.)
            State.bReleasing = false;
        Leg.Boot = (FQuat::Slerp(FQuat::Identity, State.Tilt, Blend) * Boot).GetNormalized();
        Goal.Ankle = Leg.Ankle + State.Offset * Blend;

        // Lower both hips together just enough for the more extended leg.
        const double Reach = Goal.Thigh + Goal.Calf - .6;
        const FVector FullTarget = Leg.Ankle + State.Offset;
        const double HorizontalSq = (FullTarget - Leg.Hip).SizeSquared2D();
        const double MaxHeight = FMath::Sqrt(FMath::Max(0., Reach * Reach - HorizontalSq));
        const double Gap = FullTarget.Z + MaxHeight - Leg.Hip.Z;
        DesiredZ = FMath::Min(DesiredZ, FMath::Max(-11., Gap) * Goal.Support);
        if (State.bLocked)
            CeilingZ = FMath::Min(CeilingZ, FMath::Max(-11., Gap));
    }
    const double Rate = DesiredZ < PelvisZ ? 48. : 15.;
    const double Smoothed = FMath::Lerp(PelvisZ, DesiredZ, 1. - FMath::Exp(-Rate * Step));
    PelvisZ = bInitialized ? FMath::Max(PelvisZ - 270. * Step, FMath::Min(Smoothed, CeilingZ)) : DesiredZ;
    bInitialized = true;
    const double AppliedZ = PelvisZ * Blend;
    for (int32 I = 0; I < 2; ++I)
        FitLeg(Legs[I], Goals[I], Foot[I].Pole, Forward, AppliedZ, Step);
    return float(AppliedZ);
}
