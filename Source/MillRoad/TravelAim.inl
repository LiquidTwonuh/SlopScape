// A tap casts at the reticle. Holding the same hotkey previews that exact
// landing. The old tap roles and manual lock override remain opt-in.
namespace {
bool ClassicTravel(){
 static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicTravel"));
 return Legacy;
}
int TravelLock(const FRoadGame& G){
 if(G.Locked<=0||!G.Units.IsValidIndex(G.Locked))return INDEX_NONE;
 const auto& E=G.Units[G.Locked];
 return !E.Dead()&&E.HP>0&&IsValid(E.Body)&&!E.Body->IsHidden()?G.Locked:INDEX_NONE;
}
V TravelRay(const FRoadGame& G,int Family,int Art,float Reach){
 if(!ClassicTravel()){
  // Use the same remapped movement states as locomotion. Normalize a
  // diagonal before scaling, and let opposing keys cancel one another.
  if(IsBlink(Family,Art)){
   auto Down=[&](FKey Key)->int{return G.Held.Contains(Key)?1:0;};
   const int X=Down(EKeys::W)-Down(EKeys::S),Y=Down(EKeys::D)-Down(EKeys::A);
   if(X||Y)return G.Units[0].Feet()+(Dir(G.Yaw)*X+Dir(G.Yaw+90)*Y).GetSafeNormal()*Reach;
  }
  const int Focus=TravelLock(G);
  if(Focus>0){
   const auto& E=G.Units[Focus];
   return E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?63.:90.*E.Size());
  }
 }
 return G.AimPoint(4000);
}
float GuideReach(int Family,int Art){
 if(Art<0)return 0;
 if(Art>=10){
  if(Family==1)return Art==16?800.f:Art==18?1200.f:0.f;
  return Family==3&&Art==16?433.f:0.f;
 }
 const auto Move=Journey(Family,Art);
 return FMath::Sqrt(Move.Forward*Move.Forward+Move.Side*Move.Side);
}
}
bool FRoadGame::CanGuide(int Family,int Art)const{
 return GuideReach(Family,Art)>0;
}
FRoadGame::FTravelPoint FRoadGame::GuidePoint(){
 FTravelPoint Point;
 const int Family=TravelAim.Family,Art=TravelAim.Art;
 const float Reach=GuideReach(Family,Art);
 auto& P=Units[0];
 const auto Start=P.Feet();
 Point.Floor=Start;
 if(Reach<=0||AtSea||Flying||P.Dead()||Sheet.Style()!=Family||Sheet.Action(TravelAim.Slot)!=Art)return Point;
 const float Half=P.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 V Landing;
 if(IsShadowstep(Family,Art)){
  int Specific=ClassicTravel()?INDEX_NONE:TravelLock(*this);
  // Revalidate the actual enemy at the end of a buffered input. A death
  // or an array reorder must never silently substitute a new victim.
  if(TravelAim.Queued){
   if(!TravelAim.Mark.IsValid())return Point;
   Specific=Units.IndexOfByPredicate([&](const Unit& E){return E.Body==TravelAim.Mark.Get();});
   if(Specific<=0)return Point;
  }
  Point.Foe=ShadowTarget(*this,Reach,Specific);
  if(Point.Foe>0){
   Point.Floor=Units[Point.Foe].Feet();
   Point.Clear=ShadowLanding(*this,Point.Foe,Landing);
  }
 }else{
  const V Ray=TravelAim.Queued?TravelAim.Ray:TravelRay(*this,Family,Art,Reach);
  V Delta=Flat(Ray-Start).GetClampedToMaxSize(Reach);
  if(ClassicTravel()&&!TravelAim.Queued&&(Delta|Dir(Yaw))<0)return Point;
  const bool Pass=IsBlink(Family,Art);
  if(!Pass){
   if(auto* Touch=ClipDash(Start,Delta)){
    Point.Foe=Units.IndexOfByPredicate([Touch](const Unit& E){return E.Body==Touch;});
    // A foe already in reach is a valid attack. StepLanding's minimum
    // travel threshold protects teleports, not point-blank charges.
    if(Delta.SizeSquared2D()<80.*80.){Point.Clear=Point.Short=true;return Point;}
   }
  }
  Point.Floor=Start+Delta;
  Point.Clear=StepLanding(*this,Point.Floor,true,Landing,Pass);
  Point.Short=Point.Clear&&(Point.Foe>0||V::DistSquared2D(Point.Floor,Landing)>20.*20.);
 }
 if(Point.Clear)Point.Floor=Landing-Up*Half;
 return Point;
}

void FRoadGame::ReleaseGuide(){
 const int Slot=TravelAim.Slot;
 if(Menu!=Play||Flying||AtSea||Units[0].Dead()||Sheet.Style()!=TravelAim.Family||
    Sheet.Action(Slot)!=TravelAim.Art||!SkillReady(TravelAim.Family,TravelAim.Art)){
  TravelAim={};return;
 }
 if(Guiding()||!ClassicTravel()){
  const auto Point=GuidePoint();
  if(!Point.Clear){
   const bool Miss=IsShadowstep(TravelAim.Family,TravelAim.Art)&&Point.Foe<0;
   Notice(ArtName(TravelAim.Family,TravelAim.Art),Miss?TEXT("Aim at a visible enemy within 22 m."):TEXT("No clear landing."),1.f);
   TravelAim={};return;
  }
  TravelAim.Raw=FKey();
  TravelAim.Queued=true;
  TravelAim.Ray=TravelRay(*this,TravelAim.Family,TravelAim.Art,GuideReach(TravelAim.Family,TravelAim.Art));
  if(Point.Foe>0&&IsShadowstep(TravelAim.Family,TravelAim.Art))TravelAim.Mark=Units[Point.Foe].Body;
 }else{
  // Preserve tap-to-prime on the two bow techniques.
  const bool AimShot=Sheet.Aimed(TravelAim.Art);
  TravelAim={};
  if(AimShot){Prime=Slot;return;}
 }
 Next=Slot;Buffer=.24f;
}
