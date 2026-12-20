#include "Road.h"
#include "Slayer.h"
#include "Story.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::QuestProof(){
 if(Frame==1)ROAD_LOG(Display,TEXT("ROAD quest checks started"));
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD quest failed frame %d / %s"),Frame,What);
 };
 auto Shot=[&](){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Journal-%03d.png"),Frame)),false,false);
 };
 int* Book=Sheet.Ledger;
 if(FParse::Param(FCommandLine::Get(),TEXT("DragonProof"))){DragonProof();return;}
 // Exercise the real archive in the slot-test directory, never SaveGames.
 if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("CampMenuProof"))&&
    FParse::Param(FCommandLine::Get(),TEXT("JournalSaveProof"))){
  if(Frame!=6)return;
  CurrentSlot=5;SoloOpen=true;Sheet=Hero();
  Book[QOrder]=1;Book[QSignedTier]=4;Book[QRequired]=43;Book[QProgress]=22;Book[QTurnIns]=12;
  Book[QPaidByTier]=Book[QPaidByTier+1]=Book[QPaidByTier+2]=3;
  Book[QTrophies]=(1<<20)|1;Book[QStoryPin]=70|128|(1<<14);
  for(int Id=0;Id<70;++Id)Story::SetState(*this,Id,Id%6);
  const Hero Expected=Sheet;
  Save(false);Sheet=Hero();Save(true);SoloOpen=false;
  Check(!FMemory::Memcmp(Expected.Ledger,Book,sizeof Sheet.Ledger)&&TaskGoal(0)==43&&
        Story::Pinned(*this)==69&&!Story::Tracker(*this)&&Slayer::Highest(Book)==4,TEXT("journal reload"));
  ROAD_LOG(Display,TEXT("ROAD journal save complete quota=%d tracked=%d"),TaskGoal(0),Story::Pinned(*this));
  FPlatformMisc::RequestExit(false);return;
 }
