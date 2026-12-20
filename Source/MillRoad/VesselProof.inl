// -RoadProof -VesselProof -benchmark -fps=60 -nosound
// -RoadProof -VesselReel  -benchmark -fps=30 -nosound
// Present the same loadout at each fill, with no changes to live characters.
if(FParse::Param(FCommandLine::Get(),TEXT("VesselProof"))||
   FParse::Param(FCommandLine::Get(),TEXT("VesselReel"))){
 if(Frame<5)return;
 static const bool Film=FParse::Param(FCommandLine::Get(),TEXT("VesselReel"));
 static int Errors=0,ShotsTaken=0;
 static float DisplayMana=100.f;
 static FDelegateHandle MeterTick;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD vessel failed frame %d %s"),Frame,Why);}
 };
 if(Frame==5){
  TrialBuild(6,0);LoadKeys(true);
  Sandbox.Freeze=true;Sandbox.Endless=Sandbox.Immortal=false;
  Video.ExploreHints=Video.Objectives=Video.TradePanel=Video.LootNames=Video.DamageText=Video.XPDrops=0;
  Move(0,-5.8f,0);Pitch=-11;Zoom=472;Video.FOV=80;
  if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicIcons"))){
   Check(Host->SkillBooks.Num()==8,TEXT("eight skill atlases"));
   for(const auto& Page:Host->SkillBooks)Check(Page.Get()!=nullptr,TEXT("loaded skill atlas"));
  }
  // GameTick normally regenerates mana after the test. Pin the intended
  // sample until the refill so zero is genuinely empty in the rendered HUD.
  MeterTick=FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current==W&&DisplayMana>=0.f)Mana=DisplayMana;
  });
 }
 ToastTime=0;Locked=-1;XPRows.Reset();SupplyRows.Reset();
 const int T=Frame-24;
 if(T<0)return;
 constexpr int Duration=180;
 constexpr int StillFrames[]={12,42,74,92,118,132,145};
 if(T==Duration){
  FWorldDelegates::OnWorldPostActorTick.Remove(MeterTick);
  Check(ShotsTaken==(Film?Duration:int(UE_ARRAY_COUNT(StillFrames))),TEXT("requested capture count"));
  Check(Mana==100.f&&Units[0].HP==Units[0].Max,TEXT("full after flasks"));
  ROAD_LOG(Display,TEXT("ROAD vessel complete failures=%d captures=%d"),Errors,ShotsTaken);
  FPlatformMisc::RequestExit(false);return;
 }
 if(T>Duration)return;
 auto& P=Units[0];
 auto Ramp=[&](int First,int Last){
  const float A=Sat(float(T-First)/float(Last-First));
  return A*A*(3.f-2.f*A);
 };
 if(T<140){
  const float First=Ramp(15,39),Second=Ramp(48,73),Third=Ramp(96,114);
  P.HP=FMath::RoundToFloat(P.Max*(1.f-.25f*First-.33f*Second-.24f*Third));
  DisplayMana=FMath::RoundToFloat(100.f-25.f*First-17.f*Second-45.f*Third-13.f*Ramp(120,130));
  P.Ward=T>=84&&T<96?1.f:0.f;
  P.Barrier=P.Ward>0?.625f*P.Max:0.f;
 }else{
  DisplayMana=-1.f;
  auto DrinkFlask=[&](FKey Key,int Index){
   Input(Key,IE_Pressed,1);Input(Key,IE_Released,0);
   Check(FlaskAt[Index]==Time,TEXT("flask pulse"));
  };
  if(T==140){
   Check(Mana==0.f,TEXT("empty before mana flask"));
   DrinkFlask(EKeys::X,0);DrinkFlask(EKeys::Y,1);
  }
  if(T==163)DrinkFlask(EKeys::X,0);
 }
 bool SelectedFrame=Film;
 for(int Sample:StillFrames)if(T==Sample)SelectedFrame=true;
 if(SelectedFrame){
  Check(Trial&&Menu==Play&&Sheet.Style()==0&&!AtSea&&!Flying&&!P.Dead(),TEXT("greatsword trial on foot"));
  Check(PC->GetHUD()&&PC->GetHUD()->bShowHUD,TEXT("visible HUD"));
  const FString Name=Film?FString::Printf(TEXT("VesselReel/F%04d.png"),T):FString::Printf(TEXT("Vessel-%03d.png"),T);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
  ++ShotsTaken;
 }
 return;
}
