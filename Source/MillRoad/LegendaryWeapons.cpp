#include "Road.h"

using namespace Road;

namespace {
bool CanTriggerWeapon(const FRoadGame& G,LegendId Id){
 return G.Sheet.Wears(Id)&&!G.TickDamage&&!G.Flying&&!G.AtSea&&!G.CampActive()
  &&!G.Units.IsEmpty()&&!G.Units[0].Dead();
}

constexpr int BellSeal=60;
constexpr float ArcRange=600.f;
constexpr float KnifeReach=455.f;

// Terrain-following shocks stop at a wall, a cliff or a hole. A local probe
// prevents the ray from finding the roof of a tunnel or bridge overhead.
bool NextShock(const FRoadGame& G,V Last,V Probe,V& Out){
 Probe.Z=Last.Z;
 FHitResult Hit;
 if(!G.W->LineTraceSingleByChannel(Hit,Probe+Up*125,Probe-Up*135,ECC_Visibility)
  ||Hit.ImpactNormal.Z<.55||!G.Visible(Last+Up*55,Hit.ImpactPoint+Up*55))return false;
 Out=Hit.ImpactPoint;
 return true;
}
}

void FRoadGame::LegendaryFinisher(){
 const Unit& P=Units[0];
 if(P.Variant!=2||P.Skill>=0)return;
 const V Start=P.Feet();
 if(CanTriggerWeapon(*this,LegendId::Bell)){
  // Give the automatic seal its own identity so it can coexist with
  // Consecration. Another finisher moves this seal instead of stacking it.
  HolyGround(Start,BellSeal,.10f*Sheet.Damage(),3.f);
  LegendCue(LegendId::Bell,Start);
 }else if(CanTriggerWeapon(*this,LegendId::Landslide)){
  const V Forward=Dir(P.Yaw);
  V Previous=Start;
  for(int N=0;N<3;++N){
   V At;
   if(!NextShock(*this,Previous,Start+Forward*(310+265*N),At))break;
   Ripples.Add({At,130.f,.55f*Sheet.Damage(),.065f+.105f*N,0});
   if(!N)LegendCue(LegendId::Landslide,At);
   Previous=At;
  }
 }
}

void FRoadGame::LegendaryParry(){
 if(!CanTriggerWeapon(*this,LegendId::Breakwater))return;
 const V Center=Units[0].Feet();
 for(int I=1;I<Units.Num();++I){
  Unit& TargetUnit=Units[I];
  if(TargetUnit.Dead()||(TargetUnit.Wild()&&!TargetUnit.Aggro))continue;
  const V Delta=TargetUnit.Feet()-Center;
  if(Delta.SizeSquared()>500.*500.||!Visible(Center+Up*90,TargetUnit.Feet()+Up*81))continue;
  TargetUnit.Exposed=FMath::Max(3.f,TargetUnit.Exposed);
  TargetUnit.Aggro=true;
  TargetUnit.Push+=Flat(Delta).GetSafeNormal()*(TargetUnit.Boss()?174.:1450.);
 }
 // No Hit call. This preserves the original attacker's perfect-parry stun.
 LegendCue(LegendId::Breakwater,Center);
 for(int N=0;N<36&&Sparks.Num()<200;++N){
  const V Ray=Dir(N*10.f);
  Sparks.Add({Center+Ray*43+Up*36,Ray*1160+Up*93,Ink("9ee9ee"),.39f,3.f,{}});
 }
}

void FRoadGame::LegendaryBlink(FVector Origin){
 if(!CanTriggerWeapon(*this,LegendId::Fuse))return;
 // Blink can be refunded. Bound the number of fields even in a free-cast
 // trial. Pick the shortest remaining life because storms use swap removal.
 int Count=0,Oldest=INDEX_NONE;
 for(int I=0;I<Storms.Num();++I)if(Storms[I].Fuse){
  ++Count;
  if(Oldest==INDEX_NONE||Storms[I].Life<Storms[Oldest].Life)Oldest=I;
 }
 if(Count>=Blink.Max)Storms.RemoveAtSwap(Oldest);
 Weather Frost{Origin,.10f*Sheet.Damage(),3.5f,0,2,3};
 Frost.Fuse=true;
 Storms.Add(MoveTemp(Frost));
 LegendCue(LegendId::Fuse,Origin);
}

