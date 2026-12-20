#pragma once
#include "CoreMinimal.h"
namespace Road {
inline const TCHAR* const Goods[]={TEXT("Logs"),TEXT("Ore"),TEXT("Fish"),TEXT("Herbs"),TEXT("Hides"),TEXT("Coal"),TEXT("Meals"),TEXT("Relics"),TEXT("Ingots"),TEXT("Cord")};
struct TaskDef{const TCHAR* Name;const TCHAR* Result;int Input,Cost,Output,Amount;};
inline const TaskDef Tasks[]={
 {TEXT("Fishing"),TEXT("Catch two river fish"),-1,0,2,2},
 {TEXT("Woodcutting"),TEXT("Cut three logs"),-1,0,0,3},
 {TEXT(""),TEXT(""),-1,0,-1,0},
 {TEXT("Cooking"),TEXT("Pack two meals"),2,1,6,2},
 {TEXT("Mining"),TEXT("Quarry two ore"),-1,0,1,2},
 {TEXT("Smithing"),TEXT("Hammer one ingot"),1,2,8,1},
 {TEXT("Crafting"),TEXT("Braid three cord"),4,1,9,3},
 {TEXT(""),TEXT(""),-1,0,-1,0},
 {TEXT("Farming"),TEXT("Harvest medicinal herbs"),-1,0,3,2},
 {TEXT("Herblore"),TEXT("Brew one mana vial"),3,2,-1,1},
 {TEXT(""),TEXT(""),-1,0,-1,0},
 {TEXT(""),TEXT(""),-1,0,-1,0},
 {TEXT("Runecraft"),TEXT("Reforge gear under All trades"),-1,0,-1,0},
 {TEXT("Thieving"),TEXT("Open guarded caches"),-1,0,-1,0},
 {TEXT("Agility"),TEXT("Discover new landmarks"),-1,0,-1,0},
 {TEXT("Slayer"),TEXT("Hunt assigned targets until the contract is full"),-1,0,-1,0},
 {TEXT("Prayer"),TEXT("Fill a life flask"),7,1,-1,1},
 {TEXT("Sailing"),TEXT("Travel by sea"),-1,0,-1,0}
};
inline const TCHAR* const Contracts[]={TEXT("The broken mill road"),TEXT("The last harvest"),TEXT("No toll for the dead"),TEXT("The bell under ice"),TEXT("A forest walks"),TEXT("The ninth oath"),TEXT("Ashes of the throne")};
inline const TCHAR* const Hulls[]={TEXT("None"),TEXT("Skiff"),TEXT("Cutter"),TEXT("Corsair")};
inline constexpr int TradeGate(int Rank){return 55*(Rank-1)*(Rank-1);}
inline int TradeLevel(int XP){
 // Keep displayed ranks and unlocks exact on square XP thresholds on every CPU.
 int Low=1,High=99;
 while(Low<High){
  const int Mid=(Low+High+1)/2;
  if(XP>=TradeGate(Mid))Low=Mid;
  else High=Mid-1;
 }
 return Low;
}
inline const TCHAR* MaterialName(int Id,int Count){
 if(Count!=1)return Goods[Id];
 constexpr const TCHAR* Single[]={TEXT("Log"),TEXT("Ore"),TEXT("Fish"),TEXT("Herb"),TEXT("Hide"),TEXT("Coal"),TEXT("Meal"),TEXT("Relic"),TEXT("Ingot"),TEXT("Cord")};
 return Single[Id];
}
// IDs 0..9 use the existing cargo order. Then come the three
// hunting supplies, bones and silver. Only the first 14 open a trade.
inline const TCHAR* SupplyName(int Id,int Count){
 if(Id>=0&&Id<10)return MaterialName(Id,Count);
 switch(Id){
 case 10:return TEXT("Game meat");
 case 11:return TEXT("Crab meat");
 case 12:return Count==1?TEXT("Feather"):TEXT("Feathers");
 case 13:return Count==1?TEXT("Bone"):TEXT("Bones");
 case 14:return TEXT("Silver");
 default:return TEXT("");
 }
}
inline int SupplyTrade(int Id){
 constexpr int Jobs[]={1,5,3,9,6,5,3,12,5,17,3,3,6,16};
 return Id>=0&&Id<int(UE_ARRAY_COUNT(Jobs))?Jobs[Id]:-1;
}
}
