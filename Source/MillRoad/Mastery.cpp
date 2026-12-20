#include "Road.h"
using namespace Road;

void FRoadGame::CreditXP(XPKind Kind,int Id,int Amount){
 if(Amount<=0||!Video.XPDrops||CampActive())return;
 // One live total per discipline. Reset only its inactivity clock,
 // preserving the lane and the fade-in when another award arrives.
 for(auto& Drop:XPRows)if(Drop.Id==Id&&Drop.Kind==Kind){
  Drop.Amount+=Amount;Drop.Flash=1.f;Drop.Age=0;return;
 }
 XPRows.Add(FXPDrop{Kind,Id,Amount});
}

void FRoadGame::AgeXP(float D){
 if(!Video.XPDrops||CampActive()||TitleVisible()||Flying){XPRows.Reset();return;}
 if(Menu!=Play)return;
 bool Occupied[FXPDrop::Lanes]={};
 for(auto& Drop:XPRows){
  if(Drop.Lane<0)continue;
  Drop.Age+=D;Drop.Visible+=D;
  Drop.Flash=FMath::Max(0.f,Drop.Flash-D*4.f);
  if(Drop.Age<FXPDrop::Life)Occupied[Drop.Lane]=true;
 }
 XPRows.RemoveAll([](const FXPDrop& Drop){return Drop.Age>=FXPDrop::Life;});
 // Queue extra disciplines without displacing a running total.
 for(auto& Drop:XPRows)if(Drop.Lane<0){
  for(int I=0;I<FXPDrop::Lanes;++I)if(!Occupied[I]){
   Drop.Lane=I;Occupied[I]=true;break;
  }
 }
}

void FRoadGame::TrainWeapon(int Family,int Amount){
 if(Family<0||Family>Hero::MonkFamily||Amount<1||(Family==7&&!Sheet.Shields()))return;
 if(Family==Hero::MonkFamily&&(!Sheet.MonkKnown()||!Sheet.MonkStaff()))return;
 int& XP=Sheet.PracticeXP(Family);
 int OldRank=Sheet.RankOf(Family);
 if(OldRank>=99)return;
 const int Before=Sheet.Practice(Family);
 XP=Before+FMath::Min(Amount,Hero::PracticeAt(99)-Before);
 CreditXP(XPKind::Weapon,Family,XP-Before);
 if(Sheet.RankOf(Family)>OldRank){
  if(Family<7&&!PreviewAll()){
   int Learned=0;
   for(int I=2;I<20;++I)if(ArtRank(Family,I)>OldRank&&Sheet.Unlocked(Family,I))++Learned;
   if(Learned)Notice(FString::Printf(TEXT("%s    /    Rank %d"),Families[Family],Sheet.RankOf(Family)),
    FString::Printf(TEXT("%d abilities unlocked    /    %s to equip"),Learned,*KeyText(36)),3);
  }
  Sparks.Add({Units[0].Feet()+Up*236,Up*48,Ink("fbe1a6"),1.14f,20,
   FString(Families[Family])+TEXT("   ")+FString::FromInt(Sheet.RankOf(Family))});
  Sound(TEXT("point"),.33f);
 }
}

