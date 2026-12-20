// Included by Gameplay.cpp. Movement distances are in centimetres.
// The ability identity is always the weapon-local action, independent of its key.
namespace {
// Basic attacks only. Keep the existing third-strike crit and Landslide
// on the first diagonal. The return cut leads into the overhead blow.
struct GreatswordBeat {float Length,Contact,Power,Push;};
constexpr GreatswordBeat GreatswordChain[]={
 {.68f,.26f, 1.f, 278.f}, {.63f,.21f, 1.f, 278.f}, {.89f,.365f,1.5f,646.f},
 {.68f,.26f, 1.f, 278.f}, {.90f,.385f,1.5f,760.f}
};
static_assert(UE_ARRAY_COUNT(GreatswordChain)==GreatswordCount);
struct RoadTravel {
 float Forward=0, Side=0, Duration=0, Impact=.54f;
 bool Evade=false;
};
RoadTravel Journey(int Style,int Action){
 if(Action<0)return {};
 switch(Style*10+Action){
 case 0: return {1380,0,.52f,.54f,true};
 case 2: return {1100,0,.61f,.60f,true};
 case 4: return {-500,0,.47f,.18f,true};
 case 5: return {1400,0,.51f};
 case 10:return {1200,0,.63f,.60f,true};
 case 14:return {1100,0,.48f};
 case 15:return {90,300,.42f,.54f,true};
 case 17:return {900,0,.51f,.36f};
 case 27:return {2000,0,.34f,.60f,true};
 case 28:return {-500,0,.47f,.18f,true};
 case 29:return {1400,0,.50f};
 case 30:return {1300,0,.31f,.54f,true};
 case 32:return {ShadowReach,0,.35f,.54f,true};
 case 34:return {150,300,.33f,.54f,true};
 case 36:return {1000,0,.43f,.60f,true};
 case 37:return {185,0,.48f,.24f};
 case 42:return {-600,0,.45f,.18f,true};
 case 47:return {0,600,.50f,.46f,true};
 case 54:return {1500,0,.54f};
 case 59:return {900,0,.43f,.60f,true};
 case 66:return {1600,0,.45f,.54f,true};
 default:return {};
 }
}
#include "Steps.inl"
float RoadDash(float A,bool Rush,bool Back){
 if(!Rush)return Ease((A-(Back?.2f:.09f))/(Back?.55f:.47f));
 // Bull Rush plants, accelerates over the first part of its travel then
 // brakes under the cut. Integrate this curve rather than using peak speed.
 float T=FMath::Clamp(A*.80f-.14f,0.f,.29f);
 if(T<.04f)return T*T/.0192f;
 if(T>.23f)return 1.f-FMath::Square(.29f-T)/.0288f;
 return (T-.02f)/.24f;
}
FLinearColor RoadHue(int Kind){
 static const char* const Hues[]={"ff8137","96e6ff","bfb2ff","8ebeff","ffd796","ffdf79","68ffcd","98f4b6","baff76","ffe3bf","cf9942","ec3669","62dea6"};
 return Ink(Hues[FMath::Clamp(Kind,0,12)]);
}
// Damage, visual travel, and impact key off the same projectile.
// A switched weapon cannot recolour a shot already in flight.
void RoadImpactEcho(FRoadGame& G,const Road::Bolt& B,V At){
 const int Id=B.Radius>=400?126:B.Kind==0?(B.Action==3?103:B.Action==5?145:120):
  B.Kind==1?121:B.Kind==2?122:B.Kind==7?160+B.Action:B.Kind==8||B.Kind==9?130+B.Action:140+B.Action;
 G.ArtEchoes.Add({Id,At,B.P,G.Time,Id==126?1.14f:.45f,float((B.End-B.P).Rotation().Yaw)});
 if(Id==126){
  float Falloff=1.f-.75f*Sat(V::Dist(At,G.Units[0].Feet())/2300.f);
  G.Shake=FMath::Max(G.Shake,12.f*Falloff);
  G.Punch=FMath::Max(G.Punch,5.f*Falloff);
  G.Sound(TEXT("club"),.85f*Falloff);
  G.Sound(TEXT("crack"),.61f*Falloff);
  G.Burst(At+Up*40,Ink("ff8319"),54,707);
 }
}
void RoadClean(FRoadGame& Game){
 Game.DashFoe.Reset();Game.DashPower=0;Game.TrailFoes.Reset();
 Game.ShadowCuts.Reset();Game.CrowDelay=0;Game.HourCrits=0;
 for(Unit& Enemy:Game.Units)Enemy.Vigil=0;
 Game.Aura=-1;Game.HammerReady.Reset();
 Game.ArtEchoes.Reset();Game.SpellWake.Reset();
 for(Unit& U:Game.Servants)if(IsValid(U.Body))U.Body->Destroy();
 Game.Servants.Reset();
 Game.Chain=Game.Stacks=0;Game.EchoKey=-1;
 Game.Credited=Game.Repeating=Game.ShootingVolley=false;
 Game.Ripples.Reset();Game.EchoLeft=Game.Frenzy=Game.VolleyLeft=Game.LinkWait=Game.FaultLeft=Game.BellLeft=0;
 Game.Brand=Game.Counter=Game.AfterRoll=0;
 Game.Beats=0;Game.SweepHits.Reset();
 Game.Edge.Reset();Game.Shots.RemoveAll([](const Road::Bolt& B){return !B.Enemy;});Game.Storms.Reset();
 Game.Brand=Game.AfterRoll=Game.Counter=0;
 Game.TickDamage=false;
 Game.SpinTime=Game.QueuedDraw=0;Game.SpinExit=-1;
 Game.MonkCounter=0;
 Game.QuakeAge=10;Game.QuakeVeins.Reset();
}
void RaiseServant(FRoadGame& G,V Point,int Minimum=2){
 if(G.Servants.Num()>=(G.Sheet.Has(1)?4:Minimum)){if(IsValid(G.Servants[0].Body))G.Servants[0].Body->Destroy();G.Servants.RemoveAt(0);}
 FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* Body=G.W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Point+Up*97,FRotator::ZeroRotator,Params);
 if(!Body)return;
 Unit& U=G.Servants.AddDefaulted_GetRef();
 U.Type=2;U.Group=-1;U.Role=1;U.Body=Body;U.Home=Point;U.Ward=22;
 Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 G.Dress(U);G.Pose(U,0);
 G.Burst(Point+Up*70,RoadHue(6),32,340);
}
}
#include "TravelAim.inl"
// Leave enough time for the feet to come down after a full turn.
static float StaffRelease(const Unit& P){
 const int K=P.Skill;
 if(K==0||K==1||K==4||K==8||K==9||(K<0&&P.Variant==4))return .90f;
 return K<0?.59f:.79f;
}
void FRoadGame::Attack(int Slot){
 Unit& P=Units[0];int St=Sheet.Style();
 if(P.Dead()||Flying||Slot>=10||P.Mode==Reel)return;
 if(P.Mode==Strike&&St==0&&P.Skill==1&&(Sheet.MonkStaff()?P.Clock<.606f:SpinExit<0))return;
 if(P.Mode!=Idle&&P.Mode!=Draw){
  float Release=P.Mode==Roll?.78f:P.Mode==Lunge?.74f:P.Mode==Channel?.67f:.59f;
  if(Sheet.MonkStaff()&&(P.Mode==Strike||P.Mode==Lunge))Release=StaffRelease(P);
  if(P.Alpha()<Release||P.Clock<P.Impact+.046f)return;
 }
 if(Sheet.MonkStaff()){
  if(P.Mode==Strike&&((P.Skill==3&&Beats<3)||(P.Skill==9&&Beats<2)))return;
  MonkAttack(Slot);return;
 }
 const int Art=Slot<0?-1:Sheet.Action(Slot);
 if(Art>=0&&!SkillReady(St,Art))return;
 int K=ArtBase(St,Art);
 // A basic arrow must come from a completed draw. Slots still use
 // their own release animations, costs and cooldowns.
 const bool BowBasic=St==4&&Slot<0;
 if(BowBasic){
  if(Held.Contains(EKeys::LeftMouseButton)){
   // A press during the previous release can start a draw when idle.
   // Holding a nocked arrow never fires it or starts another draw.
   if(P.Mode==Idle){
    P.Charge=0;P.Start(Draw,1);Sound(TEXT("draw"));Buffer=0;Next=-1;
   }
   return;
  }
  if(P.Mode==Draw){
   const bool Full=P.Clock+UE_KINDA_SMALL_NUMBER>=DrawTime();
   if(!Full||BoltLock>0){
    // Only a full draw can bridge the last bit of shot recovery.
    P.Start(Idle,1);P.Charge=0;Next=-1;
    QueuedDraw=Full?1.f:0.f;Buffer=Full?.20f:0.f;
    return;
   }
  }else if(P.Mode!=Idle||QueuedDraw<1.f||Buffer<=0||Next>=0)return;
 }
 // Gate starts separately from playback. Keep aiming, dodging, charged
 // shots and special skills responsive throughout basic recovery.
 const bool BoltCast=St==2&&K<=2&&Art<10;
 const bool RangedBasic=BoltCast||BowBasic||(St==6&&Slot<0);
 if(RangedBasic&&BoltLock>0)return;
 const bool Free=Slot>=0&&EchoKey==Art&&EchoLeft>0;
 const bool BlinkCast=IsBlink(St,Art),Behind=IsShadowstep(St,Art);
 const auto Travel=Art>=10?RoadTravel{}:Journey(St,K);
 if(Slot>=0&&!Free&&(K<0||K>=10||Cool[Slot]>0||(BlinkCast&&Blink.Count==0)||Mana<Sheet.Cost(Art)))return;
 const bool QueuedTravel=TravelAim.Queued&&TravelAim.Slot==Slot&&TravelAim.Family==St&&TravelAim.Art==Art;
 const bool Guided=QueuedTravel||(!ClassicTravel()&&CanGuide(St,Art));
 // Wheel, click and direct casts have no held-key release event. Resolve
 // them here with the same rules as the preview before paying any cost.
 if(Guided&&!QueuedTravel){
  TravelAim={};TravelAim.Slot=Slot;TravelAim.Family=St;TravelAim.Art=Art;
  TravelAim.Ray=TravelRay(*this,St,Art,GuideReach(St,Art));
 }
 const FTravelPoint PointAt=Guided?GuidePoint():FTravelPoint{};
 if(Guided&&!PointAt.Clear){
  Notice(ArtName(St,Art),TEXT("Landing no longer available."),1.f);
  TravelAim={};Buffer=0;Next=Prime=-1;return;
 }
 // Validate and move once, before committing any resource or free repeat.
 if((BlinkCast||Behind)&&!RoadStep(*this,Behind,Travel.Forward,Guided?&PointAt:nullptr)){
  TravelAim={};
  Buffer=0;Next=Prime=-1;
  return;
 }
 if(Slot>=0&&!Free){
  const float Recovery=Sheet.Delay(Art)*FMath::Max(.35f,1-Sheet.Mod(2)-.05f*Sheet.Perk(1));
  if(BlinkCast){Blink.Spend(Recovery);AdvanceBlink(0);}
  else Cool[Slot]=Recovery;
  Mana-=Sheet.Cost(Art);
 }
 Repeating=Free;Credited=false;
 if(Free){EchoKey=-1;EchoLeft=0;}
 ShootingVolley=St==4&&VolleyLeft>0&&K<0;
 if(ShootingVolley)VolleyLeft=0;
 P.Charge=BowBasic?1.f:P.Mode==Draw?Sat(P.Clock/DrawTime()):0.f;
 QueuedDraw=0;
 // Sync resets the index on equipment changes. Never hand a fourth or
 // fifth beat to a three-beat weapon or to a numbered weapon art.
 const int ChainSize=St==0&&K<0?GreatswordCount:3;
 const bool ContinueChain=Time-P.LastSwing<1.13&&Combo>=0&&Combo<ChainSize;
 if(K<0){
  P.SwingCarry=(P.Mode==Strike&&P.Skill<0&&ContinueChain)?P.Alpha():1.f;
  P.SwingImpact=P.Impact/FMath::Max(.05f,P.Duration);
 }
 BranchArt=Art;P.Skill=K;Guard=false;
 Target=Guided?TravelAim.Ray:AimPoint(4000);
 GuidedBranch=Guided&&Art>=10;
 BranchMove=Art>=10&&CanGuide(St,Art);
 if(GuidedBranch)GuidedBranchEnd=PointAt.Floor;
 if(Guided){
  if(ClassicTravel()&&Locked>0)Locked=Behind?PointAt.Foe:-1;
  TravelAim={};
 }
 // The offset eye and weapon converge at the clicked depth. Only an actual
 // reticle intersection counts, preserving free aim and foreground cover.
 if((St==4&&K!=1&&K!=3)||(St==2&&K<=2)||(St==6&&(K<=0||K==9))){
  V Eye=Host->Eye->GetActorLocation();
  for(int I=1;I<Units.Num();I++){
   const auto& E=Units[I];if(E.Dead()||(St==4&&(K==2||K==7)&&E.Wild()&&!E.Aggro))continue;
   V Point,Spine;
   FMath::SegmentDistToSegmentSafe(Eye,Target,E.Feet()+Up*(E.Wild()?10:32),E.Feet()+Up*(E.Wild()?1.5*E.AimHeight():E.Wolf()?82.:148.*E.Size()),Point,Spine);
   if(V::Dist(Point,Spine)<(E.Wolf()?42.:34.*E.Size())&&((Point-P.Feet())|Dir(Yaw))>0)Target=Point;
  }
 }
 float Facing=Yaw;
 if(Guided&&!Behind)Facing=(PointAt.Floor-P.Feet()).Rotation().Yaw;
 if(Guided&&!Behind&&!BlinkCast&&V::DistSquared2D(PointAt.Floor,P.Feet())<1)
  Facing=(Target-P.Feet()).Rotation().Yaw;
 if(Guided&&BlinkCast)Facing=Yaw;
 if(Units.IsValidIndex(Locked)&&Locked>0&&!Units[Locked].Dead()&&!Sheet.Mage()&&St!=4)
  Facing=(Units[Locked].Feet()-P.Feet()).Rotation().Yaw;
 P.Yaw=Facing;
 Strafe=Held.Contains(EKeys::A)?-1:1;
 SweepHits.Reset();Beats=0;DashFoe.Reset();DashPower=0;
 P.Variant=ContinueChain?Combo:0;
 Combo=St==0&&K>=0?0:(P.Variant+1)%ChainSize;
 P.LastSwing=Time;
 float Rate=FMath::Clamp(1.f+Sheet.Mod(3)+Sheet.WeaponTempo()+(Frenzy>0?.35f:0.f),1.f,2.1f);
 if(St==0&&K==1){
  SpinTime=0;SpinExit=-1;
  SpinPeriod=.49f/FMath::Sqrt(Rate);
  P.Start(Strike,SpinPeriod+FCycloneMotion::BrakeTime,.16f);
  Sound(TEXT("rush"),.48);
 }else if(St==0&&K==7){
  // Allow the descent to read even at peak proficiency.
  P.Variant=2;
  const float Len=.94f/FMath::Sqrt(Rate);
  P.Start(Strike,Len,Len*.485f);
  Sound(TEXT("cut"),.68);
 }else if(Travel.Duration>0){
  const float BaseTime=Travel.Duration/FMath::Sqrt(Rate);
  const float Len=BlinkCast||Behind?BaseTime:BaseTime/MovePlayback;
  P.Variant=Travel.Impact==.60f?2:0;
  P.Start(Lunge,Len,Travel.Impact*Len);
  const float Dist=BlinkCast||Behind?0.f:Travel.Forward;
  P.Aim=Dir(P.Yaw)*Dist+Dir(P.Yaw+90)*Travel.Side*Strafe;
  if(!BlinkCast&&!Behind){
   if(Guided)P.Aim=Flat(PointAt.Floor-P.Feet());
   DashFoe=ClipDash(P.Feet(),P.Aim);
   if(Guided&&PointAt.Foe>0)DashFoe=Units[PointAt.Foe].Body;
  }
  if(Travel.Evade)P.Stun=FMath::Max(P.Stun,BaseTime*.68f);
  Sound(TEXT("rush"),.52);Shake=2;
 }else if(Sheet.Mage()||St==4||(St==5&&(K==1||K==2||K==3||K==6||K==8))){
  // Use the original release timing and animation. Haste shortens the
  // interval up to a separate cap for each weapon.
  float Len=St==4?.32f/Rate:.56f/FMath::Sqrt(Rate);
  if(Sheet.Mage()){
   const bool Large=St==2?(K>=3&&K<=6):(K==3||K==4||K==5||K==8);
   Len=(K<0?.54f:Large?.79f:.65f)/FMath::Sqrt(Rate);
  }
  if(BoltCast)Len=.94f*FMath::Max(.60f,(K<0?.79f:.89f)/FMath::Sqrt(Rate));
  if(RangedBasic){
   const float Period=BoltCast?1.02f:BowBasic?.58f:.82f;
   const float Minimum=BoltCast?.75f:BowBasic?.42f:.60f;
   BoltLock=BasicPeriod=FMath::Max(Minimum,Period/FMath::Sqrt(Rate));
  }
  P.Start(Channel,Len,Len*(St==4?.19f:.42f));Sound(St==4?TEXT("loose"):TEXT("ember"));
 }else{
  // Keep the first haste points valuable. Ease into the high end so a
  // fully hasted knife still has three 60 Hz steps before blade contact.
  // Only grounded cuts use this clock. Movement and input gates are separate.
  const float Haste=Rate-1.f;
  const float Tempo=1.f+Haste/(1.f+.27f*Haste);
  static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicTempo"));
  const float Weight=Classic||K>=0?1.f:St==3?1.08f:St==0?1.06f:1.f;
  const float CutTimeScale=Weight*(St==3?1.14f:1.07f)/Tempo;
  if(St==0&&K<0){
   const auto& BeatData=GreatswordChain[P.Variant];
   P.Start(Strike,BeatData.Length*CutTimeScale,BeatData.Contact*CutTimeScale);
  }else if(St==5&&K<0){
   const auto& BeatData=MaceCombo[P.Variant];
   P.Start(Strike,BeatData.Length*CutTimeScale,BeatData.Contact*CutTimeScale);
  }else if(K<0){
   constexpr float Lengths[]={.45f,.42f,.56f,.285f,.26f,.345f};
   constexpr float Delays[]={.16f,.14f,.225f,.089f,.085f,.130f};
   const int Idx=P.Variant+(St==3?3:0);
   P.Start(Strike,Lengths[Idx]*CutTimeScale,Delays[Idx]*CutTimeScale);
  }else{
   bool Heavy=(St==0&&(K==6||K==7))||(St==5&&K==5);
   P.Variant=Heavy?2:K%2;
   float Len=(Heavy?.73f:St==3?.39f:St==0?.62f:.50f)*CutTimeScale;
   if(BranchMove)Len/=MovePlayback;
   P.Start(Strike,Len,Len*(Heavy?.54f:.42f));
   if(St==1&&K==6)P.Stun=.60f;
  }
  if(St==5&&K<0)Sound(TEXT("cut"),.27f);
  else Sound(St==3?TEXT("stab"):TEXT("cut"));
 }
 Buffer=0;Next=-1;Prime=-1;
}
void FRoadGame::Impact(){
 if(Sheet.MonkStaff()){MonkImpact();return;}
 if(BranchArt>=10){if(!Beats){Beats=1;BranchImpact(BranchArt);}return;}
 auto& P=Units[0];V Pos=P.Feet();int St=Sheet.Style(),K=P.Skill;
 const int Code=K>=0?10*St+K:-1;
 static constexpr float Multipliers[7][10]={
  {1.8f,.79f,1.8f,1.8f,1.35f,1.45f,2.3f,1.65f,.65f,1.35f},
  {2,1.4f,1.1f,1.68f,1.5f,1.3f,1.2f,.9f,1.45f,1.15f},
  {1.32f,.72f,1.24f,.36f,.48f,.44f,2.46f,1.15f,1.25f,1.75f},
  {1.8f,.7f,1.95f,1.66f,1.3f,.89f,1.9f,.70f,1.5f,.74f},
  {1.7f,.34f,1.30f,.39f,.85f,1.8f,1.35f,2,1.45f,1.95f},
  {1.55f,.24f,0,.38f,1.55f,2,0,1.75f,1.10f,1.32f},
  {1.1f,1.7f,1.4f,.46f,0,2.5f,1.10f,1.3f,.29f,1.83f}};
 const auto* GreatBeat=St==0&&K<0?&GreatswordChain[P.Variant]:nullptr;
 float Damage=Sheet.Damage()*(K>=0?Multipliers[St][K]:St==4?.70f+1.12f*P.Charge:St==3?.63f:St==1?.79f:1.f);
 if(GreatBeat)Damage*=GreatBeat->Power;
 if(St==5&&K<0)Damage*=MaceCombo[P.Variant].Power;
 if(Beats==0){OnImpact();}
 Beats++;
 V Fwd=Dir(P.Yaw);
 if(Code>=0&&Code!=1&&Code!=7){
  const float Span=Code==68?4.f:Code==25?3.7f:Code==23||Code==51?3.5f:Code==24?3.1f:
   Code==63||Code==43?3.f:Code==53?2.6f:Code==41?2.1f:Code==64||Code==56||Code==19?1.25f:
   Code==26?.48f:Code==8||Code==17||Code==35||Code==37?.32f:.64f;
  ArtEchoes.Add({Code,Pos,Target,Time,Span,P.Yaw});
 }

 auto Heal=[&](float Amount){P.HP=FMath::Min(P.Max,P.HP+Amount);};
 auto Shield=[&](float Strength){P.Barrier=P.Max*Strength;P.Ward=5;Burst(Pos+Up*95,RoadHue(5),24,215);Sound(TEXT("shield"));};
 if(Code==56){Shield(.30f);HolyGround(Pos,56,0,5);return;}
 if(Code==19)Shield(.22f);
 if(Code==58||Code==52||Code==12||Code==59){
  Heal(P.Max*(Code==52?.35f:Code==58?.20f:.10f));Sound(TEXT("rank"));
  Burst(Pos+Up*102,RoadHue(5),24,250);if(Code==52)return;
 }
 if(Code==12){P.Stun=.85f;Stamina=Sheet.Stamina();}
 // Area skills use the exact marker. Only a ray action checks the first
 // intersected body and none of these actions magnetise to the closest foe.
 if(P.Mode==Channel||St==4){
  V Muzzle=Pos+Up*139+Fwd*42;V End=Ground(Target);
  if(Code>=0)ArtEchoes.Last().B=End;
  auto Field=[&](V Center,int Kind,float Life){
   Storms.Add({Center,Damage,Life,0,St,Kind});
   Burst(Center+Up*30,RoadHue(Kind),32,460);
  };
  switch(Code){
  case 23: Field(End,3,3.5f);Sound(TEXT("ice"));return;
  case 24: Field(End,2,3.1f);Sound(TEXT("thunder"));return;
  case 25: Field(End,0,3.7f);Sound(TEXT("ember"));return;
  case 26: Shots.Add({End+Up*1490-Fwd*490+(Up^Fwd)*655,End,0,.48f,Damage,430,0,false,K,P.Charge});return;
  case 41: Field(End,4,2.1f);Sound(TEXT("loose"));return;
  case 43: Field(End,3,3.f);Sound(TEXT("ice"));return;
  case 51: HolyGround(Pos,51,Damage,4);return;
  case 53: HolyGround(End,53,Damage,2.6f);return;
  case 58: Area(Pos,400,Damage,5);return;
  case 61: Area(End,372,Damage,7);return;
  case 63: Field(End,6,3.f);return;
  case 68: Field(End,6,4.f);return;
  case 64: case 65:{
   bool Corpse=false;
   for(int I=1;I<Units.Num();I++){
    auto& U=Units[I];if(!U.Dead()||U.Spent||U.Clock>6||V::Dist(End,U.Feet())>500)continue;
    U.Spent=Corpse=true;End=U.Feet();U.Body->SetActorHiddenInGame(true);break;
   }
   ArtEchoes.Last().B=End;
   if(Code==65)Area(End,450,Corpse?Damage:Damage*.36f,6);
   else{
    RaiseServant(*this,End);
    if(Corpse)RaiseServant(*this,Ground(End+Right*110));
   }
   return;
  }
  case 62:case 67:{
   int Count=0;
   for(int I=1;I<Units.Num();I++){
    auto& U=Units[I];if(U.Dead()||V::Dist(End,U.Feet())>500||!Visible(End+Up*75,U.Feet()+Up*80))continue;
    Hit(I,Damage,End-U.Feet(),Code==62?680:72);
    Shots.Add({U.Feet()+Up*91,Muzzle,0,.31f,0,0,7,false});Count++;
   }
   Heal(P.Max*(Code==62?.04f:.06f)*FMath::Min(3,Count));return;
  }
  default:break;
  }
  bool Arrow=St==4;
  // On a forward bow dash the arrow leaves after the archer has moved.
  // At contact the old camera ray can now pass above a wolf, or end
  // behind the muzzle. Only redirect this same shot into the touched
  // capsule in front of the bow. Never search for another target.
  V ShotPoint=Target;
  if((Code==42||Code==47)&&DashFoe.IsValid()){
   const Unit* Contact=Units.FindByPredicate([this](const Unit& U){return U.Body==DashFoe.Get();});
   if(Contact&&!Contact->Dead()&&(!Contact->Wild()||Contact->Aggro)&&!Contact->Body->IsHidden()){
    const V Chest=Contact->Feet()+Up*(Contact->Wild()?Contact->AimHeight():Contact->Wolf()?65.:95.*Contact->Size());
    const double Gap=P.Body->GetCapsuleComponent()->GetScaledCapsuleRadius()
     +Contact->Body->GetCapsuleComponent()->GetScaledCapsuleRadius()+87.;
    if(((Chest-Muzzle)|Fwd)>0&&V::DistSquared2D(Pos,Chest)<=Gap*Gap&&Visible(Muzzle,Chest))ShotPoint=Chest;
   }
  }
  int Count=Code==44||ShootingVolley?5:1;
  int Kind=Arrow?(Code==45?0:Code==46?10:Code==48?12:4):St==6?7:(K==1?1:K==2?2:0);
  float Radius=Code==45||(!Arrow&&St==2&&Kind==0)?350.f:68.f;
  bool Pierce=ShootingVolley||Code==40||Code==49||Code==69;
  int ArcTarget=-1;
  double ArcRange=0;
  for(int Shot=0;Shot<Count;Shot++){
   V Ray=(ShotPoint-Muzzle).GetSafeNormal().RotateAngleAxis((Shot-Count/2)*7.,Up);
   V To=Muzzle+Ray*(Pierce?4000.:V::Dist(ShotPoint,Muzzle));
   FHitResult Blocker;if(W->LineTraceSingleByChannel(Blocker,Muzzle,To,ECC_Visibility))To=Blocker.ImpactPoint;
   double Best=V::Dist(Muzzle,To);
   for(int I=1;I<Units.Num();I++){
    auto& E=Units[I];if(E.Dead()||(Arrow&&(K==2||K==7)&&E.Wild()&&!E.Aggro))continue;
    V Delta=E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?66:97*E.Size())-Muzzle;
    double L=Ray|Delta;V Offset=Delta-Ray*L;
    if(L<=0||L>Best||Flat(Offset).Size()>(E.ModelId==66?31:52)*E.Size()||FMath::Abs(Offset.Z)>(E.Wild()&&E.ModelId>=66?35.:E.Wolf()?62.:96.)*E.Size())continue;
    if(Pierce){
     Hit(I,Damage*(ShootingVolley&&Shot!=2?.55f:1.f),Ray,340);
     if(ShootingVolley&&!E.Wild()&&(ArcTarget<0||L<ArcRange)){ArcTarget=I;ArcRange=L;}
    }
    else{Best=L;To=Muzzle+Ray*L;}
   }
   float Travel=Kind==2?.06f:FMath::Clamp(float(Best/(Arrow?4850:3200)),.048f,1.32f);
   Shots.Add({Muzzle,To,0,Travel,Pierce?0.f:Damage,Radius,Kind,false,K,P.Charge});
   if(Sheet.Mage()&&P.Weapon){
    Shots.Last().Tip=P.Weapon->GetComponentTransform().TransformPosition(Up*88);
    Shots.Last().HasTip=true;
   }
  }
  // A piercing volley resolves immediately and never reaches RoadMissiles.
  if(ArcTarget>0)LegendaryMissile({Muzzle,Target,0,0,Damage,Radius,Kind,false,K,P.Charge},ArcTarget);
  return;
 }

 if(Code==31||Code==39){
  for(int I=-3;I<=3;I++){
   V From=Pos+Up*119,To=Pos+Up*84+Dir(P.Yaw+I*(Code==31?9:19))*(Code==31?955:680);
   FHitResult Blocker;if(W->LineTraceSingleByChannel(Blocker,From,To,ECC_Visibility))To=Blocker.ImpactPoint;
   Shots.Add({From,To,0,.25f,Damage,67,Code==31?9:8,false,K,0});
  }
  Sound(TEXT("loose"));return;
 }
 if(Code==3){
  // Staggered ruptures run outward until they meet a wall.
  for(int I=1;I<=4;I++){
   V Point=Ground(Pos+Fwd*(I*225))+Up*28;
   if(!Visible(Pos+Up*89,Point))break;
   Shots.Add({Point+Up*121,Point,0,I*.081f,Damage*.65f,169,0,false,K,0});
  }
 }
 if(Code==7){
  // Plant the tip where the two-hand IK is aiming, and drape the fault
  // lines over the actual slope once at contact. Stop them at walls.
  QuakeAge=0;QuakeYaw=P.Yaw;
  QuakePoint=Ground(Pos+Fwd*195)+Up*4;
  QuakeVeins.Reset(11*10);
  for(int I=0;I<11;I++){
   V Prev=QuakePoint;
   bool Blocked=false;
   for(int J=0;J<10;J++){
    const float Angle=QuakeYaw+I*(360.f/11)+7*S(1.9*J+I*7.1);
    const V Offset=Dir(Angle)*(J*(41+10*S(2.7*I)));
    if(!Blocked&&J>0){
     V Candidate=Ground(QuakePoint+Offset)+Up*5;
     if(FMath::Abs(Candidate.Z-Prev.Z)>56||!Visible(Prev+Up*15,Candidate+Up*15))Blocked=true;
     else Prev=Candidate;
    }
    QuakeVeins.Add(Prev);
   }
  }
  Burst(QuakePoint,Ink("ffc953"),58,681);
  Stop=FMath::Max(Stop,.066f);Shake=FMath::Max(Shake,10.f);
  Punch=FMath::Max(Punch,5.5f);
  Sound(TEXT("crack"),.72);
 }
 if(Code==7||Code==16||Code==55)Sound(TEXT("club"),.60);
 bool Omni=Code==1||Code==2||Code==7||Code==8||Code==9||Code==10||Code==12||Code==16||Code==19||Code==27||Code==34||Code==36||Code==38||Code==55||Code==57||Code==59;
 float Reach=(St==0?230.f:St==3?167.f:192.f)+(K>=0?78.f:0.f);
 if(Code==28)Reach=600;
 if(Omni)Reach=Code==57?500:Code==55?400:Code==10?370:Code==2?300:Code==7?456:Code==38?280:345;
 const bool Dash=P.Mode==Lunge&&Code!=27&&Code!=32;
 if(Dash)DashPower=Damage;
 int Hits=0;
 for(int I=1;I<Units.Num();I++){
  Unit& E=Units[I];if(E.Dead()||SweepHits.Contains(I))continue;
  V Delta=E.Feet()-Pos;
  float Dot=Flat(Delta).GetSafeNormal()|Fwd;
  if(Dash&&((E.Wild()&&!E.Aggro)||E.Body->IsHidden()))continue;
  if(Flat(Delta).Size()>Reach+38*E.Size()||FMath::Abs(Delta.Z)>166*E.Size()||(!Omni&&Dot<(Code==28?.58:.04))||!Visible(Pos+Up*90,E.Feet()+Up*89))continue;
  if(Dash){DashStrike(I,Code,Delta);++Hits;continue;}
  float Power=Damage;
  if(Code==18&&E.Exposed>0)Power*=2;
  if(Code==38&&E.Venom>0){Power+=Sheet.Damage()*E.Venom*.45f;Heal(6);E.Venom=0;E.Poison=0;}
  if(Code==33){E.Poison=5;E.Venom=FMath::Min(5,E.Venom+2);}
  if(Code==16)Heal(5);
  if(Code==9)Heal(.046f*P.Max);
  if(Code==11||Code==50)E.Exposed=2.3f;
  if(Code==7)E.Slow=4.f;
  float Force=GreatBeat?GreatBeat->Push:((P.Variant==2||K>=0)?646.f:278.f);
  if(Code==1||Code==8||Code==35)Force=Beats<2?65:125;
  if(Code==16||Code==7)Force=980;
  Hit(I,Power,Code==8?-Delta:Delta,Force);Hits++;
  if(P.Mode==Lunge||P.Mode==Strike)SweepHits.Add(I);
 }
 if(Hits>0&&K<0&&P.Variant==2)LegendaryFinisher();
 if(Hits>0&&GreatBeat&&P.Variant==GreatswordCount-1){
  // One weighted impact per connected blow, even when cleaving a pack.
  Sound(TEXT("club"),.48f);
  Punch=FMath::Max(Punch,4.6f);
  Shake=FMath::Max(Shake,7.f);
 }
 if(Hits>0&&St==5&&K<0){
  const bool Finisher=P.Variant==2;
  Sound(TEXT("club"),Finisher?.69f:.48f);
  Punch=FMath::Max(Punch,Finisher?2.65f:1.15f);
 }
 if(Code==1){
  if(Beats%2==1)Sound(TEXT("cut"),.38);
  return;
 }
 if(K>=0&&Code!=7){
  int Kind=Code==28?1:St==5?5:St==6?6:St==3?8:St==1?3:0;
  Burst(Pos+Up*70+Fwd*91,RoadHue(Kind),24,490);
  Shake=FMath::Max(Shake,Hits>0?5.f:2.f);
  if(Omni)for(int I=0;I<28;I++)Sparks.Add({Pos+Up*35,Dir(I*360./28)*Reach*3+Up*126,RoadHue(Kind),.32f,3.f,{}});
 }
}

void FRoadGame::BranchSummon(FVector Pos){RaiseServant(*this,Pos,3);}
