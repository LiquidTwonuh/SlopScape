#include "Trades.h"
#include "GuildBook.h"
#include "Road.h"
using namespace Road;

void FRoadGame::Barter(int Code){
 if(Menu!=Market||!Sites.IsValidIndex(TradeSite))return;
 auto& Place=Sites[TradeSite];
 auto& Stock=Sheet.Cargo;
 if(Code>=0&&Code<18&&!TradeExists(Code))return;
 if(Code>=40&&Code<44){MerchPage=Code-40;Invoice.Empty();return;}
 if(Code==45&&Shop){Shop=0;MerchPage=0;Invoice.Empty();return;}
 if(Code<40||Code>=50)Chatter(Shop%7,false);
 if(Code>=50&&Code<=54){
  constexpr int Items[]={0,1,5,3,6},Costs[]={6,9,5,4,6},Packs[]={3,2,2,2,1};
  int K=Code-50;
  if(Sheet.Coins<Costs[K]){Invoice=TEXT("More silver needed.");return;}
  if(Sheet.CanCarry(Items[K])<Packs[K]){Invoice=TEXT("Make room for the full bundle first.");return;}
  Sheet.Coins-=Costs[K];Stock[Items[K]]+=Packs[K];
  Invoice=FString(Goods[Items[K]])+FString::Printf(TEXT("   +%d"),Packs[K]);
 }else if(Code==55||Code==56){
  int& Count=Code==55?Sheet.Flasks:Sheet.ManaPots;
  if(Count>=5||Sheet.Coins<8){Invoice=TEXT("You need 8 silver and a free flask slot.");return;}
  Sheet.Coins-=8;Count++;Invoice=Code==55?TEXT("Life flask packed"):TEXT("Mana vial packed");
 }else if(Code==34){
  int T=Place.Tier;
  if(Sheet.Marks&(512<<T)){Invoice=TEXT("This hunt has been paid.");return;}
  if(!(Sheet.Marks&(4<<T))){
   Destination=Sites.IndexOfByPredicate([&](const Site& A){return A.Tier==T&&A.Kind==4;});
   SetPage(Play);Notice(Contracts[T],FString(TEXT("Defeat "))+Lords[T]+TEXT(" and return for your reward"));return;
  }
  if(Sheet.PackUsed()>=Hero::PackSize){Invoice=TEXT("Make space in your pack before claiming.");return;}
  Sheet.Marks|=512<<T;
  Gear Relic;Relic.Slot=5;Relic.Tier=T;Relic.Style=Sheet.Style();Relic.Level=Floors[T+1]-1;
  Relic.Power=Relic.Level+13;Relic.Quality=3;Relic.Affix=T%4+1;
  constexpr int Favors[]={1,2,3,4,5,2,6};
  Relic.Sigil=Favors[Sheet.Style()];Relic.AssignLegend(&FieldRolls);Sheet.Items.Add(Relic);Sheet.Points++;
  Gain((T+1)*750);Invoice=FString(TEXT("Legendary "))+Relic.Title()+TEXT("     /     +1 talent point");
 }else if(Code==30){
  if(Place.Kind==5){Invoice=TEXT("Visit a town or harbor to rest.");return;}
  Sheet.Faith=100;Sheet.Flasks=FMath::Max(Sheet.Flasks,3);Sheet.ManaPots=FMath::Max(Sheet.ManaPots,2);Units[0].HP=Sheet.HP();Mana=100;Stamina=Sheet.Stamina();
  Invoice=TEXT("Restored life, mana, faith and flasks.");
 }else if(Code==31){
  int Stage=Sheet.Skiff;
  if(Stage>=3){Invoice=TEXT("The Corsair is the largest hull.");return;}
  if(Stock[0]<6+Stage*3||Stock[8]<Stage*2||Stock[9]<Stage||Sheet.Coins<25*(Stage+1)){
   Invoice=TEXT("Still missing shipbuilding supplies.");return;
  }
  Stock[0]-=6+Stage*3;Stock[8]-=Stage*2;Stock[9]-=Stage;Sheet.Coins-=25*(Stage+1);
  Sheet.Skiff++;GuildGain(17,110*Sheet.Skiff);
  Invoice=FString(Hulls[Sheet.Skiff])+TEXT(" ready. Walk into deep ocean to sail.");
 }else if(Code==32){
  int Fee=(Place.Tier+1)*42;
  if(Sheet.Coins<Fee||Sheet.PackUsed()>=Hero::PackSize){Invoice=TEXT("Check your silver and free pack space.");return;}
  Sheet.Coins-=Fee;
  Gear G;G.Tier=Place.Tier;G.Level=FMath::Clamp(Sheet.Level,Floors[G.Tier],Floors[G.Tier+1]-1);
  G.Style=Sheet.Style();G.Slot=5;G.Quality=2;G.Power=G.Level+7;G.Affix=FMath::RandRange(1,4);G.Sigil=1+FMath::RandRange(0,5);
  Sheet.Items.Add(G);Invoice=G.Title()+TEXT(" added to your pack.");
 }else if(Code==33){
  if(Stock[8]<1||Stock[5]<2){Invoice=TEXT("Requires one ingot and two coal.");return;}
  auto& G=Sheet.Kit[5];if(!G.CanImprove(TradeLevel(Sheet.Trades[5]))){Invoice=TEXT("Weapon is fully tempered.");return;}
  Stock[8]--;Stock[5]-=2;G.Power+=2;GuildGain(5,65);
  Invoice=G.Title()+TEXT("    /    +2 power");
 }else if(Code>=0&&Code<18){
  const auto& Job=Tasks[Code];
  // The exchange stocks core ingredients. Field work grants XP and larger yields.
  if(Job.Input<0&&Job.Output>=0){
   const int Price=Code==1?6:Code==4?9:Code==0?7:4;
   if(Sheet.Coins<Price){Invoice=TEXT("More silver needed. Try a field site in K.");return;}
   if(Sheet.CanCarry(Job.Output)<Job.Amount){Invoice=TEXT("Make room for the full bundle first.");return;}
   Sheet.Coins-=Price;Stock[Job.Output]+=Job.Amount;
   Invoice=FString::Printf(TEXT("+%d %s    /    -%d silver"),Job.Amount,Goods[Job.Output],Price);
   Sound(TEXT("point"));Save(false);return;
  }
  if(Job.Input<0&&Job.Output<0){Invoice=Job.Result;return;}
  if(Job.Input>=0&&Stock[Job.Input]<Job.Cost){Invoice=FString(TEXT("Missing supplies    /    "))+Goods[Job.Input];return;}
  if(Code==9&&Sheet.ManaPots>=5){Invoice=TEXT("You can carry five mana vials.");return;}
  if(Code==16&&Sheet.Flasks>=5){Invoice=TEXT("You can carry five life flasks.");return;}
  if(Job.Output>=0&&!Sheet.Fits({{Job.Input,-Job.Cost},{Job.Output,Job.Amount}})){
   Invoice=TEXT("Make room for the finished goods first.");return;
  }
  if(Job.Input>=0)Stock[Job.Input]-=Job.Cost;
  if(Job.Output>=0)Stock[Job.Output]+=Job.Amount;
  if(Code==9)Sheet.ManaPots++;
  if(Code==16)Sheet.Flasks++;

  if(Code==12)Sheet.Kit[5].Sigil=Sheet.Kit[5].Sigil%6+1;
  int Earn=18+Place.Tier*4;
  GuildGain(Code,Earn);
  Invoice=FString::Printf(TEXT("%s    +%d XP    /    "),Job.Name,Earn);
  if(Code==12){
   const auto& Weapon=Sheet.Kit[5];
   Invoice+=Weapon.Title();
   if(Weapon.Quality==3)Invoice+=FString(TEXT("    ·    "))+RuneNames[Weapon.Sigil];
  }else Invoice+=Job.Result;
 }else return;
 Sound(TEXT("point"));Save(false);
}