void FRoadGame::LegendaryMissile(const Road::Bolt& B,int HitId){
 if(B.Enemy||B.Power<=0)return;
 const bool Contact=HitId>0&&Units.IsValidIndex(HitId);
 // Both the staff's basic shot and the numbered Fireball qualify. Exclude
 // Comet, incendiary arrows, decorative bolts and ordinary Blizzard fields.
 if(B.Kind==0&&B.Action<=0&&B.Radius>=95&&B.Radius<400&&CanTriggerWeapon(*this,LegendId::Fuse)){
  const V At=Contact?Units[HitId].Feet():B.End;
  int Nearest=INDEX_NONE;
  double Best=459.*459.;
  for(int I=0;I<Storms.Num();++I){
   const Weather& Field=Storms[I];
   if(!Field.Fuse||Field.Life<=0)continue;
   const double Range=V::DistSquared(At,Field.Center);
   if(Range<=Best&&Visible(At+Up*42,Field.Center+Up*42)){Nearest=I;Best=Range;}
  }
  if(Nearest==INDEX_NONE)return;
  const V Center=Storms[Nearest].Center;
  Storms.RemoveAtSwap(Nearest);
  TGuardValue<bool> Secondary(TickDamage,true);
  Area(Center,459.f,Sheet.Damage()*1.20f,0);
  LegendCue(LegendId::Fuse,Center);
  return;
 }
 // Use the strength recorded at release, even if another draw has begun.
 if(!Contact||B.Kind!=4||B.Action>=0||B.Charge<.95f||!CanTriggerWeapon(*this,LegendId::Stormstring))return;
 TGuardValue<bool> Secondary(TickDamage,true);
 V From=Units[HitId].Feet()+Up*92;
 int Previous=HitId;
 for(int Hop=0;Hop<2;++Hop){
  double Best=ArcRange*ArcRange;
  int NextFoe=INDEX_NONE;
  for(int I=1;I<Units.Num();++I){
   const Unit& Other=Units[I];
   if(I==HitId||I==Previous||Other.Dead()||(Other.Wild()&&!Other.Aggro))continue;
   const V To=Other.Feet()+Up*92;
   const double Range=V::DistSquared(From,To);
   if(Range<=Best&&Visible(From,To)){NextFoe=I;Best=Range;}
  }
  if(NextFoe==INDEX_NONE)break;
  const V To=Units[NextFoe].Feet()+Up*92;
  if(!Hop)LegendCue(LegendId::Stormstring,Units[HitId].Feet());
  Shots.Add({From,To,0,.17f,0,0,2,false});
  Hit(NextFoe,B.Power*(Hop?.35f:.50f),To-From,153);
  From=To;
  Previous=NextFoe;
 }
}

void FRoadGame::LegendaryCut(int I,float Power){
 if(!CanTriggerWeapon(*this,LegendId::Knife)||ShadowCuts.Num()>=64||Power<=0)return;
 const Unit& Foe=Units[I];
 const V Origin=Units[0].Feet(),Delta=Foe.Feet()-Origin;
 if(Foe.HP<=0||Foe.Dead()||Delta.SizeSquared()>KnifeReach*KnifeReach||(Delta|Dir(Foe.Yaw))<=0)return;
 ShadowCuts.Add({TWeakObjectPtr<AMillWalker>(Foe.Body),Origin,Power*.55f,.35f});
 Burst(Origin+Up*89,Ink("8c65ff"),10,125);
}

