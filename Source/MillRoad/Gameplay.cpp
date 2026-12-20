#include "Road.h"
#include "TravelTempo.h"
#include "Slayer.h"
#include "Story.h"
#include "CycloneMotion.h"
#include "ProceduralMeshComponent.h"
using namespace Road;
#include "CombatArts.inl"
#include "MonkCombat.inl"
#include "CombatTicks.inl"
void FRoadGame::AdvanceBlink(float Seconds){
 Blink.Tick(Seconds);
 if(Sheet.Style()!=2)return;
 for(int I=0;I<10;++I)if(IsBlink(2,Sheet.Action(I))){
  Cool[I]=Blink.Count>0?0.f:Blink.Remaining;
  break;
 }
}
void FRoadGame::Sync(){
 SwordCast=SwordEcho=-1;SwordFlash=0;PoleVault={};TravelAim={};GuidedBranch=false;
 BranchArt=-1;BranchReset();
 RoadClean(*this);
 Unit& P=Units[0];P.Max=Sheet.HP();P.HP=FMath::Min(P.HP,P.Max);
 P.Start(Idle,1);P.Skill=-1;P.Charge=0;P.Ward=P.Barrier=P.Stun=P.Back=0;GuardCD=Parry=0;
 if(Sheet.Mage()||Sheet.Style()==4)Locked=-1;
 P.Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Combo=0;Prime=-1;Next=-1;Guard=false;Buffer=0;
 for(auto& T:Cool)T=0;
 AdvanceBlink(0);
 Dress(P);
}
void FRoadGame::TrialBuild(int Tier,int Style){
 BeginSandbox();ClearPractice();
 FMemory::Memzero(Looks);
 Trial=true;Sandbox.PreviewSkills=true;Sheet=Hero();Sheet.Finds[0]=1;Sheet.Skiff=3;Sheet.Coins=1250;for(int& TreeMask:Sheet.Nodes)TreeMask=63;
 const int Levels[]={5,16,29,44,59,75,91};
 Sheet.Level=Levels[Tier];Sheet.Points=Sheet.Level;Sheet.StatPoints=3*Sheet.Level;
 Sandbox.Family=Gear::PreferredArmor(Style);
 for(int I=0;I<6;I++){
  auto& G=Sheet.Kit[I];G.Tier=Tier;G.Level=Sheet.Level;G.Style=Style;
  G.Family=I==5?0:Sandbox.Family;
  G.Quality=Tier>=3?2:1;G.Power=(I==5?7:2)*(Tier+1);
 }
 Sheet.Training[Style]=70*FMath::Square(Tier*3+1);
 if(Style==1||Style==5)Sheet.ShieldTraining=Sheet.Training[Style];
 Sheet.Items.Reset();for(int J=0;J<7;J++)if(J!=Style){Gear G=Sheet.Kit[5];G.Style=J;Sheet.Items.Add(G);}
 Sheet.Perks[Style][0]=FMath::Min(5,Sheet.Level/3);Sheet.Points-=Sheet.Perk(0);
 Sync();Restore();SetPage(Play);
 Notice(FString::Printf(TEXT("%s   /   Level %d"),Styles[Style],Sheet.Level),TEXT("Trial loadout     ")+KeyText(41)+TEXT("   Free flight     ")+KeyText(40)+TEXT("   Restore character"));
}
void FRoadGame::Restore(){
 Passage=0;
 OwnPing=FriendPing=FEnemyMark();PingReady=0;
 XPRows.Reset();SupplyRows.Reset();
 SwordCast=SwordEcho=-1;SwordFlash=0;PoleVault={};TravelAim={};GuidedBranch=false;
 BranchArt=-1;BranchReset();
 StopFall(Units[0]);
 CancelTrade();for(auto& Site0:Stations)Site0.Ready=0;
 Wet=AtSea=false;Waves.Reset();Warnings.Reset();
 if(Boat)Boat->SetVisibility(false);
 SurveyIn=0;Destination=NearSite=-1;
 for(auto& Place:Sites){Place.RaidReturn=0;Place.Refresh=0;}
 if(Sites.IsValidIndex(Sheet.Refuge))Units[0].Home=Sites[Sheet.Refuge].At;
 RoadClean(*this);
 Beat=1;Punch=Brand=AfterRoll=Counter=Flow=0;
 Combo=0;Next=-1;Buffer=0;GuardCD=Parry=Grace=Stop=Shake=0;
 for(auto& T:Cool)T=0;
 Blink={};BoltLock=0;
 Flying=false;Snap=true;Yaw=3;Pitch=-9;Locked=-1;Prime=-1;RollQueue=0;JumpQueue=0;Guard=false;
 for(auto& U:Units){
  if(U.Wild()){WildSleep(U);continue;}
  U.Body->SetActorEnableCollision(true);U.Body->SetActorHiddenInGame(false);
  U.Body->GetCharacterMovement()->StopMovementImmediately();
  if(U.Dummy>=0)U.Body->GetCharacterMovement()->DisableMovement();
  else U.Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  U.Body->SetActorLocation(U.Home+Up*(U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),false,nullptr,ETeleportType::TeleportPhysics);
  U.Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  U.Back=U.Move=U.Landing=U.AirBlend=U.TurnBank=U.AimBlend=0;
  U.Block=0;U.Floor=true;U.Variant=0;U.Body->CustomTimeDilation=1;
  if(U.Type==0)U.Yaw=Yaw;
  U.Skill=-1;U.Aim=U.Push=V::ZeroVector;U.LastSwing=-10;U.HuntRun={};U.Chase={};
  U.IceRoot=U.Stun=U.Slow=U.Flash=U.Exposed=U.SunBurn=U.Poison=U.Ward=U.Barrier=U.Charge=0;U.Venom=0;U.Spent=false;
  U.HP=U.Max;U.Aggro=false;U.CD=0;U.Start(Idle,1);U.Posed=false;U.React=0;
  if(U.Dummy>=0)ResetPost(U);
 }
 PracticeMeter={};
 for(auto& L:Loot)L.Orb->DestroyComponent();
 FocusDrop=-1;TakeHeld=0;SaltSpent=false;
 Loot.Reset();Sparks.Reset();Shots.Reset();Storms.Reset();Edge.Reset();Stamina=Sheet.Stamina();Mana=100;Sheet.Flasks=3;Sheet.ManaPots=2;
}
void FRoadGame::Gain(int XP){
 Sheet.XP+=XP;
 CreditXP(XPKind::Character,0,XP);
 while(Sheet.Level<99&&Sheet.XP>=Sheet.Need()){
  Sheet.XP-=Sheet.Need();Sheet.Level++;Sheet.Points++;Sheet.StatPoints+=3;
  Units[0].Max=Units[0].HP=Sheet.HP();Sound(TEXT("rank"));
  Notice(FString::Printf(TEXT("Level %i"),Sheet.Level),TEXT("+3 attributes    /    +1 talent point"),3);
  Burst(Units[0].Feet()+Up*90,Ink("ffd56f"),34,260);
 }
 Save(false);
}
// Chests and island prizes always bundle silver and gear. Combat
// pays silver independently, even on a materials-only roll.
void FRoadGame::Reward(int Level,V At,bool Rare){
 DropGear(Level,At,Rare);
 Sheet.Coins+=Level+FMath::RandRange(1,5);
}
void FRoadGame::DropGear(int Level,V At,bool Rare,int Hunt,bool Boss){
 const Gear G=Gear::Roll(Level,Rare,Hunt,Sheet.Style(),FieldRolls,Boss);
 Loot.Add({At,G,Part(Host,20*32)});DressDrop(Loot.Last());
}
void FRoadGame::Use(){
 V Pos=Units[0].Feet();
 const int Pick=PickupIndex();
 if(Pick>=0){
  Pickup(Pick);
  TakeHeld=Held.Contains(EKeys::E)?.42f:0.f;
  return;
 }
 const int Post=NearbyPost();
 if(Post>=0){Trainer=Post;SetPage(Training);return;}
 if(!CampActive()&&FrostUse())return;
 if(!CampActive()&&(Story::Use(*this)||DragonUse()))return;
 for(int I=0;I<Chests.Num();I++){
  auto& H=Chests[I];
  if(V::Dist(Pos,H.At)>310||(Sheet.Marks&(1<<I)))continue;
  for(auto& U:Units)if(U.Group>=12+I*3&&U.Group<15+I*3&&!U.Dead()){Notice(TEXT("Chest sealed"),TEXT("Defeat the remaining sentries"));return;}
  GuildCache();Sheet.Marks|=1<<I;Sound(TEXT("rank"));Reward(9,H.At-Front*70,true);Gain(110);return;
 }
 if(LastMasterUse()||TalkUse())return;
 if(VisitMaster())return;
 int Desk=NearbyShopDesk();
 if(Desk>=0){
  TradeSite=Rooms[Desk].SiteIndex;Shop=Rooms[Desk].Role;MerchPage=0;Invoice.Empty();SetPage(Market);return;
 }
 if(WorkTarget>=0){StartTrade();return;}
 if(Sites.IsValidIndex(NearSite)){
  Site& SiteHere=Sites[NearSite];
  if(SiteHere.Lid){
   for(auto& U:Units)if(U.SiteId==NearSite&&!U.Dead()){Notice(TEXT("Chest sealed"),TEXT("Defeat the remaining sentries"));return;}
   if(!Discover(NearSite))return;
   int Level=CopperFirst>=0&&NearSite>=CopperFirst?FMath::Clamp(Sheet.Level+1,Floors[SiteHere.Tier]+3,Floors[SiteHere.Tier+1]-1):Floors[SiteHere.Tier+1]-1;
   GuildGain(13,35+10*SiteHere.Tier);GuildCache();DropSupply(7,2,SiteHere.At);
   Reward(Level,SiteHere.At-Front*70,true);Reward(Level,SiteHere.At+Right*70,true);
   Burst(SiteHere.At+Up*60,Ink("ffcf63"),45,274);Sound(TEXT("rank"));Gain(175+40*Level);
   Notice(SiteHere.Name,TEXT("Cache recovered   /   Two rare or better drops"));return;
  }
  TradeSite=NearSite;MerchPage=0;Invoice.Empty();SetPage(Market);return;
 }
 if(V::Dist(Pos,V(4400,-400,370))<390){
  Sheet.Flasks=FMath::Max(3,Sheet.Flasks);Sheet.ManaPots=FMath::Max(2,Sheet.ManaPots);Units[0].HP=Sheet.HP();Mana=100;Notice(TEXT("Mill Road Exchange"),TEXT("Rested   /   Flasks replenished"));Save(false);
 }
}
void FRoadGame::Burst(V At,FLinearColor Tint,int Count,float Force){
 for(int I=0;I<Count&&Sparks.Num()<200;I++)Sparks.Add({At,(FMath::VRand()+Up*.45)*Force,Tint,FMath::FRandRange(.11f,.36f),FMath::FRandRange(1.4f,3.5f),{}});
}
void FRoadGame::Hit(int I,float Damage,V Direction,float Force){
 if(CampActive()){if(I==1)CampStrike(false);return;}
 auto& E=Units[I];if(E.Dead())return;
 const bool DummyHit=E.Dummy>=0;
 const bool FixedRoll=DummyHit&&Drill[E.Dummy].Fixed;
 bool Crit=!FixedRoll&&FMath::FRand()<.07+Sheet.Mod(1)+Sheet.Attributes[2]*.003;
 auto& P=Units[0];
 if(!TickDamage){
  RevealDagger();Damage*=GuildForce();
  if(Sheet.FrostBlade()&&SwordCast<0){
   E.Slow=FMath::Max(1.35f,E.Slow);
   Burst(E.Feet()+Up*92,Ink("94ecff"),10,200);
  }
 }
 if(!TickDamage&&Aura==0&&E.HP<.5f*E.Max)Damage*=1.25f;
 if(E.Exposed>0)Damage*=1.25f;
 if(!TickDamage&&P.Mode==Strike&&Sheet.Style()==0&&!Sheet.MonkStaff()&&P.Skill==6&&(E.Slow>0||E.HP<.4f*E.Max))Crit=true;
 if(!TickDamage&&P.Mode==Strike&&Sheet.Style()==5&&P.Skill==7&&E.Exposed>0)Crit=true;
 ModifyHit(I,Damage,Crit);
 if(!TickDamage&&BranchCrit)Crit=true;
 if(DummyHit)Damage*=1.f-.01f*Drill[E.Dummy].Guard;
 int Amount=FMath::Max(1,FMath::RoundToInt(Damage*(Crit?1.65:1.)*(FixedRoll?1.f:FMath::FRandRange(.93f,1.07f))));
 if(DummyHit){
  Amount=FMath::Min(Amount,FMath::RoundToInt(E.HP));
  PracticeMeter.Add(Amount,Crit,Amount>=E.HP);
 }
 if(Aura==6&&!TickDamage)P.HP=FMath::Min(P.Max,P.HP+FMath::Min(E.HP,float(Amount))*.05f);
 if(I==Locked&&!TickDamage&&E.HP>E.Max*.5f&&Amount>=E.HP&&SeekingBeast(E)){
  Amount=FMath::Max(1,FMath::FloorToInt(E.HP)-1);
  Notice(TEXT("Beast weakened"),TEXT("Approach within 8 m and use Tame Beast."),2.5f);
 }
 E.HP-=Amount;
 if(!TickDamage&&!E.Wild()){
  ArmorHit(I,Amount,Crit);
  if(Sheet.Style()==3&&E.HP>0)LegendaryCut(I,Damage);
 }
 E.Aggro=true;E.React=TickDamage?.27f:Force>500?1.f:.78f;E.Flash=.12f;
 // One volley is one provocation. Exclude damage ticks, summons and
 // nearby attacks, regardless of what weapon the player has equipped.
 if(E.Flintjaw()&&!TickDamage&&E.HP>0&&E.HuntRun.Phase==FlintPhase::Walk
    &&E.HuntRun.Reload<=0&&V::DistSquared2D(P.Feet(),E.Feet())>=625.*625.){
  auto& Chase=E.HuntRun;
  Chase.DoubleHit=Chase.Pressure>0;
  Chase.Reload=.26f;Chase.Pressure=3.6f;Chase.Leash=4;
 }
 // Credit one direct hit per volley. Never use the attacker's class
 // to decide who is kiting. Periodic, pet and environmental ticks don't count.
 if(!TickDamage&&!CampActive()&&E.Pursuer()&&E.HP>0&&E.Chase.Stage==0&&
    E.Chase.Cooldown<=0&&E.Chase.Window<2.94f&&V::DistSquared2D(P.Feet(),E.Feet())>=500.*500.){
  E.Chase.DoubleHit=E.Chase.Window>0;
  E.Chase.Window=3.2f;
  E.Chase.Leash=3.8f;
 }
 if(!TickDamage)for(auto& Ally:Units)
  if(Ally.Group==E.Group&&!Ally.Dead()&&V::DistSquared(Ally.Feet(),E.Feet())<1080.*1080)Ally.Aggro=true;
 if(!DummyHit)E.Push+=Flat(Direction).GetSafeNormal()*Force*(E.Boss()?.12:1.);
 V At=E.Feet()+Up*(E.Wild()?E.AimHeight():E.Wolf()?70:110*E.Size());
 auto Color=Ink(Crit?"ffd360":TickDamage?"aeffd3":"fff3da");
 Burst(At,Color,11,230);Sparks.Add({At+Up*64,Up*102,Color,.75f,Crit?27.f:20.f,FString::FromInt(Amount)});
 if(!TickDamage||E.HP<=0){
  const bool Heavy=Force>=550||E.HP<=0;
  Stop=FMath::Max(Stop,Heavy?.068f:Crit?.046f:Sheet.Style()==3?.019f:.034f);
  Shake=FMath::Max(Shake,Heavy?6.f:Crit?4.f:2.5f);
 }
 TestHits++;
 Units[0].HP=FMath::Min(Units[0].Max,Units[0].HP+float(Amount)*Sheet.Mod(4));
 Sound(E.Wolf()?TEXT("impact"):TEXT("bone"),TickDamage?.2f:.45f);
 // Dummies use the same damage and hit reactions, but never die or pay out.
 if(DummyHit){
  if(E.HP<=0){ResetPost(E);Burst(At,Ink("e5bb6f"),22,300);}
  return;
 }
 if(E.HP<=0){
  E.HuntRun={};E.Chase={};E.Start(Fall,.68);E.Body->SetActorEnableCollision(false);E.Body->GetCharacterMovement()->DisableMovement();
  if(E.Wild()){WildReward(I);return;}
  E.CD=75;Sheet.Kills++;Sound(TEXT("fall"));
  if(Sheet.Kills%3==0&&Sheet.Flasks<3)Sheet.Flasks++;
  if(E.DragonKind>=2)DragonWin(E.DragonKind);
  else if(E.Boss()&&E.Group<9000)Challenge(I);
  QuestKill(I);GuildLoot(E);
  if(E.SiteId>=0){
   bool Left=false;for(auto& Other:Units)if(Other.SiteId==E.SiteId&&!Other.Dead())Left=true;
   if(!Left){
    auto& Cleared=Sites[E.SiteId];
    const int Contract=TaskId();
    const bool ReturnPack=Contract>=0&&Sheet.Ledger[QProgress]<TaskGoal(Contract)&&
      Units.ContainsByPredicate([&](const Unit& Mob){return Mob.SiteId==E.SiteId&&Slayer::Matches(*this,Mob,Contract);});
    Cleared.Refresh=Time+(ReturnPack?(Contract%5<2?15:25):75);
    if(!Cleared.Lid&&Discover(E.SiteId)){
     Sheet.Coins+=5*E.Level;
     if(!E.Boss()&&Cleared.Kind!=8&&Cleared.Kind!=9)Notice(Cleared.Name,TEXT("Patrol defeated    /    Bounty paid"));
    }
   }
  }
  constexpr int Mobility[]={0,0,7,2,7,4,6};
  if(Sheet.Style()==2){Blink.Refund();AdvanceBlink(0);}
  else for(int Slot=0;Slot<10;Slot++)if(Sheet.SwordIndex(Slot)<0&&Sheet.Action(Slot)==Mobility[Sheet.Style()])Cool[Slot]=0;
  OnKill(I);
  if(!TickDamage)LegendaryKill(I);
  Gain(E.Boss()?540+E.Level*112:36+E.Level*11+E.Level*E.Level/5);
 }else if(!TickDamage&&!E.Boss()&&E.Mode!=Reel&&(E.Mode==Idle||Force>510)){
  // A heavy interruption can stop a committed move. Light shots still
  // apply their damage, knockback and hit pose without stun-locking the run.
  if(E.Chase.Stage==0||Force>510)E.Start(Reel,.245f);
 }
}
void FRoadGame::Hurt(float Damage,V From,int Index){
 auto& P=Units[0];
 if((Trial&&Sandbox.Immortal)||Flying||P.Dead()||(P.Mode==Roll&&P.Clock<.34)||P.Stun>0)return;
 if(MonkGuard(Index))return;
 RevealDagger(true);
 V To=Flat(From-P.Feet()).GetSafeNormal();
 CancelTrade();
 if(Guard&&(Dir(P.Yaw)|To)>.02){
  if(Parry>0){
   if(Index>0){auto& Attacker=Units[Index];Attacker.Exposed=2.25f;Attacker.Start(Reel,Attacker.Boss()?1.1f:1.55f);}
   OnParry();LegendaryParry();Parry=0;
   Sound(TEXT("parry"),.77);Burst(P.Feet()+Up*135+To*50,Ink("ffdb83"),27,385);Shake=6;Stop=.094;Stamina=Sheet.Stamina();
   Notice(TEXT("Perfect parry"),TEXT("Counterattack"),.9);return;
  }
  if(Stamina>=13){Stamina-=13;TrainWeapon(7,6+Sheet.Level/2);Sound(TEXT("shield"));Shake=3;Damage*=Sheet.Style()==1||Sheet.Style()==5?.05:.24;}
 }
 Damage*=GuildWard();
 if(Aura==1)Damage*=.85f;
 if(InSeal(56))Damage*=.8f;
 Damage=FMath::Max(1.f,float(Damage*80./(80+Sheet.Armor())));
 if(!CampActive())BranchGuard(Index,Damage);
 if(P.Ward>0&&P.Barrier>0){
  float Used=FMath::Min(P.Barrier,Damage);P.Barrier-=Used;Damage-=Used;
  Burst(P.Feet()+Up*100,RoadHue(5),12,220);Sound(TEXT("shield"));
  if(Damage<=0)return;
 }
 if(ArmorSave(Damage))return;
 P.HP-=Damage;P.React=.9;P.Stun=.38;Shake=5;P.Push=-To*185;
 Burst(P.Feet()+Up*110,Ink("ee4c34"),9,196);Sound(TEXT("hurt"),.38);
 if(P.HP<=0){Aura=-1;P.HP=0;P.Start(Fall,.61);Notice(TEXT("Fallen"),TEXT("Returning to Mill Road"),2.2);}
}
void FRoadGame::Area(V Center,float Radius,float Damage,int Kind){
 for(int I=1;I<Units.Num();I++){
  auto& U=Units[I];V Delta=U.Feet()-Center;
  if(!U.Dead()&&Delta.Size()<Radius+45*U.Size()&&Visible(Center+Up*45,U.Feet()+Up*79)){
   Hit(I,Damage,Delta,365);
   if(Kind==1||Kind==3)U.Slow=3;
  }
 }
 Burst(Center+Up*33,RoadHue(Kind),24,510);Sound(Kind==1?TEXT("ice"):TEXT("crack"));
}
void FRoadGame::GameTick(float D){
 SwordFlash=FMath::Max(0.f,SwordFlash-D);
 BoltLock=FMath::Max(0.f,BoltLock-D);
 QuakeAge=FMath::Min(10.f,QuakeAge+D);
 Unit& P=Units[0];auto* Body=P.Body;auto* M=Body->GetCharacterMovement();
 if(TravelAim.Slot>=0&&(P.Dead()||Flying||AtSea||P.Feet().Z< -884)){
  TravelAim={};Next=-1;Buffer=0;
 }
 V At=P.Feet();P.Clock+=D;P.Stun-=D;P.React=FMath::Max(0.f,P.React-D*4);
 if(PoleVault.Waiting||PoleVault.Returning)VaultTick(D);
 P.Ward-=D;if(P.Ward<=0)P.Barrier=0;
 ArmorTick(D);LegendaryWeaponTick(D);
 if(Trial){
  if(Sandbox.Immortal)P.HP=P.Max;
  if(Sandbox.Endless){Mana=100;Stamina=Sheet.Stamina();}
  if(Sandbox.Instant){for(auto& Seconds:Cool)Seconds=0;Blink={};BoltLock=0;GuardCD=0;Refill=0;}
 }
 if(P.Dead()){
  CancelTrade();
  if(P.Clock>2.4){
   if(CampActive())CampRestart();
   else{
    // Dying sends the hero home, but the loot pile stays at the fight.
    // Explicit character and sandbox resets still clear their own world.
    auto PendingDrops=MoveTemp(Loot);
    Restore();
    Loot=MoveTemp(PendingDrops);
   }
  }
  return;
 }
 for(float& A:Cool)A=FMath::Max(0.f,A-D);
 if(Blink.Count<Blink.Max)AdvanceBlink(D);
 for(int I=Sparks.Num()-1;I>=0;I--){
  auto& A=Sparks[I];A.P+=A.Velocity*D;A.Life-=D;if(A.Label.IsEmpty())A.Velocity.Z-=710*D;
  if(A.Life<0)Sparks.RemoveAtSwap(I);
 }
 if(!CampActive()){BranchTick(D);BringPet();}
 AuraTick(D);
 RoadMissiles(*this,D);
 TickDamage=true;RoadRetinue(*this,D);TickDamage=false;
 if(P.Dead())return;
 Hint.Empty();
 if(V::Dist(At,V(4400,-400,370))<390)Hint=TEXT("E    Rest at Mill Road Exchange");
 if(Sites.IsValidIndex(NearSite)){
  const auto& StopHere=Sites[NearSite];
  Hint=StopHere.Lid?FString(TEXT("E    Unlock cache")):FString(TEXT("E    "))+StopHere.Name+TEXT("    /    Trades");
 }
 int Desk=NearbyShopDesk();
 if(Desk>=0)Hint=FString(TEXT("E    Trade    /    "))+StoreNames[Rooms[Desk].Role];
 for(int I=0;I<Chests.Num();I++){
  auto& H=Chests[I];H.Open=FMath::FInterpTo(H.Open,Sheet.Marks&(1<<I)?1.f:0.f,D,5.f);
  FRotator R(118*H.Open,0,0);
  H.Lid->SetWorldLocationAndRotation(H.At+Up*42+Front*30-R.RotateVector(Front*30),R);
  if(H.Open<.01&&V::Dist(H.At,At)<310)Hint=TEXT("E    Open strongbox");
 }
 if(CampActive())Hint.Empty();else{
  FieldTick(D);GuildTick(D);QuestHint();TalkHint();LastMasterHint();DragonOffer();Story::Tick(*this,D);FrostHint();
  HoldPickup(D);
  if(NearbyPost()>=0)Hint=KeyText(10)+TEXT("    Training dummy    /    Settings");
  if(!Flying&&!AtSea&&PickupIndex()>=0)Hint.Empty(); // the selected card owns the prompt
 }
 auto Press=[&](FKey Key)->int{return Held.Contains(Key)?1:0;};
 int X=Press(EKeys::W)-Press(EKeys::S),Y=Press(EKeys::D)-Press(EKeys::A);
 V Wish=(Dir(Yaw)*X+Dir(Yaw+90)*Y).GetSafeNormal();
 bool Sprint=Press(EKeys::LeftShift)&&Stamina>1&&!Wish.IsZero();
 if(Flying){
  V Delta=(FRotator(Pitch,Yaw,0).Vector()*X+Dir(Yaw+90)*Y+Up*(Press(EKeys::SpaceBar)-Press(EKeys::LeftControl))).GetClampedToMaxSize(1);
  Body->SetActorLocation((Body->GetActorLocation()+Delta*D*Sandbox.Speed*(Press(EKeys::LeftShift)?16200:3250)).BoundToBox(V(-260000,-260000,-640),V(260000,260000,33000)));return;
 }
 if(CampActive()&&(At.Z< -810||At.Size2D()>5800)){CampRestart();return;}
 if(At.Z< -3300){Restore();return;}
 if(Passage){PassageTick(D);return;}
 if(AtSea||At.Z< -884){
  if(!AtSea)SwimStart=At;
  if(!Trial&&!Sheet.Skiff){
   const float Distance=V::Dist2D(SwimStart,At);
   if(Distance>7000){
    Body->SetActorLocation(SwimStart+Up*93,false,nullptr,ETeleportType::TeleportPhysics);
    P.Aim=V::ZeroVector;Snap=true;Notice(TEXT("Back in the shallows"),TEXT("Build a skiff at the exchange to cross open water"));
    return;
   }
   Hint=FString::Printf(TEXT("Swimming   /   %d m left   /   Skiff for deep water"),FMath::CeilToInt((7000-Distance)/100.f));
  }
  Sail(D,X,Y,Sprint);return;
 }
 if(FMath::Max(FMath::Abs(At.X),FMath::Abs(At.Y))>260000)Body->SetActorLocation(Body->GetActorLocation().BoundToBox(V(-259995,-259995,-2500),V(259995,259995,35000)));
 GuardCD-=D;Parry-=D;Buffer-=D;JumpQueue-=D;RollQueue-=D;Refill-=D;
 if(TravelAim.Queued&&(Buffer<=0||Next!=TravelAim.Slot))TravelAim={};
 int St=Sheet.Style();
 bool Floor=M->IsMovingOnGround();
 if(Floor){if(!P.Floor)Sound(TEXT("land"),.23);Grace=.105;}else Grace-=D;
 P.Floor=Floor;if(Floor)SaltSpent=false;
 if(P.Mode==Draw)P.Charge=Sat(P.Clock/DrawTime());
 const bool Spinning=P.Mode==Strike&&St==0&&P.Skill==1&&!Sheet.MonkStaff();
 if(Spinning){
  SpinTime+=D;
  if(SpinExit<0){
   // The opening spin is bought by the tap cost. Continue only while the
   // assigned physical key is still down. Pay per game second, never per hit.
   if(SpinTime>.32f&&Press(CycloneKey))Mana=FMath::Max(0.f,Mana-D*16);
   if(SpinTime>=SpinPeriod&&(!Press(CycloneKey)||Mana<=0||Press(EKeys::RightMouseButton))){
    SpinExit=SpinTime;
   }
  }
  if(SpinExit<0){
   P.Clock=FMath::Min(SpinTime,P.Impact+.06f);
   for(int I=0;I<10;I++)if(Sheet.Action(I)==1)Cool[I]=FMath::Max(Cool[I],.55f);
  }else{
   P.Clock=P.Duration-FCycloneMotion::BrakeTime+(SpinTime-SpinExit);
   if(P.Clock>=P.Duration){
    P.Yaw=FMath::UnwindDegrees(P.Yaw+FCycloneMotion(SpinTime,SpinExit,SpinPeriod).Yaw());
    P.PrevPoseYaw=P.Yaw;P.Posed=false;
    P.Start(Idle,1);P.Skill=-1;
   }
  }
 }else if(P.Mode!=Idle&&P.Mode!=Draw){
  const float MoveGate=Sheet.MonkStaff()&&(P.Mode==Strike||P.Mode==Lunge)?FMath::Max(.79f,StaffRelease(P)):.79f;
  bool Release=P.Alpha()>MoveGate&&(!Wish.IsZero()||Press(EKeys::RightMouseButton));
  if(P.Clock>=P.Duration||Release){P.Start(Idle,1);P.Skill=-1;}
 }
 Guard=Press(EKeys::RightMouseButton)&&!Sheet.Mage()&&St!=4&&P.Mode==Idle;
 if(!Spinning)Mana=FMath::Min(100.f,Mana+D*(Aura>=0?5:9));
 if(RollQueue>0&&Grace>0&&Stamina>=20&&(P.Mode==Idle||P.Mode==Draw||(P.Mode!=Roll&&!(Sheet.MonkStaff()&&P.Mode==Lunge&&P.Skill==0&&!ClassicMonk()&&P.Alpha()<.75f)&&(P.Alpha()>.36f||(Spinning&&SpinTime>.18f))))){
  if(Wish.IsZero())Wish=-Dir(P.Yaw);
  P.Yaw=Wish.Rotation().Yaw;P.Start(Roll,.56);ArmorRoll();Stamina-=20;Guard=false;Sound(TEXT("roll"),.4);
  RollQueue=Buffer=0;Prime=-1;P.Skill=-1;TravelAim={};
 }
 if(JumpQueue>0&&Grace>0&&P.Mode==Idle){M->SetMovementMode(MOVE_Falling);M->Velocity.Z=846;Grace=JumpQueue=0;Sound(TEXT("jump"),.35);}
 else if(JumpQueue>0&&P.Mode==Idle&&M->IsFalling()&&ArmorAirJump()){
  M->Velocity.Z=846;Grace=JumpQueue=0;Sound(TEXT("jump"),.35);
 }
 if(Buffer<=0||Next>=0)QueuedDraw=0;
 if(Buffer>0)Attack(Next);
 if(Press(EKeys::LeftMouseButton)&&(St==3||Sheet.MonkStaff())&&P.Clock>.15&&Prime<0&&Buffer<=0&&!TravelAim.Raw.IsValid())Attack(-1);
 At=P.Feet();
 const int Code=P.Skill<0?-1:St*10+P.Skill;
 bool Fighting=P.Mode==Strike||P.Mode==Lunge||P.Mode==Channel;
 const bool Vaulting=P.Mode==Lunge&&Sheet.MonkStaff()&&Code==0&&!ClassicMonk();
 const bool StaffStride=Fighting&&Sheet.MonkStaff()&&!ClassicMonk()&&StaffStrideRange(P)>0;
 // Resolve the swept step before damage, even if one frame spans both.
 if(Vaulting)AdvanceVault(*this,D);
 else if(StaffStride)AdvanceStaffStride(*this,D);
 if(Fighting){
  if(!P.Hit&&P.Clock>=P.Impact){P.Hit=true;Impact();}
  // Repeat the contact only at authored beats. Each pulse owns a fresh hit set.
  if(Code==1&&P.Hit&&(Sheet.MonkStaff()?(Beats==1&&P.Clock>=.56f):(SpinExit<0&&SpinTime>=P.Impact+SpinPeriod*.5f*Beats))){
   SweepHits.Reset();Impact();
  }
  if(Sheet.MonkStaff()&&P.Hit){
   if(Code==3&&Beats==1&&P.Alpha()>=.48f)MonkImpact();
   if(Code==3&&Beats==2&&P.Alpha()>=.72f)MonkImpact();
   if(Code==9&&Beats==1&&P.Alpha()>=.66f)MonkImpact();
  }
  bool Triple=Code==37||(Code==8&&!Sheet.MonkStaff());
  float Follow=Code==37?.43f:Code==8?.55f:.60f;
  if(BranchArt<10&&P.Hit&&Beats==1&&(Triple||Code==17||Code==35)&&P.Alpha()>=Follow){SweepHits.Reset();Impact();}
  if(BranchArt<10&&P.Hit&&Beats==2&&Triple&&P.Alpha()>=(Code==37?.66f:.78f)){SweepHits.Reset();Impact();}
 }
 bool Threat=Locked>0&&!SoftTarget();
 for(const auto& E:Units)if(E.Aggro&&!E.Dead()){Threat=true;break;}
 bool FreeRun=Sprint&&!Threat&&P.Mode==Idle&&!Guard&&Prime<0;
 P.Back=FMath::FInterpTo(P.Back,FreeRun?1.f:0.f,D,FreeRun?1.8f:9.f);
 float Speed=Press(EKeys::Z)?195:(Sprint?785+330*P.Back:505);
 if(Guard||P.Mode==Draw||Prime>=0)Speed=221;
 const bool Ignore=P.Mode==Roll||(Sheet.MonkStaff()&&P.Mode==Lunge&&P.Skill==0&&(ClassicMonk()?P.Clock<.47f:!PoleVault.Waiting&&!PoleVault.Returning&&P.Alpha()>=.34f&&P.Alpha()<.75f));
 auto* Capsule=Body->GetCapsuleComponent();
 auto Response=Ignore?ECR_Ignore:ECR_Block;
 if(Capsule->GetCollisionResponseToChannel(ECC_Pawn)!=Response)Capsule->SetCollisionResponseToChannel(ECC_Pawn,Response);
 if(P.Mode==Idle||P.Mode==Draw){
  const bool FaceAim=Guiding()||(Locked>0&&!SoftTarget())||Guard||P.Mode==Draw||Prime>=0||(Sheet.Mage()&&Press(EKeys::RightMouseButton));
  if(FaceAim||!Wish.IsZero())P.Yaw=FMath::FixedTurn(P.Yaw,FaceAim?Yaw:float(Wish.Rotation().Yaw),D*825);
 }else if(P.Mode==Roll){
  Wish=Dir(P.Yaw);Speed=760*(1-.8f*Ease((P.Alpha()-.60f)*2.5f));
 }else if(StaffStride||Vaulting){
  // The stride already moved the capsule. Keep gravity and external push.
  Wish=V::ZeroVector;Speed=0;M->Velocity.X=M->Velocity.Y=0;
 }else if(P.Mode==Lunge){
  const bool Rush=Code==0,Backstep=(Code==4&&!Sheet.MonkStaff())||Code==28||Code==42;
  float A=P.Alpha(),B=(P.Clock-D)/P.Duration;
  float Amount=RoadDash(A,Rush,Backstep)-RoadDash(B,Rush,Backstep);
  V Step=P.Aim*FMath::Max(0.f,Amount);
  // A moving enemy can enter the lane after cast or release. Trim just
  // this step, then latch translation off for the rest of the animation.
  if(!Sheet.MonkStaff()||Code!=0)if(auto* Touch=ClipDash(At,Step)){
   DashFoe=Touch;P.Aim=V::ZeroVector;
  }
  Wish=Step.GetSafeNormal();
  // The movement component runs with the same hit-stop dilation.
  Speed=float(Step.Size()/FMath::Max(.0001f,D));
  if(!Step.IsNearlyZero()&&Amount>.002f){
   auto Tint=RoadHue(St==5?5:St==6?6:St==3?8:Code==29?0:St==2?3:9);
   V Heel=At+Up*26;
   for(int J=-1;J<=1;J+=2)Sparks.Add({Heel+Dir(P.Yaw+90)*J*23,-Wish*233+Up*191,Tint,.221f,3.2f,{}});
  }
  if(P.Hit&&!Sheet.MonkStaff())DashFollow(Code);
 }else if(Sheet.MonkStaff()){
  Speed=Code==1?340:Code<0?185:0;
  if(Code<0&&P.Clock>=P.Impact-.08f&&P.Clock<P.Impact+.02f){Wish=Dir(P.Yaw);Speed=225;}
 }else{
  Speed=Code==1?465:Code==7?0:P.Mode==Channel?241:154;
  if(P.Mode==Strike&&Code!=1&&P.Clock<P.Impact+.045&&P.Clock>P.Impact-.13){
   Wish=Dir(P.Yaw);Speed=Code==18?930:Code==6?600:St==3?347:268;
  }
 }
 if(P.Mode!=Roll&&P.Mode!=Lunge)Stamina=FMath::Clamp(Stamina+D*(Sprint&&Threat&&P.Mode==Idle&&!Guard?-9:(Guard?8:23)),0.f,Sheet.Stamina());
 // The branch stride owns its displacement. Ordinary attack drift or held
 // movement must not push a manually aimed step past the marker.
 if((BranchStepTime>0||((GuidedBranch||BranchMove)&&P.Mode==Strike))&&P.Mode!=Roll){
  Speed=0;Wish=V::ZeroVector;M->Velocity.X=M->Velocity.Y=0;
 }
 Wade(P,Speed,D);
 M->MaxWalkSpeed=Speed;M->MaxAcceleration=Speed>850?25000:4300;
 if(P.Mode==Lunge||P.Mode==Roll||Speed>850){M->Velocity.X=Wish.X*Speed;M->Velocity.Y=Wish.Y*Speed;}
 Body->AddMovementInput(Wish,1,true);
 if(P.Push.SizeSquared()>6){Body->AddActorWorldOffset(P.Push*D,true);P.Push*=FMath::Exp(-D*13);}
 if(Floor&&!Wish.IsZero()&&P.Mode==Idle&&(Steps-=D)<=0){Sound(TEXT("dirt"),.075);Steps=Sprint?.225f:Speed<250?.46f:.32f;}
}
void FRoadGame::EnemyTick(int I,float D){
 auto& E=Units[I];auto& P=CampActive()?CampPrey():Units[0];auto* Body=E.Body;auto* M=Body->GetCharacterMovement();
 if(E.Chase.Window>0&&(E.Chase.Window-=D)<=0)E.Chase.DoubleHit=false;
 if(E.Chase.Cooldown>0)E.Chase.Cooldown-=D;
 if(E.Chase.Leash>0)E.Chase.Leash-=D;
 E.Clock+=D;E.CD-=D;E.Slow-=D;E.Exposed-=D;E.Flash-=D;E.React=FMath::Max(0.f,E.React-D*4);
 V Pos=E.Feet(),Diff=P.Feet()-Pos;float Gap=Diff.Size();V Seek=Flat(Diff).GetSafeNormal();
 if(E.Dead()){
  if(E.Clock>6)Body->SetActorHiddenInGame(true);
  // Replenish an assigned pack after the hunter has moved out of sight.
  // Ordinary respawns and regional lords keep their usual rules.
  const bool Needed=E.Clock>(E.Hunt<0?15:25)&&Gap>1400&&!E.Boss()&&Slayer::Matches(*this,E,TaskId())&&
     Sheet.Ledger[QProgress]<TaskGoal(TaskId())&&V::DistSquared2D(P.Feet(),E.Home)>1400.*1400.;
  if((E.CD<0&&Gap>2100&&!E.Boss())||Needed){
   Body->SetActorLocation(E.Home+Up*(Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3));
   E.Spent=false;E.Venom=0;E.SunBurn=E.Poison=E.Slow=E.Exposed=0;E.Push=V::ZeroVector;E.Posed=false;
   Body->SetActorHiddenInGame(false);Body->SetActorEnableCollision(true);M->SetMovementMode(MOVE_Walking);E.HP=E.Max;E.Vigil=0;E.Aggro=false;E.Start(Idle,1);
  }
  return;
 }
 if(E.SunBurn>0){
  const int Before=FMath::CeilToInt(E.SunBurn*2);
  E.SunBurn=FMath::Max(0.f,E.SunBurn-D);
  if(Before>FMath::CeilToInt(E.SunBurn*2)&&!P.Dead()){
   TGuardValue<bool> Burning(TickDamage,true);
   Burst(Pos+Up*72,Ink("ff8433"),7,169);
   Hit(I,E.SunPower,Seek,0);
   if(E.Dead())return;
  }
 }
 if(E.Poison>0){
  float Previous=E.Poison;
  E.Poison=FMath::Max(0.f,E.Poison-D);
  if(FMath::CeilToInt(Previous*2)!=FMath::CeilToInt(E.Poison*2)&&!P.Dead()){
   TickDamage=true;
   Hit(I,Sheet.Damage()*.08f*E.Venom,Seek,0);
   TickDamage=false;
   if(E.Dead())return;
  }
  if(E.Poison<=0)E.Venom=0;
 }
 if(E.IceRoot>0){
  E.IceRoot=FMath::Max(0.f,E.IceRoot-D);
  if(!E.Boss()&&E.Dummy<0&&E.Mode!=Strike){
   M->StopMovementImmediately();E.Push=V::ZeroVector;E.Move=0;return;
  }
 }
 if(E.Dummy>=0){
  E.Push=V::ZeroVector;
  if(E.Mode!=Idle)E.Start(Idle,1);
  if(PracticeMeter.Idle>=4.f)E.Aggro=false;
  return;
 }
 if(E.Push.SizeSquared()>6){Body->AddActorWorldOffset(E.Push*D,true);E.Push*=FMath::Exp(-D*11);}
 if(E.Mode==Reel){
  if(E.Chase.Stage){E.Chase={};E.Chase.Cooldown=3.4f;M->StopMovementImmediately();}
  if(E.Clock>E.Duration)E.Start(Idle,1);
  return;
 }
 if(E.DragonKind){DragonTick(I,D);return;}
 if((Trial&&(Sandbox.Freeze||(Sandbox.Passive&&E.Group>=9000)))||Flying||P.Dead()){E.HuntRun={};E.Chase={};E.Aggro=false;E.Body->GetCharacterMovement()->StopMovementImmediately();E.Start(Idle,1);return;}
 if(Gap>4300&&!E.Aggro&&(CopperFirst<0||E.SiteId<CopperFirst||Gap>6400))return;
 bool Caster=E.Role==2,Guarded=E.Role==1;
 if(!E.Aggro&&Gap<AlertReach(E,E.Boss()?1230.f:E.Wolf()?1020.f:886.f)&&Visible(Pos+Up*81,P.Feet()+Up*76)){
  RevealDagger(true);
  for(auto& Ally:Units)if(Ally.Group==E.Group&&!Ally.Dead())Ally.Aggro=true;
 }
 if(!CampActive()&&E.Flintjaw()&&FlintChase(I,D))return;
 if(!CampActive()&&E.Pursuer()&&Pursue(I,D))return;
 if(E.HuntRun.Leash<=0&&E.Chase.Leash<=0&&(Gap>2430||V::Dist(E.Home,Pos)>2130))E.Aggro=false;
 const bool Enraged=E.Boss()&&E.HP<E.Max*.45f;
 float Reach=E.Boss()?(E.Variant==1?519:442):(E.Wolf()?185:(Caster?948:211));
 float Speed=E.Boss()?(Enraged?432:347):(E.Wolf()?506:366);V Move=V::ZeroVector;
 if(E.Mode==Strike){
  // Telegraph with tracking first, then commit to a direction so a well-timed
  // sidestep really escapes. The hexer's launch point follows the same rule.
  if(E.Clock<E.Impact*.57){
   E.Yaw=FMath::FixedTurn(E.Yaw,float(Seek.Rotation().Yaw),D*193);
   E.Aim=P.Feet()+Up*90;
  }
  if(E.Clock>E.Impact-.17&&E.Clock<E.Impact+.024&&!Caster){
   Move=Dir(E.Yaw);Speed=E.Wolf()?(E.Variant==2?1060:711):E.Variant==0?525:278;
  }
  if(!E.Hit&&E.Clock>=E.Impact){
   E.Hit=true;float Damage=(12+E.Level*2)*(E.Boss()?1.57f:1.f)*(E.Variant==2?1.23f:1.f);HuntStrike(I,Damage);
   if(Caster){
    V Origin=Pos+Up*141;
    int Spread=E.Variant==2?1:0;
    for(int N=-Spread;N<=Spread;N++){
     V End=E.Aim+Dir(E.Yaw+90)*N*210;
     FHitResult Wall;
     if(W->LineTraceSingleByChannel(Wall,Origin,End,ECC_Visibility))End=Wall.ImpactPoint;
     Shots.Add({Origin,End,0,.49f,Damage,78,0,true});
    }
   }else if(Gap<Reach&&(Dir(E.Yaw)|Seek)>(E.Variant==1?-.19:E.Variant==2?.48:.25)&&Visible(Pos+Up*82,P.Feet()+Up*72)){
    if(CampActive()&& &P!=&Units[0])CampBite();else Hurt(Damage,Pos,I);
   }
   if(Gap<1300)Sound(E.Boss()?TEXT("club"):Caster?TEXT("ember"):E.Wolf()?TEXT("stab"):TEXT("cut"),.24);
   if(E.Boss()){
    V Center=Ground(Pos+Dir(E.Yaw)*225)+Up*25;
    Burst(Center,Ink("ebb07e"),27,393);if(Gap<800)Shake=5;
    if(E.SiteId>=0){
     const int T=Sites[E.SiteId].Tier;
     V FocusPoint=Ground(P.Feet());
     int Count=T==1?3:T==2?5:T==3?4:T==4?7:T==5?2:8;
     for(int K=0;K<Count;++K){
      V TargetPos=FocusPoint;
      if(T==1||T==5)TargetPos+=Dir(E.Yaw)*(K*252);
      else if(T==2)TargetPos+=Right*((K-2)*245);
      else if(K>0)TargetPos+=Dir(E.Yaw+(K-1)*360.f/(Count-1))*(T==4?430:313);
      Warnings.Add({Ground(TargetPos)+Up*5,.87f+.105f*K,T==5?290.f:185.f,Damage*(T==6?.61f:.43f),T});
     }
    }
    if(E.Variant==2&&E.Mode==Strike){
     for(int N=-2;N<=2;N++){
      V Tip=Ground(Center+Dir(E.Yaw+N*22)*675)+Up*59;
      if(Visible(Center,Tip))Shots.Add({Center,Tip,0,.51f,Damage*.58f,86,0,true});
     }
    }
   }
  }
  if(E.Mode==Strike&&E.Clock>=E.Duration){E.Start(Idle,1);E.CD=FMath::FRandRange(.45f,.94f)*(Enraged?.65f:1.f);}
 }else if(E.Aggro){
  E.Yaw=FMath::FixedTurn(E.Yaw,float(Seek.Rotation().Yaw),D*355);
  bool Ready=Gap<=Reach*.75&&Visible(Pos+Up*82,P.Feet()+Up*72);
  if(Ready&&E.CD<=0){
   E.Variant=(E.Variant+1)%3;
   float Delay=E.Boss()?(.69f+E.Variant*.12f):(E.Wolf()?.375f+(E.Variant==2?.14f:0.f):(Caster?.72f:.424f+E.Variant*.051f));
   if(Enraged)Delay*=.87f;
   E.Aim=P.Feet()+Up*90;
   E.Start(Strike,Delay+(E.Boss()?.71:.412),Delay);
  }else{
   // Wolves arc into the flank, sentries hold the line and hexers kite.
   V SideDir=V::CrossProduct(Up,Seek)*(I%2?1.:-1.);
   if(!Ready)Move=Seek;
   if(!Ready&&E.Wolf()&&E.Group>1&&Gap>320&&Gap<800)Move=(Seek+SideDir*.58).GetSafeNormal();
   if(Ready&&Caster&&Gap<395){Move=-Seek;Speed=210;}
   if(Ready&&!Caster&&!E.Boss()&&E.Group>1){Move=SideDir;Speed=Guarded?75:123;}
   if(!E.Boss()&&!Move.IsZero()){
    V Avoid=V::ZeroVector;
    for(int J=1;J<Units.Num();J++){
     if(I==J||Units[J].Dead())continue;
     V Away=Flat(Pos-Units[J].Feet());
     if(Away.SizeSquared()<192*192)Avoid+=Away.GetSafeNormal()*Sat(1-Away.Size()/192.);
    }
    Move=(Move+Avoid*1.42).GetSafeNormal();
   }
  }
 }else{
  V Home=CopperFirst>=0&&E.SiteId>=CopperFirst?CopperPatrol(E):E.Home+(!E.Boss()&&(E.Group<11||E.SiteId>=0)?Dir(E.Group*76+I*71)*S(Time*.51+I)*(E.SiteId<0?134:Sites[E.SiteId].Kind>=8?780:278):V::ZeroVector);
  if(V::Dist2D(Pos,Home)>65){Move=Flat(Home-Pos).GetSafeNormal();E.Yaw=FMath::FixedTurn(E.Yaw,float(Move.Rotation().Yaw),D*182);Speed=111;}
 }
 M->MaxWalkSpeed=Speed*(E.Slow>0?.43:1);
 Body->AddMovementInput(Move,1,true);
}
