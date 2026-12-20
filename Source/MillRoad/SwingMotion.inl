// T.C. Sword, retargeted through HeroBake to the same attachment rig as
// FirstStride. In-place tracks only. Attack owns every gameplay clock.
struct FCutFrame {
 FTransform Bone[15]; // core, both arms, then both legs for melee
};
struct FCut {
 TArray<FCutFrame> Frames;
 TArray<float> Distance;
 float Contact=0,AtContact=0;
 int Channels=9; // Casts retain their upper-body layout.

 // At the end of the overhead wind-up one quarter of the source time
 // covers over half the blade travel. Measure that travel once. Blend a
 // distance clock with the performer's timing to soften the fastest part
 // without removing the load-up, acceleration or the exact contact pose.
 void Measure(bool IsSpell){
  const V Shaft=V(.9845,.0825,-.1549).GetSafeNormal()*110;
  V Previous=V::ZeroVector;
  Distance.Reserve(Frames.Num());
  for(const auto& Sample:Frames){
   const V Tip=IsSpell?Sample.Bone[5].GetLocation():Sample.Bone[5].TransformPosition(Shaft);
   const float Step=FMath::Max(.01f,float(V::Dist(Tip,Previous)));
   Distance.Add(Distance.IsEmpty()?0.f:Distance.Last()+Step);
   Previous=Tip;
  }
  const int A=int(Contact);
  AtContact=FMath::Lerp(Distance[A],Distance[A+1],Contact-A);
 }
 float Pace(float Frame,float Arc,float Amount) const {
  int A=0,B=Distance.Num()-1;
  while(B-A>1){
   const int M=(A+B)/2;
   if(Distance[M]<Arc)A=M;else B=M;
  }
  const float Fraction=Sat((Arc-Distance[A])/(Distance[B]-Distance[A]));
  return FMath::Lerp(Frame,A+Fraction,Amount);
 }

 FCutFrame At(float Time) const {
  const float Index=FMath::Clamp(Time,0.f,float(Frames.Num()-1));
  const int A=int(Index),B=FMath::Min(A+1,Frames.Num()-1);
  FCutFrame Result;
  for(int I=0;I<Channels;++I)Result.Bone[I].Blend(Frames[A].Bone[I],Frames[B].Bone[I],Index-A);
  return Result;
 }
};
template<int N>
bool LoadTakes(FCut (&Clips)[N],const TCHAR* File,uint32 Signature){
  TArray<uint8> Bytes;
  if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/File)))return false;
  FMemoryReader R(Bytes,true);
  uint32 Version=0;
  R<<Version;
  if(R.IsError()||Version!=Signature)return false;
  for(auto& Clip:Clips){
   Clip.Channels=Signature==0x3253524D?15:9;
   int32 Count=0;
   R<<Count<<Clip.Contact;
   if(R.IsError()||Count<8||Count>96||!(Clip.Contact>3&&Clip.Contact<Count-2)||
      R.TotalSize()-R.Tell()<Count*Clip.Channels*28)return false;
   Clip.Frames.SetNum(Count);
   for(auto& Frame:Clip.Frames)for(int J=0;J<Clip.Channels;++J){
    auto& T=Frame.Bone[J];
    float X[7];
    R.Serialize(X,sizeof(X));
    for(float Value:X)if(!FMath::IsFinite(Value))return false;
    const FQuat Q(X[3],X[4],X[5],X[6]);
    if(!Q.IsNormalized()||V(X[0],X[1],X[2]).GetAbsMax()>300)return false;
    T=FTransform(Q.GetNormalized(),V(X[0],X[1],X[2]));
   }
   Clip.Measure(Signature==0x3141524D);
  }
  return !R.IsError()&&R.AtEnd();
 }
