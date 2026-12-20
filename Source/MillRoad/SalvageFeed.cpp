#include "Road.h"
using namespace Road;

// Awarding stock is the caller's responsibility. A hidden message must
// never reduce what reaches the player, even on a long-range kill.
void FRoadGame::ShowSupply(int Id,int Amount,FVector At){
 if(Id<0||Id>14||Amount<=0||!Video.LootNames||CampActive()||Flying||Units.IsEmpty())return;
 if(Video.LootNames==1&&V::DistSquared(Units[0].Feet(),At)>3000.*3000.)return;
 for(auto& Entry:SupplyRows)if(Entry.Id==Id){
  Entry.Amount+=Amount;
  Entry.Age=0;
  Entry.Flash=1;
  return;
 }
 SupplyRows.Add(FSupplyRow{Id,Amount});
}

void FRoadGame::AgeSupplies(float D){
 if(SupplyRows.IsEmpty())return;
 if(!Video.LootNames||CampActive()||TitleVisible()||Flying){SupplyRows.Reset();return;}
 if(Menu!=Play)return;
 // Keep a common silver total below the materials. A crowded fight can
 // queue extra materials without replacing any of the four visible names.
 constexpr int MaterialLanes=4;
 bool Busy[MaterialLanes]={};
 for(auto& Entry:SupplyRows){
  if(Entry.Lane<0)continue;
  Entry.Age+=D;
  Entry.Visible+=D;
  Entry.Flash=FMath::Max(0.f,Entry.Flash-D*4.f);
  if(Entry.Lane<MaterialLanes&&Entry.Age<2.35f)Busy[Entry.Lane]=true;
 }
 SupplyRows.RemoveAll([](const FSupplyRow& Entry){return Entry.Age>=2.35f;});
 for(auto& Entry:SupplyRows)if(Entry.Lane<0){
  if(Entry.Id==14){Entry.Lane=MaterialLanes;continue;}
  for(int Lane=0;Lane<MaterialLanes;++Lane)if(!Busy[Lane]){
   Entry.Lane=Lane;
   Busy[Lane]=true;
   break;
  }
 }
}
