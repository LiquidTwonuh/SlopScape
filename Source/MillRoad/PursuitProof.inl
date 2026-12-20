// Solo, 60 Hz. Real enemy movement and collision on the village road.
// Repeated hit events, sidestep the line, parry and stand in ordinary melee.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("PursuitProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Good,const TCHAR* Why){
  if(!Good){++Errors;ROAD_LOG(Error,TEXT("ROAD pursuit failed frame=%d %s"),Frame,Why);}
 };
 if(Frame==5){
  LoadKeys(true);
  for(const TCHAR* Cue:{TEXT("hound_breath"),TEXT("hound_snap"),TEXT("bone_draw"),TEXT("bone_lunge"),TEXT("shield_tuck"),TEXT("shield_drive")})
   Check(Samples.Contains(Cue),TEXT("warning cues"));
  Unit CheckUnit;CheckUnit.Type=1;CheckUnit.Hunt=1;
  Check(!CheckUnit.Pursuer(),TEXT("named hunt exempt"));
  CheckUnit.Hunt=-1;
  for(int Model:{26,27,64,65,66,67}){CheckUnit.ModelId=Model;Check(!CheckUnit.Pursuer(),TEXT("other beasts exempt"));}
  CheckUnit.Type=2;CheckUnit.ModelId=-1;CheckUnit.Role=2;
  Check(!CheckUnit.Pursuer(),TEXT("hexer exempt"));
 }
 constexpr int Span=295;
 const int Pass=(Frame-5)/Span,T=(Frame-5)%Span;
 const int Id=Pass<4?1:Pass<8?5:Pass<12?4:5;
 const int Scenario=Pass<12?Pass%4:Pass-8;
 const bool Retreat=Scenario==0||Scenario==4;
 if(!T){
  Held.Reset();TrialBuild(0,Scenario==2||Scenario==3?1:4);Move(0,-5.8f,0);
  ToastTime=0;TestHits=0;Sandbox.Freeze=Sandbox.Passive=false;
  Sandbox.Immortal=Scenario>=3&&Scenario!=4&&Scenario!=7;
  for(int J=1;J<Units.Num();++J){
   auto& Other=Units[J];if(Other.Wild())continue;
   if(J!=Id&&!(Scenario==6&&J==4)){
    Other.Start(Fall,.68f);Other.CD=60;Other.Aggro=false;
    Other.Body->SetActorEnableCollision(false);Other.Body->SetActorHiddenInGame(true);continue;
   }
   Other.Home=Ground(Units[0].Feet()+Front*(Scenario==3?124.:Scenario==5?1760.:Scenario==7?1310.:912.)+Right*(J==Id?0:199));
   Other.Body->SetActorLocation(Other.Home+Up*(Other.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),
        false,nullptr,ETeleportType::TeleportPhysics);
   Other.HP=Other.Max=50000;Other.Yaw=180;Other.Posed=false;
   Other.Aggro=true;Other.Stun=0;
  }
  Units[0].Stun=0;
 }
 auto& Foe=Units[Id];auto& P=Units[0];const auto& R=Foe.Chase;
 static int Seen,LastStage,RollAt,Swings,Struck;
 static bool Parried,Avoided,Fixed,PackBurst;
 static float Life,Heading;
 static V LineEnd;
 if(T==0){
  Seen=LastStage=Swings=0;Struck=RollAt=-1;Parried=Avoided=Fixed=PackBurst=false;Life=P.HP;
  Check(Foe.Pursuer()&&!R.Stage&&!R.DoubleHit,TEXT("fixture and reset"));
 }
 // Exercise the actual draw/release and projectile sweep as well as
 // the isolated hit cases. Stay put until both arrows have had time
 // to connect, so retreat alone cannot account for the response.
 if(Scenario==7){
  // Test two deliberate Quickdraw releases, without a sigil volley
  // counting as the second hit or a full-draw slow negating the chase.
  if(!T){
   Aura=4;Sheet.Nodes[4]=3;
   Sheet.Kit[0].Sigil=Sheet.Kit[1].Sigil=0;
  }
  if(T<90){
   const V Aim=Foe.Feet()+Up*100-P.Feet()-Up*150;
   Yaw=Aim.Rotation().Yaw-FMath::RadiansToDegrees(FMath::Atan2(64.,Aim.Size2D()));
   Pitch=Aim.Rotation().Pitch;
  }
  Tap(EKeys::RightMouseButton,Frame-T+2,Frame-T+210);
  Tap(EKeys::LeftMouseButton,Frame-T+6,Frame-T+32);
  Tap(EKeys::LeftMouseButton,Frame-T+49,Frame-T+78);
  // The second hit queues pursuit during the enemy's recoil. Require
  // both impacts on time and stay still until the enemy actually moves.
  if(T==110)Check(TestHits==2&&(R.DoubleHit||R.Stage),TEXT("two arrow hits register pressure"));
  if(T==116){
   ROAD_LOG(Display,TEXT("ROAD pursuit longbow hits=%d stage=%d"),TestHits,R.Stage);
   Check(TestHits==2&&R.Stage,TEXT("two arrows provoke a response before retreat"));
   Held.Add(EKeys::S);
  }
 }
 if(Scenario!=4&&Scenario!=7&&(T==6||T==33)){
  if(T==6){
   Hit(Id,1,Front,0);Hit(Id,1,Front,0);
   Check(!Foe.Chase.DoubleHit,TEXT("one volley"));
  }else{
   TGuardValue<bool> Pulse(TickDamage,Scenario==5);Hit(Id,1,Front,0);
   if(Scenario==5)Check(!R.DoubleHit,TEXT("ticks do not count"));
  }
  if(Scenario==6)Hit(4,1,Front,0);
 }
 if(Retreat&&T==17)Held.Add(EKeys::S);
 if(R.Stage==2&&R.Alpha()>=.35f&&!Fixed){
  Fixed=true;Heading=Foe.Yaw;LineEnd=R.Goal;
 }
 if(Fixed&&(R.Stage==2||R.Stage==3)&&Struck<0)
  Check(FMath::Abs(FMath::FindDeltaAngleDegrees(Heading,Foe.Yaw))<.1&&R.Goal.Equals(LineEnd,1),TEXT("fixed lane after tell"));
 if(Scenario==1&&RollAt<0&&R.Stage==2&&R.Alpha()>.69f){
  RollAt=Frame;Held.Add(EKeys::D);RollQueue=.20f;
 }
 if(RollAt>0&&Frame-RollAt==5)Held.Reset();
 if(Scenario==2&&R.Stage==3&&V::Dist2D(P.Feet(),Foe.Feet())<300&&!Guard){
  P.Yaw=Yaw=0;Held.Add(EKeys::RightMouseButton);Parry=.184f;
 }
 if(Foe.Exposed>0&&Foe.Mode==Reel&&P.HP==Life)Parried=true;
 if(R.Stage!=LastStage){
  ROAD_LOG(Display,TEXT("ROAD pursuit test=%d t=%d stage=%d gap=%.1f hp=%.1f"),Pass,T,R.Stage,V::Dist2D(Foe.Feet(),P.Feet()),P.HP);
  LastStage=R.Stage;Seen|=1<<R.Stage;
  if(R.Stage==4){
   Struck=T;Held.Reset();
   if(!R.Connected&&P.HP==Life&&RollAt>0)Avoided=true;
  }
 }
 if(Scenario==3&&Foe.Mode==Strike&&Foe.Clock<.017f){
  Swings++;
  const float Normal=Foe.Wolf()?.375f+(Foe.Variant==2?.14f:0.f):.424f+Foe.Variant*.051f;
  Check(FMath::IsNearlyEqual(Foe.Impact,Normal),TEXT("unchanged melee timing"));
 }
 if(Scenario==6){
  const int GuardStage=Units[4].Chase.Stage;
  PackBurst|=R.Stage==3||GuardStage==3;
  Check(!(R.Stage&&GuardStage),TEXT("no simultaneous pack bursts"));
 }
 if(T==Span-1){
  if(Retreat||Scenario==7)Check(Fixed&&Struck>=0&&R.Connected&&P.HP<Life,TEXT("retreat was caught"));
  if(Scenario==1)Check(Avoided&&Fixed,TEXT("dodge and opening"));
  if(Scenario==2)Check(Parried,TEXT("parry stops attack"));
  if(Scenario==3)Check(!Seen&&Swings>0,TEXT("toe to toe"));
  if(Scenario==5)Check(!Seen,TEXT("no chase from dots"));
  if(Scenario==6)Check(PackBurst,TEXT("one pack threat"));
  ROAD_LOG(Display,TEXT("ROAD pursuit result pass=%d phases=%d dodge=%d parry=%d swings=%d life=%.1f"),Pass,Seen,Avoided,Parried,Swings,P.HP);
  if(Pass==15){ROAD_LOG(Display,TEXT("ROAD pursuit complete cases=16 failures=%d"),Errors);FPlatformMisc::RequestExit(false);}
 }
 return;
}
