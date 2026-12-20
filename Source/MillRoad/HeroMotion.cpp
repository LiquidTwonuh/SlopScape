#include "HeroMotion.h"
#include "RoadLog.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

void FHeroFrame::Mix(const FHeroFrame& Other,float T)
{
    if(T<=0.f) return;
    if(T>=1.f){*this=Other;return;}
    for(int I=0;I<2;++I) Support[I]=FMath::Lerp(Support[I],Other.Support[I],T);
    for(int I=0;I<20;++I)
    {
        const auto& B=Other.Bone[I];
        auto& A=Bone[I];
        A.SetLocation(FMath::Lerp(A.GetLocation(),B.GetLocation(),T));
        A.SetRotation(FQuat::Slerp(A.GetRotation(),B.GetRotation(),T));
    }
}

namespace
{
struct FTake
{
    TArray<FHeroFrame> Poses;
    TArray<float> Distance;
    float Seconds=0.f;
    float Offset=0.f;
    int TurnIn=0,TurnOut=0;
    // All selected GASP movement loops contain four complete gait cycles.
    // Synchronise on maximum lead of the right ankle along each travel axis.
    void Analyse(const FVector& Path)
    {
        const int Period=Poses.Num()-1;
        double Best=-DBL_MAX;
        for(int I=0;I<Period/4;++I)
        {
            double Lead=0;
            for(int J=0;J<4;++J)
            {
                const auto& F=Poses[I+FMath::RoundToInt(J*Period*.25)];
                Lead+=FVector::DotProduct(F.Bone[16].GetLocation()-F.Bone[19].GetLocation(),Path);
            }
            if(Lead>Best){Best=Lead;Offset=4.f*I/Period;}
        }
    }
    FHeroFrame Loop(float Cycles) const
    {
        return At(FMath::Fmod(Cycles+Offset+4.f,4.f)*.25f*(Poses.Num()-1));
    }
    int Brake() const
    {
        int I=Distance.Num()-1;
        while(I>1 && Distance[I]-Distance[I-1]<.16f) --I;
        return I;
    }
    FHeroFrame At(float Index) const
    {
        const float P=FMath::Clamp(Index,0.f,float(Poses.Num()-1));
        const int I=int(P);
        FHeroFrame Result=Poses[I];
        if(I+1<Poses.Num()) Result.Mix(Poses[I+1],P-I);
        return Result;
    }
};

struct FRecordings
{
    TMap<FString,FTake> Clips;
    bool Loaded=false;
    FRecordings()
    {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Hero.mrc"))))
        {
            ROAD_LOG(Warning,TEXT("Missing retargeted locomotion. Run Tools/BakeMotion.ps1 before packaging."));
            return;
        }
        FMemoryReader R(Bytes,true);
        uint32 Signature=0;
        int32 Count=0;
        R<<Signature<<Count;
        if(Signature!=0x4D524331 || Count<4 || Count>256) return;
        for(int C=0;C<Count;++C)
        {
            FString Name;
            float Length=0;
            int32 Frames=0;
            int32 Size=0;
            R<<Size;
            if(Size<2 || Size>128 || R.Tell()+Size>R.TotalSize()) return;
            ANSICHAR Key[128]{};
            R.Serialize(Key,Size);
            if(Key[Size-1]) return;
            Name=ANSI_TO_TCHAR(Key);
            R<<Length<<Frames;
            if(R.IsError() || Name.IsEmpty() || Clips.Contains(Name) || !(Length>0 && Length<120)
                || Frames<2 || Frames>7202 || R.TotalSize()-R.Tell()<int64(Frames)*21*28) return;
            FTake& Clip=Clips.Add(Name);
            Clip.Poses.SetNum(Frames);
            TArray<FTransform> Roots;
            Roots.Reserve(Frames);
            Clip.Seconds=Length;
            FVector Last=FVector::ZeroVector;
            FVector First=Last;
            float Heading=0,Travel=0;
            for(int I=0;I<Frames;++I)
            {
                FTransform Root;
                for(int B=-1;B<20;++B)
                {
                    float Raw[7];
                    R.Serialize(Raw,sizeof(Raw));
                    for(float V:Raw) if(!FMath::IsFinite(V)) return;
                    FQuat Q(Raw[3],Raw[4],Raw[5],Raw[6]);
                    if(!Q.IsNormalized()) return;
                    FTransform T(Q.GetNormalized(),FVector(Raw[0],Raw[1],Raw[2]));
                    if(B<0)
                    {
                        Root=T;
                        Roots.Add(T);
                        if(!I) First=T.GetLocation();
                        const float Yaw=float(T.Rotator().Yaw);
                        if(I>0 && FMath::Abs(FMath::FindDeltaAngleDegrees(Heading,Yaw))>.55f){
                            if(!Clip.TurnIn) Clip.TurnIn=I;
                            Clip.TurnOut=I;
                        }
                        Heading=Yaw;
                        if(I>0) Travel+=float(FVector::Dist2D(Last,T.GetLocation()));
                        Last=T.GetLocation();
                        Clip.Distance.Add(Travel);
                    }
                    else Clip.Poses[I].Bone[B]=T.GetRelativeTransform(Root);
                }
            }
            // Derive support from both clearance and velocity in the original
            // moving clip. Always track the same point across a central difference.
            for(int I=0;I<Frames;++I)
            for(int J=0;J<2;++J)
            {
                const int Foot=16+3*J;
                const auto& Boot=Clip.Poses[I].Bone[Foot];
                const FVector Pivot(Boot.GetRotation().GetForwardVector().Z<0?19.4:-7.1,0,-10.2);
                const float Height=float(Boot.TransformPosition(Pivot).Z);
                auto Point=[&](int N){return Roots[N].TransformPosition(Clip.Poses[N].Bone[Foot].TransformPosition(Pivot));};
                const int A=FMath::Max(I-1,0),B=FMath::Min(I+1,Frames-1);
                auto Base=[&](int N)
                {
                    const auto FootWorld=Clip.Poses[N].Bone[Foot]*Roots[N];
                    const FVector Heading=FootWorld.GetRotation().GetForwardVector();
                    const FVector Edge(Heading.Z<0?19.4:-7.1,0,-10.2);
                    return FootWorld.TransformPosition(Edge)-Heading.GetSafeNormal2D()*Edge.X;
                };
                const float Speed=float(FMath::Max(FVector::Dist2D(Point(A),Point(B)),FVector::Dist2D(Base(A),Base(B)))*60/(B-A));
                Clip.Poses[I].Support[J]=(1-FMath::SmoothStep(1.f,4.f,Height))*(1-FMath::SmoothStep(85.f,180.f,Speed));
            }
            for(int J=0;J<2;++J)
            {
                float Prior=Clip.Poses[0].Support[J];
                for(int I=1;I<Frames-1;++I)
                {
                    float& Value=Clip.Poses[I].Support[J];
                    const float Next=Clip.Poses[I+1].Support[J],Raw=Value;
                    Value=FMath::Clamp(Value,FMath::Min(Prior,Next),FMath::Max(Prior,Next));
                    Prior=Raw;
                }
            }
            Clip.Analyse(Last-First);
        }
        Loaded=!R.IsError() && R.AtEnd() && Clips.Contains(TEXT("idle"));
        for(const TCHAR* Gait:{TEXT("walk"),TEXT("jog"),TEXT("sprint")})
            for(const TCHAR* Direction:{TEXT("F"),TEXT("FL"),TEXT("FR"),TEXT("RR"),TEXT("BR"),TEXT("B"),TEXT("BL"),TEXT("LL")})
            {
                const FString Id=FString(Gait)+Direction;
                if(Id.StartsWith(TEXT("sprint")) && !Id.StartsWith(TEXT("sprintF"))) continue;
                const auto* Clip=Clips.Find(Id);
                if(!Clip || Clip->Distance.Last()<100) Loaded=false;
            }
        ROAD_LOG(Display,TEXT("ROAD hero recordings %d clips, verified %d"),Clips.Num(),int(Loaded));
    }
};

}


