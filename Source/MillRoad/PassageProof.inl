// -RoadProof -QuestProof -DragonProof -PassageProof -benchmark -fps=60 -nosound
// Place a trial hero at each approach. All offers, charters, summons, drops,
// inventory actions and hand-ins then go through their ordinary controls.
if(FParse::Param(FCommandLine::Get(),TEXT("PassageProof"))){
 if(Sequence>=2){
  Check(Sheet.MonkStaff()&&CheckMonkSave(),TEXT("staff and quest flags persist"));
  const int Completed=Hero::AshClosed|Hero::ReefClosed|Hero::AshGiven|Hero::StaffGiven;
  Check((Sheet.Marks&Completed)==Completed,TEXT("both secret hunts complete"));
  Check(Sheet.Items.ContainsByPredicate([](const Gear& G){return G.Relic==LegendId::Assbringer;}),TEXT("sword retained on staff swap"));
  Check(Log.Shots>=16,TEXT("passage captures"));
  LeaveTrial();
  Check(!Trial&&!(Sheet.Marks&Completed),TEXT("restore original character"));
  ROAD_LOG(Display,TEXT("ROAD passage complete failures=%d captures=%d"),Log.Errors,Log.Shots);
  FPlatformMisc::RequestExit(false);return;
 }
 const bool Ash=Sequence==0;
 const int Zone=Ash?5:6,Kind=Ash?3:2;
 const int Island=HuntIsland(Ash);
 const int Anchor=Sites.IndexOfByPredicate([&](const Site& S){return S.Tier==Zone&&S.Kind==(Ash?5:0);});
 auto& Person=Ash?AshMaster:ReefMaster;
 const V Approach=Ash?AshApproach():LastMasterApproach();
 const int Accepted=Ash?Hero::AshAccepted:Hero::ReefChart,Won=Ash?Hero::AshWon:Hero::ReefWon;
 const int Given=Ash?Hero::AshGiven:Hero::StaffGiven,Closed=Ash?Hero::AshClosed:Hero::ReefClosed;
 const auto Prize=Ash?LegendId::Assbringer:LegendId::SloppyToppy;
 const auto PrizeIndex=[&](){return Sheet.Items.IndexOfByPredicate([&](const Gear& G){return G.Relic==Prize;});};
 const auto SpeakHere=[&](int Choice){
  LastMasterTick(0);Use();
  return Check(Menu==LastMasterPage&&ReefTalk.Ash==Ash&&LastMasterChoice()==Choice,TEXT("correct resident and hunt dialogue"));
 };
 if(!Check(Sites.IsValidIndex(Island)&&Sites.IsValidIndex(Anchor)&&Person.Body,TEXT("passage landmarks and NPC"))){
  FPlatformMisc::RequestExit(false);return;
 }
 static V Embarked;
 static int FirstFiller=0,FillerCount=0,OldSailing=0;
 if(T==0){
  Log.Camera=false;HUD(true);Held.Reset();Stop=0;
  Sheet.Level=99;Sheet.Skiff=0;OldSailing=Sheet.Trades[17];
  Travel(Island);
  Check(!DragonUse()&&!(Sheet.Marks&(Accepted|Won|Given|Closed)),TEXT("island gate before acceptance"));
  Check(!Sheet.MonkKnown(),TEXT("no battle staff before recovery"));
  Travel(Anchor);
  Arrive(Approach);
  Check(V::Dist2D(Approach,Sites[Anchor].At)<(Ash?3200.:1500.),TEXT("giver near expected landmark"));
  LastMasterTick(0);
  if(!Ash){
   Check(!NearLastMaster()&&Person.Body->IsHidden()&&!LastMasterUse(),TEXT("Hester hidden before Sovereign"));
   Sheet.Marks|=4<<6;
   Check((Sheet.Marks&Hero::Wardens)!=Hero::Wardens,TEXT("Sovereign alone opens Hester"));
   LastMasterTick(0);
  }
  Check(!Person.Body->IsHidden()&&(Ash?NearAshMaster():NearLastMaster()),TEXT("visible and in reach"));
  Units[0].Yaw=Yaw=(Person.Home-Approach).Rotation().Yaw;Pitch=-10;Snap=true;ToastTime=0;
 }
 if(T==9)Shot(Ash?TEXT("RingingHollow"):TEXT("CinderWaystone"));
 if(T==13){
  Hint.Empty();LastMasterHint();
  Check(Hint.Contains(Ash?TEXT("Garran"):TEXT("Hester")),TEXT("name at approach"));
  if(!SpeakHere(9860)){FPlatformMisc::RequestExit(false);return;}
 }
 if(T==18)Shot(Ash?TEXT("Garran"):TEXT("Hester"));
 if(T==22){
  Button(9864);Button(9860);
  Check(ReefTalk.Asking&&Menu==LastMasterPage&&!(Sheet.Marks&Accepted),TEXT("asking a question cannot take a hunt"));
  Button(9865);Button(9860);
  Check(Menu==Play&&(Sheet.Marks&Accepted)&&!Passage&&TrackReef()&&AshTracked()==Ash,TEXT("in-person acceptance and tracker"));
  Check(!DragonUse(),TEXT("cannot summon at the giver"));
 }
 if(T==26)SpeakHere(9861);
 if(T==31)Shot(Ash?TEXT("MirrorOffer"):TEXT("FurnaceOffer"));
 if(T==34){
  Button(9861);
  Embarked=Units[0].Feet();
  Check(Passage==Island+1&&AtSea&&Boat&&Boat->IsVisible(),TEXT("chartered ship without owned skiff"));
 }
 if(T==161){
  Check(Passage==Island+1&&AtSea&&Boat&&Boat->IsVisible()&&V::Dist2D(Embarked,Units[0].Feet())>1900,TEXT("under way to assigned island"));
  Shot(Ash?TEXT("AshBoat"):TEXT("ReefBoat"));
 }
 if(T==351){
  Check(!Passage&&!AtSea&&Region==Zone&&V::Dist(Units[0].Feet(),Sites[Island].At)<=800,TEXT("arrive by sea in summoning range"));
  Check(Sheet.Skiff==0&&Sheet.Trades[17]==OldSailing&&(!Boat||!Boat->IsVisible()),TEXT("charter leaves hull and sailing XP unchanged"));
  Use();
 }
 if(T==357||T==370||T==384){
  const int Index=Units.IndexOfByPredicate([&](const Unit& U){return U.DragonKind==Kind&&U.SiteId==Island&&!U.Dead();});
  if(!Check(Index>0,TEXT("island interaction summons expected dragon"))){FPlatformMisc::RequestExit(false);return;}
  const auto& Beast=Units[Index];
  const V At=Beast.Feet();
  if(T==357){
   Check(Beast.Level==(Ash?89:99)&&Beast.Name().Contains(Ash?TEXT("Silex"):TEXT("Vesperax")),TEXT("boss identity and level"));
   Check(Beast.DragonMesh&&Beast.DragonMesh->GetProcMeshSection(0)&&!Beast.DragonMouth.ContainsNaN(),TEXT("live dragon mesh"));
   HUD(false);Units[0].Body->SetActorHiddenInGame(true);
   Pan(At+Up*255,Beast.Yaw+27,1350,162,65);
  }else if(T==370)Pan(At+Dir(Beast.Yaw)*194+Up*370,Beast.Yaw-36,514,36,56);
  else{
   Log.Camera=false;HUD(true);Units[0].Body->SetActorHiddenInGame(false);
   FirstFiller=Sheet.Items.Num();FillerCount=Hero::PackSize-Sheet.PackUsed();
   if(!Check(FillerCount>0&&PrizeIndex()<0,TEXT("room for pack fixture"))){FPlatformMisc::RequestExit(false);return;}
   Sheet.Items.AddDefaulted(FillerCount);
   Hit(Index,1000000,Front,0);
   Check((Sheet.Marks&Won)&&!(Sheet.Marks&Given)&&PrizeIndex()<0&&Sheet.PackUsed()==Hero::PackSize,TEXT("victory keeps full-pack prize pending"));
   Check(DragonUse()&&!(Sheet.Marks&Given)&&PrizeIndex()<0,TEXT("repeat claim refused until space is available"));
  }
 }
 if(T==365)Shot(Ash?TEXT("Adamantite"):TEXT("Obsidian"));
 if(T==377)Shot(Ash?TEXT("AdamantiteFace"):TEXT("ObsidianFace"));
 if(T==392)Shot(Ash?TEXT("SwordPending"):TEXT("StaffPending"));
 if(T==393){
  Button(860);
  Check(JournalHunt==int(Ash)&&!Sheet.MonkKnown(),TEXT("pin opens pending hunt without unlocking staff"));
  Button(9672+int(!Ash));
  Check(AshTracked()==Ash&&TrackReef(),TEXT("browsing leaves tracked hunt intact"));
  Button(9672+int(Ash));Check(JournalHunt==int(Ash),TEXT("read pending hunt"));
 }
 if(T==397)Shot(Ash?TEXT("AdamantJournal"):TEXT("LastHuntJournal"));
 if(T==399)SetPage(Play);
 if(T==400){
  // Leave exactly one slot, then strip the trial filler after collection.
  Sheet.Items.RemoveAt(FirstFiller,1);
  Check(DragonUse()&&(Sheet.Marks&Given)&&Sheet.PackUsed()==Hero::PackSize&&PrizeIndex()>=0,TEXT("recover pending weapon with one freed slot"));
  if(FillerCount>1)Sheet.Items.RemoveAt(FirstFiller,FillerCount-1);
  const int ItemIndex=PrizeIndex();
  if(!Check(ItemIndex>=0,TEXT("weapon in pack"))){FPlatformMisc::RequestExit(false);return;}
  const int PointsBefore=Sheet.Points,ItemsBefore=Sheet.Items.Num();
  DragonWin(Kind);
  Check(Sheet.Points==PointsBefore&&Sheet.Items.Num()==ItemsBefore,TEXT("one weapon and one award per hunt"));
  SetPage(Bag);PackPage=ItemIndex/50;Button(200+ItemIndex%50);Button(251);
  Check(PrizeIndex()==ItemIndex&&Sheet.Items[ItemIndex].Bound(),TEXT("bound reward cannot be sold"));
  if(!Ash)Check(Sheet.MonkKnown()&&!Sheet.MonkStaff()&&Sheet.MonkTraining==0,TEXT("battle staff visible before equip"));
 }
 if(T==407)Shot(Ash?TEXT("AssbringerBag"):TEXT("StaffBag"));
 if(T==411){
  Button(250);
  Check(Ash?Sheet.AshBlade():Sheet.MonkStaff(),TEXT("equip earned weapon"));
  if(Ash)Check(uint16(Sheet.Kit[5].Relic)==14&&Sheet.Kit[5].Title()==TEXT("Assbringer"),TEXT("saved sword ID and display name"));
  SetPage(Play);HUD(false);ToastTime=0;
  Pan(Units[0].Feet()+Up*99,Units[0].Yaw+37,382,33,60);
 }
 if(T==421){
  const auto* Mesh=Ash?Units[0].AshMesh:Units[0].MonkMesh;
  Check(Mesh&&Mesh->IsVisible()&&!Mesh->GetComponentTransform().ContainsNaN(),TEXT("earned weapon rendered"));
  Shot(Ash?TEXT("Assbringer"):TEXT("Staff"));
 }
 if(T==431){
  Log.Camera=false;HUD(true);
  Check(DragonUse()&&V::Dist2D(Units[0].Feet(),Approach)<100,TEXT("use return passage back to giver"));
  LastMasterTick(0);
 }
 if(T==440)SpeakHere(9862);
 if(T==446)Shot(Ash?TEXT("GarranReturn"):TEXT("HesterReturn"));
 if(T==450){
  Button(9862);
  Check(Menu==Play&&(Sheet.Marks&Closed)&&!TrackReef(),TEXT("close and unpin hunt"));
  SpeakHere(9863);Button(9863);
  Check(Menu==Play,TEXT("leave epilogue"));
  ROAD_LOG(Display,TEXT("ROAD passage area=%d island=%s reward=%s errors=%d"),Zone,*Sites[Island].Name,*Sheet.Kit[5].Title(),Log.Errors);
 }
 if(!Ash){
  if(T==455){
   const int SwordXP=Sheet.Training[0],MageXP=Sheet.Training[2];
   Check(Sheet.Rank()==1&&Sheet.EquippedFamily()==Hero::MonkFamily,TEXT("independent starter rank"));
   TrainWeapon(Hero::MonkFamily,Hero::PracticeAt(4)+11);
   Check(Sheet.Rank()==4&&SwordXP==Sheet.Training[0]&&MageXP==Sheet.Training[2],TEXT("only battle staff ranked"));
   Check(CheckMonkSave(),TEXT("partial battle staff XP persisted"));
   SetPage(Stats);
  }
  if(T==460)Shot(TEXT("Proficiencies"));
  if(T==462){Button(550);Check(Menu==Tree&&!MonkPage&&BrowseStyle==0,TEXT("view greatsword with staff"));}
  if(T==468)Shot(TEXT("StaffRow"));
  if(T==471){Button(9600);Check(MonkPage,TEXT("dedicated battle staff row"));}
  if(T==478)Shot(TEXT("BattleStaff"));
  if(T==480){
   SetPage(Stats);Button(550+Hero::MonkFamily);
   Check(Menu==Tree&&MonkPage,TEXT("open staff via stats"));
   TrainWeapon(Hero::MonkFamily,Hero::PracticeAt(99));
   TrainWeapon(Hero::MonkFamily,70);
   Check(Sheet.Rank()==99&&Sheet.MonkTraining==Hero::PracticeAt(99),TEXT("battle staff XP cap"));
   SetPage(Play);
  }
 }
 return;
}
