#include "Road.h"

using namespace Road;

// This movement replaces the chase only while a ranged player is keeping
// Flintjaw out of reach. His regular swings, hunt patterns and cooldowns are
// still owned by EnemyTick.
bool FRoadGame::FlintChase(int Index,float D){
 auto& E=Units[Index];
 auto& F=E.HuntRun;
 const auto& Player=Units[0];
 auto* Motor=E.Body->GetCharacterMovement();
 const V Pos=E.Feet(),Delta=Player.Feet()-Pos;
 const V To=Flat(Delta).GetSafeNormal();
 const float Gap=Delta.Size2D(),Home=V::Dist2D(E.Home,Pos);
 const float Away=Player.Body->GetVelocity()|To;
 const float Slow=E.Slow>0?.43f:1.f;
 auto Sight=[&](){return Visible(Pos+Up*145,Player.Feet()+Up*80);};
 F.Recovery-=D;F.Reload-=D;F.Pressure-=D;F.Leash-=D;
 if(F.Pressure<=0)F.DoubleHit=false;
 if(!E.Aggro||Gap>4600||Home>5250){
  if(F.Phase!=FlintPhase::Walk)Motor->StopMovementImmediately();
  F={};E.Aggro=false;return false;
 }
 if(F.Phase==FlintPhase::Walk){
  // A dodge away from a club is not sustained retreat. At close range,
  // forget old arrows as soon as the player commits to melee.
  if(Gap<510){
   F.Retreat=F.Pressure=0;F.DoubleHit=false;
   if(F.Leash>0)F.Leash=4;
   return false;
  }
  if(Gap>680&&Away>128&&Player.Mode!=Roll&&Player.Floor)
   F.Retreat=FMath::Min(1.f,F.Retreat+D);
  else F.Retreat=FMath::Max(0.f,F.Retreat-3*D);
  const bool Kiting=F.DoubleHit||F.Retreat>=(F.Pressure>0?.31f:.78f);
  if(!Kiting||Gap<625||F.Recovery>0||E.Mode!=Idle||!Motor->IsMovingOnGround()||!Sight())return false;
  F={};F.Phase=FlintPhase::Brace;F.LastFoot=Pos;
  Motor->StopMovementImmediately();
  FlintSound(E,0);
 }
 F.Age+=D;
 F.Leash=5.f;
 auto Enter=[&](FlintPhase Phase){
  F.Phase=Phase;F.Age=0;F.LastFoot=Pos;F.Stalled=0;
 };
 auto Step=[&](int Foot,float Force){
  const V Point=Pos+Dir(E.Yaw)*51+Dir(E.Yaw+90)*(Foot==1?-37:37)+Up*9;
  FlintSound(E,Foot);
  Burst(Point,Ink("d9a86a"),8,178);
  Shake=FMath::Max(Shake,Force*Sat(1-Gap/1920.f));
 };
 auto Brake=[&](bool Landed){
  Enter(FlintPhase::Skid);F.Connected=Landed;
  E.CD=FMath::Max(.38f,E.CD);
  Motor->Velocity*=Landed?.08f:.39f;
  FlintSound(E,3);
  Burst(Pos+Dir(E.Yaw)*68+Up*14,Ink("dcaa70"),19,246);
 };
 if(F.Phase==FlintPhase::Brace){
  E.Yaw=FMath::FixedTurn(E.Yaw,float(To.Rotation().Yaw),D*335);
  if(F.Age>=.18f&&F.Age-D<.18f)Step(1,3.1f);
  if(F.Age>=.68f){
   // If the player closed in during the tell, don't launch point blank.
   if(Gap<400||!Sight())Brake(false);
   else {Enter(FlintPhase::Run);F.Stride=0;}
  }
  return true;
 }
 if(F.Phase==FlintPhase::Skid){
  if(F.Age>=(F.Connected?.32f:.62f)){
   Enter(FlintPhase::Walk);F.Recovery=3.8f;
   F.DoubleHit=false;F.Retreat=F.Pressure=0;
  }
  return true;
 }

 const float Moved=V::Dist2D(Pos,F.LastFoot);
 F.LastFoot=Pos;
 const int Foot=FMath::FloorToInt(2*F.Stride);
 F.Stride+=FMath::Min(Moved,85.f)/620.f;
 if(FMath::FloorToInt(2*F.Stride)!=Foot)Step(Foot%2?1:2,3.2f);
 F.Stride=FMath::Frac(F.Stride);
 if((F.Age>.23f&&Moved<D*110)||!Sight())F.Stalled+=D;
 else F.Stalled=0;
 // Keep the shoulder check grounded at the lip of Ashwatch. Braking
 // before a drop also prevents a midair rush across a player below.
 const V Ahead=Pos+Dir(E.Yaw)*245;
 if(F.Stalled>.18f||!Motor->IsMovingOnGround()||Ground(Ahead).Z<Pos.Z-165){
  Brake(false);return true;
 }
 if(F.Phase==FlintPhase::Run){
  E.Yaw=FMath::FixedTurn(E.Yaw,float(To.Rotation().Yaw),D*112);
  const float Alignment=To|Dir(E.Yaw);
  if(F.Age>4.3f||Gap<255||(Gap<530&&Alignment<.68f)){
   Brake(false);return true;
  }
  // The final, brighter lane is committed. Never steer or lead the target
  // again after this point. A lateral dodge leaves the entire flank open.
  const float Commit=FMath::Clamp(635.f-.36f*Away,355.f,660.f);
  if(Gap<=Commit&&Alignment>.93f&&Sight()){
   Enter(FlintPhase::Rush);
   Sound(TEXT("rush"),.52f);
  }
 }
 if(F.Phase==FlintPhase::Rush){
  const float Along=Flat(Delta)|Dir(E.Yaw);
  const float Across=FMath::Abs(Flat(Delta)|Dir(E.Yaw+90));
  if(Along>=0&&Along<166&&Across<113&&FMath::Abs(Delta.Z)<162&&Sight()){
   const bool Evaded=(Player.Mode==Roll&&Player.Clock<.34f)||Player.Stun>0;
   // One normal-strength hit. This runs through the regular guard,
   // invulnerability and parry code. No extra ground wake or follow-up hit.
   if(!Evaded)Hurt((12+E.Level*2)*1.57f,Pos,Index);
   if(E.Mode!=Idle||E.Dead()){
    F={};F.Recovery=3.8f;Motor->StopMovementImmediately();
    return true;
   }
   Brake(!Evaded);return true;
  }
  if(F.Age>=.49f||Along<0){Brake(false);return true;}
 }
 Motor->MaxWalkSpeed=(F.Phase==FlintPhase::Rush?1400.f:1180.f)*Slow;
 E.Body->AddMovementInput(Dir(E.Yaw),1,true);
 return true;
}
