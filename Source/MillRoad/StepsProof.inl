// -RoadProof -MonkProof -benchmark -fps=60 -nosound [-StepShots]
// Drive the actual input bar and let Update own simulation and hit stop.
// One uninterrupted chain, ten distinct arts and a guard with no attacker.
if(FParse::Param(FCommandLine::Get(),TEXT("MonkProof"))){
 // Test() runs before GameTick. The observed motion belongs to the
 // preceding frame even when a variable-rate proof is requested.
 static float PriorStep=0.f;
 const float AppliedStep=PriorStep;PriorStep=LastDt;
 if(Frame<5)return;
 // Keep the finisher inside the combo window and preserve the timed burn
 // check for Twin Suns. Only Vault needs a longer slot among the arts.
 constexpr int Swings=6,ArtFrames=80,LaunchAt=3,CommitAt=LaunchAt+44;
 const int BeatFrames=ClassicMonk()?46:60,VaultFrames=ClassicMonk()?ArtFrames:120;
 const int ArtStart=5+Swings*BeatFrames,AfterVault=ArtStart+VaultFrames;
 const bool Basic=Frame<ArtStart,VaultSlot=!Basic&&Frame<AfterVault;
 const int Index=Basic?(Frame-5)/BeatFrames:VaultSlot?0:1+(Frame-AfterVault)/ArtFrames;
 const int Span=Basic?BeatFrames:VaultSlot?VaultFrames:ArtFrames;
 const int T=Basic?(Frame-5)%BeatFrames:VaultSlot?Frame-ArtStart:(Frame-AfterVault)%ArtFrames;
 const bool Empty=!Basic&&Index==10;
 const int Skill=Basic?-1:Empty?2:Index;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("StepShots"));
 static int Errors=0,Captures=0,PriorHits=0;
 static bool Contact=false,Taken=false;
 static float PriorClock=0,CostStart=0,BaseTempo=1;
 static V StepStart;
 auto Check=[&](bool Good,const TCHAR* Name){
  if(!Good){++Errors;ROAD_LOG(Error,TEXT("ROAD monk frame %d action=%d failed %s"),Frame,Skill,Name);}
 };
 if(Frame==5){
  LoadKeys(true);TrialBuild(0,0);Sandbox.Freeze=true;Sandbox.Immortal=false;Sandbox.PreviewSkills=false;
  for(auto& Piece:Sheet.Kit)Piece.Affix=0;
  Sheet.Nodes[0]=0;Sheet.MonkTraining=0;
  Sheet.Kit[5].Quality=3;Sheet.Kit[5].Relic=LegendId::SloppyToppy;Sheet.Marks|=Hero::StaffGiven;
  for(int I=0;I<3;++I)Check(Sheet.TrainMonk(I),TEXT("training"));
  // A rearranged greatsword bar must not remap the staff.
  Swap(Sheet.Order[0][0],Sheet.Order[0][8]);
  Sync();
  if(Capture){
   if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
   FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
    if(Current!=W||Units.Num()<2)return;
    const V Center=FMath::Lerp(Units[0].Feet(),Units[1].Feet(),.33)+Up*((Units[0].Skill==0||Units[0].Skill==8)?157:108);
    const V Eye=Center+Dir(224)*630+Up*110;
    Host->Eye->SetActorLocationAndRotation(Eye,(Center-Eye).Rotation());
    Host->Eye->GetCameraComponent()->SetFieldOfView(57);
    PC->UpdateCameraManager(0.f);
   });
  }
 }
 if(Units.Num()<2){Check(false,TEXT("need practice target"));FPlatformMisc::RequestExit(false);return;}
 auto& PlayerUnit=Units[0];auto& Foe=Units[1];
 if(!Basic&&Index>10){
  Check(!PlayerUnit.MonkMesh||!PlayerUnit.MonkMesh->IsVisible(),TEXT("staff hidden on weapon change"));
  Check(Sheet.Action(0)==8,TEXT("ordinary weapon layout restored"));
  Check(!Capture||Captures==15,TEXT("five swings and ten staff arts captured"));
  ROAD_LOG(Display,TEXT("ROAD monk complete failures=%d captures=%d"),Errors,Captures);
  FPlatformMisc::RequestExit(false);return;
 }
 const V Axis=Dir(135);
 Foe.Push=V::ZeroVector;
 if(!T){
  // Preserve the real swing and combo timers between basic attacks.
  if(!Basic)Sync();
  Move(0,1,135);PriorHits=TestHits=0;ToastTime=0;Locked=1;
  Mana=Skill==5?20.f:100.f;Stamina=20;Contact=Taken=false;PriorClock=0;
  Foe.Body->GetCharacterMovement()->DisableMovement();Foe.Body->SetActorHiddenInGame(false);
  const double NewRange=Skill==3?335.:Skill==4?405.:Skill==8?568.:Skill==9?385.:178.;
  const double Distance=Skill==0?535.:Skill==1?300.:Skill==6?350.:ClassicMonk()?178.:NewRange;
  const V Here=Ground(PlayerUnit.Feet()+Axis*Distance);
  Foe.Body->SetActorLocation(Here+Up*Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),false,nullptr,ETeleportType::TeleportPhysics);
  Foe.Start(Idle,1);Foe.Yaw=-45;Foe.Max=Foe.HP=50000;Foe.Poison=Foe.SunBurn=0;Foe.Venom=0;
  PlayerUnit.HP=.5f*PlayerUnit.Max;
 }
 if(T==LaunchAt){
  CostStart=Mana;StepStart=PlayerUnit.Feet();
  const float Haste=FMath::Clamp(Sheet.Mod(3)+Sheet.WeaponTempo()+(Frenzy>0?.35f:0.f),0.f,1.1f);
  BaseTempo=StaffTempo(Haste);
 }
 Tap(Basic?EKeys::LeftMouseButton:BarKeys[Skill],Frame-T+LaunchAt);
 if(VaultSlot&&!ClassicMonk()){
  static float BeforeCommitMana=0,BeforeCommitCooldown=0;
  if(T>LaunchAt&&T<=CommitAt){
   Check(VaultAiming()&&!PlayerUnit.Hit&&TestHits==0,TEXT("no damage until second Vault press"));
   Check(V::Dist2D(StepStart,PlayerUnit.Feet())<2,TEXT("no travel while aiming Vault"));
   if(T>=CommitAt-15)Check(FMath::IsNearlyEqual(PlayerUnit.Alpha(),.32f,.002f),TEXT("Vault holds at apex"));
  }
  if(T==CommitAt){BeforeCommitMana=Mana;BeforeCommitCooldown=Cool[0];}
  Tap(BarKeys[0],Frame-T+CommitAt);
  if(T==CommitAt+1){
   Check(!VaultAiming()&&PlayerUnit.Skill==0,TEXT("second Vault press commits"));
   Check(Mana>=BeforeCommitMana&&Cool[0]<=BeforeCommitCooldown,TEXT("Vault spends mana and starts cooldown only once"));
  }
 }
 const bool Attacking=PlayerUnit.Mode==Strike||PlayerUnit.Mode==Lunge||PlayerUnit.Mode==Channel;
 if(T==4){
  Check(Attacking&&PlayerUnit.Skill==Skill&&PlayerUnit.Clock<.018f,TEXT("single cast starts from assigned input"));
  if(Basic){
   constexpr float ContactAt[]={.4f,.41f,.49f,.39f,.58f};
   Check(PlayerUnit.Variant==Index%5,TEXT("five distinct beats then loop"));
   Check(FMath::Abs(PlayerUnit.Duration*BaseTempo-StaffSeconds(Index%5))<.001f,TEXT("staff recovery at equipped haste"));
   Check(FMath::Abs(PlayerUnit.Impact-PlayerUnit.Duration*ContactAt[Index%5])<.001f,TEXT("basic contact phase"));
  }else{
   const auto& Art=StaffMove(Skill);
   Check(Sheet.Action(Skill)==Skill&&Cool[Skill]>0&&!TravelAim.Raw.IsValid(),TEXT("independent staff skill and cooldown"));
   Check(FMath::Abs(PlayerUnit.Duration-Art.Duration)<.001f&&FMath::Abs(PlayerUnit.Impact-Art.Duration*Art.Contact)<.001f,TEXT("authored art timing"));
   Check(FMath::Abs(CostStart-Mana-Art.Cost)<.3f,TEXT("one mana charge per art"));
  }
 }
 if(T==9&&Skill==2&&!Empty){
  Hurt(10,Foe.Feet(),1);
  Check(MonkCounter>0&&PlayerUnit.HP==PlayerUnit.Max*.5f,TEXT("guard caught incoming hit"));
 }
 if(T>=4&&Attacking){
  Check(PlayerUnit.Clock>=PriorClock&&PlayerUnit.Clock-PriorClock<AppliedStep+.0002f,TEXT("clock advanced at most once per update"));
  PriorClock=PlayerUnit.Clock;
  Check(PlayerUnit.MonkMesh&&PlayerUnit.MonkMesh->IsVisible()&&!PlayerUnit.MonkMesh->GetComponentTransform().ContainsNaN(),TEXT("visible finite staff pose"));
  Check(PlayerUnit.LastPosedFrame==Frame-1,TEXT("pose refreshed on combat frame"));
  if(!PlayerUnit.Hit)Check(!TestHits,TEXT("no damage in windup"));
  if(PlayerUnit.Hit&&!Contact){
   Contact=true;
   Check(PlayerUnit.Clock>=PlayerUnit.Impact&&PlayerUnit.Clock<PlayerUnit.Impact+AppliedStep+.0002f,TEXT("first impact window"));
   if(Skill==0)ROAD_LOG(Display,TEXT("ROAD vault lane=%.1f moved=%.1f separation=%.1f"),PlayerUnit.Aim.Size2D(),V::Dist2D(StepStart,PlayerUnit.Feet()),V::Dist2D(Foe.Feet(),PlayerUnit.Feet()));
   Check(TestHits==(Skill==5||Empty?0:1),TEXT("first contact count"));
   if(Skill==5)Check(Mana>=CostStart+32&&Stamina>=45,TEXT("inner fire restores both resources"));
  }
  if(TestHits!=PriorHits){
   Check(TestHits==PriorHits+1,TEXT("no duplicate hit on a single frame"));
   if(PriorHits){
    const float When=Skill==1?.56f:Skill==3?PlayerUnit.Duration*(PriorHits==1?.48f:.72f):PlayerUnit.Duration*.66f;
    Check(PlayerUnit.Clock>=When&&PlayerUnit.Clock<When+AppliedStep+.0002f,TEXT("follow-up contact timing"));
   }
  }
  PriorHits=TestHits;
  if(Capture&&!Taken&&!Empty&&(!Basic||Index<5)&&PlayerUnit.Clock>=PlayerUnit.Impact*(Skill==0?.56f:.83f)){
   Taken=true;++Captures;
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("Monk-%s-%d.png"),Basic?TEXT("Basic"):TEXT("Art"),Index+1)),false,false);
  }
 }
 if(T==Span-2){
  constexpr int Hits[]={1,2,1,3,1,0,1,1,1,2};
  Check(Contact&&!Attacking,TEXT("move completed with impact"));
  const int Expected=Basic?1:Empty?0:Hits[Skill];
  Check(PriorHits==Expected,TEXT("one hit per authored contact"));
  // The second tip lights a two-second burn. At this point one separate
  // half-second damage tick should have arrived after both direct hits.
  if(Skill==9)Check(TestHits==3&&Foe.SunBurn>0&&Foe.SunBurn<=1.5f,TEXT("two direct hits plus one burn tick"));
  else Check(TestHits==Expected,TEXT("no late extra strikes"));
  if(Skill==0){
   const double Beyond=(PlayerUnit.Feet()-Foe.Feet())|Axis;
   Check(Beyond>60&&(ClassicMonk()||FMath::Abs(Beyond-120.)<20.),TEXT("locked Vault lands beyond target"));
  }
  if(!ClassicMonk()&&((!Basic&&(Skill==3||Skill==4||Skill==7||Skill==8||Skill==9))||(Basic&&Index==4))){
   const double Advance=(PlayerUnit.Feet()-StepStart)|Axis;
   const double Clearance=(Foe.Feet()-PlayerUnit.Feet())|Axis;
   Check(Advance>15&&Clearance>48,TEXT("staff advances without passing through the target"));
   ROAD_LOG(Display,TEXT("ROAD monk travel art=%d distance=%.1f clearance=%.1f"),Skill,Advance,Clearance);
  }
  if(Skill==2&&!Empty)Check(PlayerUnit.HP>=PlayerUnit.Max*.529f,TEXT("successful counter restores life"));
  ROAD_LOG(Display,TEXT("ROAD monk %s %d hits=%d expected=%d ticks=%d"),Basic?TEXT("basic"):TEXT("skill"),Index+1,PriorHits,Expected,TestHits-PriorHits);
  if(Empty){
   Check(PlayerUnit.HP==PlayerUnit.Max*.5f,TEXT("empty guard gives no healing"));
   Check(Sheet.MonkTraining>0&&Sheet.Training[0]==Hero::PracticeAt(2)&&Sheet.Training[2]==0,TEXT("hits train battle staff only"));
   ROAD_LOG(Display,TEXT("ROAD battle staff earned %d sword %d staves %d"),Sheet.MonkTraining,Sheet.Training[0],Sheet.Training[2]);
   Sheet.Kit[5].Quality=1;Sheet.Kit[5].Relic=LegendId::None;Sync();
  }
 }
 return;
}

