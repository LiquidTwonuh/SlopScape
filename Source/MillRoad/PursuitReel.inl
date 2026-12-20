// -RoadProof -PursuitReel -benchmark -fps=60 -RenderOffscreen -nosound
// 270 pictures at 30 fps. Pair two ranged hits with a retreat. From there
// each enemy owns its approach, aim, contact and recovery in the game loop.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("PursuitReel"))){
 if(Frame<5)return;
 struct FPursuitView {
  int Take=0,Out=0,Evade=-1,Previous=0,Seen=0,Errors=0;
  float Life=0,Fov=61;
  bool Rolled=false,HitHero=false;
  V Camera=V::ZeroVector,Mark=V::ZeroVector;
 };
 static FPursuitView Film;
 constexpr int Pre=26,Length=180;
 constexpr int Foes[]={1,5,4},Weapons[]={4,3,1};
 if(Frame==5){
  Film={};LoadKeys(true);
  // Compose after gameplay so the moving camera never steers the roll.
  FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current!=W||Film.Take>=3)return;
   Host->Eye->SetActorLocationAndRotation(Film.Camera,(Film.Mark-Film.Camera).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(Film.Fov);
   PC->UpdateCameraManager(0.f);
  });
 }
 Film.Take=(Frame-5)/(Length+Pre);
 if(Film.Take>=UE_ARRAY_COUNT(Foes)){
  ROAD_LOG(Display,TEXT("ROAD pursuit reel complete frames=%d failures=%d"),Film.Out,Film.Errors);
  FPlatformMisc::RequestExit(false);return;
 }
 const int T=(Frame-5)%(Length+Pre)-Pre,Begin=Frame-T;
 const int Id=Foes[Film.Take];
 const bool Evading=Film.Take==1;
 if(T==-Pre){
  Held.Reset();TrialBuild(6,Weapons[Film.Take]);ToastTime=0;
  Sandbox.Freeze=Sandbox.Immortal=Sandbox.Passive=false;
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  for(auto& Item:Sheet.Kit)Item.Sigil=0;
  Sheet.Nodes[Sheet.Style()]=0;
  Move(0,-5.8f,0);Locked=Id;
  if(!Units.IsValidIndex(Id)){
   ROAD_LOG(Error,TEXT("ROAD pursuit reel missing opponent"));FPlatformMisc::RequestExit(false);return;
  }
  auto& Foe=Units[Id];
  if(Foe.Hunt!=-1||(Film.Take==0?(!Foe.Wolf()||(Foe.ModelId!=-1&&Foe.ModelId!=9)):
      (Foe.Type!=2||Foe.Role!=Film.Take-1))){
   ROAD_LOG(Error,TEXT("ROAD pursuit reel wrong opponent take=%d type=%d role=%d model=%d hunt=%d"),
     Film.Take,Foe.Type,Foe.Role,Foe.ModelId,Foe.Hunt);FPlatformMisc::RequestExit(false);return;
  }
  // Clear nearby patrols from the lane. Restore() rebuilds them next take.
  for(int I=1;I<Units.Num();I++){
   auto& Other=Units[I];
   if(I==Id||Other.Wild()||V::Dist2D(Other.Feet(),Units[0].Feet())>3800.)continue;
   Other.Start(Fall,.68f);Other.CD=60;Other.Aggro=false;
   Other.Body->SetActorEnableCollision(false);Other.Body->SetActorHiddenInGame(true);
  }
  Foe.Home=Ground(Units[0].Feet()+Front*800);
  Foe.Body->SetActorLocation(Foe.Home+Up*(Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),
                             false,nullptr,ETeleportType::TeleportPhysics);
  Foe.Yaw=180;Foe.Posed=false;
  Film.Evade=-1;Film.Previous=Film.Seen=0;Film.HitHero=Film.Rolled=false;Film.Life=Units[0].HP;
 }
 const auto& E=Units[Id];const auto& P=Units[0];const int Stage=E.Chase.Stage;
 if(T==-21||T==6)Hit(Id,1,Front,0);
 Tap(EKeys::S,Begin-9,Begin+23);
 if(Evading&&Film.Evade<0&&Stage==2&&E.Chase.Alpha()>=.66f)Film.Evade=Frame;
 if(Film.Evade>=0){
  Tap(EKeys::A,Film.Evade,Film.Evade+8);
  Tap(EKeys::LeftControl,Film.Evade,Film.Evade+2);
  if(P.Mode==Roll)Film.Rolled=true;
 }
 if(Stage!=Film.Previous){
  ROAD_LOG(Display,TEXT("ROAD pursuit reel take=%d tick=%d picture=%d stage=%d gap=%.1f hp=%.1f"),
    Film.Take,T,Film.Out,Stage,V::Dist2D(P.Feet(),E.Feet()),P.HP);
  Film.Previous=Stage;Film.Seen|=(1<<Stage);
 }
 if((Stage==3||Stage==4)&&P.HP<Film.Life)Film.HitHero=true;
 // Begin wide under the canopy for the tell. Track the gap to move down into a
 // side view of contact. Swing across the roll to keep the two apart.
 const float Progress=Ease((T+4)/134.f);
 const float Slip=Film.Evade<0?0.f:Ease((Frame-Film.Evade)/34.f);
 const float Angle=Film.Take==0?95-8*Progress:Evading?88+6*Progress+38*Slip:85+14*Progress;
 const double Gap=V::Dist2D(P.Feet(),E.Feet());
 // Remain inside the avenue of trees. Open the lens on long gaps
 // instead of dollying through the roadside branches.
 const double Span=FMath::Clamp(Gap*.36+288.,425.,465.);
 const float Lens=61+42*Ease((Gap-260.)/655.);
 Film.Fov=FMath::Lerp(Film.Fov,Lens,T==-Pre?1.f:.19f);
 const double Lift=Film.Take==0?125.:Evading?198.:156.;
 const V Center=FMath::Lerp(P.Feet(),E.Feet(),.49)+Up*(E.Wolf()?86.:99.);
 const V View=Center+Dir(Angle)*Span+Up*(Lift+FMath::Max(0.,Gap-200.)*.079);
 const double Blend=T==-Pre?1.:.19;
 Film.Mark=FMath::Lerp(Film.Mark,Center,Blend);
 Film.Camera=FMath::Lerp(Film.Camera,View,Blend);
 if(T>=0&&T%2==0)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pursuit/F%04d.png"),Film.Out++)),false,false);
 if(T==Length-1){
  const bool OK=(Film.Seen&28)==28&&(Evading?(Film.Rolled&&!Film.HitHero):Film.HitHero);
  if(!OK)Film.Errors++;
  ROAD_LOG(Display,TEXT("ROAD pursuit reel take=%d seen=%d hit=%d rolled=%d ok=%d"),
    Film.Take,Film.Seen,int(Film.HitHero),int(Film.Rolled),int(OK));
 }
 return;
}
