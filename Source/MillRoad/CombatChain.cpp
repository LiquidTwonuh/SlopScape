#include "Road.h"
using namespace Road;

void FRoadGame::ChainTick(float D){
 if(Units[0].Dead()||Flying){Chain=0;Ripples.Reset();return;}
 ChainLeft-=D;Frenzy-=D;LinkWait-=D;
 if(ChainLeft<=0)Chain=0;
 // Delayed strikes from legendary weapons cannot advance a hit chain.
 for(int I=Ripples.Num()-1;I>=0;I--){
  auto& R=Ripples[I];
  if((R.Left-=D)>0)continue;
  TGuardValue<bool> Suppress(TickDamage,true);
  Area(R.Spot,R.Radius,R.Power,R.Kind);
  Ripples.RemoveAtSwap(I);
 }
}

void FRoadGame::ChainHit(){
 if(Credited||LinkWait>0)return;
 Credited=true;LinkWait=.12f;Chain++;ChainLeft=1.5f;
 if(Chain>1){
  float Relief=.18f+.055f*FMath::Min(6,Chain);
  for(float& T:Cool)T=FMath::Max(T-Relief,0.f);
  if(Sheet.Style()==2&&Blink.Count<Blink.Max)AdvanceBlink(Relief);
  if(Chain%3==0){
   if(Sheet.Mage())Mana=FMath::Min(100.f,Mana+9);
   else Stamina=FMath::Min(Sheet.Stamina(),Stamina+8);
  }
 }
}
