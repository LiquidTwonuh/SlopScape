// -RoadProof -TrainingProof -benchmark -fps=60 -nosound -RenderOffscreen
// Use the actual yard, interaction path, damage rules and UI in an isolated trial.
if(FParse::Param(FCommandLine::Get(),TEXT("TrainingProof"))){
 if(Frame<5)return;
 static int Failures=0,Captures=0,FullHit=0,BeforeBurn=0,BeforeDrops=0;
 static Hero BeforePractice;
 static V StrikeAxis;
 static float RestingDPS=0;
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){++Failures;ROAD_LOG(Error,TEXT("ROAD training frame %d failed %s"),Frame,What);}
 };
 auto Shot=[&](const TCHAR* Label){
  ++Captures;
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("Training-%s.png"),Label)),false,false);
 };
 if(Frame==5){
  LoadKeys(true);TrialBuild(3,0);Sandbox.Passive=true;Sandbox.Immortal=true;
  Sheet.Nodes[0]=1<<4;ToastTime=0;
 }
 int Ids[]={-1,-1,-1},Count=0;
 for(int I=1;I<Units.Num();++I){
  const int Slot=Units[I].Dummy;
  if(Slot<0||Slot>=3)continue;
  Ids[Slot]=I;++Count;
 }
 if(Count!=3||Ids[0]<1||Ids[1]<1||Ids[2]<1){
  Check(false,TEXT("three distinct dummies"));FPlatformMisc::RequestExit(false);return;
 }
 constexpr int Center=1;
 auto& HeroUnit=Units[0];auto& TargetUnit=Units[Ids[Center]];
 auto& Setup=Drill[Center];auto& Readout=PracticeMeter;
 auto Open=[&](){
  Use();Check(Menu==Training&&Trainer==Center,TEXT("nearby target opens training"));
 };
 auto Close=[&](){Button(9814);Check(Menu==Play,TEXT("close returns to play"));};
 auto StrikeTarget=[&](float Power){Hit(Ids[Center],Power,StrikeAxis,780);};
 auto CheckProgress=[&](){
  Check(Sheet.Level==BeforePractice.Level&&Sheet.XP==BeforePractice.XP&&
        Sheet.Training[0]==BeforePractice.Training[0]&&Sheet.Training[3]==BeforePractice.Training[3]&&
        Sheet.ShieldTraining==BeforePractice.ShieldTraining&&
        Sheet.MonkTraining==BeforePractice.MonkTraining&&Sheet.Kills==BeforePractice.Kills&&
        Sheet.Coins==BeforePractice.Coins&&Sheet.Trades[15]==BeforePractice.Trades[15]&&
        Sheet.Trades[16]==BeforePractice.Trades[16]&&
        Sheet.Marks==BeforePractice.Marks&&FMemory::Memcmp(Sheet.Ledger,BeforePractice.Ledger,sizeof Sheet.Ledger)==0&&
        Sheet.Items.Num()==BeforePractice.Items.Num()&&Loot.Num()==BeforeDrops,TEXT("no XP, kill credit, coins or loot"));
  for(int Id:Ids){
   auto& Post=Units[Id];
   Check(!Post.Dead()&&V::Dist2D(Post.Feet(),Post.Home)<2&&Post.Push.IsNearlyZero(),TEXT("stationary target"));
  }
 };
 auto FacePost=[&](bool Behind){
  StrikeAxis=Dir(TargetUnit.Yaw)*(Behind?1.:-1.);
  HeroUnit.Body->GetCharacterMovement()->StopMovementImmediately();
  HeroUnit.Body->SetActorLocation(Ground(TargetUnit.Home-StrikeAxis*160)+
    Up*(HeroUnit.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),false,nullptr,ETeleportType::TeleportPhysics);
  HeroUnit.Yaw=Yaw=StrikeAxis.Rotation().Yaw;
 };
 if(Frame==5){FacePost(false);Pitch=-12;Zoom=485;Snap=true;}
 if(Frame==14){
  for(int Id:Ids)Check(Units[Id].DummyMesh&&!Units[Id].Body->IsHidden(),TEXT("dummy visible in yard"));
  Shot(TEXT("Yard"));
 }
 if(Frame==17){
  Sheet.Trades[16]=0;
  BeforePractice=Sheet;BeforeDrops=Loot.Num();
  Open();Button(9813);Button(9801);Button(9803);
  Check(Setup.Level==12&&TargetUnit.Level==12,TEXT("level steps apply immediately"));
  Button(9800);Button(9802);Check(Setup.Level==1,TEXT("decrease level"));
  Button(9804);Check(Setup.Level==Sheet.Level,TEXT("match player level"));
  Button(9806);Button(9806);Button(9808);Button(9808);Button(9810);Button(9810);Button(9811);
  Check(Setup.Pool==2&&Setup.Start==35&&Setup.Guard==25&&Setup.Fixed,TEXT("individual settings"));
  Check(Setup.Life()==5000&&TargetUnit.Max==5000&&TargetUnit.HP==1750,TEXT("35 percent starting health"));
  Check(!Drill[0].Fixed&&!Drill[2].Fixed,TEXT("neighbors unaffected"));
 }
 if(Frame==21)Shot(TEXT("Settings"));
 if(Frame==24){
  Button(9815);
  for(int I=0;I<3;++I)Check(Drill[I].Fixed&&Drill[I].Guard==25&&Units[Ids[I]].HP==1750,TEXT("copy to all"));
  Button(9805);Button(9807);Button(9807);Button(9809);Button(9809);
  Check(Setup.Pool==1&&Setup.Start==100&&Setup.Guard==0&&TargetUnit.HP==1000,TEXT("decrease settings"));
  Close();StrikeTarget(100);
  FullHit=Readout.Damage;
  Check(FullHit==100&&Readout.Hits==1&&Readout.Crits==0&&TargetUnit.HP==900,TEXT("fixed damage"));
  // Run one Prayer tick while pets can still target the post.
  Sheet.Patron=2;Sheet.Faith=60;GuildPulse=GuildSecond=0;
  GuildTick(1.f);
  Check(TargetUnit.Aggro&&GuildPulse>0&&GuildPulse<1&&Sheet.Faith==60&&Sheet.Trades[16]==0,
        TEXT("engaged dummy grants no Prayer XP and uses idle faith drain"));
  Sheet.Patron=0;
 }
 if(Frame==27){
  Open();Button(9810);Button(9810);Check(Readout.Hits==0,TEXT("adjustment clears meter"));
  Close();StrikeTarget(100);Check(Readout.Damage==75,TEXT("25 percent reduction"));
 }
 if(Frame==30){
  Open();Button(9809);Button(9809);Button(9808);Button(9808);Close();
  StrikeTarget(100);
  Check(Readout.Damage==145&&Readout.Crits==0&&TargetUnit.HP==205,TEXT("execute bonus below 40 percent"));
  ROAD_LOG(Display,TEXT("ROAD training normal=%d execute=%d"),FullHit,Readout.Damage);
  TGuardValue<bool> Forced(BranchCrit,true);
  StrikeTarget(100);Check(Readout.Crits==1&&Readout.Resets==1&&TargetUnit.HP==350&&Readout.Damage==350,TEXT("forced crit refills target"));
 }
 if(Frame==34){
  CheckProgress();Open();Button(9806);Button(9806);Button(9807);Button(9807);Button(9815);Button(9812);
  Check(Readout.Damage==0&&Readout.Hits==0&&Readout.Resets==0&&TargetUnit.HP==10000,TEXT("clear meter and restore"));
  Close();Locked=Ids[Center];ToastTime=0;
 }
 if(Frame==39||Frame==41)Input(EKeys::LeftMouseButton,Frame==39?IE_Pressed:IE_Released,Frame==39?1.f:0.f);
 if(Frame==96){
  Check(Readout.Hits==1&&Readout.Damage>0&&TargetUnit.HP<TargetUnit.Max,TEXT("weapon strike through attack input"));
  BeforeBurn=Readout.Damage;TargetUnit.SunPower=40;TargetUnit.SunBurn=.15f;
 }
 if(Frame==112){
  Check(Readout.Hits==2&&Readout.Damage==BeforeBurn+40,TEXT("one burn tick credited"));
  StrikeTarget(100);Check(Readout.Hits==3&&Readout.Elapsed>0&&Readout.DPS()>0,TEXT("live DPS"));
 }
 if(Frame==126){CheckProgress();Shot(TEXT("Meter"));}
 if(Frame==154){
  StrikeTarget(50000);
  Check(Readout.Resets==1&&Readout.Damage==10000&&TargetUnit.HP==TargetUnit.Max&&!TargetUnit.Dead(),TEXT("lethal hit instant refill"));
  CheckProgress();
 }
 if(Frame==420){
  RestingDPS=Readout.DPS();
  Check(Readout.Idle>=4&&Readout.Idle<10&&RestingDPS>0,TEXT("meter visible during idle"));
 }
 if(Frame==442){
  Check(FMath::IsNearlyEqual(RestingDPS,Readout.DPS()),TEXT("DPS stops after inactivity"));
  CheckProgress();Open();Button(9813);
  Check(Setup.Level==1&&Setup.Pool==0&&Setup.Start==100&&Setup.Guard==0&&!Setup.Fixed,TEXT("defaults"));
  // Isolate the innate dagger rule from talents, affixes and legendary powers.
  Button(9806);Button(9811);Button(9812);Close();
  for(auto& Piece:Sheet.Kit){Piece.Affix=0;Piece.Relic=LegendId::None;}
  Sheet.Nodes[0]=Sheet.Nodes[3]=0;
  Sheet.Kit[5].Style=3;Sync();
  FacePost(false);StrikeTarget(100);
  const int FrontHit=Readout.Damage;
  Check(FrontHit==100&&Readout.Crits==0,TEXT("daggers from front"));
  FacePost(true);StrikeTarget(100);
  const int BackHit=Readout.Damage-FrontHit;
  Check(BackHit==165&&Readout.Crits==1,TEXT("daggers from behind guarantee critical"));
  {
   TGuardValue<bool> PoisonTick(TickDamage,true);
   StrikeTarget(100);
  }
  const int PeriodicHit=Readout.Damage-FrontHit-BackHit;
  Check(PeriodicHit==100&&Readout.Crits==1,TEXT("rear poison tick cannot backstab"));
  Open();Button(9812);Close();
  Sheet.Kit[5].Style=0;Sync();FacePost(true);StrikeTarget(100);
  Check(Readout.Damage==100&&Readout.Crits==0,TEXT("rear greatsword does not inherit dagger critical"));
  ROAD_LOG(Display,TEXT("ROAD training front=%d rear=%d tick=%d sword=%d"),FrontHit,BackHit,PeriodicHit,Readout.Damage);
  CheckProgress();
  Sheet.Kit[5].Style=4;Sheet.Nodes[4]=1<<2;Sync();
  HeroUnit.Charge=1;PracticeMeter={};
  for(int N=0;N<48;++N)StrikeTarget(1);
  Check(Readout.Crits==0&&Readout.Damage==48,TEXT("fixed damage suppresses bow critical rolls"));
  CheckProgress();LeaveTrial();
  ROAD_LOG(Display,TEXT("ROAD training complete failures=%d captures=%d"),Failures,Captures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
