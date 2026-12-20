// Secondary motion for the player's defeat. All positions are in centimetres
// relative to the capsule foot, in its local yaw frame. The gameplay capsule,
// timing and camera never inherit these visual offsets.
if(&U==&Units[0]){
 if(!U.Dead())U.FallPose.Reset();
 else{
  if(!U.FallPose){
   U.FallPose=MakeShared<Unit::FallState>();
   auto& Initial=*U.FallPose;
   const V Kick=Body->GetActorQuat().UnrotateVector(U.Push);
   Initial.Side=FMath::Clamp(Kick.Y/180.,-1.,1.);
   // Fit the contact plane once. Clamp cliffs and steps to a mild grade.
   auto Grade=[&](V Axis){
    V Span=Body->GetActorQuat().RotateVector(Axis)*55;
    return FMath::Clamp((Ground(U.Feet()+Span).Z-Ground(U.Feet()-Span).Z)/110.,-.38,.38);
   };
   Initial.Slope=AimBone(Up,V(-Grade(Front),-Grade(Right),1.));
   Initial.Offset[0]=Location(A)-Bottom;
   Initial.Offset[1]=Location(B)-Bottom;
   Initial.Offset[2]=Location(Feet[0])-Bottom;
   Initial.Offset[3]=Location(Feet[1])-Bottom;
   Initial.Speed[0]=.42*Kick+V(0,54,70);
   Initial.Speed[1]=.37*Kick+V(0,-51,43);
   Initial.Speed[2]=Initial.Speed[3]=V::ZeroVector;
  }
  auto& FallRig=*U.FallPose;
  const float Age=U.Clock;
  const float Drop=Ease(Age/.58f);
  const float Sink=Ease(Age/.46f);
  const float Weight=Ease(Age/.24f);
  const float Contact=FMath::Max(0.f,Age-.49f);
  const float Rebound=S(23*Contact)*FMath::Exp(-7.2f*Contact);
  const float SideFall=.28f+.72f*FallRig.Side;
  const FQuat GradeQ=FQuat::Slerp(FQuat::Identity,FallRig.Slope,Drop);
  const V Seat=Mix(Hip,V(-7,8*SideFall,19+6*Rebound),Sink);
  const FQuat Waist=FRotator(74*Sink-6*Rebound,6*SideFall*Sink,5*Sink).Quaternion();
  const FQuat ChestQ=FRotator(88*Drop-6*Rebound,-6*Drop,10*SideFall*Drop).Quaternion();
  const V BackJoint=Seat+Waist.RotateVector(Joint(2)-Joint(1));
  const V NeckJoint=BackJoint+ChestQ.RotateVector(Joint(3)-Joint(2));
  // Interpolate at pivots, keeping each piece registered to its bone.
  auto SetPart=[&](USceneComponent* Piece,V Pivot,V To,FQuat Rotation){
   if(!Piece)return;
   const FTransform Now=Piece->GetRelativeTransform();
   V Pos=Mix(Now.TransformPosition(Pivot),Bottom+GradeQ.RotateVector(To),Weight);
   FQuat Rot=FQuat::Slerp(Now.GetRotation(),GradeQ*Rotation,Weight);
   Piece->SetRelativeTransform(FTransform(Rot,Pos-Rot.RotateVector(Pivot*Now.GetScale3D()),Now.GetScale3D()));
  };
  auto SetBone=[&](int Id,V To,FQuat Rotation){
   SetPart(U.Mesh[Id],Joint(Id),To,Rotation);
   SetPart(U.Base[Id],Joint(Id),To,Rotation);
  };
  SetBone(1,Seat,Waist);
  SetBone(2,BackJoint,ChestQ);
  SetBone(3,NeckJoint,ChestQ*FRotator(-13*S(Drop*PI)+5*Rebound,21*Drop,-7*Rebound).Quaternion());
  const V CollarPin(-12,-10,155);
  SetPart(U.Mesh[0],CollarPin,BackJoint+ChestQ.RotateVector(CollarPin-Joint(2)),ChestQ);
  if(Archer)SetPart(U.Quiver,V::ZeroVector,Seat+Waist.RotateVector(V(-37.5,24.4,-2.6)),Waist);
  // Four damped, reach-constrained endpoints. Substep sudden frame gaps
  // and dissipate downward energy when a gauntlet or heel meets the ground.
  auto Settle=[&](int Id,V Anchor,V Goal,double Span,double FloorZ){
   V& Point=FallRig.Offset[Id];
   V& SpeedV=FallRig.Speed[Id];
   const double StepTime=FMath::Clamp(double(D),0.,.1);
   const int Steps=FMath::Max(1,FMath::CeilToInt(StepTime*120));
   const double DtSub=StepTime/Steps;
   const double Omega=Id<2?(Id?13.:11.):17.;
   for(int Sub=0;Sub<Steps;Sub++){
    SpeedV+=((Goal-Point)*(Omega*Omega)-SpeedV*(1.33*Omega)-Up*590.)*DtSub;
    Point+=SpeedV*DtSub;
    if(Point.Z<FloorZ){
     Point.Z=FloorZ;
     if(SpeedV.Z<0)SpeedV.Z*=-.19;
    }
    V Delta=Point-Anchor;
    if(Delta.SizeSquared()>Span*Span){
     V Axis=Delta.GetSafeNormal();
     Point=Anchor+Axis*Span;
     SpeedV-=Axis*FMath::Max(0.,SpeedV|Axis);
    }
   }
   return Point;
  };
  for(int J=0;J<2;J++){
   const int Limb=J?15:12;
   const double Sgn=J?-1.:1.;
   const V Socket=Seat+Waist.RotateVector(Joint(Limb)-Joint(1));
   const V Rest=Mix(V(0,15*Sgn,10),V(J?65:76,J?-31:23,10),Drop);
   V Heel=Settle(J+2,Socket,Rest,85.35,10);
   V BendPin=Hinge(Socket,Heel,Waist.RotateVector(Front)+Right*Sgn*.27,43.808,41.694);
   SetBone(Limb,Socket,AimBone(Joint(Limb+1)-Joint(Limb),BendPin-Socket));
   SetBone(Limb+1,BendPin,AimBone(Joint(Limb+2)-Joint(Limb+1),Heel-BendPin));
   SetBone(Limb+2,Heel,FRotator(77*Drop-11*Rebound,34*Sgn*Drop,9*Sgn*Drop).Quaternion());

   const int ArmId=J?8:4;
   const V Shoulder=BackJoint+ChestQ.RotateVector(Joint(ArmId)-Joint(2));
   const bool Braced=J&&(Style==1||Style==5);
   const V ReachGoal=Braced?V(-12,-33,18):V(J?-23:-15,Sgn*(J?65:68),10);
   const V Grip=Settle(J,Shoulder,Mix(Shoulder+V(26,20*Sgn,-43),ReachGoal,Drop),69.5,Braced?17:10);
   const double Humerus=V::Dist(Joint(ArmId),Joint(ArmId+1));
   const double RadiusLength=V::Dist(Joint(ArmId+1),Joint(ArmId+2))+V::Dist(Joint(ArmId+2),Joint(ArmId+3));
   const V Crook=Hinge(Shoulder,Grip,V(-.68,Sgn,-.12),Humerus,RadiusLength);
   const V ForeDir=(Grip-Crook).GetSafeNormal();
   const FQuat UpperRot=ChestQ*AimBone(Joint(ArmId+1)-Joint(ArmId),ChestQ.UnrotateVector(Crook-Shoulder));
   const FQuat ForeRot=UpperRot*AimBone(Joint(ArmId+2)-Joint(ArmId+1),UpperRot.UnrotateVector(ForeDir));
   const FQuat Glove=ForeRot*AimBone(Joint(ArmId+3)-Joint(ArmId+2),Joint(ArmId+2)-Joint(ArmId+1));
   SetBone(ArmId,Shoulder,UpperRot);
   SetBone(ArmId+1,Crook,ForeRot);
   SetPart(U.Mesh[ArmId+2],Joint(ArmId+3),Grip,Glove);
   SetPart(U.Base[ArmId+2],Joint(ArmId+3),Grip,Glove);
   SetPart(U.Mesh[ArmId+3],Joint(ArmId),Shoulder,FQuat::Slerp(ChestQ,UpperRot,.24));
   if(Braced){
    // The shield's -Y cuff remains on the forearm as the plate tips up.
    const FQuat Plate=FRotationMatrix::MakeFromYX(ForeDir,ChestQ.RotateVector(Front)).ToQuat();
    SetPart(U.Off,V::ZeroVector,Grip,Plate);
   }
   if(Knife&&J)SetPart(U.Off,V::ZeroVector,Grip,AimBone(Up,V(-.8,-.6,.08)));
   if(!J&&!Archer)SetPart(U.Weapon,V::ZeroVector,Grip,AimBone(Up,V(-.89,.53,.07+1.1*(1-Drop)+.08*Rebound)));
   if(J&&Archer){
    const FQuat FallenBow=FRotator(90*Drop,8*Drop,0).Quaternion();
    SetPart(U.Weapon,V::ZeroVector,Grip,FallenBow);
    for(int N=0;N<2;N++){
     const V Tail=Grip+FallenBow.RotateVector(V(-19,0,N?-83:83));
     SetPart(U.BowString[N],V::ZeroVector,Tail,FallenBow*AimBone(Up,N?Up:-Up));
    }
   }
  }
 }
}
