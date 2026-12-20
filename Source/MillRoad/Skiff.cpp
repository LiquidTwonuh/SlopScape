#include "Road.h"
#include "Trades.h"
#include "Brook.h"
#include "ProceduralMeshComponent.h"
#include "WorldPaint.h"

using namespace Road;
namespace {
// Clinker planking and a lateen rig. The mesh moves as a single component,
// with +X at the stem, deck at local Z=0 and pilot at the origin.
void RigCoaster(UProceduralMeshComponent* Hull,int Grade){
 TArray<V> Points,Normals;
 TArray<int32> Tris;
 TArray<FColor> Colors;
 const FLinearColor Oak=Ink("995031"),Pitchwood=Ink("442533"),Grain=Ink("ce8745"),
  Pine=Ink("e8ad65"),Tar=Ink("261e28"),Copper=Ink("e79e4a"),Cream=Ink("fff1c2"),
  Teal=Ink("107778"),Deep=Ink("14414a"),Scarlet=Ink("d44b32");
 auto Tri=[&](V A,V B,V D,FLinearColor Shade){
  V Normal=((D-A)^(B-A)).GetSafeNormal();
  for(V Pt:{A,B,D}){
   Tris.Add(Points.Num());Points.Add(Pt);Normals.Add(Normal);Colors.Add(Shade.ToFColor(false));
  }
 };
 auto Panel=[&](V A,V B,V D,V E,FLinearColor Shade){
  Tri(A,B,D,Shade);Tri(D,E,A,Shade);
  Tri(D,B,A,Shade);Tri(A,E,D,Shade);
 };
 auto Spar=[&](V A,V B,float Radius,FLinearColor Shade,float Tip=1.f){
  V Axis=(B-A).GetSafeNormal();
  V Cross=(Axis^(FMath::Abs(Axis.Z)>.97?Right:Up)).GetSafeNormal()*Radius;
  V Last=Cross;
  for(int J=1;J<=6;J++){
   V Out=Cross.RotateAngleAxis(60.*J,Axis);
   Tri(A+Last,B+Last*Tip,A+Out,Shade);Tri(A+Out,B+Last*Tip,B+Out*Tip,Shade);
   Tri(A,A+Last,A+Out,Shade);Tri(B,B+Out*Tip,B+Last*Tip,Shade);
   Last=Out;
  }
 };
 // A broad stern, full midsection and raised, recurved prow.
 auto Sheer=[](int I,float Sign,float Depth=0.f){
  const float T=I/16.f;
  float X=T*482-184;
  float Width=(1-T)*(69+T*(229-53*T));
  float Height=10+68*FMath::Pow(T,6.f)+17*FMath::Pow(1-T,6.f);
  return V(X+Depth*(.5-T)*117,Sign*Width*(1-Depth*Depth*.87f),Height-(Height+113)*Depth);
 };
 for(int I=0;I<16;I++){
  V L=Sheer(I,-1),R=Sheer(I,1),L2=Sheer(I+1,-1),R2=Sheer(I+1,1);
  L.Z=R.Z=L2.Z=R2.Z=0;
  Panel(L,R,R2,L2,I%2?Grain:Oak);
  Spar(L,R,1.3,Pitchwood);
  for(float Sign:{-1.f,1.f}){
   for(int J=0;J<6;J++){
    float T=J/6.f;
    auto H=J==0?Copper:J==1?Teal:J==2?Deep:J%2?Oak:Pitchwood;
    Panel(Sheer(I,Sign,T),Sheer(I+1,Sign,T),Sheer(I+1,Sign,T+1/6.f),Sheer(I,Sign,T+1/6.f),H);
   }
   V A=Sheer(I,Sign),B=Sheer(I+1,Sign);
   Spar(A,B,5.4,Grain);
   if(I%3==0){
    Spar(A-Up*36,A+Up*9,5,Pitchwood);
    Spar(A+Up*9,A+Up*14,5,Copper);
   }
   if(Grade>=2&&I>=3&&I<=11&&I%2){
    V At=A+Right*Sign*6-Up*18;
    Spar(At,At+Right*Sign*5,18,Copper);
    Spar(At+Right*Sign*5,At+Right*Sign*8,15,I%4==1?Deep:Scarlet);
    Spar(At+Right*Sign*8,At+Right*Sign*13,7,Copper,.56f);
   }
  }
 }
 Panel(Sheer(0,-1),Sheer(0,1),Sheer(0,1,1),Sheer(0,-1,1),Oak);
 Spar(Sheer(0,-1),Sheer(0,1),5,Grain);
 Spar(Sheer(16,1,.88),Sheer(16,1),10,Pitchwood);
 Spar(Sheer(16,1),V(316,0,139),10,Copper,.44f);
 Spar(V(-179,0,22),V(-215,0,-92),9,Pitchwood);
 Spar(V(-196,0,-19),V(-76,0,43),5,Grain,.78f);
 for(int I:{2,10,13}){
  V A=Sheer(I,-1),B=Sheer(I,1);
  Spar(A,B,9,Oak);Spar(A+Front*13,B+Front*13,9,Pine);
 }
 V Mast(76,0,0);
 float Height=318+Grade*32;
 Spar(Mast,Mast+Up*(Height+31),8,Pitchwood,.46f);
 for(int J=0;J<4;J++)Spar(Mast+Up*(Height-32-J*8),Mast+Up*(Height-27-J*8),6,Pine);
 Spar(Mast+Up*Height,Sheer(14,1),1.4,Tar);
 for(int Sign:{-1,1})Spar(Mast+Up*(Height-25),Sheer(3,Sign),1.2,Tar);
 V Foot=Mast+Up*95,Boom=V(-83,173,121);
 V Peak=Mast+Up*Height;
 Spar(Foot,Boom,4,Oak);
 Spar(Peak,Foot,3,Grain);
 Spar(Boom,Sheer(2,1),1.25,Tar);
 // Stitched panels bowed out along the windward surface.
 auto CanvasPt=[&](float U,float T){
  V Point=Foot+(Boom-Foot)*U;
  return Point+(Peak-Point)*T+(Front+Right)*34*S(U*PI)*S(T*PI);
 };
 for(int I=0;I<10;I++)for(int J=0;J<12;J++){
  float T=J/12.f,U=I*.1f;
  auto Shade=I==0||I==9||J<1||J==11?Scarlet:J==1||I==8?Copper:Grade==3?(J%2?Teal:Deep):(J%2?Cream:Pine);
  if((I==4||I==5)&&(J>=3&&J<=8))Shade=Grade==3?Cream:Teal;
  if((J==5||J==6)&&I>1&&I<8)Shade=Grade==3?Cream:Teal;
  Panel(CanvasPt(U,T),CanvasPt(U+.1f,T),CanvasPt(U+.1f,T+1/12.f),CanvasPt(U,T+1/12.f),Shade);
 }
 if(Grade>=2){
  V Bow(352,0,118);
  Spar(V(216,0,32),Bow,5,Pitchwood,.48f);
  V Luff=Peak+Front*26-Up*37;
  Spar(Peak,Bow,1,Pine);
  for(int J=0;J<7;J++){
   float T=J/7.f;
   V Clew=Foot+Front*38;
   auto Jib=[&](float U,float H){return Clew+(Bow-Clew)*U+(Luff-Clew)*H+Right*(22*S(U*PI)*S(PI*(1-H)));};
   Panel(Jib(0,T),Jib(1-T,T),Jib(1-T-1/7.f,T+1/7.f),Jib(0,T+1/7.f),J==0||J==6?Teal:Cream);
  }
 }
 V Pennant=Peak+Up*29;
 for(int I=0;I<8;I++){
  auto FlagPt=[&](int Index){
   return Pennant-Front*Index*17+Right*S(Index*1.19)*11+Up*C(Index*.85)*7;
  };
  V A=FlagPt(I),B=FlagPt(I+1);
  Panel(A,B,B-Up*(7-I)*4,A-Up*(8-I)*4,I==0?Copper:Scarlet);
 }
 Hull->CreateMeshSection(0,Points,Tris,Normals,{},Colors,{},false);
}
}

