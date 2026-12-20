// Included by Gameplay.cpp. A tap pays once for the complete staff art.
// The five staff basics and ten staff arts have independent hit clocks.
#include "MonkTravel.inl"
void FRoadGame::MonkAttack(int Slot){
 if(Slot>=10||!Sheet.MonkStaff())return;
 if(Slot>=0&&(Cool[Slot]>0||Mana<Sheet.Cost(Slot)))return;
 auto& P=Units[0];
 const V Start=P.Feet();
 const int LockedFoe=TravelLock(*this);
 const float Facing=LockedFoe>0?(Units[LockedFoe].Feet()-Start).Rotation().Yaw:Yaw;
 V Vault=V::ZeroVector;
 if(Slot==0&&!ClassicMonk()){
  if(!P.Body->GetCharacterMovement()->IsMovingOnGround()||
     W->SweepTestByChannel(Start+Up*145,Start+Up*340,FQuat::Identity,ECC_Visibility,
       FCollisionShape::MakeSphere(40),FCollisionQueryParams(SCENE_QUERY_STAT(PoleHeadroom),false,P.Body))){
   Notice(TEXT("Vault"),TEXT("Plant the staff on open ground."),1.f);
   Buffer=0;Next=Prime=-1;return;
  }
 }
 if(Slot==0&&ClassicMonk()){
  constexpr float Reach=920.f;
  Vault=ClassicTravel()?Dir(Facing)*Reach:Flat(TravelRay(*this,0,0,Reach)-Start).GetClampedToMaxSize(Reach);
  // Aim for the far side of the first enemy in our lane. The floor
  // solver passes walkers but rejects walls, cliffs and occupied landings.
  // It can shorten the vault to the near side if the far side is blocked.
  V Approach=Vault,Landing;
  auto* Touch=ClipDash(Start,Approach);
  const auto* Capsule=P.Body->GetCapsuleComponent();
  if(Touch){
   const V Along=Vault.GetSafeNormal();
   const double Clearance=Capsule->GetScaledCapsuleRadius()+Touch->GetCapsuleComponent()->GetScaledCapsuleRadius()+44.;
   Vault=Along*FMath::Min(double(Reach),((Touch->GetActorLocation()-Start)|Along)+Clearance);
  }
  if(StepLanding(*this,Start+Vault,true,Landing))Vault=Flat(Landing-Start);
  else if(Touch&&Approach.SizeSquared2D()<80.*80.)Vault=V::ZeroVector;
  else{
   Notice(TEXT("Vault"),TEXT("No clear landing."),1.f);
   TravelAim={};Buffer=0;Next=Prime=-1;return;
  }
 }
 if(Slot>=0){
  Mana-=Sheet.Cost(Slot);
  Cool[Slot]=Sheet.Delay(Slot)*FMath::Max(.35f,1-Sheet.Mod(2)-.05f*Sheet.Perk(1));
 }
 Credited=Guard=false;
 GuidedBranch=BranchMove=false;TravelAim={};
 P.SwingCarry=P.Mode==Strike&&P.Skill<0&&Slot<0?P.Alpha():1.f;
 BranchArt=P.Skill=Slot;Next=Prime=-1;Buffer=QueuedDraw=P.Charge=0;
 P.Variant=Slot<0&&Time-P.LastSwing<1.05f&&Combo>=0&&Combo<5?Combo:0;
 Combo=Slot<0?(P.Variant+1)%5:0;
 Beats=0;P.LastSwing=Time;
 SweepHits.Reset();DashFoe.Reset();DashPower=MonkCounter=0;
 P.Yaw=Slot==0&&!Vault.IsNearlyZero()?Vault.Rotation().Yaw:Facing;
 if(!ClassicMonk())PlanStaffStride(*this);
 Target=P.Feet()+Dir(P.Yaw)*240;
 if(Slot<0){
  static constexpr float Contact[]={.40f,.41f,.49f,.39f,.58f};
  const float Haste=FMath::Clamp(Sheet.Mod(3)+Sheet.WeaponTempo()+(Frenzy>0?.35f:0.f),0.f,1.1f);
  const float Length=StaffSeconds(P.Variant)/StaffTempo(Haste);
  P.Start(Strike,Length,Length*Contact[P.Variant]);
  Sound(TEXT("cut"),.26f);return;
 }
 const auto& Move=StaffMove(Slot);
 P.Start(Slot==0||Slot==4||Slot==8?Lunge:Strike,Move.Duration,Move.Contact*Move.Duration);
 if(Slot==0){
  P.Aim=Vault;
  if(!ClassicMonk()){
   PoleVault={};PoleVault.Waiting=true;
   Sound(TEXT("jump"),.48f);
   return;
  }
  P.Stun=FMath::Max(P.Stun,.405f);
  Sound(TEXT("rush"),.52f);
 }else if(Slot==4||Slot==8){
  if(ClassicMonk()){
   const float Reach=Slot==4?237.f:386.f;
   P.Aim=ClassicTravel()?Dir(Facing)*Reach:Flat(TravelRay(*this,0,0,Reach)-Start).GetClampedToMaxSize(Reach);
   if(!P.Aim.IsNearlyZero())P.Yaw=P.Aim.Rotation().Yaw;
  }
  Sound(TEXT("rush"),.44f);
 }else Sound(Slot==2||Slot==5?TEXT("shield"):TEXT("cut"),.35f);
}

