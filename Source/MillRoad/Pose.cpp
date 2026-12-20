#include "ProceduralMeshComponent.h"
#include "Road.h"
#include "WorldPaint.h"
#include "CycloneMotion.h"
using namespace Road;

namespace {
V Joint(int Bone){
 static const V J[18]={{0,0,0},{0,0,95},{0,0,108},{2.3,0,156},
 {0,21.1,147.8},{-1.5,32.5,118.4},{8.2,39.4,92.6},{12.1,40.9,82.7},
 {0,-21.1,147.8},{-1.5,-32.5,118.4},{8.2,-39.4,92.6},{12.1,-40.9,82.7},
 {0,9.8,95.1},{4.6,12.2,51.6},{0,14,10.2},{0,-9.8,95.1},{4.6,-12.2,51.6},{0,-14,10.2}};
 return J[Bone];
}
FQuat AimBone(V A,V B){return FQuat::FindBetweenNormals(A.GetSafeNormal(),B.GetSafeNormal());}
V Hinge(V Start,V End,V Pole,double A,double B){
 V Axis=End-Start;double L=FMath::Clamp(Axis.Size(),FMath::Abs(A-B)+.02,A+B-.02);Axis.Normalize();
 double X=(A*A-B*B+L*L)/(2*L);
 return Start+Axis*X+V::VectorPlaneProject(Pole,Axis).GetSafeNormal()*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
}
V Mix(V A,V B,double T){return A+(B-A)*T;}
V ArcMix(V A,V B,double T){
 return FQuat::Slerp(FQuat::Identity,AimBone(A,B),T).RotateVector(A.GetSafeNormal());
}
#include "MonkMotion.inl"
// Closed-form underdamped response. A sudden change in speed gives an impulse
// to the mass above the feet. The smaller return stroke settles in ~250 ms.
template<class T>
void SettleBody(T& Offset,T& Rate,float Dt){
 const float Attenuation=FMath::Exp(-15*Dt),Wave=S(16*Dt)/16,Cosine=C(16*Dt);
 const T Prior=Offset;
 Offset=(Prior*(Cosine+15*Wave)+Rate*Wave)*Attenuation;
 Rate=(Rate*(Cosine-15*Wave)-Prior*(481*Wave))*Attenuation;
}
// A profile is read in weapon-local action order. These offsets are
// additive on top of the contact-mapped source keys, never on the grip IK.
// Wind is the preparatory coil, release is the rotation past impact,
// lean drives the shoulders, sink compresses the stance, step sets reach.
struct ArtWeight{float Wind,Release,Lean,Sink,Step;};
constexpr ArtWeight Profiles[7][10]={
 {{},{},{21,-6,16,10,10},{16,-23,15,6,11},{-13,14,-9,5,-7},{17,-19,10,4,6},{26,-15,18,11,13},{},{18,-17,8,4,3},{-20,24,11,14,8}},
 {{16,-13,19,11,9},{-16,15,20,8,12},{16,-8,-8,4,1},{-24,23,6,3,11},{-15,14,18,5,7},{26,-21,-10,9,-11},{16,15,-14,6,1},{24,-10,20,9,12},{19,-27,18,9,8},{-10,11,-14,3,1}},
 {{13,-9,8,4,7},{-12,11,3,7,11},{17,-14,9,4,2},{8,21,-10,3,-2},{19,-18,-12,5,3},{-9,15,13,7,9},{-16,26,17,12,11},{14,-20,-7,9,-6},{-15,17,-12,4,-9},{25,-18,9,4,8}},
 {{29,-24,11,10,9},{18,-23,7,5,12},{-18,29,16,8,13},{23,-17,14,13,12},{-28,16,-9,9,-11},{16,-24,7,10,7},{-20,17,-13,6,10},{23,-27,12,9,10},{15,-12,5,9,3},{-11,17,13,10,3}},
 {{14,-6,7,5,6},{7,3,-21,5,-4},{8,-10,-12,6,-9},{9,-9,-16,11,1},{6,-8,8,14,7},{11,-7,6,7,4},{16,-14,-8,6,-6},{-5,10,6,7,9},{9,-5,11,16,10},{12,-13,9,6,8}},
 {{24,-21,19,9,10},{12,-9,24,17,9},{-16,12,-11,4,-3},{17,-23,-15,2,3},{-16,18,15,5,9},{28,-27,18,14,13},{-15,18,-7,4,1},{-12,26,8,6,3},{17,-12,-19,5,1},{22,-22,14,7,7}},
 {{14,-12,9,6,6},{-17,22,18,9,10},{24,-28,-14,9,-6},{23,-18,-11,5,3},{-7,13,-20,4,-2},{12,-11,24,16,8},{-28,23,18,11,10},{-22,15,-10,7,-10},{19,-14,17,12,5},{23,-20,19,10,11}}
};

struct StrokeKey{
 double T;
 V Ang,Grip,Shift,Spine,GuardHand,Flares;
};
#include "PoseKeys.inl"
#include "StaffKeys.inl"
// Cast from a common ready stance. Hand positions are in chest space,
// angles are in player space. Contact is 0.42 on every remapped curve.
static const StrokeKey DriveCast[]={
 {0,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{45,-28,-7},{8,4,10}},
 {.19,{97,72,17},{12,48,-17},{-6,5,-9},{34,0,-8},{57,-33,0},{28,13,16}},
 {.31,{47,49,6},{37,44,-8},{0,4,-10},{10,5,-5},{40,-42,4},{20,22,21}},
 {.42,{5,14,-10},{64,34,-5},{9,-1,-9},{-23,10,4},{16,-55,-13},{11,18,24}},
 {.55,{-8,10,-13},{61,28,-8},{11,-3,-10},{-29,13,7},{8,-54,-22},{6,14,24}},
 {.78,{14,44,2},{43,40,-18},{4,1,-8},{-8,6,2},{25,-40,-26},{5,4,15}},
 {1,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{37,-28,-16},{8,4,10}}
};
static const StrokeKey SkyCast[]={
 {0,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{45,-28,-7},{8,4,10}},
 {.21,{62,34,18},{30,52,-25},{-4,4,-12},{27,13,-4},{43,-19,8},{16,6,17}},
 {.32,{48,59,6},{38,46,4},{-2,2,-5},{5,1,-3},{51,-37,0},{21,12,14}},
 {.42,{16,78,-5},{33,36,42},{0,0,0},{-12,-11,4},{54,-48,-14},{26,17,10}},
 {.54,{6,84,-6},{26,35,55},{2,-1,1},{-15,-14,7},{50,-49,-18},{21,20,10}},
 {.76,{5,62,0},{44,37,23},{3,0,-3},{-8,-6,4},{40,-34,-11},{14,8,14}},
 {1,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{37,-28,-16},{8,4,10}}
};
static const StrokeKey BrandCast[]={
 {0,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{45,-28,-7},{8,4,10}},
 {.17,{106,68,16},{22,46,17},{-5,6,-3},{32,-9,-9},{56,-27,2},{19,9,13}},
 {.27,{94,75,12},{25,46,30},{-3,4,0},{20,-9,-6},{50,-33,6},{23,12,11}},
 {.42,{13,80,-7},{44,40,-32},{8,0,-16},{-15,20,6},{15,-54,-7},{13,18,16}},
 {.50,{8,76,-10},{43,40,-33},{9,-1,-17},{-19,22,8},{9,-58,-10},{10,21,18}},
 {.66,{12,69,-6},{43,42,-27},{5,-1,-11},{-11,12,4},{21,-52,-14},{12,17,17}},
 {1,{30,67,8},{34,41,-10},{0,2,-3},{11,2,0},{37,-28,-16},{8,4,10}}
};
// The lead foot steps across during the backswing. Let the shoulders
// rise almost to extension before the hips and hands drive down together.
// The last three keys pull the buried blade up and roll it onto the shoulder.
static const StrokeKey QuakeStroke[]={
 {0,   {149,39,8},   {40,14,-6}, {0,2,-3},   {10,2,-2},   {0,0,0},{5,0,0}},
 {.10, {126,31,27},  {33,28,5},  {-4,5,-13}, {53,1,-12},  {0,0,0},{38,5,0}},
 {.21, {155,39,21},  {24,17,37}, {-6,6,-7},  {43,-8,-10}, {0,0,0},{42,16,0}},
 {.31, {177,37,8},   {25,4,55},  {-4,1,0},   {15,-18,-5}, {0,0,0},{30,25,0}},
 {.36, {178,45,1},   {31,1,54},  {-1,0,-1},  {4,-14,-2},  {0,0,0},{22,24,0}},
 {.405,{188,89,-5},  {55,3,31},  {4,-2,-5},  {-4,0,1},    {0,0,0},{18,20,0}},
 {.448,{194,152,-11},  {63,6,6},   {9,-3,-14}, {-8,17,3},   {0,0,0},{14,17,0}},
 {.485,{180,213,-14},  {46,4,-8},  {10,-4,-23},{-9,34,4},   {0,0,0},{12,14,0}},
 {.552,{177,211,-13}, {40,7,-9},  {10,-5,-28},{-11,38,6},  {0,0,0},{18,15,0}},
 {.655,{178,214,-11}, {43,6,-10}, {8,-4,-22}, {-8,31,4},   {0,0,0},{19,12,0}},
 {.76, {192,196,1},   {54,9,-4},  {0,-2,-10}, {8,10,-3},   {0,0,0},{27,10,0}},
 {.86, {241,154,17},   {48,21,8},  {-3,3,-5},  {26,-2,-5},  {0,0,0},{32,4,0}},
 {1,   {329,141,8},   {40,14,-6}, {0,2,-3},   {10,2,-2},   {0,0,0},{5,0,0}}
};
// Remap both sides independently so even a haste-modified swing reaches
// the centreline on the simulation's contact frame.
template<int N>
StrokeKey Stroke(const StrokeKey (&K)[N],double Contact,double Phase,double Impact){
 const double T=Phase<Impact?Phase*Contact/Impact:Contact+(K[N-1].T-Contact)*(Phase-Impact)/(1-Impact);
 int I=0;
 while(I<N-2&&T>K[I+1].T)I++;
 const auto &A=K[FMath::Max(0,I-1)],&B=K[I],&C0=K[I+1],&E=K[FMath::Min(N-1,I+2)];
 double Width=C0.T-B.T,U=Sat((T-B.T)/Width);
 auto Curve=[&](V StrokeKey::*Field){
  V M=(C0.*Field-A.*Field)*(Width/(C0.T-A.T));
  V P=(E.*Field-B.*Field)*(Width/(E.T-B.T));
  return FMath::CubicInterp(B.*Field,M,C0.*Field,P,U);
 };
 return {T,Curve(&StrokeKey::Ang),Curve(&StrokeKey::Grip),Curve(&StrokeKey::Shift),Curve(&StrokeKey::Spine),Curve(&StrokeKey::GuardHand),Curve(&StrokeKey::Flares)};
}
#include "MaceKeys.inl"
#include "SwingMotion.inl"
#include "DaggerMotion.inl"
#include "CastMotion.inl"
#include "FlintjawPose.inl"
#include "PursuitPose.inl"
// Boot path from the walk, jog and sprint curves. X is travel, Y is
// clearance and Z is toe pitch. The stance segment moves at ground speed.
V StepPath(float T,float Jog,float Sprint,double Distance){
 auto Blend=[&](V Walk,V Run,V Dash){return Mix(Mix(Walk,Run,Jog),Dash,Sprint);};
 V Profile=Blend({.531,32.8,-13},{.293,26.5,-8},{.221,25.3,-2});
 double Contact=Profile.X,Reach=Profile.Y;
 double Push=43+9*Jog+5*Sprint;
 V Heel(Reach,0,Profile.Z),Toe(Reach-Distance*Contact,0,Push);
 if(T<=Contact){
  double U=T/Contact;
  double RollOut=Sat((U-.53+.07*Sprint)/(.47+.07*Sprint));
  return V(Reach-Distance*T,0,Heel.Z*(1-Ease(U/.24))+Push*(Ease(RollOut)-.55*RollOut*RollOut*(1-RollOut)));
 }
 double Flight=1-Contact,F=(T-Contact)/Flight;
 V Tuck=Blend({-36.3,5.8,39},{-49.3,20.6,56},{-53,30.2,65});
 V Extend=Blend({38,3.3,-13},{44,11.5,-10},{49.5,15.2,-4});
 V Launch(-.73*Distance*Flight,.23*Flight*Distance,113),Land(-Distance*Flight,-Flight*Distance*.24,0);
 V Tangent(132,0,-2);
 if(F<.32)return FMath::CubicInterp(Toe,Launch*.32,Tuck,Tangent*.32,F/.32);
 if(F<.84)return FMath::CubicInterp(Tuck,Tangent*.52,Extend,V::ZeroVector,(F-.32)/.52);
 return FMath::CubicInterp(Extend,V::ZeroVector,Heel,Land*.16,(F-.84)/.16);
}
}