struct FCutLibrary {
 FCut Clips[4];
 bool Valid=false;
 FCutLibrary(){
  Valid=LoadTakes(Clips,TEXT("Field/Swings.mrs"),0x3253524D);
  if(Valid){ROAD_LOG(Display,TEXT("ROAD melee capture verified 4 cuts"));}
  else {ROAD_LOG(Error,TEXT("Invalid melee capture, run Tools/BakeSwings.ps1"));}
 }
};
// Forward kinematics from the retargeted upper arm, forearm and hand.
// A grip correction swings the captured bend plane with the arm. The elbow
// is never reconstructed from an arbitrary outward/downward world vector.
struct FRecordedArm {
 FQuat Upper=FQuat::Identity,Fore=FQuat::Identity,Palm=FQuat::Identity;
 // Centimetres in chest space and degrees around the reach and forearm.
 V ShoulderGlide=V::ZeroVector;
 double ElbowFlare=0,WristRoll=0;
 void Blend(const FRecordedArm& Prior,float T,bool SharedGrip){
  Upper=FQuat::Slerp(Upper,Prior.Upper,T);
  // The two-handed return and diagonal differ by almost half a turn.
  // Keep the wrist relative to the forearm when blending them. Separate
  // world-space arcs can fold the palm back on itself mid-transition.
  const FQuat Wrist=SharedGrip?Fore.Inverse()*Palm:Palm;
  const FQuat PriorWrist=SharedGrip?Prior.Fore.Inverse()*Prior.Palm:Prior.Palm;
  Fore=FQuat::Slerp(Fore,Prior.Fore,T);
  Palm=FQuat::Slerp(Wrist,PriorWrist,T);
  if(SharedGrip){
   Palm=Fore*Palm;
   ShoulderGlide=Mix(ShoulderGlide,Prior.ShoulderGlide,T);
   ElbowFlare=FMath::Lerp(ElbowFlare,Prior.ElbowFlare,double(T));
   WristRoll=FMath::Lerp(WristRoll,Prior.WristRoll,double(T));
  }
 }
 void Fit(int I,V Root,V Hand,float Weight,bool Great,V& Elbow,FQuat& UpperQ,FQuat& ForeQ,FQuat& PalmQ)const{
  const V A=Upper.RotateVector(Joint(I+1)-Joint(I));
  const V B=Fore.RotateVector(Joint(I+2)-Joint(I+1));
  const V C=Palm.RotateVector(Joint(I+3)-Joint(I+2));
  const V Reach=Hand-Root;
  // On the two-handed cuts the blended forearm can point back along
  // the upper arm. Align each segment to the solved joint directly
  // instead of aiming that nearly cancelled sum across the guard.
  const FQuat Turn=Great?FQuat::Identity:AimBone(A+B+C,Reach);
  // Preserve wrist flexion until the grip would force a dislocation.
  // Straighten the wrist gradually for the last centimetres of reach.
  const double Margin=A.Size()+(B+C).Size()-Reach.Size();
  const FQuat Uncurl=FQuat::Slerp(FQuat::Identity,AimBone(C,B),1-Ease(Margin/4.));
  const V Lever=B+Uncurl.RotateVector(C);
  const V Aim=Reach.GetSafeNormal();
  V Fold=V::VectorPlaneProject(Turn.RotateVector(A),Aim);
  if(Great){
   // At the cross-body catch the recorded arm straightens in a different
   // direction from the grip. Transport a bent guard around the actual
   // reach so the elbow cannot switch sides as the recorded fold vanishes.
   const V Guard=AimBone(Front,Aim).RotateVector(V(0,I==4?.72:-.72,-1));
   Fold=FQuat(Aim,FMath::DegreesToRadians(ElbowFlare)).RotateVector(Guard+Fold/A.Size()*.52);
  }else{
   const V Bias=V::VectorPlaneProject(V(-.6,I==4?.85:-.85,-1),Aim).GetSafeNormal();
   Fold+=Bias*(2.5*(1-Ease(Fold.Size()/6.)));
  }
  // Rotate a unit elbow pole rather than interpolating elbow positions,
  // which would shorten both segments while entering a recorded pose.
  const V Prior=V::VectorPlaneProject(Elbow-Root,Aim);
  const V Pole=Prior.IsNearlyZero()?Fold:ArcMix(Prior,Fold,Weight);
  Elbow=Hinge(Root,Hand,Pole,A.Size(),FMath::Lerp(B.Size()+C.Size(),Lever.Size(),double(Weight)));
  const FQuat Swing=AimBone(Turn.RotateVector(A),Elbow-Root)*Turn;
  FQuat ReachQ=AimBone(Turn.RotateVector(Lever),Hand-Elbow)*Turn;
  // Rotate both segments about the elbow-to-grip line. The wrist can
  // turn over without displacing either fist from its place on the hilt.
  if(Great)ReachQ=FQuat((Hand-Elbow).GetSafeNormal(),FMath::DegreesToRadians(WristRoll))*ReachQ;
  UpperQ=FQuat::Slerp(UpperQ,Swing*Upper,Weight);
  ForeQ=FQuat::Slerp(ForeQ,ReachQ*Fore,Weight);
  PalmQ=FQuat::Slerp(PalmQ,ReachQ*Uncurl*Palm,Weight);
 }
};
struct FSwordTake {
 FRecordedArm Arm[2];
 V Rib=V::ZeroVector;
 // Carry anatomical angles across cuts, never the source stride.
 float KneeTurn[2]={},Heel[2]={};
 V Hip,Shoulder[2],Pole[2],Hand[2],Axis[2];
 FQuat Pelvis,Chest,Head;
 FQuat ChestFlex=FQuat::Identity;
 V Flat[2]={V::ZeroVector,V::ZeroVector}; // Weighted blade-face normals for the two hands
 float Weight=0;
 float Brace=0;

