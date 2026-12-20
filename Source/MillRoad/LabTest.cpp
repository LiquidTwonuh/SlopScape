#include "Road.h"
#include "UnrealClient.h"
using namespace Road;
void FRoadGame::LabProof(){
 auto Check=[](bool OK,const TCHAR* Name){if(!OK)ROAD_LOG(Error,TEXT("ROAD lab failed %s"),Name);};
 auto Tap=[&](FKey K){Input(K,IE_Pressed,1);Input(K,IE_Released,0);};
 auto ClickFPS=[&](){
  for(const auto& Click:Buttons)if(Click.Code==FFrameMeter::ButtonId){
   Cursor=Click.Bounds.GetCenter();Tap(EKeys::LeftMouseButton);return;
  }
  Check(false,TEXT("missing FPS button"));
 };
 auto Shot=[&](){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Lab-%03d.png"),Frame)),false,false);
 };
 if(Frame==6){Tap(EKeys::F4);Check(Flying&&Trial,TEXT("direct flight"));Input(EKeys::W,IE_Pressed,1);Input(EKeys::SpaceBar,IE_Pressed,1);}
 if(Frame==27){
  Check(Units[0].Feet().Z>560&&Units[0].Feet().X>300,TEXT("flight movement"));
  Tap(EKeys::F4);Check(!Flying,TEXT("land"));
  Tap(EKeys::F2);Button(450);Check(!Trial,TEXT("restore"));Tap(EKeys::F2);
 }
 if(Frame==29){
  Check(!FrameMeter.Enabled,TEXT("FPS hidden by default"));
  FFrameMeter Sample;
  for(int I=0;I<=40;++I)Sample.Sample(1.+I/120.);
  Check(Sample.Caption==TEXT("120 FPS"),TEXT("real time FPS calculation"));
  ClickFPS();
  Check(FrameMeter.Enabled&&!Trial&&Menu==Lab,TEXT("FPS without starting a trial"));
 }
 if(Frame==41)Button(1501);
 if(Frame==45){
  Button(1615);Button(1720);Button(1600);Button(1601);Button(1602);
  Check(Sheet.Level==99&&Sheet.Rank()==99&&Sheet.RankOf(7)==99&&Trial&&Sandbox.Immortal,TEXT("level and rank"));
 }
 if(Frame==55){
  Button(1502);Button(1546);Button(1563);Button(1555);Button(1525);Button(1630);
  Check(!Sheet.Items.IsEmpty()&&Sheet.Items.Last().BaseTitle()==TEXT("Dragon Mace"),TEXT("mace"));
  Button(1526);Button(1631);Check(Sheet.Kit[5].BaseTitle()==TEXT("Dragon Scepter"),TEXT("scepter"));
 }
 if(Frame==70){
  Button(1504);Button(1592);Button(1693);Button(1690);Button(1691);
  Check(Sheet.Cargo[0]>=100&&Sheet.Flasks>=100,TEXT("materials"));
 }
 if(Frame==80){Button(1512);SetPage(Tree);}
 if(Frame==85){
  for(auto& Click:Buttons)if(Click.Code==500)Cursor=Click.Bounds.GetCenter();
  Tap(EKeys::E);Check(ConflictKey==10,TEXT("warn"));Tap(EKeys::Enter);Check(BarKeys[0]==EKeys::E&&BarKeys[10]==EKeys::One,TEXT("interaction swap"));
 }
 if(Frame==89){
  for(auto& Click:Buttons)if(Click.Code==501)Cursor=Click.Bounds.GetCenter();
  Tap(EKeys::Q);Tap(EKeys::W);Check(ConflictKey==15,TEXT("walk conflict"));Tap(EKeys::Escape);Check(BarKeys[1]==EKeys::Q,TEXT("hover bind"));
 }
 if(Frame==95){
  SetPage(Play);Tap(EKeys::E);Check(Prime==0,TEXT("rebound cast"));
  Tap(EKeys::Escape);LoadKeys(true);Tap(EKeys::F2);Button(1503);Button(1654);Button(1662);Button(1640);Button(1656);
 }
 if(Frame==111){Tap(EKeys::Tab);Check(Menu==Play&&Locked>0,TEXT("tab mark"));}
 if(Frame==117){
  int First=Locked;Tap(EKeys::Tab);Check(Locked>0&&First!=Locked,TEXT("tab cycle"));
  const int PreviousLock=Locked;
  Tap(EKeys::MiddleMouseButton);Check(Locked==PreviousLock&&PingTarget(OwnPing)>0,TEXT("ping without changing lock"));
  Input(EKeys::LeftShift,IE_Pressed,1);Tap(EKeys::MiddleMouseButton);Input(EKeys::LeftShift,IE_Released,0);
  Check(Locked<0,TEXT("shift unlock"));
 }
 if(Frame==122){Tap(EKeys::F2);Button(1503);}
 if(Frame==134){
  Button(1655);Check(!Units.ContainsByPredicate([](const Unit& U){return U.Group>=9000;}),TEXT("clear spawns"));
  Button(1504);Button(1700);Button(1711);
 }
 if(Frame==163||Frame==206||Frame==249){
  const int Grade=1+(Frame-163)/43;
  Check(Sheet.Skiff==Grade&&AtSea&&HullHealth>0,TEXT("launch"));
  ROAD_LOG(Display,TEXT("ROAD lab ship %d hull %.1f"),Grade,HullHealth);
 }
 if(Frame==177||Frame==220){SetPage(Lab);Button(1504);Button(1701);Button(Frame==177?1712:1713);}
 if(Frame==255){Tap(EKeys::F4);Check(Flying&&!AtSea,TEXT("leave sea"));Tap(EKeys::F2);Button(450);Check(!Trial&&!Flying&&!AtSea&&Sheet.Coins==Original.Coins&&Sheet.Level==Original.Level,TEXT("restore ship"));}
 if(Frame==257){
  Check(FrameMeter.Enabled&&FrameMeter.Caption!=TEXT("-- FPS"),TEXT("live FPS after restoring character"));
  Tap(EKeys::F2);Button(1505);
 }
 if(Frame==259){
  ClickFPS();
  Check(!FrameMeter.Enabled&&!Trial&&Menu==Lab,TEXT("disable FPS from wardrobe"));
 }
 if(Frame==265)SetPage(Chart);
 if(Frame==278){SetPage(Play);TrialBuild(6,0);Sandbox.Passive=true;Button(5);Button(1503);Button(1640);Button(1660);Button(1656);Zoom=270;Pitch=-7;}
 if(Frame==301){Tap(EKeys::Tab);Check(Locked>0,TEXT("melee lock"));}
 if(Frame==316){SetPage(Lab);Button(450);ROAD_LOG(Display,TEXT("ROAD lab complete"));FPlatformMisc::RequestExit(false);}
 for(int Id:{22,38,50,63,75,89,115,131,171,212,250,261,272,296,313})if(Frame==Id)Shot();
}