void FRoadGame::Pose(Unit& U,float D){
 if(U.Dummy>=0){PoseDummy(U,D);return;}
 if(U.DragonKind){DragonPose(U,D);return;}
 if(U.Wild()||U.ModelId==68){WildPose(U,D);U.Posed=true;return;}
 auto* Body=U.Body;
 if(&U==&Units[0]&&ChaosFall)return;
 const V Vel=&U==&Mannequin?V::ZeroVector:Body->GetVelocity();
 const double Size=U.Size();
 float Speed=Vel.Size2D()/Size;
 float F=U.Alpha(),Down=U.Dead()?Ease(F):0;
 bool Swing=U.Mode==Strike||U.Mode==Channel||U.Mode==Lunge;
 bool Rolling=U.Mode==Road::Roll;
 float RollPhase=Rolling?Ease((F-.085f)/.81f):0;
 float Tuck=Rolling?S(PI*F):0;
 float Hit=FMath::Clamp(U.Impact/FMath::Max(U.Duration,.05f),.09f,.87f);
 float Load=Swing?Ease(F/(Hit*.71f)):0;
 float Arc=Swing?Ease(.5f+(F-Hit)/FMath::Min(.36f,Hit*1.65f)):0;
 float Follow=Swing?1-Ease((F-Hit-.13f)/FMath::Max(.17f,1-Hit-.13f)):0;
 float Blend=Load*Follow;
 float Flinch=U.Mode==Reel?S(PI*F)+.26f*S(2*PI*F):U.React;
 auto Lag=[&](float Old,float TargetValue,float Rate){
  return U.Posed?TargetValue+(Old-TargetValue)*FMath::Exp(-Rate*D):TargetValue;
 };
 bool InAir=(!U.Type&&!U.Floor)||(&U!=&Mannequin&&!(AtSea && &U==&Units[0])&&!Body->GetCharacterMovement()->IsMovingOnGround()&&(U.Type||!Flying)&&!U.Dead());
 float Air=U.AirBlend=Lag(U.AirBlend,InAir?1.f:0.f,17);
 U.Landing=Lag(U.Landing,InAir?0.f:Air,15);
 float Land=2.8*U.Landing;
 const bool Player=&U==&Units[0];
 // Sample the hit from its game clock, so hit stop also suspends the follow-through.
 // Positive X here means a shove into the back. A guard loads the elbow first.
 V Shove=V::ZeroVector;
 float HeadLag=0;
 if(Player&&U.React>0){
  Shove=FRotator(0,U.Yaw,0).UnrotateVector(Flat(U.Push)).GetSafeNormal();
  if(Shove.IsNearlyZero())Shove=-Front;
  const float Elapsed=1.f-Sat(U.React/.9f);
  auto Pulse=[Elapsed](float Start,float Crest,float End){
   return Ease((Elapsed-Start)/(Crest-Start))*(1-Ease((Elapsed-Crest)/(End-Crest)));
  };
  const float Weight=1.f-.48f*U.Block;
  Flinch=Weight*(Pulse(0,.24f,.83f)-.12f*Pulse(.62f,.81f,1));
  HeadLag=Weight*(Pulse(.11f,.39f,1)-.31f*Pulse(0,.18f,.35f));
 }
 V Inertia=V::ZeroVector;
 if(Player){
  if(!U.Posed||D<=0||AtSea||Flying||U.Dead()||Rolling||U.Mode==Lunge){
   U.WeightShift=U.WeightRate=V::ZeroVector;
   U.CatchLoad=U.CatchRate=0;
  }else{
   const V Delta=Vel-U.PreviousVelocity;
   U.WeightRate+=Flat(Delta).GetClampedToMaxSize(300)*.84;
   // Only the return to ground should compress the knees.
   if(!InAir&&U.PreviousVelocity.Z< -100)
    U.WeightRate.Z-=FMath::Clamp(Delta.Z,0.,1050.)*.48;
   SettleBody(U.WeightShift,U.WeightRate,D);
   Inertia=FRotator(0,U.Yaw,0).UnrotateVector(U.WeightShift);
   Inertia=Flat(Inertia).GetClampedToMaxSize(8.5)*(1-Blend)*(1-Air);
   // Let a parry drive the loaded shoulder back before the counter.
   if(Counter>=1.449f&&U.Block>0)U.CatchRate=45;
   SettleBody(U.CatchLoad,U.CatchRate,D);
  }
  U.PreviousVelocity=Vel;
  Land=FMath::Clamp(float(-U.WeightShift.Z/11.),-.17f,1.f);
 }
 float Bank=FMath::Clamp(FMath::FindDeltaAngleDegrees(U.PrevPoseYaw,U.Yaw)/FMath::Max(.1f,D*490),-1.f,1.f);
 U.PrevPoseYaw=U.Yaw;
 U.TurnBank=Lag(U.TurnBank,U.Posed?Bank:0.f,13);
 Body->SetActorRotation(FRotator(0,U.Yaw,0));
 if(Speed>15){
  V Heading=Body->GetActorQuat().UnrotateVector(Flat(Vel)).GetSafeNormal();
  U.TravelDir=Mix(U.TravelDir,Heading,1-FMath::Exp(-20*D));
 }
 U.Move=Lag(U.Move,Sat(Speed/760.f),16);
 U.Block=Lag(U.Block,!U.Type&&(Player?Guard:U.Block>.5f)?1.f:0.f,21);
 float Move=U.Move*760;
 float Jog=Ease((Move-195)/305),Fast=Ease((Move-500)/260);
 float Run=Ease(Move/152)*(1-Air)*(1-Down)*(1-Tuck)*(Swing?1-Blend:1);
 const bool Portrait=&U==&Mannequin;
 auto& Motion=Portrait?PreviewMotion:LiveMotion;
 const bool HasTake=(Player || Portrait) && Motion.Advance(D,U.Feet(),U.Yaw,Vel,!U.Posed,Portrait,
       Portrait || (!InAir&&!Rolling&&!U.Dead()&&!Flying&&!AtSea&&U.Mode!=Lunge),
       Player&&Held.Contains(EKeys::LeftShift),Player&&(Held.Contains(EKeys::Z)||Guard||Prime>=0||
       (Locked>0&&!SoftTarget())||U.Mode==Draw||(Sheet.Mage()&&Held.Contains(EKeys::RightMouseButton))));
 if(HasTake) U.Phase=Motion.Phase*(2*PI);
 float Phase=U.Phase;
 float Cycle=171.6f+Jog*114+Fast*84;
 const float Sidestep=Player?Sat(FMath::Abs(U.TravelDir.Y)):0.f;
 // A sidestep has a shorter stride and a quicker exchange of support.
 Cycle*=1-.33f*Sidestep*Sidestep;
 if(!HasTake&&!U.Dead()&&!Rolling&&U.Mode!=Lunge)
  U.Phase=FMath::Fmod(Phase+D*2*PI*FMath::Min(Player?2.71f:2.32f,Speed/(U.Wolf()?272.f:Cycle)),2*PI);

 const int Style=U.Type?(U.Boss()?0:(U.Role==2?2:1)):Sheet.Style();
 const int K=Swing&&!U.Type?U.Skill:-1;
 const bool Bo=(Player||Portrait)&&Style==0&&Sheet.MonkStaff()&&(!Player||Working<0);
 const bool Ash=(Player||Portrait)&&Style==0&&Sheet.AshBlade()&&(!Player||Working<0);
 const bool Frost=(Player||Portrait)&&Style==0&&Sheet.FrostBlade()&&(!Player||Working<0);
 const bool Heavy=Style==0&&!Bo,Archer=Style==4,Magic=Style==2||Style==6,Knife=Style==3;
 const float Sneak=Player&&Knife&&Aura==3&&U.Mode==Idle&&Working<0&&!AtSea&&!Flying?
   Ease(AuraAge/.18f)*(1-Air)*(1-U.Block):0.f;
 FBoForm Form;
 if(Bo&&Swing){
  Form.Sample(F,Hit,K,U.Variant,MonkCounter>0);
  // Blend the outgoing hand path before solving the two elbows.
  if(K<0)Form.ChainFrom(U.SwingCarry,U.Variant,F);
  Blend=Form.Weight;
 }
 const bool Alert=Bo&&Player&&(Swing||Guard||Prime>=0||(Locked>0&&!SoftTarget())||Time-U.LastSwing<1.45f||U.React>.1f);
 U.MonkGrip=Bo?Lag(U.MonkGrip,Alert?1.f:0.f,Alert?22.f:5.6f):0.f;
 const float BoGuard=Bo?FMath::Max(Ease(U.MonkGrip),Form.Weight):0.f;
 const float BoStance=BoGuard*(1-Run)*(1-Tuck)*(1-Down)*(1-Air);
 const int ArtId=!Bo&&K>=0&&K<10&&Style>=0&&Style<7?Style*10+K:-1;
 const ArtWeight Accent=(ArtId<0||Style==2)?ArtWeight{}:Profiles[Style][K];
 const float Coil=Ease(F/(Hit*.61f))*(1-Ease((F-.64f*Hit)/(.4f*Hit)));
 const float StrikeWeight=Ease((F-Hit*.66f)/(.34f*Hit))*(1-Ease((F-Hit-.04f)/FMath::Max(.001f,.9f-Hit)));
 const bool RushCut=!Bo&&Heavy&&K==0;
 const bool Spin=(Heavy&&(K==1||K==8))||(Knife&&K==8);
 const bool Cyclone=!Bo&&Heavy&&K==1;
 const bool Smash=Heavy&&K==7;
 const FCycloneMotion Rotation(SpinTime,SpinExit,SpinPeriod);
 const float PhaseWind=Rotation.Turns*(2*PI);
 const float Windup=Ease(SpinTime/.17f);
 const float Brake=Rotation.Brake;
 if(Cyclone){
  Blend=Windup*(1-Ease(Brake));
  Run*=1-Blend;
 }
 const bool Leap=(Style==1&&K==0)||(!Bo&&Heavy&&K==2)||(Knife&&K==6);
 float Vault=Leap?S(PI*Sat((F-.05)/(Hit-.05))):0;
 float LeapZ=Vault*(Heavy?125:91);
 if(Archer&&(K==7||K==2))LeapZ+=S(PI*F)*45;
 float Turn=Spin?-360*Ease((F-.06f)/.82f):0;
 if(Cyclone)Turn=Rotation.Yaw();
 if(Bo&&Swing){RollPhase=Form.Flip;LeapZ=Form.Lift;Turn=Form.Turn;}
 const V Bottom=-Up*(Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.9);
 const FQuat Full=FRotator(-360*RollPhase+84*Down,Turn,Down*11+Tuck*12+Form.Cartwheel).Quaternion();
 const V Mid=Up*(U.Wolf()?55:94);
 auto Location=[&](V P){return Bottom+Size*(Mid+Full.RotateVector(P-Mid)+Up*(LeapZ-(U.Wolf()?39:71)*Down-Tuck*31));};

 // Blend around the anatomical pivot. Interpolating origins directly makes
 // rest-space vertices collapse towards the root during rapid rotations.
 float RecordedWeight=0,ContactPrecision=0;
 const bool Closing=U.Mode==Idle&&U.Chase.Stage!=0&&U.Pursuer();
 // A close interception can start braking halfway through a bound.
 // Let the moving joints settle into the catch over the first tenth.
 const float CatchRate=Closing&&U.Chase.Stage==4?
  FMath::Lerp(U.Wolf()?16.f:24.f,41.f,Ease(U.Chase.Clock/.10f)):41.f;
 auto Place=[&](USceneComponent* Part,V Pivot,V To,FQuat Q,double Stretch=1.){
  if(!Part)return;
  V Scale(Size,Size,Size*Stretch);
  V P=Location(To);
  Q=Full*Q;
  if(U.Posed&&D>0){
   const FTransform& Prev=Part->GetRelativeTransform();
   double Amount=1-FMath::Exp(-D*(Swing?98.f:(Rolling?76.f:CatchRate)));
   // The recorded pose is already blended. Filtering again in local space
   // would pull a planted foot along with the capsule.
   Amount+=FMath::Max(RecordedWeight,ContactPrecision)*(1-Amount);
   P=Mix(Prev.TransformPosition(Pivot),P,Amount);
   Q=FQuat::Slerp(Prev.GetRotation(),Q,Amount);
  }
  Part->SetRelativeTransform(FTransform(Q,P-Q.RotateVector(Pivot*Scale),Scale));
 };
 auto Bone=[&](int I,V Pivot,V To,FQuat Q){
  Place(U.Mesh[I],Pivot,To,Q);
  Place(U.Base[I],Pivot,To,Q);
 };
 if(U.Wolf()){
  float Bite=Blend*S(Arc*PI);
  const FPounce Spring(U);
  V Lift=Up*(1.5*S(Time*2+U.Group)+Run*3*S(Phase*2)-9*Load*(1-Arc)+Bite*(U.Variant==2?25:12))-Front*(Load*(1-Arc)*8-Bite*11);
  const V RibPivot(0,0,70);
  FQuat Ribs=FRotator(8*Bite-5*Load+Flinch*16,Run*4*C(Phase),0).Quaternion();
  if(Spring.Weight>0){
   Lift=Mix(Lift,Spring.Offset,Spring.Weight);
   Ribs=FQuat::Slerp(Ribs,FRotator(Spring.Pitch,0,0).Quaternion(),Spring.Weight);
  }
  Bone(1,RibPivot,RibPivot+Lift,Ribs);
  auto Anchor=[&](V Point){
   if(Spring.Weight<=0)return Point+Lift;
   return Point+Lift+Spring.Weight*(Ribs.RotateVector(Point-RibPivot)-(Point-RibPivot));
  };
  V Neck(32,0,81),Jaw(78,0,89);
  FQuat SnapHead=FRotator(12*Load-23*Blend*Arc+Flinch*24-Run*9,4*S(Time*1.4)+U.TurnBank*11,0).Quaternion();
  if(Spring.Weight>0)SnapHead=FQuat::Slerp(SnapHead,FRotator(Spring.Look,0,0).Quaternion(),Spring.Weight);
  for(int I=2;I<=3;I++)Bone(I,Neck,Anchor(Neck),SnapHead);
  V Mouth=Anchor(Neck)+SnapHead.RotateVector(Jaw-Neck);
  Bone(4,Jaw,Mouth,SnapHead*FRotator(-34*Load*(1-Ease((Arc-.3)/.42))-38*Spring.Open,0,0).Quaternion());
  V Tail(-53,0,75);
  Bone(5,Tail,Anchor(Tail),FRotator(-19*Run+8*S(Phase)+Spring.Stream*Spring.Weight,16*S(Time*3)+U.TurnBank*30,0).Quaternion());
  for(int J=0;J<4;J++){
   float P=Phase+((J==1||J==2)?PI:0);
   V Hip(J<2?39.2:-47,J%2?-14.5:14.5,59.5),Knee(Hip.X+(J<2?-7.5:12.2),Hip.Y,35.2),Paw(Hip.X,Hip.Y,9.6);
   V Pin=Anchor(Hip),Foot=Paw+Front*(31*C(P)*Run+(J<2?17:-12)*Bite)+Up*(Run*FMath::Max(0.f,-S(P))*17+Bite*12);
   if(Spring.Weight>0)Foot=Mix(Foot,Spring.PawTarget(J,Paw),Spring.Weight);
   V H=Hinge(Pin,Foot,J<2?-Front:Front,V::Dist(Knee,Hip),V::Dist(Paw,Knee));
   Bone(6+2*J,Hip,Pin,AimBone(Knee-Hip,H-Pin));
   Bone(7+2*J,Knee,H,AimBone(Paw-Knee,Foot-H));
  }
  U.Posed=true;return;
 }
 float Breath=S(Time*2.2+.57*S(Time*.71)+U.Group*2);
 float Sway=S(Time*1.13+U.Group*1.45)*(1-Run);
 float Aim=U.AimBlend=Lag(U.AimBlend,!U.Type&&(Archer||Magic)&&(U.Mode==Draw||Prime>=0||Held.Contains(EKeys::RightMouseButton)||U.Mode==Channel)?1.f:0.f,18);
 float BowRise=Archer?FMath::Max(Aim,(ArtId>=0?Blend:0.f)):0;
 float Side=(U.Variant%2?-1:1);
 float Pump=C(Phase-.21)*Run;
 float Shift=C(Phase-.86)*Run;
 float Bend=U.Block;
 float Pace=(.46+.54*Jog);
 float BankTurn=U.TurnBank*Run;
 float Lean=4+Breath*1.23+Run*(3.6+9.7*Jog+8.6*Fast+2.5*S(2*Phase-.52))*U.TravelDir.X+Tuck*29+Land*13+Bend*7;
 float RollAngle=-1.6*Sway+3*Shift+BankTurn*13+U.TravelDir.Y*Run*8;
 float HipYaw=8*(1-Run)+Run*(6+4*Jog+3*Fast)*C(Phase+.35)*U.TravelDir.X+BowRise*18;
 float Twist=10*(1-Run)-Pump*(8+3*Jog+3*Fast)*U.TravelDir.X+BankTurn*9+2*Sway+BowRise*47;
 // Lead with the staff shoulder. Rest the other arm near the belt until release.
 const float FocusPose=Magic&&!U.Type&&Working<0?Ease(Aim)*(1-Blend)*(1-Tuck)*(1-Down):0.f;
 Twist=FMath::Lerp(Twist,-10.f+1.9f*Breath-3.f*Pump,FocusPose);
 HipYaw=FMath::Lerp(HipYaw,-3.f+4.f*Shift,FocusPose*.83f);
 Lean+=FocusPose*(3.f-FMath::Clamp(Pitch,-30.f,32.f)*.13f);
 V Hip(-Run*1.1*S(2*Phase-.28),2.6*Shift+(1-Run)*2+Sway*1.45,
       92.1+Run*(1.6-(1.5+1.35*Jog+1.23*Fast)*S(2*Phase+.32))+.66*Breath-Bend*8-Tuck*11-11*Land);
 if(&U==&Mannequin){
  // Slow balance changes in the inspection idle, with planted feet.
  Hip.Y+=2.4*Sway;Hip.Z+=.56*Breath;
  Lean+=Breath*.65;Twist+=3.2*Sway;RollAngle-=.83*Breath;
 }
 if(U.Boss()){Lean+=14;Hip.Z-=7;RollAngle+=3*Sway;}
 else if(U.Type==4){Lean-=3;Twist-=4*Sway;}
 else if(U.Type){Lean+=9;Twist+=9*(1-Run);Hip.Z-=3;}
 else if(Knife){Lean+=6;Twist+=10*(1-Run);Hip.Z-=3*(1-Run);}
 if(Sneak>0){
  // Sit back over bent knees. Let the ribs counter-turn as each heel
  // takes weight while the eyes stay on the line of travel.
  Hip+=V(-8+2*Run,4*Shift,-24-2*Run*C(2*Phase))*Sneak;
  Lean+=(32+2*Breath+4*Run-Lean)*Sneak;
  HipYaw+=(9+8*Pump-HipYaw)*Sneak;
  Twist+=(24-13*Pump-Twist)*Sneak;
  RollAngle+=(5-5*Shift-RollAngle)*Sneak;
 }
 FlintFrame Pursuit{};
 const bool Barrow=Closing&&U.Type==2;
 const float Chase=Barrow?BarrowMotion(U,Pursuit):U.Flintjaw()&&U.Mode==Idle&&U.HuntRun.Phase!=FlintPhase::Walk?
  FlintMotion(U,Pursuit):0.f;
 if(Chase>0){
  Hip=Mix(Hip,Pursuit.Hip,Chase);
  Lean+=(-Pursuit.Chest.X-Lean)*Chase;
  Twist+=(Pursuit.Chest.Y-Twist)*Chase;
  RollAngle+=(Pursuit.Chest.Z-RollAngle)*Chase;
  HipYaw+=(Pursuit.Belt.Y-HipYaw)*Chase;
  Flinch*=1-.66f*Chase;
 }
 Lean-=BowRise*5;
 // Use captured steel for the standard combos and single-cut arts.
 // Authored rushes, bashes, channels and multi-hit skills own their arcs.
 FSwordTake Cut{};
 const bool BasicCut=U.Mode==Strike&&K<0&&(Heavy||Knife||Style==1||Style==5);
 const bool ArtCut=BranchArt>=0&&BranchArt<10&&(
     (U.Mode==Lunge&&ArtId==32) ||
     (U.Mode==Strike&&(ArtId==6||ArtId==13||ArtId==18||ArtId==50)));
 const bool SpellCaptured=Player&&Magic&&U.Mode==Channel&&CaptureCast(U,Style,BranchArt,F,Hit,Pitch,Cut);
 const bool PairedKnives=Player&&Knife&&BasicCut;
 const bool Captured=SpellCaptured||(PairedKnives?DaggerMotion(U,F,Hit,Cut):
     Player&&!Bo&&(BasicCut||ArtCut)&&CaptureCut(U,Style,F,Hit,Cut));
 const float CutWeight=Captured?Cut.Weight:0.f;
 const float BodyCut=BasicCut&&!SpellCaptured?CutWeight:0.f;
 // Avoid filtering past the damage frame, particularly with hasted knives.
 ContactPrecision=CutWeight*Ease(F/Hit)*(1-Ease((F-Hit-.08f)/.19f));
 // Independent low-pass filters shorten the distance between the
 // palms while the hilt is rotating. The take already blends at both ends.
 if((Heavy||PairedKnives)&&BodyCut>0)ContactPrecision=BodyCut;
 if(Bo)ContactPrecision=1.f;
 const bool MaceBasic=!U.Type&&Style==5&&U.Mode==Strike&&K<0;
 const bool Bash=(Style==1&&(K==1||K==4||K==5))||(Style==5&&K==4);
 const bool Chart=!Bo&&!Captured&&Swing&&!Spin&&!Bash&&!Archer&&!(Style==5&&U.Mode!=Strike);
 const bool HighCut=Heavy&&(K==2||K==3||K==6||K==7||(K<0&&(U.Variant==2||U.Variant==4)));
 const bool ReturnCut=Heavy&&(K==4||(K<0&&(U.Variant==1||U.Variant==3)));
 StrokeKey Key{};
 float StrokeMix=0;
 if(Chart){
  if(U.Boss()){
   if(U.Variant==1)Key=Stroke(flintjawSweep,.99,F,Hit);
   else if(U.Variant==0)Key=Stroke(flintjawBash,.57,F,Hit);
   else Key=Stroke(flintjawBreaker,.84,F,Hit);
  }else if(U.Type&&!Magic){
   if(U.Variant==0)Key=Stroke(barrowSkewer,.59,F,Hit);
   else if(U.Variant==2)Key=Stroke(barrowReap,.73,F,Hit);
   else Key=Stroke(barrowCarve,.45,F,Hit);
  }else if(Magic){
   int Cast=K;
   if(Style==6){
    constexpr int School[]={2,3,1,4,5,6,1,3,4,2};
    Cast=K<0?2:School[K];
   }
   if(!U.Type&&Style==2){
    Key=Stroke(StaffArts[FMath::Clamp(K,0,9)],.42,F,Hit);
    if(K<=2)Key.Ang.Y+=FMath::Clamp(Pitch,-32.f,40.f)*Ease(Key.T/.42)*(1-Ease((Key.T-.51)/.31));
   }else if(!U.Type){
    const bool Sky=Cast==3||Cast==4||Cast==6;
    const bool Brandish=Cast==5||Cast==9;
    Key=Brandish?Stroke(BrandCast,.42,F,Hit):Sky?Stroke(SkyCast,.42,F,Hit):Stroke(DriveCast,.42,F,Hit);
    if(!Sky&&!Brandish)Key.Ang.Y+=FMath::Clamp(Pitch,-30.f,32.f)*Ease(F/.4f)*(1-Ease((F-.55f)/.3f));
   }else switch(Cast){
    case 1: case 8: Key=Stroke(CastFrost,.268,F,Hit);break;
    case 2: case 7: Key=Stroke(CastLightning,.268,F,Hit);break;
    case 3: Key=Stroke(CastBlizzard,.268,F,Hit);break;
    case 4: Key=Stroke(CastStorm,.268,F,Hit);break;
    case 5: case 9: Key=Stroke(CastInferno,.268,F,Hit);break;
    case 6: Key=Stroke(CastComet,.268,F,Hit);break;
    default: Key=Stroke(CastFire,.268,F,Hit);break;
   }
  }else if(Knife){
   switch(K<0?U.Variant:K%4){
    case 1: Key=Stroke(Knife1,.117,F,Hit);break;
    case 2: Key=Stroke(Knife2,.134,F,Hit);break;
    case 3: Key=Stroke(Knife3,.17,F,Hit);break;
    default: Key=Stroke(Knife0,.117,F,Hit);break;
   }
  }else if(MaceBasic)StrokeMix=MaceMotion(U,F,Key);
  else if(RushCut||(K==5&&Heavy))Key=Stroke(RushKeys,.4,F,Hit);
  else if(Smash)Key=Stroke(QuakeStroke,.485,F,Hit);
  else if(HighCut)Key=Stroke(Breaker,.428,F,Hit);
  else if(ReturnCut)Key=Stroke(CutBack,.252,F,Hit);
  else if(Heavy)Key=Stroke(CutOut,.303,F,Hit);
  else if(K==7||(K<0&&U.Variant==2))Key=Stroke(Thrust,.259,F,Hit);
  else if(K==3||(K<0&&U.Variant==1))Key=Stroke(SwordBack,.171,F,Hit);
  else Key=Stroke(SwordOut,.19,F,Hit);
  if(!MaceBasic)StrokeMix=Magic?Ease(F/.20f)*(1-Ease((F-.61f)/.39f)):Ease(F/.14f)*(1-Ease((F-.74f)/.26f));
  if(!U.Type&&Style==2)StrokeMix=Ease(F/FMath::Min(.15f,Hit*.61f))*(1-Ease((F-.72f)/.28f));
  if(Heavy&&!U.Type&&K==2){
   float LandDrive=Ease((F-Hit+.09f)/.14f)*(1-Ease((F-Hit-.14f)/.27f));
   Key.Shift.Z-=8*LandDrive;Key.Spine.Y+=11*LandDrive;
   Key.Ang.Y-=10*LandDrive;
  }
  auto Interp=[&](double A,double B){return A+(B-A)*StrokeMix;};
  Hip=Mix(Hip,Joint(1)+Key.Shift,StrokeMix);
  Lean=Interp(Lean,Key.Spine.Y+4);
  Twist=Interp(Twist,Key.Spine.X);
  HipYaw=Interp(HipYaw,Key.Ang.Z);
  RollAngle=Interp(RollAngle,Key.Spine.Z);
 }else if(Bo){
  StrokeMix=FMath::Max(BoStance,Form.Weight);
  Hip+=V(-2,-2,-6)*BoStance+Form.Belt*Form.Weight;
  Lean+=Form.Chest.X*Form.Weight;
  Twist+=Form.Chest.Y*Form.Weight;
  RollAngle+=Form.Chest.Z*Form.Weight;
  HipYaw+=Form.Waist*Form.Weight;
 }else if(Cyclone){
  const float Gather=S(PI*Sat(SpinTime/.19f));
  Twist+=Gather*42-Blend*(32+9*S(PhaseWind));
  HipYaw-=Blend*(16+7*S(PhaseWind-.45));
  RollAngle+=Blend*10*C(PhaseWind);
  Lean+=Blend*(9+4*S(PhaseWind+.7))-Gather*6;
  Hip+=V(-3*C(PhaseWind),6*S(PhaseWind),-13+3*C(PhaseWind*2))*Blend;
 }else if(Captured){
  StrokeMix=CutWeight;
 }else if(Swing){
  float TwistDrive=Side*(1-2*Arc)*Blend;
  if(Archer)TwistDrive=0;
  if(Magic||Style==5)TwistDrive=Blend*(1-1.72*Arc)*.68;
  Twist+=TwistDrive*(U.Boss()?64:44);
  HipYaw+=TwistDrive*21;
  Lean+=Blend*((Archer?4:18)*Arc-4);
  RollAngle-=TwistDrive*10;
  Hip+=V(-6+17*Arc,6*Side*(1-2*Arc),-8-5*S(PI*Arc))*Blend;
 }
 const float TurnArt=Accent.Wind*Coil+Accent.Release*StrikeWeight;
 Twist+=TurnArt;
 HipYaw+=TurnArt*.35;
 RollAngle-=TurnArt*.27;
 Lean+=Accent.Lean*(StrikeWeight-.33*Coil);
 Hip.Z-=Accent.Sink*(.44*Coil+StrikeWeight);
 Hip.X+=Accent.Step*(.5*StrikeWeight-.22*Coil);
 if(Player){
  Hip+=V(Shove.X*3.5,Shove.Y*3,-5.5)*Flinch;
  HipYaw+=Shove.Y*5*Flinch;
  Lean+=Shove.X*18*Flinch;
  RollAngle+=Shove.Y*16*Flinch;
  Twist-=(Shove.Y*14+Shove.X*6)*Flinch;
 }else{
  Hip.Z-=Flinch*9;
  Lean-=Flinch*27;
  RollAngle+=Flinch*12;
  Twist+=Flinch*16;
 }
 const bool Gathering=Working>=0 && &U==&Units[0];
 const int Job=Gathering?Stations[Working].Job:-1;
 const bool Hew=Job==1||Job==4;
 const float LiftTool=Ease(Labor/.37f)*(1-Ease((Labor-.39f)/.18f));
 const float ToolStrike=Ease((Labor-.39f)/.17f)*(1-Ease((Labor-.71f)/.29f));
 const float ReachLow=Ease(Labor/.39f)*(1-Ease((Labor-.7f)/.3f));
 if(Gathering){
  float Dip=Hew?ToolStrike:Job?ReachLow:.31f*ToolStrike;
  Lean+=Dip*(Hew?24:34)-LiftTool*(Hew?13:4);
  Twist+=Hew?LiftTool*24-ToolStrike*14:8*S(Labor*2*PI);
  Hip.Z-=Dip*(Hew?10:29);
  Hip.X+=Dip*12;
 }
 // Load the back leg at rest. Set the shield side into the guard and let
 // the belt initiate the strike, followed by the chest and then the head.
 const bool ShieldStance=!U.Type&&(Style==1||Style==5);
 const float Ready=ShieldStance&&!Gathering?(1-Tuck)*(1-Air)*(1-Down)*(1-FMath::Max(StrokeMix,Blend)):0.f;
 const float AtEase=Ready*(1-Run);
 const float Catch=Ready*U.CatchLoad;
 const float Lull=S(1.26*Time+.65*S(Time*.79));
 Hip+=V((-3.1+5.6*Bend+1.65*Lull)*AtEase-3.1*Catch,(1.4-4.2*Bend)*AtEase+1.7*Catch,
        (1.05+1.25*Bend+.42*Lull)*AtEase-4.2*Catch);
 HipYaw+=AtEase*(4+2*Bend)+Ready*Run*(2+Sidestep*6);
 Twist+=Ready*(8+4*Bend+2.6*Lull)-6*Catch;
 RollAngle+=AtEase*(1.8+1.4*Breath)-4.8*Catch;
 Lean+=AtEase*(.62*Lull+1.2*Bend)-6.2*Catch;
 if(Player){
  // Pelvis and rib cage move in opposition as weight passes between feet.
  Hip-=Inertia*.29;
  Lean+=Inertia.X*.93;
  RollAngle+=Inertia.Y*.83;
  Twist+=Inertia.Y*.48+Sidestep*(3.6*Pump);
  HipYaw-=Inertia.Y*.33;
  Hip.Z+=Run*(.62*C(Phase*2+.24)+.31*C(Phase*4+.47));
 }
 FQuat Pelvis=FRotator(-4-Run*Jog*8-Inertia.X*.31, HipYaw,-Shift*Pace*3.1-Inertia.Y*.32+AtEase*1.7).Quaternion();
 FQuat Torso=FRotator(-Lean,Twist,RollAngle).Quaternion();
 float HeadTurn=Twist*.24+U.TurnBank*12+Sway*2.7-BowRise*13;
 if(Form.Trained)HeadTurn+=Form.Spot*Form.Weight;
 if(!U.Type&&U.Mode==Idle){
  float Look=FMath::FindDeltaAngleDegrees(U.Yaw,Yaw);
  HeadTurn+=FMath::Clamp(Look*.5f,-28.f,28.f)*(1-Ease((FMath::Abs(Look)-70)/45))*(1-Run);
 }
 HeadTurn+=AtEase*(-2.6+2.3*S(Time*.64))-.13*Inertia.Y;
 FQuat Skull=FRotator(-Lean*.19+Breath*.9+Aim*Pitch*.62-Tuck*26+(Player?-Shove.X*HeadLag*11:Flinch*7)+Inertia.X*.22,
                      HeadTurn-Shove.Y*HeadLag*12,RollAngle*.27-Inertia.Y*.16+Shove.Y*HeadLag*8).Quaternion();
 if(Chase>0){
  const V Gaze=Pursuit.Look;
  const V Belt=Pursuit.Belt;
  Pelvis=FQuat::Slerp(Pelvis,FRotator(Belt.X,Belt.Y,Belt.Z).Quaternion(),Chase);
  Skull=FQuat::Slerp(Skull,FRotator(Gaze.X+12*Flinch,Gaze.Y,Gaze.Z).Quaternion(),Chase);
 }

 if(CutWeight>0){
  Hip=Mix(Hip,Cut.Hip,CutWeight);
  Pelvis=FQuat::Slerp(Pelvis,Cut.Pelvis,CutWeight);
  Torso=FQuat::Slerp(Torso,Cut.Chest,CutWeight);
  Skull=FQuat::Slerp(Skull,Cut.Head,CutWeight);
  Twist=Torso.Rotator().Yaw;
  if(BodyCut>0)HipYaw=Pelvis.Rotator().Yaw;
 }
 const auto& Recorded=Motion.Pose.Bone;
 // A buffered greatsword chain restarts the movement fade every swing.
 // Keep the same authority on the sternum as on the two tracked arm
 // roots, or gait can pull the breastplate away from the pauldrons.
 const float GaitChest=Heavy?1.f-BodyCut:1.f;
 const V FloorOrigin=U.Feet()-Up*1.9;
 const FQuat WorldFacing=Body->GetActorQuat();
 static const bool ReferenceCut=FParse::Param(FCommandLine::Get(),TEXT("GreatswordReference"));
 const bool Stepping=Heavy&&BasicCut&&Captured&&!ReferenceCut&&!InAir&&Air<.05f&&!Flying&&!AtSea;
 FRoadFootLeg CapturedLegs[2];
 if(HasTake)
 {
  const float Action=FMath::Max(FMath::Max(Blend,StrokeMix),FMath::Max3(Tuck,Down,Sneak));
  // A moving guard still needs the recorded steps. Retain the shield's
  // existing arm and rib-cage brace throughout.
  const float Stance=FMath::Max(Bend*(1-Ease(Speed/80.f)),FMath::Min(1.f,FMath::Abs(Flinch)*1.6f));
  const float Free=(1.f-Action)*(1.f-Air)*(1.f-Stance)*(1.f-Sat(Vault));
  const float Goal=Gathering||(!Portrait&&(AtSea||Flying))||Free<=.001f?0.f:Sat(Free);
  // Preserve attack timing while blending back from a cancelled follow-through.
  RecordedWeight=Motion.Weight=U.Posed?FMath::Min(Goal,Motion.Weight+D*12.f):Goal;
  // Head and chest keep camera look and aiming. A spell wind-up, guard,
  // Bull Rush or another action owns every joint it animates at contact.
  const float Upper=RecordedWeight*GaitChest*(1.f-Aim)*(1.f-Bend);
  Hip=Mix(Hip,Recorded[0].GetLocation(),RecordedWeight);
  Pelvis=FQuat::Slerp(Pelvis,Recorded[0].GetRotation(),RecordedWeight*(1-.65f*Aim));
  Torso=FQuat::Slerp(Torso,Recorded[2].GetRotation(),Upper);
  const float Glance=FMath::Clamp(FMath::FindDeltaAngleDegrees(U.Yaw,Yaw),-48.f,48.f);
  const float LookWeight=Player?(1-Run)*(1-Ease((FMath::Abs(FMath::FindDeltaAngleDegrees(U.Yaw,Yaw))-70)/45)):0.f;
  Skull=FQuat::Slerp(Skull,FRotator(0,Glance*.45*LookWeight,0).Quaternion()*Recorded[3].GetRotation(),Upper);
  if(!Stepping&&RecordedWeight>0)
  {
   for(int J=0;J<2;++J)
   {
    auto& Leg=CapturedLegs[J];
    const int I=14+J*3;
    auto World=[&](int N){return FloorOrigin+WorldFacing.RotateVector(Recorded[N].GetLocation());};
    Leg.Hip=World(I);Leg.Knee=World(I+1);Leg.Ankle=World(I+2);
    Leg.Boot=WorldFacing*Recorded[I+2].GetRotation();
    Leg.Contact=Motion.Contact[J];
   }
   if(!Portrait && !InAir && RecordedWeight>.35f && !Rolling)
    Hip.Z+=Motion.Plant.Solve(W,Body,FloorOrigin,Speed,D,CapturedLegs,RecordedWeight);
   else Motion.Plant.Reset();
  }
  else if(!Stepping)Motion.Plant.Reset();
 }

 // Build both sole targets first. Lower the hips only as far as required
 // to straighten the loaded leg without letting its heel drift upwards.
 V Feet[2];
 FQuat Boots[2];
 V BeltShift=V::ZeroVector;
 if(Stepping){
  FGreatStride Stride;
  Stride.Sample(U);
  BeltShift=Stride.Shift*BodyCut;
  // Strike poses run just before CharacterMovement. Lead the anchor by
  // its current step so it stays put during the lunge and on hit stop.
  const V Origin=FloorOrigin+Flat(Vel)*D;
  const float Gait=RecordedWeight*(1-BodyCut);
  for(int J=0;J<2;J++){
   const int I=J?15:12;
   const V Top=Hip+BeltShift+Pelvis.RotateVector(Joint(I)-Joint(1));
   const auto& Source=Recorded[16+3*J];
   const V Ankle=Mix(Stride.Ankle[J],Source.GetLocation(),Gait);
   const FQuat Boot=FQuat::Slerp(Stride.Boot[J],Source.GetRotation(),Gait);
   const V Axis=(Ankle-Top).GetSafeNormal();
   const V Ahead=V::VectorPlaneProject(Boot.GetForwardVector(),Axis);
   const V Pole=FQuat(Axis,Cut.KneeTurn[J]*BodyCut).RotateVector(Ahead);
   const V Knee=Hinge(Top,Ankle,Pole,43.808,41.694);
   auto& Leg=CapturedLegs[J];
   Leg.Hip=Origin+WorldFacing.RotateVector(Top);
   Leg.Knee=Origin+WorldFacing.RotateVector(Knee);
   Leg.Ankle=Origin+WorldFacing.RotateVector(Ankle);
   Leg.Boot=WorldFacing*Boot;
   Leg.Contact=FMath::Lerp(Stride.Support[J],Motion.Contact[J],Gait);
  }
  Hip.Z+=Motion.Plant.Solve(W,Body,Origin,Speed,D,CapturedLegs);
  for(int J=0;J<2;J++){
   Feet[J]=WorldFacing.UnrotateVector(CapturedLegs[J].Ankle-Origin);
   Boots[J]=WorldFacing.Inverse()*CapturedLegs[J].Boot;
   CapturedLegs[J].Knee=WorldFacing.UnrotateVector(CapturedLegs[J].Knee-Origin);
  }
 }else for(int J=0;J<2;J++){
  int I=J?15:12;
  float Sign=J?-1.f:1.f;
  float Step=FMath::Fmod(Phase/(2*PI)+.5*J,1.);
  if(RecordedWeight>=.999f)
  {
   Feet[J]=WorldFacing.UnrotateVector(CapturedLegs[J].Ankle-FloorOrigin);
   Boots[J]=WorldFacing.Inverse()*CapturedLegs[J].Boot;
   continue;
  }
  V Path=HasTake?V::ZeroVector:StepPath(Step,Jog,Fast,Cycle);
  float Pressed=Ease(F/Hit);
  float Settle=Swing?(1-Ease((F-Hit)/(.9*(1-Hit)))):0;
  float StepIn=Swing?S(PI*Pressed):0;
  float Weight=Swing?Pressed*Settle:0;
  if(MaceBasic||(Captured&&!SpellCaptured)){
   // A chained swing keeps the front boot planted. Starting a fresh
   // combo takes a single advancing step, then rolls onto the rear toe.
   const float Plant=K<0?MaceRecovery(U.SwingCarry):0.f;
   Weight=FMath::Lerp(Pressed,1.f,Plant)*MaceRecovery(F);
   StepIn*=1-Plant;
  }
  const float BootPitch=Player?Path.Z*FMath::Lerp(.27f,1.f,FMath::Max(0.f,float(U.TravelDir.X))):Path.Z;
  double Alpha=FMath::DegreesToRadians(BootPitch);
  double Pivot=Alpha>0?19.4:-7.1;
  double Z=Path.Y+10.2*FMath::Cos(Alpha)+Pivot*FMath::Sin(Alpha);
  double Stride=Path.X+Pivot*(1-FMath::Cos(Alpha))+10.2*FMath::Sin(Alpha);
  double X=-Sign*(12+4*Bend)+Weight*(J?17:-15)-(J?3:7)*StepIn;
  V Base(X,Sign*((U.Boss()?22:14)+5*Blend+Bend*4),10.2+(J?StepIn*10:Weight*9));
  V Gait=V(0,Sign*((U.Boss()?18:10.85)-1.7*Jog+Path.Y*.09),Z)+Stride*U.TravelDir;
  if(ShieldStance){
   // The left foot owns the shield line. It advances into the guard,
   // while the other boot stays loaded under the weapon shoulder.
   Base.X+=(J?4+3*Bend:-2+4*Bend)*(1-Weight);
   Base.Y+=Sign*(1.8-1.8*Bend);
   if(J)Base.Z+=4.7*S(PI*Bend)*(1-Weight);
  }
  // Split lanes during lateral travel so the boots pass one another.
  Gait.X-=Sign*Sidestep*13;
  Gait.Y+=Sign*Sidestep*4.2;
  V Foot=Mix(Base,Gait,Run);
  float Toe=BootPitch*Run+(J?-11*StepIn:Weight*27);
  if(Sneak>0){
   // Keep the measured walking stride, but lower the soles between
   // contacts and resolve the leg from the new crouched hip position.
   V LowStep=Gait;
   if(HasTake){
    LowStep=Recorded[16+J*3].GetLocation();
    LowStep.Y+=Sign*5;
    LowStep.Z=10.2+.64*FMath::Max(0.,LowStep.Z-10.2);
   }
   const V Rest=V(J?27:-26,Sign*19,10.2);
   Foot=Mix(Foot,Mix(Rest,LowStep,Run),Sneak);
   Toe+=Sneak*(FMath::Min(23.f,float(Foot.Z-10.2)*.82f)-Toe);
  }
  if(Chase>0){
   const V BootKey=J?Pursuit.LeftBoot:Pursuit.RightBoot;
   const double Angle=FMath::DegreesToRadians(BootKey.Z),EdgeX=Angle>0?19.4:-7.1;
   const double SinA=FMath::Sin(Angle),CosA=FMath::Cos(Angle);
   const V Sole(BootKey.X+EdgeX*(1-CosA)+10.2*SinA,Sign*Pursuit.Width,
                BootKey.Y+10.2*CosA+EdgeX*SinA);
   const float Plant=Barrow&&U.Chase.Stage<3?(U.Chase.Stage==1?0.f:Ease(U.Chase.Alpha()/.45f)):Chase;
   Foot=Mix(Foot,Sole,Plant);
   Toe+=(BootKey.Z-Toe)*Plant;
  }
  Foot.X+=Accent.Step*(J?Weight:-.45*Coil);
  if(J)Foot.Z+=FMath::Abs(Accent.Step)*.47*StepIn;
  if((Style==2&&Chart&&!U.Type)||SpellCaptured){
   // Stagger the stance before contact. Lift the trailing heel with the
   // weight transfer, then bring the foot back under the hips on recovery.
   float Plant=Ease(F/Hit)*(1-Ease((F-.60f)/.40f));
   float Heel=S(PI*Sat((F-.04f)/.79f));
   float Spread=K==3||K==5||K==6?10.f:5.f;
   float Reach=SpellCaptured?(Style==6?7.f:10.f):K==8?-13.f:K>=7?15.f:K==4?2.f:11.f;
   Foot+=V((J?1:-.5)*Reach*Plant,Sign*Spread*Plant,J?StepIn*5:Heel*3);
   Toe+=J?-6*StepIn:11*Heel;
  }
  if(Cyclone){
   const float Lift=FMath::Max(0.f,S(PhaseWind+J*PI));
   Foot=Mix(Foot,V(Sign*(16+8*C(PhaseWind)),Sign*18,10.2+Lift*13),Blend);
   Toe+=Blend*(24*Lift-6);
  }
  if(Smash){
   const float Plant=Ease(F/.31f)*(1-Ease((F-.7f)/.3f));
   Foot=Mix(Foot,J?V(42,-19,10.2+16*S(PI*Sat(F/.31f))):V(-21,18,10.2),Plant);
   Toe+=J?0:8*Plant;
  }
  if(RushCut||Vault>0){
   float Drive=Ease(F/(.51f*Hit))*(1-Ease((F-.72f*Hit)/(.34f*Hit)));
   Foot=Mix(Foot,J?V(39,-16,31):V(-43,18,45),Drive);
   Toe+=Drive*(J?-8:52);
  }
  Foot=Mix(Foot,J?V(32,-14,37):V(-32,17,46),Air);
  Foot=Mix(Foot,J?V(-6,-13,44):V(-39,12,49),Tuck);
  Foot=Mix(Foot,V(-Sign*8,Sign*22,10),Down);
  Toe+=Air*(J?5:59)+Tuck*29;
  float ToeYaw=Sign*(12-Run*8)+HipYaw*.36+AtEase*(J?6:10)+Run*Sidestep*U.TravelDir.Y*17;
  if(Form.Trained){
   const auto& TargetFoot=Form.Boot[J];
   const V ReadyFoot=J?V(23,-16,10.2):V(-18,18,10.2);
   const float ReadyYaw=J?-9.f:21.f;
   Foot=Mix(Foot,Mix(ReadyFoot,TargetFoot.Ankle,Form.Weight),StrokeMix);
   Toe+=(TargetFoot.Toe*Form.Weight-Toe)*StrokeMix;
   ToeYaw+=(ReadyYaw+(TargetFoot.Yaw-ReadyYaw)*Form.Weight-ToeYaw)*StrokeMix;
  }else if(Bo&&StrokeMix>0){
   // Roll onto the ball of the rear foot as the lead heel settles.
   const float Heel=J?0.f:24.f*Form.Heel;
   const float Rock=FMath::DegreesToRadians(Heel);
   const float LiftStep=J?7.f*S(PI*Form.Advance):0.f;
   V Sole=J?V(23+15*Form.Advance,-16,10.2+LiftStep):
    V(-18+9*S(Rock)+19*(1-C(Rock)),18,10.2*C(Rock)+19*S(Rock));
   float BankToe=Heel-LiftStep,Heading=J?-9.f:21.f;
   if(Form.Fold>0){
    Sole=Mix(Sole,J?V(3,-17,63):V(-42,18,55),Form.Fold);
    BankToe+=Form.Fold*(J?29:65);
   }else if(Form.Revolve>0){
    // Switch the load once per half turn. Lift the outside foot first.
    const float Sweep=FMath::DegreesToRadians(Turn);
    const float Rise=FMath::Max(0.f,S(2*Sweep+J*PI));
    Sole=Mix(Sole,V(Sign*11+13*C(Sweep),Sign*(9+18*Rise),10.2+Rise*22),Form.Revolve);
    BankToe+=Rise*28;Heading+=Sign*19*Rise;
   }else if(Form.Round||Form.Sky){
    if(Form.Sky||!J){
     Sole=Mix(Sole,Form.Sky?V(J?21:5,Sign*21,57):V(-24,31,52),Form.Chamber);
     Sole=Mix(Sole,Form.Sky?V(J?94:87,Sign*14,J?108:91):V(14,91,103),Form.Kick);
     BankToe+=30*Form.Chamber-64*Form.Kick;
     Heading+=Form.Kick*(Form.Sky?Sign*16:64);
    }else{
     Sole=Mix(Sole,V(0,-7,10.2),Form.Chamber);
    }
   }else if(Form.Prayer>0)Sole=Mix(Sole,V(0,Sign*26,10.2),Form.Prayer);
   Foot=Mix(Foot,Sole,StrokeMix);
   Toe+=(BankToe-Toe)*StrokeMix;
   ToeYaw+=(Heading-ToeYaw)*StrokeMix;
  }
  if(Chase>0)ToeYaw+=(Sign*9-ToeYaw)*Chase;
  if(BodyCut>0&&Air<.05&&Down==0){
   // The capsule supplies the lunge. The take changes leading leg twice,
   // so use its heel roll only on the trailing leg. Roll around the toe
   // instead of adding the original travelling step on top of the lunge.
   const float Influence=BodyCut*(1-Tuck);
   const float Heel=J?0.f:FMath::Min(22.f,Cut.Heel[J]*.43f+Weight*8.f);
   const float Angle=FMath::DegreesToRadians(Heel);
   const float Heading=J?-9.f:22.f;
   const V Rock=Dir(Heading)*(19.4*(1-C(Angle))+10.2*S(Angle));
   const V Sole=V(X,Sign*19,10.2*C(Angle)+19.4*S(Angle)+(J?6.*StepIn:0.))+Rock;
   Foot=Mix(Foot,Sole,Influence);
   Toe+=Influence*(Heel-Toe);
   ToeYaw+=Influence*FMath::FindDeltaAngleDegrees(ToeYaw,Heading);
  }
  FQuat Boot=FRotator(-Toe,ToeYaw,0).Quaternion();
  if((!U.Type||Chase>0)&&Tuck<.05&&Air<.05&&Vault<.05&&Down==0&&Foot.Z<22&&(!Form.Trained||LeapZ<1)){
   // Probe the actual terrain beneath the boot, excluding nearby bodies.
   V Under=U.Feet()+Body->GetActorQuat().RotateVector(Full.RotateVector(Flat(Foot)*Size));
   FHitResult GroundHit;
   FCollisionQueryParams Query;
   Query.AddIgnoredActor(Body);
   if(W->LineTraceSingleByChannel(GroundHit,Under+Up*33*Size,Under-Up*42*Size,ECC_Visibility,Query)&&GroundHit.ImpactNormal.Z>.72){
    float Pressure=(U.Type?Chase:1.f)*(1-Ease((Foot.Z-11)/11.));
    V Normal=Full.UnrotateVector(Body->GetActorQuat().UnrotateVector(GroundHit.ImpactNormal));
    Boot=FQuat::Slerp(FQuat::Identity,AimBone(Up,Normal),Pressure)*Boot;
    Foot.Z+=FMath::Clamp((GroundHit.ImpactPoint.Z-Under.Z)/Size,-14.,17.)*Pressure;
   }
  }
  V Top=Hip+Pelvis.RotateVector(Joint(I)-Joint(1));
  double ReachSquared=84.85*84.85-Flat(Foot-Top).SizeSquared();
  double Gap=FMath::Sqrt(FMath::Max(0.,ReachSquared))+Foot.Z-Top.Z;
  if(Gap<1.2&&Foot.Z<25)Hip.Z+=(1-RecordedWeight)*FMath::Max(-11.,Gap<=-1.2?Gap:-FMath::Square(1.2-Gap)/4.8);
  if(RecordedWeight>0)
  {
   Foot=Mix(Foot,WorldFacing.UnrotateVector(CapturedLegs[J].Ankle-FloorOrigin),RecordedWeight);
   Boot=FQuat::Slerp(Boot,WorldFacing.Inverse()*CapturedLegs[J].Boot,RecordedWeight);
  }
  Feet[J]=Foot;
  Boots[J]=Boot;
 }
 V Spine=Hip+Pelvis.RotateVector(Joint(2)-Joint(1));
 if(BodyCut>0)Spine=Mix(Spine,Hip+Cut.Rib,BodyCut);
 if(RecordedWeight>0) Spine=Mix(Spine,Hip+Recorded[2].GetLocation()-Recorded[0].GetLocation(),RecordedWeight*GaitChest);
 // Keep the original torso as the reference for the two-handed blade
 // path. Bend the breastplate and collar together above the belt.
 const bool GreatBasic=Heavy&&BodyCut>0;
 const FQuat Chest=GreatBasic?Torso*FQuat::Slerp(FQuat::Identity,Cut.ChestFlex,BodyCut):Torso;
 V Head=Spine+Chest.RotateVector(Joint(3)-Joint(2));
 Bone(1,Joint(1),Hip+BeltShift,Pelvis);
 Bone(2,Joint(2),Spine,Chest);
 Bone(3,Joint(3),Head,Skull);
 if(!U.Type&&U.Mesh[0]){
  // The sewn mesh pins its collar to the torso, then the cloth solver
  // advances the rest of the mantle after both feet have been posed.
  const V Collar(-13,0,155);
  Bone(0,Collar,Spine+Chest.RotateVector(Collar-Joint(2)),Chest);
 }
 for(int J=0;J<2;J++){
  int I=J?15:12;
  V Top=Hip+BeltShift+Pelvis.RotateVector(Joint(I)-Joint(1));
  V Foot=Top+(Feet[J]-Top).GetClampedToMaxSize(85.12);
  V KneePlane=Pelvis.RotateVector(V(1,J?-.16:.16,0));
  if(Form.Trained)KneePlane=ArcMix(KneePlane,Form.Boot[J].Knee,Form.Weight);
  if(Bo&&((Form.Round&&!J)||Form.Sky))
   KneePlane=ArcMix(KneePlane,Form.Sky?V(.55,J?-.16:.16,1):V(.84,.1,.86),Form.Chamber);
  if(BodyCut>0){
   const V Axis=(Foot-Top).GetSafeNormal();
   const V Forward=V::VectorPlaneProject(Boots[J].GetForwardVector(),Axis).GetSafeNormal();
   const V Tracked=FQuat(Axis,Cut.KneeTurn[J]).RotateVector(Forward);
   KneePlane=ArcMix(V::VectorPlaneProject(KneePlane,Axis),Tracked,BodyCut);
  }
  V Knee=Hinge(Top,Foot,KneePlane,43.808,41.694);
  if(Stepping){
   Knee=CapturedLegs[J].Knee;
   Foot=Feet[J];
  }else if(RecordedWeight>0)
  {
   const auto& Leg=CapturedLegs[J];
   Knee=Mix(Knee,WorldFacing.UnrotateVector(Leg.Knee-FloorOrigin),RecordedWeight);
   Foot=Mix(Foot,Feet[J],RecordedWeight);
  }
  auto LegRotation=[&](int Index,V Travel)
  {
   const V Bind=Joint(Index+1)-Joint(Index);
   FQuat TwistQ=FQuat::Identity;
   if(RecordedWeight>0) TwistQ=FQuat::Slerp(TwistQ,Recorded[14+3*J+Index-I].GetRotation(),RecordedWeight);
   return AimBone(TwistQ.RotateVector(Bind),Travel)*TwistQ;
  };
  FQuat Femur=LegRotation(I,Knee-Top);
  FQuat Shin=LegRotation(I+1,Foot-Knee);
  Bone(I,Joint(I),Top,Femur);
  Bone(I+1,Joint(I+1),Knee,Shin);
  Bone(I+2,Joint(I+2),Foot,Boots[J]);
 }
 // All grip targets are relative to the midpoint between the shoulders.
 // A weapon direction may be authored in world-facing space instead.
 V Centre=Spine+Torso.RotateVector(Up*39.8);
 V R=Centre+Torso.RotateVector(Right*21.1),L=Centre-Torso.RotateVector(Right*21.1);
 if(Form.Trained){
  const V Slide=Form.Shoulders*Form.Weight;
  R+=Torso.RotateVector(V(Slide.X,0,Slide.Z));
  L+=Torso.RotateVector(V(Slide.Y,0,-Slide.Z*.6));
 }
 const float ArmCapture=RecordedWeight*(1-Aim)*(1-Bend);
 if(ArmCapture>0)
 {
  R=Mix(R,Hip+Recorded[5].GetLocation()-Recorded[0].GetLocation(),ArmCapture);
  L=Mix(L,Hip+Recorded[10].GetLocation()-Recorded[0].GetLocation(),ArmCapture);
 }
 if(CutWeight>0){
  R=Mix(R,Hip+Cut.Shoulder[0],CutWeight);
  L=Mix(L,Hip+Cut.Shoulder[1],CutWeight);
 }
 V A,B,Blade,Other=Front;
 const bool BracedGrip=!U.Type&&!Gathering&&(Style==1||Style==5);
 float ShieldYaw=-31,ShieldRoll=5,ShieldPitch=5;
 FQuat ShieldQ=FQuat::Identity;
 float Drive=Pump*Pace;
 if(ArmCapture>0)
 {
  // The mannequin's unarmed wrist arc supplies the carry rhythm. Restrain
  // it for weapon mass while keeping the measured elbow and shoulder drive.
  const V WristInChest=Torso.UnrotateVector(Recorded[7].GetLocation()-Recorded[5].GetLocation());
  const float SwingArm=FMath::Clamp(float(WristInChest.X)/46.f,-1.f,1.f);
  Drive=FMath::Lerp(Drive,SwingArm,ArmCapture);
 }
 float PronateR=19,PronateL=-15;
 float FlareR=0,FlareL=0;
 bool Shared=(Heavy||Bo)&&!U.Type;
 FQuat BowQ=FQuat::Identity;
 float Loose=0,DrawAmount=0;
 if(Bo){
  // Set the shaft after the shoulder locations are final.
  A=B=V::ZeroVector;Blade=Up;
 }else if(Shared){
  A=V(39.6+3.1*Pump,14.2-Run*2.6*C(Phase-.54),-6.5+Run*2.9*S(2*Phase-1.15)+Breath*.61);
  A=Mix(A,V(39.6,14.2,-6.5),ArmCapture);
  // Rest the steel at one point on the right pauldron, even as the
  // elbows damp the vertical oscillation of the grip on the run.
  Blade=Torso.RotateVector(V(0,30.7,20.7)-A).GetSafeNormal();
  A=Mix(A,V(43,14,-9),Bend);
  Blade=ArcMix(Blade,V(.08,-.82,.64),Bend);
  B=V::ZeroVector;
  FlareR=Run*(10+8*S(Phase));FlareL=Run*(6-7*S(Phase));
 }else if(U.Type==4){
  // The trader models share the hero shoulders, with no sword grip.
  A=V(21+1.6*Breath,37,-57+Breath);
  B=V(10-1.3*Breath,-38,-62+1.2*Sway);
  Blade=Up;
 }else if(U.Type&&!Magic){
  const StrokeKey& Rest=U.Boss()?flintjawBreaker[0]:barrowCarve[0];
  A=Rest.Grip+V(-Drive*16,3*Breath,1.9*Breath-Drive*6);
  B=Rest.GuardHand+V(Drive*19,-2*Breath,2*Sway+Drive*8);
  Blade=FRotator(Rest.Ang.Y+4*Breath-12*Drive,Rest.Ang.X+6*Drive,0).Vector();
  if(Chase>0){
   A=Mix(A,Pursuit.Grip,Chase);B=Mix(B,Pursuit.Fist,Chase);
   Blade=ArcMix(Blade,FRotator(Pursuit.Maul.X,Pursuit.Maul.Y,0).Vector(),Chase);
   FlareR=Pursuit.Flares.X*Chase;FlareL=Pursuit.Flares.Y*Chase;
  }
  ShieldYaw=-43;
  if(Barrow&&U.Role==1){
   ShieldYaw+=(Pursuit.Maul.Z-ShieldYaw)*Chase;
   ShieldRoll+=(-6.f-ShieldRoll)*Chase;
  }
 }else if(Magic){
  A=V(34.8-8*Drive,44.3+Run*1.7,-28+Run*5+2.6*Drive+Breath*1.4);
  Blade=Torso.RotateVector(V(-.065-.395*Run+.08*Drive,.08,1)).GetSafeNormal();
  B=V(15.1+2.4*Breath+15*Run+22.6*Drive,-36.8+7.5*Drive,-63.8+.6*Breath+14.3*Run+12*Drive+6.6*Drive*Drive);
  B+=V(6,-14.5,26)*Air;
  A=Mix(A,V(39+2*Sway,43,-19+1.7*Breath+.14*Pitch),FocusPose);
  B=Mix(B,V(20+2*Sway+9*Drive,-34-2*Breath,-50+2.1*Breath+4*Drive+8*Air),FocusPose);
  Blade=ArcMix(Blade,V(.37-.004*Pitch,.025+.016*Sway,1),FocusPose);
  PronateR=12;PronateL=-8-14*FocusPose;
  FlareL=12*FocusPose;
  if(Style==2&&!U.Type){
   // Elbows sit below the pauldrons. Let the free arm hang back as
   // the weapon moves up, then follow a little during a strafe.
   float Hold=FocusPose;
   A=Mix(A,V(45+1.6*Sway,37+1.3*Drive,-18+1.4*Breath+.27*Pitch),Hold);
   B=Mix(B,V(10+5*Drive+1.6*Sway,-38+2*Drive,-60+2*Breath+6*Air),Hold);
   Blade=ArcMix(Blade,FRotator(46+FMath::Clamp(Pitch,-27.f,38.f)*.82,4+Sway,0).Vector(),Hold);
   PronateR+=Hold*6;PronateL=-8-4*Hold;
   FlareL=4*Hold;
  }
 }else if(Knife){
  A=Mix(V(24.4+1.5*Breath,42.3,-48.5+Breath),V(23.5-28*Drive,39.6+5.3*Drive,-40.6-16.5*Drive+2.8*Drive*Drive),Run);
  B=Mix(V(47.7+1.1*Breath,-27.3,-20.5+Breath),V(23.5+28*Drive,-39.6+5.3*Drive,-40.6+16.5*Drive+2.8*Drive*Drive),Run);
  A=Mix(A,V(46,16.5,-17),Bend);
  B=Mix(B,V(55,-18.8,-14),Bend);
  Blade=V(.8,.44,-.13-.35*Drive).GetSafeNormal();
  Other=V(.92,-.39,.15+.26*Drive).GetSafeNormal();
  PronateR=53;PronateL=-42;
  if(Sneak>0){
   // Right knife trails the hip, the left screens the leading knee.
   A=Mix(A,V(-16-13*Drive,49,-42+4*Drive),Sneak);
   B=Mix(B,V(40+11*Drive,-37,-7-7*Drive),Sneak);
   Blade=ArcMix(Blade,V(.49,.68,-.41-.19*Drive),Sneak);
   Other=ArcMix(Other,V(.97,-.23,.12+.17*Drive),Sneak);
  }
 }else if(Archer){
  A=V(12.3+13.7*Run-29.4*Drive,37+12*Air,-62.7+13.4*Run-15.9*Drive+20*Air);
  B=V(22.4+15.1*Drive,-47.6-6*Drive*Drive,-56.1+13.4*Air+4.5*Drive);
  Blade=Front;
  // Cant the upper limb outboard and keep both tips clear of the ground.
  BowQ=Torso*FRotator(-21+6*Drive+2*Breath,-9,-26).Quaternion()*FRotator(0,-29,0).Quaternion();
  // Carry the unraised bow alongside the thigh. On the new shoulders
  // the previous cant swept the bottom limb through the moving mantle.
  // Keep its tip height and let the normal aim blend take over below.
  if(!U.Type){
   const V OldAxis=BowQ.RotateVector(Up);
   const double Outboard=OldAxis.Y*.12;
   const double Ahead=FMath::Sqrt(FMath::Max(0.,1.-OldAxis.Z*OldAxis.Z-Outboard*Outboard));
   BowQ=FRotationMatrix::MakeFromZY(V(Ahead,Outboard,OldAxis.Z),Right).ToQuat();
  }
  Loose=Swing?Ease((F-Hit+.03)/.11):0;
  DrawAmount=U.Mode==Draw?Ease(U.Charge):(Swing?(K>=0?1.f:U.Charge):.28f);
  constexpr float Elevation[]={4,39,7,47,-5,6,11,-6,-7,2};
  constexpr float Cant[]={-13,-21,35,19,-47,15,-7,48,-68,0};
  const float LiftBow=ArtId>=0?Elevation[K]*Blend+5*StrikeWeight:0;
  FQuat AimQ=FRotator(FMath::Clamp(Pitch+LiftBow,-56.f,69.f),0,ArtId>=0?Cant[K]*Blend:0).Quaternion();
  V Hold(54+27.5*DrawAmount,13.7,6.3);
  V Nock=Hold+V(-19-51*DrawAmount-9*Loose, -3.6,7.6);
  if(ArtId>=0)Nock+=V(-8,5,-3)*StrikeWeight;
  float Sweep=S(PI*BowRise);
  V Raise=AimQ.RotateVector(Hold)+V(20,-12,2)*Sweep;
  B=Mix(B,Torso.UnrotateVector(Raise),BowRise);
  A=Mix(A,Torso.UnrotateVector(AimQ.RotateVector(Nock)),BowRise);
  BowQ=FQuat::Slerp(BowQ,AimQ,BowRise);
  PronateR=-7-17*BowRise;PronateL=-24-17*BowRise;
 }else{
  // Carried on the outside of the arm, with the mace down by the belt.
  // Follow-through trails the stride. The heavier left arm moves less.
  const float Carry=C(Phase-.55f)*Pace*Run;
  const float Bob=Run*S(2*Phase-1.29f);
  const float Raise=FMath::Max(Bend,Bash?Blend:0.f);
  A=V(33.8+12*Drive,39.3-2.7*Drive,-39.5+Breath+7*Run+7*Drive);
  Blade=Torso.RotateVector(V(.58+.22*Drive,.33-.1*Run,.71+.11*Drive)).GetSafeNormal();
  if(Style==5){
   A=V(30.5+10.5*Drive+1.1*Sway,36.7+2.3*Sway,-45+Breath+8.3*Run+6.3*Drive-1.6*Bob);
   Blade=Torso.RotateVector(V(.48+.22*Carry,.4-.12*Run+.04*Sway,.83-.15*Carry)).GetSafeNormal();
  }
  B=V(31-8*Carry+1.6*Breath,-39-3.6*Run-1.5*Sway,-43+6*Run-4*Carry+Breath-Bob);
  A=Mix(A,V(29,43,-28),Raise);
  B=Mix(B,V(46,-22,-8+Breath),Raise);
  Blade=ArcMix(Blade,V(.64,.44,.69),Raise);
  ShieldYaw=FMath::Lerp(Twist-79.f+5*Carry-2*Sway,-7.f,Raise);
  ShieldRoll=FMath::Lerp(25.f-9*Run+4*Carry,-6.f,Raise);
  ShieldPitch=FMath::Lerp(-7.f+Breath+2*Bob,7.f,Raise);
  if(Bash){
   // Coil under the rim before punching it forward at the hit frame.
   B+=V(-11,-6,-5)*Coil+V(16,2,5)*StrikeWeight;
   A+=V(-14,8,7)*Blend;
  }else if(Style==5&&Swing&&!MaceBasic){
   A=Mix(A,V(29+16*Arc,30,52-23*Arc),Blend);
   Blade=ArcMix(Blade,V(.09,.16,1),Blend);
  }
 }
 if(Chart){
  A=Mix(A,Key.Grip,StrokeMix);
  B=Mix(B,Key.GuardHand,StrokeMix);
  FlareR=Key.Flares.X*StrokeMix;FlareL=Key.Flares.Y*StrokeMix;
  if(Knife){
   // Cut across the opposite shoulder, follow through with the body.
   float HandSide=K<0?Side:(K%2?-1:1);
   float Slash=HandSide*(72-147*Arc);
   if(HandSide>0)Blade=ArcMix(Blade,FRotator(18-39*Arc,Slash,0).Vector(),Blend);
   else Other=ArcMix(Other,FRotator(-12+32*Arc,Slash,0).Vector(),Blend);
   PronateR+=StrokeMix*(Key.Ang.X-PronateR);
   PronateL+=StrokeMix*(Key.Ang.Y-PronateL);
  }else{
   Blade=ArcMix(Blade,FRotator(Key.Ang.Y,Key.Ang.X,0).Vector(),StrokeMix);
   if(Magic)PronateR+=StrokeMix*(Key.Flares.Z-PronateR);
   else{
    ShieldYaw+=StrokeMix*(Key.Flares.Z-ShieldYaw);
    ShieldRoll+=StrokeMix*(5+FlareL*.25-ShieldRoll);
   }
  }
 }else if(Cyclone){
  A=Mix(A,V(60,9+8*S(PhaseWind),-11+13*S(PhaseWind-.6)),Blend);
  Blade=ArcMix(Blade,FRotator(-5+13*S(PhaseWind-.95),-15+17*C(PhaseWind),0).Vector(),Blend);
  FlareR+=25*Blend;FlareL+=16*Blend;
 }else if(Spin){
  A=Mix(A,Knife?V(29,72,-24):V(61,21,-16+(K==8?23:9)*S(F*2*PI)),Blend);
  B=Mix(B,V(9,-78,-19),Blend);
  Blade=ArcMix(Blade,V(.64,.79,(K==8?.54:.14)*S(F*2*PI)),Blend);
  Other=ArcMix(Other,-Right,Blend);
 }
#include "ArtHands.inl"
 if(!Shared&&!Archer)B+=V(-17,-14,11)*Flinch;
 A+=V(-6,10,12)*Flinch;
 if(Rolling){
  A=Mix(A,V(31,34,-18),Tuck);B=Mix(B,V(34,-27,-8),Tuck);
  Blade=ArcMix(Blade,V(-.85,.28,.4),Tuck);
 }
 if(Gathering){
  Shared=Hew||Job==0;
  FlareR=FlareL=12+22*LiftTool;PronateR=PronateL=0;
  if(Hew){
   A=V(38+19*ToolStrike-9*LiftTool,9+12*LiftTool,-24+60*LiftTool+21*ToolStrike);
   Blade=FRotator(38+48*LiftTool-(Job==4?41:56)*ToolStrike,6*LiftTool,0).Vector();
  }else if(Job==0){
   float Cast=Ease((Labor-.08f)/.13f)*(1-Ease((Labor-.82f)/.15f));
   A=V(32+15*Cast,9,-19+5*S(PI*Labor*4));
   Blade=FRotator(57-45*Cast+4*S(Labor*23),0,0).Vector();
  }else{
   A=V(33+16*ReachLow,14+10*S(Labor*12),-27);
   B=V(25,-35,-43);
   Blade=FRotator(Job==3?-23:-55,12*S(Labor*12),0).Vector();
  }
 }
 // The Wyrmguard cuff is 19 cm along local -Y from the fist.
 // Solve the entire plate and forearm as a unit. Project the target elbow
 // onto the upper-arm sphere, preserving both the grip and strap alignment.
 V BraceElbow=V::ZeroVector;
 if(BracedGrip){
  const float PunchShield=Bash?StrikeWeight:0.f;
  const float ReachShield=FMath::Max(Bend,Bash?Blend:0.f);
  const float Absorb=Flinch+Land*.38f;
  L+=Torso.RotateVector(V(3*ReachShield+4*PunchShield-3*Absorb,
                            -2*ReachShield,2*ReachShield+3*PunchShield-2*Absorb));
  V ShieldElbow=V::ZeroVector;
  if(BodyCut>0){
   // The unarmed elbow in the take barely moves on the one-handed
   // opener. Carry its lift into a deliberate shield counterweight:
   // tuck forward on the gather, peel down and out through contact.
   const V LocalArm=Cut.Chest.UnrotateVector(Cut.Pole[1]);
   const float Lift=Sat((LocalArm.Z+.85)/1.35);
   const float Reach=FMath::Clamp(float(LocalArm.X),-.7f,.85f);
   const float LagYaw=FMath::Clamp(float(Cut.Chest.Rotator().Yaw)*-.24f,-16.f,19.f);
   const float CatchGuard=Cut.Brace;
   ShieldYaw+=BodyCut*(LagYaw+8*Reach-17+41*CatchGuard);
   ShieldRoll+=BodyCut*(6*Reach-12*Lift-10-18*CatchGuard);
   ShieldPitch+=BodyCut*(13*Lift-4*Reach-2+15*CatchGuard);
   ShieldElbow=Torso.RotateVector(V(-13+28*CatchGuard+8*Reach,
                                   -24+9*CatchGuard-4*Lift,-25+12*CatchGuard+15*Lift));
  }
  const float Facing=FMath::Clamp(ShieldYaw-Twist-7*PunchShield,-109.f,-26.f);
  const float Cant=FMath::Clamp(ShieldRoll+4*Absorb-8*Air,-24.f,32.f);
  ShieldQ=Torso*FRotator(ShieldPitch-7*PunchShield,Facing,Cant).Quaternion();
  const V ForwardFace=ShieldQ.RotateVector(Front);
  const V Bracer=ShieldQ.RotateVector(Right)*(V::Dist(Joint(9),Joint(10))+V::Dist(Joint(10),Joint(11)));
  V TargetElbow=Centre+Torso.RotateVector(B)-Bracer-L;
  TargetElbow=Mix(TargetElbow,ShieldElbow,BodyCut);
  // Keep the back edge clear of the shoulder even on crossing strikes.
  TargetElbow+=ForwardFace*FMath::Max(0.,19.-(TargetElbow|ForwardFace));
  BraceElbow=L+TargetElbow.GetSafeNormal()*V::Dist(Joint(8),Joint(9));
  B=BraceElbow+Bracer;
 }
 A=Centre+Torso.RotateVector(A);
 if(!BracedGrip)B=Centre+Torso.RotateVector(B);
 // Transfer the recorded arm swing through the tool grips. The braced
 // forearm and both hands on the greatsword must satisfy rigid constraints.
 float RightArm=0,LeftArm=0;
 if(ArmCapture>0)
 {
  auto Fist=[&](int Wrist,int Part)
  {
   return Hip+Recorded[Wrist].GetLocation()-Recorded[0].GetLocation()+
          Recorded[Wrist].GetRotation().RotateVector(Joint(Part+1)-Joint(Part));
  };
  const V HandR=Fist(7,6),HandL=Fist(12,10);
  RightArm=ArmCapture*(Archer?.94f:Knife?.84f:BracedGrip?.38f:Magic?.31f:0.f);
  LeftArm=ArmCapture*(Magic?.96f:Knife?.84f:Archer?.46f:0.f);
  A=Mix(A,HandR,RightArm);
  B=Mix(B,HandL,LeftArm);
  if(Shared&&!Bo)
  {
   // Carry from the shoulder. Transfer a fraction of the recorded
   // excursion to the shared grip without separating the hands.
   const V Contact=Centre+Torso.RotateVector(V(0,30.7,20.7));
   A+=((HandR-R)+(HandL-L)*.35+Up*69).GetClampedToMaxSize(47)*(.20*ArmCapture);
   Blade=ArcMix(Blade,Contact-A,ArmCapture);
  }
 }
 if(CutWeight>0){
  A=Mix(A,Hip+Cut.Hand[0],CutWeight);
  if(Heavy&&BasicCut&&F>.615f){
   // Go around the outside of the guard on the way to the shoulder.
   // The shortest arc from a low guard can run underneath the boots.
   const V Via=V(.37,U.Variant==2||U.Variant==0?-.7:.7,.79).GetSafeNormal();
   Blade=ArcMix(ArcMix(Blade,Via,CutWeight),ArcMix(Via,Cut.Axis[0],CutWeight),CutWeight);
  }else Blade=ArcMix(Blade,Cut.Axis[0],CutWeight);
  if(Knife||SpellCaptured){
   B=Mix(B,Hip+Cut.Hand[1],CutWeight);
   Other=ArcMix(Other,Cut.Axis[1],CutWeight);
  }
 }
 double GripSpan=17.,PointLead=144.;
 float LeftLock=1.f;
 if(Bo){
  // The walking staff lands outside the right boot. The free arm keeps
  // its gait until the weapon rolls across the body into the other palm.
  const float Step=C(Phase-.48f)*Run;
  const float LiftPole=FMath::Max(0.f,S(Phase-.48f))*Run;
  const V Carry=V(34-11*Step,41,111+2*Breath+8*LiftPole);
  const V Upright=V(-.07+.14*Step-.15*Fast,.015,1).GetSafeNormal();
  const V GuardAxis=FRotator(19+9*Bend+3*Breath,76+10*Bend,0).Vector();
  const V GuardGrip=Centre+V(43+2*Drive,20,-16+13*Bend+Breath);
  A=Mix(Carry,Mix(GuardGrip,Centre+Form.Handle,Form.Weight),BoGuard);
  Blade=ArcMix(Upright,ArcMix(GuardAxis,FRotator(Form.Elevation,Form.Heading,0).Vector(),Form.Weight),BoGuard);
  A=Mix(A,V(33,42,111-LeapZ),Form.Post);
  if(Form.PressDown>0){
   // Push up the planted staff, letting the upper hand slide to its tip.
   A=Mix(A,Form.Cap()-Up*(85-76*Ease((F-.06f)/.079f)),Form.PressDown);
  }
  if(Form.Brace>0){
   // Sky Kick pushes off a fixed cap while the body overtakes it. Release
   // the shaft before the extended heels would lever it out of reach.
   const double Travel=K==4?U.Aim.Size2D():0.;
   const double Anchor=Travel*(.375-Ease((F-.10f)/.4f));
   A=Mix(A,V(23,47,105-LeapZ*.44),Form.Brace);
   Blade=ArcMix(Blade,V(19-Anchor,0,100+LeapZ*.56),Form.Brace);
  }
  if(Form.Post>0){
   // Match the non-rush RoadDash displacement. The pole tilts over its
   // planted foot while the capsule catches up with the two raised boots.
   const double Remaining=U.Aim.Size2D()*(1-Ease((F-.09f)/.47f));
   Blade=ArcMix(Blade,V(-Remaining,0,106),Form.Post);
  }
  A=Mix(A,Centre+V(26,22,-18),Tuck);
  Blade=ArcMix(Blade,Right,Tuck);
  PointLead=FMath::Lerp(105.,85.+(Form.Lead-85)*Form.Weight,double(BoGuard));
  GripSpan=42.+(Form.Span-42)*Form.Weight;
  const V SwingHand=Centre+Torso.RotateVector(V(12+24*Drive,-38,-59+15*Run-10*Drive));
  B=Mix(SwingHand,Centre+Form.Free,Form.Release);
  LeftLock=FMath::Max(Tuck,Ease((BoGuard-.11f)/.8f)*(1-Form.Release));
  FlareR=BoGuard*(15+12*Form.Reach+25*Form.Prayer);
  FlareL=BoGuard*(11+16*Form.Reach+29*Form.Prayer);
  PronateR=16+27*BoGuard-11*Form.Prayer;
  PronateL=-14-24*LeftLock+50*Form.Palm;
 }
 // Project both arm spans as a pair before solving the elbow poles.
 constexpr double Reach=69.8;
 auto ClampHand=[&](V Root,V Grip){
  return Root+(Grip-Root).GetClampedToMaxSize(Reach);
 };
 // Wyrmbrand has 143 cm of steel above the grip. Anchor its point
 // to the actual ground contact across squash, recoil and withdrawal.
 if(Smash&&U.Hit&&F<.77f){
  const float Pin=1-Ease((F-.65f)/.12f);
  const V Plant=SwordCast==1?Ground(SwordOrigin+Dir(CastYaw)*195)+Up*4:QuakePoint;
  V Mark=Body->GetActorQuat().UnrotateVector(Plant-U.Feet())-Up*6;
  V Ray=(Mark-A).GetSafeNormal();
  A=Mix(A,Mark-Ray*143,Pin);
  Blade=ArcMix(Blade,Ray,Pin);
 }
 if(Shared){
  const V LoosePalm=B;
  for(int J=0;J<4;J++){
   if(Form.Trained){
    // Keep the whole shaft outside the tunic as the hands trade leverage.
    // Correct the pair together, then solve both elbows against that line.
    auto ClearShaft=[&](V From,double Radius){
     const double Along=FMath::Clamp((From-A)|Blade,PointLead-2*HalfBo,PointLead);
     const V Away=A+Blade*Along-From;
     const double Gap=Away.Size();
     if(Gap<Radius&&Gap>.01)A+=Away*((Radius-Gap)*Form.Weight/Gap);
    };
    ClearShaft(Hip,18);
    ClearShaft(Mix(Spine,Centre,.39),22);
    ClearShaft(Centre,21);
    ClearShaft(Head+Up*10,17);
   }
   A=ClampHand(R,A);
   const V Adjusted=ClampHand(L,A-Blade*GripSpan)+Blade*GripSpan;
   A=LeftLock<1.f?Mix(A,Adjusted,LeftLock):Adjusted;
  }
  B=Bo?ClampHand(L,Mix(LoosePalm,A-Blade*GripSpan,LeftLock)):A-Blade*GripSpan;
  if(Bo){
   // Slide the shaft through the grip to plant the lower ferrule. Test
   // the actual rotated axis so a flip cannot send a cap through the floor.
   const double Rise=Full.RotateVector(Blade).Z;
   const double Height=Mid.Z+Full.RotateVector(A-Mid).Z+LeapZ-71*Down-31*Tuck;
   if(Rise>.06){
    const double Rest=2*HalfBo-(Height-5)/Rise;
    const double Plant=FMath::Max((1.f-BoGuard)*Ease((Rise-.73)/.23)*(1-Run*.72f),FMath::Max(Form.Post,Form.Brace))*(1-Tuck)*(1-Down);
    PointLead=FMath::Lerp(FMath::Max(PointLead,Rest),Rest,double(Plant));
   }else if(Rise<-.06)PointLead=FMath::Min(PointLead,(Height-5)/-Rise);
   PointLead=FMath::Clamp(PointLead,24.,184.);
   if(Form.Trained)PointLead=FMath::Min(PointLead,2*HalfBo-GripSpan*LeftLock-6.);
  }
 }else{A=ClampHand(R,A);if(!BracedGrip)B=ClampHand(L,B);}
 if(GreatBasic){
  // Glide around the fixed palm. Keep the full sideways motion but
  // share the forward reach with the elbow so it can still unfold.
  const FQuat Flex=Chest*Torso.Inverse();
  auto Glide=[&](V Root,V Grip,int J){
   const V Target=Spine+Flex.RotateVector(Root-Spine)+Chest.RotateVector(Cut.Arm[J].ShoulderGlide)*BodyCut;
   const double ReachBefore=V::Dist(Root,Grip);
   const double ReachAfter=FMath::Min(V::Dist(Target,Grip),FMath::Max(ReachBefore,67.5));
   return Grip+(Target-Grip).GetSafeNormal()*FMath::Lerp(ReachBefore,ReachAfter,.46);
  };
  R=Glide(R,A,0);
  L=Glide(L,B,1);
  Torso=Chest;
 }
 auto Arm=[&](int I,V Root,V Hand,float Sign,float ElbowLift,float ArmRoll){
  V Pole=Shared?V(-.4,Sign*.66,-1):V(-.93,Sign*.48,-1);
  if(Magic&&Sign<0)Pole=Mix(V(-1.25,-.33,-.78),V(-.95,-.59,-.94),FocusPose);
  if(Style==2&&!U.Type)Pole=Mix(Pole,Sign>0?V(-.38,.46,-1.16):V(-1,-.4,-.72),FocusPose);
  Pole=Torso.RotateVector(FRotator(0,0,-Sign*ElbowLift).RotateVector(Pole));
  if(Archer)Pole=Mix(Pole,Sign>0?V(-.16,1,.10):V(-.77,-1,-.55),BowRise);
  if(ArmCapture>0)
  {
   const int E=Sign>0?6:11;
   const V Measured=Recorded[E].GetLocation()-Recorded[E-1].GetLocation();
   Pole=Mix(Pole,Measured.GetSafeNormal(),Sign>0?RightArm:LeftArm);
  }
  if(CutWeight>0){
   const int J=Sign>0?0:1;
   // Keep a little anatomical pole bias for near-straight elbows.
   Pole=Mix(Pole,Cut.Pole[J],CutWeight*.86);
  }
  double Upper=V::Dist(Joint(I),Joint(I+1));
  double Lower=V::Dist(Joint(I+1),Joint(I+2));
  double Palm=V::Dist(Joint(I+2),Joint(I+3));
  V Elbow=BracedGrip&&Sign<0?BraceElbow:Hinge(Root,Hand,Pole,Upper,Lower+Palm);
  V Axis=(Hand-Elbow).GetSafeNormal();
  V RestFore=Joint(I+2)-Joint(I+1);
  FQuat UpperQ=Torso*AimBone(Joint(I+1)-Joint(I),Torso.UnrotateVector(Elbow-Root));
  FQuat ForeQ=FQuat(Axis,FMath::DegreesToRadians(double(ArmRoll)))*UpperQ*AimBone(RestFore,UpperQ.UnrotateVector(Axis));
  FQuat PalmQ=ForeQ*AimBone(Joint(I+3)-Joint(I+2),RestFore);
  if(BracedGrip||Bo||PairedKnives){
   // The fist closes around the local vertical handle. Share the roll
   // with the bracer, without bending the wrist away from the forearm.
   V Handle=PairedKnives&&Sign<0?Other:Sign<0&&!Bo?ShieldQ.RotateVector(Up):Blade;
   V Thumb=V::VectorPlaneProject(PalmQ.RotateVector(Front),Axis).GetSafeNormal();
   V GripUp=V::VectorPlaneProject(Handle,Axis);
   double Lock=Sign<0&&BracedGrip?1.:Ease((GripUp.Size()-.4)/.45);
   if(PairedKnives)Lock*=CutWeight;
   if(Bo&&Sign<0)Lock*=LeftLock;
   GripUp.Normalize();
   double TurnGrip=FMath::Atan2((Thumb^GripUp)|Axis,Thumb|GripUp);
   // Avoid a half-turn when a strike briefly points along the forearm.
   if(Sign>0||Bo||PairedKnives)TurnGrip*=1-Ease((FMath::Abs(TurnGrip)-1.6)/1.45);
   FQuat AlignGrip(Axis,TurnGrip*Lock);
   ForeQ=AlignGrip*ForeQ;PalmQ=AlignGrip*PalmQ;
  }
  if(!PairedKnives&&BodyCut>0&&(!BracedGrip||Sign>0)){
   Cut.Arm[Sign>0?0:1].Fit(I,Root,Hand,BodyCut,Heavy&&BasicCut,Elbow,UpperQ,ForeQ,PalmQ);
  }
  if(Bo&&Sign<0&&Form.Palm>0){
   // Extend the open hand from the wrist, never detach it from the forearm.
   const V AcrossPalm=PalmQ.RotateVector(Joint(I+3)-Joint(I+2));
   const V Lifted=ArcMix(AcrossPalm,Up,.81*Form.Palm)*AcrossPalm.Size();
   PalmQ=AimBone(AcrossPalm,Lifted)*PalmQ;
   Hand+=Lifted-AcrossPalm;
  }
  Bone(I,Joint(I),Root,UpperQ);
  Bone(I+1,Joint(I+1),Elbow,ForeQ);
  Bone(I+2,Joint(I+3),Hand,PalmQ);
  // Civilian shoulder pads belong on the clavicle. The Barrow sabre
  // instead occupies that same mesh slot and follows the hand.
  if(U.Type&&U.Type!=4){
   Bone(I+3,Joint(I+3),Hand,AimBone(V(57.71,33.32,-42.45),Sign>0?Blade:Other));
  }else{
   // Pauldrons ride the scapula and follow just part of the humeral arc.
   double Rise=Sat((Elbow.Z-Root.Z+25)/49.);
   Bone(I+3,Joint(I),Root,FQuat::Slerp(Torso,UpperQ,.22+.24*Rise));
  }
 };
 Arm(4,R,A,1,FlareR,PronateR);
 Arm(8,L,B,-1,FlareL,PronateL);
 if(Form.Stake>0){
  // During the perch, neither palm owns the shaft. Pin both ends in
  // floor space, then let the ankle flick the pole up outside the hip.
  // Blend its midpoint to the reaching hand as the catch finishes.
  const V Floated=Mix(Form.Cap()-Up*HalfBo,V(3,53,122),Form.FlickUp);
  const V Shaft=ArcMix(Up,FRotator(172,11,0).Vector(),Form.FlickUp);
  const V MidGrip=Mix(A+Blade*(PointLead-HalfBo),Floated,Form.Stake);
  Blade=ArcMix(Blade,Shaft,Form.Stake);
  PointLead=FMath::Lerp(PointLead,HalfBo,double(Form.Stake));
  A=MidGrip-Blade*(PointLead-HalfBo);
 }
 float EdgeRoll=HighCut?86*Blend:(RushCut?-31*Blend:(Heavy?-23+39*Blend:14*Blend));
 // Local Y spans the sharp edges. Roll about the handle so an oblique
 // cut presents its edge to the target, including the left dagger.
 auto Steel=[&](int J,V Axis,float Roll){
  const FQuat Base=AimBone(Up,Axis)*FRotator(0,Roll,0).Quaternion();
  if(!BasicCut||CutWeight<=0||Cut.Flat[J].IsNearlyZero())return Base;
  const double Lock=Ease((Cut.Flat[J].Size()*CutWeight-.4)/.6);
  const FQuat Aligned=FRotationMatrix::MakeFromZX(Axis,Cut.Flat[J]).ToQuat();
  return FQuat::Slerp(Base,Aligned,Lock);
 };
 FQuat WeaponQ=Steel(0,Blade,EdgeRoll);
 if(Gathering)Place(HandTool,V::ZeroVector,A,FRotator(Blade.Rotation().Pitch-90,Blade.Rotation().Yaw,0).Quaternion());
 // Keep the original socket and its 144 cm trail convention. The model
 // is a child of that socket so ragdoll and fitting-room transfers follow.
 const double SocketScale=PointLead/144.;
 Place(U.Weapon,V::ZeroVector,Archer?B:A,Archer?BowQ:WeaponQ,SocketScale);
 if((Player||Portrait)&&U.Weapon){
  if(Bo&&!U.MonkMesh){
   if(!Units[0].MonkMesh)Units[0].MonkMesh=MakeBo(Units[0],Host);
   U.MonkMesh=Units[0].MonkMesh;
  }
  if(Ash&&!U.AshMesh){
   if(!Units[0].AshMesh)Units[0].AshMesh=MakeAsh(Units[0],Host);
   U.AshMesh=Units[0].AshMesh;
  }
  if(Frost&&!U.FrostMesh){
   if(!Units[0].FrostMesh)Units[0].FrostMesh=MakeFrostborn(Units[0],Host);
   U.FrostMesh=Units[0].FrostMesh;
  }
  if(U.MonkMesh||U.AshMesh||U.FrostMesh)U.Weapon->SetHiddenInGame(Bo||Ash||Frost);
  if(U.MonkMesh){
   U.MonkMesh->SetVisibility(Bo);
   if(Bo)U.MonkMesh->SetRelativeTransform(FTransform(FQuat::Identity,
        Up*((PointLead-HalfBo)/SocketScale),V(1,1,1./SocketScale)));
  }
  if(U.AshMesh)U.AshMesh->SetVisibility(Ash);
  if(U.FrostMesh)U.FrostMesh->SetVisibility(Frost);
  if(Frost)PulseRelic(U.FrostMesh,false,Player?Time:FittingTime,true);
  if(Bo||Ash)PulseRelic(Bo?U.MonkMesh:U.AshMesh,Bo,Player?Time:FittingTime);
 }
 Place(U.Off,V::ZeroVector,B,BracedGrip?ShieldQ:Knife?Steel(1,Other,0):FRotator(5,ShieldYaw,ShieldRoll).Quaternion());
 if(Archer){
  // Leave a channel between the back and the moving cloak. Keep the base
  // out on the hip so the cape does not sweep through the arrow case.
  const bool Draped=U.Mesh[0]&&U.Mesh[0]->GetStaticMesh();
  const V Mount=Draped?V(-23,30,-2.6):V(-37.5,24.4,-2.6);
  Place(U.Quiver,V::ZeroVector,Hip+Pelvis.RotateVector(Mount),Pelvis*AimBone(Up,Draped?V(-.04,.31,.95):V(-.037,.52,.84)));
  V RestString=B+BowQ.RotateVector(V(-19,0,0));
  V Pull=Mix(RestString,A,BowRise*(1-Loose));
  for(int J=0;J<2;J++){
   V Nock=B+BowQ.RotateVector(V(-19,0,J?-83:83));
   V Segment=Pull-Nock;
   Place(U.BowString[J],V::ZeroVector,Nock,AimBone(Up,Segment),Segment.Size()*.01);
  }
  if(U.Arrow){
   U.Arrow->SetVisibility(!Gathering&&BowRise>.57&&Loose<.32);
   Place(U.Arrow,V::ZeroVector,Pull,AimBone(Up,BowQ.RotateVector(Front)));
  }
 }
 if(!U.Type){CapeDt=D;CapeBasis=Full;DriveHero(U);}
 U.Posed=true;
}
