#include "Road.h"
#include "UnrealClient.h"
using namespace Road;
void FRoadGame::LedgerProof(){
 auto Assert=[&](bool OK,const TCHAR* Check){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD ledger frame %d failed %s"),Frame,Check);
 };
 if(Frame==3){
  TrialBuild(0,0);Sandbox.Passive=true;ToastTime=0;
  Sheet=Hero();Sync();SetPage(Tree);
  Sheet.Points=17;
  Cool[0]=3.25;
  Assert(Menu==Tree&&BrowseStyle==0,TEXT("weapon page"));
 }
 if(Frame==8){
  for(int Family=0;Family<7;++Family){
   Button(540+Family);
   Assert(BrowseStyle==Family&&Sheet.Style()==0,TEXT("browse without equipping"));
   Button(521);Assert(Sheet.Nodes[Family]==0,TEXT("prerequisite"));
   Button(520);Button(522);
   Assert(Sheet.Nodes[Family]==5,TEXT("independent talents"));
  }
  Assert(Sheet.Points==3,TEXT("shared pool"));
  Button(542);Button(532);Button(500);Button(506);
  Assert(Sheet.Order[2][0]==6&&Sheet.Order[2][6]==0&&Sheet.Action(0)==0&&Cool[0]==3.25&&Cool[6]==0,TEXT("reserve action layout"));
  Button(300);Assert(Sheet.Perks[2][0]==1&&!Sheet.Perk(0),TEXT("reserve ranks"));
 }
 if(Frame==24){
  Button(545);InspectSkill=1;
  int BaseDamage=Sheet.Damage();TrainWeapon(0,70);
  Assert(Sheet.Rank()==2&&Sheet.Damage()>=BaseDamage,TEXT("weapon use"));
  TrainWeapon(7,70);Assert(Sheet.ShieldTraining==0,TEXT("no shield equipped"));
  Sheet.Kit[5].Style=1;int Before=Sheet.Armor();TrainWeapon(7,70);
  Assert(Sheet.ShieldTraining==70&&Sheet.Armor()>Before,TEXT("shield training"));
  Sheet.Kit[5].Style=5;
  Assert(Sheet.ShieldArmor()==1,TEXT("cross-training"));
  Sheet.Kit[5].Style=0;
 }
 if(Frame==39){
  Button(542);Button(530);
  Assert(Sheet.Points==5&&!Sheet.Nodes[2]&&!Sheet.Perks[2][0]&&Sheet.Nodes[0]==5,TEXT("path refund"));
  Button(530);Assert(Sheet.Points==5,TEXT("cannot refund twice"));
  Button(8);Assert(Menu==Stats,TEXT("character"));
  int Before=Sheet.Armor();Button(320);Button(323);
  Assert(Sheet.StatPoints==1&&Sheet.Armor()==Before+1&&Sheet.Mod(2)>0,TEXT("attributes"));
 }
 if(Frame==55){
  Button(554);
  Assert(Menu==Tree&&BrowseStyle==4,TEXT("open from character"));
  Button(861);Assert(Menu==Guild,TEXT("trades"));
 }
 if(Frame==72){
  Button(860);Assert(Menu==Journal,TEXT("journal"));
  Button(5);Button(1503);Button(1740);Assert(Menu==Journal&&Trial,TEXT("creative hunt shortcut"));
 }
 if(Frame==86)SetPage(Pause);
 if(Frame==100){
  SetPage(Tree);Button(546);Button(613);Button(505);
  Assert(Sheet.Order[6][5]==13,TEXT("trial unlock preview"));
  // Inspect the live campaign rules with an isolated hero. The proof harness disables ordinary saves.
  Trial=false;Sheet=Hero();SetPage(Tree);Button(544);
  Button(613);
  Assert(PickingArt<0&&InspectSkill==13&&!KeyFeedback.IsEmpty()&&Sheet.Order[4][5]==5,TEXT("locked preview"));
  for(int F=0;F<7;F++){
   Button(540+F);
   Assert(BrowseStyle==F&&Sheet.Style()==0,TEXT("browse family"));
   for(int Path=0;Path<3;Path++)for(int Step=0;Step<6;Step++){
    int Art=PathArt(F,Path,Step);
    int Rank=ArtRank(F,Art);
    Assert(Art>=2&&Art<20&&ArtPath(F,Art)==Path&&Rank>=2,TEXT("path catalogue"));
    Sheet.Training[F]=Hero::PracticeAt(Rank)-1;
    Assert(!Sheet.Unlocked(F,Art),TEXT("below gate"));
    Sheet.Training[F]++;
    Assert(Sheet.Unlocked(F,Art),TEXT("at gate"));
   }
  }
  Button(540);Cool[0]=3.25f;
  Button(610);Button(500);
  Assert(Sheet.Action(0)==0&&Cool[0]==3.25f,TEXT("cooldown displacement refused"));
  Button(600);Button(503);
  Assert(Sheet.Action(3)==0&&Cool[3]==3.25f&&Cool[0]==0,TEXT("cooldown follows swap"));
  Button(610);Button(500);Button(613);Button(501);Button(616);Button(502);
  Assert(Sheet.Action(0)==10&&Sheet.Action(1)==13&&Sheet.Action(2)==16,TEXT("mixed paths"));
  Button(616);Button(501);
  Assert(Sheet.Action(1)==16&&Sheet.Action(2)==13,TEXT("equipped card swaps"));
  for(int I=0;I<10;I++)for(int J=0;J<I;J++)Assert(Sheet.Action(I)!=Sheet.Action(J),TEXT("unique action slots"));
  Button(544);Sheet.Training[4]=Hero::PracticeAt(2);
  Button(613);Input(BarKeys[4],IE_Pressed,1);
  Assert(Sheet.Order[4][4]==13&&Sheet.Style()==0&&Cool[3]==3.25f,TEXT("inactive reserve to key"));
  InspectSkill=13;
 }
 if(Frame==113){
  Button(533);Assert(PerkPage,TEXT("talent tab"));
  Button(520);Button(521);Assert(Sheet.Nodes[4]==1,TEXT("one point"));
 }
 if(Frame==121){
  Button(530);Assert(Sheet.Nodes[4]==0&&Sheet.Points==1&&Sheet.Order[4][4]==13,TEXT("independent refunds"));
  Button(532);Button(540);InspectSkill=10;
 }
 if(Frame==131){
  Button(546);InspectSkill=13;
 }
 if(Frame==142){
  Button(542);InspectSkill=10;
 }
 if(Frame==155){
  // Isolate the HUD from world geometry. A partially spent Blink still
  // accepts a cast after a slot swap, while an empty one carries its timer.
  TrialBuild(6,2);Sandbox.Passive=true;ToastTime=0;
  Blink.Spend(5.f);Blink.Spend(5.f);AdvanceBlink(2.5f);
  SetPage(Tree);Button(607);Button(500);
  Assert(IsBlink(Sheet.Style(),Sheet.Action(0))&&Blink.Count==1&&Cool[0]==0,TEXT("partial Blink moved"));
 }
 if(Frame==162)SetPage(Play);
 if(Frame==168){
  Blink.Spend(5.f);AdvanceBlink(0);
  SetPage(Tree);Button(607);Button(505);
  Assert(IsBlink(Sheet.Style(),Sheet.Action(5))&&Blink.Count==0&&Cool[0]==0&&Cool[5]>0,TEXT("empty Blink moved"));
  SetPage(Play);
 }
 if(Frame==174){
  AdvanceBlink(Blink.Remaining);
  Assert(Blink.Count==1&&Cool[5]==0,TEXT("Blink slot ready on first recharge"));
  SetPage(Tree);Button(543);InspectSkill=2;
  Assert(IsShadowstep(BrowseStyle,InspectSkill)&&Sheet.Style()==2,TEXT("inspect Shadowstep with staff"));
 }
 if(Frame==181){
  ROAD_LOG(Display,TEXT("ROAD ledger complete"));
  FPlatformMisc::RequestExit(false);
 }
 for(int I:{20,36,52,69,83,98,108,118,128,138,149,159,165,171,178})if(Frame==I)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Ledger-%03d.png"),I)),false,false);
}
