// Horizontal staff footwork. MonkMotion owns the tuck, flip and vertical lift.
// Vault keeps its separate landing solver and can pass over a live target.
namespace {
float StaffStrideRange(const Unit& P){
 if(P.Skill<0)return P.Variant==4?58.f:0.f;
 switch(P.Skill){
  case 3:return 135.f; // Three Needles
  case 4:return 345.f; // Sky Kick
  case 7:return 105.f; // Thunder Palm
  case 8:return 480.f; // Wheel of Heaven
  case 9:return 246.f; // Twin Suns
  default:return 0.f;
 }
}

// Cumulative distance, sampled on the hit-stop clock. Pause between blows
// and settle the supporting foot just before each authored contact.
float StaffProgress(int Skill,float Phase){
 auto Step=[Phase](float A,float B){return Ease((Phase-A)/(B-A));};
 switch(Skill){
  case 0:return Step(.065f,.68f);
  case 3:return .28f*Step(.045f,.20f)+.32f*Step(.31f,.44f)+.40f*Step(.54f,.68f);
  case 4:return Step(.10f,.50f);
  case 7:return Step(.10f,.38f);
  case 8:return Step(.08f,.63f);
  case 9:return .54f*Step(.05f,.28f)+.46f*Step(.40f,.62f);
  default:return Step(.08f,.34f); // step into the fifth basic's pivot
 }
}

void PlanStaffStride(FRoadGame& G){
 Unit& P=G.Units[0];
 const float Range=StaffStrideRange(P);
 if(Range<=0)return;
 const V Start=P.Feet(),Facing=Dir(P.Yaw);
 // Commit once. A lock or the reticle sets the lane, never a mid-swing
 // camera turn. Divide even a short approach across all of its beats.
 V Lane=P.Skill<0||ClassicTravel()?Facing*Range:
  Flat(TravelRay(G,0,0,Range)-Start).GetClampedToMaxSize(Range);
 if((Lane|Facing)<=0)Lane=V::ZeroVector;
 if(!Lane.IsNearlyZero())P.Yaw=Lane.Rotation().Yaw;
 G.ClipDash(Start,Lane);
 P.Aim=Lane;
}

// The launch solver has already swept the vault lane and verified a free
// landing beyond the target. Apply each slice on the impact clock so that
// movement and the landing strike finish on the same frame at any FPS.
void AdvanceVault(FRoadGame& G,float D){
 Unit& P=G.Units[0];
 const float Amount=StaffProgress(0,P.Alpha())-StaffProgress(0,(P.Clock-D)/P.Duration);
 if(Amount<=0||P.Aim.IsNearlyZero())return;
 P.Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 const V Delta=P.Aim*Amount;
 const int Parts=FMath::Max(1,FMath::CeilToInt32(Delta.Size2D()/40.));
 for(int I=0;I<Parts;++I){
  const V Next=P.Feet()+Delta/double(Parts);
  FHitResult Floor;
  if(!G.W->LineTraceSingleByChannel(Floor,Next+Up*89,Next-Up*112,ECC_Visibility,
      FCollisionQueryParams(SCENE_QUERY_STAT(MonkVault),false,P.Body))||
     !P.Body->GetCharacterMovement()->IsWalkable(Floor)||Floor.ImpactPoint.Z< -865.){P.Aim=V::ZeroVector;return;}
  FHitResult Block;
  P.Body->AddActorWorldOffset(Floor.ImpactPoint+Up*2.5-P.Feet(),true,&Block);
  if(Block.bBlockingHit){P.Aim=V::ZeroVector;return;}
 }
}

void AdvanceStaffStride(FRoadGame& G,float D){
 Unit& P=G.Units[0];
 const float Amount=StaffProgress(P.Skill,P.Alpha())-StaffProgress(P.Skill,(P.Clock-D)/P.Duration);
 if(Amount<=0||P.Aim.IsNearlyZero())return;
 // A stagger, moving foe or ledge can change the clear route after cast.
 // Stop at the first obstruction. Never spend a missed step on a later beat.
 const auto* Motor=P.Body->GetCharacterMovement();
 if(!Motor->IsMovingOnGround()){P.Aim=V::ZeroVector;return;}
 const V Delta=P.Aim*Amount;
 const int Parts=FMath::Max(1,FMath::CeilToInt32(Delta.Size2D()/40.));
 for(int I=0;I<Parts;++I){
  const V From=P.Feet();
  V Step=Delta/double(Parts),Landing;
  if(G.ClipDash(From,Step))P.Aim=V::ZeroVector;
  if(Step.IsNearlyZero()||!StepLanding(G,From+Step,false,Landing,false)){
   P.Aim=V::ZeroVector;return;
  }
  const V Offset=Landing-P.Body->GetActorLocation();
  if(FMath::Abs(Offset.Z)>Motor->MaxStepHeight){P.Aim=V::ZeroVector;return;}
  FHitResult Block;
  P.Body->AddActorWorldOffset(Offset,true,&Block);
  if(Block.bBlockingHit||P.Aim.IsNearlyZero()){P.Aim=V::ZeroVector;return;}
 }
 if((P.Skill==4||P.Skill==8)&&Amount>.002f&&G.Sparks.Num()<198){
  for(int Side:{-1,1})G.Sparks.Add({P.Feet()+Up*26+Dir(P.Yaw+90)*Side*23,
    -Dir(P.Yaw)*233+Up*191,RoadHue(9),.221f,3.2f,{}});
 }
}
}
