// Silent, isolated trial. Exercise the table and the actual kill route,
// including a full backpack, a named hunt and a stale item on the ground.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("SpoilsProof"))){
 if(Frame<5)return;
 using Kind=Harvest::Kind;
 using Group=Harvest::RewardClass;
 static int Errors=0;
 auto Check=[&](bool Valid,const TCHAR* Label){
  if(!Valid){++Errors;ROAD_LOG(Error,TEXT("ROAD spoils failed %d %s"),Frame,Label);}
 };
 if(Frame==5){
  FRandomStream Dice(27135);
  for(int RowIndex=0;RowIndex<int(Kind::Count);RowIndex++){
   const auto Source=Kind(RowIndex);
   const auto& SourceRow=Harvest::Rows[RowIndex];
   const bool Animal=Source>=Kind::Deer&&Source<=Kind::Crab;
   const auto Category=Animal?Group::Wild:Source>=Kind::Flintjaw?Group::Treasure:Group::Field;
   int Seen=0,Equipment=0;
   for(int J=0;J<10000;J++){
    auto B=Harvest::Roll(Source,Category,1,0,Dice);
    Check(B.Primary==SourceRow.Primary&&B.Quantity==SourceRow.Count&&B.Quantity>0&&SupplyTrade(B.Primary)>=0,TEXT("guaranteed usable material"));
    Check(B.Second==SourceRow.Second&&(B.Second<0||SupplyTrade(B.Second)>=0),TEXT("secondary supply"));
    Check(B.Extra<0||SupplyTrade(B.Extra)>=0,TEXT("usable bonus"));
    Seen|=B.Extra==SourceRow.ExtraA?1:B.Extra==SourceRow.ExtraB?2:B.Extra<0?4:8;
    Equipment+=B.Gear;
   }
   Check(Seen==7,TEXT("both extras and plain drops"));
   Check(Animal?Equipment==0:Category==Group::Treasure?Equipment==10000:FMath::Abs(Equipment-2500)<210,TEXT("gear rate by source"));
   ROAD_LOG(Display,TEXT("ROAD spoils table %s gear=%d/10000"),SourceRow.Name,Equipment);
  }
  int Elites=0;
  for(int J=0;J<10000;J++){
   const auto B=Harvest::Roll(Kind::Guard,Group::Elite,99,6,Dice);
   Elites+=B.Gear;
   Check(B.Quantity==4&&B.SecondCount==1,TEXT("Slayer bonus on primary only"));
  }
  Check(FMath::Abs(Elites-5000)<220,TEXT("elite odds"));
  ROAD_LOG(Display,TEXT("ROAD spoils elite gear=%d/10000"),Elites);
  Unit Example;
  Example.Type=2;Example.ModelId=7;
  Check(Harvest::Identify(Example)==Kind::Skeleton,TEXT("skeleton"));
  Example.Role=1;Check(Harvest::Identify(Example)==Kind::Guard,TEXT("guard"));
  Example.Role=2;Check(Harvest::Identify(Example)==Kind::Hexer,TEXT("hexer"));
  Example.ModelId=30;Check(Harvest::Identify(Example)==Kind::Wraith,TEXT("wraith"));
  Example.Type=1;
  const int Models[]={9,26,27,64,65,66,67,8,33,34,28,29,35,31};
  for(int J=0;J<int(UE_ARRAY_COUNT(Models));J++){
   if(J==7)Example.Type=3;
   Example.ModelId=Models[J];
   Check(int(Harvest::Identify(Example))==int(Kind::Wolf)+J,TEXT("creature by rig"));
  }
  LoadKeys(true);TrialBuild(0,4);Move(0,-5.8f,0);Sandbox.Freeze=true;
  Video.LootNames=2;ToastTime=0;FieldRolls.Initialize(4117);
  const auto Here=Units[0].Feet();
  Sheet.Items.SetNum(Hero::PackSize);
  auto& Enemy=Units[5];
  Check(Harvest::Identify(Enemy)==Kind::Skeleton,TEXT("field rig"));
  const int PrevGroup=Enemy.Group,PrevSite=Enemy.SiteId,PrevHunt=Enemy.Hunt;
  Enemy.Group=9001;Enemy.SiteId=-1;Enemy.Hunt=-1;
  Enemy.Body->SetActorLocation(Here+Front*195+Up*95,false,nullptr,ETeleportType::TeleportPhysics);
  Sheet.Trades[15]=0;
  const int Before=Sheet.Bones,Silver=Sheet.Coins;
  auto GroundBones=[&](){int Total=0;for(const auto& L:Loot)if(L.Supply==Harvest::Bones)Total+=L.Quantity;return Total;};
  auto GearCount=[&](){int Total=0;for(const auto& L:Loot)Total+=!L.Material();return Total;};
  for(int J=0;J<10;J++){
   Enemy.Start(Idle,1);Enemy.HP=Enemy.Max;
   Hit(5,500000,Front,0);
   Check(Enemy.Dead()&&Sheet.Bones==Before&&GroundBones()==J+1,TEXT("bone even with full bag"));
   Hit(5,500000,Front,0);
   Check(Sheet.Bones==Before&&GroundBones()==J+1,TEXT("no repeated death award"));
  }
  ROAD_LOG(Display,TEXT("ROAD spoils field bones=%d gear=%d silver=%d"),GroundBones(),GearCount(),Sheet.Coins-Silver);
  Check(Sheet.Coins-Silver>=10*(Enemy.Level+1)&&GearCount()<10,TEXT("silver without gear"));
  if(!Loot.Num()||Loot.Last().Material())Reward(4,Here+Front*195,true);
  const int FloorCount=Loot.Num(),FloorGear=GearCount();
  // Mark the existing drop with an unmistakable power to detect overwrites.
  Loot.Last().Item.Power=901;
  Use();Check(Sheet.Items.Num()==Hero::PackSize&&Loot.Num()==FloorCount,TEXT("no deletion on full pack"));
  Enemy.Start(Idle,1);Enemy.HP=Enemy.Max;Enemy.Hunt=1;Enemy.Group=17;
  Hit(5,500000,Front,0);
  const Gear HuntReward=Loot.Last().Item;
  Check(GearCount()==FloorGear+1&&!Loot.Last().Material()&&HuntReward.Quality>=2&&
        HuntReward.Power<901&&Loot[FloorCount-1].Item.Power==901,TEXT("hunt adds its own gear"));
  Sheet.Items.Pop();FocusDrop=-1;Use();
  Check(Sheet.Items.Num()==Hero::PackSize&&GearCount()==FloorGear&&Sheet.Items.Last().Power==HuntReward.Power&&Sheet.Items.Last().Title()==HuntReward.Title(),TEXT("pick up correct item"));
  Sheet.Items.Reset();
  for(int Sea=0;Sea<=1;Sea++){
   int Relics=Sheet.Cargo[7];SeaLoot(Sea!=0,5,Here);
   Check(Sheet.Cargo[7]==Relics+7,TEXT("sea tier relics"));
  }
  Enemy.Group=PrevGroup;Enemy.Hunt=PrevHunt;Enemy.SiteId=PrevSite;
  LeaveTrial();Check(SupplyRows.IsEmpty(),TEXT("no trial leakage"));
  TrialBuild(0,4);Video.LootNames=1;Sandbox.Freeze=true;
  ShowSupply(13,1,Units[0].Feet()+Front*3110);Check(SupplyRows.IsEmpty(),TEXT("nearby messages"));
  Video.LootNames=0;
  const int BonesBefore=Sheet.Bones;GuildLoot(Units[5]);
  Check(SupplyRows.IsEmpty()&&Sheet.Bones==BonesBefore&&GroundBones()>0,TEXT("hidden UI keeps physical loot"));
  Video.LootNames=2;
  ShowSupply(13,2,Here);ShowSupply(13,1,Here);ShowSupply(14,6,Here);AgeSupplies(.1f);
  Check(SupplyRows.Num()==2&&SupplyRows[0].Amount==3&&SupplyRows[0].Lane==0&&SupplyRows[1].Lane==4,TEXT("merge and silver lane"));
  AgeSupplies(2.36f);Check(SupplyRows.IsEmpty(),TEXT("expiry"));
 }
 if(Frame==8){
  TrialBuild(0,4);Sandbox.Freeze=true;Video.LootNames=2;
  Move(0,-5.8f,0);Pitch=-11;Zoom=525;ToastTime=0;
  FieldRolls.Initialize(412);
 }
 if(Frame==18){
  Hit(5,500000,Front,0);Hit(1,500000,Front,0);ToastTime=0;
  Video.DamageText=0;
 }
 if(Frame==62){
  // Two overlapping drops from a cache on the road.
  const V Pile=Ground(Units[0].Feet()+Front*465+Right*170);
  Reward(7,Pile,true);Reward(7,Pile+Right*50,true);
 }
 if(Frame==54||Frame==78||Frame==97||Frame==116||Frame==144)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Spoils-%03d.png"),Frame)),false,false);
 if(Frame==85){SetPage(Guild);Button(4015);QuarryPage=0;}
 if(Frame==109)Button(4054);
 if(Frame==132){Button(4035);Sheet.Faith=30;}
 if(Frame==149){
  ROAD_LOG(Display,TEXT("ROAD spoils complete sources=%d failures=%d"),int(Kind::Count),Errors);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
