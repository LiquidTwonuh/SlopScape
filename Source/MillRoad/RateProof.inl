// -RoadProof -RateProof -benchmark -fps=60. Drive the primary action at
// fifteen taps per second, measuring accepted starts in the live game.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("RateProof"))){
 if(Frame<5)return;
 constexpr int Span=158;
 constexpr int FamiliesToCheck[]={2,2,6,6,4,4,4,2,4,2,4,4,4};
 const int Pass=(Frame-5)/Span,T=(Frame-5)%Span,Begin=Frame-T;
 if(Pass>=UE_ARRAY_COUNT(FamiliesToCheck))return;
 const int Family=FamiliesToCheck[Pass];
 const bool Fast=Pass<6&&Pass%2;
 static int Failures=0,Starts;
 static float Previous,Shortest;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Failures;ROAD_LOG(Error,TEXT("ROAD rate failed pass=%d t=%d %s"),Pass,T,Why);}
 };
 if(!T){
  LoadKeys(true);Held.Reset();TrialBuild(0,Family);Move(0,-5.8f,0);Pitch=30;
  Sandbox.Freeze=Sandbox.Immortal=true;Sandbox.Instant=false;
  Frenzy=Fast?6:0;
  for(auto& Item:Sheet.Kit){Item.Sigil=0;Item.Affix=Fast?3:0;Item.Quality=Fast?4:0;}
  Sheet.Training[Family]=Fast?Hero::PracticeAt(99):0;
  Starts=0;Previous=Units[0].LastSwing;Shortest=100;
  Check(BoltLock==0&&!QueuedDraw,TEXT("clean trial"));
 }
 auto& P=Units[0];
 if(Pass<6||Pass==8){
  if(Pass==8){
   // Wheel actions have a press only. They must not stay in Draw.
   if(T%4==2)ActionInput(EKeys::MouseScrollUp,22);
   Check(P.Mode!=Draw,TEXT("wheel released"));
  }else{
   const int TapAt=Begin+(T/4)*4+2;
   Tap(EKeys::LeftMouseButton,TapAt,TapAt+1);
  }
  if(P.LastSwing>Previous){
   if(Starts)Shortest=FMath::Min(Shortest,P.LastSwing-Previous);
   ++Starts;Previous=P.LastSwing;
  }
  if(T==Span-1){
   if(Family==4){
    Check(Starts==0&&P.Mode==Idle&&Buffer<=0&&!QueuedDraw&&BoltLock<=0,TEXT("tap or wheel fired a bow"));
   }else{
    constexpr float Expected[]={1.014f,.75f,.815f,.60f};
    Check(Starts>=3&&Shortest>=Expected[Pass]-.018f&&Shortest<Expected[Pass]+.09f,TEXT("repeat interval"));
   }
   ROAD_LOG(Display,TEXT("ROAD rate pass=%d style=%d haste=%d starts=%d min=%.3f"),Pass,Family,int(Fast),Starts,Shortest);
  }
 }else if(Pass==6){
  // One draw, one release. A complete tap during recovery must
  // disappear. A held input can draw the next arrow, never auto-fire.
  Tap(EKeys::LeftMouseButton,Begin+2,Begin+62);
  Tap(EKeys::LeftMouseButton,Begin+66,Begin+69);
  Tap(EKeys::LeftMouseButton,Begin+71,Begin+135);
  if((T==16||T==54||T==68)&&FParse::Param(FCommandLine::Get(),TEXT("DrawShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("Bow-%03d.png"),T)),false,false);
  }
  if(T==61)Check(P.Mode==Draw&&P.Charge>=.999f&&P.LastSwing==Previous,TEXT("can hold past full draw"));
  if(T==62){
   Check(P.Mode==Channel&&P.LastSwing>Previous&&P.Charge==1,TEXT("release one full arrow"));
   Previous=P.LastSwing;
  }
  if(T==70){
   Check(Buffer<=0&&!QueuedDraw,TEXT("recovery tap cleared"));
   Check(Shots.ContainsByPredicate([](const Bolt& B){return !B.Enemy&&B.Kind==4&&B.Charge==1.f;}),TEXT("live full-draw arrow"));
  }
  if(T==133)Check(P.Mode==Draw&&P.Charge>=.999f&&P.LastSwing==Previous,TEXT("second draw during recovery"));
  if(T==135)Check(P.Mode==Channel&&P.Charge==1&&P.LastSwing>Previous,TEXT("second arrow after release"));
 }else if(Pass>=10){
  // Bare bow, Quickdraw, Quickdraw plus aura. Repeat through an
  // alternate binding and test interruption by losing focus.
  if(!T){
   Sheet.Nodes[4]=Pass==10?0:2;
   Aura=Pass==12?4:-1;
   if(Pass==11){BarKeys[22]=EKeys::J;KeyMods[22]=1;}
  }
  const FKey ButtonKey=BarKeys[22];
  const int DrawTicks=FMath::CeilToInt(60.f*DrawTime());
  if(Pass==11){
   Tap(EKeys::LeftShift,Begin+1,Begin+9);
   Tap(EKeys::LeftShift,Begin+56,Begin+89);
   Tap(EKeys::LeftShift,Begin+97,Begin+102);
  }
  Tap(ButtonKey,Begin+3,Begin+3+DrawTicks-1);
  if(T==54)Check(P.LastSwing==Previous&&P.Mode==Idle&&Buffer<=0&&!QueuedDraw,TEXT("released one tick too soon"));
  Tap(ButtonKey,Begin+57,Begin+90);
  if(T==69){Check(P.Mode==Draw,TEXT("rebound draw"));ClearInput();}
  if(T==92)Check(P.LastSwing==Previous&&P.Mode==Idle,TEXT("interrupted draw stays canceled"));
  Tap(ButtonKey,Begin+98,Begin+98+DrawTicks);
  if(T==98+DrawTicks){
   Check(P.Mode==Channel&&P.LastSwing>Previous&&P.Charge==1,TEXT("release at first full tick"));
   ROAD_LOG(Display,TEXT("ROAD bow full %.2f seconds steps=%d"),DrawTime(),DrawTicks);
  }
 }else if(Pass==7){
  if(T==4){Attack(0);Check(P.Skill==0&&BoltLock>1,TEXT("fireball"));}
  if(T==50){
   const float Before=Mana,Stamp=P.LastSwing;
   Attack(1);Attack(-1);
   Check(Mana==Before&&P.LastSwing==Stamp&&Cool[1]<=0,TEXT("no bypass or mana loss"));
  }
  if(T==70){Attack(2);Check(P.Skill==2&&BoltLock>1,TEXT("lightning"));}
  if(T==118){Attack(3);Check(P.Skill==3&&BoltLock>0,TEXT("specials independent"));}
 }
 if(Pass==9){
  if(T==3)Attack(-1);
  if(T==21){const float Prior=BoltLock;Sync();Check(Prior>0&&BoltLock==Prior,TEXT("equip preserves gate"));}
  if(T==53||T==58){
   Prime=Next=1;Buffer=.25f;
   auto Cancel=T==53?EKeys::RightMouseButton:EKeys::Escape;
   Input(Cancel,IE_Pressed,1);Input(Cancel,IE_Released,0);
   Check(Prime<0&&Next<0&&Buffer<=0&&Menu==Play,TEXT("clear pending bolt"));
  }
  if(T==69)Check(Cool[1]<=0&&BoltLock<=0&&Mana>=99.f,TEXT("cancel stays canceled"));
 }
 if(Pass+1==UE_ARRAY_COUNT(FamiliesToCheck)&&T==Span-1){
  ROAD_LOG(Display,TEXT("ROAD rate complete cases=%d failures=%d"),Pass+1,Failures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