 void Crossfade(const FSwordTake& Prior,float T,bool SharedGrip){
  Brace=FMath::Lerp(Brace,Prior.Brace,T);
  Hip=Mix(Hip,Prior.Hip,T);
  Rib=Mix(Rib,Prior.Rib,T);
  Pelvis=FQuat::Slerp(Pelvis,Prior.Pelvis,T);
  Chest=FQuat::Slerp(Chest,Prior.Chest,T);
  if(SharedGrip)ChestFlex=FQuat::Slerp(ChestFlex,Prior.ChestFlex,T);
  Head=FQuat::Slerp(Head,Prior.Head,T);
  for(int J=0;J<2;++J){
   Arm[J].Blend(Prior.Arm[J],T,SharedGrip);
   KneeTurn[J]=FMath::Lerp(KneeTurn[J],Prior.KneeTurn[J],T);
   Heel[J]=FMath::Lerp(Heel[J],Prior.Heel[J],T);
   Shoulder[J]=Mix(Shoulder[J],Prior.Shoulder[J],T);
   Hand[J]=Mix(Hand[J],Prior.Hand[J],T);
   Flat[J]=Mix(Flat[J],Prior.Flat[J],T);
   Pole[J]=Mix(Pole[J],Prior.Pole[J],T);
   Axis[J]=ArcMix(Axis[J],Prior.Axis[J],T);
  }
 }
};

// The grip, blade face and two elbow solves share a single frame. Carry
// the outgoing point around the outside of each turn instead of pulling
// two opposing wrist poses through the centre of the character.
struct FGreatCut {
 int Take;
 double Tilt,Load,Release,Height,Reach,Wrap; // degrees, then centimetres
};
const FGreatCut& GreatCut(int Index){
 static constexpr FGreatCut Arc[]={
  {2, 16,119,88,113,52,51}, // shoulder sweep
  {1, 13,109,86,111,48,49}, // short return
  {3, 41,119,46,113,57,39}, // descending pair
  {3, 41,110,46,113,55,39},
  {3, 90,116,31,115,76,24}  // over the crown
 };
 static_assert(UE_ARRAY_COUNT(Arc)==GreatswordCount);
 return Arc[FMath::Clamp(Index,0,GreatswordCount-1)];
}
float BladeRecovery(float Phase){return 1-Ease((Phase-.615f)/.385f);}

// A gathering step, right boot back. The movement component already
// advances the body from 130 ms before contact to 45 ms after it. Let
// the left boot take that ground, then free the right toe to follow.
struct FGreatStride {
 V Shift=V::ZeroVector;
 V Ankle[2];
 FQuat Boot[2];
 float Support[2]{};

 void Sample(const Unit& U){
  const float T=U.Clock-U.Impact;
  const float Start=FMath::Min(.185f,U.Impact);
  const float Lead=Sat((T+Start)/(Start-.022f));
  // The shortened return still needs the rear sole down by the time
  // another swing can start. Hit stop freezes both steps with the cut.
  const float Gather=Sat((T+.008f)/FMath::Min(.16f,U.Duration*.58f-U.Impact+.008f));
  const float Push=Ease((T+.133f)/.12f);
  const float Roll=Push*(1.f-Ease(Gather));
  const float Lift=FMath::Square(S(PI*Lead));
  const float Follow=FMath::Square(S(PI*Gather));
  const float Coil=Ease((T+Start+.05f)/.11f)*(1-Ease((T+.095f)/.085f));
  // Transfer the belt over each supporting knee. Keep the diagonal
  // cuts wide, and stay centred for the final downward blow.
  const bool Crown=U.Variant==4;
  const float Side=Crown?0.f:U.Variant%2?-1.f:1.f;
  Shift=V(-3.*Coil,4.5*Coil-3.5*Roll,-2.5*Coil-2.*Roll);
  auto Step=[&](int J,float X,float Y,float Height,float Heading,float Pitch){
   const float Pivot=Pitch>0?19.4f:-7.1f;
   Boot[J]=FRotator(-Pitch,Heading,0).Quaternion();
   Ankle[J]=V(X,Y,Height)+Dir(Heading)*Pivot-Boot[J].RotateVector(V(Pivot,0,-10.2));
   Support[J]=Height<.001f?1.f:0.f;
  };
  Step(1,14+26*Ease(Lead),-19-3*Side,(Crown?12.f:9.f)*Lift,-9-5*Side,-11*Lift);
  Step(0,-12-28*Roll,18+2*Side,8*Follow,20+5*Side,35*Roll+8*Follow);
 }
};

