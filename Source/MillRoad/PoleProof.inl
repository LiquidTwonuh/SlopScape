// Exercise free reticle steering, the launch point, cancellation and timeout
// with the real camera and action bar. MonkProof separately covers hard lock.
if(FParse::Param(FCommandLine::Get(),TEXT("PoleProof"))){
 if(Frame<5)return;
 static int Errors=0;
 static V LaunchSpot,Marked;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD pole failed frame=%d %s"),Frame,Why);}
 };
 auto& VaultHero=Units[0];
 auto Setup=[&](){
  Sync();Move(0,-5.8f,0);Mana=100;ToastTime=0;Pitch=-13;Zoom=502;
  LaunchSpot=VaultHero.Feet();TestHits=0;
 };
 if(Frame==5){
  LoadKeys(true);TrialBuild(0,0);Sandbox.Freeze=Sandbox.Immortal=true;
  Sheet.Kit[5].Quality=3;Sheet.Kit[5].Relic=LegendId::SloppyToppy;Sheet.Marks|=Hero::StaffGiven;
  Setup();
 }
 if(Frame==11||Frame==139||Frame==225)Tap(BarKeys[0],Frame);
 if(Frame==13||Frame==141||Frame==227)Input(BarKeys[0],IE_Released,0);
 if(Frame==40){Check(VaultAiming(),TEXT("hold apex"));Yaw=-12;Pitch=-17;}
 auto Shot=[&](const TCHAR* Label){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pole-%s.png"),Label)),false,false);
 };
 if(Frame==60)Shot(TEXT("Aim"));
 if(Frame==72){
  const auto Point=VaultPoint();Marked=Point.Floor;
  Check(Point.Clear&&V::Dist2D(LaunchSpot,Marked)>190&&V::Dist2D(VaultHero.Feet(),LaunchSpot)<4,TEXT("free aim preview"));
 }
 Tap(BarKeys[0],73);
 if(Frame==86)Shot(TEXT("Flight"));
 if(Frame==108){
  ROAD_LOG(Display,TEXT("ROAD pole moved=%.1f landing error=%.1f"),V::Dist2D(VaultHero.Feet(),LaunchSpot),V::Dist2D(VaultHero.Feet(),Marked));
  Check(!VaultAiming()&&VaultHero.Hit&&V::Dist2D(VaultHero.Feet(),Marked)<20,TEXT("land at marker"));
 }
 if(Frame==132||Frame==218)Setup();
 Tap(EKeys::Escape,177);
 if(Frame==203||Frame==466){
  Check(Menu==Play&&VaultHero.Mode==Idle&&!VaultAiming()&&TestHits==0&&V::Dist2D(VaultHero.Feet(),LaunchSpot)<4,TEXT("safe drop"));
  if(Frame==466){
   ROAD_LOG(Display,TEXT("ROAD pole complete failures=%d"),Errors);
   FPlatformMisc::RequestExit(false);
  }
 }
 return;
}
