#include "FieldDrops.h"
using namespace Road;
namespace {
void ScatterBundle(FRoadGame& Game,const Harvest::Bundle& GoodsFound,V At,bool Hold=false){
 auto Add=[&](int Id,int Count){
  if(Id<0||Count<=0)return;
  // Deck prizes go to the hold, with overflow at the island chest.
  if(Hold)Game.StoreOrDrop(Id,Count,At);
  else Game.DropSupply(Id,Count,At);
 };
 Add(GoodsFound.Primary,GoodsFound.Quantity);
 Add(GoodsFound.Second,GoodsFound.SecondCount);
 Add(GoodsFound.Extra,1);
}
}

void FRoadGame::GuildLoot(const Unit& E){
 const int SiteKind=Sites.IsValidIndex(E.SiteId)?Sites[E.SiteId].Kind:-1;
 const bool Treasure=E.Boss()||E.Hunt>=0||SiteKind==10;
 using Class=Harvest::RewardClass;
 const Class Category=E.Wild()?Class::Wild:Treasure?Class::Treasure:SiteKind==3?Class::Elite:Class::Field;
 const auto Bundle=Harvest::Roll(Harvest::Identify(E),Category,TradeLevel(Sheet.Trades[15]),0,FieldRolls);
 V At=E.Feet();
 // A bird may be several metres up. Settle its bundle on the first
 // walkable surface beneath it, never on the roof of a cave.
 if(E.ModelId==66){
  FHitResult Floor;
  if(W->LineTraceSingleByChannel(Floor,At+Up*18,At-Up*2500,ECC_Visibility)&&Floor.ImpactNormal.Z>.45)At=Floor.ImpactPoint;
  else At=E.Home;
 }
 ScatterBundle(*this,Bundle,At);
 if(E.Wild())return;
 const int Payout=E.Level+FMath::RandRange(1,5);
 Sheet.Coins+=Payout;
 ShowSupply(Harvest::Silver,Payout,At);
 if(Bundle.Gear)DropGear(E.Level,At,E.Boss()||SiteKind==10,E.Group>=9000?-1:E.Hunt,E.Boss());
}
void FRoadGame::SeaLoot(bool Monster,int Tier,V At){
 const auto Source=Monster?Harvest::Kind::Leviathan:Harvest::Kind::Corsair;
 ScatterBundle(*this,Harvest::Roll(Source,Harvest::RewardClass::Treasure,1,Tier,FieldRolls),At,true);
}
