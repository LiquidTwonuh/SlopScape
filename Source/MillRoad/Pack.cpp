#include "Road.h"
#include "Trades.h"

using namespace Road;

int FRoadGame::MaterialAt(int Index,int& Quantity)const{
 // Derive occupied cells from the same counts that recipes consume. No
 // second inventory can fall out of sync when spending part of a stack.
 Index-=Sheet.Items.Num();Quantity=0;
 if(Index<0)return -1;
 for(int Id=0;Id<Hero::MaterialTypes;++Id){
  const int N=Sheet.Stock(Id),SlotsNeeded=Hero::Stacks(N);
  if(Index<SlotsNeeded){Quantity=FMath::Min(N-Index*Hero::StackSize,Hero::StackSize);return Id;}
  Index-=SlotsNeeded;
 }
 return -1;
}

void FRoadGame::PackButton(int Id){
 switch(Id){
 case 9600:Video.LootFloor=(Video.LootFloor+1)%4;break;
 case 9601:Video.ShowMaterials=!Video.ShowMaterials;break;
 case 9602:Video.LootFloor=0;Video.ShowMaterials=1;break;
 case 9603:case 9604:{
  // Old saves may already exceed 100 cells. Keep every old stack accessible.
  const int Pages=FMath::Max(2,(Sheet.PackUsed()+49)/50);
  PackPage=(PackPage+Pages+(Id==9604?1:-1))%Pages;
  GuildItem=HoveredSlot=-1;
  Selected=PackPage*50<Sheet.PackUsed()?PackPage*50:-1;
  return;
 }
 case 9605:{
  int Count=0;
  const int Material=MaterialAt(Selected,Count);
  if(Material<0)return;
  SetPage(Guild);Button(4000+SupplyTrade(Material));
  return;
 }
 case 9606:{
  int Count=0;
  const int Material=MaterialAt(Selected,Count);
  if(Material<0||AtSea||Flying||Units[0].Dead())return;
  if(GuildItem!=Selected){GuildItem=Selected;return;}
  GuildItem=-1;
  Sheet.Stock(Material)-=Count;
  Sheet.Coins+=Count;
  Selected=FMath::Min(Selected,Sheet.PackUsed()-1);
  PackPage=FMath::Max(0,Selected/50);
  Sound(TEXT("point"));Save(false);
  return;
 }
 default:return;
 }
 // Filter controls affect targeting and labels only. All loot stays in the world.
 FocusDrop=-1;
}

bool FRoadGame::PassesFilter(const Drop& D)const{
 return D.Material()?Video.ShowMaterials!=0:D.Item.Quality>=Video.LootFloor;
}
bool FRoadGame::WithinReach(const Drop& D)const{
 return V::DistSquared(Units[0].Feet(),D.At)<260.*260.&&PassesFilter(D);
}
int FRoadGame::PickupIndex(int* Count,int* Position)const{
 int First=-1,Rank=0,Total=0;
 for(int I=Loot.Num()-1;I>=0;--I)if(WithinReach(Loot[I])){
  if(First<0)First=I;
  if(I==FocusDrop){First=I;Rank=Total;}
  ++Total;
 }
 if(Count)*Count=Total;
 if(Position)*Position=Rank;
 return First;
}
bool FRoadGame::CycleLoot(int Step){
 int Count=0;
 const int I=PickupIndex(&Count);
 if(Count<2)return false;
 int J=I;
 do{J=(J+Loot.Num()-Step)%Loot.Num();}while(!WithinReach(Loot[J]));
 FocusDrop=J;TakeHeld=0;
 return true;
}
void FRoadGame::DropSupply(int Id,int Quantity,V At){
 if(Id<0||Id>=Hero::MaterialTypes||Quantity<=0)return;
 // Merge matching bundles only within the same small pile. A local trace
 // keeps the items in the room where the kill happened, including caves.
 for(auto& D:Loot)if(D.Supply==Id&&D.Quantity<Hero::StackSize&&V::DistSquared(At,D.At)<84.*84.){
  const int Added=FMath::Min(Hero::StackSize-D.Quantity,Quantity);
  D.Quantity+=Added;Quantity-=Added;
  if(!Quantity)return;
 }
 while(Quantity>0){
  const int Size=FMath::Min(Hero::StackSize,Quantity);
  V Spot=At;
  for(int Attempt=0;Attempt<6;++Attempt){
   const V Try=At+Dir((Loot.Num()+Attempt)*137.5f)*(37+Attempt*10);
   FHitResult Hit;
   if(W->LineTraceSingleByChannel(Hit,Try+Up*70,Try-Up*150,ECC_Visibility)&&Hit.ImpactNormal.Z>.52
     &&Visible(At+Up*65,Hit.ImpactPoint+Up*35)){
    Spot=Hit.ImpactPoint;break;
   }
  }
  Loot.Add({Spot,{},Part(Host,20*32),Id,Size});
  DressDrop(Loot.Last());
  Quantity-=Size;
 }
}
void FRoadGame::StoreOrDrop(int Id,int Quantity,V At){
 const int Accepted=FMath::Min(Quantity,Sheet.CanCarry(Id));
 Sheet.Stock(Id)+=Accepted;
 if(Accepted>0)ShowSupply(Id,Accepted,At);
 if(Accepted<Quantity){
  DropSupply(Id,Quantity-Accepted,At);
  Notice(TEXT("Pack full"),FString(SupplyName(Id,Quantity-Accepted))+TEXT(" left on the ground"));
 }
}