void FRoadGame::ModifyHit(int Index,float& Damage,bool& Crit){
 // Give partial credit to damage over time and summoned allies. Hitting
 // tougher targets grows a discipline faster. Exploration grants no practice.
 auto& P=Units[0];auto& E=Units[Index];int St=Sheet.Style();
 int PracticeXP=8+FMath::Clamp(E.Level,1,99)+(E.Boss()||E.Hunt>=0?6:0);
 TrainWeapon(Sheet.EquippedFamily(),TickDamage?FMath::Max(1,PracticeXP/6):PracticeXP);
 if(TickDamage)return;
 auto Knows=[&](int I){return Sheet.Has(I);};
 auto Recover=[&](float Val){Mana=FMath::Min(100.f,Mana+Val);};
 switch(St){
 case 0:
  if(Sheet.MonkStaff())break;
  if(Knows(1)&&P.Skill==1)Stamina=FMath::Min(Sheet.Stamina(),Stamina+8);
  if(Knows(3)&&P.Variant==2&&P.Skill<0)Crit=true;
  if(Knows(4)&&E.HP<E.Max*.4f)Damage*=1.45;
  if(Knows(5)&&P.Skill==0)E.Exposed=2;
  else if(Knows(5)&&E.Exposed>0){Damage*=1.65;E.Exposed=0;}
  break;
 case 1:
  if(Counter>0&&Knows(3))Damage*=1.5;
  if(Counter>0&&Knows(5))Crit=true;
  break;
 case 2:
  if(Knows(1)&&E.Slow>0&&P.Skill==2)Damage*=1.5;
  if(Knows(2)&&P.Skill==1)Brand=6;
  if(Knows(3)&&E.Slow>0&&P.Skill==5)Damage*=1.35;
  if(Brand>0&&(P.Skill==0||P.Skill==2)){
   Damage*=1.6;Brand=0;
   if(Knows(4))Recover(25);
   if(Knows(5))Crit=true;
  }
  break;
 case 3:
  if(Knows(1)){
   E.Poison=3;
   E.Venom=FMath::Max(E.Venom,FMath::Min(E.Venom+1,Knows(3)?5:3));
  }
  if(Knows(2)&&((E.Feet()-P.Feet())|Dir(E.Yaw))>0)Damage*=1.6;
  if(Knows(4)&&AfterRoll>0)Damage*=1.35;
  if(Knows(5)&&E.Venom>=3&&P.Variant==2){Crit=true;P.HP=FMath::Min(P.Max,P.HP+8);}
  break;
 case 4:
  if(P.Charge>=.95f){
   if(Knows(2)&&FMath::FRand()<.25f)Crit=true;
   if(Knows(3))Damage*=1.3;
   if(Knows(4))E.Slow=3;
   if(Knows(5)&&Crit){Recover(18);for(float& T:Cool)T=FMath::Max(0.f,T-.55f);}
  }
  break;
 case 5:
  if(Knows(1)&&P.Ward>0)Damage*=1.25;
  if(Knows(3)&&Counter>0)P.HP=FMath::Min(P.Max,P.HP+.05f*P.Max);
  if(Knows(5)&&P.HP>.9*P.Max)Crit=true;
  break;
 case 6:
  if(Knows(4)&&E.Slow>0)Damage*=1.35;
  if(Knows(5)&&E.Slow>0&&P.Skill<=0)Crit=true;
  break;
 }
 RuneHit(Index,Crit);
 float Force=Crit?1.2f:(St==3?.52f:.77f);
 if(Beat>.06f||Force*13>Impulse){
  Impulse=13*Force;Beat=0;ImpulseSide=P.Variant%2?1:-1;Punch=3.3f*Force;
  ImpactPointWS=E.Feet()+Up*(E.Wolf()?72:105*E.Size());
  LightColor=Ink(Crit?"ffb456":St==2?"7fbaff":St==6?"55ffcc":"ff984d");
 }
}
void FRoadGame::OnParry(){
 TrainWeapon(7,14+Sheet.Level);
 auto& P=Units[0];Counter=1.45;
 Beat=0;Impulse=16;Punch=6;ImpulseSide=1;ImpactPointWS=P.Feet()+Up*130+Dir(P.Yaw)*77;LightColor=Ink("ffe781");
 if((Sheet.Style()==1||Sheet.Style()==5)&&Sheet.Active(2)){
  for(float& T:Cool)T=0;
  BellLeft=3;Sparks.Add({P.Feet()+Up*218,Up*46,Ink(RuneColors[2]),.85f,21,FString(RuneNames[2])});
 }
 if(Sheet.Style()==1&&Sheet.Has(4)){
  P.HP=FMath::Min(P.Max,P.HP+15);Mana=FMath::Min(100.f,Mana+20);
 }
 if(Sheet.Style()==5&&Sheet.Has(4)){P.Ward=3;P.Barrier+=P.Max*.15f;}
}
void FRoadGame::OnKill(int Index){
 auto& P=Units[0];
 if(Sheet.MonkStaff()||!Sheet.Has(2))return;
 switch(Sheet.Style()){
 case 0:P.HP=FMath::Min(P.Max,P.HP+10);break;
 case 5:case 6:Mana=FMath::Min(100.f,Mana+15);break;
 default:break;
 }
}
void FRoadGame::OnImpact(){
 auto& P=Units[0];
 if(P.Skill>=0&&P.Mode!=Channel)Punch=FMath::Max(1.2f,Punch);
}
