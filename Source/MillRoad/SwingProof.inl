// -RoadProof -SwingProof -benchmark -fps=60 -RenderOffscreen -nosound
// Optional -SwingShots: Saved/Swing-style-fast-variant-phase.png, phases
// 0 wind-up / 1 first damage frame / 2 follow-through. Game clocks and
// actual input buffering drive the take, including hit stop.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("SwingProof"))){
 if(Frame<6)return;
 // Reference cuts. Rank 1 grants 1.2% haste and the raw cap is 2.10x.
 struct FSwingCase{int Style,Count;float Tip,Length[5],HitAt[5];};
 constexpr FSwingCase Cases[]={
  {0,5,144,{.68f,.63f,.89f,.68f,.90f},{.26f,.21f,.365f,.26f,.385f}},
  {1,3,101,{.45f,.42f,.56f},{.16f,.14f,.225f}},
  {3,3,60,{.285f,.26f,.345f},{.089f,.085f,.130f}},
  {5,3,68,{.63f,.59f,.81f},{.27f,.25f,.36f}}
 };
 // Measure excursion (largest chord) rather than accumulated distance,
 // so extra frames, hit stop and small oscillations cannot inflate it.
 struct FTravelSpan{
  TArray<V> Samples;
  double Span=0;
  void Measure(const V& Sample){
   for(const V& Past:Samples)Span=FMath::Max(Span,V::Dist(Past,Sample));
   Samples.Add(Sample);
  }
 };
 struct FPivotRange{
  double Low=DBL_MAX,High=-DBL_MAX;
  void Measure(double Value){Low=FMath::Min(Low,Value);High=FMath::Max(High,Value);}
 };
 struct FBodySweep{
  FTravelSpan Lean,Elbow,Hand;
  FTravelSpan FrontPlant,BackPlant;
  double StepHeight=0,RearHeight=0,HeelRoll=0;
  FPivotRange Shoulders,BeltHeading,HeadSide,PlateReach,PlateLift;
  bool Loaded=false;
  double TwistLo=180,TwistHi=-180;
  V BladeIn=V::ZeroVector,ContactNormal=V::ZeroVector;
  bool Reported=false;
 };
 struct FSwingRun{
  FBodySweep Sweep;
  int Starts=0,Contacts=0,Clicked=0,Released=0,ShotMask=0;
  bool Queued=false;
  float Clock=0,Gate=0,Health=0;
  bool InCut=false;
  double BendLow=180,BendHigh=0,FirstYaw=0,YawLo=0,YawHi=0;
  double MaxToeGap=0,MaxKnee=0,GuardLow=360,GuardHigh=-360;
  V PreviousElbow[2]={};
  double ElbowStep[2]={};
  double Reach=0,WorstGrip=0,Follow=0,PeakApproach=0,PeakRelease=0;
  V FirstTip=V::ZeroVector,Previous=V::ZeroVector,Contact=V::ZeroVector;
 };
 static FSwingRun Run;
 static int Pass=0,Start=6,Failures=0;
 if(Frame==6){Pass=Failures=0;Start=6;}
 if(Pass==8){
  ROAD_LOG(Display,TEXT("ROAD swing complete passes=%d failures=%d"),Pass,Failures);
  FPlatformMisc::RequestExit(false);return;
 }
 const auto& Spec=Cases[Pass/2];
 const bool Footwork=Spec.Style==0&&!FParse::Param(FCommandLine::Get(),TEXT("GreatswordReference"));
 const int Last=Spec.Count-1;
 const bool Fast=Pass%2!=0;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("SwingShots"));
 const float Rate=Fast?2.10f:1.012f;
 // Seconds per source second, sampled independently at both test ranks.
 const float RefWeight=FParse::Param(FCommandLine::Get(),TEXT("ClassicTempo"))?1.f:Spec.Style==3?1.08f:Spec.Style==0?1.06f:1.f;
 const float RefTimeScale=RefWeight*(Spec.Style==3?(Fast?.6168461f:1.1265254f):(Fast?.5789695f:1.0573527f));
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){
   ++Failures;
   ROAD_LOG(Error,TEXT("ROAD swing failed %s style=%d rate=%.3f frame=%d"),Why,Spec.Style,Rate,Frame);
  }
 };
 if(Units.Num()<2||Frame-Start>185+40*(Spec.Count-3)){
  Check(false,TEXT("fixture or combo timeout"));FPlatformMisc::RequestExit(false);return;
 }
 if(Frame==Start){
  Run=FSwingRun{};
  LoadKeys(true);TrialBuild(6,Spec.Style);Move(0,2,0);
  Sandbox.Freeze=Sandbox.Immortal=true;ToastTime=0;
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  // Isolate direct hits from poison, echoes and extra damage ticks.
  Sheet.Nodes[Spec.Style]=0;
  for(auto& Item:Sheet.Kit){Item.Sigil=0;Item.Affix=Fast?3:0;Item.Quality=Fast?4:0;}
  Run.Health=Units[1].HP=Units[1].Max=100000;
  TestHits=0;
 }
 auto& P=Units[0];
 auto& Dummy=Units[1];
 Sheet.Training[Spec.Style]=Fast?Hero::PracticeAt(99):0;
 Frenzy=Fast?3.f:0.f;
 Dummy.Push=V::ZeroVector;
 Dummy.Body->SetActorLocation(P.Body->GetActorLocation()+Front*(Run.Released?850:143),false,nullptr,ETeleportType::TeleportPhysics);
 Dummy.Yaw=180;
 // Target lock holds the attack on +X while the camera sees the weapon side.
 Locked=Frame<Start+10?-1:1;Yaw=-113;Pitch=-8;Zoom=405;Snap=true;
 if(Capture){Shake=Impulse=Punch=0;}
 if(Run.Released){
  // At peak haste, interrupt a fresh swing against air with a queued roll.
  const int Age=Frame-Run.Released;
  if(Fast){
   Tap(EKeys::LeftMouseButton,Run.Released+2,Run.Released+3);
   Tap(EKeys::LeftControl,Run.Released+4,Run.Released+5);
   if(Age==4)Check(!Guard&&P.Mode==Strike&&P.Variant==0,TEXT("attack out of guard must restart chain"));
   if(Age==13)Check(P.Mode==Roll&&TestHits==Spec.Count&&Buffer<=0,TEXT("dodge cancel"));
  }
  if(Age==(Fast?14:2)){
   ROAD_LOG(Display,TEXT("ROAD swing pass style=%d rate=%.3f contacts=%d frames=%d maxGripCm=%.3f peakStepCm=%.1f/%.1f releaseCm=%.1f"),
          Spec.Style,Rate,Run.Contacts,Run.Released-Start-10,Run.WorstGrip,Run.PeakApproach,Run.PeakRelease,Run.Follow);
   if(Spec.Style==0||Spec.Style==5){
    if(Spec.Style==0){
     ROAD_LOG(Display,TEXT("ROAD elbow steps fast=%d right=%.2f left=%.2f"),int(Fast),Run.ElbowStep[0],Run.ElbowStep[1]);
     // At 60 Hz an elbow jumping an entire upper-arm length in one
     // frame is a flipped bend plane, even with perfect hand placement.
     Check(FMath::Max(Run.ElbowStep[0],Run.ElbowStep[1])<(Fast?32.:22.),TEXT("greatsword elbow snapped"));
    }
    ROAD_LOG(Display,TEXT("ROAD planted style=%d fast=%d gapCm=%.2f kneeDeg=%.2f guardDeg=%.2f"),
      Spec.Style,int(Fast),Run.MaxToeGap,Run.MaxKnee,Spec.Style==5?Run.GuardHigh-Run.GuardLow:0.);
    if(Spec.Style==5)Check(Run.GuardHigh-Run.GuardLow>12.,TEXT("shield fixed to torso"));
   }
   ++Pass;Start=Frame+1;
  }
  return;
 }
 auto Click=[&](){Run.Clicked=Frame;Tap(EKeys::LeftMouseButton,Frame,Frame+1);};
 if(Frame==Start+10)Click();
 if(Frame==Run.Clicked+1)Tap(EKeys::LeftMouseButton,Run.Clicked,Frame);
 // Test() polls the completed simulation pose before the next GameTick.
 const float PriorStep=LastDt*P.Body->CustomTimeDilation;
 if(P.Mode==Strike){
  const int Id=P.Variant;
  if(Id<0||Id>Last||!P.Weapon||(!P.Off&&Spec.Style!=0)||!P.Mesh[6]||!P.Mesh[10]){
   Check(false,TEXT("invalid variant or missing equipment"));FPlatformMisc::RequestExit(false);return;
  }
  const FTransform Main=P.Weapon->GetComponentTransform();
  const V Back=Spec.Style==0?Main.TransformPosition(-Up*17):P.Off->GetComponentLocation();
  const bool LeftCut=Spec.Style==3&&Id==1;
  const FTransform Active=LeftCut?P.Off->GetComponentTransform():Main;
  const FQuat Facing=P.Body->GetActorQuat();
  const V Tip=Facing.UnrotateVector(Active.TransformPosition(Up*Spec.Tip)-P.Feet());
  const V Grip=Facing.UnrotateVector(Active.GetLocation()-P.Feet());
  if(FParse::Param(FCommandLine::Get(),TEXT("SwingTrace"))){
   const double Side=LeftCut?-1.:1.;
   auto Local=[&](int Joint,V Pivot){
    return Facing.UnrotateVector(P.Mesh[Joint]->GetComponentTransform().TransformPosition(Pivot)-P.Feet());
   };
   const V Root=Local(LeftCut?8:4,V(0,Side*21.1,147.8));
   const V Elbow=Local(LeftCut?9:5,V(-1.5,Side*32.5,118.4));
   ROAD_LOG(Display,TEXT("ROAD arc %d %d %d %.4f %.4f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f"),
     Spec.Style,int(Fast),Id,P.Alpha(),P.Impact/P.Duration,Grip.X,Grip.Y,Grip.Z,Tip.X,Tip.Y,Tip.Z,
     V::Dist(Root,Grip),Root.X,Root.Y,Root.Z,Elbow.X,Elbow.Y,Elbow.Z);
  }
  if(P.Clock==0){
   Check(P.Skill<0&&Id==Run.Starts&&Run.Contacts==Run.Starts,TEXT("combo order"));
   if(Run.Starts){
    const float ReleasedAt=Run.Clock+PriorStep;
    Check(Run.Queued&&ReleasedAt>=Run.Gate-.0001f&&ReleasedAt<=Run.Gate+LastDt+.0001f,TEXT("buffered chain window"));
    if(Spec.Style==0&&Id>0){
     Check(Run.Sweep.Reported,TEXT("cut truncated before follow-through"));
     const float Outgoing=Spec.Length[Id-1]*RefTimeScale;
     Check(FMath::Abs(P.SwingCarry*Outgoing-ReleasedAt)<.0001f,TEXT("lost outgoing cut phase"));
     const double TipStep=V::Dist(Run.Previous,Tip);
     ROAD_LOG(Display,TEXT("ROAD carry fast=%d into=%d frame=%d release=%.4f tipStepCm=%.1f"),
       int(Fast),Id,Frame,ReleasedAt,TipStep);
     // At the chain gate the edge is decelerating. A half-blade jump
     // to the next wind-up in one frame is a missed transition.
     Check(TipStep<Spec.Tip*.5,TEXT("greatsword snapped between swings"));
    }
   }
   Check(FMath::Abs(P.Duration-Spec.Length[Id]*RefTimeScale)<.0001f&&FMath::Abs(P.Impact-Spec.HitAt[Id]*RefTimeScale)<.0001f,TEXT("changed swing clock"));
   Check(P.Impact>=.05f,TEXT("less than three frames of anticipation"));
   Run.Gate=FMath::Max(P.Duration*.59f,P.Impact+.046f);
   Run.Sweep=FBodySweep{};
   Run.BendLow=180;Run.BendHigh=Run.YawLo=Run.YawHi=0;
   Run.FirstTip=Run.Previous=Tip;Run.Reach=Run.Follow=0;Run.InCut=Run.Queued=false;Run.ShotMask=0;++Run.Starts;
  }
  // Regression: a hit at the right time can still draw a hook. Check
  // the actual equipped blade in character space on both sides of impact.
  const bool InPlane=Spec.Style!=5&&P.Clock>=.70f*P.Impact&&
                    (Spec.Style==0?!Run.Sweep.Reported:P.Clock<=FMath::Min(.575f*P.Duration,P.Impact+.18f*P.Duration));
  if(Spec.Style==0){
   Check(Tip.Z>3.,TEXT("greatsword swept through floor"));
   // Measure what crosses the target in the rendered hand. Allow any
   // gather and recovery outside the swing, including the overhead lift.
   if(InPlane){
    auto& Sweep=Run.Sweep;
    const bool Chop=Id==Last;
    const double Side=Id%2?-1.:1.;
    if(!Run.InCut)Sweep.BladeIn=Tip;
    else{
     const V Step=Tip-Run.Previous;
     Check((Chop?Step.Z:Side*Step.Y)<5.,TEXT("greatsword reversed at contact"));
    }
    if(P.Hit&&Run.Contacts==Id)Sweep.ContactNormal=Facing.UnrotateVector(Active.GetUnitAxis(EAxis::X));
    if(P.Alpha()>=.53f){
     const V Cut=Sweep.BladeIn-Tip;
     const double DropAngle=FMath::RadiansToDegrees(FMath::Atan2(Cut.Z,FMath::Abs(Cut.Y)));
     const V EdgeTravel=V(0,Cut.Y,Cut.Z).GetSafeNormal();
     ROAD_LOG(Display,TEXT("ROAD edge fast=%d id=%d lateralCm=%.1f dropCm=%.1f descentDeg=%.1f"),
       int(Fast),Id,-Cut.Y,Cut.Z,DropAngle);
     Check(!Sweep.ContactNormal.IsNearlyZero()&&FMath::Abs(EdgeTravel|Sweep.ContactNormal)<.35,TEXT("flat of greatsword leading"));
     if(Chop)Check(Cut.Z>100.&&DropAngle>65.,TEXT("missing overhead cleave"));
     else{
      Check(Side*Cut.Y>80.,TEXT("wrong greatsword side"));
      Check(Id<2?DropAngle>2.&&DropAngle<30.:DropAngle>25.&&DropAngle<60.,TEXT("greatsword cut angle"));
     }
    }
   }
  }else if(InPlane){
   const bool Knife=Spec.Style==3;
   const double Side=Id==1?-1.:1.;
   const double Rise=Id==2?(Knife?.59:.89):Id==1&&!Knife?-.29:.32;
   const V Normal=V(0,-Side*Rise,1).GetSafeNormal();
   const V Mid(0,0,Knife?106.:Id==2?107.:Id==1?109.:106.);
   Check(FMath::Abs((Tip-Mid)|Normal)<5.&&FMath::Abs((Grip-Mid)|Normal)<5.,TEXT("crooked cut"));
   const V FlatNormal=Facing.UnrotateVector(Active.GetUnitAxis(EAxis::X));
   Check(FMath::Abs(FlatNormal|Normal)>.985,TEXT("flat of blade leading"));
   if(Run.InCut)Check(Side*(Tip.Y-Run.Previous.Y)<2.,TEXT("blade reversed at contact"));
  }
  Run.InCut=InPlane;
  if(Run.Contacts>Id){
   Run.Follow=FMath::Max(Run.Follow,V::Dist(Run.Contact,Tip));
   Run.PeakRelease=FMath::Max(Run.PeakRelease,V::Dist(Run.Previous,Tip));
  }else Run.PeakApproach=FMath::Max(Run.PeakApproach,V::Dist(Run.Previous,Tip));
  Run.Previous=Tip;
  Run.Reach=FMath::Max(Run.Reach,V::Dist(Run.FirstTip,Tip));
  auto* Skin=P.Body->GetMesh();
  Check(P.LastPosedFrame==Frame-1&&Skin&&Skin->GetSkeletalMeshAsset()&&Skin->IsVisible(),TEXT("missing pose"));
  if(Skin){
   // A perfect blade path can hide rigid arms. Sample the final skin after
   // weapon constraints, including the left dagger on the return stroke.
   const V SR=Skin->GetBoneLocation(TEXT("upperarm_r"));
   const V SL=Skin->GetBoneLocation(TEXT("upperarm_l"));
   const V E=Skin->GetBoneLocation(LeftCut?TEXT("lowerarm_l"):TEXT("lowerarm_r"));
   const V H=Skin->GetBoneLocation(LeftCut?TEXT("hand_l"):TEXT("hand_r"));
   const V Upper=E-(LeftCut?SL:SR),Fore=H-E;
   const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Upper.GetSafeNormal()|Fore.GetSafeNormal(),-1.,1.)));
   const double Y=Facing.UnrotateVector(SR-SL).Rotation().Yaw;
   if(P.Clock==0)Run.FirstYaw=Y;
   const double Turn=FMath::FindDeltaAngleDegrees(Run.FirstYaw,Y);
   if(FParse::Param(FCommandLine::Get(),TEXT("SwingTrace"))){
    ROAD_LOG(Display,TEXT("ROAD body %d %d %d %.4f %.2f %.2f %.2f %.2f"),
       Spec.Style,int(Fast),Id,P.Alpha(),Bend,Turn,Upper.Size(),Fore.Size());
   }
   const bool TracePivot=Spec.Style==0&&FParse::Param(FCommandLine::Get(),TEXT("SwingTrace"));
   if((Spec.Style==0||Spec.Style==5)&&(!Run.Sweep.Reported||TracePivot)){
    // Use the final plate bones with common bind axes, independent of the
    // Manny joints' different rest rotations. Ignore the actor's turn,
    // lunge and bob. A rigid shield following the chest scores zero.
    const int BeltId=Skin->GetBoneIndex(TEXT("wear_pelvis"));
    const int ChestId=Skin->GetBoneIndex(TEXT("wear_spine_02"));
    if(BeltId==INDEX_NONE||ChestId==INDEX_NONE){Check(false,TEXT("missing torso bones"));return;}
    const FTransform Belt=Skin->GetBoneTransform(BeltId),Chest=Skin->GetBoneTransform(ChestId);
    auto& Sweep=Run.Sweep;
    if(Spec.Style==0){
     // +Y is the actor's right. The shoulder line points right, so
     // subtract 90 degrees to put its heading on the belt's forward axis.
     const double ShoulderYaw=FMath::UnwindDegrees(Y-90.);
     const double BeltYaw=Facing.UnrotateVector(Belt.GetUnitAxis(EAxis::X)).Rotation().Yaw;
     const double HeadSide=Facing.UnrotateVector(Skin->GetBoneLocation(TEXT("wear_head"))-Belt.GetLocation()).Y;
     const V SpineOffset=Facing.UnrotateVector((SR+SL)*.5-Belt.GetLocation());
     // Compare the actual armor in breastplate space. A rigid turn of
     // the entire torso must not count as independent shoulder travel.
     const V PlateR=Chest.InverseTransformPosition(Skin->GetBoneLocation(TEXT("pauldron_r")));
     const V PlateL=Chest.InverseTransformPosition(Skin->GetBoneLocation(TEXT("pauldron_l")));
     const V Across=PlateR-PlateL;
     if(!Sweep.Reported){
      Sweep.PlateReach.Measure(Across.X);
      Sweep.PlateLift.Measure(Id==Last?(PlateR.Z+PlateL.Z)*.5:Across.Z);
     }
     // The lean and turn must coincide while the blade is still back.
     // A larger follow-through alone used to satisfy the range check.
     if(P.Clock>=.40f*P.Impact&&P.Clock<=.78f*P.Impact&&
        SpineOffset.X>22.&&ShoulderYaw*(Id%2?-1.:1.)>43.)Sweep.Loaded=true;
     for(int J=0;J<2;++J){
      const V Local=Facing.UnrotateVector(Skin->GetBoneLocation(J?TEXT("lowerarm_l"):TEXT("lowerarm_r"))-P.Feet());
      if(!Run.PreviousElbow[J].IsNearlyZero())
       Run.ElbowStep[J]=FMath::Max(Run.ElbowStep[J],V::Dist(Local,Run.PreviousElbow[J]));
      Run.PreviousElbow[J]=Local;
     }
     if(TracePivot){
      ROAD_LOG(Display,TEXT("ROAD pivot %d %d %d %.4f %.2f %.2f %.2f"),
        Spec.Style,int(Fast),Id,P.Alpha(),ShoulderYaw,BeltYaw,HeadSide);
      ROAD_LOG(Display,TEXT("ROAD balance %d %d %d %.4f %.2f %.2f %.2f %.2f %.2f"),
        int(Fast),Id,Frame,P.Alpha(),SpineOffset.X,SpineOffset.Y,SpineOffset.Z,Bend,Tip.Z);
     }
     if(!Sweep.Reported){
      Sweep.Shoulders.Measure(ShoulderYaw);
      Sweep.BeltHeading.Measure(BeltYaw);
      Sweep.HeadSide.Measure(HeadSide);
     }
    }
    if(!Sweep.Reported){
     const double Twist=Belt.InverseTransformVectorNoScale(Chest.GetUnitAxis(EAxis::X)).Rotation().Yaw;
     V Lean=Facing.UnrotateVector((SL+SR)*.5-Belt.GetLocation());
     Lean.Z=0;
     Sweep.TwistLo=FMath::Min(Sweep.TwistLo,Twist);
     Sweep.TwistHi=FMath::Max(Sweep.TwistHi,Twist);
     Sweep.Lean.Measure(Lean);
     if(Spec.Style==5){
      Sweep.Elbow.Measure(Chest.InverseTransformPosition(Skin->GetBoneLocation(TEXT("lowerarm_l"))));
      Sweep.Hand.Measure(Chest.InverseTransformPosition(Skin->GetBoneLocation(TEXT("hand_l"))));
     }
     // End on the same action beat even if capped haste skips over it.
     if(P.Alpha()>=.53f){
      ROAD_LOG(Display,TEXT("ROAD torso style=%d fast=%d id=%d twistDeg=%.2f leanCm=%.2f shieldElbowCm=%.2f shieldHandCm=%.2f"),
        Spec.Style,int(Fast),Id,Sweep.TwistHi-Sweep.TwistLo,Sweep.Lean.Span,Sweep.Elbow.Span,Sweep.Hand.Span);
      if(Spec.Style==0)ROAD_LOG(Display,TEXT("ROAD turn style=0 fast=%d id=%d shoulderDeg=%.2f..%.2f beltDeg=%.2f..%.2f headSideCm=%.2f..%.2f"),
        int(Fast),Id,Sweep.Shoulders.Low,Sweep.Shoulders.High,Sweep.BeltHeading.Low,Sweep.BeltHeading.High,Sweep.HeadSide.Low,Sweep.HeadSide.High);
      if(Spec.Style==0){
       if(Footwork){
        ROAD_LOG(Display,TEXT("ROAD footwork fast=%d id=%d liftCm=%.2f/%.2f heelCm=%.2f driftCm=%.2f/%.2f"),
          int(Fast),Id,Sweep.StepHeight,Sweep.RearHeight,Sweep.HeelRoll,Sweep.FrontPlant.Span,Sweep.BackPlant.Span);
        Check(Sweep.StepHeight>4.&&Sweep.HeelRoll>8.,TEXT("greatsword missing step or heel roll"));
        Check(Sweep.RearHeight>2.,TEXT("greatsword missing rear gather"));
        Check(Sweep.FrontPlant.Samples.Num()>=2&&Sweep.FrontPlant.Span<5.,TEXT("greatsword leading boot drifted"));
        Check(Sweep.BackPlant.Samples.Num()>=2&&Sweep.BackPlant.Span<5.,TEXT("greatsword rear toe drifted"));
       }
       const double ReachSpan=Sweep.PlateReach.High-Sweep.PlateReach.Low;
       const double LiftSpan=Sweep.PlateLift.High-Sweep.PlateLift.Low;
       ROAD_LOG(Display,TEXT("ROAD shoulders fast=%d id=%d reachCm=%.2f liftCm=%.2f"),int(Fast),Id,ReachSpan,LiftSpan);
       Check(LiftSpan>4.&&(Id==Last||ReachSpan>6.),TEXT("greatsword shoulder plates locked to chest"));
      }
      if(Spec.Style==0&&Id<Last){
       Check(Sweep.Loaded,TEXT("greatsword missing forward lean during wind-up"));
       const double TurnSpan=Sweep.Shoulders.High-Sweep.Shoulders.Low;
       Check(TurnSpan>18.&&TurnSpan>Sweep.BeltHeading.High-Sweep.BeltHeading.Low,TEXT("greatsword shoulders not driving"));
      }
      Sweep.Reported=true;
     }
    }
   }
   // Keep the knee test through lift and landing. Only allow the lead
   // sole off the floor during the deliberate step before blade contact.
   if((Footwork||((Spec.Style==0||Spec.Style==5)&&Id>0))&&P.Alpha()<=.57f){
    const FTransform Boot=Skin->GetBoneTransform(Skin->GetBoneIndex(TEXT("wear_foot_l")));
    const V Top=Skin->GetBoneLocation(TEXT("thigh_l"));
    const V Knee=Skin->GetBoneLocation(TEXT("calf_l"));
    const V Ankle=Boot.GetLocation();
    const V Axis=(Ankle-Top).GetSafeNormal();
    const V Pole=V::VectorPlaneProject(Knee-Top,Axis);
    const V Ahead=V::VectorPlaneProject(Boot.GetRotation().GetForwardVector(),Axis).GetSafeNormal();
    const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Pole|(Axis^Ahead),Pole|Ahead));
    FHitResult Floor;
    const FCollisionQueryParams Query(NAME_None,false,P.Body);
    const bool Traced=W->LineTraceSingleByChannel(Floor,Ankle+Up*25,Ankle-Up*100,ECC_Visibility,Query);
    Check(Traced,TEXT("support floor"));
    const V Sole=Boot.TransformPosition(V(0,0,-10.2));
    const double Gap=Sole.Z-Floor.ImpactPoint.Z;
    const float Until=P.Impact-P.Clock;
    if(!Footwork||Until>.185f||Until<=.022f){
     Run.MaxToeGap=FMath::Max(Run.MaxToeGap,FMath::Abs(Gap));
     Check(FMath::Abs(Gap)<5.,TEXT("lead foot unplanted"));
    }
    if(Footwork){
     auto& Step=Run.Sweep;
     const FTransform BackBoot=Skin->GetBoneTransform(Skin->GetBoneIndex(TEXT("wear_foot_r")));
     const V Toe=BackBoot.TransformPosition(V(19.4,0,-10.2));
     const V Heel=BackBoot.TransformPosition(V(-7.1,0,-10.2));
     FHitResult Under;
     Check(W->LineTraceSingleByChannel(Under,Toe+Up*25,Toe-Up*100,ECC_Visibility,Query),TEXT("rear support floor"));
     const double ToeGap=Toe.Z-Under.ImpactPoint.Z;
     if(Until>0)Step.StepHeight=FMath::Max(Step.StepHeight,Gap);
     else Step.RearHeight=FMath::Max(Step.RearHeight,ToeGap);
     Step.HeelRoll=FMath::Max(Step.HeelRoll,Heel.Z-Toe.Z);
     // Sample actual world points, not actor-relative targets. The rear
     // toe supports the wind-up and the lead sole receives the impact.
     if(Until<=.022f&&Until>=-.07f)Step.FrontPlant.Measure(Sole);
     if(Until<=.104f&&Until>=.024f){
      Step.BackPlant.Measure(Toe);
      Check(FMath::Abs(ToeGap)<5.,TEXT("rear toe unplanted"));
     }
     if(FParse::Param(FCommandLine::Get(),TEXT("SwingTrace"))){
      ROAD_LOG(Display,TEXT("ROAD stride %d %d %.4f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),
        int(Fast),Id,Until,P.Feet().X,Sole.X,Sole.Y,Gap,Toe.X,Toe.Y,ToeGap,Heel.Z-Toe.Z);
     }
    }
    if(Pole.Size()>4.)Run.MaxKnee=FMath::Max(Run.MaxKnee,FMath::Abs(Angle));
    Check(Pole.Size()<=4.||FMath::Abs(Angle)<26.,TEXT("lead knee off axis"));
    const double FacingGuard=Spec.Style==5?FMath::FindDeltaAngleDegrees(Y-90.,Facing.UnrotateVector(P.Off->GetForwardVector()).Rotation().Yaw):0.;
    Run.GuardLow=FMath::Min(FacingGuard,Run.GuardLow);
    Run.GuardHigh=FMath::Max(FacingGuard,Run.GuardHigh);
    if(FParse::Param(FCommandLine::Get(),TEXT("SwingTrace"))){
     ROAD_LOG(Display,TEXT("ROAD support %d %d %d %.4f %.2f %.2f %.2f %.2f"),Spec.Style,int(Fast),Id,P.Alpha(),Gap,Angle,Pole.Size(),FacingGuard);
    }
   }
   if(P.Alpha()<=.59f){
    Run.YawLo=FMath::Min(Run.YawLo,Turn);Run.YawHi=FMath::Max(Run.YawHi,Turn);
    if(P.Alpha()>=.06f){
     Run.BendLow=FMath::Min(Run.BendLow,Bend);Run.BendHigh=FMath::Max(Run.BendHigh,Bend);
    }
   }
   if((!Run.Queued&&Id<Last&&P.Alpha()>=.40f)||(Id==Last&&Run.Contacts==Last&&P.Hit)){
    ROAD_LOG(Display,TEXT("ROAD drive style=%d fast=%d id=%d flex=%.1f..%.1f shoulder=%.1f"),
       Spec.Style,int(Fast),Id,Run.BendLow,Run.BendHigh,Run.YawHi-Run.YawLo);
    if(Spec.Style==0)Check(Run.BendHigh-Run.BendLow>18.,TEXT("rigid greatsword elbow"));
   }
   for(int I=0;I<Skin->GetNumBones();++I){
    const FTransform T=Skin->GetBoneTransform(I);
    if(T.ContainsNaN()||!T.GetRotation().IsNormalized()||V::DistSquared(T.GetLocation(),P.Feet())>360.*360.){
     Check(false,*Skin->GetBoneName(I).ToString());break;
    }
   }
   Check(V::Dist(Main.GetLocation(),Skin->GetBoneLocation(TEXT("hand_r")))<25.&&
         V::Dist(Back,Skin->GetBoneLocation(TEXT("hand_l")))<30.,TEXT("wrist detached"));
  }
  const double RightGap=V::Dist(Main.GetLocation(),P.Mesh[6]->GetComponentTransform().TransformPosition(V(12.1,40.9,82.7)));
  const double LeftGap=V::Dist(Back,P.Mesh[10]->GetComponentTransform().TransformPosition(V(12.1,-40.9,82.7)));
  Run.WorstGrip=FMath::Max(Run.WorstGrip,FMath::Max(RightGap,LeftGap));
  Check(!Main.ContainsNaN()&&!Active.ContainsNaN()&&RightGap<.25&&LeftGap<(Spec.Style==0?1.5:.25),TEXT("bad weapon attachment"));
  Check(P.Hit==(P.Clock>=P.Impact),TEXT("impact flag"));
  if(TestHits!=Run.Contacts||Dummy.HP!=Run.Health){
   Check(TestHits==Run.Contacts+1&&Dummy.HP<Run.Health&&Id==Run.Contacts,TEXT("one damage event per swing"));
   Check(P.Hit&&P.Clock>=P.Impact&&P.Clock<P.Impact+PriorStep+.0001f,TEXT("damage outside contact frame"));
   Check(Run.Reach>Spec.Tip*.32,TEXT("no striking arc"));
   V Point,Spine;
   FMath::SegmentDistToSegmentSafe(Grip,Tip,V(143,0,40),V(143,0,150),Point,Spine);
   // Damage must not lead or trail a close-range visual miss. Measure
   // the actual equipped edge against a torso-width cylinder.
   Check(V::DistSquared(Point,Spine)<24.*24.,TEXT("weapon missed target on damage frame"));
   ROAD_LOG(Display,TEXT("ROAD swing hit style=%d rate=%.3f variant=%d frame=%d clock=%.4f/%.4f excursion=%.1f grip=%.1f,%.1f,%.1f tip=%.1f,%.1f,%.1f spineGap=%.1f"),
      Spec.Style,Rate,Id,Frame,P.Clock,P.Impact,Run.Reach,Grip.X,Grip.Y,Grip.Z,Tip.X,Tip.Y,Tip.Z,V::Dist(Point,Spine));
   Run.Contact=Tip;Run.Health=Dummy.HP;++Run.Contacts;
   if(Fast&&Run.Contacts==Spec.Count)Tap(EKeys::RightMouseButton,Frame);
  }
  if(Capture){
   // Screenshots render after this tick. Predict the first crossing, then
   // compare the real hit on the very next simulation update above.
   const float NextTime=P.Clock+LastDt*(Stop>0?.12f:1.f);
   // A fast dagger can cross impact and the follow threshold in one frame.
   // Prioritize the hit and take the follow shot once movement has resumed.
   const int Phase=!P.Hit&&NextTime>=P.Impact?1:
       P.Hit&&Stop<=0&&NextTime>=P.Impact+P.Duration*.10f?2:NextTime>=P.Impact*.50f?0:-1;
   if(Phase>=0&&!(Run.ShotMask&(1<<Phase))){
    Run.ShotMask|=1<<Phase;
    const auto File=FString::Printf(TEXT("Swing-%d-%d-%d-%d.png"),Spec.Style,int(Fast),Id,Phase);
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
   }
  }
  if(!Run.Queued&&Id<Last&&P.Alpha()>=.40f){
   Check(P.Clock<Run.Gate,TEXT("queue before release"));Click();Run.Queued=true;
  }
  Run.Clock=P.Clock;
 }else if(Run.Starts){
  Check(P.Mode==Idle&&Run.Starts==Spec.Count&&Run.Contacts==Spec.Count&&TestHits==Spec.Count,TEXT("complete recovery"));
  Check(Combo==0&&Buffer<=0,TEXT("combo failed to wrap"));
  if(Spec.Style==0)Check(Run.Sweep.Reported,TEXT("missing cleave follow-through"));
  Check(Run.Follow>Spec.Tip*.32,TEXT("missing finish after contact"));
  const float End=Spec.Length[Last]*RefTimeScale*(Fast?.79f:1.f);
  Check(Guard==Fast&&FMath::Abs(Run.Clock+PriorStep-End)<=LastDt+.0001f,TEXT("guard or idle recovery timing"));
  if(Fast)Tap(EKeys::RightMouseButton,Frame-1,Frame);
  Run.Released=Frame;
 }
 return;
}
