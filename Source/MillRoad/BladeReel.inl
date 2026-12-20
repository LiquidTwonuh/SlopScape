// -RoadProof -BladeReel -benchmark -fps=60 -RenderOffscreen -nosound
// Six continuous takes, 432 frames at 30 fps. Leave the actual clock, input
// buffering, hit stop, damage, teleports, movement and cloth in the game loop.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("BladeReel"))){
 if(Frame<5)return;
 // For comparing the three blade combos, move the camera behind the
 // weapon shoulder. Capture every step so slow playback needs no interpolation.
 // -GuardStudy captures the stance from the open side, then Bull Rush.
 const bool RushOnly=FParse::Param(FCommandLine::Get(),TEXT("RushStudy"));
 const bool GuardStudy=RushOnly||FParse::Param(FCommandLine::Get(),TEXT("GuardStudy"));
 const bool PlayView=FParse::Param(FCommandLine::Get(),TEXT("PlayView"));
 const bool ArmStudy=PlayView||FParse::Param(FCommandLine::Get(),TEXT("ArmStudy"));
 const bool ReviewStrokes=GuardStudy||ArmStudy||FParse::Param(FCommandLine::Get(),TEXT("StrokeReview"));
 constexpr int HeavyFrames=224,MaceFrames=144;
 struct FTakeSpec {int Style,Frames;float Range,StartAngle,Sweep;};
 constexpr FTakeSpec Cuts[]={
  {0,HeavyFrames,190,52,37},{1,118,164,102,-36},{5,MaceFrames,151,64,35},
  {3,90,133,84,-32},{3,122,720,0,0},{2,166,0,0,0}
 };
 constexpr FTakeSpec Stance[]={{0,HeavyFrames,190,-62,-44},{5,MaceFrames,156,-48,-41},{0,84,1120,156,-15}};
 struct FBladeReel{
  int Take=0,Start=5,Out=0,Click=0,Queued=-1,Errors=0;
  V Origin=V::ZeroVector,Camera=V::ZeroVector,Look=V::ZeroVector;
  float Lens=55;
 };
 static FBladeReel Reel;
 if(Frame==5){
  Reel=FBladeReel{};
  if(RushOnly){Reel.Take=2;Reel.Out=HeavyFrames+MaceFrames;}
  LoadKeys(true);
  // Let the controller use the genuine attack direction. Compose the
  // spectator view only after the camera and hero have finished this tick.
  // AMillMode removes its world delegates on EndPlay.
  if(!PlayView)FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current!=W||Reel.Take>=5)return;
   Host->Eye->SetActorLocationAndRotation(Reel.Camera,(Reel.Look-Reel.Camera).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(Reel.Lens);
   PC->UpdateCameraManager(0.f);
  });
 }
 if(Units.Num()<6){
  ROAD_LOG(Error,TEXT("ROAD blades missing sparring partner"));FPlatformMisc::RequestExit(false);return;
 }
 constexpr int Settle=12;
 const FTakeSpec* Sequence=GuardStudy?Stance:Cuts;
 const int NumTakes=GuardStudy?UE_ARRAY_COUNT(Stance):ArmStudy?1:ReviewStrokes?4:UE_ARRAY_COUNT(Cuts);
 if(Frame-Reel.Start==Sequence[Reel.Take].Frames+Settle){
  const bool OK=GuardStudy&&Reel.Take==2?TestHits==1:Reel.Take==0?TestHits==5:Reel.Take<4?TestHits==3:Reel.Take==4?TestHits==1:
      Blink.Count==0&&V::Dist2D(Reel.Origin,Units[0].Feet())>5700.;
  if(!OK)++Reel.Errors;
  ROAD_LOG(Display,TEXT("ROAD blades take=%d hits=%d travel=%.2fm charges=%d ok=%d"),
    Reel.Take,TestHits,V::Dist2D(Reel.Origin,Units[0].Feet())*.01,Blink.Count,int(OK));
  Reel.Start=Frame;
  if(++Reel.Take==NumTakes){
   ROAD_LOG(Display,TEXT("ROAD blades complete frames=%d failures=%d"),Reel.Out,Reel.Errors);
   FPlatformMisc::RequestExit(false);return;
  }
 }
 const int T=Frame-Reel.Start-Settle;
 const auto& Cut=Sequence[Reel.Take];
 const bool Charging=GuardStudy&&Reel.Take==2;
 const float Progress=Ease(T/float(Cut.Frames));
 const bool Melee=Reel.Take<4,Behind=Reel.Take==4;
 const int Opponent=Melee?5:1;
 if(T==-Settle){
  TrialBuild(6,Cut.Style);
  Sandbox.Freeze=Sandbox.Immortal=true;
  if(Cut.Style==3||Cut.Style==2){
   SetPage(Bag);Button(7000);Button(Cut.Style==3?7002:7001);Button(7016);SetPage(Play);
  }
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=!Melee;
  for(auto& Item:Sheet.Kit)Item.Sigil=0;
  Sheet.Nodes[Cut.Style]=0;
  // Give the orbit the clear southern section of the lane, before the
  // timber stalls on the village's east side enter its camera path.
  if(Melee)Move(0,-5.8f,0);
  else if(Behind)Move(0,1,135);
  else{
   // Line up south of the village, along the mill bridge's centerline.
   // Each Blink starts at the previous landing, with no reset or refill.
   Move(0,-11,2.86f);Pitch=-12;Zoom=446;Video.FOV=80;
  }
  Reel.Origin=Units[0].Feet();
  Reel.Queued=-1;Reel.Click=0;Units[0].Posed=false;
  ToastTime=0;TestHits=0;
  if(Melee||Behind){
   auto& Foe=Units[Opponent];
   Foe.Body->GetCharacterMovement()->StopMovementImmediately();
   const V Foot=Ground(Reel.Origin+Dir(Yaw)*Cut.Range);
   Foe.Body->SetActorLocation(Foot+Up*(Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),
                              false,nullptr,ETeleportType::TeleportPhysics);
   Foe.Yaw=Yaw-180;Foe.HP=Foe.Max=100000;Foe.Posed=false;
   Locked=Opponent;
  }
 }
 auto& P=Units[0];
 if(Melee){
  Sheet.Training[Cut.Style]=0;
  // One buffered tap per blow. Keep knockback and the actor's own steps.
  if(Charging){
   if(T==14){Sheet.Order[0][0]=0;Attack(0);}
  }else if(T==14||(P.Mode==Strike&&P.Variant<(Cut.Style==0?GreatswordCount-1:2)&&P.Variant!=Reel.Queued&&P.Alpha()>=.40f)){
   Reel.Queued=P.Mode==Strike?P.Variant:-1;
   Reel.Click=Frame;
  }
  if(!Charging)Tap(EKeys::LeftMouseButton,Reel.Click,Reel.Click+1);
  double FocusFraction=.40,Height=Cut.Style==0?126.:108.,Lift=78.+24.*Progress;
  float Far=Cut.Style==0?557.f:Cut.Style==3?439.f:495.f;
  float Azimuth=Cut.StartAngle+Cut.Sweep*Progress;
  if(Charging){
   // Stay above the lane throughout the lunge. A side camera travels
   // through a fence and the adjacent tree when it follows the full dash.
   FocusFraction=.13;Height=110.;Lift=193.;Far=540.f;
  }else if(GuardStudy){
   FocusFraction=.18;Height=110.;Lift=53.;Far=470.f;
  }else if(ArmStudy){
   // Leave room above the helmet for the two-handed overhead and
   // below the heel to see the plant. Keep the camera inside the trees.
   FocusFraction=.23;Height=132.+24.*Progress;Lift=34.;Far=433.f;Azimuth=55.f+58.f*Progress;
  }else if(ReviewStrokes){
   Azimuth=145.f-16.f*Progress;Lift=112.;
  }
  const V Center=FMath::Lerp(P.Feet(),Units[Opponent].Feet(),FocusFraction)+Up*Height;
  const V Mark=Center+Dir(Azimuth)*(Far-42.f*Progress)+Up*Lift;
  const double Weight=T==-Settle?1.:Charging?.68:.24;
  Reel.Look=FMath::Lerp(Reel.Look,Center,Weight);
  Reel.Camera=FMath::Lerp(Reel.Camera,Mark,Weight);
  Reel.Lens=ArmStudy?71.f+12.f*Progress:56.f;
 }else if(Behind){
  Tap(EKeys::Three,Reel.Start+Settle+42);
  // Keep both ends of the warp visible. Follow the flash along the road
  // into a close side view, without flipping 180 degrees with the player.
  const V Path=Dir(135),Side=Dir(225);
  const float Slide=Ease((T-38)/25.f);
  const V End=Units[1].Feet();
  Reel.Look=FMath::Lerp(Reel.Origin+Path*237,End+Path*63,double(Slide))+Up*88;
  Reel.Camera=FMath::Lerp(Reel.Origin-Path*265,End+Path*49,double(Slide))+
              Side*(495.-48.*Progress)+Up*(286.-107.*Slide);
  Reel.Lens=76.f-10.f*Slide;
 }else{
  // Use the normal over-shoulder game camera and visible charge pips here.
  for(int N:{30,65,100})Tap(EKeys::Eight,Reel.Start+Settle+N);
  Tap(EKeys::W,Reel.Start+Settle+123,Reel.Start+Settle+157);
 }
 if(T>=0&&(ReviewStrokes||T%2==0))FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("%s/F%04d.png"),PlayView?TEXT("PlayerView"):GuardStudy?TEXT("Guard"):ArmStudy?TEXT("Study"):TEXT("Blades"),Reel.Out++)),false,false);
 return;
}
