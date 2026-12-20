// Display and collision share the same footprints and timings. DragonAim,
// DragonStart and DragonTarget are immutable from the first tell to recovery.
namespace Road::DrakeFight {
enum Move {Claw=0,Pounce,Breath,Eruption,Buffet};
struct Attack {
 float Length,Impact,Power,Reach;
};
static constexpr Attack Red[]={
 {1.43f,.55f,1280,426},{1.86f,.765f,2050,297},{2.21f,.55f,1850,1510},
 {2.12f,.63f,2190,174},{1.94f,.58f,1570,662}
};
static constexpr Attack Adamant[]={
 {1.51f,.55f,1110,411},{1.96f,.765f,1680,276},{2.35f,.55f,1630,1350},
 {2.06f,.63f,1900,166},{1.88f,.58f,1420,644}
};
static constexpr Attack Black[]={
 {1.20f,.55f,2120,456},{1.58f,.765f,2820,318},{1.94f,.55f,2570,1740},
 {1.73f,.63f,2960,186},{1.63f,.58f,2290,730}
};
static constexpr float Cone=34,ClawAngle=64,EyeRadius=180,HeatStart=205;
static const Attack& Terms(const Unit& E){
 return (E.DragonKind==3?Adamant:E.DragonKind==2?Black:Red)[E.DragonMove];
}
static float Sweep(float Phase){
 return -26+52*Ease((Phase-.55f)/.23f);
}
static int Vents(const Unit& E){return E.DragonKind==1?3:E.Variant?6:4;}
static V Vent(const Unit& E,int J){
 if(!J)return E.DragonTarget;
 const int Outer=Vents(E)-1;
 return E.DragonTarget+Dir(E.DragonAim+90+360.f*(J-1)/Outer)*(Outer==2?504:538);
}
static FLinearColor Hue(const Unit& E){
 return Ink(E.DragonKind==3?"6affac":E.DragonKind==1?"ff4e15":E.Variant?"ff2571":"c257ff");
}
}
void FRoadGame::DragonTick(int I,float D){
 namespace Drake=Road::DrakeFight;
 auto& E=Units[I];auto& P=Units[0];
 if(!E.DragonKind||E.Dead())return;
 const bool Black=E.DragonKind==2;
 E.DragonAge+=D;
 const V At=E.Feet(),Here=P.Feet(),Delta=Here-At;
 const float Gap=float(Delta.Size2D());
 auto* Motor=E.Body->GetCharacterMovement();
 auto Disengage=[&](){
  Motor->StopMovementImmediately();
  E.Aggro=false;E.DragonMove=0;E.DragonPhase=0;
  E.Start(Idle,1);
 };
 // Trial pause holds the current pose. Leaving the fight clears every tell,
 // including one armed on the frame the player died.
 if(Trial&&Sandbox.Freeze){
  if(E.Mode==Strike)E.Clock=E.DragonPhase*E.DragonLength;
  Motor->StopMovementImmediately();return;
 }
 if(P.Dead()||Flying||AtSea||V::Dist2D(Here,E.Home)>4540||V::Dist2D(At,E.Home)>4200){
  if(E.Aggro||E.HP<E.Max||E.Mode==Strike||V::Dist2D(At,E.Home)>175){
   Disengage();
   E.Variant=E.DragonBeat=0;E.HP=E.Max;E.CD=.65f;
   E.Push=V::ZeroVector;E.Poison=E.Slow=E.Exposed=0;E.Venom=0;
   E.Body->SetActorLocation(E.Home+Up*(E.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),
                            false,nullptr,ETeleportType::TeleportPhysics);
   Motor->SetMovementMode(MOVE_Walking);
  }
  return;
 }
 const bool Sight=Gap<4200&&Visible(At+Up*142,Here+Up*87);
 if(!E.Aggro&&Gap<AlertReach(E,Black?2370.f:1940.f)&&Sight){E.Aggro=true;RevealDagger(true);}
 if(!E.Aggro){if(E.Mode==Strike)Disengage();return;}
 if(E.Mode!=Strike){
  E.DragonMove=0;E.DragonPhase=0;
  // Change the next attack, never widen an already displayed danger area.
  if(Black&&!E.Variant&&E.HP<=E.Max*.5f){
   E.Variant=1;
   Notice(E.Name(),TEXT("Enraged    /    Watch the ground"),1.65f);
   Burst(At+Up*210,Drake::Hue(E),44,480);Sound(TEXT("crack"),.57f);
  }
  const V Face=Flat(Delta).GetSafeNormal();
  const float Heading=float(Face.Rotation().Yaw);
  E.Yaw=FMath::FixedTurn(E.Yaw,Heading,D*(Black?317.f:236.f));
  if(E.CD>0){Motor->StopMovementImmediately();return;}
  if(!Sight||Gap>2470){
   if(Gap<155)return;
   const V Ahead=At+Face*205;
   const V FloorAhead=Ground(Ahead);
   if(FloorAhead.Z<At.Z-155||FloorAhead.Z< -805||FloorAhead.Z>At.Z+145){
    Motor->StopMovementImmediately();return;
   }
   Motor->MaxWalkSpeed=(Black?(E.Variant?979.f:836.f):681.f)*(E.Slow>0?.55f:1.f);
   E.Body->AddMovementInput(Face,1,true);return;
  }
  Motor->StopMovementImmediately();
  const int Index=E.DragonBeat%5;
  int Style=Index==0?Drake::Claw:Index==1?Drake::Breath:Index==2?Drake::Eruption:
           Index==3?Drake::Buffet:Drake::Pounce;
  if(E.DragonKind==3&&(Index==0||Index==4))Style=Drake::Eruption;
  if(Gap>900||((Style==Drake::Claw||Style==Drake::Buffet)&&Gap>550))Style=Drake::Pounce;
  if(Style==Drake::Pounce&&Gap<525)Style=Drake::Claw;
  if(Style==Drake::Claw&&Gap>390)Style=Drake::Breath;
  if(Style==Drake::Breath&&Gap<Drake::HeatStart)Style=Drake::Claw;
  E.DragonBeat++;
  E.DragonStart=At;E.DragonTarget=Ground(Here);
  E.DragonAim=Heading;
  if(Style==Drake::Pounce){
   // Lead a retreat only once. The lip of the shore or a wall cancels
   // the jump before the warning is shown.
   const V Intercept=Flat(P.Body->GetVelocity()*.21).GetClampedToMaxSize(155);
   const V Proposal=Ground(Here+Intercept-Face*145);
   bool Clear=Proposal.Z> -805&&FMath::Abs(Proposal.Z-Here.Z)<184&&
              V::Dist2D(Proposal,E.Home)<4050&&Visible(At+Up*115,Proposal+Up*115);
   V Prior=At;
   for(int J=1;Clear&&J<=10;++J){
    const V Probe=Ground(At+(Proposal-At)*(J*.10));
    Clear=Probe.Z> -805&&FMath::Abs(Probe.Z-Prior.Z)<133;
    Prior=Probe;
   }
   if(Clear){
    E.DragonTarget=Proposal;
    E.DragonAim=float((Proposal-At).Rotation().Yaw);
   }else Style=Drake::Eruption;
  }
  E.DragonMove=Style;
  const auto& A=Drake::Terms(E);
  E.DragonLength=A.Length*(E.Variant?.87f:1.f);
  E.Start(Strike,E.DragonLength,E.DragonLength*A.Impact);
  E.Yaw=E.DragonAim;
  Sound(Style==Drake::Breath?TEXT("ember"):TEXT("rush"),.36f);
  return;
 }
 const auto& A=Drake::Terms(E);
 const float T=E.Alpha(),Last=E.DragonPhase;
 E.DragonPhase=T;
 const int Style=E.DragonMove;
 const auto Hue=Drake::Hue(E);
 const bool First=Last<A.Impact&&T>=A.Impact;
 const V Origin=E.DragonStart;
 if(Style==Drake::Pounce&&T>=.47f&&T<A.Impact){
  // Character movement sweeps the capsule. Only a landing inside the
  // announced circle can hurt the player, never the travel frame.
  const V Remain=Flat(E.DragonTarget-At);
  const float Left=FMath::Max(D,(A.Impact-T)*E.DragonLength);
  const float Rate=Black?(E.Variant?8450.f:7210.f):5500.f;
  const V RushVelocity=(Remain/Left).GetClampedToMaxSize(Rate*(E.Slow>0?.72f:1.f));
  Motor->MaxWalkSpeed=FMath::Max(1.f,float(RushVelocity.Size()));
  Motor->Velocity=RushVelocity;
  E.Body->AddMovementInput(RushVelocity.GetSafeNormal(),1,true);
 }else Motor->StopMovementImmediately();
 if(First){
  Shake=FMath::Max(Shake,Gap<960?6.f:2.4f);
  Sound(Style==Drake::Breath?TEXT("ember"):Style==Drake::Eruption?TEXT("crack"):TEXT("club"),.56f);
 }
 bool InRange=false;
 const float Angle=float(FRotator::NormalizeAxis((Here-Origin).Rotation().Yaw-E.DragonAim));
 const float Distance=float(V::Dist2D(Origin,Here));
 if(Style==Drake::Breath&&T>=.55f&&Last<.78f){
  // Test the swept interval even when a long frame steps over the player.
  const float A0=Drake::Sweep(Last),A1=Drake::Sweep(T);
  InRange=Distance>=Drake::HeatStart&&Distance<=A.Reach&&Angle>=A0-8&&Angle<=A1+8;
  if(First)Burst(E.DragonMouth,Hue,28,296);
 }else if(First){
  if(Style==Drake::Claw){
   InRange=Distance<=A.Reach&&FMath::Abs(Angle)<=Drake::ClawAngle;
   Burst(Origin+Dir(E.DragonAim)*305+Up*73,Hue,17,314);
  }else if(Style==Drake::Pounce){
   if(V::Dist2D(At,E.DragonTarget)<205){
    InRange=V::Dist2D(E.DragonTarget,Here)<=A.Reach&&FMath::Abs(E.DragonTarget.Z-Here.Z)<180;
    Burst(E.DragonTarget+Up*21,Hue,46,620);
   }
  }else if(Style==Drake::Buffet){
   InRange=Distance>=Drake::EyeRadius&&Distance<=A.Reach;
   for(int N=0;N<12;++N)Burst(Origin+Dir(N*30)*408+Up*85,Hue,5,295);
  }else if(Style==Drake::Eruption){
   for(int N=0;N<Drake::Vents(E);++N){
    const V Mark=Ground(Drake::Vent(E,N));
    InRange|=V::Dist2D(Here,Mark)<=A.Reach&&FMath::Abs(Here.Z-Mark.Z)<175;
    Burst(Mark+Up*24,Hue,23,484);
   }
  }
 }
 if(!E.Hit&&InRange&&Sight&&FMath::Abs(Delta.Z)<445){
  E.Hit=true;
  const float HPBefore=P.HP;
  Hurt(A.Power*(E.Variant?1.17f:1.f),At,I);
  if(E.Mode!=Strike){E.DragonMove=0;E.DragonPhase=0;E.CD=.45f;return;}
  if(Style==Drake::Buffet&&P.HP<HPBefore&&!Guard)P.Push+=Flat(Delta).GetSafeNormal()*1030;
 }
 if(T>=1){
  E.Start(Idle,1);E.DragonMove=0;E.DragonPhase=0;
  E.CD=Black?(E.Variant?.33f:.47f):.68f;
 }
}