// Advance using actual capsule displacement. The raw floor track never
// drives movement, damage, facing or network prediction.
bool FHeroMotion::Advance(float Dt,FVector Origin,float Yaw,FVector Velocity,bool Reset,
                          bool Preview,bool Grounded,bool WantsSprint,bool Aiming)
{
    static const FRecordings Library;
    if(!Library.Loaded){Weight=0;return false;}
    const float D=FMath::Clamp(Dt,0.f,.1f);
    const float Speed=Preview?0.f:float(Velocity.Size2D());
    const float Delta=float(FVector::Dist2D(Origin,LastOrigin));
    const bool Snap=!Initialized || Reset || Dt>.17f || Delta>60+(Speed+LastSpeed)*D;
    if(Snap)
    {
        *this=FHeroMotion{};
        Initialized=true;
        LastOrigin=Origin;
        LastYaw=Yaw;
        Moving=Speed>25;
        Locomotion=Speed;
        LastSpeed=Speed;
    }
    if(D<=0 && !Snap) return true;
    const float Rotation=FMath::FindDeltaAngleDegrees(LastYaw,Yaw);
    LastYaw=Yaw;
    LastOrigin=Origin;
    const float Travel=Snap?0.f:FMath::Min(Delta,6.f+FMath::Max(Speed,LastSpeed)*D);
    const FVector TravelLocal=FRotator(0,Yaw,0).UnrotateVector(Velocity);
    const float Azimuth=Aiming && Speed>15?float(TravelLocal.Rotation().Yaw):0.f;
    Direction=FMath::UnwindDegrees(Direction+FMath::FindDeltaAngleDegrees(Direction,Azimuth)*(1-FMath::Exp(-23*D)));
    Locomotion+= (Speed-Locomotion)*(1-FMath::Exp(-18.f*D));
    const float Jog=FMath::SmoothStep(210.f,485.f,Locomotion);
    const float Fast=FMath::SmoothStep(530.f,775.f,Locomotion)*(1-FMath::SmoothStep(38.f,75.f,FMath::Abs(Direction)));
    // A pivot crosses zero velocity for a frame or two. It is one captured
    // turn, not a stop, restart and second turn chained together.
    const bool Turning=FMath::Abs(Rotation)>4 || (TurnDelay>0 && FMath::Abs(TurnDebt)>12);
    const bool Started=!Moving && Speed>24;
    const bool Braking=Moving && Speed<LastSpeed-20 && Speed<.75f*Peak && Speed<365;
    const bool Stopped=Moving && !Turning && (Speed<9 || Braking);
    const bool Launch=Started && (Speed>=LastSpeed || !Event.Contains(TEXT("Stop")));
    if(Launch) Moving=true;
    if(Stopped) Moving=false;
    Peak=FMath::Max(Speed,Peak*FMath::Exp(-D*2));
    IdleTime+=D;
    TurnDebt=FMath::Clamp(TurnDebt*FMath::Exp(-D*3.5f)+Rotation,-180.f,180.f);
    TurnDelay-=D;

    // Foot phase is shared across gait and camera-relative direction.
    const TCHAR* Dirs[]={TEXT("F"),TEXT("FR"),TEXT("RR"),TEXT("BR"),TEXT("B"),TEXT("BL"),TEXT("LL"),TEXT("FL")};
    const float Dir=FMath::Fmod(Direction+360.f,360.f)/45.f;
    const int Sector=int(Dir)%8;
    const float SectorBlend=Dir-int(Dir);
    const FTake& Idle=Library.Clips.FindChecked(TEXT("idle"));
    auto IdlePose=[&](){return Idle.At(FMath::Fmod(IdleTime,Idle.Seconds)*60.f);};
    float Stride=0,Total=0,Strongest=0;
    FHeroFrame Loop;
    FString Main=TEXT("idle");
    auto Add=[&](const TCHAR* Style,float Strength,int Index)
    {
        if(Strength<.0001f) return;
        const FString Key=FString(Style)+Dirs[Index];
        const FTake* Take=Library.Clips.Find(Key);
        if(!Take) return;
        Total+=Strength;
        if(Strength>Strongest){Main=Key;Strongest=Strength;}
        Loop.Mix(Take->Loop(Cycles),Strength/Total);
        Stride+=Strength*Take->Distance.Last()*.25f;
    };
    auto AddStyle=[&](const TCHAR* Style,float Strength)
    {
        Add(Style,Strength*(1-SectorBlend),Sector);
        Add(Style,Strength*SectorBlend,(Sector+1)%8);
    };

    // A move can be interrupted by another before it finishes. Choose a
    // captured variant with the nearest two ankles and knee positions.
    auto Error=[](const FHeroFrame& A,const FHeroFrame& B)
    {
        double Sum=0;
        for(int I:{15,16,18,19}) Sum+=FVector::DistSquared(A.Bone[I].GetLocation(),B.Bone[I].GetLocation());
        return Sum;
    };
    auto Cue=[&](FString Key,bool Start,bool Stop,bool Stand)
    {
        float Best=MAX_flt;
        for(const TCHAR* Suffix:{TEXT("L"),TEXT("R")})
        {
            const FString Id=Stand?Key:Key+Suffix;
            const FTake* Take=Library.Clips.Find(Id);
            if(!Take) continue;
            const int End=Take->Poses.Num()-1;
            int Begin=0,Finish=End;
            if(Start)
            {
                while(Begin+1<End && Take->Distance[Begin]<2.f) ++Begin;
                Finish=FMath::Min(End,Begin+40);
            }
            else if(Stop)
            {
                // Pick the recording and braking frame closest to the live pose.
                // Heavily penalize moving an already planted leg to the opposite lead.
                const int BrakeFrame=Take->Brake();
                double MinCost=DBL_MAX;
                const float Remaining=Speed*Speed/(2.f*(3500.f+Speed*8.f));
                for(int I=FMath::Max(0,BrakeFrame-14);I<=FMath::Min(End-5,BrakeFrame+16);++I)
                {
                    auto& Candidate=Take->Poses[I];
                    double E=Error(Pose,Candidate)+FMath::Square((Take->Distance.Last()-Take->Distance[I]-Remaining)*2.5f);
                    for(int J=0;J<2;++J)
                    {
                        const int K=16+3*J;
                        E+=Contact[J]*FVector::DistSquared(Pose.Bone[K].GetLocation(),Candidate.Bone[K].GetLocation())*3;
                    }
                    if(E<MinCost){MinCost=E;Begin=I;}
                }
                Finish=FMath::Min(End,BrakeFrame+50);
            }
            else
            {
                Begin=FMath::Max(0,Take->TurnIn-4);
                Finish=FMath::Min(End,Take->TurnOut+10);
            }
            if(Finish<=Begin+4) continue;
            const float Cost=float(Error(Pose,Take->Poses[Begin]));
            if(Cost>=Best) continue;
            Best=Cost;Event=Id;EventBegin=float(Begin);EventLength=float(Finish-Begin);
            EventTime=0;
            EventRate=Start?1.55f:Stop?1.24f:Stand?1.35f:FMath::Clamp(EventLength/23.f,1.2f,2.35f);
            Previous=Pose;Fade=1;
        }
    };
    if(!Grounded || Preview)
    {
        Event.Reset();TurnDebt=0;TurnDelay=0;Fade=0;
    }
    else if(Launch)
    {
        Peak=Speed;SprintIntent=WantsSprint;
        Cue(SprintIntent?TEXT("sprintStart"):Aiming?TEXT("walkStart"):TEXT("jogStart"),true,false,false);
        TurnDebt=0;
    }
    else if(Stopped)
    {
        Cue(Peak>550?TEXT("sprintStop"):Peak>230?TEXT("jogStop"):TEXT("walkStop"),false,true,false);
        TurnDebt=0;
    }
    else if(FMath::Abs(TurnDebt)>(Moving?19:23) && TurnDelay<=0)
    {
        const float Angle=FMath::Abs(TurnDebt)+FMath::Abs(Rotation)*7;
        FString Key=Moving?(Peak>680?TEXT("sprint"):Peak>260?TEXT("jog"):TEXT("walk")):TEXT("idle");
        Key+=TurnDebt>0?TEXT("R"):TEXT("L");
        Key+=Angle>117?TEXT("180"):Angle>56 || Moving?TEXT("090"):TEXT("045");
        Cue(Key,false,false,!Moving);
        TurnDelay=.46f;TurnDebt=0;
    }
    if(TurnDelay>0 && FMath::Abs(Rotation)<1)TurnDebt=0;
    const FTake* Active=Library.Clips.Find(Event);
    FHeroFrame Recorded;
    float EventBlend=0;
    if(Active)
    {
        if(Event.Contains(TEXT("Start")))
        {
            // Distance matching skips the source's slow acceleration when a
            // sprint starts with a nearly immediate burst of capsule speed.
            float Idx=EventBegin+EventTime;
            float Left=Travel;
            while(Left>.001f && Idx<EventBegin+EventLength)
            {
                const int K=int(Idx);
                const float PerFrame=FMath::Max(.01f,Active->Distance[K+1]-Active->Distance[K]);
                const float Move=FMath::Min(Left/PerFrame,K+1-Idx);
                Left-=Move*PerFrame;
                if(Idx+Move==Idx)break;
                Idx+=Move;
            }
            EventTime+=FMath::Clamp(Idx-EventBegin-EventTime,D*60.f,D*165.f);
        }
        else EventTime+=D*60.f*EventRate;
        Recorded=Active->At(EventBegin+EventTime);
        const float U=FMath::Min(1.f,EventTime/EventLength);
        // At a running pivot the capsule is already accelerating away by
        // the first loaded step. Hand that same leg to the exit gait before
        // the capture's slower second support puts both soles behind us.
        const bool Pivot=Moving && (Event.Contains(TEXT("180")) || Event.Contains(TEXT("090")));
        EventBlend=Pivot ? 1-FMath::SmoothStep(.27f,.79f,U) : 1-FMath::SmoothStep(.58f,1.f,U);
        if(Event.Contains(TEXT("Start")))
        {
            // The movement capsule reaches full speed sooner than the recording.
            // Preserve its initial push-off and crossfade through the first step.
            EventBlend*=1-FMath::SmoothStep(.24f,.84f,U);
        }
        if(U>=1){Event.Reset();Active=nullptr;}
    }

    if(Moving || Locomotion>10)
    {
        AddStyle(TEXT("walk"),1-Jog);
        AddStyle(TEXT("jog"),Jog*(1-Fast));
        AddStyle(TEXT("sprint"),Jog*Fast);
        if(Total>.01f)
        {
            // At high free-run speeds extend the airborne part of the stride
            // instead of overcranking the entire performance. During stance the
            // ground track still advances by exactly the distance travelled.
            const float Airborne=1.f-FMath::Max(Loop.Support[0],Loop.Support[1]);
            const float Excess=FMath::Max(0.f,Speed-765.f);
            const float FloorStep=Travel*Total/FMath::Max(1.f,Stride);
            Cycles=FMath::Fmod(Cycles+FloorStep*(1-Fast*Airborne*Excess/FMath::Max(1.f,Speed)),4.f);
        }
    }
    if(Active && Moving && EventBlend>.99f)
    {
        // Find the outgoing gait phase while it is still hidden by the event.
        const FTake* Target=Library.Clips.Find(Main);
        if(Target)
        {
            double Best=DBL_MAX;
            float Match=Cycles;
            const float Base=FMath::FloorToFloat(Cycles);
            for(int I=0;I<40;++I)
            {
                const float Test=Base+I/40.f;
                const auto Exit=Target->Loop(Test);
                double Cost=Error(Recorded,Exit);
                if(Event.Contains(TEXT("180")) || Event.Contains(TEXT("090")))
                {
                    // A nearby ankle on the upswing cannot take the load of
                    // the pivot. Prefer an exit with the same supporting leg.
                    const FVector ExitAxis=Speed>60 && !Aiming ?
                        TravelLocal.GetSafeNormal2D() : FVector::ForwardVector;
                    for(int Foot=0;Foot<2;++Foot)
                    {
                        const int Ankle=16+Foot*3;
                        // Along the *new* heading the outside boot can already
                        // be behind the hip. Match its remaining ground travel
                        // to avoid extending a pivot through a second stance.
                        const double Along=Recorded.Bone[Ankle].GetLocation()|ExitAxis;
                        const double Gap=Along-Exit.Bone[Ankle].GetLocation().X;
                        Cost+=Recorded.Support[Foot]*(10000.*(1.f-Exit.Support[Foot])+18.*Gap*Gap);
                    }
                }
                if(Cost<Best){Best=Cost;Match=Test;}
            }
            Cycles=Match;
        }
    }
    // Apply the new sample time this frame. A one-frame delay at full
    // speed would put the raw contact almost 19 cm behind the capsule.
    if(Total>.01f)
    {
        Total=Strongest=Stride=0;
        AddStyle(TEXT("walk"),1-Jog);
        AddStyle(TEXT("jog"),Jog*(1-Fast));
        AddStyle(TEXT("sprint"),Jog*Fast);
    }
    FHeroFrame Result=IdlePose();
    const float MovingWeight=FMath::SmoothStep(12.f,120.f,Locomotion);
    if(Total>.01f) Result.Mix(Loop,MovingWeight);
    if(Active) Result.Mix(Recorded,EventBlend);
    if(Fade>0)
    {
        const float Window=Event.Contains(TEXT("180"))?.15f:.11f;
        Fade=FMath::Max(0.f,Fade-D/Window);
        Result.Mix(Previous,FMath::SmoothStep(0.f,1.f,Fade));
    }
    // Remain in the recorded motion space during a blend, but do not
    // lock through an airborne intermediate or a crossing of two feet.
    for(int J=0;J<2;++J)
    {
        const int I=16+3*J;
        const auto& T=Result.Bone[I];
        const double Pitch=T.GetRotation().GetForwardVector().Z;
        const float Height=float(T.TransformPosition(FVector(Pitch<0?19.4:-7.1,0,-10.2)).Z);
        Result.Support[J]*=1-FMath::SmoothStep(3.f,7.f,Height);
    }
    Pose=Result;
    Phase=Cycles-FMath::FloorToFloat(Cycles);
    ClipName=Active && EventBlend>.5f?Event:MovingWeight>.5f?Main:FString(TEXT("idle"));
    for(int J=0;J<2;++J) Contact[J]=Pose.Support[J];
    LastSpeed=Speed;
    return true;
}
