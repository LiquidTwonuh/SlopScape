#include "Road.h"
using namespace Road;

void FRoadGame::ArmorHit(int I,int Amount,bool Crit){
 if(TickDamage||CampActive()||Amount<=0)return;
 auto& E=Units[I];
 if(E.Wild())return;

 // A mark belongs to its victim. Poison, summons and hits on another foe
 // neither spend it nor refresh it. Hit has already subtracted Amount.
 if(E.HP<=0||!Sheet.Wears(LegendId::Vigil))E.Vigil=0;
 else if(E.HP+Amount>=E.Max){
  E.Vigil=Time+5.f;
  const V Crown=E.Feet()+Up*(E.Wolf()?120.:208.*E.Size());
  Burst(Crown,Ink("97ecff"),8,108);
  if(Video.DamageText&&Sparks.Num()<200)
   Sparks.Add({Crown,Up*30,Ink("97ecff"),.72f,16,FString(TEXT("Marked"))});
 }else if(E.Vigil>Time){
  E.Vigil=0;
  E.Slow=FMath::Max(E.Slow,2.5f);
  LegendCue(LegendId::Vigil,E.Feet()+Up*45);
 }

 if(!Crit||!Sheet.Wears(LegendId::Hours)||++HourCrits<3)return;
 HourCrits=0;
 // A partially spent Blink displays zero on the bar but still has a
 // running recharge. Always advance the real charge clock if it wins.
 int Best=-1;
 float Longest=0;
 for(int Slot=0;Slot<10;++Slot){
  const int Art=Sheet.Action(Slot);
  if(Art<0)continue;
  const float Left=IsBlink(Sheet.Style(),Art)?Blink.Remaining:Cool[Slot];
  if(Left>Longest){Best=Slot;Longest=Left;}
 }
 if(Best<0)return;
 if(IsBlink(Sheet.Style(),Sheet.Action(Best)))AdvanceBlink(1.5f);
 else Cool[Best]=FMath::Max(0.f,Longest-1.5f);
 LegendCue(LegendId::Hours,Units[0].Feet()+Up*100);
}

bool FRoadGame::ArmorSave(float Damage){
 auto& P=Units[0];
 if(Damage<P.HP||P.HP<=0||Sheet.HearthCD>0||CampActive()||!Sheet.Wears(LegendId::Hearth))return false;
 // Hurt applies mitigation and existing shields first. Only the hit that
 // would actually kill the hero can light the hearth.
 P.HP=1;
 P.Barrier=.35f*P.Max;
 P.Ward=4;
 P.Stun=.38f;
 Sheet.HearthCD=90;
 LegendCue(LegendId::Hearth,P.Feet()+Up*90);
 Save(false);
 return true;
}

void FRoadGame::ArmorRoll(){
 if(CampActive()||!Sheet.Wears(LegendId::Crowflight))return;
 CrowAt=Units[0].Feet();
 CrowDelay=.35f;
 // Small inward-moving points telegraph the delay and the origin.
 for(int Step=0;Step<16&&Sparks.Num()<200;++Step){
  const V Out=Dir(Step*22.5f);
  Sparks.Add({CrowAt+Up*32+Out*375,Up*150-Out*980,Ink("b9b0ff"),CrowDelay,3,{}});
 }
}

void FRoadGame::ArmorTick(float D){
 if(!CampActive())Sheet.HearthCD=Trial&&Sandbox.Instant?0.f:FMath::Max(0.f,Sheet.HearthCD-D);
 if(CampActive()||Flying||AtSea||Units[0].Dead()){
  CrowDelay=0;
  HourCrits=0;
  return;
 }
 if(!Sheet.Wears(LegendId::Hours))HourCrits=0;
 if(CrowDelay<=0)return;
 if(!Sheet.Wears(LegendId::Crowflight)){CrowDelay=0;return;}
 CrowDelay=FMath::Max(0.f,CrowDelay-D);
 if(CrowDelay>0)return;
 int Pulled=0;
 for(int I=1;I<Units.Num();++I){
  auto& E=Units[I];
  if(E.Dead()||E.Wild()||E.Boss()||E.Body->IsHidden())continue;
  const V Feet=E.Feet();
  if(V::DistSquared(Feet,CrowAt)>450.*450.||!Visible(CrowAt+Up*70,Feet+Up*70))continue;
  // Reuse the collision-swept impulse in EnemyTick. Taper close to the
  // center so a foe already at the origin isn't flung out the other side.
  const V Toward=Flat(CrowAt-Feet);
  E.Push+=Toward.GetClampedToMaxSize(280.)*7.5;
  E.Aggro=true;
  ++Pulled;
 }
 if(Pulled)LegendCue(LegendId::Crowflight,CrowAt+Up*38);
}

bool FRoadGame::ArmorAirJump(){
 auto& P=Units[0];
 if(SaltSpent||Flying||AtSea||CampActive()||P.Mode!=Idle||
    !P.Body->GetCharacterMovement()->IsFalling()||!Sheet.Wears(LegendId::Saltwind))return false;
 SaltSpent=true;
 LegendCue(LegendId::Saltwind,P.Feet());
 return true;
}