void FRoadGame::LegendaryWeaponTick(float D){
 if(ShadowCuts.IsEmpty())return;
 if(!CanTriggerWeapon(*this,LegendId::Knife)){ShadowCuts.Reset();return;}
 TGuardValue<bool> Secondary(TickDamage,true);
 for(int N=ShadowCuts.Num()-1;N>=0;--N){
  if((ShadowCuts[N].Delay-=D)>0)continue;
  const auto Cut=ShadowCuts[N];
  ShadowCuts.RemoveAtSwap(N);
  // Enemies can be streamed out, reordered or killed before the echo.
  // Resolve the original actor, never a new occupant of the same index.
  AMillWalker* Victim=Cut.Victim.Get();
  if(!Victim)continue;
  const int I=Units.IndexOfByPredicate([Victim](const Unit& Other){return Other.Body==Victim;});
  if(I<=0||Units[I].Dead())continue;
  const V End=Units[I].Feet(),Delta=End-Cut.Origin;
  if(Delta.SizeSquared()>KnifeReach*KnifeReach||!Visible(Cut.Origin+Up*89,End+Up*78))continue;
  Shots.Add({Cut.Origin+Up*113,End+Up*64,0,.14f,0,0,9,false});
  Hit(I,Cut.Power,Delta,125);
  LegendCue(LegendId::Knife,End);
 }
}

void FRoadGame::LegendaryKill(int I){
 if(!CanTriggerWeapon(*this,LegendId::Ferryman)||Servants.Num()>=3)return;
 const Unit& Fallen=Units[I];
 if(!Fallen.Dead()||Fallen.Wild())return;
 const V At=Fallen.Feet();
 // Minion attacks and damage over time carry TickDamage. They may earn
 // rewards but cannot recursively replace their own expiring servants.
 const int Before=Servants.Num();
 BranchSummon(At);
 if(Servants.Num()>Before){
  Servants.Last().Ward=12.f;
  LegendCue(LegendId::Ferryman,At);
 }
}

