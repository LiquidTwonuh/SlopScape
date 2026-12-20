// -RoadProof -MonkReel -benchmark -fps=60 -nosound -RenderOffscreen
// Fixed 60 Hz simulation, 420 consecutive images at 30 fps.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("MonkReel"))){
 if(Frame<5)return;
 struct FStaffTake {int Art,Length,Hits;float Range,Angle,Arc,Radius,Height;};
 constexpr FStaffTake Sequence[]={
  {-2,144,0,0,39,40,428,105}, {-1,158,5,187,224,25,500,122},
  {3,94,3,194,195,22,489,114}, {4,92,1,193,217,27,531,125},
  {0,112,1,535,228,-10,738,158}, {8,120,1,209,216,27,638,166},
  {9,120,2,181,248,-36,514,121}
 };
 struct FStaffFilm{
  int Take=0,Start=5,Out=0,Errors=0,Seen=0;
  V Eye=V::ZeroVector,Look=V::ZeroVector;
 };
 static FStaffFilm Film;
 if(Frame==5){
  LoadKeys(true);TrialBuild(6,0);
  Sandbox.Freeze=Sandbox.Immortal=true;
  for(auto& Item:Sheet.Kit){Item.Affix=0;Item.Sigil=0;}
  Sheet.Nodes[0]=Sheet.Training[0]=0;
  Sheet.Kit[5].Quality=3;Sheet.Kit[5].Relic=LegendId::SloppyToppy;Sheet.Marks|=Hero::StaffGiven;
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current!=W)return;
   Host->Eye->SetActorLocationAndRotation(Film.Eye,(Film.Look-Film.Eye).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(66.f);
   PC->UpdateCameraManager(0.f);
  });
 }
 if(Units.Num()<2){ROAD_LOG(Error,TEXT("ROAD monk reel missing foe"));FPlatformMisc::RequestExit(false);return;}
 constexpr int Settle=12;
 if(Film.Take>=int(UE_ARRAY_COUNT(Sequence)))return;
 const auto& Prior=Sequence[Film.Take];
 if(Frame-Film.Start==Settle+Prior.Length){
  const bool OK=TestHits>=Prior.Hits&&(Prior.Art!=-1||Film.Seen==31);
  if(!OK)++Film.Errors;
  ROAD_LOG(Display,TEXT("ROAD monk reel art=%d hits=%d seen=%d ok=%d"),Prior.Art,TestHits,Film.Seen,int(OK));
  Film.Start=Frame;Film.Seen=0;
  if(++Film.Take==int(UE_ARRAY_COUNT(Sequence))){
   ROAD_LOG(Display,TEXT("ROAD monk reel complete frames=%d failures=%d"),Film.Out,Film.Errors);
   FPlatformMisc::RequestExit(false);return;
  }
 }
 const auto& Cut=Sequence[Film.Take];
 const int T=Frame-Film.Start-Settle;
 const bool Opening=Cut.Art==-2,Vault=Cut.Art==0;
 auto& P=Units[0];auto& Foe=Units[1];
 Foe.Push=V::ZeroVector;
 if(T==-Settle){
  Sync();TestHits=0;ToastTime=0;Mana=Stamina=100;
  if(Opening)Move(0,-5.8f,0);
  else{
   // Keep the road sign out of the orbit, including the wide vault shot.
   Move(-1.5f,-5.8f,135);Locked=1;
   Foe.Body->GetCharacterMovement()->DisableMovement();
   Foe.Body->SetActorHiddenInGame(false);
   const V Here=Ground(P.Feet()+Dir(135)*Cut.Range);
   Foe.Body->SetActorLocation(Here+Up*(Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),false,nullptr,ETeleportType::TeleportPhysics);
   Foe.Start(Idle,1);Foe.Yaw=-45;Foe.HP=Foe.Max=50000;Foe.Posed=false;Foe.React=0;
  }
 }
 if(Opening){
  Tap(EKeys::Z,Film.Start+Settle+43,Film.Start+Settle+124);
  Tap(EKeys::W,Film.Start+Settle+45,Film.Start+Settle+122);
 }else if(Cut.Art<0){
  if(T==17)Input(EKeys::LeftMouseButton,IE_Pressed,1);
  if(P.Mode==Strike&&P.Skill<0){
   Film.Seen|=1<<P.Variant;
   if(P.Variant==4&&Held.Contains(EKeys::LeftMouseButton))Input(EKeys::LeftMouseButton,IE_Released,0);
  }
 }else Tap(BarKeys[Cut.Art],Film.Start+Settle+19);
 const float Fraction=Ease(Sat(T/float(Cut.Length)));
 const float Angle=Cut.Angle+Cut.Arc*Fraction;
 const V Center=FMath::Lerp(P.Feet(),Foe.Feet(),Opening?0.:Vault?.44:.32)+Up*Cut.Height;
 const V Spot=Center+Dir(Angle)*(Cut.Radius-18*Fraction)+Up*(Vault?121.:59.);
 const double Weight=T==-Settle?1.:Vault?.33:.20;
 Film.Eye=FMath::Lerp(Film.Eye,Spot,Weight);Film.Look=FMath::Lerp(Film.Look,Center,Weight);
 if(T>=0&&T%2==0)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
  FPaths::ProjectSavedDir()/FString::Printf(TEXT("MonkReel/F%04d.png"),Film.Out++)),false,false);
 return;
}
