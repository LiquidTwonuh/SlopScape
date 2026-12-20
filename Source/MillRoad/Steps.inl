// Included in CombatArts.inl's private namespace. Probe in short segments
// from the feet, not from the sky. A roof over the caster is not a floor.
bool StepLanding(FRoadGame& G,V Goal,bool AllowShort,V& Result,bool PassUnits=true){
 auto& P=G.Units[0];
 const auto* Capsule=P.Body->GetCapsuleComponent();
 const auto* Motor=P.Body->GetCharacterMovement();
 const float Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
 const auto Body=FCollisionShape::MakeCapsule(Radius,Half);
 const auto Path=FCollisionShape::MakeCapsule(Radius,Half-14.f);
 const FCollisionQueryParams Query(SCENE_QUERY_STAT(RoadStep),false,P.Body);
 const V Start=P.Feet(),Delta=Flat(Goal-Start);
 const int Parts=FMath::Max(1,FMath::CeilToInt32(Delta.Size()/85.));
 V Foot=Start;
 bool Found=false;
 for(int I=1;I<=Parts;++I){
  const V At=Flat(Start+Delta*(double(I)/Parts))+Up*Foot.Z;
  FHitResult Floor;
  if(!G.W->LineTraceSingleByChannel(Floor,At+Up*89,At-Up*112,ECC_Visibility,Query)||
     !Motor->IsWalkable(Floor)||Floor.ImpactPoint.Z< -865.||FMath::Abs(At.X)>259930||FMath::Abs(At.Y)>259930)break;
  // Account for the round base of a capsule when standing on a slope.
  const double Lift=Radius*(1./FMath::Max(.5,Floor.ImpactNormal.Z)-1.)+2.5;
  const V Next=Floor.ImpactPoint+Up*Lift;
  // Walkers ignore Visibility. Passing an enemy is allowed, landing in one
  // is not. Retain the full upper clearance while clearing the step lip.
  if(G.W->SweepTestByChannel(Foot+Up*(Half+14),Next+Up*(Half+14),FQuat::Identity,PassUnits?ECC_Visibility:ECC_Pawn,Path,Query))break;
  Foot=Next;
  if(!AllowShort&&(I!=Parts||FMath::Abs(Next.Z-Goal.Z)>70.))continue;
  if(AllowShort&&V::DistSquared2D(Start,Next)<80.*80.)continue;
  if(G.W->OverlapBlockingTestByChannel(Next+Up*Half,FQuat::Identity,ECC_Pawn,Body,Query))continue;
  Result=Next+Up*Half;Found=true;
 }
 return Found;
}

int ShadowTarget(const FRoadGame& G,float Reach,int Specific){
 const V From=G.Units[0].Feet(),Facing=Dir(G.Yaw);
 const V Eye=G.Host->Eye->GetActorLocation(),View=G.Host->Eye->GetActorForwardVector();
 double Best=1.e9;
 int Chosen=-1;
 for(int I=1;I<G.Units.Num();++I){
  if(Specific>0&&I!=Specific)continue;
  const auto& E=G.Units[I];
  if(E.Dead()||E.HP<=0||!IsValid(E.Body)||E.Body->IsHidden())continue;
  const V Delta=E.Feet()-From;
  if(Delta.SizeSquared()>Reach*Reach)continue;
  const V Chest=E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?63.:90.*E.Size());
  // Honor an explicit lock. Free casts favor the reticle and never pull
  // peaceful wildlife into a fight.
  if(Specific<=0){
   if((E.Wild()&&!E.Aggro&&I!=G.Locked)||(Facing|Flat(Delta).GetSafeNormal())<.91||
      (View|(Chest-Eye).GetSafeNormal())<.87||!G.Visible(Eye,Chest))continue;
  }
  if(!G.Visible(From+Up*88,Chest))continue;
  const double Score=1.-(View|(Chest-Eye).GetSafeNormal())+.014*Delta.Size()/Reach;
  if(Score<Best){Chosen=I;Best=Score;}
 }
 return Chosen;
}

