// -RoadProof -StealthProof -benchmark -fps=60 -nosound -RenderOffscreen
// Run ordinary input, camera and EnemyTick on a clear section of Mill Road.
if(FParse::Param(FCommandLine::Get(),TEXT("StealthProof"))){
 if(Frame<5)return;
 static int Errors=0,Captures=0,AlertFrame=0;
 auto Check=[&](bool OK,const TCHAR* Case){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD stealth frame %d failed %s"),Frame,Case);}
 };
 auto Shot=[&](const TCHAR* Name){
  ++Captures;
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Stealth-%s.png"),Name)),false,false);
 };
 if(Units.Num()<2||Units[1].Dummy>=0||Units[1].Wild()){
  Check(false,TEXT("ordinary enemy fixture"));FPlatformMisc::RequestExit(false);return;
 }
 auto PlaceFoe=[&](float Gap,bool Rear){
  auto& Foe=Units[1];
  // Keep normal pursuit and aggro enabled. A solo group without a patrol
  // route gives the detection test a fixed heading until the wolf sees us.
  Foe.SiteId=-1;Foe.Group=8300;Foe.Yaw=Rear?0.f:180.f;
  Foe.Home=Ground(Units[0].Feet()+Front*Gap);
  Foe.Body->GetCharacterMovement()->StopMovementImmediately();
  Foe.Body->SetActorLocation(Foe.Home+Up*(Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),
     false,nullptr,ETeleportType::TeleportPhysics);
  Foe.Body->SetActorHiddenInGame(false);Foe.Posed=false;
  Check(Visible(Foe.Feet()+Up*81,Units[0].Feet()+Up*76),TEXT("open sightline"));
 };
 auto Lane=[&](float Gap,bool Rear=false){
  TrialBuild(3,3);Move(0,-5.8f,0);
  Sandbox.Freeze=Sandbox.Passive=Sandbox.Immortal=false;
  Pitch=-28;Zoom=720;ToastTime=0;PlaceFoe(Gap,Rear);
 };
 if(Frame==5){LoadKeys(true);Lane(1400);Mana=9;}
 Tap(EKeys::V,5);
 if(Frame==5)Check(Aura<0&&Mana==9,TEXT("insufficient mana"));
 if(Frame==9){Mana=100;PlaceFoe(600,false);}
 Tap(EKeys::V,9);
 if(Frame==9){
  Check(Aura==3&&Mana==90,TEXT("V costs ten mana"));
  Check(FMath::Abs(V::Dist2D(Units[0].Feet(),Units[1].Feet())-600.)<2.,TEXT("six metre approach"));
  ToastTime=0;
 }
 // Advance the aura clock past an ordinary cooldown without moving either actor.
 if(Frame==40)AuraAge+=60.f;
 if(Frame==50){
  Check(Aura==3&&AuraAge>=60&&!Units[1].Aggro,TEXT("unseen at six metres without timeout"));
  Shot(TEXT("Standing"));
 }
 Tap(EKeys::Z,56,183);Tap(EKeys::W,56,183);
 if(Frame>=56&&Frame<=182&&!AlertFrame){
  auto& Foe=Units[1];
  const double Gap=V::Dist2D(Units[0].Feet(),Foe.Feet());
  if(Foe.Aggro){
   AlertFrame=Frame;
   ROAD_LOG(Display,TEXT("ROAD stealth detected at %.1f cm"),Gap);
   Check(Gap<=402&&Gap>360&&Aura<0,TEXT("front detection at four metres"));
  }else Check(Aura==3&&Gap>380,TEXT("approach remains hidden until detection"));
  if(Frame==75){
   Check(Gap>410&&Gap<585&&Aura==3&&!Foe.Aggro,TEXT("walking undetected"));
   Shot(TEXT("Walking"));
  }
 }
 if(AlertFrame&&Frame==AlertFrame+1){
  const float Before=Mana;
  ToggleAura();
  Check(Aura<0&&Units[1].Aggro&&Mana==Before,TEXT("cannot dismiss an active pursuer with stealth"));
 }
 if(Frame==185)Check(AlertFrame>0&&Captures==2,TEXT("walked through detection ring"));
 // At the same short distance a rear approach permits a dagger strike.
 if(Frame==194)Lane(175,true);
 Tap(EKeys::V,194);
 if(Frame==208){
  Check(Aura==3&&!Units[1].Aggro,TEXT("unseen behind at dagger reach"));
  PlaceFoe(109,true);
 }
 if(Frame==211)Check(Aura<0&&Units[1].Aggro,TEXT("rear detection inside 120 cm"));
 if(Frame==218)Lane(600);
 Tap(EKeys::V,218);
 if(Frame==224)Check(Aura==3&&!Units[1].Aggro,TEXT("unseen before distant strike"));
 Tap(EKeys::LeftMouseButton,224);
 if(Frame==226)Check(Aura<0&&Units[0].Mode==Strike&&Units[1].HP==Units[1].Max,TEXT("a missed attack breaks stealth at startup"));
 if(Frame==238)Lane(600);
 Tap(EKeys::V,238);
 if(Frame==244){
  const float Life=Units[0].HP;
  Check(Aura==3,TEXT("unseen before damage"));
  Hurt(15,Units[1].Feet(),1);
  Check(Aura<0&&Units[0].HP<Life,TEXT("taking damage breaks stealth"));
 }
 if(Frame==256)Lane(600);
 Tap(EKeys::V,256);
 if(Frame==262){
  Check(Aura==3&&!Units[1].Aggro,TEXT("active before switching weapons"));
  Sheet.Kit[5].Style=0;Sync();
  Check(Aura<0,TEXT("switching weapons ends stealth"));
 }
 if(Frame==266){
  Check(Units[1].Aggro,TEXT("same enemy normally acquires at six metres"));
 }
 if(Frame==272){
  Lane(1600);
  const auto* Post=Units.FindByPredicate([](const Unit& U){return U.Dummy==1;});
  Check(Post!=nullptr,TEXT("training target present"));
  if(Post){
   const V NearPost=Post->Home+Dir(Post->Yaw)*106;
   Move(NearPost.Y*.01f,NearPost.X*.01f,Post->Yaw+180);
  }
  PlaceFoe(1600,false);
 }
 Tap(EKeys::V,272);
 if(Frame==280){
  Check(NearbyPost()==1&&Aura==3,TEXT("practice dummies have no detection radius"));
  LeaveTrial();
  ROAD_LOG(Display,TEXT("ROAD stealth complete failures=%d captures=%d"),Errors,Captures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
