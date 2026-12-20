#pragma once
#include "Road.h"
#include "Trades.h"

// Source identity follows the creature and its kit. Localized names, patrol
// epithets, and practice spawn names are deliberately not lookup keys.
namespace Road::Harvest {
enum class Kind : uint8 {
 Skeleton, Guard, Hexer, Wraith,
 Wolf, Boar, Stinger, Deer, Bear, Bird, Crab,
 Flintjaw, Briarback, Scourge, Hailbringer, Grove, Crown, Sovereign,
 Corsair, Leviathan, Count
};
enum Material {
 Logs, Ore, Fish, Herbs, Hides, Coal, Meals, Relics, Ingots, Cord,
 GameMeat, CrabMeat, Feathers, Bones, Silver, None=-1
};
struct Row {
 const TCHAR* Name;
 int Primary, Count, Second, ExtraA, ExtraB;
 int SecondAmount=0;
 int SecondCount()const{return SecondAmount>0?SecondAmount:Count;}
};
// The first bundle is guaranteed. Roll for an additional find separately
// from equipment. The same records populate the in-game Slayer directory.
inline constexpr Row Rows[]={
 {TEXT("Skeleton"),       Bones,    1,None,   Coal,    Relics},
 {TEXT("Guard"),          Bones,    1,Ore,    Coal,    Ingots},
 {TEXT("Hexer"),          Herbs,    1,Bones,  Relics,  Cord},
 {TEXT("Wraith"),         Relics,   1,None,   Herbs,   Bones},
 {TEXT("Wolf"),           Hides,    1,None,   GameMeat,Bones},
 {TEXT("Bristleback"),    GameMeat, 2,None,   Hides,   Bones},
 {TEXT("Ironstinger"),    Ore,      1,None,   Herbs,   Coal},
 {TEXT("Deer"),           GameMeat, 1,Hides,  Bones,   Herbs},
 {TEXT("Bear"),           GameMeat, 2,Hides,  Fish,    Bones},
 {TEXT("Bird"),           Feathers,2,None,   Herbs,   Bones},
 {TEXT("Shore crab"),     CrabMeat, 1,None,   Fish,    Ore},
 {TEXT("Flintjaw"),       Ingots,   1,Relics, Coal,    Hides,2},
 {TEXT("Briarback"),      Ingots,   1,Relics, Hides,   GameMeat,2},
 {TEXT("Scourge of Salt"),Ingots,   1,Relics, CrabMeat,Ore,2},
 {TEXT("Hailbringer"),    Ingots,   1,Relics, Hides,   Bones,2},
 {TEXT("The Walking Grove"),Ingots, 1,Relics, Logs,    Herbs,2},
 {TEXT("The Hollow Crown"),Ingots,  1,Relics, Bones,   Coal,2},
 {TEXT("Ashen Sovereign"),Ingots,   1,Relics, Coal,    Ore,2},
 {TEXT("Corsair"),        Relics,   2,None,   Cord,    Logs},
 {TEXT("Leviathan"),      Relics,   2,None,   Fish,    Hides}
};
static_assert(UE_ARRAY_COUNT(Rows)==int(Kind::Count));

inline Kind Identify(const Unit& E){
 if(E.Wild())return Kind(int(Kind::Deer)+E.ModelId-64);
 if(E.Boss()){
  constexpr int LordsByMesh[]={8,33,34,28,29,35,31};
  int Region=E.Hunt>=0?E.Hunt/3:RegionAt(E.Level);
  for(int J=0;J<7;J++)if(E.ModelId==LordsByMesh[J])Region=J;
  return Kind(int(Kind::Flintjaw)+FMath::Clamp(Region,0,6));
 }
 if(E.ModelId==26)return Kind::Boar;
 if(E.ModelId==27)return Kind::Stinger;
 if(E.ModelId==30)return Kind::Wraith;
 if(E.Wolf())return Kind::Wolf;
 if(E.Role==2)return Kind::Hexer;
 return E.Role==1?Kind::Guard:Kind::Skeleton;
}
enum class RewardClass : uint8 { Wild, Field, Elite, Treasure };
struct Bundle {
 int Primary,Quantity,Second,SecondCount,Extra;
 bool Gear;
};
inline constexpr int FieldOdds=4, EliteOdds=2, ExtraChanceA=50, ExtraChanceB=20;
inline int GearDenominator(RewardClass Class){
 switch(Class){
 case RewardClass::Wild:return 0;
 case RewardClass::Field:return FieldOdds;
 case RewardClass::Elite:return EliteOdds;
 default:return 1;
 }
}
inline Bundle Roll(Kind Source,RewardClass Class,int SlayerLevel,int Region,FRandomStream& Random){
 const Row& Table=Rows[int(Source)];
 const bool Sea=Source==Kind::Corsair||Source==Kind::Leviathan;
 const int Bonus=Sea?Region:Class==RewardClass::Wild?0:FMath::Clamp(SlayerLevel,1,99)/25;
 const int Find=Random.RandRange(0,99);
 const int Extra=Find<ExtraChanceA?Table.ExtraA:Find<ExtraChanceA+ExtraChanceB?Table.ExtraB:None;
 const int Odds=GearDenominator(Class);
 const bool Gear=Odds>0&&Random.RandRange(1,Odds)==1;
 return {Table.Primary,Table.Count+Bonus,Table.Second,Table.SecondCount(),Extra,Gear};
}
}
