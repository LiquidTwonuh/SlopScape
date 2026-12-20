// Exercise every non-traversal magic action at ordinary and stacked haste.
// Check the actual hero pose on the same tick as the spell event.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("ArcanaProof"))){
 if(Frame<5)return;
 struct FSpellRun {
  int Family=2,Art=-1,Pass=0,Start=5,Failures=0,Tested=0;
  bool Released=false;
  float Peak=0,Travel=0;
  V Last,First;
 };
 static FSpellRun Run;
 if(Frame==5){Run=FSpellRun{};LoadKeys(true);}
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){
   ++Run.Failures;
   ROAD_LOG(Error,TEXT("ROAD arcana failed %s family=%d art=%d pass=%d frame=%d"),What,Run.Family,Run.Art,Run.Pass,Frame);
  }
 };
 const int T=Frame-Run.Start;
 if(T==0){
  TrialBuild(6,Run.Family);Sandbox.Freeze=Sandbox.Immortal=true;
  Move(0,1,135);ToastTime=0;BoltLock=0;Frenzy=Run.Pass?3.f:0.f;
  for(auto& Item:Sheet.Kit){Item.Sigil=0;Item.Affix=Run.Pass?3:0;Item.Quality=Run.Pass?4:0;}
  Sheet.Training[Run.Family]=Run.Pass?Hero::PracticeAt(99):0;
  if(Run.Art>=0)Sheet.Order[Run.Family][0]=Run.Art;
  Run.Released=false;Run.Peak=Run.Travel=0;
 }
 auto& P=Units[0];
 if(T==4){
  Run.First=Run.Last=P.Weapon->GetComponentLocation();
  Attack(Run.Art<0?-1:0);
  Check(P.Mode==Channel&&BranchArt==Run.Art&&P.Impact>=.15f&&P.Impact<=.39f,TEXT("cast clock"));
 }
 if(T>4&&P.Mode==Channel){
  const auto Weapon=P.Weapon->GetComponentTransform();
  const auto Wrist=P.Mesh[6]->GetComponentTransform();
  const V Hand=Weapon.GetLocation();
  Run.Peak=FMath::Max(Run.Peak,float(V::Dist(Hand,Run.Last)));
  Run.Travel=FMath::Max(Run.Travel,float(V::Dist(Hand,Run.First)));
  Run.Last=Hand;
  Check(Weapon.IsValid()&&Wrist.IsValid()&&V::Dist(Hand,Wrist.TransformPosition(V(12.1,40.9,82.7)))<.25,TEXT("grip"));
  if(!Run.Released&&P.Hit){
   Run.Released=true;
   for(const auto& Missile:Shots)if(Missile.HasTip&&Missile.Age==0){
    Check(Missile.VisualAt(0).Equals(Weapon.TransformPosition(Up*88),.05)&&
          Missile.VisualAt(1).Equals(Missile.End,.05),TEXT("weapon to target"));
   }
   Check(Beats==1&&P.Clock>=P.Impact&&P.Clock<=P.Impact+.025f,TEXT("release sync"));
  }
 }
 if(T>4&&(P.Mode==Idle||T>61)){
  Check(Run.Released&&P.Mode==Idle&&Run.Travel>5.f&&Run.Peak<72.f,TEXT("complete and continuous"));
  ROAD_LOG(Display,TEXT("ROAD arcana style=%d art=%d haste=%d travel=%.1f maxStep=%.1f"),Run.Family,Run.Art,Run.Pass,Run.Travel,Run.Peak);
  Run.Start=Frame+1;++Run.Tested;
  do{++Run.Art;}while(Run.Art<20&&CanGuide(Run.Family,Run.Art));
  if(Run.Art>=20){
   Run.Art=-1;
   if(Run.Family==2)Run.Family=6;
   else{Run.Family=2;++Run.Pass;}
  }
  if(Run.Pass==2){
   Check(Run.Tested==76,TEXT("coverage"));
   ROAD_LOG(Display,TEXT("ROAD arcana complete casts=%d failures=%d"),Run.Tested,Run.Failures);
   FPlatformMisc::RequestExit(false);
  }
 }
 return;
}