// Borrow the plant and release from Bull Rush, stopping at its catch.
// The leading boot stays down. The back hip opens while the blade is
// still loaded, then the shoulders overtake it on the way through.
FQuat GreatTurn(FSwordTake& Cut,int Index,double Approach,double Past){
 const bool Crown=Index==4;
 const double Side=Index%2?-1.:1.;
 // Bring the load forward in time for the shorter wind-up. Both ends
 // stay fixed, including the pause while the edge crosses the target.
 const double Load=Approach+.13*FMath::Square(S(PI*Approach));
 const double Time=.4*Load+FMath::Min(.14,.84*Past);
 const StrokeKey Rush=Stroke(RushKeys,.4,Time/.80,.50);
 const double Drive=Ease((Approach-.54)/.46);
 const double Turn=Side*(Crown?.32:1.);
 const FRotator Belt=Cut.Pelvis.Rotator();
 Cut.Pelvis=FRotator(Belt.Pitch*.36,Turn*Rush.Ang.Z*.53,Belt.Roll*.27).Quaternion();
 Cut.Hip=V(3.+Rush.Shift.X*.62+4.*Drive,Turn*Rush.Shift.Y*.38,
           91.+Rush.Shift.Z*(Crown?.16:.34)-(Crown?10.:3.)*Drive);
 // Pitch toward the opponent independently of the shoulder heading.
 // On the cleave, stay tall until the hands clear the helmet.
 const double Lean=Crown?4.+.18*Rush.Spine.Y+24.*Drive:
                          4.+.72*Rush.Spine.Y+(Index<2?8.:12.)*Drive;
 const FQuat Pitch=FRotator(-Lean,0,Turn*Rush.Spine.Z*.20).Quaternion();
 return Pitch*FRotator(0,Turn*Rush.Spine.X*.91,0).Quaternion();
}

// Stagger the upper-body motion around the same crossing as the steel.
// Sample it on both takes so a buffered return inherits the actual catch.
void GreatUpperBody(FSwordTake& Cut,int Index,double Approach,double Past){
 const bool Crown=Index==4;
 const double Side=Index%2?-1.:1.;
 const double Load=1.-Ease((Approach-.46)/.54);
 const double Reach=Ease((Approach-.58)/.42)*(1.-Ease(Past/.18));
 const double Catch=Ease(Past/.16);
 const double Settle=1.-Ease((Past-.17)/.21);
 // Open the chest before the arms extend, then yield under the cut.
 // Keep the overhead centred, with both shoulders rising together.
 const double Open=Load-.55*Reach-.80*Catch;
 const double Tilt=Crown?0.:Side*(Index<2?2.:3.)*Open;
 Cut.ChestFlex=FRotator((Crown?3.5:1.6)*Open,Crown?0.:-Side*3.5*Reach,-Tilt).Quaternion();
 for(int J=0;J<2;++J){
  auto& Arm=Cut.Arm[J];
  const double Hand=J?-1.:1.;
  const double Lead=Hand*Side;
  const double Draw=Crown?0.:Lead*(Load-.3*Reach-Catch);
  const double Rise=Crown?5.5*Load-1.5*Catch:
     Lead*(Index<2?2.9:3.8)*(Load-.85*Catch);
  Arm.ShoulderGlide=V(3.1*Reach-4.*Draw,-Hand*(.7*Reach+.65*FMath::Abs(Draw)),Rise);
  // One elbow opens as its partner folds. Let the forearms finish
  // rolling after contact while the blade is crossing the far hip.
  const double Unfold=Ease((Approach-.71)/.29);
  const double Finish=Ease(Past/.13);
  Arm.ElbowFlare=Hand*(Crown?17.*Load-6.*Catch:
      Lead*(15.-19.*Unfold-10.*Finish)*Settle+4.*Reach);
  Arm.WristRoll=Hand*(Crown?6.*Load-5.*Finish:
      Lead*(6.-8.*Unfold-6.*Finish)*Settle);
 }
}

