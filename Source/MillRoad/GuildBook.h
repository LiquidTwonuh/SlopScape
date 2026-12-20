#pragma once
#include "Trades.h"

namespace Road {
inline constexpr int QuarryRows=4;
inline constexpr int RelicFaith=45;
inline constexpr int Disciplines[]={0,1,4,8,3,5,6,9,12,16,13,14,15,17};
inline constexpr bool TradeExists(int Job){for(int I:Disciplines)if(I==Job)return true;return false;}
inline float TradeProgress(int XP){
 int Lv=TradeLevel(XP);
 return Lv==99?1.f:(XP-TradeGate(Lv))/float(TradeGate(Lv+1)-TradeGate(Lv));
}
inline const TCHAR* const Blessings[]={TEXT("Prayer"),TEXT("Valor"),TEXT("Refuge"),TEXT("Mercy")};
inline const char* const VowColor[]={"9dbed2","ffc061","6bd7ff","7eebb3"};
struct TradeGuide{
 const char* Color;
 const TCHAR* Tip;
};
inline const TradeGuide FieldGuide[]={
 {"68c9ed",TEXT("Work a pier or drop a net offshore. Gain an extra fish every 5 ranks.")},
 {"99cc74",TEXT("Cut marked timber for the shipyard, kiln and herb garden.")},
 {},
 {"ff9f65",TEXT("Cook at a campfire for extra trail meals.")},
 {"e1ac86",TEXT("Swing a pick at a marked vein. Veins yield coal after rank 3.")},
 {"ff9467",TEXT("Improve the weapon in hand at a town forge. Gain temper capacity every 10 ranks.")},
 {"f1c279",TEXT("Salvage gear for hides and cord to reinforce armor and rig sails.")},
 {},
 {"90cf73",TEXT("Plant at an herb bed. Each region grows one crop as you explore.")},
 {"b99aff",TEXT("Make remedies in the field.")},
 {},{},
 {"dba3ff",TEXT("Inscribe a worn piece. Two matching sigil points awaken its power.")},
 {"ffae82",TEXT("Scout enemy camps. Pick a stash once per camp or loot guarded chests.")},
 {"93d5ed",TEXT("Sprint on land or race between field sites. Gain stamina recovery.")},
 {"ffa496",TEXT("Find a slayer master, clear an assignment and return for your bounty.")},
 {"fddd8c",TEXT("Bury bones or fight with an active vow. Relics restore faith.")},
 {"81dbc9",TEXT("Walk into the ocean to set sail. Higher ranks add speed and steering.")}
};
// The altar and its confirmation share the same capped payout. A batch
// should never consume a bone that cannot improve either value.
struct BoneBurial {
 int Count,Faith,XP;
 bool Useful;
};
inline BoneBurial BurialFor(int Batch,int Faith,int XP){
 const int Count=Batch==5?5:1;
 const int Restore=FMath::Clamp(100-Faith,0,8*Count);
 const int Award=FMath::Clamp(TradeGate(99)-XP,0,12*Count);
 return {Count,Restore,Award,Restore>8*(Count-1)||Award>12*(Count-1)};
}
enum class GuildOp:uint8{
 Track,Net,Basket,Mill,Kiln,Roast,Feast,Steel,Temper,Thread,Line,Stitch,Plant,Tend,Reap,
 Life,Mana,Storm,Engrave,Etch,Lift,Smuggle,Run,Breath,Dispatch,Valor,Refuge,Mercy,Offer,Hull,Repair,Survey
};
inline constexpr int VowId(GuildOp Op){
 return Op>=GuildOp::Valor&&Op<=GuildOp::Mercy?1+int(Op)-int(GuildOp::Valor):0;
}
inline bool GuildBulk(GuildOp Op){
 return Op==GuildOp::Kiln||Op==GuildOp::Line||Op==GuildOp::Mill||Op==GuildOp::Roast||Op==GuildOp::Steel||Op==GuildOp::Thread;
}
struct WorkOrder{
 int Job,Rank;
 GuildOp Op;
 const TCHAR* Name;
 const TCHAR* Effect;
 int A=-1,Amount=0,B=-1,Qty=0;
 int XP=0;
 int CostAt(int RankNow)const{
  return Amount-(Op==GuildOp::Engrave?(RankNow>=40?2:RankNow>=10?1:0):0);
 }
};
inline const WorkOrder WorkOrders[]={
 {0,1,GuildOp::Track,TEXT("River fishing"),TEXT("Cast from a marked pier")},
 {0,1,GuildOp::Basket,TEXT("Fish basket"),TEXT("At a pier   /   +6 fish"),9,1,-1,0,75},
 {0,3,GuildOp::Net,TEXT("Deepwater net"),TEXT("Aboard ship   /   +9 fish, +1 relic"),9,2,-1,0,120},
 {1,1,GuildOp::Track,TEXT("Felling"),TEXT("Find a stand of harvestable timber")},
 {1,1,GuildOp::Kiln,TEXT("Charcoal kiln"),TEXT("Render three measures of coal"),0,2,-1,0,30},
 {1,3,GuildOp::Line,TEXT("Hemp bark"),TEXT("Twist two lengths of cord"),0,3,-1,0,52},
 {3,1,GuildOp::Track,TEXT("Camp hearth"),TEXT("Take fresh fish to a lit cookfire")},
 {3,1,GuildOp::Roast,TEXT("Smoked catch"),TEXT("Preserve four trail meals"),2,2,5,1,72},
 {3,2,GuildOp::Feast,TEXT("Herb chowder"),TEXT("Restore life, +10 stamina per sec for 3 min"),6,2,3,1,86},
 {4,1,GuildOp::Track,TEXT("Prospecting"),TEXT("Locate workable ore in the wild")},
 {4,2,GuildOp::Mill,TEXT("Crush ore"),TEXT("Extract a relic from five raw ore"),1,5,-1,0,65},
 {5,1,GuildOp::Steel,TEXT("Smelt an ingot"),TEXT("Process raw ore into one ingot"),1,2,-1,0,36},
 {5,1,GuildOp::Temper,TEXT("Temper weapon"),TEXT("At a town   /   +2 weapon power"),8,1,5,2,65},
 {6,1,GuildOp::Thread,TEXT("Leather strips"),TEXT("Cut three lengths of cord"),4,1,-1,0,38},
 {6,2,GuildOp::Stitch,TEXT("Lined armor"),TEXT("Add two armor to your weakest worn piece"),4,2,9,1,80},
 {8,1,GuildOp::Track,TEXT("Herb bed"),TEXT("Gather herbs or stand nearby to plant")},
 {8,1,GuildOp::Plant,TEXT("Sow feverleaf"),TEXT("Plant at an herb bed for a larger crop"),3,1,0,1,28},
 {8,1,GuildOp::Tend,TEXT("Feed roots"),TEXT("Add two herbs and cut grow time by 30 s"),2,1,-1,0,24},
 {8,1,GuildOp::Reap,TEXT("Harvest plot"),TEXT("Collect a ripe crop near its herb bed"),-1,0,-1,0,125},
 {9,1,GuildOp::Life,TEXT("Life flask"),TEXT("Pack a healing dose"),3,2,2,1,54},
 {9,1,GuildOp::Mana,TEXT("Mana vial"),TEXT("Pack a restorative dose"),3,2,-1,0,42},
 {9,3,GuildOp::Storm,TEXT("Storm draught"),TEXT("10% more direct damage for 2 min or more"),3,4,7,1,115},
 {12,1,GuildOp::Engrave,TEXT("Inscribe"),TEXT("Apply chosen sigil to worn gear"),7,3,-1,0,80},
 {12,3,GuildOp::Etch,TEXT("Reforge"),TEXT("Rotate the bonus stat on worn gear"),7,2,8,1,105},
 {13,1,GuildOp::Lift,TEXT("Lift supplies"),TEXT("Quiet camp   /   silver, hides and a relic"),9,1,-1,0,125},
 {13,3,GuildOp::Smuggle,TEXT("Smuggler's pact"),TEXT("Trade a parcel at a harbor for 65 silver"),7,2,6,2,90},
 {14,1,GuildOp::Run,TEXT("Trail race"),TEXT("Run to the marked field site before time runs out")},
 {14,2,GuildOp::Breath,TEXT("Second wind"),TEXT("Full stamina and quicker recovery for 90 s"),6,1,-1,0,45},
 {15,1,GuildOp::Dispatch,TEXT("Slayer ledger"),TEXT("View current assignments and bounties")},
 {16,1,GuildOp::Valor,TEXT("Valor"),TEXT("+20% direct damage")},
 {16,1,GuildOp::Refuge,TEXT("Refuge"),TEXT("Reduce incoming damage by 22%")},
 {16,2,GuildOp::Mercy,TEXT("Mercy"),TEXT("Restore 2% life and 3 mana every second")},
 {16,1,GuildOp::Offer,TEXT("Relic offering"),TEXT("Restore faith"),7,1,-1,0,52},
 {17,1,GuildOp::Hull,TEXT("Shipyard"),TEXT("Build or upgrade at a town or harbor")},
 {17,1,GuildOp::Repair,TEXT("Patch the hull"),TEXT("At sea   /   restore up to 75 hull"),0,2,9,1,60},
 {17,2,GuildOp::Survey,TEXT("Salvage dive"),TEXT("At sea   /   recover two relics"),9,1,6,1,68},
};
}
