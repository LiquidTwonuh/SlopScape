// -RoadProof -HUDProof -HUDShots -benchmark -fps=60 -nosound
if(FParse::Param(FCommandLine::Get(),TEXT("HUDProof"))){
 static int Failures=0;
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){Failures++;ROAD_LOG(Error,TEXT("ROAD hud failed %s"),What);}
 };
 if(Frame==6){TrialBuild(6,5);Move(0,1,135);ToastTime=0;Sandbox.Freeze=true;}
 if(Frame==21){SetPage(Options);Button(53);}
 Tap(EKeys::Tab,23);
 if(Frame==27){
  Check(Tab==HudTab&&Row==20,TEXT("HUD tab"));
  for(int J=0;J<int(UE_ARRAY_COUNT(HudSettings));J++)Button(940+J*3);
  Check(!Edit.XPDrops&&Video.XPDrops,TEXT("draft"));
  Button(7);SetPage(Options);Button(54);
  Check(Edit.XPDrops==1&&Edit.Objectives==1,TEXT("discard"));
  Button(940);Button(945);
 }
 if(Frame==42){
  Button(900);SetPage(Play);
  Check(!Video.XPDrops&&Video.Objectives==2,TEXT("apply"));
 }
 if(Frame==55){
  SetPage(Options);Button(54);
  Edit.Volume=38;Button(903);
  Check(Edit.Volume==38&&Edit.XPDrops&&Edit.Objectives==1,TEXT("reset HUD only"));
 }
 Tap(EKeys::Up,58);Tap(EKeys::Left,61);
 if(Frame==65){
  Check(Row==25&&!Edit.LootNames,TEXT("keyboard"));
  SetPage(Play);BarKeys[4]=EKeys::One;KeyMods[4]=3;
 }
 Tap(EKeys::LeftControl,67,86);Tap(EKeys::LeftShift,68,89);Tap(EKeys::One,69,91);
 if(Frame==84)Check(Guiding()&&TravelAim.Slot==4,TEXT("aim with Ctrl Shift 1"));
 if(Frame==94){
  Check(Units[0].Skill==4&&Cool[4]>0,TEXT("release physical key last"));
  ROAD_LOG(Display,TEXT("ROAD hud complete failures=%d"),Failures);
  FPlatformMisc::RequestExit(false);
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("HUDShots"))&&(Frame==18||Frame==31||Frame==49||Frame==56||Frame==84))
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Hud-%03d.png"),Frame)),false,false);
 return;
}
