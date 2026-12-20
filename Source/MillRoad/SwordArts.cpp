#include "Road.h"
using namespace Road;

void FRoadGame::SwordButton(int Id){
 if(BrowseStyle!=0||MonkPage)return;
 if(Id==9830){SwordPanel=0;Buttons.Reset();return;}
 if(Id==9831||Id==9832){
  if(!Sheet.OwnsSword(Id==9832))return;
  CancelDrag();FinishCapture();PickingArt=BindSlot=-1;KeyFeedback.Empty();
  SwordPanel=Id-9830;Buttons.Reset();return;
 }
 if(!SwordPanel||Id<9833||Id>9835)return;
 const bool Frost= SwordPanel==2;
 if(!(Frost?Sheet.FrostBlade():Sheet.AshBlade()))return;
 if(Cool[SwordSlot(Id-9833)]>0){KeyFeedback=TEXT("Wait for this skill to recover before switching.");return;}
 KeyFeedback.Reset();
 Sheet.SwordDisabled[int(Frost)]^=1<<(Id-9833);
 Buttons.Reset();Save(false);
}

void FRoadGame::SwordAttack(int Index){
 const StaffArt& Move=SwordArt(Sheet.FrostBlade(),Index);
 const int Slot=SwordSlot(Index);
 if(Cool[Slot]>0||Mana<Move.Cost)return;
 auto& P=Units[0];
 Mana-=Move.Cost;
 Cool[Slot]=Move.Delay*FMath::Max(.35f,1-Sheet.Mod(2)-.05f*Sheet.Perk(1));
 SwordCast=Index;Credited=Guard=GuidedBranch=BranchMove=false;
 SweepHits.Reset();DashFoe.Reset();TravelAim={};DashPower=0;
 Beats=Combo=0;Next=Prime=-1;Buffer=QueuedDraw=P.Charge=0;
 P.LastSwing=Time;P.SwingCarry=1;
 // Sample the existing greatsword cuts for the sweep, ground strike and
 // finisher. These casts own their hit sets and have no regular art proc.
 constexpr int Cuts[]={3,7,9};
 P.Variant=Index;P.Skill=BranchArt=Cuts[Index];
 P.Yaw=Locked>0&&Units.IsValidIndex(Locked)&&!Units[Locked].Dead()?
  (Units[Locked].Feet()-P.Feet()).Rotation().Yaw:Yaw;
 Target=P.Feet()+Dir(P.Yaw)*420;
 P.Start(Strike,Move.Duration,Move.Duration*Move.Contact);
 Sound(TEXT("cut"),.52f);
}

void FRoadGame::SwordImpact(){
 if(Beats||SwordCast<0||SwordCast>=3||(!Sheet.AshBlade()&&!Sheet.FrostBlade()))return;
 OnImpact();++Beats;
 const bool Frost=Sheet.FrostBlade();
 const auto& P=Units[0];
 const V From=P.Feet(),Facing=Dir(P.Yaw);
 SwordOrigin=From;CastYaw=P.Yaw;SwordEcho=SwordCast;SwordFlash=.58f;
 const float Base=Sheet.Damage();
 for(int I=1;I<Units.Num();++I){
  auto& E=Units[I];
  if(E.Dead()||E.Body->IsHidden()||(E.Wild()&&!E.Aggro))continue;
  const V Gap=E.Feet()-From;
  const double Reach=SwordCast==0?800.:SwordCast==1?435.:368.;
  if(Gap.SizeSquared2D()>FMath::Square(Reach+38*E.Size())||FMath::Abs(Gap.Z)>180*E.Size()||
     !Visible(From+Up*98,E.Feet()+Up*84))continue;
  const float FacingDot=Flat(Gap).GetSafeNormal()|Facing;
  float Scale=1;
  if(SwordCast==0){
   if(Frost){
    bool InLane=false;
    for(int Lane=-1;Lane<=1;++Lane){
     const V Axis=Dir(P.Yaw+Lane*24.f);
     if((Gap|Axis)>0&&FMath::Abs(Gap|(Up^Axis))<=51+32*E.Size()){InLane=true;break;}
    }
    if(!InLane)continue;
    E.Slow=FMath::Max(E.Slow,4.f);Scale=1.38f;
   }else{
    if(FacingDot<.742f)continue;
    E.SunPower=Base*.17f;E.SunBurn=3.f;Scale=1.10f;
   }
  }else if(SwordCast==1){
   if(Frost){E.Slow=FMath::Max(E.Slow,3.f);E.IceRoot=2.f;}
   Scale=1.24f;
  }else{
   if(FacingDot<-.15f)continue;
   Scale=1.96f;
   if(Frost){
    if(E.Slow>0){Scale*=2;E.Slow=E.IceRoot=0;}
   }else if(E.HP<.4f*E.Max){
    Scale*=1.5f;
    auto& HeroUnit=Units[0];
    HeroUnit.HP=FMath::Min(HeroUnit.Max,HeroUnit.HP+.08f*HeroUnit.Max);
   }
  }
  SweepHits.Add(I);
  const float Before=E.HP;
  Hit(I,Base*Scale,Gap,SwordCast==2?770.f:135.f);
  // Bellbreaker can consume a previous opening. Its own opening is for
  // the next blow, and must not carry over when a practice post refills.
  if(!Frost&&SwordCast==1&&!E.Dead()&&E.HP<Before)E.Exposed=FMath::Max(E.Exposed,4.f);
 }
 Burst(From+Up*58+Facing*75,Ink(Frost?"99edff":"ff903c"),23,286);
 Sound(Frost?TEXT("ice"):SwordCast==1?TEXT("thunder"):TEXT("crack"),.53f);
}