void FRoadGame::DragonWarnings(TFunctionRef<void(V,V,float,FLinearColor,float)> DrawStroke,
                               TFunctionRef<void(V,float,float,float,FLinearColor,float,float)> DrawArc){
 namespace Drake=Road::DrakeFight;
 for(const auto& E:Units){
  if(!E.DragonKind||E.Dead()||!E.Aggro||E.Body->IsHidden())continue;
  const auto Hue=Drake::Hue(E);
  const auto Gold=Ink(E.DragonKind==2?"ffa759":"ffef82");
  const auto White=Ink("fff2c2");
  if(E.Variant){
   const V Heart=E.Feet()+Up*262;
   for(int J=0;J<5;++J){
    const V Coals=Heart+Dir(E.DragonAge*92+72*J)*145+Up*(66*S(E.DragonAge*9+J));
    DrawStroke(Coals,Coals+Up*42,8,Hue,.71f);
   }
  }
  if(E.Mode!=Strike)continue;
  const int Style=E.DragonMove;
  const auto& A=Drake::Terms(E);
  const float T=E.DragonPhase;
  const float Warn=Sat(T/A.Impact),StrikeFade=1-Ease((T-A.Impact)/.18f);
  const V Origin=E.DragonStart;
  const float Heading=E.DragonAim;
  const float Pulse=.74f+.23f*S(E.DragonAge*18);
  if(Style!=Drake::Breath&&StrikeFade<=0)continue;
  auto Surface=[&](V Pt){
   const V HitFloor=Ground(Pt);
   return FMath::Abs(HitFloor.Z-Pt.Z)<490?HitFloor+Up*17:Pt+Up*17;
  };
  auto Line=[&](V A0,V A1,float Wd,float Alpha){
   DrawStroke(A0,A1,Wd,Hue,Alpha);
   DrawStroke(A0+Up*2,A1+Up*2,Wd*.28f,Gold,Alpha);
  };
  auto Rim=[&](V Centre,float Radius,float StartAngle,float SweepAngle,int Count,float Alpha){
   V Old=Surface(Centre+Dir(StartAngle)*Radius);
   for(int J=1;J<=Count;J++){
    const V NewPoint=Surface(Centre+Dir(StartAngle+SweepAngle*J/Count)*Radius);
    Line(Old,NewPoint,12,Alpha);
    Old=NewPoint;
   }
  };
  if(Style==Drake::Pounce||Style==Drake::Eruption){
   const int Count=Style==Drake::Pounce?1:Drake::Vents(E);
   for(int J=0;J<Count;J++){
    const V Pt=J?Drake::Vent(E,J):E.DragonTarget;
    const V Mid=Surface(Pt);
    Rim(Pt,A.Reach,0,360,24,StrikeFade);
    DrawArc(Mid,A.Reach*.97f,Heading,360,Hue,.36f*StrikeFade,A.Reach*.74f);
    DrawArc(Mid+Up*4,A.Reach*(1.02f-.92f*Warn),0,360,Gold,.91f*StrikeFade,14);
    if(Style==Drake::Eruption){
     // A tiny pilot flame swells into a spire at the moment of detonation.
     const float Height=T<A.Impact?38+48*Warn:453*StrikeFade;
     for(int N=0;N<5;++N){
      const V Base=Mid+Dir(72*N+E.DragonAge*133)*(T<A.Impact?23:98);
      DrawStroke(Base,Mid+Up*Height,23+38*Warn,Hue,StrikeFade*.61f);
     }
     DrawStroke(Mid,Mid+Up*Height*.80,16,White,StrikeFade*Pulse);
    }else{
     const V Along=Dir(Heading),Across=Dir(Heading+90);
     for(int N=1;N<=3;N++){
      const V Point=Mid-Along*(N*64-49);
      for(int Sign:{-1,1})
       Line(Point,Point-Along*40+Across*Sign*54,9,StrikeFade*Pulse);
     }
    }
   }
  }else if(Style==Drake::Buffet){
   // A ring, leaving a safe pocket tight against the dragon.
   Rim(Origin,A.Reach,0,360,44,StrikeFade);
   Rim(Origin,Drake::EyeRadius,0,360,24,StrikeFade);
   for(int J=0;J<12;J++){
    const V Ray=Dir(30*J);
    const V Tip=Surface(Origin+Ray*(Drake::EyeRadius+(A.Reach-Drake::EyeRadius)*Warn));
    DrawStroke(Tip-Ray*98,Tip,18,Hue,Pulse*StrikeFade);
    if(T>=A.Impact)DrawStroke(Tip,Tip+Up*145,16,Gold,.8f*StrikeFade);
   }
  }else{
   const bool Fire=Style==Drake::Breath;
   const float ArcAngle=Fire?Drake::Cone:Drake::ClawAngle;
   const float Inner=Fire?Drake::HeatStart:45.f;
   const float Alpha=Fire?1-Ease((T-.78f)/.13f):StrikeFade;
   Rim(Origin,A.Reach,Heading-ArcAngle,2*ArcAngle,26,Alpha);
   if(Fire)Rim(Origin,Inner,Heading-ArcAngle,2*ArcAngle,10,Alpha);
   for(float Sign:{-1.f,1.f}){
    const V Ray=Dir(Heading+Sign*ArcAngle);
    V Prev=Surface(Origin+Ray*Inner);
    for(int J=1;J<=8;++J){
     V Point=Surface(Origin+Ray*(Inner+(A.Reach-Inner)*(J*.125f)));
     Line(Prev,Point,12,Alpha);Prev=Point;
    }
   }
   if(!Fire){
    DrawArc(Origin+Up*24,A.Reach,Heading-ArcAngle,2*ArcAngle,Hue,.48f*Alpha,A.Reach*.78f);
    DrawArc(Origin+Up*30,A.Reach*Warn+1,Heading-ArcAngle,2*ArcAngle,White,Alpha,11);
    if(T>A.Impact-.1f)for(int J=0;J<3;J++)
     DrawArc(Origin+Up*(77+26*J),A.Reach-25*J,Heading-ArcAngle,2*ArcAngle,Gold,.92f*Alpha,16);
   }else{
    const V Maw=E.DragonMouth;
    if(T<.55f){
     for(int J=0;J<6;J++){
      const V Ray=Dir(J*60+E.DragonAge*146);
      DrawStroke(Maw+Ray*(84-54*Warn),Maw,12+20*Warn,Hue,Pulse);
     }
     const V Left=Dir(Heading-26);
     DrawStroke(Surface(Origin+Left*220),Surface(Origin+Left*A.Reach),16,Gold,Warn);
    }else if(T<=.87f){
     const V Forward=Dir(Heading+Drake::Sweep(T));
     const V Lateral=Up^Forward;
     const V GroundEnd=Surface(Origin+Forward*A.Reach);
     // Billowing fire follows the jaw while the floor contact sweeps
     // through the same angular range tested by DragonTick.
     for(int J=-3;J<=3;++J){
      V Prior=Maw;
      for(int K=1;K<=12;K++){
       const float U=K/12.f;
       const float Noise=K*.87f-E.DragonAge*16+J*.93f;
       const V FlamePoint=Maw+(GroundEnd-Maw)*U+Lateral*((J*48+33*S(Noise))*U)
         +Up*(38*S(Noise*2)*U+39*S(PI*U));
       DrawStroke(Prior,FlamePoint,(35+59*U)*(1+.24f*C(Noise)),Hue,Alpha*.64f);
       DrawStroke(Prior,FlamePoint,13+17*U,J==0?White:Gold,Alpha*.89f);
       Prior=FlamePoint;
      }
     }
    }
   }
  }
 }
}
