#include "Road.h"
using namespace Road;

void FRoadGame::CycleTarget(float Direction){
 if(Locked<=0)return;
 FVector2D Here;
 if(!PC->ProjectWorldLocationToScreen(Units[Locked].Feet()+Up*95,Here))return;
 int X,Y;PC->GetViewportSize(X,Y);
 double Best=1.e9;
 int Found=Locked;
 for(int I=1;I<Units.Num();I++){
  auto& U=Units[I];FVector2D At;
  V Chest=U.Feet()+Up*92*U.Size();
  if(I==Locked||U.Dead()||V::Dist(U.Feet(),Units[0].Feet())>(Sheet.Style()==3?ShadowReach:1600.f))continue;
  if(!PC->ProjectWorldLocationToScreen(Chest,At)||At.X<0||At.Y<0||At.X>X||At.Y>Y)continue;
  double DX=At.X-Here.X,Score=FMath::Abs(DX)+.3*FMath::Abs(At.Y-Here.Y);
  if(DX*Direction>0&&Score<Best&&Visible(Host->Eye->GetActorLocation(),Chest)){Best=Score;Found=I;}
 }
 Locked=Found;
}

void FRoadGame::Camera(float D){
 auto& P=Units[0];V Pos=P.Feet()+Up*(Flying?24:150);
 auto Blend=[&](float Rate){return Snap?1.f:1.f-FMath::Exp(-Rate*D);};
 if(Locked>0){
  auto& E=Units[Locked];V Look=E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?67:98*E.Size())-Pos;
  HiddenFor=Visible(Pos,Pos+Look)?0.f:HiddenFor+D;
  if(E.Dead()||Look.Size()>(SoftTarget()?4000.f:Sheet.Style()==3?ShadowReach+500.f:2300.f)||HiddenFor>.48f)Locked=-1;
  else if(!SoftTarget()){
   Yaw=FMath::FixedTurn(Yaw,float(Look.Rotation().Yaw),D*540);
   // Include the third-person boom in the pitch estimate. Close wolves
   // otherwise tip the camera into the ground as they pass the player.
   float DownAngle=FMath::RadiansToDegrees(FMath::Atan2(float(Look.Z),float(Look.Size2D()+Zoom*.48)));
   Pitch=FMath::Lerp(Pitch,FMath::Clamp(DownAngle-6,-23.f,8.f),Blend(8));
  }
 }
 // Keep the perched staff and the landing marker in view together.
 const bool Vaulting=Sheet.MonkStaff()&&!ClassicMonk()&&P.Mode==Lunge&&P.Skill==0;
 const float Lift=Vaulting?Ease(P.Alpha()/.32f)*(1.f-Ease((P.Alpha()-.52f)/.25f)):0.f;
 if(Vaulting)Pos+=Up*(Lift*111.f);
 const bool Sailing=AtSea&&(Sheet.Skiff>0||Passage);
 if(Sailing)Pos+=Up*124;
 bool Ranged=!Sailing&&(Sheet.Style()==4||Sheet.Mage()||Prime>=0);
 const bool CastingView=Sheet.Mage()&&!Sailing&&!Flying;
 bool Aim=Ranged&&Held.Contains(EKeys::RightMouseButton)&&(Prime<0||CastingView)&&!Flying;
 Scope=FMath::Lerp(Scope,Aim?1.f:0.f,Blend(13));
 // Keep the grip and crown to the left of the reticle at different FOVs.
 const float Lens=FMath::Clamp(float(Video.FOV)-18.f,42.f,120.f);
 const float AimRange=CastingView?FMath::Min(Zoom,292.f):265.f;
 const float CasterSide=FMath::Clamp(.55f*AimRange*FMath::Tan(FMath::DegreesToRadians(.5f*Lens)),86.f,121.f);
 if(CastingView)Pos+=Up*(29.f*Scope);
 float Offset=Sailing?FMath::Max(315.f,Zoom*.6f):Ranged?FMath::Lerp(113.f,CastingView?CasterSide:64.f,Scope):42.f;
 // At backstab distance the hero can completely hide a wolf. On arrival
 // frame the cut over the shoulder, easing out before the combo can resume.
 // Keep true aim and the character's facing on the victim.
 const float Ambush=P.Mode==Lunge&&IsShadowstep(Sheet.Style(),BranchArt)?
                    1.f-Ease((P.Alpha()-.32f)/.41f):0.f;
 Offset+=Ambush*80.f+Lift*65.f;
 ShoulderOffset=FMath::Lerp(ShoulderOffset,Flying?0.f:Offset,Blend(12));
 FRotator View(FMath::Lerp(Pitch,-23.f,Ambush)-Lift*7.f,Yaw-23.f*Ambush,0);
 V Across=View.RotateVector(Right);
 V Speed=Flat(P.Body->GetVelocity());bool Rush=P.Mode==Lunge;
 float Run=P.Mode==Idle&&!Ranged&&Locked<0&&!Guard?Ease((Speed.Size()-200)/585):0;
 V Goal=Rush?Speed.GetClampedToMaxSize(1000)*.048:Speed.GetClampedToMaxSize(660)*.058*Run;
 Lead=FMath::Lerp(Lead,Goal,Blend(Rush?24:9));
 Flow=FMath::Lerp(Flow,Rush?7.f:4.7f*Run,Blend(Rush?15:7));
 Focus=FMath::Lerp(Focus,Pos+Lead,Blend(Rush?32:20));
 // Probe both legs of the camera arm. The lateral pivot can itself reach
 // through a wall before the rearward sweep starts.
 FHitResult HitWall;
 auto Limit=[&](V A,V B){
  if(!Flying&&W->SweepSingleByChannel(HitWall,A,B,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(16)))
   return FMath::Max(0.f,HitWall.Distance-5.f);
  return float(V::Dist(A,B));
 };
 V Pivot=Focus+Across*Limit(Focus,Focus+Across*ShoulderOffset);
 float Wanted=Flying?1.f:AtSea&&(Sheet.Skiff>0||Passage)?FMath::Max(760.f,Zoom*1.95f):FMath::Lerp(Zoom,AimRange,Scope);
 if(Vaulting)Wanted=FMath::Lerp(Wanted,FMath::Max(Wanted,760.f),Lift);
 if(!Flying&&!AtSea)for(const auto& Room:Rooms){
  V Relative=P.Feet()-Room.Floor;
  if(FMath::Abs(Relative.Z)>260||Relative.SizeSquared2D()>1000.*1000.)continue;
  double Along=Relative|Room.Out,Side=FMath::Abs(Relative|(Up^Room.Out));
  if(Side<415&&Along>-Room.Frontage&&Along<Room.Frontage+340){
   float BlendIn=Ease(float((Room.Frontage+340-Along)/360.));
   Wanted=FMath::Lerp(Wanted,FMath::Min(236.f,Wanted),BlendIn);
   break;
  }
 }
 float Distance=Limit(Pivot,Pivot-View.Vector()*Wanted);
 // In alleys a projecting window or jamb can block only the shoulder
 // end of the boom. Check a narrower track before moving into the hero.
 if(!Flying&&Distance<142.f){
  for(float Width:{.55f,0.f}){
   V TryPivot=Focus+(Pivot-Focus)*Width;
   float Reach=Limit(TryPivot,TryPivot-View.Vector()*Wanted);
   if(Reach>Distance+24.f){Pivot=TryPivot;Distance=Reach;}
   if(Distance>=142.f)break;
  }
 }
 CameraRange=Snap||Distance<CameraRange?Distance:FMath::Lerp(CameraRange,Distance,Blend(10));
 Snap=false;
 Beat+=D;Punch*=FMath::Exp(-10*D);
 float Gain=Ranged?.09f:1.f;
 float Kick=Gain*Impulse*S(Beat*43)*FMath::Exp(-Beat*15);
 V Jolt=Across*(Kick*ImpulseSide+Gain*Shake*S(Time*123)) + Up*(Kick*.71+Gain*Shake*C(Time*97));
 V LensAt=Pivot-View.Vector()*CameraRange+Jolt;
 // If the wall really is flush with the hero, keep the view usable.
 // This is local to the main camera. Equipment inspection stays visible.
 const double Clearance=V::Dist(LensAt,P.Feet()+Up*153);
 if(!Flying&&Clearance<78.)PC->HiddenActors.AddUnique(P.Body);
 else if(Flying||Clearance>96.)PC->HiddenActors.Remove(P.Body);
 Host->Eye->SetActorLocationAndRotation(LensAt,View);
 auto* Cam=Host->Eye->GetCameraComponent();
 Cam->SetFieldOfView(FMath::Clamp(float(Video.FOV)+Flow-18*Scope-Punch*(Ranged?.35f:1.f),42.f,120.f));
 PC->SetViewTarget(Host->Eye);
}