void FRoadGame::Sail(float D,float X,float Y,bool Sprint){
 Unit& P=Units[0];
 auto* Motor=P.Body->GetCharacterMovement();
 const int Grade=Passage?3:FMath::Clamp(Sheet.Skiff,0,3);
 const float Scale=1.f+.14f*(Grade-1);
 const V Feet=P.Feet();
 if(!AtSea){
  AtSea=true;SeaYaw=P.Yaw;Wet=false;WakeTimer=0;
  Guard=false;Prime=Next=Locked=-1;Buffer=JumpQueue=RollQueue=Parry=0;
  P.Start(Idle,1);P.Skill=-1;P.Aim=P.Push=V::ZeroVector;
  Motor->StopMovementImmediately();
  P.Body->SetActorEnableCollision(false);Motor->SetMovementMode(MOVE_Flying);
  if(Grade){
   if(!Boat){
    Boat=NewObject<UProceduralMeshComponent>(Host);
    Boat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Boat->SetCanEverAffectNavigation(false);
    Boat->SetMaterial(0,SummerPaint(Host));
    Host->AddInstanceComponent(Boat);Boat->RegisterComponent();
   }
   RigCoaster(Boat,Grade);
   Boat->SetWorldScale3D(V(Scale));
   Boat->SetVisibility(true);
  }
  Sound(TEXT("water"),.32f);
 }
 // GameTick returns early for sailing. Keep recovery and potion timers
 // moving so exhaustion on entering the water cannot lock out full sail.
 Stamina=FMath::Min(Sheet.Stamina(),Stamina+23.f*D);
 Mana=FMath::Min(100.f,Mana+9.f*D);
 GuardCD-=D;Refill-=D;
 V Wish=(Dir(Yaw)*X+Dir(Yaw+90)*Y).GetSafeNormal();
 const float Seamanship=Grade?FMath::Min(.24f,(TradeLevel(Sheet.Trades[17])-1)*.007f):0.f;
 if(!Wish.IsZero())SeaYaw=FMath::FixedTurn(SeaYaw,float(Wish.Rotation().Yaw),D*(Grade?174.f*(1+Seamanship):380.f));
 P.Yaw=SeaYaw;
 const V Fwd=Dir(SeaYaw),Side=Up^Fwd;
 const float Throttle=FMath::Max(0.f,float(Wish|Fwd));
 float Limit=Grade?(740+Grade*235)*(Sprint?1.38f:1.f)*(1+Seamanship):247;
 // Inertia in the horizontal plane; actual actor velocity stays zero so
 // each foot remains planted during sailing and we don't play run cycles.
 P.Aim=FMath::VInterpTo(P.Aim,Fwd*(Throttle*Limit),D,Grade?3.5f:9.f);
 V Goal=Flat(Feet+P.Aim*D).BoundToBox(V(-259930,-259930,0),V(259930,259930,0));
 V Bottom=Ground(Goal);
 if(Bottom.Z>=-867){
  AtSea=false;
  if(Boat)Boat->SetVisibility(false);
  P.Body->SetActorLocation(Bottom+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
  P.Body->SetActorEnableCollision(true);
  P.Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Motor->StopMovementImmediately();Motor->SetMovementMode(MOVE_Walking);
  P.Aim=V::ZeroVector;
  Sound(TEXT("water"),.22);
  return;
 }
 const float Distance=V::Dist2D(Goal,Feet);
 const float Speed=Distance/FMath::Max(D,.001f);
 if(Grade&&!Passage){
  SeaDistance+=Distance;
  while(SeaDistance>=1000){GuildGain(17,4);SeaDistance-=1000;}
 }
 float Power=Sat(Speed/Limit);
 // Sample the real waterline along the keel and beam. Larger hulls bridge
 // short chop, and the pilot follows the center of the deck as it heaves.
 const double Clock=W->GetTimeSeconds();
 auto Height=[&](const V& At){return Brook::Ocean(At,Time,Clock);};
 const double Mid=Height(Goal);
 const double Bow=Height(Goal+Fwd*(179*Scale)),Aft=Height(Goal-Fwd*(179*Scale));
 const double Port=Height(Goal-Side*(83*Scale)),Starboard=Height(Goal+Side*(83*Scale));
 const double FloatZ=Grade?(Mid*4+Bow+Aft+Port+Starboard)*.125:Mid;
 V Deck=Goal+Up*(FloatZ+(Grade?52*Scale+Power*3:-106.f));
 P.Body->SetActorLocation(Deck+Up*P.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 if(Grade&&Boat){
  const double Rake=FMath::RadiansToDegrees(FMath::Atan2(Bow-Aft,358.*Scale));
  const double Bank=FMath::RadiansToDegrees(FMath::Atan2(Port-Starboard,166.*Scale));
  FRotator Tilt(FMath::Clamp(Rake*.81+Power*1.35,-13.,14.),SeaYaw,FMath::Clamp(Bank*.87,-14.,14.));
  Boat->SetWorldLocationAndRotation(Deck,Tilt);
 }
 WakeTimer-=D;
 for(int I=Waves.Num()-1;I>=0;I--){
  auto& Wavelet=Waves[I];Wavelet.Age+=D;
  if(Wavelet.Age>1.14f)Waves.RemoveAtSwap(I);
 }
 if(WakeTimer<=0){
  WakeTimer=Grade?.22f-.14f*Power:.42f;
  for(int Sign:{-1,1}){
   V At=Goal+Side*Sign*(Grade?96*Scale:19)-Fwd*(Grade?97*Scale:8);
   At.Z=Height(At)+7;
   Waves.Add({At,0,.28f+Power});
   if(Power>.18)for(int J=0;J<4;J++){
    V Velocity=Side*Sign*(74+15*J)-Fwd*83+Up*(114+67*C(J*17+Time*4));
    Sparks.Add({At,Velocity*Power,Ink("bbfaff"),.31f,3.4f,{}});
   }
  }
 }
 if(Grade)Hint=TEXT("Sailing     /     ")+KeyText(15)+KeyText(17)+KeyText(16)+KeyText(18)+TEXT(" steer     /     ")+FullKey(19)+TEXT(" full sail");
 else if(Trial)Hint=TEXT("Swimming     /     ")+KeyText(40)+TEXT("   Choose a ship");
 // A regular swimmer sees the remaining safe distance from GameTick.
}