#include "QuestTests.inl"
#include "HuntProof.inl"
 if(Frame==4){
  TrialBuild(6,5);Sandbox.Freeze=true;Sandbox.Immortal=true;ToastTime=0;
  SetPage(Journal);Button(3000);Button(3010);
 }
 if(Frame==32)Shot();
 if(Frame==34){
  SetPage(Journal);Button(3000);Button(3011);
  Check(!(Book[QAccepted]&1),TEXT("journal alone cannot accept a local errand"));
  Check(VisitMaster()&&JournalIndex()==0,TEXT("first master"));
  Button(3022);Check(TaskId()==-1,TEXT("lockout"));
 }
 if(Frame==36)Shot();
 if(Frame==38){
  // Run against the trial's own targets. Resolve Rook's full lesson
  // through Hit, then exercise QuestKill directly for the longer orders
  // without spawning hundreds of unrelated drops.
  const bool SlayerOnly=FParse::Param(FCommandLine::Get(),TEXT("SlayerProof"));
  const int Beast=Units.IndexOfByPredicate([](const Unit& E){return E.Group==2&&E.Wolf()&&E.Hunt<0;});
  const int RaiderMob=Units.IndexOfByPredicate([](const Unit& E){return E.Type==2&&E.Group<9000&&E.Hunt<0&&E.SiteId<0;});
  const int Boss=Units.IndexOfByPredicate([](const Unit& E){return E.Hunt==2;});
  if(!Trial||Beast<=0||RaiderMob<=0||Boss<=0){
   Check(false,TEXT("Slayer trial fixtures"));FPlatformMisc::RequestExit(false);return;
  }
  auto Kill=[&](int I,bool Credit,bool Combat=false){
   const int XP=Sheet.Trades[15],Count=Book[QProgress];
   const int Award=Credit?Slayer::Terms(*this,TaskId()).XP:0;
   if(Combat){
    auto& Enemy=Units[I];
    Enemy.Start(Idle,1);Enemy.HP=Enemy.Max;
    Hit(I,1000000,Front,0);
    Check(Enemy.Dead(),TEXT("Slayer kill"));
   }else QuestKill(I);
   Check(Book[QProgress]==Count+int(Credit),TEXT("Slayer count"));
   Check(Sheet.Trades[15]==XP+Award,TEXT("Slayer XP per matching kill only"));
  };
  auto Collect=[&](){
   const int XP=Sheet.Trades[15],Paid=Book[QTurnIns],Silver=Sheet.Coins;
   const int Payout=Slayer::Terms(*this,TaskId()).Silver;
   Button(3015);Button(3015);
   Check(TaskId()==-1&&Book[QTurnIns]==Paid+1&&!Book[QProgress]&&!Book[QRequired]&&!Book[QSignedTier],
         TEXT("Slayer claim clears contract once"));
   Check(Sheet.Coins==Silver+Payout&&Sheet.Trades[15]==XP,TEXT("Slayer single payment without trade XP"));
  };
  if(SlayerOnly){Kill(Beast,false,true);Kill(Boss,false,true);}
  else{Button(3011);Check(Book[QAccepted]&1,TEXT("quest accepted"));}
  const int OriginalModel=Units[Beast].ModelId;
  for(int Tier=1;Tier<=5;++Tier){
   Button(3040);Check(PatrolTier==1,TEXT("lower tier remains available"));
   Button(3039+Tier);Check(PatrolTier==Tier,TEXT("earned tier available"));
   for(int Paid=0;Paid<3;++Paid){
    const bool Intro=Tier==1&&Paid==0;
    const int Task=Paid==1?1:0;
    Button(3024);Check(TaskId()==-1,TEXT("boss gated through final tier"));
    if(Tier<5)Button(3040+Tier);
    Check(PatrolTier==Tier&&Slayer::Highest(Book)==Tier,TEXT("next tier locked"));
    Button(3020+Task);
    if(TaskId()!=Task){Check(false,TEXT("patrol assignment"));FPlatformMisc::RequestExit(false);return;}
    const int Required=TaskGoal(Task);
    const int Min=10*Tier;
    Check(Book[QSignedTier]==Tier&&Required>=Min&&Required<=FMath::Min(50,Min+5),TEXT("tier quota"));
    Button(3040);Button(3015);
    Check(TaskId()==Task&&TaskGoal(Task)==Required&&PatrolTier==Tier,TEXT("locked terms until paid"));
    if(Intro){
     Check(Required==10&&TaskName(Task)==TEXT("Tusk boars"),TEXT("Rook opening lesson"));
     Units[Beast].ModelId=9;Kill(Beast,false,true);
     Units[Beast].ModelId=26;
    }
    const int MarkedMob=Task?RaiderMob:Beast;
    Kill(Task?Beast:RaiderMob,false,Intro);
    if(SlayerOnly)Kill(Boss,false);
    for(int N=0;N<Required;N++)Kill(MarkedMob,true,Intro);
    Kill(MarkedMob,false,Intro);
    Check(Book[QProgress]==Required&&Book[QPaidByTier+Tier-1]==Paid,TEXT("Slayer cap before claim"));
    if(Intro)Check(!Slayer::Trophy(*this,Task,0),TEXT("no patrol seal"));
    Collect();
    if(Intro){Units[Beast].ModelId=9;Kill(Beast,false,true);}
    Check((Book[QUnlocked]&1)&&Book[QPaidByTier+Tier-1]==Paid+1,TEXT("three payments per tier"));
   }
   ROAD_LOG(Display,TEXT("ROAD Slayer tier=%d paid=%d xp=%d"),Tier,Book[QPaidByTier+Tier-1],Sheet.Trades[15]);
  }
  Units[Beast].ModelId=OriginalModel;
  if(SlayerOnly){
   const int Local=Book[QUnlocked];
   Book[QUnlocked]&=~1;Button(3022);
   Check(TaskId()==-1,TEXT("boss needs a local patrol even at tier five"));
   Book[QUnlocked]=Local;
   const int EarnedXP=Sheet.Trades[15];
   Sheet.Trades[15]=TradeGate(Slayer::BossLevel)-1;Button(3022);
   Check(TaskId()==-1,TEXT("boss rank gate"));
   Sheet.Trades[15]=EarnedXP;
   // The named mid bosses stream on travel. Reuse the trial wolf to
   // supply each hunt ID without leaving the master's conversation.
   for(int Job=2;Job<=4;++Job){
    Button(3020+Job);
    if(TaskId()!=Job){Check(false,TEXT("boss contract"));FPlatformMisc::RequestExit(false);return;}
    const int Required=TaskGoal(Job);
    Check(Book[QSignedTier]==6&&TaskLevel(Job)==Slayer::BossLevel&&!Slayer::Trophy(*this,Job,0),TEXT("boss tier and no early seal"));
    Check(Job==4?Required==1:Required>=2&&Required<=3,TEXT("boss quota"));
    Units[Beast].Hunt=(Job-1)%3;
    Kill(Beast,false);Kill(RaiderMob,false);
    Units[Beast].Hunt=Job-2;
    const int MarkedMob=Job==4?Boss:Beast;
    for(int N=0;N<Required;N++)Kill(MarkedMob,true,Job==4);
    Kill(MarkedMob,false,Job==4);
    Units[Beast].Hunt=-1;
    if(Job==2){
     const int Base=Slayer::Terms(*this,Job).Silver;
     Check(Slayer::TrophyChance==20&&!Slayer::Trophy(*this,Job,20)&&!Book[QTrophies],TEXT("rare roll boundary"));
     Check(Slayer::Trophy(*this,Job,19)&&Book[QTrophies]==1&&!Slayer::Trophy(*this,Job,0),TEXT("rare unlock once"));
     Check(Slayer::Terms(*this,Job).Silver==Base+Base/5&&Slayer::Terms(*this,3).Silver==Base,TEXT("named boss silver bonus"));
    }
    Collect();
    Check(Book[QPaidByTier+4]==3,TEXT("boss pay separate from patrols"));
   }
   // Completed pre-tier saves have no stored quota or tier. Preserve
   // their two-kill patrol and single mid-boss claim, including the cap.
   Book[QOrder]=1;Book[QProgress]=2;
   Check(TaskGoal(0)==2,TEXT("legacy patrol ready"));Kill(Beast,false);Collect();
   Book[QOrder]=3;Book[QProgress]=1;Units[Beast].Hunt=0;
   Check(TaskGoal(2)==1,TEXT("legacy hunt ready"));Kill(Beast,false);Collect();
   Units[Beast].Hunt=-1;
   ROAD_LOG(Display,TEXT("ROAD Slayer complete orders=%d xp=%d"),Book[QTurnIns],Sheet.Trades[15]);
   FPlatformMisc::RequestExit(false);return;
  }
  Button(3024);Check(TaskId()==4&&TaskGoal(4)==1,TEXT("major boss unlocked"));
 }
 if(Frame==40)Shot();
 constexpr int Start=45,Span=10;
 if(Frame>=Start&&Frame<Start+21*Span){
  int Index=(Frame-Start)/Span,Step=(Frame-Start)%Span;
  if(!Step){SetPage(Journal);Button(3000+Index/3);Button(3030+Index%3);ToastTime=0;}
  if(Step==6){
   int Mob=Units.IndexOfByPredicate([&](const Unit& E){return E.Hunt==Index&&!E.Dead();});
   Check(Mob>0,TEXT("missing encounter"));
   if(Mob>0){
    const auto& E=Units[Mob];
    Check(E.Mesh[3]&&E.Name()==Hunts[Index/3].Chiefs[Index%3],TEXT("boss identity"));
    Check(V::Dist(E.Home,Units[0].Feet())<2000,TEXT("boss arrival"));
    HuntStrike(Mob,1);
    Hit(Mob,1000000,Front,0);
    Check(Book[QSlain]&(1<<Index),TEXT("kill credit"));
    Check(Loot.Num()&&!Loot.Last().Material()&&Loot.Last().Item.Quality>=2&&Loot.Last().Item.Affix>0,TEXT("rare or legendary boss drop"));
   }
  }
 }
 constexpr int Masters=Start+21*Span;
 if(Frame>=Masters&&Frame<Masters+7*Span){
  int T=(Frame-Masters)/Span,Step=(Frame-Masters)%Span;
  if(!Step){SetPage(Journal);Button(3000+T);Button(3010);}
  if(Step==6){
   Check(NearbyMaster()==T&&VisitMaster(),TEXT("master reachable"));
   Check(!W->OverlapBlockingTestByChannel(Hunts[T].Mentor+Up*103,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(33,81)),TEXT("obstructed master"));
   if(!T){
    Check(TaskId()==4&&Book[QProgress]==1,TEXT("major boss credit"));
    const int SlayerXP=Sheet.Trades[15];
    Button(3015);
    Check(Book[QTurnIns]==16&&TaskId()==-1&&Sheet.Trades[15]==SlayerXP,TEXT("boss claim"));
   }else Button(3011);
  }
 }
 constexpr int Stories=Masters+7*Span;
 if(Frame>=Stories&&Frame<Stories+7*Span){
  int T=(Frame-Stories)/Span,Step=(Frame-Stories)%Span;
  if(!Step){SetPage(Journal);Button(3000+T);Button(3012);}
  if(Step==4){
   if(!(Book[QSearched]&(1<<T)))ROAD_LOG(Error,TEXT("ROAD survey %d hero %s target %s accepted %d timer %.2f"),T,*Units[0].Feet().ToString(),*Hunts[T].Search.ToString(),Book[QAccepted],SurveyIn);
   Check(Book[QSearched]&(1<<T),TEXT("landmark discovery"));
   SetPage(Journal);Button(3010);
  }
  if(Step==8){
   Check(VisitMaster(),TEXT("return to master"));
   const auto& H=Hunts[T];
   Sheet.Cargo[H.Supplies]=H.Amount;
   int Before=Sheet.Points;
   Button(3011);
   Check((Book[QFinished]&(1<<T))&&Sheet.Cargo[H.Supplies]==0&&Sheet.Points>=Before+1,TEXT("quest rewards"));
   int PaidPoints=Sheet.Points;
   Button(3011);Check(Sheet.Points==PaidPoints,TEXT("quest duplicate"));
  }
 }
 if(Frame==Stories+7*Span+2){
  Check(Book[QSlain]==2097151&&Book[QFinished]==127,TEXT("all zones"));
  ROAD_LOG(Display,TEXT("ROAD quest complete   bosses %d   quests %d   orders %d"),Book[QSlain],Book[QFinished],Book[QTurnIns]);
  FPlatformMisc::RequestExit(false);
 }
}
