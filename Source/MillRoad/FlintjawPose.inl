// Flintjaw's pursuit uses the same joints and two-link IK as his attacks.
// Hip and boot targets are in the unscaled rig. Grip targets ride the chest,
// while the maul follows a slower arc in the direction of travel.
struct FlintFrame{
 V Hip,Belt,Chest,Look;
 V Grip,Fist,Maul,Flares;
 V RightBoot,LeftBoot; // stride, clearance, toe pitch
 float Width;
};
FlintFrame FlintBlend(const FlintFrame& A,const FlintFrame& B,float T){
 return {
  Mix(A.Hip,B.Hip,T),Mix(A.Belt,B.Belt,T),Mix(A.Chest,B.Chest,T),Mix(A.Look,B.Look,T),
  Mix(A.Grip,B.Grip,T),Mix(A.Fist,B.Fist,T),Mix(A.Maul,B.Maul,T),Mix(A.Flares,B.Flares,T),
  Mix(A.RightBoot,B.RightBoot,T),Mix(A.LeftBoot,B.LeftBoot,T),FMath::Lerp(A.Width,B.Width,T)
 };
}

// Plant the left boot, throw the head up for the roar, then lower the
// armored shoulder and load the rear leg before breaking into the run.
FlintFrame FlintBrace(float Age){
 const float Stamp=Ease(Age/.18f);
 const float Roar=Ease((Age-.10f)/.15f)*(1-Ease((Age-.34f)/.19f));
 const float Coil=Ease((Age-.34f)/.29f);
 return {
  {-2-6*Coil,-5*Stamp+11*Coil,75+12*Roar-6*Coil},
  {-7-7*Coil,14+6*Stamp,-3-3*Coil},
  {-27+24*Roar-16*Coil,13+18*Coil,-4-10*Coil},
  {-4+29*Roar-8*Coil,2+4*Coil,-2-3*Coil},
  {25-24*Roar-36*Coil,50+23*Roar,-42+18*Roar-2*Coil},
  {38-22*Roar+9*Coil,-45-24*Roar+12*Coil,-29+10*Roar+16*Coil},
  {37-25*Roar-32*Coil,67+36*Roar+74*Coil,0},
  {18+25*Roar,14+23*Roar+10*Coil,0},
  {-25,0,8*Coil},{14+16*Stamp,12*S(PI*Stamp),-9*S(PI*Stamp)},23.f
 };
}

// Left contact at 0, right at .5. The planted sole travels back at the
// exact speed of the capsule. Roll off the toe, tuck, drive the knee,
// extend, then sweep back at ground speed before the heel lands again.
V FlintBoot(double T,double Stride){
 constexpr double Support=.255;
 const V Heel(31,0,-11),Toe(31-Stride*Support,0,51);
 if(T<Support){
  const double U=T/Support;
  return V(31-Stride*T,0,-11*(1-Ease(U/.20))+51*Ease((U-.46)/.54));
 }
 const V Tuck(-64,26,71),Knee(-13,27,39),SwingOut(48,12,-15);
 const V Push(-Stride,0,0),Lift(43,110,0),Drive(398,-70,-244),Drop(48,-83,-55);
 if(T<.41)return FMath::CubicInterp(Toe,Push*.155,Tuck,Lift*.155,(T-Support)/.155);
 if(T<.63)return FMath::CubicInterp(Tuck,Lift*.22,Knee,Drive*.22,(T-.41)/.22);
 if(T<.85)return FMath::CubicInterp(Knee,Drive*.22,SwingOut,Drop*.22,(T-.63)/.22);
 return FMath::CubicInterp(SwingOut,Drop*.15,Heel,Push*.15,(T-.85)/.15);
}

FlintFrame FlintBound(const Unit& U){
 const auto& H=U.HuntRun;
 const double Step=FMath::Fmod(double(H.Stride),1.);
 const float Phase=2*PI*Step;
 // The pelvis drops sharply under each foot. Chest, chin and heavy
 // weapon lag the footfalls by different amounts.
 const float Brace=C(Phase-.22f),Pump=C(Phase-.54f),Drag=C(Phase-.93f);
 const float Pound=C(2*Phase-1.17f),Nod=C(2*Phase-1.82f);
 const float Check=H.Phase==FlintPhase::Skid?1.f:H.Phase==FlintPhase::Rush?Ease(H.Age/.145f):0.f;
 const float Arms=1-.72f*Check;
 const double Cycle=620./U.Size();
 return {
  {2-2*Pound+Check*5,-5*Pump,82-8*Pound-8*Check},
  {-12-4*Pound,15*Brace,6*Pump},
  {-34-5*Nod-17*Check,(-18*Pump+4)*Arms+31*Check,8*Brace+U.TurnBank*17-16*Check},
  {-5-4*C(2*Phase-2.2f)-6*Check,-4*Drag+9*U.TurnBank+5*Check,2*Pump-4*Check},
  {14+32*Pump*Arms-33*Check,47-5*Pump,-40+13*Pump*Arms},
  {16-36*Pump*Arms+21*Check,-42-4*Pump*Arms+12*Check,-33-19*Pump*Arms+18*Check},
  {15+18*Drag*Arms-18*Check,116-32*Drag*Arms+27*Check,0},
  {20-15*Pump*Arms,18+19*Pump*Arms+12*Check,0},
  FlintBoot(FMath::Fmod(Step+.5,1.),Cycle),FlintBoot(Step,Cycle),16.f+3*Check
 };
}

float FlintMotion(const Unit& U,FlintFrame& Out){
 const auto& H=U.HuntRun;
 if(H.Phase==FlintPhase::Brace){Out=FlintBrace(H.Age);return Ease(H.Age/.115f);}
 Out=FlintBound(U);
 if(H.Phase==FlintPhase::Run&&H.Age<.12f){
  Out=FlintBlend(FlintBrace(.68f),Out,Ease(H.Age/.12f));
 }else if(H.Phase==FlintPhase::Skid){
  // Dig in with whichever leg was leading at commitment. A shoulder
  // connection recoils upright. A miss pitches the whole body forward.
  const float T=Sat(H.Age/(H.Connected?.32f:.62f));
  const float SnapBack=S(PI*Sat(T/.76f));
  const float Loss=H.Connected?-1.f:1.f;
  const bool LeftFirst=Out.LeftBoot.X>Out.RightBoot.X;
  const V Lead(39,0,-7*(1-Ease(T/.35f))),Trail(-32,0,29*SnapBack);
  const FlintFrame Brake={
   {-6+8*Loss*SnapBack,LeftFirst?-6.:6.,68+10*T},
   {-10,LeftFirst?17.:-17.,0},
   {-25-24*Loss*SnapBack,19-34*SnapBack,-8+17*SnapBack},
   {-5-12*Loss*SnapBack,3-9*SnapBack,4*SnapBack},
   {12+29*SnapBack,54,-36},{28,-55,-31+19*SnapBack},
   {4+16*T,129-55*SnapBack,0},{29,37,0},
   LeftFirst?Trail:Lead,LeftFirst?Lead:Trail,24.f
  };
  Out=FlintBlend(Out,Brake,Ease(T/.31f));
  return 1-Ease((T-.53f)/.47f);
 }
 return 1;
}
