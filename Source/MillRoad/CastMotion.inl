// Rapa Motion, UE4 skeleton -> HeroBake. The two long holds in SuperBlast
// bracket independent overhead and downward gestures. Keep only the movement.
enum class EGesture { Sling, Overhand, Sky, Push, Volley, Ward, DrawDown };
struct FCastLibrary {
 FCut Clips[7];
 bool Valid=false;
 FCastLibrary(){
  Valid=LoadTakes(Clips,TEXT("Field/Casts.mrc"),0x3141524D);
  if(Valid){ROAD_LOG(Display,TEXT("ROAD arcana loaded seven mage windows"));}
  else{ROAD_LOG(Error,TEXT("Invalid casting data, run Tools/BakeCasts.ps1"));}
 }
};

EGesture Gesture(int Style,int Art,int ComboIndex){
 using enum EGesture;
 if(Art<0)return ComboIndex==1?Sling:ComboIndex==2?Overhand:Volley;
 // Includes the priest, ward, summoning and warlock branches. Traversal
 // has a separate airborne pose, so only channels enter this table.
 static constexpr EGesture Staff[]={
  Volley,Sling,Overhand,Sky,DrawDown,Push,Sky,Push,Sling,Volley,
  Ward,Overhand,Sky,DrawDown,Push,Ward,Sling,Ward,Push,Sky
 };
 static constexpr EGesture Scepter[]={
  Sling,Push,DrawDown,Sky,Sky,Push,Volley,DrawDown,Sky,Overhand,
  Sky,Push,Sky,Volley,Ward,DrawDown,Overhand,Push,Sling,Sky
 };
 static_assert(UE_ARRAY_COUNT(Staff)==20&&UE_ARRAY_COUNT(Scepter)==20);
 return Art>=20?Volley:Style==2?Staff[Art]:Scepter[Art];
}

bool CaptureCast(const Unit& U,int Style,int Art,float Phase,float Hit,float Pitch,FSwordTake& Out){
 static const FCastLibrary Library;
 if(!Library.Valid)return false;
 const EGesture Kind=Gesture(Style,Art,U.Variant);
 const FCut& Take=Library.Clips[int(Kind)];
 const float End=Take.Frames.Num()-1;
 const float Load=Sat(Phase/Hit),Past=Sat((Phase-Hit)/(1-Hit));
 // The actor can stay in a presentation pose for several seconds. Taper
 // just that part of the release. Never advance past the launch frame early.
 const float Release=Past*(1.56f-.56f*Past);
 const float Key=Load*Take.Contact+Release*(End-Take.Contact);
 const float Distance=Load*Take.AtContact+Release*(Take.Distance.Last()-Take.AtContact);
 const auto Frame=Take.At(Take.Pace(Key,Distance,.38f));
 const auto& B=Frame.Bone;
 const V Base=B[0].GetLocation();
 const bool Lift=Kind==EGesture::Sky,Drop=Kind==EGesture::DrawDown,Ward=Kind==EGesture::Ward;
 const float Focus=Ease(Load)*(1-Ease(Past));
 const float Aim=FMath::Clamp(Pitch,-32.f,38.f);
 const float Reach=Lift||Ward?0.f:Focus;
 const FQuat Facing=FRotator(0,Lift||Drop?-12.f:Kind==EGesture::Push?0.f:12.f,0).Quaternion();
 Out.Weight=Ease(Load/.62f)*(1-Ease((Past-.23f)/.77f));
 Out.Hip=V(7*Reach-2*(1-Load),0,92+(Base.Z-90)*.56);
 Out.Pelvis=FQuat::Slerp(FQuat::Identity,Facing*B[0].GetRotation(),.51);
 Out.Chest=FQuat::Slerp(FQuat::Identity,Facing*B[1].GetRotation(),.86);
 Out.Head=FQuat::Slerp(FRotator(Aim*.65f,0,0).Quaternion(),Facing*B[2].GetRotation(),.40);
 for(int J=0;J<2;++J){
  const int Start=3+J*3,Palm=J?10:6;
  auto Relative=[&](V Point){return Facing.RotateVector(Point-Base);};
  const FTransform& Wrist=B[Start+2];
  Out.Shoulder[J]=Relative(B[Start].GetLocation());
  Out.Pole[J]=Facing.RotateVector(B[Start+1].GetLocation()-B[Start].GetLocation()).GetSafeNormal();
  V Hand=Relative(Wrist.TransformPosition(Joint(Palm+1)-Joint(Palm)));
  // The performer is unarmed. Reserve a corridor for the long shaft
  // outside the breastplate, especially during the crossed-hand lift.
  const double Margin=1.-Ease((Hand.X-32.)/29.);
  if(!J){
   Hand.Y=FMath::Max(Hand.Y,Margin*28.-7.);
   Hand.Z+=Aim*.53*Reach;
  }else{
   Hand.Y=FMath::Min(Hand.Y,-6.-12.*Margin);
  }
  Out.Hand[J]=Hand;
 }
 // Keep the grip between the two hands clear and the free hand off the
 // haft. The head follows the captured wrist and sights along the aim ray
 // only as the shot breaks. Ground and overhead casts keep their height.
 const V WristDelta=Out.Hand[0]-Out.Shoulder[0];
 const float Elevation=FMath::Clamp(float(WristDelta.Z*.42+64.),35.f,82.f);
 const V Ready=FRotator(Elevation,FMath::Clamp(WristDelta.Y*.72,-22.,32.),0).Vector();
 const float Launch=Lift?74.f:Drop?23.f:Ward?82.f:Kind==EGesture::Push?28.f+Aim*.56f:17.f+Aim;
 Out.Axis[0]=ArcMix(Ready,FRotator(Launch,0,0).Vector(),Focus);
 Out.Axis[1]=Front;
 return true;
}
