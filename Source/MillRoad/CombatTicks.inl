// Projectiles use a swept segment per frame so a low frame rate cannot let a
// shaft skip a moving target. All checks run in world space, including cover.
namespace {
void RoadMissiles(FRoadGame& G,float D){
 auto& Units=G.Units;
 Unit& P=Units[0];
 for(int I=G.Storms.Num()-1;I>=0;I--){
  Road::Weather& F=G.Storms[I];F.Life-=D;F.Pulse-=D;
  if(F.Pulse<=0&&F.Seal!=56){
   F.Pulse=.46f;
   for(int J=1;J<Units.Num();J++){
    auto& E=Units[J];V Diff=E.Feet()-F.Center;
    if(E.Dead()||((F.Fuse||F.Seal==60)&&E.Wild())||Diff.Size()>(F.Seal?450:459)||!G.Visible(F.Center+Up*45,E.Feet()+Up*80))continue;
    float PulseDamage=F.Damage;
    if(F.Kind==0&&E.Slow>0&&G.Sheet.Has(3))PulseDamage*=1.35f;
    if(F.Kind==6&&E.Slow>0&&G.Sheet.Has(4))PulseDamage*=1.35f;
    G.TickDamage=true;G.Hit(J,PulseDamage,Diff,22);G.TickDamage=false;
    if(F.Kind==3||F.Kind==6)E.Slow=1.25;
    if(F.Kind==2||F.Kind==4){
     V End=E.Feet()+Up*78;
     G.Shots.Add({End+Up*720+Right*133,End,0,.137f,0,0,F.Kind,false});
    }
   }
   if(F.Kind==5&&V::Dist(P.Feet(),F.Center)<=450&&G.Visible(F.Center+Up*45,P.Feet()+Up*78))P.HP=FMath::Min(P.Max,P.HP+.028f*P.Max);
  }
  if(F.Life<=0)G.Storms.RemoveAtSwap(I);

 }
 for(int I=G.Shots.Num()-1;I>=0;I--){
  // Combat hooks can spawn more visual bolts and invalidate references.
  auto B=G.Shots[I];
  V From=FMath::Lerp(B.P,B.End,double(Sat(B.Age/B.Life)));
  B.Age+=D;
  V To=FMath::Lerp(B.P,B.End,double(Sat(B.Age/B.Life)));
  G.Shots[I].Age=B.Age;
  if(B.Power<=0){if(B.Age>=B.Life)G.Shots.RemoveAtSwap(I);continue;}
  if(B.Enemy){
   V Chest=P.Feet()+Up*91;
   if(FMath::PointDistToSegment(Chest,From,To)<86){
    G.Hurt(B.Power,B.P);
   }else if(B.Age<B.Life)continue;
   G.Burst(To,RoadHue(0),12,143);
   G.Shots.RemoveAtSwap(I);continue;
  }
  // Restore the caster context for impact-only talents when a missile
  // outlives its wind-down or another attack has already started.
  TGuardValue<int> RestoreSkill(P.Skill,B.Action);
  TGuardValue<float> RestoreCharge(P.Charge,B.Charge);
  int HitId=-1;
  double Closest=1.e18;
  if(B.Radius<400){
   for(int J=1;J<Units.Num();J++){
    auto& E=Units[J];if(E.Dead())continue;
    if(B.Kind==4&&(B.Action==2||B.Action==7)&&E.Wild()&&!E.Aggro)continue;
    V Chest=E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?65.:95.*E.Size());
    V Point=FMath::ClosestPointOnSegment(Chest,From,To);
    V Offset=Point-Chest;
    if(Flat(Offset).Size()>(E.ModelId==66?31.:58.)*E.Size()||FMath::Abs(Offset.Z)>(E.ModelId>=66&&E.Wild()?35.:E.Wolf()?66.:102.)*E.Size())continue;
    double Along=V::DistSquared(Point,From);
    if(Along<Closest){Closest=Along;HitId=J;}
   }
  }
  if(B.Age<B.Life&&HitId<0)continue;
  G.Shots.RemoveAtSwap(I);
  if(B.Action>=0||B.Elemental())RoadImpactEcho(G,B,HitId<0?B.End:Units[HitId].Feet()+Up*56);
  if(B.Radius>=95){
   G.Area(HitId<0?B.End:Units[HitId].Feet()+Up*30,B.Radius,B.Power,B.Kind);
   G.LegendaryMissile(B,HitId);
  }else{
   G.Burst(To,RoadHue(B.Kind),10,173);
   if(HitId<0)continue;
   auto& Victim=Units[HitId];
   bool Pull=B.Kind==10;
   G.Hit(HitId,B.Power,Pull?B.P-B.End:B.End-B.P,Pull?1880:243);
   G.LegendaryMissile(B,HitId);
   if(B.Kind==1||Pull)Victim.Slow=4;
   if(B.Kind==8){Victim.Poison=4;Victim.Venom=FMath::Min(5,Victim.Venom+1);}
   if(B.Kind==12){Victim.Slow=4;Victim.Exposed=2; if(!Victim.Boss()&&!Victim.Dead())Victim.Start(Reel,1.2);}
   if(B.Kind==2){
    V Center=Victim.Feet()+Up*95;
    int NextArc=-1;double Distance=480;
    for(int J=1;J<Units.Num();J++){
     if(J==HitId||Units[J].Dead())continue;
     V Other=Units[J].Feet()+Up*95;
     if(V::Dist(Other,Center)>=Distance||!G.Visible(Center,Other))continue;
     NextArc=J;Distance=V::Dist(Other,Center);
    }
    if(NextArc>0){
     V Other=Units[NextArc].Feet()+Up*95;
     G.Shots.Add({Center,Other,0,.17f,0,0,2,false});
     G.Hit(NextArc,.62f*B.Power,Other-Center,153);
    }
   }
  }
 }
}
void RoadRetinue(FRoadGame& G,float D){
 auto& Units=G.Units;
 Unit& P=Units[0];
 for(int I=G.Servants.Num()-1;I>=0;I--){
  Unit& U=G.Servants[I];
  const bool Pet=U.Wolf()&&U.Group==-2;
  if(!Pet)U.Ward-=D;
  if(!IsValid(U.Body)||U.Ward<=0){
   if(IsValid(U.Body)){G.Burst(U.Feet()+Up*85,RoadHue(6),23,191);U.Body->Destroy();}
   G.Servants.RemoveAtSwap(I);continue;
  }
  if(Pet){
   U.Body->SetActorHiddenInGame(G.AtSea||G.Flying);
   if(G.AtSea||G.Flying)continue;
  }
  U.Clock+=D;U.CD-=D;
  U.Body->CustomTimeDilation=P.Body->CustomTimeDilation;
  V Pos=U.Feet();
  if(V::Dist(Pos,P.Feet())>4600){
   U.Body->SetActorLocation(P.Feet()+Up*102+Dir(P.Yaw+145+I*23)*166,false,nullptr,ETeleportType::TeleportPhysics);
   U.Posed=false;Pos=U.Feet();
  }
  V Goal=P.Feet()+Dir(P.Yaw+130+I*31)*182;
  int Index=-1;float Best=1350;
  for(int J=1;J<Units.Num();J++){
   Unit& E=Units[J];if(E.Dead()||G.Flying||(E.Wild()&&!E.Aggro&&J!=G.Locked))continue;
   float Dist=V::Dist(E.Feet(),Pos);
   if((Pet||E.Dummy>=0)&&!E.Aggro&&E.Exposed<=0&&J!=G.Locked)continue;
   if(Pet&&J==G.Locked&&G.SeekingBeast(E))continue;
   const bool Preferred=Pet&&E.Exposed>0&&(Index<0||G.Units[Index].Exposed<=0);
   if(Pet&&Index>0&&G.Units[Index].Exposed>0&&E.Exposed<=0)continue;
   if((!Preferred&&Dist>=Best)||Dist>1450||!G.Visible(Pos+Up*109,E.Feet()+Up*89))continue;
   Best=Dist;Index=J;Goal=E.Feet();
  }
  V Seek=Flat(Goal-Pos).GetSafeNormal();
  auto* Motor=U.Body->GetCharacterMovement();
  if(U.Mode==Strike){
   if(!U.Hit&&U.Clock>=U.Impact){
    U.Hit=true;
    if(Index>0&&Best<208&&(Dir(U.Yaw)|Seek)>.03){
     TGuardValue<bool> MinionContact(G.TickDamage,true);
     const bool Boar=Pet&&U.ModelId==26,Stinger=Pet&&U.ModelId==27;
     auto& Prey=G.Units[Index];
     const bool Marked=Prey.Exposed>0;
     if(Stinger){
      Prey.Poison=FMath::Max(Prey.Poison,2.8f);
      Prey.Venom=FMath::Min(3,Prey.Venom+1);
     }
     const float Power=Boar?.55f:Stinger?.30f:.45f;
     G.Hit(Index,G.Sheet.Damage()*(Pet?Power*(Marked?1.9f:1.f):.56f),Seek,Boar?435:112);
     if(!Pet&&G.Sheet.Has(3))G.Mana=FMath::Min(100.f,G.Mana+3);
     G.Burst(Goal+Up*76,RoadHue(Pet?4:6),11,177);
    }
   }
   if(U.Clock>U.Duration){U.Start(Idle,1);U.CD=Pet?(U.ModelId==9?.28f:.59f):.44f;}
  }else{
   U.Yaw=FMath::FixedTurn(U.Yaw,float(Seek.Rotation().Yaw),D*571);
   if(Index>0&&Best<146&&U.CD<=0){U.Variant=(U.Variant+1)%3;U.Start(Strike,.66f,.31f);}
   else if(V::Dist(Pos,Goal)>(Index>0?107:78)){
    Motor->MaxWalkSpeed=Pet?(Index>0?785:1100):(Index>0?534:746);
    U.Body->AddMovementInput(Seek,1,true);
   }
  }
  G.Pose(U,D);
  if(!Pet&&G.Frame%7==0)G.Sparks.Add({Pos+Up*72,Up*224,RoadHue(6),.46f,3.f,{}});
 }
}
}
