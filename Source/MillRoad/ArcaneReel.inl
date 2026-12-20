// Optional, silent reel of the actual game clock. Present casting profiles
// from shoulder height, then return to the player's camera for controls.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("ArcaneReel"))){
 if(Frame<5)return;
 struct FArcView {int Take=0,Start=5,Out=0;V Camera,Mark;};
 static FArcView Scene;
 constexpr int Duration[]={144,150,148,166,172};
 constexpr int Settle=16;
 if(Frame==5){
  Scene=FArcView{};LoadKeys(true);
  FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current!=W||Scene.Take>2)return;
   Host->Eye->SetActorLocationAndRotation(Scene.Camera,(Scene.Mark-Scene.Camera).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(54);
   PC->UpdateCameraManager(0);
  });
 }
 if(Frame-Scene.Start==Duration[Scene.Take]+Settle){
  Scene.Start=Frame;
  if(++Scene.Take==UE_ARRAY_COUNT(Duration)){
   ROAD_LOG(Display,TEXT("ROAD arcana reel complete frames=%d"),Scene.Out);
   FPlatformMisc::RequestExit(false);return;
  }
 }
 const int T=Frame-Scene.Start-Settle;
 const int Take=Scene.Take;
 constexpr int ReelStyle[]={2,6,5,2,5};
 auto& P=Units[0];
 if(T==-Settle){
  TrialBuild(6,ReelStyle[Take]);Sandbox.Freeze=Sandbox.Immortal=true;
  if(ReelStyle[Take]==2){
   SetPage(Bag);Button(7000);Button(7001);Button(7016);SetPage(Play);
  }
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=Take>=3;
  for(auto& Item:Sheet.Kit)Item.Sigil=0;
  Sheet.Nodes[ReelStyle[Take]]=0;
  P.Posed=false;ToastTime=0;BoltLock=0;
  if(Take==3){Move(0,1,135);Pitch=-19;Zoom=465;}
  else Move(0,Take==4?2:-5.8f,0);
  if(Take==4){
   auto& Foe=Units[1];Foe.HP=Foe.Max=50000;
   Foe.Body->SetActorLocation(P.Body->GetActorLocation()+Front*155,false,nullptr,ETeleportType::TeleportPhysics);
  }
 }
 const int Begin=Scene.Start+Settle;
 if(Take<3){
  const float Progress=Ease(T/float(Duration[Take]));
  const double Range=Take==2?604.:528.;
  Scene.Mark=P.Feet()+Front*(Take==2?0.:56.)+Up*(Take==2?98.:143.);
  Scene.Camera=Scene.Mark+Dir(45+43*Progress)*Range+Up*(Take==2?245.-108.*Progress:62.-36.*Progress);
 }
 if(Take==0||Take==1){
  if(T==12||T==78){
   Sheet.Order[ReelStyle[Take]][0]=Take==0?(T==12?0:2):(T==12?4:13);
   Cool[0]=0;Attack(0);
   Target=P.Feet()+Front*839+Up*(Take==1&&T==12?0:119);
  }
 }else if(Take==2){
  Tap(EKeys::V,Begin+9);Tap(EKeys::Two,Begin+41);
 }else if(Take==3){
  Pitch=-19.f+11.f*Ease((T-23)/65.f);
  Tap(EKeys::Eight,Begin+7,Begin+100);Tap(EKeys::W,Begin+131,Begin+157);
 }else{
  Tap(EKeys::V,Begin+11);Tap(EKeys::Two,Begin+29);
  Tap(EKeys::LeftMouseButton,Begin+87);
 }
 if(T>=0&&T%2==0)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Arcane/F%04d.png"),Scene.Out++)),false,false);
 return;
}