bool ShadowLanding(FRoadGame& G,int Id,V& Landing){
 const auto& Foe=G.Units[Id];
 const float Back=Foe.Body->GetCapsuleComponent()->GetScaledCapsuleRadius()+79.f;
 for(float Angle:{0.f,28.f,-28.f,52.f,-52.f}){
  const V Goal=Foe.Feet()-Dir(Foe.Yaw+Angle)*Back;
  if(StepLanding(G,Goal,false,Landing)&&G.Visible(Landing,Foe.Feet()+Up*74))return true;
 }
 return false;
}

bool RoadStep(FRoadGame& G,bool Behind,float Reach,const FRoadGame::FTravelPoint* Guided){
 auto& P=G.Units[0];
 const V Start=P.Feet();
 V Landing=V::ZeroVector;
 float Facing=G.Yaw;
 if(Guided){
  Landing=Guided->Floor+Up*P.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  if(Behind)Facing=(G.Units[Guided->Foe].Feet()-Landing).Rotation().Yaw;
 }else if(Behind){
  const int Id=ShadowTarget(G,Reach,G.Locked);
  if(Id<0){
   G.Notice(TEXT("Shadowstep"),TEXT("Face a visible enemy within 22 m or lock a target."),1.1f);return false;
  }
  if(!ShadowLanding(G,Id,Landing)){G.Notice(TEXT("Shadowstep"),TEXT("No clear footing behind that enemy."),1.1f);return false;}
  Facing=(G.Units[Id].Feet()-Landing).Rotation().Yaw;
 }else{
  // Default camera pitch intersects the ground well short of the intended
  // range. Only shorten to the reticle when the player is actively aiming.
  V Delta=Dir(Facing)*Reach;
  if(G.Held.Contains(EKeys::RightMouseButton)){
   Delta=Flat(G.AimPoint(4000)-Start).GetClampedToMaxSize(Reach);
   if((Delta|Dir(Facing))<0)Delta=V::ZeroVector;
  }
  if(!StepLanding(G,Start+Delta,true,Landing)){
   G.Notice(TEXT("Blink"),TEXT("No clear footing ahead."),1.1f);return false;
  }
 }
 if(!P.Body->SetActorLocation(Landing,false,nullptr,ETeleportType::TeleportPhysics))return false;
 if(!Behind)G.LegendaryBlink(Start);
 // A quick retry can succeed while the previous cast's rejection is still on screen.
 if(G.Message==(Behind?TEXT("Shadowstep"):TEXT("Blink")))G.ToastTime=0;
 auto* Motor=P.Body->GetCharacterMovement();
 Motor->StopMovementImmediately();
 Motor->SetMovementMode(MOVE_Walking);
 P.Push=V::ZeroVector;P.Posed=false;P.PrevPoseYaw=G.Yaw=Facing;
 G.Edge.Reset();G.Snap=true;
 G.BranchStepTime=0;
 const V End=P.Feet(),Line=End-Start;
 const auto Tint=Ink(Behind?"a064ff":"65dbff");
 G.Burst(Start+Up*78,Tint,17,332);
 G.Burst(End+Up*85,Tint,25,377);
 // A quick double helix contracts into the landing. No damage along the
 // route, unlike Flicker's moving blade.
 const V Side=Up^Line.GetSafeNormal();
 for(int I=0;I<32&&G.Sparks.Num()<196;++I){
  const float T=I/32.f;
  const V Rim=Side*(C(T*19)*36)+Up*(S(T*19)*56);
  for(int Sign:{-1,1}){
   G.Sparks.Add({Start+Line*T+Up*86+Rim*Sign,Line*.23-Rim*(Sign*6.),Tint,.13f+.13f*T,3.3f,{}});
  }
 }
 return true;
}
