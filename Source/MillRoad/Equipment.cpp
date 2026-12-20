#include "Road.h"

namespace Road {
namespace {
constexpr const TCHAR* MageRanks[]={
 TEXT("Apprentice"),TEXT("Wizard"),TEXT("Wildwood"),TEXT("Mystic"),
 TEXT("Astral"),TEXT("Voidweaver"),TEXT("Dragon")
};
constexpr const TCHAR* MagePieces[]={TEXT("Hat"),TEXT("Mantle"),TEXT("Robe"),TEXT("Gloves"),TEXT("Boots")};
constexpr const TCHAR* RangerPieces[]={TEXT("Hood"),TEXT("Shoulderguards"),TEXT("Jerkin"),TEXT("Bracers"),TEXT("Treads")};
// The order is Hero::Mod's four real affixes. Store words, never rolled
// titles, so etching, inscription, old bags and merchant offers all agree.
struct Epithet {const TCHAR* Before; const TCHAR* After;};
constexpr Epithet Names[][5]={
 {{TEXT(""),TEXT("")},{TEXT("Keen "),TEXT("")},{TEXT(""),TEXT(" of Reprise")},{TEXT("Swift "),TEXT("")},{TEXT("Leeching "),TEXT("")}},
 {{TEXT(""),TEXT("")},{TEXT(""),TEXT(" of Precision")},{TEXT(""),TEXT(" of Borrowed Time")},{TEXT(""),TEXT(" of Haste")},{TEXT(""),TEXT(" of the Vampire")}},
 {{TEXT(""),TEXT("")},{TEXT(""),TEXT(" of Precision")},{TEXT(""),TEXT(" of Reprise")},{TEXT(""),TEXT(" of Haste")},{TEXT(""),TEXT(" of Thirst")}}
};
static_assert(UE_ARRAY_COUNT(MageRanks)==UE_ARRAY_COUNT(Tiers));
static_assert(UE_ARRAY_COUNT(Names[0])==UE_ARRAY_COUNT(Affixes));
}

const TCHAR* Gear::TypeName()const{
 if(Slot==5){
  if(Relic==LegendId::SloppyToppy)return TEXT("Battle staff");
  if(Style==1)return TEXT("Sword & Shield");
  if(Style==3)return TEXT("Dual Daggers");
  return Styles[Style];
 }
 return Family==1?MagePieces[Slot]:Family==2?RangerPieces[Slot]:Slots[Slot];
}
const TCHAR* Gear::Series()const{
 return Slot!=5&&Family==1?MageRanks[Tier]:Tiers[Tier];
}
FString Gear::BaseTitle()const{
 return FString(Series())+TEXT(" ")+TypeName();
}
FString Gear::Title()const{
 if(const auto* Named=Legend())return Named->Name;
 if(Quality>=3||(!Sigil&&!Affix))return BaseTitle();
 const auto& Words=Names[Quality][Affix];
 FString Result=Smithed?TEXT("Forged "):TEXT("");
 if(Sigil){Result+=RuneNames[Sigil];Result+=TEXT(" ");}
 Result+=Words.Before;
 Result+=BaseTitle();
 Result+=Words.After;
 return Result;
}
FString Gear::BonusText()const{
 if(!Affix)return {};
 return FString::Printf(TEXT("+%.1f%%  %s"),1.4*(1+Quality),Affixes[Affix]);
}

int Gear::PreferredArmor(int WeaponStyle){
 // Greatsword, sword & shield, staff, daggers, longbow, mace, scepter.
 constexpr int FamiliesByWeapon[]={0,0,1,2,2,0,1};
 static_assert(UE_ARRAY_COUNT(FamiliesByWeapon)==UE_ARRAY_COUNT(Styles));
 return FamiliesByWeapon[WeaponStyle];
}
Gear Gear::Roll(int LevelNow,bool Rare,int Hunt,int WeaponStyle,FRandomStream& Dice,bool Boss){
 Rare|=Boss;
 Gear G;
 G.Slot=FMath::Min(Dice.RandRange(0,6),5);
 G.Level=LevelNow;G.Tier=RegionAt(LevelNow);
 // Only bias the type after the slot roll. Weapons still take two of
 // seven slots. Six off-style weapons get 8% apiece, leaving 52% on style.
 if(G.Slot==5){
  const int Pick=Dice.RandRange(0,99);
  G.Style=Pick<52?WeaponStyle:(WeaponStyle+1+(Pick-52)/8)%7;
 }else{
  const int Pick=Dice.RandRange(0,3);
  G.Family=(PreferredArmor(WeaponStyle)+(Pick<2?0:Pick-1))%3;
 }
 const float Pick=Dice.FRand();
 G.Quality=Rare?(Pick<.3?3:2):(Pick<.023?3:(Pick<.14?2:(Pick<.45?1:0)));
 G.Power=(G.Slot==5?3+LevelNow:1+LevelNow/3)+2*G.Quality;
 G.Affix=Dice.RandRange(1,4);
 if(G.Quality>=2)G.Sigil=Dice.RandRange(1,6);
 if(Hunt>=0){
  G.Sigil=1+Hunt%6;
  G.Power+=2*(FMath::Max(2,G.Quality)-G.Quality)+Hunt/3+Hunt%3+1;
  G.Quality=FMath::Max(2,G.Quality);
 }
 // Boss rewards clear the best possible forged piece, including its upgrade.
 if(Boss||Hunt>=0)G.Power=FMath::Max(G.Power,SmithPower(G.Tier,G.Slot)+3+int(G.Quality==3));
 G.AssignLegend(&Dice);
 return G;
}
}