bool FRoadGame::MonkGuard(int Index){
 auto& P=Units[0];
 if(!Sheet.MonkStaff()||P.Mode!=Strike||P.Skill!=2||P.Clock>=.52f||Index<=0||!Units.IsValidIndex(Index))return false;
 const auto& Foe=Units[Index];
 if(Foe.Dead()||!IsValid(Foe.Body)||Foe.Body->IsHidden())return false;
 if(MonkCounter>0)return true;
 // Only the attacker that met the staff can be countered. Streaming
 // and loot cleanup may swap unit array entries before the strike.
 DashFoe=Foe.Body;MonkCounter=1;
 P.Yaw=(Foe.Feet()-P.Feet()).Rotation().Yaw;
 Sound(TEXT("parry"),.75f);
 Burst(P.Feet()+Dir(P.Yaw)*56+Up*137,Ink("ffe0a0"),32,329);
 Stop=FMath::Max(Stop,.062f);Punch=FMath::Max(Punch,2.4f);
 return true;
}

void FRoadGame::MonkImpact(){
 auto& P=Units[0];
 const int K=P.Skill;
 if(K>=10||!Sheet.MonkStaff()||Beats>=(K==3?3:K==1||K==9?2:1))return;
 if(!Beats)OnImpact();
 ++Beats;SweepHits.Reset();
 if(K==2&&(MonkCounter<=0||!DashFoe.IsValid()))return;
 const int Rank=K>=0&&K<3?Sheet.MonkRank(K):0;
 if(K==5){
  Mana=FMath::Min(100.f,Mana+32.f);
  Stamina=FMath::Min(Sheet.Stamina(),Stamina+25.f);
  Sound(TEXT("point"),.52f);Burst(P.Feet()+Up*102,Ink("ffe387"),40,203);return;
 }
 // Power, reach, cosine of half-angle, impulse. A negative cosine of
 // one allows a full circle. Thrusts use a fixed width down the lane.
 struct Beat {float Power,Reach,Dot,Push;};
 static constexpr Beat StaffChain[]={
  {.72f,256,.72f,97},{.74f,228,.16f,105},{.86f,224,-.1f,108},
  {.73f,256,.64f,122},{1.13f,246,-.43f,444}};
 const Beat Moves[]={
  {1.85f*(1+.15f*Rank),260,-1,640},{1.14f,285.f+35.f*Rank,-1,Beats==1?55.f:240.f},
  {2.55f,305,-1,640},{.69f,322,.35f,Beats==3?250.f:30.f},{1.9f,234,.28f,1320},
  {},{1.18f,353,.4f,0},{1.55f,585,.63f,1540},{2.34f,321,.01f,656},
  {1.34f,340,-1,Beats==1?43.f:370.f}};
 const Beat& Contact=K<0?StaffChain[P.Variant]:Moves[K];
 const float Power=Sheet.Damage()*Contact.Power;
 const float Radius=Contact.Reach;
 const V Origin=P.Feet(),Facing=Dir(P.Yaw);
 const auto Tint=Ink(K==9?"ff7328":K==2||K==7?"ffe0a0":K==1&&Beats==2?"ffc565":"6fd6b2");
 for(int I=1;I<Units.Num();++I){
  auto& E=Units[I];
  if(E.Dead()||!IsValid(E.Body)||E.Body->IsHidden()||(K>=0&&E.Wild()&&!E.Aggro))continue;
  if(K==2&&E.Body!=DashFoe.Get())continue;
  const V Delta=E.Feet()-Origin;
  if(Delta.SizeSquared2D()>FMath::Square(Radius+38*E.Size())||FMath::Abs(Delta.Z)>166*E.Size()||
     !Visible(Origin+Up*90,E.Feet()+Up*89))continue;
  if(Contact.Dot> -1&&(Flat(Delta).GetSafeNormal()|Facing)<Contact.Dot)continue;
  if(K==3&&FMath::Abs(Delta|(Up^Facing))>48+36*E.Size())continue;
  SweepHits.Add(I);
  float Force=Contact.Push;
  if(K==6){
   Force=FMath::Clamp((float(Delta.Size2D())-104.f)*10.f,0.f,2170.f);
   E.Slow=FMath::Max(E.Slow,1.4f);
  }
  if(K==9&&Beats==2){E.SunBurn=2.f;E.SunPower=Sheet.Damage()*.13f;}
  Hit(I,Power,K==6?-Delta:Delta,Force);
  if(K==2){
   P.HP=FMath::Min(P.Max,P.HP+P.Max*.03f*Rank);
   break;
  }
 }
 if(K<0)return;
 if(K==0&&!ClassicMonk()){
  Sound(TEXT("club"),.75f);
  Punch=FMath::Max(3.5f,Punch);Shake=FMath::Max(4.f,Shake);
  for(int J=0;J<36;++J){
   const V Ray=Dir(P.Yaw+10.f*J);
   Sparks.Add({Origin+Up*16+Ray*24,Ray*760+Up*FMath::RandRange(75,220),Ink(J%2?"ffc868":"f27c32"),.31f,4.f,{}});
  }
 }else if(K==7){
  for(int J=-12;J<=12;++J){
   V Ray=Dir(P.Yaw+J*4.f);
   Sparks.Add({Origin+Up*105+Ray*76,Ray*1380,Tint,.37f,6.f,{}});
  }
  Sound(TEXT("thunder"),.38f);
 }else if(K==3){
  Burst(Origin+Facing*191+Up*(92+12*Beats),Tint,9,247);Sound(TEXT("cut"),.22f);
 }else if(K==1||K==9){
  Sound(TEXT("cut"),.47f);
  for(int J=0;J<28;++J){
   const V Ray=Dir(P.Yaw+J*360.f/28.f);
   Sparks.Add({Origin+Up*(Beats==1?136:72)+Ray*120,(Ray*Radius-(Up^Ray)*360),Tint,.21f,3.5f,{}});
  }
 }else{
  Sound(TEXT("club"),.65f);
  Burst(K==0||K==8?Origin+Up*32:Origin+Up*112+Facing*117,Tint,31,493);
 }
}
