#include "Road.h"
using namespace Road;
void FRoadGame::RuneTick(float D){
 auto& P=Units[0];
 if(P.Dead()||Flying){Chain=0;EchoKey=-1;Ripples.Reset();return;}
 ChainLeft-=D;EchoLeft-=D;VolleyLeft-=D;FaultLeft-=D;BellLeft-=D;Frenzy-=D;LinkWait-=D;
 if(ChainLeft<=0)Chain=0;
 if(EchoLeft<=0)EchoKey=-1;
 for(int I=Ripples.Num()-1;I>=0;I--){
  auto& R=Ripples[I];
  if((R.Left-=D)>0)continue;
  TGuardValue<bool> Suppress(TickDamage,true);
  Area(R.Spot,R.Radius,R.Power,R.Kind);
  Ripples.RemoveAtSwap(I);
 }
}
void FRoadGame::RuneHit(int Index,bool Critical){
 auto& P=Units[0];auto& Victim=Units[Index];
 int St=Sheet.Style();
 auto Cue=[&](int Id){
  Sparks.Add({P.Feet()+Up*218,Up*42,Ink(RuneColors[Id]),.85f,21,FString(RuneNames[Id])});
  Sound(TEXT("point"),.22f);
 };
 if(Sheet.Active(6)&&Critical&&Frenzy<=0&&++Stacks>=3){Stacks=0;Frenzy=3;Cue(6);}
 if(!Sheet.Mage()&&St!=4){
  if(BellLeft>0){
   BellLeft=0;Ripples.Add({P.Feet(),450,Sheet.Damage()*1.2f,.055f,5});
  }
  if(Critical&&Sheet.Active(1)&&FaultLeft<=0){
   FaultLeft=.42;Ripples.Add({Victim.Feet(),335,Sheet.Damage()*.8f,.3f,0});Cue(1);
  }
 }
 if(St==2&&Sheet.Active(3)&&Victim.Slow>0&&(P.Skill==0||P.Skill==2||P.Skill<0)){
  Victim.Slow=0;Mana=FMath::Min(100.f,Mana+14);
  Ripples.Add({Victim.Feet(),330,Sheet.Damage()*.85f,.09f,1});Cue(3);
 }
 if(St==4&&Sheet.Active(5)&&P.Charge>.95f&&!ShootingVolley&&P.Skill<0&&VolleyLeft<=0){
  VolleyLeft=6;Cue(5);
 }
 if(Credited||LinkWait>0)return;
 Credited=true;LinkWait=.12f;Chain++;ChainLeft=1.5f;
 constexpr int TravelKey[]={0,0,7,2,7,4,6};
 if(!Repeating&&Sheet.Active(4)&&P.Mode==Lunge&&P.Skill==TravelKey[St]){
  EchoKey=P.Skill;EchoLeft=2.25;Cue(4);
 }
 if(Chain>1){
  float Relief=.18f+.055f*FMath::Min(6,Chain);
  for(float& T:Cool)T=FMath::Max(T-Relief,0.f);
  if(St==2&&Blink.Count<Blink.Max)AdvanceBlink(Relief);
  if(Chain%3==0){
   if(Sheet.Mage())Mana=FMath::Min(100.f,Mana+9);
   else Stamina=FMath::Min(Sheet.Stamina(),Stamina+8);
  }
 }
}
