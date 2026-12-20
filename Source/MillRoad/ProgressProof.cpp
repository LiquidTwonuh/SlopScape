#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

// Exercise a copied character, not a trial loadout with pre-trained weapons.
void FRoadGame::ProgressProof(){
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD progression failed frame %d / %s"),Frame,What);
 };
 auto CheckGates=[&](){
  for(int Family=0;Family<7;++Family)for(int Art=0;Art<20;++Art)
   Check(SkillReady(Family,Art)==Sheet.Unlocked(Family,Art),TEXT("rank gate mismatch"));
  Check(!SkillReady(4,2)&&!SkillReady(4,19),TEXT("advanced bow arts stay locked"));
 };
 auto CheckLockedInput=[&](){
  SetPage(Play);
  const float Before=Mana;
  Input(BarKeys[2],IE_Pressed,1);Input(BarKeys[2],IE_Released,0);
  Check(Prime<0&&Buffer==0,TEXT("locked key primed or queued"));
  Attack(2);
  Check(Mana==Before&&Cool[2]==0&&Units[0].Mode==Idle,TEXT("locked cast consumed resources"));
  SetPage(Tree);Button(619);
  Check(PickingArt<0&&!KeyFeedback.IsEmpty(),TEXT("locked card selected"));
  Check(!ChangeLayout(4,19,2)&&Sheet.Action(2)==2,TEXT("locked replacement"));
 };
 if(Frame==4){
  if(FParse::Param(FCommandLine::Get(),TEXT("RankFixture"))){
   Check(SlotInfo(1,Sheet),TEXT("slot snapshot import"));Sync();
  }
  ROAD_LOG(Display,TEXT("ROAD progression fixture level %d bow rank %d contract %d"),Sheet.Level,Sheet.RankOf(4),TaskId());
  for(int Family=0;Family<7;++Family)for(int Art=0;Art<20;++Art)
   Check(SkillReady(Family,Art)==Sheet.Unlocked(Family,Art),TEXT("fixture gates"));
  SetPage(Lab);Button(1511);
  Check(Trial&&Menu==Chart&&!PreviewAll(),TEXT("travel anywhere"));
  LeaveTrial();ToggleFlight();ToggleFlight();Check(Trial&&!PreviewAll(),TEXT("free flight"));LeaveTrial();
  // Recreate slot one's reported equipment change and active Rook contract
  // entirely in memory. The proof must never write to the player's save.
  Sheet=Hero();Sheet.Level=8;Sheet.Training[0]=961;Sheet.Training[4]=20;
  Sheet.Ledger[QUnlocked]=1;Sheet.Ledger[QOrder]=3;Sheet.Ledger[QTurnIns]=1;
  Sheet.Ledger[QTrack]=36;Sync();
  SetPage(Bag);
  int Bow=Sheet.Items.IndexOfByPredicate([](const Gear& Item){return Item.Slot==5&&Item.Style==4;});
  Check(Bow>=0,TEXT("bow missing"));
  if(Bow>=0){Button(200+Bow);Button(250);}
  Check(!Trial&&Sheet.Style()==4&&Sheet.Rank()==1&&Sheet.Level==8,TEXT("ordinary equip"));
  CheckGates();CheckLockedInput();
  SetPage(Lab);Button(1503);Button(1740);
  Check(Trial&&Menu==Journal&&!Sandbox.PreviewSkills,TEXT("browse without skill preview"));
  Sandbox.Freeze=true;Sandbox.Immortal=true;
  Button(3000);Button(3010);
 }
 if(Frame==12){
  Check(VisitMaster()&&JournalIndex()==0&&TaskId()==2,TEXT("Rook contract"));
  CheckGates();
 }
 if(Frame==15){Button(3030);
  Check(Menu==Play&&Trial&&Sheet.Level==8,TEXT("Brackenjaw travel"));
 }
 if(Frame==21){
  CheckGates();CheckLockedInput();
  const int Mob=Units.IndexOfByPredicate([](const Unit& E){return E.Hunt==0&&!E.Dead();});
  Check(Mob>0,TEXT("Brackenjaw absent"));
  if(Mob>0){
   Check(Units[Mob].Name()==TEXT("Brackenjaw")&&V::Dist(Units[Mob].Home,Units[0].Feet())<2000,TEXT("wrong encounter"));
   SetPage(Play);Hit(Mob,1000000,Front,0);
   Check(Units[Mob].Dead()&&Sheet.Ledger[QProgress]==1,TEXT("boss kill credit"));
   Check(Sheet.Training[4]>20&&Sheet.Rank()==1,TEXT("bow practice from kill"));
   CheckGates();CheckLockedInput();
  }
 }
 if(Frame==26){
  Check(!SkillReady(4,13),TEXT("early rank two"));
  TrainWeapon(4,Hero::PracticeAt(2)-Sheet.Training[4]);
  Check(Sheet.Rank()==2&&SkillReady(4,13)&&!SkillReady(4,2),TEXT("earned rank two"));
  CheckGates();Button(613);Button(503);
  Check(Sheet.Action(3)==13,TEXT("assign earned Tame Beast"));
 }
 if(Frame==31){
  SetPage(Lab);Button(1741);
  Check(Sandbox.PreviewSkills&&SkillReady(4,19)&&!Sheet.Unlocked(4,19),TEXT("explicit temporary preview"));
  Button(1741);Check(!Sandbox.PreviewSkills,TEXT("disable preview"));CheckGates();
  LeaveTrial();
  Check(!Trial&&Sheet.Level==8&&Sheet.Style()==4&&Sheet.Training[4]==20&&Sheet.Training[0]==961&&
        Sheet.Action(3)==3&&TaskId()==2&&Sheet.Ledger[QProgress]==0&&!Sheet.Ledger[QSlain],TEXT("original profile restored"));
  CheckGates();CheckLockedInput();
 }
 if(Frame==34){SetPage(Lab);Button(1505);}
 if(Frame==40){
  int Count=0;
  for(const auto& B:Buttons)if(B.Code>=1750&&B.Code<1764)++Count;
  Check(Count==14,TEXT("all debug looks clickable"));
 }
 if(Frame>=41&&Frame<55){
  const int I=Frame-41;
  SetPage(Lab);Button(1505);Button(1750+I);
  Check(Menu==Play&&PreviewAll()&&Sheet.Style()==(I<7?2:4)&&Sheet.Kit[5].Tier==I%7,TEXT("trial weapon and tier"));
  for(int J=0;J<5;J++)Check(!Looks[J]&&Sheet.Kit[J].Look()==I+1&&ArmorLook(J)==I+1,TEXT("trial gear without override"));
 }
 if(Frame==56){
  SetPage(Lab);Button(1501);Button(1741);Check(!PreviewAll(),TEXT("trial rank preview off"));
  SetPage(Lab);Button(400);for(int Piece:Looks)Check(!Piece,TEXT("ordinary armor preset"));
  LeaveTrial();Check(!Trial&&Sheet.Level==8&&Sheet.Style()==4&&Sheet.Training[4]==20,TEXT("hero retained after outfits"));
  for(int Piece:Looks)Check(!Piece,TEXT("appearance restored"));
  SetPage(Stats);
 }
 if(Frame==13||Frame==19||Frame==24||Frame==29||Frame==38||Frame==60)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Progress-%03d.png"),Frame)),false,false);
 if(Frame==63){
  ROAD_LOG(Display,TEXT("ROAD progression complete"));
  FPlatformMisc::RequestExit(false);
 }
}
