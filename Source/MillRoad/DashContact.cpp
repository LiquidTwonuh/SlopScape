#include "Road.h"

using namespace Road;

// Intersect the unaltered travel segment with the first pair of touching
// capsules. An oblique approach must stop at the chord, not center-to-center
// distance. The movement component still sweeps against walls and terrain.
AMillWalker* FRoadGame::ClipDash(V From,V& Delta)const{
 const double Length=Delta.Size2D();
 if(Length<.001)return nullptr;
 const V Axis=Flat(Delta)/Length;
 const auto* HeroCapsule=Units[0].Body->GetCapsuleComponent();
 const double Radius=HeroCapsule->GetScaledCapsuleRadius();
 const double Half=HeroCapsule->GetScaledCapsuleHalfHeight();
 double First=Length;
 AMillWalker* Victim=nullptr;
 for(int I=1;I<Units.Num();++I){
  const Unit& E=Units[I];
  if(E.Dead()||E.HP<=0||(E.Wild()&&!E.Aggro)||!IsValid(E.Body)||E.Body->IsHidden())continue;
  const V Offset=E.Body->GetActorLocation()-From;
  const double Along=Offset|Axis;
  if(Along<=0||Along>First+Radius+200.)continue;
  const auto* Other=E.Body->GetCapsuleComponent();
  const double OtherRadius=Other->GetScaledCapsuleRadius();
  const double OtherHalf=Other->GetScaledCapsuleHalfHeight();
  // The closest points on the two vertical spines may lie at their ends.
  const double Gap=FMath::Max(0.,FMath::Abs(Offset.Z-Half)-(Half-Radius)-(OtherHalf-OtherRadius));
  const double Chord=FMath::Square(Radius+OtherRadius)-Gap*Gap-(Offset.SizeSquared2D()-Along*Along);
  if(Chord<=0)continue;
  const double Entry=FMath::Max(0.,Along-FMath::Sqrt(Chord));
  if(Entry>First||!Visible(From+Up*80,E.Feet()+Up*76))continue;
  First=Entry;Victim=E.Body;
 }
 if(Victim)Delta=Axis*FMath::Max(0.,First-9.);
 return Victim;
}

// Both an on-beat strike and the last physical step of a fast rush use the
// same damage, riders and once-per-beat hit set. Never replay the animation,
// cast, healing or mana cost just to complete the final few centimetres.
void FRoadGame::DashStrike(int I,int Code,V Delta){
 Unit& E=Units[I];
 float Power=DashPower;
 if(Code==29&&E.Slow>0)Power*=1.5f;
 if(Code==37){E.Poison=4;E.Venom=FMath::Min(5,E.Venom+1);}
 if(Code==17||Code==54)Stamina=FMath::Min(Sheet.Stamina(),Stamina+(Code==17?6:12));
 if(Code==0&&SweepHits.IsEmpty()){Stamina=FMath::Min(Sheet.Stamina(),Stamina+12);Sound(TEXT("club"),.52f);}
 if(Code==14)E.Exposed=2.3f;
 if(Code==28)E.Slow=4.f;
 const float Force=(Code==17||Code==37)?(Beats<2?65.f:125.f):Code==14?980.f:646.f;
 SweepHits.Add(I);
 Hit(I,Power,Delta,Force);
}

void FRoadGame::DashFollow(int Code){
 // A hasted lunge can cross its damage frame one movement tick before
 // arriving. Only allow its original contact within actual touch distance.
 // Bow moves own their projectile and never set DashPower.
 if(!DashFoe.IsValid()||DashPower<=0)return;
 const int I=Units.IndexOfByPredicate([this](const Unit& E){return E.Body==DashFoe.Get();});
 if(I<=0||SweepHits.Contains(I))return;
 const Unit& E=Units[I];
 if(E.Dead()||(E.Wild()&&!E.Aggro)||E.Body->IsHidden())return;
 const V From=Units[0].Feet(),Delta=E.Feet()-From;
 // A normal retreat still attacks ahead. A player who explicitly aimed
 // that move forward can arrive at their target after the outgoing strike.
 if((Code==4||Code==28)&&(Flat(Delta).GetSafeNormal()|Dir(Units[0].Yaw))<(Code==28?.58:.04))return;
 const double Reach=Units[0].Body->GetCapsuleComponent()->GetScaledCapsuleRadius()
  +E.Body->GetCapsuleComponent()->GetScaledCapsuleRadius()+32.;
 if(Delta.SizeSquared2D()>Reach*Reach||FMath::Abs(Delta.Z)>145||!Visible(From+Up*90,E.Feet()+Up*89))return;
 DashStrike(I,Code,Delta);
}
