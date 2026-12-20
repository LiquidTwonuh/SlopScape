#include "Road.h"
#include "Trades.h"

using namespace Road;

int Gear::SmithPower(int TierIndex,int Piece){
 // A reliable step up at each region boundary. The drop floor is derived
 // from these values so it cannot drift behind a fully improved piece.
 constexpr int Armor[]={5,14,20,26,32,38,44};
 constexpr int Weapons[]={7,25,39,54,71,88,104};
 static_assert(UE_ARRAY_COUNT(Armor)==UE_ARRAY_COUNT(ForgeRanks));
 static_assert(UE_ARRAY_COUNT(Weapons)==UE_ARRAY_COUNT(ForgeRanks));
 return Piece==5?Weapons[TierIndex]:Armor[TierIndex];
}

bool Gear::CanImprove(int Rank)const{
 if(Smithed)return Power==SmithPower(Tier,Slot);
 return Power<(Slot==5?Level+14+2*Quality+2*(Rank/10):Level/3+9+2*Quality+2*(Rank/15));
}

ForgeQuote FRoadGame::SmithQuote()const{
 ForgeQuote Q;
 const int T=SmithTier;
 Q.Gate=ForgeRanks[T];
 for(int I=0;I<6;I++){
  Gear& G=Q.Pieces[I];
  G.Slot=I;G.Tier=T;G.Family=I==5?0:SmithFamily;G.Style=I==5?SmithStyle:0;
  G.Level=FMath::Clamp(Sheet.Level,Floors[T],Floors[T+1]-1);
  G.Smithed=true;G.Quality=1;G.Power=Gear::SmithPower(T,I);G.Affix=SmithAffix;
  Q.BossPower[I]=G.Power+3;
  if(!(SmithMask&(1<<I)))continue;
  ++Q.Count;
  Q.Need[8]+=1+(I==2||I==5)+T/2;
  Q.Need[5]+=1+T/3;
  Q.Need[4]+=1+(I==2)+T/3;
  Q.XP+=55+20*T;
 }
 const bool LowLevel=Sheet.Level<Floors[T],LowRank=TradeLevel(Sheet.Trades[5])<Q.Gate;
 if(LowLevel&&LowRank)Q.Block=FString::Printf(TEXT("Reach level %d and Smithing rank %d."),Floors[T],Q.Gate);
 else if(LowLevel)Q.Block=FString::Printf(TEXT("Reach character level %d."),Floors[T]);
 else if(LowRank)Q.Block=FString::Printf(TEXT("Reach Smithing rank %d. Smelt ore to train."),Q.Gate);
 else if(!Q.Count)Q.Block=TEXT("Select a piece or choose a set.");
 else if(Units.IsEmpty()||Units[0].Dead()||AtSea||Flying||CampActive())Q.Block=TEXT("Return to land in solo play to forge.");
 else{
  const int Town=Trial?-1:GuildNear(5);
  if(!Trial&&(!Sites.IsValidIndex(Town)||V::Dist(Units[0].Feet(),Sites[Town].At)>=5500))
   Q.Block=TEXT("Forge at a settlement or harbor.");
  else if(Sheet.Cargo[4]<Q.Need[4]||Sheet.Cargo[5]<Q.Need[5]||Sheet.Cargo[8]<Q.Need[8])
   Q.Block=TEXT("Gather the missing supplies first.");
  else if(!Sheet.Fits({{4,-Q.Need[4]},{5,-Q.Need[5]},{8,-Q.Need[8]}},Q.Count))
   Q.Block=TEXT("Make room in your pack or select fewer pieces.");
 }
 return Q;
}

void FRoadGame::SmithButton(int Id){
 if(CampActive())return;
 if(Id==9699&&(Menu==Guild||Menu==Market)){
  SmithReturn=Menu;SmithShop=Shop;
  SmithTier=RegionAt(Sheet.Level);SmithStyle=Sheet.Style();SmithFamily=Gear::PreferredArmor(SmithStyle);
  SmithFocus=5;SmithMask=1<<5;SmithAffix=1;SmithNote.Empty();
  SetPage(Smithy);return;
 }
 if(Menu!=Smithy)return;
 SmithNote.Empty();
 if(Id>=9700&&Id<=9706)SmithTier=Id-9700;
 else if(Id>=9710&&Id<=9712){SmithFamily=Id-9710;if(SmithFocus==5)SmithFocus=2;}
 else if(Id>=9720&&Id<=9726){SmithStyle=Id-9720;SmithFocus=5;}
 else if(Id>=9730&&Id<=9735){SmithFocus=Id-9730;SmithMask^=1<<SmithFocus;}
 else if(Id==9740){SmithMask=31;SmithFocus=2;}
 else if(Id==9741)SmithMask=63;
 else if(Id==9742)SmithMask=0;
 else if(Id==9744){SetPage(SmithReturn);if(Menu==Market)Shop=SmithShop;}
 else if(Id==9745)SetPage(Bag);
 else if(Id>=9751&&Id<=9754)SmithAffix=Id-9750;
 else if(Id==9755&&Trial){
  const auto Q=SmithQuote();
  if(!Sheet.Fits({{4,FMath::Max(0,Q.Need[4]-Sheet.Cargo[4])},{5,FMath::Max(0,Q.Need[5]-Sheet.Cargo[5])},
                  {8,FMath::Max(0,Q.Need[8]-Sheet.Cargo[8])}})){
   SmithNote=TEXT("Free space for trial materials first.");return;
  }
  for(int I:{4,5,8})Sheet.Cargo[I]=FMath::Max(Sheet.Cargo[I],Q.Need[I]);
  Sheet.Trades[5]=FMath::Max(Sheet.Trades[5],TradeGate(Q.Gate));
  SmithNote=TEXT("Trial supplies ready. Character level unchanged.");
 }else if(Id==9743){
  // Re-quote on commit so no stale hover, tier or bag state is trusted.
  const auto Q=SmithQuote();
  if(!Q.Block.IsEmpty())return;
  for(int I:{4,5,8})Sheet.Cargo[I]-=Q.Need[I];
  Selected=Sheet.Items.Num();PackPage=Selected/50;GuildItem=-1;
  for(int I=0;I<6;++I)if(SmithMask&(1<<I))Sheet.Items.Add(Q.Pieces[I]);
  const int Before=Sheet.Trades[5];
  GuildGain(5,Q.XP);
  SmithNote=FString::Printf(TEXT("Forged %d %s   ·   +%d Smithing XP   ·   Pack %d"),Q.Count,
    Q.Count==1?TEXT("piece"):TEXT("pieces"),Sheet.Trades[5]-Before,PackPage+1);
  SmithMask=0;
  Save(false);Sound(TEXT("club"),.4f);
 }
}