void GreatGrip(FSwordTake& Cut,int Index,float Approach,float Past,float Travel){
 const auto& Arc=GreatCut(Index);
 const double Side=Index%2?-1.:1.;
 const double Slope=FMath::DegreesToRadians(Arc.Tilt);
 const V Plane=Right*(Side*FMath::Cos(Slope))+Up*FMath::Sin(Slope);
 // Drive the pommel before the steel. Retain part of the actual measured
 // tip speed, anchored to the same damage frame as the source take.
 const double Lead=Sat((1.f-Approach)/.61f);
 const double Follow=Sat(Past/.18f);
 const double In=S(Lead*HALF_PI),Out=S(Follow*HALF_PI);
 const double Clock=In-Out;
 const double Progress=FMath::Lerp(Clock,double(Travel),.16*(1.-FMath::Abs(Clock)));
 const double Angle=FMath::DegreesToRadians(Progress*(Progress>0?Arc.Load:Arc.Release));
 const V Blade=Front*FMath::Cos(Angle)+Plane*FMath::Sin(Angle);
 const double Load=Ease((1.-Approach)/.60);
 const double Catch=Ease(Past/.20f);
 const double Press=1.-Load-Catch;
 // The raised guard and cross-body catch are close to the body. At
 // contact, allow both elbows to open out to the common reach limit.
 const V Shoulder=Cut.Hip+Cut.Shoulder[0];
 const V Support=Cut.Hip+Cut.Shoulder[1];
 const double Pull=Index==4?17.:Index==1?29.:21.;
 V Grip=Up*Arc.Height+Plane*(Arc.Reach*In-Arc.Wrap*Out);
 const auto LimitX=[](V Delta){
  return FMath::Sqrt(FMath::Max(0.,67.5*67.5-Delta.Y*Delta.Y-Delta.Z*Delta.Z));
 };
 const double Extension=FMath::Min(Shoulder.X+LimitX(Grip-Shoulder),
                                    Support.X+LimitX(Grip-Blade*17-Support)+Blade.X*17);
 Grip.X=FMath::Min(Extension,Cut.Hip.X+Pull*Load+(Index==1?75.:85.)*Press+26.*Catch);
 Cut.Hand[0]=Grip-Cut.Hip;
 Cut.Axis[0]=Blade;
 Cut.Flat[0]=(Plane^Front)*Side;
}

// Keep the performer's arm span and speed. Constrain only the component
// normal to the cut and bring the blade across the aim line at contact.
// Arc is distance travelled by the recorded tip, not elapsed time.
void FitBlade(FSwordTake& Cut,int Style,int Index,int Hand,float Approach,float Past,float Arc){
 const bool Knife=Style==3;
 const bool Return=Index==1&&!Knife,Finish=Index==2&&!Knife;
 const double Side=(Hand||Return)?-1.:1.;
 const double Slope=Finish?.89:Return?-.29:Knife&&Index==2?.59:.32;
 const V Plane=V(0,Side,Slope).GetSafeNormal();
 const V FlatNormal=(Plane^Front)*Side;
 const double Height=Finish?109.:Return?111.:108.;
 const float Weight=Ease((Approach-.37f)/.30f);
 const V Shoulder=Cut.Hip+Cut.Shoulder[Hand];
 V Fist=Cut.Hip+Cut.Hand[Hand];
 // The diagonal finisher must clear the floor. Preserve the source wrist
 // lead through the gather and settle its rotation in the low guard.
 const double Lead=FMath::Min(1.f,FMath::Max(-Arc,0.f)/.73f);
 const double Release=FMath::Min(1.f,FMath::Max(Arc,0.f)/.69f);
 // Let both crosscuts clear the flank. Keep the downward finisher's
 // original release angle and reach so the long tip stays out of dirt.
 const double EndAngle=Finish?48.:Return?57.:63.;
 const double Angle=FMath::DegreesToRadians((Finish?110.:Return?107.:112.)*S(Lead*PI*.5)-
                                          EndAngle*S(Release*PI*.5));
 const V Direction=Front*C(Angle)+Plane*S(Angle);
 const V Line=Up*Height;
 const double StartWidth=Finish?55.:48.;
 const double Sweep=StartWidth*S(Lead*PI*.5)-(Finish?42.:48.)*S(Release*PI*.5);
 // Slide along the plane as the shoulder turns. Only center the edge near
 // the crossing. Limit the last part of the cut to keep the tip above dirt.
 const double Center=Ease(Approach)*(1-Ease(Past/.24f));
 const double Offset=FMath::Lerp(FMath::Clamp((Fist-Line)|Plane,Sweep-13.,Sweep+13.),Sweep,Center);
 V Target=Line+Plane*Offset;
 double Radius=FMath::Min((Fist-Shoulder).Size(),68.);
 const auto Reach=[&](V Root,V Grip,double Length){
  const V Delta=Grip-Root;
  return Root.X+FMath::Sqrt(FMath::Max(0.,Length*Length-Delta.Y*Delta.Y-Delta.Z*Delta.Z));
 };
 // Keep elbow compression from the take. A forward guard is the only
 // correction floor for an arm winding across the chest.
 Target.X=FMath::Max(Reach(Shoulder,Target,Radius),Shoulder.X+10.);
 Cut.Flat[Hand]=FlatNormal*Weight;
 Cut.Hand[Hand]=Mix(Fist,Target,Weight)-Cut.Hip;
 // The return was recorded after a long reset. When chained straight
 // out of the opener, the long blade would take the short path under
 // the floor. Pick up the wrist on the correct side of the guard.
 const float Align=Return?.74f+.26f*Weight:Finish?.36f+.64f*Weight:Weight;
 Cut.Axis[Hand]=ArcMix(Cut.Axis[Hand],Direction,Align);
}