// Runs last in the isolated -LegendProof process. Use the real combat and
// movement hooks, but stage the two actors clear of scenery and other mobs.
bool FRoadGame::ArmorProof(){
 bool Passed=true;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){Passed=false;ROAD_LOG(Error,TEXT("ROAD armor failed: %s"),Why);}
 };
 if(Units.Num()<2||CampActive()){
  Check(false,TEXT("need a solo hero and a target"));return false;
 }
 Trial=true;Sandbox=Workshop();Sheet=Hero();Held.Reset();
 Sync();Restore();
 auto& P=Units[0];auto& E=Units[1];
 auto* M=P.Body->GetCharacterMovement();
 const V Stage(4300,1100,9500);
 P.Body->SetActorLocation(Stage);
 E.ModelId=-1;E.Hunt=-1;E.Type=2;E.Role=0;
 E.Body->SetActorHiddenInGame(false);E.Body->SetActorLocation(Stage+Front*250);
 E.Start(Idle,1);E.Max=E.HP=10000;
 auto Wear=[&](int Slot,LegendId Id,int Family){
  auto& G=Sheet.Kit[Slot];G.Quality=3;G.Relic=Id;G.Family=Family;
  Check(Sheet.Wears(Id),TEXT("legend not recognized on armor family"));
 };
 Hit(1,5,Front,0);
 Check(E.Vigil==0&&E.Slow<=0,TEXT("ordinary helm triggered Vigil"));
 Wear(0,LegendId::Vigil,1);
 E.HP=E.Max;Hit(1,5,Front,0);
 Check(E.Vigil>Time&&E.Slow<=0,TEXT("Vigil opener"));
 TickDamage=true;Hit(1,5,Front,0);TickDamage=false;
 Check(E.Vigil>Time&&E.Slow<=0,TEXT("periodic hit consumed Vigil"));
 Hit(1,5,Front,0);
 Check(E.Vigil==0&&E.Slow==2.5f,TEXT("Vigil follow-up"));
 E.HP=E.Max;E.Slow=0;Hit(1,5,Front,0);
 Time+=5.1f;Hit(1,5,Front,0);
 Check(E.Slow==0,TEXT("expired mark triggered"));

 Wear(3,LegendId::Hours,2);
 HourCrits=0;Cool[0]=4;Cool[1]=6;
 BranchCrit=true;
 Hit(1,5,Front,0);Hit(1,5,Front,0);
 TickDamage=true;ArmorHit(1,5,true);TickDamage=false;
 Check(HourCrits==2&&Cool[1]==6,TEXT("Hours needs three direct crits"));
 Hit(1,5,Front,0);BranchCrit=false;
 Check(HourCrits==0&&Cool[0]==4&&Cool[1]==4.5f,TEXT("Hours only shortens longest skill"));
 Sheet.Kit[5].Style=2;Blink.Spend(6);AdvanceBlink(0);
 HourCrits=2;ArmorHit(1,5,true);
 Check(Blink.Remaining==4.5f&&Blink.Count==2&&Cool[7]==0,TEXT("Hours on partial Blink recharge"));

 Wear(2,LegendId::Hearth,0);
 P.HP=10;P.Stun=0;P.Ward=4;P.Barrier=100;
 Hurt(15,E.Feet(),1);
 Check(P.HP==10&&Sheet.HearthCD==0,TEXT("absorbed hit spent Hearth"));
 Hurt(5000,E.Feet(),1);
 Check(P.HP==1&&!P.Dead()&&P.Ward==4&&P.Barrier==P.Max*.35f&&Sheet.HearthCD==90,
       TEXT("Hearth lethal save and barrier"));
 Sync();
 Check(!ArmorSave(20),TEXT("loadout refresh rearmed Hearth"));
 ArmorTick(90);
 Check(ArmorSave(1),TEXT("Hearth recharges for exact-lethal hits"));

 Wear(1,LegendId::Crowflight,2);
 P.Start(Idle,1);E.Push=V::ZeroVector;
 M->SetMovementMode(MOVE_Walking);RollQueue=.2f;GameTick(.016f);
 Check(P.Mode==Roll&&CrowDelay>0,TEXT("Crowflight roll hook"));
 P.Body->SetActorLocation(Stage+Front*600);
 ArmorTick(.3f);
 Check(E.Push.IsNearlyZero(),TEXT("Crowflight fired before delay"));
 ArmorTick(.06f);
 Check(E.Push.X<0&&CrowDelay==0,TEXT("Crowflight pulls toward old position"));
 E.Type=3;E.Push=V::ZeroVector;ArmorRoll();ArmorTick(.4f);
 Check(E.Push.IsNearlyZero(),TEXT("Crowflight moved a boss"));

 Wear(4,LegendId::Saltwind,1);
 P.Start(Idle,1);M->StopMovementImmediately();JumpQueue=.15f;GameTick(.016f);
 Check(M->IsFalling()&&!SaltSpent&&M->Velocity.Z>0,TEXT("ground jump spent Saltwind"));
 M->Velocity.Z=-10;JumpQueue=.15f;GameTick(.016f);
 Check(SaltSpent&&M->Velocity.Z>0,TEXT("Saltwind second jump"));
 M->Velocity.Z=-10;JumpQueue=.15f;GameTick(.016f);
 Check(M->Velocity.Z<0,TEXT("Saltwind allowed a third jump"));
 JumpQueue=0;M->SetMovementMode(MOVE_Walking);GameTick(.016f);
 Check(!SaltSpent,TEXT("landing did not restore Saltwind"));
 return Passed;
}