// -RoadProof -StepsProof -benchmark -fps=60 -nosound [-StepShots]
// Exercises the real skill bar, real capsules and the sloping lane used by
// StrideProof. The direct calls also test refusal inside the combat layer.
if(FParse::Param(FCommandLine::Get(),TEXT("StepsProof"))){
 if(Frame<5)return;
 static int Errors=0;
 static float FirstRecharge=0;
 static V LastFrom,ExpectedBlink;
 const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicTravel"));
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD steps frame %d failed %s"),Frame,Why);}
 };
 auto PlaceWolf=[&](float Distance){
  auto& Foe=Units[1];
  Foe.Body->GetCharacterMovement()->StopMovementImmediately();
  Foe.Body->SetActorLocation(Ground(Units[0].Feet()+Dir(135)*Distance)+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
  Foe.Yaw=-45;Foe.Push=V::ZeroVector;Foe.HP=Foe.Max=50000;
 };
 auto ResetTest=[&](int Style){
  TrialBuild(6,Style);Sandbox.Freeze=Sandbox.Immortal=true;
  Move(0,1,135);ToastTime=0;TestHits=0;
 };
 if(Frame==5){
  LoadKeys(true);ResetTest(3);
  auto& LeadUnit=Units[0];
  Locked=1;PlaceWolf(2500);Attack(2);
  Check(LeadUnit.Mode==Idle&&Cool[2]==0&&Mana==100,TEXT("out of range"));
  PlaceWolf(2010);Sandbox.PreviewSkills=false;Sheet.Training[3]=0;
  Attack(2);
  Check(LeadUnit.Mode==Idle&&Cool[2]==0&&Mana==100,TEXT("rank gate"));
  Sheet.Training[3]=Hero::PracticeAt(2);
  Swap(Sheet.Order[3][2],Sheet.Order[3][9]);
 }
 Tap(EKeys::Zero,9);
 if(Frame==12){
  const auto& Foe=Units[1];const auto& LeadUnit=Units[0];
  const V Separation=Flat(Foe.Feet()-LeadUnit.Feet());
  Check(LeadUnit.Mode==Lunge&&LeadUnit.Skill==2&&Cool[9]>0&&Cool[2]==0,TEXT("remapped step"));
  Check((Separation|Dir(Foe.Yaw))>85.&&(Separation.GetSafeNormal()|Dir(LeadUnit.Yaw))>.95,TEXT("behind facing target"));
  Check(Separation.Size()>Foe.Body->GetCapsuleComponent()->GetScaledCapsuleRadius()+34,TEXT("clear capsules"));
 }
 if(Frame==33){
  Check(TestHits==1&&Units[1].HP<Units[1].Max,TEXT("single back strike"));
  ResetTest(3);PlaceWolf(1260);
 }
 Tap(EKeys::Three,39);
 if(Frame==43)Check(Units[0].Skill==2&&V::Dist2D(Units[0].Feet(),Units[1].Feet())<170,TEXT("unlocked reticle target"));
 if(Frame==65){
  ResetTest(2);
  Swap(Sheet.Order[2][7],Sheet.Order[2][1]);
  Sheet.Attributes[3]=100;
  LastFrom=Units[0].Feet();
 }
 if(Frame==88||Frame==110){Move(0,1,135);LastFrom=Units[0].Feet();}
 if(Frame==110&&!Classic)Pitch=-18;
 for(int Start:{68,90,112}){
  // Use the same open lane, facing away from it for S, and at an
  // oblique angle for S+A. Only hold movement at the moment of release.
  const bool Directional=!Classic&&Frame==Start+2&&Start!=112;
  if(Directional){
   Yaw=Start==68?-45:-90;Held.Add(EKeys::S);
   if(Start==90)Held.Add(EKeys::A);
  }
  if(!Classic&&Frame==Start+2){
   const auto Preview=GuidePoint();ExpectedBlink=Preview.Floor;
   Check(Preview.Clear,TEXT("tap destination available"));
   if(!Directional)Check(V::Dist2D(ExpectedBlink,AimPoint(4000))<12,TEXT("neutral Blink uses reticle"));
  }
  Tap(EKeys::Two,Start);
  if(Directional){Held.Remove(EKeys::S);Held.Remove(EKeys::A);}
 }
 if(Frame==71||Frame==93||Frame==115){
  int N=(Frame-71)/22;
  const double Travelled=V::Dist2D(Units[0].Feet(),LastFrom);
  ROAD_LOG(Display,TEXT("ROAD steps blink %d / %.2f m / %d charges / %.3f s"),N+1,Travelled*.01,Blink.Count,Blink.Remaining);
  if(Classic||N<2)Check(FMath::Abs(Travelled-2000.)<8,TEXT("full range"));
  if(!Classic){
   Check(V::Dist2D(Units[0].Feet(),ExpectedBlink)<8,TEXT("released tap reaches preview"));
   if(N<2)Check(((Units[0].Feet()-LastFrom)|Dir(135))>1990,TEXT("backward and diagonal Blink use held movement"));
   else Check(Travelled>80&&Travelled<1800,TEXT("neutral Blink shortens with pitch"));
  }
  Check(Blink.Count==2-N&&(N==2?Cool[1]>0:Cool[1]==0),TEXT("serial stock"));
  if(N==0){
   FirstRecharge=Blink.Remaining;
   Check(FMath::IsNearlyEqual(Blink.Interval,4.5f,.001f),TEXT("CDR"));
  }else Check(Blink.Remaining<FirstRecharge-.2f*N,TEXT("no recharge restart"));
 }
 if(Frame==136){
  const float MP=Mana;
  const V Before=Units[0].Feet();
  Attack(1);
  Check(Blink.Count==0&&Cool[1]>0&&Mana==MP&&Units[0].Feet()==Before,TEXT("fourth refused"));
  Sheet.Kit[5].Style=1;Sync();Sheet.Kit[5].Style=2;Sync();
  Check(Cool[1]>0&&Blink.Count==0,TEXT("cannot refill by swapping"));
  AdvanceBlink(Blink.Remaining+.15f);
  Check(Blink.Count==1&&Cool[1]==0&&FMath::IsNearlyEqual(Blink.Remaining,Blink.Interval-.15f,.001f),TEXT("one recharge with overshoot"));
  Move(0,1,135);Mana=0;Attack(1);
  Check(Units[0].Mode==Idle&&Blink.Count==1&&Mana==0,TEXT("no Blink without mana"));
  Mana=MP;Attack(1);
  Check(Units[0].Skill==7&&Blink.Count==0&&Mana==MP-Sheet.Cost(7),TEXT("recast spends mana and a charge"));
 }
 if(Frame==160){
  Units[1].HP=1;Hit(1,100,Front,0);
  Check(Blink.Count==1&&Blink.Remaining>0,TEXT("kill restores one charge"));
  AdvanceBlink(Blink.Remaining);Check(Blink.Count==2&&Blink.Remaining>0,TEXT("second charge"));
  AdvanceBlink(Blink.Remaining);Check(Blink.Count==3&&Blink.Remaining==0,TEXT("full recharge"));
  // Check the opaque back wall of a real cottage. Landing beyond it is illegal.
  Check(!Rooms.IsEmpty(),TEXT("room fixture"));
  if(!Rooms.IsEmpty()){
   const auto& R=Rooms[0];auto& LeadUnit=Units[0];
   LeadUnit.Body->SetActorLocation(R.Floor+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
   LeadUnit.Yaw=Yaw=(-R.Out).Rotation().Yaw;Held.Add(EKeys::W);Attack(1);Held.Remove(EKeys::W);
   const V End=LeadUnit.Feet();
   Check(((End-R.Floor)|-R.Out)<R.Frontage+40&&Visible(R.Floor+Up*95,End+Up*95),TEXT("back wall blocks Blink"));
  }
 }
 if(Frame==185){
  ResetTest(3);PlaceWolf(700);Locked=1;Yaw=-45;
  Attack(0);
  Check(Units[0].Aim.Size()>540&&Units[0].Aim.Size()<650,TEXT("Flicker stops before lock"));
  Check(Locked==1&&(Units[0].Aim|Dir(135))>540,TEXT("direct lock overrides aim and persists"));
 }
 if(Frame==211){
  Check(((Units[1].Feet()-Units[0].Feet())|Dir(135))>50,TEXT("Flicker stayed on approach side"));
  Check(TestHits==1,TEXT("swept target hit once"));
  ROAD_LOG(Display,TEXT("ROAD steps complete failures=%d"),Errors);
  FPlatformMisc::RequestExit(false);
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("StepShots")))for(int N:{8,12,18,22,42,71,93,115,139,188})
  if(Frame==N)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Step-%03d.png"),N)),false,false);
 return;
}
