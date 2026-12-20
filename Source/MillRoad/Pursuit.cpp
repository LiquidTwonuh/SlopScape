#include "Road.h"
using namespace Road;

namespace {
struct FCounterMove {
 float Run,Reach,Tell,Burst,Width,Rest;
};
// cm/s, lane length in cm, windup and burst seconds, lane halfwidth
constexpr FCounterMove Pounce{1020,1000,.49f,.52f,86,4.4f};
constexpr FCounterMove LungeStep{940,940,.56f,.48f,78,5.0f};
constexpr FCounterMove GuardRush{895,1280,.69f,.73f,106,6.1f};
}

// Return false to let EnemyTick run its normal patrol, melee and leash.
bool FRoadGame::Pursue(int Index,float D){
 auto& E=Units[Index];
 auto& R=E.Chase;
 if(!E.Aggro){R={};return false;}
 auto* Motor=E.Body->GetCharacterMovement();
 const auto& Player=Units[0];
 const V Pos=E.Feet(),TargetFeet=Player.Feet(),Delta=TargetFeet-Pos;
 const float Gap=Delta.Size2D(),Home=V::Dist2D(Pos,E.Home);
 const V AimDir=Delta.GetSafeNormal2D();
 const float Away=Player.Body->GetVelocity()|AimDir;
 const float Pace=E.Slow>0?.43f:1.f;
 const auto& Move=E.Wolf()?Pounce:E.Role==1?GuardRush:LungeStep;
 auto Sight=[&](){return Visible(Pos+Up*(E.Wolf()?56:104),TargetFeet+Up*82);};
 if(Home>3640||Gap>4100){
  if(R.Stage)Motor->StopMovementImmediately();
  R={};E.Aggro=false;return false;
 }
 // A committed rush uses one lane. Don't hit from the far side of a
 // wall, or run off a cliff while closing on a player on another level.
 auto FloorSafe=[&](V From,V To,FVector& Hit){
  FHitResult Trace;
  FCollisionQueryParams Q(SCENE_QUERY_STAT(PursuitStep),false,E.Body);
  Q.AddIgnoredActor(Player.Body);
  if(!W->LineTraceSingleByChannel(Trace,To+Up*64,To-Up*94,ECC_Visibility,Q)
     ||Trace.ImpactNormal.Z<.71||FMath::Abs(Trace.ImpactPoint.Z-From.Z)>65)return false;
  Hit=Trace.ImpactPoint;
  return Visible(From+Up*56,Hit+Up*56);
 };
 auto Enter=[&](int Stage,float Seconds){
  R.Stage=Stage;R.Duration=Seconds;R.Clock=0;R.Distance=0;
  R.Origin=R.Last=Pos;R.Stall=0;
 };
 auto Recover=[&](bool Connected){
  Enter(4,Connected?.32f:E.Wolf()?.56f:E.Role==1?.83f:.65f);
  R.Connected=Connected;R.Cooldown=Move.Rest;
  E.CD=FMath::Max(E.CD,R.Duration+.23f);
  Motor->StopMovementImmediately();
 };
 // Consecutive shots or sustained retreat, never a single backward roll.
 if(!R.Stage){
  if(Gap<365){
   R.Window=R.Retreat=0;R.DoubleHit=false;
   return false;
  }
  if(Away>126&&Gap>485&&Player.Mode!=Roll&&Player.Floor)
   R.Retreat=FMath::Min(1.f,R.Retreat+D);
  else R.Retreat=FMath::Max(0.f,R.Retreat-2.5f*D);
  if((!R.DoubleHit&&R.Retreat<(R.Window>0?.38f:.88f))||
     E.Mode!=Idle||R.Cooldown>0||Gap<405||!Motor->IsMovingOnGround()||!Sight())return false;
  // A pack can give chase together, but only one member may wind up
  // or attack in the immediate area. No synchronized wall of lunges.
  for(int J=1;J<Units.Num();J++){
   const auto& Other=Units[J];
   if(J!=Index&&Other.Chase.Stage&&!Other.Dead()&&V::DistSquared2D(Other.Feet(),Pos)<1650.*1650.)return false;
  }
  R={};R.Width=Move.Width;R.Heading=AimDir;
  Enter(1,3.4f);
 }
 R.Leash=3.8f;
 R.Clock+=D;
 const float Step=V::Dist2D(Pos,R.Last);
 R.Distance+=Step;R.Last=Pos;
 if(R.Stage==4){
  if(R.Clock>=R.Duration){R.Stage=0;R.Retreat=0;R.DoubleHit=false;}
  return true;
 }
 if(R.Stage==1){
  E.Yaw=FMath::FixedTurn(E.Yaw,float(AimDir.Rotation().Yaw),D*232);
  R.Heading=Dir(E.Yaw);
  V Floor;
  if((R.Clock>.24f&&Step<D*100)||!Sight())R.Stall+=D;
  else R.Stall=0;
  if(R.Stall>.20f||R.Clock>R.Duration||Gap<235||!Motor->IsMovingOnGround()||
     !FloorSafe(Pos,Pos+R.Heading*84,Floor)){
   Recover(false);return true;
  }
  const float Trigger=FMath::Clamp(Move.Reach*.76f-FMath::Max(0.f,Away)*(Move.Tell+Move.Burst)*.71f,295.f,Move.Reach*.76f);
  if(Gap>Trigger||(R.Heading|AimDir)<.92||!Sight()){
   Motor->MaxWalkSpeed=Move.Run*Pace;
   E.Body->AddMovementInput(R.Heading,1,true);
   return true;
  }
  Enter(2,Move.Tell);
  Motor->StopMovementImmediately();
  PursuitSound(E,2);
 }
 if(R.Stage==2){
  // Project the lane from the feet, under ceilings. Show its actual
  // endpoint. A drop or corner shortens the attack, never extends it.
  if(R.Alpha()<=.30f){
   E.Yaw=FMath::FixedTurn(E.Yaw,float(AimDir.Rotation().Yaw),D*152);
   R.Heading=Dir(E.Yaw);
   R.Origin=R.Goal=Pos;
   const int N=FMath::CeilToInt(Move.Reach/92);
   for(int K=1;K<=N;K++){
    V Floor;
    const V To=R.Goal+R.Heading*(Move.Reach/N);
    if(!FloorSafe(R.Goal,To,Floor))break;
    R.Goal=Floor;
   }
  }
  if(R.Clock<R.Duration)return true;
  if(Gap<138||!Sight()||V::Dist2D(R.Goal,Pos)<225||
     !Motor->IsMovingOnGround()||V::Dist2D(Pos,R.Origin)>70){
   Recover(false);return true;
  }
  Enter(3,Move.Burst);
  PursuitSound(E,3);
 }
 if(R.Stage==3){
  const float Length=(R.Goal-Pos)|R.Heading;
  const float Along=Delta|R.Heading;
  const float Across=FMath::Abs(Delta|(Up^R.Heading));
  constexpr float Contact=112.f;
  if(Along>=0&&Along<=Contact&&Along<=Length&&Across<=R.Width&&
     FMath::Abs(Delta.Z)<92&&Sight()){
   const bool Dodged=(Player.Mode==Roll&&Player.Clock<.34f)||Player.Stun>0;
   if(!Dodged)Hurt(12+E.Level*2,Pos,Index);
   if(E.Dead()||E.Mode!=Idle){
    R={};R.Cooldown=Move.Rest;Motor->StopMovementImmediately();return true;
   }
   Recover(!Dodged);return true;
  }
  V Floor;
  const float Left=Length-Contact+4;
  if(Left<2||R.Clock>=R.Duration||Along<0||!Motor->IsMovingOnGround()||
     !FloorSafe(Pos,Pos+R.Heading*FMath::Min(Left,89.f),Floor)){
   Recover(false);return true;
  }
  // Drive the existing walking motor so walls, pawn blocking and slopes
  // remain authoritative. Speeds are independent of the rendered pose.
  const float Speed=FMath::Min((Move.Reach-Contact+20)*Pace/Move.Burst,Left/FMath::Max(D,.001f));
  Motor->MaxWalkSpeed=Speed;
  Motor->Velocity=R.Heading*Speed;
  E.Body->AddMovementInput(R.Heading,1,true);
 }
 return true;
}
