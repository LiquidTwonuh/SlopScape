#include "Road.h"
using namespace Road;

// Rest pivots follow Tools/copperwild.py in forward/right/up centimeters.
// Rotate around the joint, then place it on its animated parent. All motion
// here is visual, so neither takeoff nor knockdown moves the collision body.
void FRoadGame::WildPose(Road::Unit& U,float D)
{
 if(!U.Body) return;
 const int Kind=U.ModelId;
 const bool Bear=Kind==65;
 const float Speed=Sat(U.Move);
 const bool BirdFlying=Kind==66 && U.Variant==3;
 const bool Feeding=(Kind==64 || Kind==65) && U.Variant==1;
 const float TargetPose=BirdFlying?1.f:(Feeding?1.f-Speed:0.f);
 U.WildPoseBlend+=(TargetPose-U.WildPoseBlend)*(1-FMath::Exp(-D*(BirdFlying?18.f:(Feeding?3.f:8.f))));
 const float Fold=Ease(U.WildPoseBlend);
 const float Knock=U.Dead()?Ease(U.Alpha()*1.6f):0.f;
 const float WalkRate=(Bear?4.4f:5.1f)+Speed*(Bear?9.f:12.4f);
 const float Rate=Kind==68?8+11*Speed:Kind==66?4+29*Fold:Kind==67?3+19*Speed:
                  FMath::Lerp(2.f,WalkRate,Ease(Speed*11));
 U.Phase+=D*Rate*(1-Knock);
 const float T=U.Phase;
 const float Flinch=U.Mode==Reel?S(PI*U.Alpha()):Sat(U.React*5);
 const bool Striking=U.Mode==Strike;
 const float Peak=U.Impact>0?FMath::Clamp(U.Impact/U.Duration,.25f,.83f):.55f;
 const float Progress=Striking?U.Alpha():0;
 const float Release=Ease((Progress-Peak+.19f)/.19f);
 const float Recover=Ease((Progress-Peak)/(1-Peak));
 const float Windup=Ease(Progress/(Peak-.14f))*(1-Release);
 const float StrikePower=Release*(1-Recover);
 const float Antic=U.Variant==2?1.f:0.f;
 const double Size=U.WildScale;
 const V Origin=U.Feet();
 const FQuat Heading=FRotator(0,U.Yaw,0).Quaternion();
 auto Q=[](double P,double Y=0,double R=0){return FRotator(P,Y,R).Quaternion();};
 auto Place=[&](int ArtPart,V Pivot,V At,FQuat Rot,double Mult=1.){
  if(!U.Mesh[ArtPart])return;
  const FQuat WorldRot=Heading*Rot;
  const V Offset=Heading.RotateVector(At*Size)-WorldRot.RotateVector(Pivot*(Size*Mult));
  U.Mesh[ArtPart]->SetWorldTransform(FTransform(WorldRot,Origin+Offset,V(Size*Mult)));
 };
 U.Posed=true;

 if(Kind==68){
  const FQuat Swim=Q(U.Aim.Z+2*S(T*.42f),6*S(T),5*C(T));
  const V Hinge(-17,0,0);
  Place(0,V::ZeroVector,V::ZeroVector,Swim);
  Place(1,Hinge,Swim.RotateVector(Hinge),Swim*Q(0,(17+13*Speed)*S(T-1.35f)));
  return;
 }
 if(Kind==66){
  const float Peck=U.Variant==1?FMath::Pow(FMath::Max(0.f,S(T*1.8f)),4.f):0.f;
  const float Hop=FMath::Max(0.f,S(T*3))*Speed*(1-Fold);
  const V Pivot(0,0,17),Torso(0,0,17+7*Hop+1.7*Fold*C(T)-3*Peck-9*Knock);
  const FQuat BodyRot=Q(-45*Peck+5*Antic+2*S(T),0,83*Knock);
  auto WingRoot=[&](V A){return Torso+BodyRot.RotateVector(A-Pivot);};
  const V Head(7,0,22),Tail(-9,0,18),Feet(0,0,10);
  Place(0,Pivot,Torso,BodyRot);
  Place(1,Head,WingRoot(Head),BodyRot*Q(-34*Peck+5*S(T*.63f),22*S(T*.69f)*(1-Fold)));
  for(int I=0;I<2;++I){
   const int Side=I?1:-1;
   const V Shoulder(4,6*Side,19);
   const FQuat Closed=Q(9,Side*84,Side*17);
   const FQuat Open=Q(-4,Side*(14+11*C(T)),Side*(58*S(T)-11));
   Place(2+I,Shoulder,WingRoot(Shoulder),BodyRot*FQuat::Slerp(Closed,Open,Fold),.6+.4*Fold);
  }
  Place(4,Tail,WingRoot(Tail),BodyRot*Q(12*Peck+5*C(T-1),4*S(.87f*T)));
  Place(5,Feet,Feet+(WingRoot(Feet)-Feet)*FMath::Max3(Fold,Hop,Knock),Q(-69*Fold-21*Hop,0,81*Knock));
  return;
 }
 if(Kind==67){
  const V Pivot(0,0,21),Center(11*StrikePower-4*Windup,1.4*S(T)*Speed,21+Windup*4+Speed*C(2*T)-6*Knock);
  const FQuat Shell=Q(11*Windup-6*StrikePower+14*Flinch,3*Speed*S(T),3*Speed*C(T)+177*Knock);
  auto Socket=[&](V A){return Center+Shell.RotateVector(A-Pivot);};
  Place(0,Pivot,Center,Shell);
  for(int I=0;I<2;++I){
   const int Side=I?1:-1;
   for(int J=0;J<3;++J){
    const float LegWave=T+J*2.3f+I*PI;
    const V Hip(-14+J*11,19*Side,17);
    const float Step=Speed*FMath::Max(0.f,C(LegWave));
    Place(1+I*3+J,Hip,Socket(Hip),Shell*Q(0,Side*17*Speed*S(LegWave),Side*(-15*Step+20*Knock)));
   }
   const int K=7+3*I;
   const V Arm(11,20*Side,20),Wrist(37,33*Side,26),Jaw(46,31*Side,25);
   const FQuat Reach=Shell*Q(24*Windup+4*S(T+I),Side*(16*Windup-31*StrikePower));
   const FQuat PincerRot=Shell*Q(5*C(T+I)-6*Windup,Side*(-18*StrikePower-8*Antic));
   const V Hand=Socket(Arm)+Reach.RotateVector(Wrist-Arm);
   Place(K,Arm,Socket(Arm),Reach);
   Place(K+1,Wrist,Hand,PincerRot);
   Place(K+2,Jaw,Hand+PincerRot.RotateVector(Jaw-Wrist),PincerRot*Q(3*S(T+I)-29*Windup+16*StrikePower));
  }
  return;
 }

 // Deer and bear feet are solved in ground space, with a diagonal trot
 // giving way to paired bounds and a suspended phase at running speed.
 const float Gait=(.35f*Ease(Speed*9.f)+.65f*Speed)*(1-Knock);
 const float Bound=Ease((Speed-.45f)*2.f);
 const float Bob=Gait*((Bear?2:3)*C(T*2)+Bound*(Bear?3:6)*S(T));
 const V Rest(0,0,Bear?80:84);
 const V Torso=Rest+V(13*StrikePower-8*Windup-6*Flinch,2*Gait*S(T),
                      .9*S(.87f*T)+Bob-2*Gait-4*Fold+17*Windup-Knock*(Bear?38:63));
 const FQuat Spine=Q(3.2*Bound*Gait*C(T)+18*Windup-6*StrikePower+8*Flinch-4*Fold,
                      2.7*Gait*S(T)+12*Windup-7*StrikePower,2.8*Gait*C(T)+87*Knock);
 auto Anchor=[&](V A){return Torso+Spine.RotateVector(A-Rest);};
 Place(0,Rest,Torso,Spine);
 const V Neck=Bear?V(44,0,96):V(40,0,91);
 const V Poll=Bear?V(75,0,100):V(71,0,137);
 const V Tail=Bear?V(-87,0,86):V(-65,0,94);
 const FQuat N=Spine*Q((Bear?-32:-103)*Fold+8*Antic+2*C(T-.4f)-7*Gait-15*Knock,
                         4*S(.4f*T)-7*Windup);
 const FQuat H=Spine*Q((Bear?-32:-64)*Fold+6*Antic+3*S(T-.86f)-8*Gait-18*StrikePower,
                         (10-6*Gait)*S(.4f*T)+12*Flinch,5*S(T*.72f));
 Place(1,Neck,Anchor(Neck),N);
 Place(2,Poll,Anchor(Neck)+N.RotateVector(Poll-Neck),H);
 Place(3,Tail,Anchor(Tail),Spine*Q(-22*Gait+5*S(T+.8f),13*C(T*.82f)));
 for(int I=0;I<4;++I){
  const bool Fore=I<2;
  const int Side=I%2?1:-1;
  const int J=4+I*3;
  const double Y=Side*(Bear?29:14);
  const V Hip(Bear?(Fore?45:-58):(Fore?41:-48),Y,Bear?89:80);
  const V Knee(Bear?(Fore?30:-66):(Fore?36:-59),Y,43);
  const V Foot(Bear?(Fore?48:-58):(Fore?44:-52),Y,Bear?12:8);
  // As the gait accelerates the rear feet move from four separate
  // contacts to diagonal pairs. In a bound both forelegs lead together.
  const float Diagonal=Ease((Speed-.13f)*3.4f);
  const float Cycle=T+(Fore?0:PI*(.52f+.48f*Diagonal))+(Side>0?PI-2.45f*Bound:0);
  const float Fraction=FMath::Frac(Cycle/(2.f*PI));
  const float Contact=.54f-(Bear?.21f:.28f)*Bound;
  const float Swing=Sat(Fraction/(1-Contact));
  const float Lift=FMath::Square(S(PI*Swing))*Gait;
  // During stance, subtract expected travel linearly. Curl the hoof
  // during swing and match the stance velocity at both endpoints.
  const float Stride=FMath::Min(Bear?34.f:39.f,Speed*(Bear?416.f:785.f)*PI*Contact/Rate);
  const float ReachX=Stride*((2.f*(Ease(Swing)-Fraction))/Contact-1);
  V Goal=Foot+V(ReachX,Side*3*Lift,(Bear?14:22)*Lift);
  double ToeBend=-48*Lift*(1-Swing);
  if(Bear&&Fore){
   if(Side>0){
    // Lift the heavy paw, rake across the muzzle, follow through low.
    Goal+=(V(65,84,141)-Foot)*Windup+(V(122,-9,65)-Foot)*StrikePower;
    Goal.Z=FMath::Max(Foot.Z,Goal.Z-28*S(PI*Recover));
    ToeBend+=31*Windup-18*StrikePower;
   }else{
    Goal+=V(8,-5,40)*Windup+V(10,0,0)*StrikePower;
   }
  }
  Goal+=(Anchor(Foot)+V(Fore?15:-9,0,0)-Goal)*Knock;
  const V Base=Anchor(Hip);
  // Two-bone solve. The pole points towards the elbow or hock. Clamp the
  // ankle instead of stretching limbs during the aerial part of a bound.
  const double A=(Knee-Hip).Size(), B=(Foot-Knee).Size();
  V Axis=Goal-Base;
  const double Reach=FMath::Clamp(Axis.Size(),FMath::Abs(A-B)+.01,A+B-.01);
  Axis.Normalize();
  const double Along=(A*A+Reach*Reach-B*B)/(2*Reach);
  const V Pole=V::VectorPlaneProject(Spine.RotateVector(V(-1,.11*Side,0)),Axis).GetSafeNormal();
  const V Joint=Base+Axis*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
  const V FootTip=Base+Axis*Reach;
  Place(J,Hip,Base,FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Joint-Base).GetSafeNormal()));
  Place(J+1,Knee,Joint,FQuat::FindBetweenNormals((Foot-Knee).GetSafeNormal(),(FootTip-Joint).GetSafeNormal()));
  Place(J+2,Foot,FootTip,Q(ToeBend,3*Side,87*Knock));
 }
}
