#include "Road.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
using namespace Road;
#include "HammerForge.inl"

float FRoadGame::AlertReach(const Unit& Foe,float Normal)const{
 if(Aura!=3)return Normal;
 const V Toward=Units[0].Feet()-Foe.Feet();
 return (Toward|Dir(Foe.Yaw))<0?SneakReach:StealthReach;
}

void FRoadGame::RevealDagger(bool Spotted){
 if(Aura!=3)return;
 Aura=-1;
 if(Spotted)Notice(TEXT("Spotted"),TEXT("Stealth ended"),.85f);
 else ToastTime=0;
}

void FRoadGame::ToggleAura(){
 if(Aura>=0){
  if(Aura==5)for(auto* ArmMesh:HammerMeshes)if(ArmMesh)ArmMesh->SetVisibility(false);
  Notice(Auras[Aura].Name,TEXT("Unique dismissed"),.9f);
  Aura=-1;HammerReady.Reset();
  Sound(TEXT("point"),.18f);
  return;
 }
 if(Sheet.Style()==3){
  const auto& P=Units[0];
  if(P.Dead()||Flying||AtSea||P.Mode!=Idle){
   Notice(TEXT("Stealth"),TEXT("Return to your feet first."),1.f);return;
  }
  // Stealth is an opener, never a free escape from a fight in progress.
  for(const Unit& Foe:Units)if(Foe.Type&&Foe.Dummy<0&&Foe.Aggro&&!Foe.Dead()&&
     !Foe.Body->IsHidden()&&V::DistSquared(P.Feet(),Foe.Feet())<2500.*2500.){
   Notice(TEXT("Stealth"),TEXT("Lose your pursuers first."),1.f);return;
  }
 }
 if(Mana<10){Notice(TEXT("Unique"),TEXT("Requires 10 mana"),1.f);return;}
 Mana-=10;
 Aura=Sheet.Style();AuraAge=AuraPulse=0;
 HammerReady.Reset();
 if(Aura==5){
  if(!HammerMeshes[0])ForgeHammers();
  for(auto& LastHit:HammerHit)LastHit=-1.f;
 }
 const auto& Info=Auras[Aura];
 Burst(Units[0].Feet()+Up*55,Ink(Info.Hue),22,245);
 Sound(Aura==5?TEXT("parry"):TEXT("point"),.38f);
 Notice(Info.Name,Info.Bonus,1.8f);
}

FVector FRoadGame::HammerHead(int Arm,float Ago)const{
 const float Age=FMath::Max(0.f,AuraAge-Ago);
 const float Angle=120*Arm+Age*209.f;
 return Units[0].Feet()+Dir(Angle)*(168+13*C(Age*3.1f+Arm*2.094f))
        +Up*(98+18*S(Age*4+Arm*2.094f));
}

void FRoadGame::AuraTick(float D){
 if(Aura<0)return;
 auto& P=Units[0];
 if(Aura!=Sheet.Style()||P.Dead()||Flying||AtSea){
  Aura=-1;HammerReady.Reset();return;
 }
 AuraAge+=D;
 if(Aura==3){
  if(P.Mode==Strike||P.Mode==Channel||P.Mode==Lunge)RevealDagger();
  return;
 }
 if(Aura==2){
  AuraPulse-=D;if(AuraPulse>0)return;
  AuraPulse=1;
  for(int I=1;I<Units.Num();++I){
   auto& E=Units[I];
   if((!E.Wild()||E.Aggro)&&!E.Dead()&&V::DistSquared(P.Feet(),E.Feet())<360*360&&Visible(P.Feet()+Up*82,E.Feet()+Up*75))
    E.Slow=FMath::Max(1.2f,E.Slow);
  }
 }
 if(Aura!=5)return;
 // The flash, the head and the contact volume share one moving point.
 // One recovery timer per target prevents several arms hitting on one frame.
 const V Heads[]={HammerHead(0),HammerHead(1),HammerHead(2)};
 TGuardValue<bool> Periodic(TickDamage,true);
 for(int I=1;I<Units.Num();++I){
  auto& E=Units[I];
  if(E.Dead()||(E.Wild()&&!E.Aggro)||V::DistSquared(E.Feet(),P.Feet())>380*380||HammerReady.FindRef(I)>AuraAge)continue;
  const V TargetBody=E.Feet()+Up*86;
  for(int Arm=0;Arm<3;++Arm){
   const V& Head=Heads[Arm];
   if(V::DistSquared(Head,TargetBody)>FMath::Square(92.+34.*E.Size()))continue;
   if(!Visible(P.Feet()+Up*85,TargetBody))break;
   HammerReady.Add(I,AuraAge+.49f);
   HammerHit[Arm]=AuraAge;
   Hit(I,Sheet.Damage()*.37f,TargetBody-P.Feet(),36);
   Burst((Head+TargetBody)*.5,Ink("ffcf55"),10,188);
   if(AuraAge>=AuraPulse){
    Sound(TEXT("club"),.24f);Sound(TEXT("point"),.095f);
    AuraPulse=AuraAge+.30f;
   }
   break;
  }
 }
}

void FRoadGame::HolyGround(V Center,int Code,float Damage,float Life){
 // Each rite owns one seal. Recasting relocates just that rite.
 Storms.RemoveAll([&](const Weather& F){return F.Seal==Code;});
 Center=Ground(Center);
 Weather F{Center,Damage,Life,0,5,5,Code,{}};
 // Cache four radial samples per spoke once at impact, including slopes.
 F.Heights.Reserve(48*4);
 for(int I=0;I<48;++I){
  const V Ray=Dir(7.5f*I);
  for(int J=1;J<=4;++J)
   F.Heights.Add(Ground(Center+Ray*(112.5*J)).Z-Center.Z);
 }
 Storms.Add(MoveTemp(F));
 Burst(Center+Up*30,Ink("ffd959"),32,380);
 if(Code!=56)Sound(TEXT("shield"),.35f);
}

bool FRoadGame::InSeal(int Code)const{
 for(const auto& F:Storms)if(F.Seal==Code&&F.Life>0&&V::DistSquared(Units[0].Feet(),F.Center)<=450*450)
  return Visible(F.Center+Up*45,Units[0].Feet()+Up*78);
 return false;
}