bool FRoadGame::Pickup(int I){
 if(!Loot.IsValidIndex(I)||!WithinReach(Loot[I]))return false;
 auto& D=Loot[I];
 const int Count=D.Material()?FMath::Min(Sheet.CanCarry(D.Supply),D.Quantity):int(Sheet.PackUsed()<Hero::PackSize);
 if(Count<=0){
  Notice(TEXT("Backpack full"),KeyText(34)+TEXT("   Sell or use a stack to make room"));
  return false;
 }
 if(D.Material()){
  Sheet.Stock(D.Supply)+=Count;D.Quantity-=Count;
  ShowSupply(D.Supply,Count,D.At);
  if(TakeHeld>=0)Sound(TEXT("point"),.23f);
 }else{
  const Gear& G=D.Item;
  Sheet.Items.Add(G);
  const auto* Named=G.Legend();
  Notice(G.Title(),FString(Grades[G.Quality])+TEXT("   /   ")+(Named?FString(Named->Short):KeyText(34)+TEXT("   Equipment")));
  if(TakeHeld>=0)Sound(TEXT("point"));
 }
 if(!D.Material()||D.Quantity==0){
  D.Orb->DestroyComponent();Loot.RemoveAt(I);
  FocusDrop=-1;
  // Continue down the list in the direction the labels are ordered.
  for(int J=1;J<=Loot.Num();++J){
   const int NextIndex=(I+Loot.Num()-J)%Loot.Num();
   if(WithinReach(Loot[NextIndex])){FocusDrop=NextIndex;break;}
  }
 }
 if(TakeHeld>=0)Save(false);
 return true;
}

void FRoadGame::HoldPickup(float D){
 if(FocusDrop>=0&&(!Loot.IsValidIndex(FocusDrop)||!WithinReach(Loot[FocusDrop])))FocusDrop=-1;
 if(TakeHeld<=0)return;
 if(Flying||AtSea||Units[0].Dead()||!Held.Contains(EKeys::E)){TakeHeld=0;return;}
 TakeHeld-=D;
 if(TakeHeld>0)return;
 // Take the remainder once. A full pack can still finish an existing stack.
 TakeHeld=-1; // Batch saves and pickup audio for the entire pile.
 int Taken=0;
 for(int I=Loot.Num()-1;I>=0;--I){
  const Drop& L=Loot[I];
  if(!WithinReach(L)||(L.Material()?Sheet.CanCarry(L.Supply)<=0:Sheet.PackUsed()>=Hero::PackSize))continue;
  Taken+=Pickup(I);
 }
 if(Taken){Sound(TEXT("point"),.46f);Save(false);}
 if(Taken>1)Notice(TEXT("Gathered nearby loot"),FString::Printf(TEXT("%d more drops   /   %d of 100 slots"),Taken,Sheet.PackUsed()),1.f);
 TakeHeld=0;
}
