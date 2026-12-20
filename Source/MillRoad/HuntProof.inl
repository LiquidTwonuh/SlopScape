// -RoadProof -QuestProof -HuntProof. Sign at each master, then load a real
// pack through normal world streaming. No model or hunt IDs are substituted.
if(FParse::Param(FCommandLine::Get(),TEXT("HuntProof"))){
 constexpr int Models[]={26,26,27,9,26,9,27};
 constexpr int Begin=4,Span=12;
 static int Kills=0;
 if(Frame<Begin)return;
 if(Frame==Begin){
  TrialBuild(6,5);Sandbox.Freeze=Sandbox.Immortal=true;Kills=0;
 }
 const int Zone=(Frame-Begin)/Span,HuntFrame=(Frame-Begin)%Span;
 if(Zone>=int(UE_ARRAY_COUNT(Models))){
  Check(Kills==7&&!Book[QTurnIns],TEXT("seven live hunts without collection"));
  ROAD_LOG(Display,TEXT("ROAD hunts complete regions=%d"),Kills);
  FPlatformMisc::RequestExit(false);return;
 }
 const int Order=5*Zone;
 const int CampIndex=Sites.IndexOfByPredicate([&](const Site& S){return S.Tier==Zone&&S.Kind==9;});
 if(!Trial||CampIndex<0){
  Check(false,TEXT("trial hunting ground"));FPlatformMisc::RequestExit(false);return;
 }
 if(HuntFrame==0){
  SetPage(Journal);Button(3000+Zone);Button(3010);
 }else if(HuntFrame==5){
  Check(VisitMaster()&&JournalIndex()==Zone,TEXT("local Slayer master"));
  const int Rank=TaskLevel(Order);
  if(Rank>1){
   Sheet.Trades[15]=TradeGate(Rank)-1;Button(3020);
   Check(TaskId()==-1,TEXT("regional Slayer rank gate"));
  }
  Sheet.Trades[15]=TradeGate(Rank);Button(3020);
  Check(TaskId()==Order&&Book[QProgress]==0&&Book[QTrack]==36,TEXT("beast patrol at minimum rank"));
  if(!Zone)Check(TaskGoal(Order)==10&&TaskName(Order)==TEXT("Tusk boars"),TEXT("first hunt"));
  Travel(CampIndex);
 }else if(HuntFrame==10){
  const int Mob=Units.IndexOfByPredicate([&](const Unit& E){
   return E.SiteId==CampIndex&&!E.Dead()&&E.Wolf()&&E.Hunt<0&&E.ModelId==Models[Zone];
  });
  if(Mob<=0){Check(false,TEXT("missing local beast"));FPlatformMisc::RequestExit(false);return;}
  const int XP=Sheet.Trades[15];
  const int Other=Units.IndexOfByPredicate([](const Unit& E){return E.Group==2&&E.Wolf()&&E.Hunt<0;});
  Check(Other>0,TEXT("Copperhill control wolf"));
  if(Other>0)QuestKill(Other);
  Check(!Book[QProgress]&&Sheet.Trades[15]==XP,TEXT("wrong species or wrong region"));
  Hit(Mob,1000000,Front,0);
  const bool Credit=Units[Mob].Dead()&&Book[QProgress]==1&&Sheet.Trades[15]==XP+Slayer::Terms(*this,Order).XP;
  Check(Credit,TEXT("live local kill and Slayer XP"));
  if(Credit)++Kills;
  ROAD_LOG(Display,TEXT("ROAD hunt region=%d rank=%d camp=%s beast=%s model=%d xp=%d"),
   Zone,TaskLevel(Order),*Sites[CampIndex].Name,*Units[Mob].Name(),Units[Mob].ModelId,Sheet.Trades[15]-XP);
  SetPage(Journal);Button(3014);
  Check(TaskId()==-1&&!Book[QProgress]&&!Book[QTurnIns],TEXT("release unpaid patrol"));
 }
 return;
}