// -RoadProof -WeaponProof runs in a throwaway process. Exercise the real
// hit, missile, parry and death paths with no talent or armor procs.
bool FRoadGame::WeaponProof(){
 bool Passed=true;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){Passed=false;ROAD_LOG(Error,TEXT("ROAD weapon failed: %s"),Why);}
 };
 if(Units.Num()<5||CampActive()){
  Check(false,TEXT("need a solo hero and four targets"));return false;
 }
 Trial=true;Sandbox=Workshop();Sandbox.PreviewSkills=true;Sheet=Hero();Held.Reset();
 Sync();Restore();
 Unit& P=Units[0];
 const V Lane=Ground(V(100,0,0));
 const V Sky(4300,1100,9500);
 auto Place=[&](int I,V Feet){
  Unit& U=Units[I];
  U.Body->SetActorLocation(Feet+Up*U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),false,nullptr,ETeleportType::TeleportPhysics);
  U.Start(Idle,1);U.Yaw=0;U.Push=V::ZeroVector;
  if(I>0){
   U.Type=2;U.Role=0;U.SiteId=U.Hunt=U.ModelId=-1;
   U.HP=U.Max=10000;U.Exposed=U.Slow=0;U.Aggro=false;
  }
 };
 auto Equip=[&](int Style,LegendId Id){
  Gear& Weapon=Sheet.Kit[5];
  Weapon.Style=Style;Weapon.Relic=Id;Weapon.Quality=Id==LegendId::None?2:3;
  Sync();
  if(Id!=LegendId::None)Check(Sheet.Wears(Id),TEXT("wrong weapon identity"));
 };
 auto ComboHit=[&](int BeatIndex){
  P.Start(Strike,1);P.Variant=BeatIndex;P.Skill=-1;
  Beats=0;SweepHits.Reset();Impact();
 };
 for(int I=1;I<=4;++I)Place(I,Sky+Front*(200*I));
 Place(0,Lane);P.Yaw=Yaw=135;
 Place(1,Lane+Dir(Yaw)*142);
 Equip(0,LegendId::None);ComboHit(2);
 Check(Ripples.IsEmpty(),TEXT("ordinary greatsword triggered Landslide"));
 Equip(0,LegendId::Landslide);
 // Advance straight to each input gate. SwingProof separately exercises
 // buffered input and the per-frame poses. Keep the delayed shocks pending
 // here so a second trigger would be visible in the count.
 auto ChainInto=[&](int Slot){P.Clock=.65f*P.Duration;Attack(Slot);};
 for(int I=0;I<5;++I){
  ChainInto(-1);
  Check(P.Mode==Strike&&P.Skill<0&&P.Variant==I,TEXT("greatsword beat order"));
  auto& Dummy=Units[1];
  Dummy.Push=V::ZeroVector;
  const float Before=Dummy.HP;
  const float Expected=Sheet.Damage()*GuildForce()*((I==2||I==4)?1.5f:1.f);
  P.Clock=P.Impact;P.Hit=true;Impact();
  const float Loss=Before-Dummy.HP;
  auto FitsRoll=[&](float Power){return FMath::Abs(Loss-Power)<=Power*.07f+.51f;};
  Check(FitsRoll(Expected)||FitsRoll(Expected*1.65f),TEXT("greatsword damage per beat"));
  Check(FMath::Abs(Dummy.Push.Size()-(I==4?760.:I==2?646.:278.))<.1,TEXT("greatsword impact force"));
  Check(Ripples.Num()==(I<2?0:3),TEXT("Landslide only on third beat"));
 }
 ChainInto(-1);
 Check(P.Variant==0&&P.Clock==0&&P.SwingCarry<1.f,TEXT("greatsword wrapped to opener"));
 if(Ripples.Num()==3){
  Place(2,Ripples[1].Spot);
  ChainTick(.09f);
  Check(Ripples.Num()==2&&Units[2].HP==Units[2].Max,TEXT("Landslide early hit"));
  ChainTick(.10f);
  Check(Ripples.Num()==1&&Units[2].HP<Units[2].Max,TEXT("Landslide travel and damage"));
 }
 // An art breaks this chain. A weapon change at the end of a later
 // chain must not leave the next weapon trying to access a fifth beat.
 ChainInto(-1);ChainInto(-1);ChainInto(-1);
 Check(Combo==4,TEXT("overhead prepared"));
 ChainInto(6);
 Check(P.Skill==6&&Combo==0,TEXT("greatsword art clears pending overhead"));
 ChainInto(-1);
 Check(P.Skill<0&&P.Variant==0&&P.SwingCarry==1.f,TEXT("basic recovers cleanly from art"));
 ChainInto(-1);ChainInto(-1);ChainInto(-1);
 Check(Combo==4,TEXT("overhead before weapon change"));
 Equip(1,LegendId::Breakwater);
 ChainInto(-1);
 Check(P.Mode==Strike&&P.Variant==0&&P.SwingCarry==1.f,TEXT("sword starts fresh after greatsword"));
 Place(0,Sky);Place(1,Sky+Front*152);Place(2,Sky+Right*420);Place(3,Sky+Right*620);
 Guard=true;Parry=0;Hurt(1,Units[1].Feet(),1);
 Check(Units[2].Exposed==0,TEXT("ordinary block triggered Breakwater"));
 // The previous block still has a reaction window that rejects all hits.
 P.Stun=0;Parry=.17f;Hurt(1,Units[1].Feet(),1);
 Check(Units[1].Exposed==3&&Units[1].Mode==Reel&&Units[2].Exposed==3&&Units[2].Push.Y>0
  &&Units[3].Exposed==0,TEXT("Breakwater push, expose and range"));

 Equip(2,LegendId::Fuse);Place(0,Lane);P.Yaw=Yaw=135;
 Attack(7);
 Check(Storms.Num()==1&&Storms[0].Fuse&&V::Dist(Storms[0].Center,Lane)<4&&
  V::Dist(P.Feet(),Lane)>500,TEXT("Fuse left at Blink departure"));
 Place(1,Lane+Right*166);
 GameTick(.01f);
 Check(Units[1].Slow>0,TEXT("Fuse does not chill"));
 const float BeforeBlast=Units[1].HP;
 Storms.Add({Lane,1.f,3.f,1.f,2,3});
 Shots.Add({Lane+Up*400,Lane,0,.01f,1.f,350.f,0,false,0});
 GameTick(.02f);
 Check(Storms.Num()==1&&!Storms[0].Fuse&&BeforeBlast-Units[1].HP>4,TEXT("Fireball detonates only Fuse, preserves Blizzard"));

 Equip(3,LegendId::Knife);
 Place(0,Sky);Place(1,Sky+Front*150);
 Units[1].Yaw=180;Hit(1,40,Front,0);
 Check(ShadowCuts.IsEmpty(),TEXT("Knife frontal strike produced an echo"));
 Units[1].Yaw=0;Hit(1,40,Front,0);
 const float BeforeEcho=Units[1].HP;
 Place(0,Sky-Front*900);LegendaryWeaponTick(.32f);
 Check(ShadowCuts.Num()==1&&Units[1].HP==BeforeEcho,TEXT("Knife delay"));
 LegendaryWeaponTick(.04f);
 Check(Units[1].HP<BeforeEcho&&ShadowCuts.IsEmpty()&&!TickDamage,TEXT("Knife repeats once from behind after leaving"));
 Place(0,Sky);Hit(1,40,Front,0);
 Equip(4,LegendId::Stormstring);
 Check(ShadowCuts.IsEmpty(),TEXT("weapon switch retained a shadow"));
 for(int I=1;I<=4;++I)Place(I,Sky+Front*(200*I));
 auto Loose=[&](float Strength){
  Shots.Add({Sky+Up*85,Sky+Front*200+Up*85,0,.01f,40,68,4,false,-1,Strength});
  GameTick(.02f);
 };
 Loose(.5f);
 Check(Units[1].HP<Units[1].Max&&Units[2].HP==Units[2].Max,TEXT("Stormstring partial draw"));
 Loose(1.f);
 Check(Units[2].HP<Units[2].Max&&Units[3].HP<Units[3].Max&&Units[4].HP==Units[4].Max&&
  Shots.Num()==2,TEXT("Stormstring two distinct lightning hops"));

 Equip(5,LegendId::Bell);
 Place(0,Lane);Place(1,Lane+Front*139);P.HP=P.Max*.5f;
 ComboHit(1);Check(Storms.IsEmpty(),TEXT("Bell on second beat"));
 ComboHit(2);ComboHit(2);
 Check(Storms.Num()==1&&Storms[0].Seal==BellSeal,TEXT("Bell has one independent seal"));
 const float BeforeBurn=Units[1].HP;
 GameTick(.02f);
 Check(P.HP>P.Max*.5f&&Units[1].HP<BeforeBurn,TEXT("Bell heal and burn"));
 HolyGround(Lane,51,1,2);
 Check(Storms.Num()==2,TEXT("Bell coexists with Consecration"));

 Equip(6,LegendId::Ferryman);
 Place(0,Sky);
 for(int I=1;I<=4;++I)Place(I,Sky+Front*(200*I));
 {TGuardValue<bool> Secondary(TickDamage,true);Hit(1,50000,Front,0);}
 Check(Servants.IsEmpty(),TEXT("Ferryman proc from secondary kill"));
 Place(1,Sky+Front*200);
 for(int I=1;I<=3;++I)Hit(I,50000,Front,0);
 Check(Servants.Num()==3&&Servants[0].Ward==12,TEXT("Ferryman direct kills raise temporary skeletons"));
 if(Servants.Num()==3){
  const auto* Oldest=Servants[0].Body;
  Hit(4,50000,Front,0);
  Check(Servants.Num()==3&&Servants[0].Body==Oldest,TEXT("Ferryman cap preserves existing servants"));
  for(Unit& Ally:Servants)Ally.Ward=.01f;
  GameTick(.02f);
  Check(Servants.IsEmpty(),TEXT("Ferryman expiration"));
 }
 return Passed;
}
