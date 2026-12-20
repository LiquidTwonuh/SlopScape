// This simulation only controls the mantle bones. All points are relative to
// the collar, in a frame that turns with the hero. The actor's motion and
// rotation are transported into that frame as inertial loads. This avoids
// integrating absolute map coordinates, including during inspection and travel.
void FRoadGame::FoldCape(Unit& U,TArray<FTransform>& CS){
 const bool Preview=&U==&Mannequin;
 auto& Cloth=Capes[Preview?1:(&U==&Units[0]?0:2)];
 const FQuat SpineQ=CS[2].GetRotation();
 const V Anchor=CS[2].TransformPosition(Bones[20].Pivot-Bones[2].Pivot);
 CS[20]=FTransform(SpineQ,Anchor);
 if(!U.Mesh[0]||!U.Mesh[0]->GetStaticMesh()){
  Cloth.Ready=false;
  for(int I=21;I<CountBones;++I)CS[I]=FTransform(SpineQ,CS[20].TransformPosition(Bones[I].Pivot-Bones[20].Pivot));
  return;
 }
 const FQuat Basis=FQuat::Slerp(CapeBasis,SpineQ,.38);
 const FQuat Upper=Basis.Inverse()*SpineQ;
 const FQuat Absolute=U.Body->GetActorQuat()*Basis;
 const V Origin=U.Body->GetActorTransform().TransformPosition(Anchor);
 const float Dt=FMath::Clamp(CapeDt,0.f,.05f);
 const bool Reset=!U.Posed||!Cloth.Ready||Dt<=0||V::DistSquared(Origin,Cloth.LastRoot)>220.*220;
 const V WorldSpeed=Preview?V::ZeroVector:U.Body->GetVelocity().GetClampedToMaxSize(1700);
 const V Velocity=Absolute.UnrotateVector(WorldSpeed);
 const V Kick=Reset?V::ZeroVector:Absolute.UnrotateVector(Cloth.LastVelocity-WorldSpeed).GetClampedToMaxSize(560);
 const FQuat Carry=Absolute.Inverse()*Cloth.LastBasis;
 const float ClockSec=Preview?FittingTime:Time;
 const float Tuck=U.Mode==Road::Roll?S(PI*U.Alpha()):0;
 const float Slip=FMath::Clamp(float(Velocity.Size2D()/760.),0.f,1.7f);
 const float Breeze=Video.Breeze?1.f:0.f;
 // Signed slipstream, with a smaller lift even when backing up so the
 // cloth clears the stride. Hems catch wind from slightly different phases.
 const V AirFlow=Absolute.UnrotateVector(V(84+58*S(ClockSec*1.24),92*S(ClockSec*.87)+146*C(ClockSec*.64),0))*Breeze;
 const double Drag=FMath::Max(0.,Velocity.X)*1.52+Slip*254;
 const V Gravity=FMath::Lerp(Absolute.UnrotateVector(-Up),-Up,Tuck)*980;
 const V Pressure(-185-Drag-310*Tuck,-.93*Velocity.Y,FMath::Clamp(-.68*Velocity.Z,-450.,750.)+Slip*125);
 V Guide[CapeRows][CapeCols];
 auto& Point=Cloth.Node;
 auto& Rate=Cloth.Speed;
 const V Down(-4,0,-25);
 const bool Quiver=U.Quiver&&U.Quiver->GetStaticMesh();
 const double Strand=Down.Size();
 const double Diagonal=FMath::Sqrt(22.*22.+Down.SizeSquared());
 const V Drape=V(-.29-.46*Slip,-.0004*Velocity.Y,-1.).GetSafeNormal()*Strand;
 for(int R=0;R<CapeRows;++R){
  const double F=double(R)/(CapeRows-1);
  for(int J=0;J<CapeCols;++J){
   const V Side=Right*(22*(J-1));
   const V Binding=Upper.RotateVector(Side);
   // A travelling fold twists away from the collar toward the end.
   Guide[R][J]=FMath::Lerp(Binding,Side,F*.76)+
    FMath::Lerp(Upper.RotateVector(Down),Drape,FMath::Sqrt(F))*R;
   // The right hip carries a quiver. Guide the drape toward the free
   // shoulder, keeping both edges free to catch the wind on the run.
   if(Quiver)Guide[R][J].Y-=10.*Ease(R*.37f);
   if(Reset||R==0){
    Point[R][J]=Guide[R][J];Rate[R][J]=V::ZeroVector;
   }else{
    const V P=Point[R][J];
    const V Delta=(Carry.RotateVector(P)-P).GetClampedToMaxSize(780*Dt);
    Point[R][J]+=Delta*(.21+.46*F);
    Rate[R][J]=Carry.RotateVector(Rate[R][J])+Kick*(.11+.39*F);
   }
  }
 }
 Cloth.Ready=true;Cloth.LastRoot=Origin;Cloth.LastVelocity=WorldSpeed;Cloth.LastBasis=Absolute;

 // The visible leg pose, including ankle IK, supplies collision capsules.
 // Project to their back surface rather than choose the nearest hemisphere
 // after a fast turn. This also handles a thigh crossing the cloth in one tick.
 auto Local=[&](int Index){return Basis.UnrotateVector(CS[Index].GetLocation()-Anchor);};
 const V Hips=Local(0);
 struct FLimb{V Start,Axis;double Radius,Inv;};
 FLimb Limbs[6];
 for(int Side=0;Side<2;++Side){
  const int I=Side?17:14;
  for(int J=0;J<3;++J){
   auto& L=Limbs[3*Side+J];
   L.Start=Local(I+J);
   L.Axis=J==2?-Up*8:Local(I+J+1)-L.Start;
   L.Radius=J==0?17.:15.;
   L.Inv=1./FMath::Max(.01,L.Axis.Y*L.Axis.Y+L.Axis.Z*L.Axis.Z);
  }
 }
 auto Collide=[&](V& P,int R){
  double Back=Hips.X-19.;
  if(R<=2)Back=FMath::Lerp(-2.,Back,FMath::Clamp(-P.Z/61.,0.,1.));
  if(R>1){
   for(const auto& L:Limbs){
    const V Diff=P-L.Start;
    const double Along=FMath::Clamp((Diff.Y*L.Axis.Y+Diff.Z*L.Axis.Z)*L.Inv,0.,1.);
    const V Center=L.Start+L.Axis*Along;
    const double Gap=FMath::Square(P.Y-Center.Y)+FMath::Square(P.Z-Center.Z);
    if(Gap<L.Radius*L.Radius)Back=FMath::Min(Back,Center.X-FMath::Sqrt(L.Radius*L.Radius-Gap));
   }
  }
  P.X=FMath::Min(P.X,Back);
 };
 auto Link=[](V& A,V& B,double Rest,double Strength,bool Fixed){
  const V Delta=B-A;
  const double Length=Delta.Size();
  if(Length<1.e-6)return;
  const V Shift=Delta*((Length-Rest)*Strength/Length);
  if(!Fixed)A+=Shift*.5;
  B-=Shift*(Fixed?1.:.5);
 };
 // At most six short substeps after a hitch. The pinned row never drifts.
 const int StepsNeeded=FMath::Clamp(FMath::CeilToInt(Dt*120),1,6);
 const double H=Dt/StepsNeeded;
 const double Damp=FMath::Exp(-6.2*H);
 for(int Sub=0;Sub<StepsNeeded;++Sub){
  V Prev[CapeRows][CapeCols];
  for(int R=1;R<CapeRows;++R)for(int J=0;J<CapeCols;++J){
   V& P=Point[R][J];Prev[R][J]=P;
   const float F=float(R)/(CapeRows-1);
   const float Flutter=(.31f*Breeze+Slip)*S(ClockSec*6.9f+.44f*S(ClockSec*1.15f)-1.54f*R+.91f*J);
   const V Lift=V(-180*Flutter,120*Flutter,255*Flutter)*F;
   const V Bend=(Guide[R][J]-P)*(23.+54.*(1-F)*(1-F));
   Rate[R][J]=(Rate[R][J]+H*(Gravity+Pressure+AirFlow+Lift+Bend))*Damp;
   P+=H*Rate[R][J];
  }
  for(int Pass=0;Pass<4;++Pass){
   for(int R=1;R<CapeRows;++R){
    auto& Here=Point[R];auto& Above=Point[R-1];
    for(int J=0;J<CapeCols-1;++J){
     Link(Here[J],Here[J+1],22.,.86,false);
     Link(Above[J],Here[J+1],Diagonal,.21,R==1);
     Link(Above[J+1],Here[J],Diagonal,.21,R==1);
    }
    for(int J=0;J<CapeCols;++J){
     if(R>1)Link(Point[R-2][J],Here[J],Strand*2,.23,R==2);
     Link(Above[J],Here[J],Strand,1.,R==1);
     if(Pass==1||Pass==3)Collide(Here[J],R);
    }
   }
  }
  // Reconstruct a length-limited chain after contacts. Direction limits
  // prevent a spin or dive turning the cloth inside out or over the head.
  for(int R=1;R<CapeRows;++R)for(int J=0;J<CapeCols;++J){
   V& P=Point[R][J];
   const V A=Point[R-1][J];
   V DirTo=P-A;
   DirTo.Z=FMath::Min(-5.,DirTo.Z);
   P=A+DirTo.GetSafeNormal()*Strand;
   if(H>1.e-5)Rate[R][J]=((P-Prev[R][J])/H).GetClampedToMaxSize(550.);
  }
 }

 // Derive tangent frames from the simulated surface. Rotation as well as
 // translation follows the fold, so both the silhouette and shading respond.
 const FQuat InvRest=FRotationMatrix::MakeFromZY(-Down,Right).ToQuat().Inverse();
 for(int R=1;R<CapeRows;++R)for(int J=0;J<CapeCols;++J){
  const V Across=Point[R][FMath::Min(2,J+1)]-Point[R][FMath::Max(0,J-1)];
  const V Rise=Point[R-1][J]-Point[FMath::Min(CapeRows-1,R+1)][J];
  const FQuat Tilt=FRotationMatrix::MakeFromZY(Rise,Across).ToQuat()*InvRest;
  CS[CapeBone(R,J)]=FTransform(Basis*Tilt,Anchor+Basis.RotateVector(Point[R][J]));
 }
}
