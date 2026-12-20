#pragma once
#include "Road.h"
#include "Trades.h"

namespace Road::Slayer {
// One row per regular tier. The payout is for the whole job, XP is per
// qualifying kill. The first Copperhill lesson always uses the minimum.
struct FTerms {int Min,Max,XP,Silver,Supplies;};
inline constexpr FTerms Patrols[]={
 {10,15, 30, 55,2},
 {20,25, 45,125,3},
 {30,35, 65,230,4},
 {40,45, 90,365,5},
 {50,50,120,535,7}
};
inline constexpr int PerTier=3,Last=UE_ARRAY_COUNT(Patrols);
// Rook starts with boars before offering wolves. Other masters point to
// their region's hunting grounds. Road patrols can use local nicknames.
struct FGround {int Level,Model;const TCHAR* Prey;};
inline constexpr FGround Grounds[]={
 {1,9,TEXT("Wolves")},{3,26,TEXT("Bristlebacks")},{6,27,TEXT("Ironstingers")},
 {9,9,TEXT("Snowfangs")},{13,26,TEXT("Bristlebacks")},{17,9,TEXT("Gloam wolves")},
 {22,27,TEXT("Ironstingers")}
};
inline constexpr int BossLevel=25;
inline constexpr FTerms MidBoss{2,3,3800,880,8},Lord{1,1,14000,1450,12};
inline constexpr int TrophyChance=20;
inline int Seal(int Task){
 return Task>=0&&Task<35&&Task%5>=2?1<<((Task/5)*3+Task%5-2):0;
}
inline bool Trophy(FRoadGame& Game,int Task,int RollPercent){
 int& Seals=Game.Sheet.Ledger[FRoadGame::QTrophies];
 const int Bit=Seal(Task);
 if(!Bit||(Seals&Bit)||Game.TaskId()!=Task||RollPercent<0||RollPercent>=TrophyChance||
    Game.Sheet.Ledger[FRoadGame::QProgress]!=Game.TaskGoal(Task))return false;
 Seals|=Bit;
 return true;
}
inline int Highest(const int* Book){
 int Tier=1;
 while(Tier<Last&&Book[FRoadGame::QPaidByTier+Tier-1]>=PerTier)++Tier;
 return Tier;
}
inline bool BossOpen(const int* Book){
 return Highest(Book)==Last&&Book[FRoadGame::QPaidByTier+Last-1]>=PerTier;
}
inline int TierOf(const FRoadGame& Game){
 const int* Book=Game.Sheet.Ledger;
 if(Game.TaskId()>=0)return FMath::Clamp(Book[FRoadGame::QSignedTier],1,Last);
 return FMath::Clamp(Game.PatrolTier,1,Highest(Book));
}
inline bool FirstHunt(const FRoadGame& Game,int Task){
 const int* Book=Game.Sheet.Ledger;
 return Task==0&&!Book[FRoadGame::QTurnIns]&&(Game.TaskId()!=Task||Book[FRoadGame::QRequired]>0);
}
inline bool Legacy(const FRoadGame& Game,int Task){
 return Game.TaskId()==Task&&!Game.Sheet.Ledger[FRoadGame::QRequired];
}
inline bool Matches(const FRoadGame& Game,const Unit& Enemy,int Task){
 if(Task<0||Task>=35||Enemy.Wild()||Enemy.Group>=9000)return false;
 const int Area=Enemy.Hunt>=0?Enemy.Hunt/3:Game.Sites.IsValidIndex(Enemy.SiteId)?Game.Sites[Enemy.SiteId].Tier:0;
 if(Area!=Task/5)return false;
 const int Job=Task%5;
 if(Job>=2)return Enemy.Hunt==Area*3+Job-2;
 if(Enemy.Hunt>=0||Enemy.Boss())return false;
 if(Job==1)return Enemy.Type==2;
 if(!Enemy.Wolf())return false;
 if(Legacy(Game,Task))return true;
 const int Model=FirstHunt(Game,Task)?26:Grounds[Area].Model;
 return Enemy.ModelId==Model||(Model==9&&Enemy.ModelId==-1);
}
inline FTerms Terms(const FRoadGame& Game,int Task){
 const int Area=Task/5,Job=Task%5;
 if(Job>=2){
  FTerms Boss=Job==4?Lord:MidBoss;
  Boss.XP+=Area*(Job==4?600:200);
  Boss.Silver+=Area*90;
  if(Game.Sheet.Ledger[FRoadGame::QTrophies]&Seal(Task))Boss.Silver+=Boss.Silver/5;
  return Boss;
 }
 FTerms Row=Patrols[TierOf(Game)-1];
 Row.XP+=Area*4;
 Row.Silver+=Area*20;
 return Row;
}
inline void Clear(int* Book){
 Book[FRoadGame::QOrder]=Book[FRoadGame::QProgress]=0;
 Book[FRoadGame::QRequired]=Book[FRoadGame::QSignedTier]=0;
 if(Book[FRoadGame::QTrack]==36)Book[FRoadGame::QTrack]=0;
}
}