FSwordTake ReadCut(const FCutLibrary& Library,int Style,int Index,float Phase,float Impact,float Crossing,bool Basic){
 const bool Heavy=Style==0,Knife=Style==3;
 // The performer opens one-handed, then makes three two-handed cuts.
 // Use the right-handed opener on both sides of the knife pair.
 const bool Mirror=Knife&&Index==1;
 const int Slice=Heavy&&Basic?GreatCut(Index).Take:Knife?(Index==2?2:0):Index==0?(Heavy?2:0):Index==1?1:3;
 const auto& Take=Library.Clips[Slice];
 // Keep the weapon on target for the render step crossing impact. Let the
 // performer carry through into recovery instead of rushing to the last
 // sample and freezing while waiting for the next input.
 const float AfterHit=FMath::Max(0.f,Phase-Impact-Crossing);
 const float BeforeHit=Sat(Phase/Impact);
 // Retiming around the hit keeps the strike, buffer, and recovery on
 // their original clocks. Only the cutting motion takes less time.
 constexpr float CutSpeed=1.07f;
 const bool Great=Heavy&&Basic;
 const float Approach=Great?FMath::Max(0.f,1.f-(1.f-BeforeHit)*CutSpeed):BeforeHit;
 const float Past=Great?AfterHit*CutSpeed:AfterHit;
 const float Lead=Take.Pace(Take.Contact*Approach,Take.AtContact*Approach,Slice==3?.53f:.62f);
 const float Exit=Sat(Past/FMath::Max(.12f,.78f-Impact-Crossing));
 const float Release=Exit*(1.35f-.35f*Exit);
 const float Follow=Take.Pace(FMath::Lerp(Take.Contact,float(Take.Frames.Num()-1),Release),
                             FMath::Lerp(Take.AtContact,Take.Distance.Last(),Release),.67f);
 const float Sample=Phase<Impact?Lead:Follow;
 const FCutFrame Frame=Take.At(Sample);
 const auto& B=Frame.Bone;
 const V Base=B[0].GetLocation();
 const float Near=Ease(Phase/Impact)*(1-Ease(Past/.24f));
 // The vertical hammer blow loads over the other shoulder. Turn the
 // existing body pivot into the diagonal cut, keeping the right hand high.
 const bool Diagonal=Basic&&Slice==3&&Style!=5&&!Heavy;
 const float YawOffset=Diagonal?-1.82f*B[1].GetRotation().Rotator().Yaw-12.f:
    Slice==0?30.f:Slice==1?-17.f:Slice==3?-17.f:16.f;
 const FQuat Facing=FRotator(0,YawOffset,0).Quaternion();
 auto DirOf=[&](V X){
  X=Facing.RotateVector(X);
  if(Mirror)X.Y=-X.Y;
  return X;
 };
 auto RotOf=[&](FQuat Q){
  Q=Facing*Q;
  return Mirror?FQuat(-Q.X,Q.Y,-Q.Z,Q.W):Q;
 };
 FSwordTake Out;
 // Constrain the recorded weight transfer to the planted combat stance.
 // The source travels more than three metres over the original combo.
 Out.Hip=V(Base.X*.32+Near*(Knife?11:9),Base.Y*.62,91+(Base.Z-90)*(Knife?.44:.59));
 Out.Pelvis=FQuat::Slerp(FQuat::Identity,RotOf(B[0].GetRotation()),.68);
 if(Basic){
  Out.Hip.X=Base.X*.60+Near*(Knife?12:14);
  Out.Hip.Y=DirOf(Base).Y*.94;
  Out.Hip.Z=91+(Base.Z-90)*(Diagonal?.57:.77);
  Out.Pelvis=FQuat::Slerp(FQuat::Identity,RotOf(B[0].GetRotation()),.81);
 }
 // The two crosscuts face opposite directions and the final take is
 // a vertical blow. Align them to a shared fighting stance before the
 // two-hand grip solve. Keep skill poses and one-handed takes separate.
 FQuat Coil=FQuat::Identity;
 const FQuat Ribs=RotOf(B[1].GetRotation());
 if(Great)Coil=GreatTurn(Out,Index,BeforeHit,AfterHit)*Ribs.Inverse();
 Out.Chest=Coil*Ribs;
 Out.Rib=Coil.RotateVector(DirOf(B[1].GetLocation()-Base));
 // Keep the defensive arm up into the gather. It draws back as the
 // weapon comes across, then catches the weight of the next stroke.
 if(Basic&&(Style==1||Style==5))
  Out.Brace=Ease(Approach/.42f)*(1-Ease((Approach-.48f)/.55f));
 // Keep the gaze near the opponent as the pauldrons trade places.
 Out.Head=FQuat::Slerp(FQuat::Identity,RotOf(B[2].GetRotation()),Basic&&Heavy?.16:.56);
 for(int J=0;J<2;++J){
  const int Side=Mirror?1-J:J;
  const int Start=3+Side*3;
  const auto& Wrist=B[Start+2];
  Out.Arm[J]={Coil*RotOf(B[Start].GetRotation()),Coil*RotOf(B[Start+1].GetRotation()),Coil*RotOf(Wrist.GetRotation())};
  if(Basic){
   // Measure knee tracking in the performer's own foot frame. Cut two
   // has the opposite lead leg to the in-game stance. Projecting the
   // original thigh directly onto that stance made the knee swing out.
   const int Thigh=9+Side*3;
   const V Top=B[Thigh].GetLocation();
   const auto& Ankle=B[Thigh+2];
   const V Axis=(Ankle.GetLocation()-Top).GetSafeNormal();
   const V Foot=Ankle.GetRotation().GetForwardVector();
   const V Ahead=V::VectorPlaneProject(Foot,Axis).GetSafeNormal();
   const V Bend=V::VectorPlaneProject(B[Thigh+1].GetLocation()-Top,Axis);
   const double Offset=FMath::Atan2(Bend|(Axis^Ahead),Bend|Ahead);
   Out.KneeTurn[J]=(Mirror?-1.:1.)*FMath::Clamp(Offset,-.28,.28)*Ease(Bend.Size()/13.);
   Out.Heel[J]=FMath::Clamp(-Ankle.GetRotation().Rotator().Pitch,0.,38.);
  }
  Out.Shoulder[J]=Coil.RotateVector(DirOf(B[Start].GetLocation()-Base));
  Out.Pole[J]=Coil.RotateVector(DirOf(B[Start+1].GetLocation()-B[Start].GetLocation())).GetSafeNormal();
  const int Palm=Side?10:6;
  Out.Hand[J]=Coil.RotateVector(DirOf(Wrist.TransformPosition(Joint(Palm+1)-Joint(Palm))-Base));
  // The idle blade of the off hand is kept outside the leading arm.
  Out.Axis[J]=(Front*.73+Right*(J?-.59:.59)-Up*.33).GetSafeNormal();
 }
 const int LeadArm=Mirror?1:0;
 // Derive blade attitude from the grip axis measured between both fists
 // throughout the two-handed section, expressed in the right wrist frame.
 const V Shaft=V(.9845,.0825,-.1549).GetSafeNormal();
 // The source greatsword lags behind its hands on the downswing.
 // For shorter weapons start the wrist turn earlier so the mace head
 // crests overhead while the forearm is still raised.
 const FQuat ShaftRot=Slice==3&&!Heavy&&Phase<Impact?
  Take.At(Take.Contact-(Take.Contact-Lead)*.38f).Bone[5].GetRotation():B[5].GetRotation();
 const V Blade=Coil.RotateVector(DirOf(ShaftRot.RotateVector(Shaft)));
 if(Basic&&(Heavy||Knife||Style==1)){
  Out.Axis[LeadArm]=Blade;
  const int Key=FMath::Min(int(Sample),Take.Distance.Num()-2);
  const float Travel=FMath::Lerp(Take.Distance[Key],Take.Distance[Key+1],Sample-Key);
  const float Span=Sample<Take.Contact?Take.AtContact:Take.Distance.Last()-Take.AtContact;
  const float Arc=(Travel-Take.AtContact)/Span;
  if(Heavy){
   GreatGrip(Out,Index,Approach,Past,Arc);
   GreatUpperBody(Out,Index,BeforeHit,AfterHit);
  }
  else FitBlade(Out,Style,Index,LeadArm,Approach,Past,Arc);
 }else{
  const auto Strike=Take.At(Take.Contact);
  const V ContactAxis=DirOf(Strike.Bone[5].GetRotation().RotateVector(Shaft));
  // Aim the arc through our target plane, preserving the captured wrist
  // velocity and the original physical backswing outside the contact window.
  const V Target=V(1,Slice==2?.12:Slice==1?-.18:Slice==3?.05:Mirror?-.025:.025,Slice==3?.23:-.09).GetSafeNormal();
  const double Align=Ease((Phase/Impact-.58f)/.42f)*(1-Ease(Past/.21f));
  Out.Axis[LeadArm]=FQuat::Slerp(FQuat::Identity,AimBone(ContactAxis,Target),Align).RotateVector(Blade);
 }
 if(Slice==3&&(!Basic||Style==5)){
  // Wyrmbrand is longer than the captured sword. Stop at the ground.
  const double Reach=Heavy?143.:Style==5?68.:101.;
  auto& Axis=Out.Axis[0];
  const double Low=(5-Out.Hand[0].Z-Out.Hip.Z)/Reach;
  if(Axis.Z<Low){
   const double Z=FMath::Clamp(Low,-1.,1.);
   Axis=Axis.GetSafeNormal2D()*FMath::Sqrt(1-Z*Z)+Up*Z;
  }
 }
 if(Knife){
  // A second knife needs a free guard, not a rear hand on the same hilt.
  const int Trail=1-LeadArm;
  const V Outside(21,Trail?-39.:39.,15);
  Out.Hand[Trail]=Mix(Out.Hand[Trail],Outside,Slice==0?.44:.86);
 }
 return Out;
}

