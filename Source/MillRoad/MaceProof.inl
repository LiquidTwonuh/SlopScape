// Two views of the same real-time combo, first against air and then with
// actual contact. Point the camera independently from the attack heading.
if(FParse::Param(FCommandLine::Get(),TEXT("MaceFilmProof"))){
 const int Tick=(Frame-1)%136;
 const bool Opponent=Frame>136;
 if(Tick==4){
  TrialBuild(6,5);Move(0,2,0);Sandbox.Freeze=true;Sandbox.Immortal=true;ToastTime=0;
  if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
  for(auto& Item:Sheet.Kit)Item.Sigil=0;
  if(Opponent){
   auto& E=Units[1];E.Max=E.HP=100000;E.Yaw=180;
   E.Body->SetActorLocation(Units[0].Body->GetActorLocation()+Front*184,false,nullptr,ETeleportType::TeleportPhysics);
  }
  TestHits=0;
 }
 if(Tick>=4){
  auto& P=Units[0];Sheet.Training[5]=0;
  if(Tick>=28&&Tick<=80&&!(P.Mode==Strike&&P.Variant==2)){
   Yaw=0;float Last=P.LastSwing;Attack(-1);
   if(P.LastSwing!=Last)ROAD_LOG(Display,TEXT("ROAD mace take %d start %d"),P.Variant,Frame);
  }
  Yaw=Opponent?-63.f:-127.f;Zoom=Opponent?386:352;Pitch=Opponent?-13:-8;
  if(Tick>=10&&Tick<=132)
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Mace-%03d.png"),Frame)),false,false);
  if(Frame==269){
   ROAD_LOG(Display,TEXT("ROAD mace footage hits %d"),TestHits);
   FPlatformMisc::RequestExit(false);
  }
 }
 return;
}
// -RoadProof -MaceProof -benchmark -fps=60. Exercise buffered input in the
// game loop, including contact freeze. Measure first hit to seventh so both
// ends of the interval are the same beat. No input or save from a live slot.
if(FParse::Param(FCommandLine::Get(),TEXT("MaceProof"))){
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD mace failed %s at frame %d"),Why,Frame);
 };
 static int Pass=0,Start=6,First=0,Contacts=0;
 constexpr int StylesToTime[]={5,5,1,3};
 if(Frame<Start)return;
 if(Frame>760){Check(false,TEXT("combo timeout"));FPlatformMisc::RequestExit(false);return;}
 if(Pass==4){
  const int T=Frame-Start;
  if(T==0){
   TrialBuild(0,5);Move(0,2,0);Sandbox.Freeze=true;ToastTime=0;TestHits=0;
   Sheet.Training[5]=0;
  }
  auto& HeroUnit=Units[0];
  Tap(EKeys::LeftMouseButton,Start);
  Tap(EKeys::RightMouseButton,Start+21,Start+44);
  if(T==38)Check(Guard&&HeroUnit.Mode==Idle,TEXT("guard after blow"));
  Tap(EKeys::LeftMouseButton,Start+80);
  if(T==85)Check(HeroUnit.Mode==Strike&&HeroUnit.Variant==0&&HeroUnit.SwingCarry==1.f,TEXT("late tap restarts"));
  Tap(EKeys::LeftControl,Start+94);
  if(T==97)Check(HeroUnit.Mode==Roll&&!HeroUnit.Hit,TEXT("dodge during windup"));
  Tap(EKeys::LeftMouseButton,Start+135);
  if(T==154)Check(HeroUnit.Mode==Strike&&HeroUnit.Hit&&TestHits==0,TEXT("miss"));
  Tap(EKeys::LeftControl,Start+156);
  if(T==160){
   Check(HeroUnit.Mode==Roll,TEXT("dodge after contact"));
   ROAD_LOG(Display,TEXT("ROAD mace complete"));FPlatformMisc::RequestExit(false);
  }
  return;
 }
 const int Style=StylesToTime[Pass];
 const bool Fast=Pass==1;
 if(Frame==Start){
  LoadKeys(true);TrialBuild(6,Style);Move(0,2,0);Sandbox.Freeze=true;Sandbox.Immortal=true;ToastTime=0;
  // Synthetic haste to exercise the 2.1x cap.
  for(auto& Item:Sheet.Kit){Item.Sigil=0;Item.Affix=Fast?3:0;Item.Quality=Fast?4:0;}
  Contacts=TestHits=0;
  Units[1].HP=Units[1].Max=100000;
 }
 auto& P=Units[0];auto& Dummy=Units[1];
 Sheet.Training[Style]=Fast?Hero::PracticeAt(99):0;
 Frenzy=Fast?3.f:0.f;
 Dummy.Body->SetActorLocation(P.Body->GetActorLocation()+Front*143,false,nullptr,ETeleportType::TeleportPhysics);
 Dummy.Push=V::ZeroVector;
 if(!Pass&&Contacts<3&&P.Mode==Strike&&P.Weapon){
  static double OuterY=0,OuterZ=0;
  const V Head=P.Weapon->GetComponentTransform().TransformPosition(Up*68)-P.Feet();
  if(P.Clock==0){OuterY=0;OuterZ=0;}
  OuterY=FMath::Max(OuterY,(P.Variant==0?1.:-1.)*Head.Y);
  OuterZ=FMath::Max(OuterZ,Head.Z);
  if(TestHits>Contacts){
   ROAD_LOG(Display,TEXT("ROAD arc %d side %.1f top %.1f contact %.1f %.1f %.1f"),P.Variant,OuterY,OuterZ,Head.X,Head.Y,Head.Z);
   Check(P.Variant==2?OuterZ>230&&Head.Z<145:OuterY>80,TEXT("blunt swing path"));
   Check(FMath::Abs(Head.Y)<24&&Head.X>110,TEXT("mace centered on target"));
  }
 }
 if(TestHits>Contacts){
  Check(TestHits==Contacts+1&&P.Hit&&P.Mode==Strike&&P.Skill<0,TEXT("one hit per tap"));
  Check(P.Variant==Contacts%3,TEXT("combo order"));
  Check(P.Clock>=P.Impact&&P.Clock<P.Impact+LastDt+.0001f,TEXT("contact window"));
  Check(P.Weapon&&!P.Weapon->GetComponentTransform().ContainsNaN(),TEXT("grip"));
  if(!Contacts)First=Frame;
  if(Contacts<3)ROAD_LOG(Display,TEXT("ROAD beat %d %d frame %d swing %.4f contact %.4f"),Pass,P.Variant,Frame,P.Duration,P.Impact);
  if(++Contacts==7){
   ROAD_LOG(Display,TEXT("ROAD mace pass %d style %d frames %d rate %.3f"),Pass,Style,Frame-First,FMath::Min(2.1f,1.f+Sheet.WeaponTempo()+Sheet.Mod(3)+(Fast?.35f:0.f)));
   if(Style==5){
    // Same six-interval sword cadence at each rank. The mace keeps the
    // established damage budget relative to sword speed after retiming.
    constexpr int BaselineFrames[]={130,80};
    const float Power=(MaceCombo[0].Power+MaceCombo[1].Power+MaceCombo[2].Power)/3.f;
    const float Ratio=Power*BaselineFrames[Pass]/(Frame-First);
    ROAD_LOG(Display,TEXT("ROAD mace sustained ratio %.4f"),Ratio);
    Check(FMath::Abs(Ratio-1.f)<.05f,TEXT("sustained base damage"));
   }else Check(FMath::Abs(Frame-First-(Style==1?130:92))<=3,TEXT("other weapon cadence"));
   Pass++;Start=Frame+3;return;
  }
 }
 // New tap each frame to probe the earliest legal chain point.
 Tap(EKeys::LeftMouseButton,Frame);
 Tap(EKeys::LeftMouseButton,Frame-2);
 return;
}
