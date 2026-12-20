// Runs in an isolated trial character when -GuildProof is passed to Road's silent harness.
void FRoadGame::GuildProof(){
 auto Check=[](bool OK,const TCHAR* What){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD guild failed %s"),What);
 };
 auto Do=[&](GuildOp Op){
  for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));I++)if(WorkOrders[I].Op==Op){
   Button(4000+WorkOrders[I].Job);
   Button(4100+I);return;
  }
  Check(false,TEXT("missing order"));
 };
 auto PointAt=[&](int Code){
  // Supply links come after their discipline tiles, with the same IDs.
  for(int J=Buttons.Num()-1;J>=0;--J)if(Buttons[J].Code==Code){
   Cursor=Buttons[J].Bounds.GetCenter();return;
  }
  Check(false,TEXT("missing trade button"));Cursor={-1,-1};
 };
 auto ClickTrade=[&](int Code){
  PointAt(Code);
  Input(EKeys::LeftMouseButton,IE_Pressed,1);
  Input(EKeys::LeftMouseButton,IE_Released,0);
  Cursor={-1,-1};
 };
 if(Frame==4){
  TrialBuild(6,5);Sandbox.Passive=true;ToastTime=0;
  GuildReset();Button(861);Button(4008);
  Check(Menu==Guild&&GuildJob==8,TEXT("navigation"));
  Button(4035);Check(GuildJob==16,TEXT("prayer tab"));
  Button(4034);Check(GuildJob==8,TEXT("return to trade"));
  for(int Job:Disciplines)Check(Tasks[Job].Name[0]&&FieldGuide[Job].Tip,TEXT("directory"));
  for(int Job:{2,7,10,11})Check(!TradeExists(Job),TEXT("retired"));
  for(int Id=0;Id<14;++Id)Check(TradeExists(SupplyTrade(Id))&&SupplyName(Id,1)[0],TEXT("supplies have uses"));
  Check(SupplyTrade(14)<0,TEXT("silver is currency"));
  Sheet.Bones=9;
  Button(4053);Check(Sheet.Bones==9,TEXT("burial only on Prayer tab"));
 }
 if(Frame==10)PointAt(4016);
 if(Frame==14){
  ClickTrade(4016);
  Check(GuildJob==16,TEXT("bones link opens Prayer"));
 }
 if(Frame==17){
  const int Faith=Sheet.Faith,Progress=Sheet.Trades[16];
  ClickTrade(4031);ClickTrade(4053);
  Check(Sheet.Bones==4&&Sheet.Faith==Faith+40&&Sheet.Trades[16]==Progress+60,TEXT("five bones"));
  Button(4053);
  Check(Sheet.Bones==4&&Sheet.Trades[16]==Progress+60,TEXT("no partial burial"));
  Button(4031);Button(4053);
  Check(Sheet.Bones==3&&Sheet.Faith==100&&Sheet.Trades[16]==Progress+72,TEXT("train with full faith"));
  Sheet.Trades[16]=TradeGate(99)-2;Button(4053);Button(4053);
  Check(Sheet.Bones==2&&Sheet.Trades[16]==TradeGate(99),TEXT("honor cap and protect bones"));
  Sheet.Bones=9;Sheet.Faith=97;Button(4031);Button(4053);
  Check(Sheet.Bones==9&&Sheet.Faith==97,TEXT("prevent waste at mastery"));
  Button(4031);Button(4053);
  Check(Sheet.Bones==8&&Sheet.Faith==100,TEXT("restore faith at mastery"));
 }
 if(Frame==20){
  for(int Rank=2;Rank<=99;Rank++)
   Check(TradeLevel(TradeGate(Rank))==Rank&&TradeLevel(TradeGate(Rank)-1)==Rank-1,TEXT("exact XP gate"));
  Hero Old;
  Old.Trades[2]=35;Old.Trades[7]=23;Old.Trades[10]=20;Old.Trades[11]=80;
  TArray<uint8> Empty;FMemoryReader Reader(Empty);
  Check(Old.GuildArchive(Reader,4)&&Old.Trades[3]==35&&Old.Trades[6]==43&&Old.Trades[17]==80,TEXT("migration"));
  Check(Old.GuildArchive(Reader,4)&&Old.Trades[6]==43,TEXT("no duplicate migration"));
  Do(GuildOp::Steel);Check(!Sheet.Cargo[8]&&!Sheet.Trades[5],TEXT("free steel"));
  for(int& Item:Sheet.Cargo)Item=100;
  Do(GuildOp::Storm);Check(!GuildTonic&&Sheet.Cargo[3]==100,TEXT("rank gate"));
  for(int Job:Disciplines)Sheet.Trades[Job]=TradeGate(5);
  Do(GuildOp::Steel);Check(Sheet.Cargo[1]==98&&Sheet.Cargo[8]==101,TEXT("cost"));
  Do(GuildOp::Kiln);Button(4031);
  for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));I++)if(WorkOrders[I].Op==GuildOp::Kiln)Button(4100+I);
  Check(Sheet.Cargo[0]==88&&Sheet.Cargo[5]==118,TEXT("batch"));
  Sheet.Trades[12]=0;GuildSlot=5;
  const auto Before=Sheet.Kit[5];
  Sheet.Cargo[7]=1;Do(GuildOp::Etch);
  Check(Sheet.Cargo[7]==1&&Sheet.Cargo[8]==101&&!Sheet.Trades[12]&&Sheet.Kit[5].Affix==Before.Affix,TEXT("short on relics"));
  Sheet.Cargo[7]=100;Do(GuildOp::Etch);
  Check(Sheet.Cargo[7]==98&&Sheet.Cargo[8]==100&&Sheet.Trades[12]==105&&
        Sheet.Kit[5].Affix==Before.Affix%4+1&&Sheet.Kit[5].Power==Before.Power,TEXT("rank one reforge"));
 }
 if(Frame==23){
  Button(4015);
 }
 if(Frame==24){
  constexpr int Pages=(int(UE_ARRAY_COUNT(Harvest::Rows))+QuarryRows-1)/QuarryRows;
  ClickTrade(4055);Check(QuarryPage==Pages-1,TEXT("quarry wraps back"));
  ClickTrade(4054);Check(!QuarryPage,TEXT("quarry wraps forward"));
  ClickTrade(4054);Check(QuarryPage==1,TEXT("next quarry page"));
  ClickTrade(4055);
 }
 if(Frame==36){
  Sheet.Faith=50;Do(GuildOp::Valor);Check(GuildForce()>1.1f,TEXT("valor"));
  Do(GuildOp::Refuge);Check(GuildWard()<1.f&&GuildForce()==1.f,TEXT("refuge"));
  Do(GuildOp::Mercy);Units[0].HP=40;Mana=30;GuildTick(1);
  Check(Units[0].HP>40&&Mana==33&&GuildWard()==1.f,TEXT("mercy"));
  Do(GuildOp::Offer);Check(Sheet.Faith==95,TEXT("offering"));
  Button(4030);Check(GuildPin==16&&Sheet.TrackedTrade==16,TEXT("pin"));
  Sheet.Faith=60;Button(4031);
  GuildReceipt.Empty();
 }
 if(Frame==48){
  Button(4034);const int PreviousTrade=GuildJob;
  SetPage(Play);
  auto TapVow=[&](int Id){
   const auto Key=BarKeys[11+Id];
   Input(Key,IE_Pressed,1);Input(Key,IE_Released,0);
  };
  TapVow(1);Check(Sheet.Patron==1&&GuildForce()>1.1f,TEXT("field valor"));
  TapVow(2);Check(Sheet.Patron==2&&GuildWard()<1.f,TEXT("field switch"));
  TapVow(2);Check(!Sheet.Patron,TEXT("field pause"));
  const int Progress=Sheet.Trades[16];
  Sheet.Trades[16]=0;TapVow(3);Check(!Sheet.Patron,TEXT("field rank gate"));
  Sheet.Trades[16]=Progress;
  const int Reserve=Sheet.Faith;
  Sheet.Faith=0;TapVow(1);Check(!Sheet.Patron,TEXT("field faith gate"));
  Sheet.Faith=Reserve;TapVow(3);Check(Sheet.Patron==3,TEXT("field mercy"));
  Check(GuildJob==PreviousTrade&&GuildPin==16&&Menu==Play,TEXT("field keeps shop selection"));
  Button(861);
 }
 if(Frame==51){
  const int Bed=GuildStation(8);Check(Stations.IsValidIndex(Bed),TEXT("farm bed"));
  if(Stations.IsValidIndex(Bed)){
   Units[0].Body->SetActorLocation(Stations[Bed].Pos+Up*96,false,nullptr,ETeleportType::TeleportPhysics);
   int H=GuildDistrict();
   Do(GuildOp::Plant);Check(Sheet.Garden[H]==90&&Sheet.Cargo[3]==99,TEXT("plant"));
   Do(GuildOp::Plant);Check(Sheet.Cargo[3]==99,TEXT("double sow"));
   for(int J=0;J<3;J++)Do(GuildOp::Tend);
   Do(GuildOp::Reap);Check(!Sheet.Harvest[H]&&Sheet.Cargo[3]==112,TEXT("harvest"));
  }
  SetPage(Bag);Selected=Sheet.Items.Add(Sheet.Kit[5]);const int Before=Sheet.Items.Num();
  Button(4850);Check(Sheet.Items.Num()==Before,TEXT("salvage confirmation"));
  Button(4850);Check(Sheet.Items.Num()==Before-1&&Sheet.Cargo[8]==103&&Sheet.Cargo[7]==99,TEXT("rare weapon salvage"));
  SetPage(Play);ToastTime=0;Snap=true;
 }
 for(int N:{12,22,28,44,69})if(Frame==N)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Guild-%03d.png"),N)),false,false);
 if(Frame==74){ROAD_LOG(Display,TEXT("ROAD guild complete"));FPlatformMisc::RequestExit(false);}
}