bool CaptureCut(const Unit& U,int Style,float Phase,float Hit,FSwordTake& Out){
 static const FCutLibrary Library;
 if(!Library.Valid)return false;
 const float Crossing=FMath::Min(.11f,(1.f/60.f)/FMath::Max(.05f,U.Duration));
 Out=ReadCut(Library,Style,U.Variant,Phase,Hit,Crossing,U.Skill<0);
 // Reach the recorded wind-up before the cut accelerates. Keep the
 // previous crossfade length for the individual weapon skills.
 const bool Longblade=Style==0&&U.Skill<0;
 const float LoadWindow=Longblade?(U.Variant>=3?.63f:.50f):U.Skill>=0?.67f:Style==3?.56f:.44f;
 const float Gather=Ease(Phase/(Hit*LoadWindow));
 const float Carry=U.Skill<0?(Longblade?BladeRecovery(U.SwingCarry):MaceRecovery(U.SwingCarry))*(1-Gather):0.f;
 if(Carry>0){
  // Start at the pose that was actually interrupted. Allow the outgoing
  // blade to keep moving as the next shoulder comes through.
  const int Count=Longblade?GreatswordCount:3;
  const int Prev=(U.Variant+Count-1)%Count;
  const auto Prior=ReadCut(Library,Style,Prev,U.SwingCarry+Phase*.5f,U.SwingImpact,Crossing,true);
  Out.Crossfade(Prior,Carry/(Gather+Carry),Longblade);
  if(Longblade){
   // Lifting straight from the low catch to the crown would drag
   // both hands into the breastplate, reversing the elbow bend. Bow
   // the pommel forward mid-transfer. Endpoints stay on their takes.
   const double Clear=U.Variant==4?21.:U.Variant==2?10.:U.Variant==3?7.:0.;
   Out.Hand[0].X+=Clear*4.*Gather*Carry;
  }
 }
 Out.Weight=(Gather+Carry)*(Longblade?BladeRecovery(Phase):MaceRecovery(Phase));
 return true;
}
