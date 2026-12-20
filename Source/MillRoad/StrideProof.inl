if(Proof && FParse::Param(FCommandLine::Get(),TEXT("StrideFilm"))){
 if(Frame<5)return;
 const int Stage=Frame<174?0:Frame<322?1:2;
 const int T=Frame-(Stage==0?5:Stage==1?174:322);
 const float Heading=184;
 if(T==0){
  TrialBuild(6,0);Sandbox.Passive=Sandbox.Immortal=Sandbox.Endless=true;ToastTime=0;
  Move(0,4.2f,Heading);Zoom=400;Pitch=-8;Snap=true;
 }
 Held.Reset();
 Yaw=Heading;
 if(T>24 && T<(Stage==0?138:Stage==1?111:104)){
  Held.Add(EKeys::W);
  if(Stage==0)Held.Add(EKeys::Z);
  if(Stage==2)Held.Add(EKeys::LeftShift);
 }
 if(T>=14 && (Frame%2)==0)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir()/FString::Printf(TEXT("StrideReel/T%04d.png"),Frame)),false,false);
 if(Frame>=466) FPlatformMisc::RequestExit(false);
 return;
}
// -RoadProof -StrideProof -benchmark -fps=60 -nosound [-StrideShots]
// Test() runs before this tick's GameTick/Pose. Read the last *rendered* rig
// first, then set held actions for the next evaluation. No save slot is opened.
if(Proof && FParse::Param(FCommandLine::Get(),TEXT("StrideProof"))){
 if(Frame<5)return;
 struct FStrideRun {
  FString CSV;
  float Heading=0;
  int Failures=0,IdleSamples=0,WalkSamples=0,JogSamples=0,SprintSamples=0,ReverseSamples=0,SlopeSamples=0;
  int Holds[2]={},Pairs=0,Ends=0;
  V Anchor[2]={},Previous[2]={};
  double PeakDrift=0,PeakStep=0,StepSum=0;
 };
 static FStrideRun Run;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Run.Failures;ROAD_LOG(Error,TEXT("ROAD stride failed %s frame %d"),Why,Frame);}
 };
 const bool Film=FParse::Param(FCommandLine::Get(),TEXT("StrideShots"));
 if(Frame==5){
  Run=FStrideRun{};
  TrialBuild(6,0);Sandbox.Passive=Sandbox.Immortal=Sandbox.Endless=true;ToastTime=0;
  // Pick a clear lane around the village. No test floor, no scripted velocity.
  const V StartPoint=Ground(V(100,0,0));
  const FCollisionQueryParams Probe(NAME_None,false,Units[0].Body);
  double Best=DBL_MAX;
  for(int H:{0,15,-15,30,-30,45,-45,60,-60,75,-75,90,-90,105,-105,120,-120,135,-135,150,-150,165,-165,180}){
   V Prev=StartPoint;
   double Cost=0;
   for(int N=1;N<=27;++N){
    V To=StartPoint+Dir(H)*(150.*N);To.Z=Prev.Z;
    FHitResult Hit;
    if(!W->LineTraceSingleByChannel(Hit,To+Up*115,To-Up*115,ECC_Visibility,Probe)
       ||Hit.ImpactNormal.Z<.93||FMath::Abs(Prev.Z-Hit.ImpactPoint.Z)>52.
       ||W->SweepTestByChannel(Prev+Up*107,Hit.ImpactPoint+Up*107,FQuat::Identity,
          ECC_Pawn,FCollisionShape::MakeCapsule(37,89),Probe)){
     Cost+=1000.*(28-N);break;
    }
    Prev=Hit.ImpactPoint;Cost+=FMath::Abs(Prev.Z-StartPoint.Z)*.03;
   }
   if(Cost<Best){Best=Cost;Run.Heading=H;}
   if(Best<1.)break;
  }
  Move(0,1,Run.Heading);
  Pitch=-10;Zoom=395;
  ROAD_LOG(Display,TEXT("ROAD stride village heading %.1f cost %.1f"),Run.Heading,Best);
  Run.CSV.Reserve(600000);
  Run.CSV=TEXT("frame,command,dt,speed,yaw,mode,clip,phase,weight,grounded,x,y,z");
  for(const TCHAR* Bone:{TEXT("pelvis"),TEXT("head"),TEXT("hand_r"),TEXT("hand_l"),TEXT("calf_r"),TEXT("calf_l")})
   Run.CSV+=FString::Printf(TEXT(",%s_x,%s_y,%s_z"),Bone,Bone,Bone);
  for(const TCHAR* Side:{TEXT("r"),TEXT("l")})
   for(const TCHAR* Field:{TEXT("contact"),TEXT("ankle_x"),TEXT("ankle_y"),TEXT("ankle_z"),TEXT("qx"),TEXT("qy"),TEXT("qz"),TEXT("qw"),
      TEXT("sole_x"),TEXT("sole_y"),TEXT("sole_z"),TEXT("floor_hit"),TEXT("slope_deg"),TEXT("gap_cm"),TEXT("hold_frames"),TEXT("step_cm"),TEXT("drift_cm")})
    Run.CSV+=FString::Printf(TEXT(",%s_%s"),Side,Field);
  Run.CSV+=TEXT("\n");
 }

 auto& LeadHero=Units[0];
 auto* Skin=LeadHero.Body->GetMesh();
 const int Sample=Frame-1;
 if(Sample>=10){
  if(!Skin||!Skin->IsVisible()||!Cast<UMillMotion>(Skin->GetAnimInstance())||
     Skin->GetBoneIndex(TEXT("foot_r"))<0||Skin->GetBoneIndex(TEXT("foot_l"))<0){
   Check(false,TEXT("missing skinned hero"));FPlatformMisc::RequestExit(false);return;
  }
  const TCHAR* Command=Sample<48?TEXT("idle"):Sample<168?TEXT("walk"):Sample<264?TEXT("jog"):
   Sample<372?TEXT("sprint"):Sample<410?TEXT("slow"):Sample<480?TEXT("reverse"):
   Sample<540?TEXT("stop"):Sample<564?TEXT("ramp_settle"):Sample<686?TEXT("ramp_walk"):TEXT("ramp_stop");
  const double Velocity=LeadHero.Body->GetVelocity().Size2D();
  const V At=LeadHero.Feet();
  const bool Grounded=LeadHero.Body->GetCharacterMovement()->IsMovingOnGround();
  const bool Loaded=!LiveMotion.ClipName.IsEmpty()&&LiveMotion.Weight>.9f;
  if(Loaded&&Grounded){
   if(Sample>=20&&Sample<48&&Velocity<1.)++Run.IdleSamples;
   if(Sample>=48&&Sample<168&&Velocity>130.&&Velocity<255.)++Run.WalkSamples;
   if(Sample>=168&&Sample<264&&Velocity>315.&&Velocity<690.)++Run.JogSamples;
   if(Sample>=264&&Sample<372&&Velocity>700.)++Run.SprintSamples;
   if(Sample>=410&&Sample<480&&(LeadHero.Body->GetVelocity()|Dir(Run.Heading))< -250.)++Run.ReverseSamples;
  }
  Run.CSV+=FString::Printf(TEXT("%d,%s,%.6f,%.3f,%.3f,%d,\"%s\",%.5f,%.5f,%d"),
    Sample,Command,LastDt,Velocity,LeadHero.Yaw,LeadHero.Mode,*LiveMotion.ClipName,LiveMotion.Phase,LiveMotion.Weight,int(Grounded));
  auto XYZ=[](const V& A){return FString::Printf(TEXT(",%.4f,%.4f,%.4f"),A.X,A.Y,A.Z);};
  Run.CSV+=XYZ(At);
  for(const TCHAR* Bone:{TEXT("pelvis"),TEXT("head"),TEXT("hand_r"),TEXT("hand_l"),TEXT("calf_r"),TEXT("calf_l")}){
   const V Joint=Skin->GetBoneLocation(FName(Bone));
   Check(!Joint.ContainsNaN(),TEXT("invalid joint"));Run.CSV+=XYZ(Joint);
  }
  bool OnRamp=false;
  for(int I=0;I<2;I++){
   const FTransform Foot=Skin->GetBoneTransform(Skin->GetBoneIndex(I?TEXT("foot_l"):TEXT("foot_r")));
   Check(!Foot.ContainsNaN(),TEXT("invalid boot"));
   // The native foot now uses Manny's reference axes. The boot socket
   // carries the original sole frame used for heel/toe measurements.
   const FTransform Boot=Skin->GetBoneTransform(Skin->GetBoneIndex(I?TEXT("wear_foot_l"):TEXT("wear_foot_r")));
   Check(V::Dist(Boot.GetLocation(),Foot.GetLocation())<.05,TEXT("boot registration"));
   const FQuat Q=Boot.GetRotation();
   const V Ankle=Foot.GetLocation();
   FHitResult FloorHit;
   const FCollisionQueryParams Query(NAME_None,false,LeadHero.Body);
   const bool Traced=W->LineTraceSingleByChannel(FloorHit,Ankle+Up*30,Ankle-Up*115,ECC_Visibility,Query)&&FloorHit.ImpactNormal.Z>.72;
   const V Normal=Traced?V(FloorHit.ImpactNormal):Up;
   const double Slope=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Normal.Z,0.,1.)));
   // Match FootPlant's heel/toe rocker in the ground plane. The ankle moves
   // when a boot rolls from heel to toe even with a perfectly planted sole.
   const FQuat Rise=FQuat::FindBetweenNormals(Up,Normal);
   const V Forward=Rise.UnrotateVector(Q.GetForwardVector());
   const double Pivot=Forward.Z<0.?19.4:-7.1;
   const V Sole=Boot.TransformPosition(V(Pivot,0,-10.2))-Rise.RotateVector(Forward.GetSafeNormal2D()*Pivot);
   const double Gap=Traced?((Sole-FloorHit.ImpactPoint)|Normal):0.;
   const float Contact=LiveMotion.Contact[I];
   const bool Support=Grounded&&Loaded&&Contact>=.55f;
   double StepCm=0,DriftCm=0;
   if(!Support||Sample==540)Run.Holds[I]=0;
   if(Support){
    if(Run.Holds[I]++==0){Run.Anchor[I]=Sole;++Run.Ends;}
    else{
     StepCm=V::Dist(Sole,Run.Previous[I]);DriftCm=V::Dist(Sole,Run.Anchor[I]);
     ++Run.Pairs;Run.StepSum+=StepCm;
     Run.PeakDrift=FMath::Max(Run.PeakDrift,DriftCm);Run.PeakStep=FMath::Max(Run.PeakStep,StepCm);
    }
    Run.Previous[I]=Sole;
    if(Sample>=564&&Sample<686&&Traced&&Slope>8.&&Velocity>100.)OnRamp=true;
   }
   Run.CSV+=FString::Printf(TEXT(",%.5f"),Contact)+XYZ(Ankle)+FString::Printf(TEXT(",%.6f,%.6f,%.6f,%.6f"),Q.X,Q.Y,Q.Z,Q.W)
     +XYZ(Sole)+FString::Printf(TEXT(",%d,%.3f,%.4f,%d,%.4f,%.4f"),int(Traced),Slope,Gap,Run.Holds[I],StepCm,DriftCm);
  }
  Run.CSV+=TEXT("\n");
  if(OnRamp)++Run.SlopeSamples;
 }

 Held.Reset();
 if(Frame>=720){
  Check(Run.IdleSamples>5,TEXT("idle"));Check(Run.WalkSamples>30,TEXT("walk"));
  Check(Run.JogSamples>30,TEXT("jog"));Check(Run.SprintSamples>30,TEXT("sprint"));
  Check(Run.ReverseSamples>10,TEXT("reverse"));Check(Run.SlopeSamples>12,TEXT("ramp contacts"));
  Check(Run.Pairs>80,TEXT("support coverage"));
  Check(Run.PeakDrift<2. && Run.PeakStep<1.5,TEXT("planted boot moved"));
  Check(LeadHero.Body->GetVelocity().Size2D()<8.,TEXT("stop"));
  const FString Output=FPaths::ProjectSavedDir()/TEXT("StrideProof.csv");
  Check(FFileHelper::SaveStringToFile(Run.CSV,*Output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("CSV write"));
  ROAD_LOG(Display,TEXT("ROAD stride complete failures=%d samples idle/walk/jog/sprint/reverse/ramp=%d/%d/%d/%d/%d/%d contacts=%d pairs=%d mean_step_cm=%.3f max_step_cm=%.3f max_drift_cm=%.3f"),
    Run.Failures,Run.IdleSamples,Run.WalkSamples,Run.JogSamples,Run.SprintSamples,Run.ReverseSamples,Run.SlopeSamples,
    Run.Ends,Run.Pairs,Run.StepSum/FMath::Max(1,Run.Pairs),Run.PeakStep,Run.PeakDrift);
  FPlatformMisc::RequestExit(false);return;
 }
 if(Frame==540){
  // Same navigable cave descent exercised by DoorProof, starting on the grade.
  Move(103.f,-22.7f,0);Pitch=-15;Zoom=326;
 }
 if(Frame<48){Yaw=Run.Heading+145;}
 if(Frame>=48&&Frame<480){
  // Switching between forward and strafe gives chase and profile views
  // without changing the direction of travel. Reverse using real input.
  const bool Profile=(Frame>=80&&Frame<138)||(Frame>=197&&Frame<244)||(Frame>=291&&Frame<349)||Frame>=395;
  Yaw=Run.Heading-(Profile?90.f:0.f);
  Held.Add(Frame>=410?EKeys::A:Profile?EKeys::D:EKeys::W);
  if(Frame<168)Held.Add(EKeys::Z);
  if(Frame>=264&&Frame<372)Held.Add(EKeys::LeftShift);
 }
 if(Frame>=564&&Frame<686){Held.Add(EKeys::W);Held.Add(EKeys::Z);}
 if(Film){
  for(int N:{38,66,98,114,147,185,207,223,258,282,309,322,339,362,416,453,485,526,603,660})
   if(Frame==N)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
     FPaths::ProjectSavedDir()/FString::Printf(TEXT("Stride-%03d.png"),N)),false,false);
 }
 return;
}
