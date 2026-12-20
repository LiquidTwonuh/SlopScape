// -RoadProof -GuideProof -benchmark -fps=60 -nosound [-GuideShots]
if(FParse::Param(FCommandLine::Get(),TEXT("GuideProof"))){
 if(Frame<5)return;
 static int Errors=0;
 static V StartSpot,Expected;
 static float LongAim=0;
 auto Check=[&](bool Good,const TCHAR* Name){
  if(!Good){++Errors;ROAD_LOG(Error,TEXT("ROAD guide frame %d failed %s"),Frame,Name);}
 };
 auto Reset=[&](int Family){
  TrialBuild(6,Family);Sandbox.Freeze=Sandbox.Immortal=true;
  Move(0,1,135);Pitch=-9;Zoom=465;ToastTime=0;
  for(auto& Item:Sheet.Kit)Item.Sigil=0;
  StartSpot=Units[0].Feet();
 };
 auto Shot=[&](int Number){
  if(FParse::Param(FCommandLine::Get(),TEXT("GuideShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("Guide-%03d.png"),Number)),false,false);
 };
 // Remap every movement ability onto the same key, preserving its own
 // identity. Tile position and weapon-local ID deliberately differ.
 constexpr int ActionsToGuide[][2]={
  {2,7},{3,2},{0,0},{0,2},{0,4},{0,5},{1,0},{1,4},{1,5},{1,7},{2,8},{2,9},
  {3,0},{3,4},{3,6},{3,7},{4,2},{4,7},{5,4},{5,9},{6,6},{1,16},{1,18},{3,16}
 };
 constexpr int Span=65,Total=UE_ARRAY_COUNT(ActionsToGuide);
 const int N=(Frame-5)/Span,T=(Frame-5)%Span;
 if(Frame==5){
  LoadKeys(true);
  int Count=0;for(int F=0;F<7;F++)for(int A=0;A<20;A++)Count+=CanGuide(F,A)?1:0;
  Check(Count==Total,TEXT("movement count"));
 }
 if(N<Total){
  const int Family=ActionsToGuide[N][0],Art=ActionsToGuide[N][1];
  if(!T){
   Reset(Family);
   Check(CanGuide(Family,Art),TEXT("recognized"));
   if(Art<10)Swap(Sheet.Order[Family][9],Sheet.Order[Family][Art]);
   else Sheet.Order[Family][9]=Art;
   if(IsShadowstep(Family,Art)){
    auto& Foe=Units[1];Foe.HP=Foe.Max=50000;Foe.Yaw=-45;
    Foe.Body->SetActorLocation(Ground(StartSpot+Dir(135)*1490)+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
   }
  }
  Tap(EKeys::Zero,5+N*Span+2,5+N*Span+20);
  if(T==13){
   Check(Guiding()&&Mana==100&&Cool[9]==0&&Units[0].Mode==Idle,TEXT("no early spend"));
   if(!N)LongAim=V::Dist2D(GuidePoint().Floor,StartSpot);
   if(!IsShadowstep(Family,Art))Pitch=-16;
  }
  if(T==19){
   auto Choice=GuidePoint();
   Check(Choice.Clear,TEXT("valid lane"));
   Expected=Choice.Floor;
   if(!N)Check(LongAim>V::Dist2D(Expected,StartSpot)+150,TEXT("pitch changes range"));
   if(N<3||N==16||N==21)Shot(N);
  }
  if(T==22)Check(BranchArt==Art&&Mana<100&&Prime<0&&!Guiding()&&!TravelAim.Queued,TEXT("committed once"));
  if(T==60){
   const double Miss=V::Dist2D(Units[0].Feet(),Expected);
   ROAD_LOG(Display,TEXT("ROAD guide family=%d art=%d desired_m=%.2f miss_cm=%.2f"),Family,Art,V::Dist2D(StartSpot,Expected)*.01,Miss);
   Check(Miss<35.,TEXT("landing vs marker"));
  }
 }else{
  const int Begin=5+Span*Total,Age=Frame-Begin;
  if(!Age)Reset(2);
  Tap(EKeys::Eight,Begin+2,Begin+19);Tap(EKeys::Escape,Begin+15);
  Tap(EKeys::Eight,Begin+23,Begin+40);Tap(EKeys::RightMouseButton,Begin+36);
  if(Age==42){
   Check(Blink.Count==3&&Menu==Play&&Mana==100&&V::Dist2D(StartSpot,Units[0].Feet())<3,TEXT("cancel without cost"));
   BarKeys[7]=EKeys::One;KeyMods[7]=1;
  }
  // Free aim on the move with the aim key already down. Modifier comes
  // up before the physical key that actually releases the spell.
  Tap(EKeys::RightMouseButton,Begin+46,Begin+75);
  Tap(EKeys::LeftShift,Begin+47,Begin+61);
  Tap(EKeys::W,Begin+49,Begin+62);Tap(EKeys::One,Begin+50,Begin+68);
  if(Age==66)Check(Guiding()&&Blink.Count==3&&V::Dist2D(StartSpot,Units[0].Feet())>10,TEXT("moving chord"));
  if(Age==71)Check(Blink.Count==2&&Units[0].Skill==7,TEXT("chord release"));
  if(Age==78){
   ROAD_LOG(Display,TEXT("ROAD guide complete skills=%d failures=%d"),Total,Errors);
   FPlatformMisc::RequestExit(false);
  }
 }
 return;
}
