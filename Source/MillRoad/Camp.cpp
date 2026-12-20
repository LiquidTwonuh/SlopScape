#include "Road.h"
#include "CampWire.h"
#include "Components/SkeletalMeshComponent.h"
#include "UnrealClient.h"
using namespace Road;

namespace {
constexpr int32 CampPort=27261;
constexpr float CampLife=390;
constexpr float PingLife=5;
struct FTravelPose {
 V Feet=V::ZeroVector, Velocity=V::ZeroVector;
 float Facing=0,HP=0,Clock=0,Duration=0,Impact=0,React=0;
 int32 Action=Idle,Variant=0,Guarding=0,Grounded=0;
 void Take(const Unit& U,bool Guard){
  Feet=U.Feet();Velocity=U.Body->GetVelocity();Facing=FMath::UnwindDegrees(U.Yaw);
  HP=U.HP;Clock=U.Clock;Duration=U.Duration;Impact=U.Impact;
  React=U.React;Action=U.Mode;Variant=U.Variant;Guarding=Guard;Grounded=U.Floor;
 }
 void Stream(FArchive& Ar){
  Ar<<Feet<<Velocity<<Facing<<HP<<Clock<<Duration<<Impact<<React<<Action<<Variant<<Guarding<<Grounded;
 }
 bool Valid(bool Wolf)const{
  if(Feet.ContainsNaN()||Velocity.ContainsNaN()||Feet.Size()>14000||Velocity.Size()>8000)return false;
  if(!(FMath::Abs(Facing)<=181&&HP>=0&&HP<=500&&Clock>=0&&Clock<1.e7&&Duration>.01&&Duration<10&&Impact>=0&&Impact<5&&React>=0&&React<3))return false;
  if(Variant<0||Variant>3||Grounded<0||Grounded>1||Guarding<0||Guarding>1)return false;
  return Action==Idle||Action==Strike||Action==Fall||Action==Reel||(!Wolf&&Action==Roll);
 }
 void Follow(Unit& U,float Age,float D,bool JumpTo)const{
  V Pos=Feet+Velocity*FMath::Min(Age,.07f);
  V Last=U.Feet();
  if(!JumpTo&&V::DistSquared(Pos,Last)<600.*600)Pos=FMath::VInterpTo(Last,Pos,D,22.f);
  U.Body->SetActorLocation(Pos+Up*U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),false,nullptr,ETeleportType::TeleportPhysics);
  U.Body->GetCharacterMovement()->Velocity=Velocity;
  U.Yaw=JumpTo?Facing:FMath::FixedTurn(U.Yaw,Facing,D*1200.f);
  U.Mode=Action;U.Clock=Clock+FMath::Min(.09f,Age);U.Duration=Duration;U.Impact=Impact;
  U.Variant=Variant;U.Block=Guarding;U.Floor=Grounded!=0;U.React=React;U.HP=HP;
 }
};
struct FCampState {
 FTravelPose HeroPose,Wolf;
 int32 Swipe=0,Bite=0,Round=1,Victory=0;
 int32 PingSeq=0,PingRound=0;
 float PingLeft=0;
 void Stream(FArchive& Ar,bool Host){
  HeroPose.Stream(Ar);
  Ar<<PingSeq<<PingRound<<PingLeft;
  if(Host){Wolf.Stream(Ar);Ar<<Bite<<Round<<Victory;}else Ar<<Swipe;
 }
 bool Valid(bool Host)const{
  if(!HeroPose.Valid(false))return false;
  if(PingSeq<0||PingSeq>=1000000||PingRound<0||PingRound>=1000000||!(PingLeft>=0&&PingLeft<=PingLife))return false;
  if(PingLeft>0&&(!PingSeq||!PingRound))return false;
  if(!Host)return Swipe>=0&&Swipe<1000000;
  return Wolf.Valid(true)&&Bite>=0&&Bite<1000000&&Round>0&&Round<1000000&&Victory>=0&&Victory<=Round;
 }
};
}

struct FCoopCamp {
 FCampWire Wire;
 Unit Partner;
 TArray<Unit> Shelved;
 FCampState Send,Remote;
 float Age=0,Since=0,HitDelay=0,RemoteDelay=0;
 bool Playing=false,Ready=false,HasPose=false;
 int LastReward=0,OurHits=0,GuestHits=0;
 bool CheckTimeout(){
  if(Age<=5)return false;
  Wire.DropPeer(TEXT("Co-op update timed out"));return true;
 }
};
#include "Ping.inl"

bool FRoadGame::CampActive()const{return Camp&&Camp->Playing;}
bool FRoadGame::CampHosting()const{return Camp&&Camp->Wire.Hosting();}
bool FRoadGame::CampOnline()const{return CampActive()&&Camp->Wire.Connected()&&Camp->HasPose;}
bool FRoadGame::CampJoining()const{return Camp&&!CampActive()&&!CampHosting()&&Camp->Wire.Busy();}
FString FRoadGame::CampStatus()const{return Camp?Camp->Wire.Status():FString();}
FString FRoadGame::CampAddress()const{return Camp?Camp->Wire.LocalIP():FString();}
float FRoadGame::FriendHealth()const{return CampOnline()?Sat(Camp->Partner.HP/Camp->Partner.Max):0;}
float FRoadGame::FriendRange()const{return CampOnline()?V::Dist(Units[0].Feet(),Camp->Partner.Feet())*.01f:0;}

void FRoadGame::TitleCamera(float D){
 TitleTime+=D;
 Units[0].Body->SetActorHiddenInGame(true);
 // A slow, low dolly across the meadows with a clear foreground for the menu.
 const V Eye(-415+68*S(TitleTime*.088),-180+128*S(TitleTime*.061),408+14*S(TitleTime*.11));
 const V Look(3020,-68,440);
 Host->Eye->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
 Host->Eye->GetCameraComponent()->SetFieldOfView(76);
 Host->GrowMeadow(Eye);
 if(Host->Sails)Host->Sails->AddLocalRotation(FRotator(0,0,D*21.5f));
 if(Host->Wheel)Host->Wheel->AddLocalRotation(FRotator(0,0,D*24));
 PC->SetViewTarget(Host->Eye);
}

void FRoadGame::StartSolo(){
 if(CampActive())return;
 OwnPing=FriendPing=FEnemyMark();PingReady=0;
 Camp.Reset();SoloOpen=true;Trial=false;
 for(auto& Setup:Drill)Setup={};
 for(int I=Units.Num()-1;I>0;--I)if(Units[I].SiteId>=0){
  Units[I].Body->Destroy();Units.RemoveAt(I);
 }
 for(auto& Place:Sites)Place.Active=false;
 Region=0;Locked=-1;Aura=-1;ToastTime=0;Hint.Empty();Selected=0;Sandbox=Workshop();
 const int LifeCount=Sheet.Flasks,ManaCount=Sheet.ManaPots;
 GuildReset();Sync();Restore();SetPage(Play);
 Sheet.Flasks=LifeCount;Sheet.ManaPots=ManaCount;
 if(Sheet.Refuge>0&&Sites.IsValidIndex(Sheet.Refuge)&&Sites[Sheet.Refuge].Kind==0&&Discovered(Sheet.Refuge))Travel(Sheet.Refuge);
 Camera(0);
}

bool FRoadGame::OpenCamp(bool HostGame,const FString& Address){
 if(CampActive()||SoloOpen)return false;
 Camp=MakeShared<FCoopCamp>();
 const int Port=Proof?CampPort+1:CampPort;
 if(HostGame){
  if(!Camp->Wire.Host(Port))return false;
  EnterCamp();return true;
 }
 return Camp->Wire.Join(Address,Port);
}

void FRoadGame::EnterCamp(){
 auto& Ctx=*Camp;
 FMemory::Memzero(Looks);
 TrialBuild(0,1);Ctx.Playing=true;
 Sheet.WearTravelClothes();Dress(Units[0]);
 Sandbox.Immortal=Sandbox.Endless=Sandbox.Instant=false;
 Sheet.Coins=0;Aura=-1;Region=0;
 // Freeze the solo population. Remote characters never enter targeting, loot or save lists.
 for(int I=1;I<Units.Num();I++){
  Unit& U=Units[I];U.Body->SetActorHiddenInGame(true);U.Body->SetActorEnableCollision(false);
  U.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
  Ctx.Shelved.Add(MoveTemp(U));
 }
 Units.SetNum(1);
 Spawn(1,0,5,1,3,13);
 auto& Beast=Units[1];Beast.Max=Beast.HP=CampLife;Beast.Epithet=TEXT("Greyfang");
 if(!CampHosting()){
  Beast.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
  Beast.Body->SetActorEnableCollision(false);
 }
 Spawn(0,0,5,0,0,0);
 Ctx.Partner=Units.Pop(EAllowShrinking::No);
 auto* Peer=Ctx.Partner.Body;Peer->SetActorEnableCollision(false);Peer->SetActorHiddenInGame(true);
 Peer->GetCharacterMovement()->SetComponentTickEnabled(false);
 CampRestart();ToastTime=0;
 ROAD_LOG(Display,TEXT("ROAD party entered %s"),CampHosting()?TEXT("host"):TEXT("guest"));
}
void FRoadGame::CampRestart(){
 OwnPing=FriendPing=FEnemyMark();PingReady=0;
 auto& U=Units[0];StopFall(U);U.Start(Idle,1);U.Posed=false;U.Floor=true;
 U.Skill=-1;U.React=0;U.Stun=.6;U.HP=U.Max;U.Push=V::ZeroVector;
 auto* M=U.Body->GetCharacterMovement();M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
 U.Body->SetActorLocation(Ground(V(0,CampHosting()?-95:95,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
 U.Body->SetActorHiddenInGame(false);U.Yaw=Yaw=8;Pitch=-11;Snap=true;
 Guard=false;Locked=-1;Buffer=RollQueue=JumpQueue=0;Stamina=Sheet.Stamina();Camera(0);
}
void FRoadGame::LeaveCamp(){
 OwnPing=FriendPing=FEnemyMark();PingReady=0;
 if(CampActive()){
  StopFall(Units[0]);
  Camp->Partner.Body->Destroy();
  Units[1].Body->Destroy();Units.SetNum(1);Units.Append(MoveTemp(Camp->Shelved));
  LeaveTrial();
 }else if(SoloOpen){
  if(Trial)LeaveTrial();
  Save(false);CastOff();
 }
 Camp.Reset();SoloOpen=false;ToastTime=0;TitleTime=0;
 ShowTitle();TitleCamera(0);
}
Unit& FRoadGame::CampPrey(){
 auto& Here=Units[0];
 if(!CampOnline()||Camp->Partner.Dead())return Here;
 auto& Other=Camp->Partner;
 const auto At=Units[1].Feet();
 return Here.Dead()||V::DistSquared(At,Other.Feet())<V::DistSquared(At,Here.Feet())?Other:Here;
}
void FRoadGame::CampBite(){++Camp->Send.Bite;}
void FRoadGame::CampStrike(bool Remote){
 auto& Ctx=*Camp;auto& Beast=Units[1];
 if(!CampOnline()||Beast.Dead())return;
 float& Cooldown=Remote?Ctx.RemoteDelay:Ctx.HitDelay;
 if(Cooldown>0)return;
 Unit& Fighter=Remote?Ctx.Partner:Units[0];
 V Delta=Beast.Feet()-Fighter.Feet();
 if(Fighter.Dead()||Delta.Size()>375||!Visible(Fighter.Feet()+Up*100,Beast.Feet()+Up*64))return;
 if(Remote&&((Dir(Fighter.Yaw)|Flat(Delta).GetSafeNormal())<-.24||Fighter.Mode!=Strike))return;
 Cooldown=.235f;
 if(!CampHosting()){++Ctx.Send.Swipe;Sound(TEXT("cut"),.24f);return;}
 ++(Remote?Ctx.GuestHits:Ctx.OurHits);
 Beast.HP=FMath::Max(0.f,Beast.HP-(Beast.Exposed>0?52.f:39.f));
 Beast.Flash=.11f;Beast.React=.85f;Beast.Aggro=true;
 if(!Remote){Stop=.04f;Shake=3;}
 Sound(TEXT("hurt"),.38f);Burst(Beast.Feet()+Up*76,Ink("ffcb83"),9,218);
 if(Beast.HP<=0){
  Beast.Start(Fall,.68);Beast.Body->SetActorEnableCollision(false);Beast.Body->GetCharacterMovement()->DisableMovement();
  Beast.Aggro=false;Ctx.Send.Victory=Ctx.Send.Round;
 }
}

void FRoadGame::CampNet(float D){
 auto& Ctx=*Camp;auto& Link=Ctx.Wire;
 Link.Tick(D);
 if(!Link.Connected()){
  if(Ctx.Playing&&!Link.Hosting()){
   const auto Reason=Link.Status();LeaveCamp();EntryError=Reason;return;
  }
  if(Ctx.Ready){
   Ctx.Partner.Body->SetActorHiddenInGame(true);Ctx.HasPose=Ctx.Ready=false;
   Ctx.Remote=FCampState();
   Ctx.Send.PingSeq=Ctx.Send.PingRound=0;Ctx.Send.PingLeft=0;
   OwnPing=FriendPing=FEnemyMark();PingReady=0;
   Notice(TEXT("Guest left"),TEXT("Still hosting. They can join again."));
   ROAD_LOG(Display,TEXT("ROAD party guest left"));
  }
  return;
 }
 if(!Ctx.Playing)EnterCamp();
 if(!Ctx.Ready){
  Ctx.Ready=true;Ctx.Age=Ctx.Since=0;
  ROAD_LOG(Display,TEXT("ROAD party handshake"));
 }
 Ctx.Age+=D;
 TArray<uint8> Bytes;
 while(Link.Receive(Bytes)){
  FMemoryReader R(Bytes);FCampState Incoming;
  const bool FromHost=!Link.Hosting();
  Incoming.Stream(R,FromHost);
  if(R.IsError()||!R.AtEnd()||!Incoming.Valid(FromHost)){
   ROAD_LOG(Warning,TEXT("ROAD party invalid pose"));Link.DropPeer(TEXT("Invalid co-op update"));return;
  }
  bool First=!Ctx.HasPose;
  int PrevSwipe=Ctx.Remote.Swipe,PrevBite=Ctx.Remote.Bite;
  const bool NewPing=Incoming.PingSeq!=Ctx.Remote.PingSeq;
  if(FromHost&&Incoming.Round!=Ctx.Remote.Round)OwnPing=FriendPing=FEnemyMark();
  if(First){
   Ctx.Partner.Body->SetActorHiddenInGame(false);Ctx.Partner.Posed=false;
   Ctx.HasPose=true;Notice(TEXT("Party formed"),TEXT("Hunt Greyfang on the mill road"),2.1f);
  }
  Ctx.Remote=Incoming;Ctx.Age=0;
  if(First||(!FromHost&&PrevSwipe!=Incoming.Swipe))Incoming.HeroPose.Follow(Ctx.Partner,0,D,First);
  if(FromHost){
   auto& Beast=Units[1];
   if(!First&&Incoming.Wolf.HP<Beast.HP){
    Burst(Beast.Feet()+Up*76,Ink("ffcb83"),9,218);Shake=3;Sound(TEXT("hurt"),.38);
   }
   Incoming.Wolf.Follow(Beast,0,D,First);
   if(!First&&Incoming.Bite>PrevBite)Hurt(22,Beast.Feet(),1);
  }else if(!First&&Incoming.Swipe>PrevSwipe)CampStrike(true);
  // Greyfang reuses one body. Round identifies the spawn and the sequence
  // ensures repeated poses cannot refresh a marker or play its chime again.
  if(Incoming.PingLeft<=0||Incoming.PingRound!=(FromHost?Incoming.Round:Ctx.Send.Round)||Units[1].Dead()){
   FriendPing=FEnemyMark();
  }else if(NewPing){
   FriendPing.Actor=Units[1].Body;FriendPing.Until=Time+Incoming.PingLeft;
   Sound(TEXT("point"),.52f);
  }
 }
 if(Ctx.CheckTimeout())return;
 if(Ctx.HasPose){
  Ctx.Remote.HeroPose.Follow(Ctx.Partner,Ctx.Age,D,false);
  if(!Link.Hosting())Ctx.Remote.Wolf.Follow(Units[1],Ctx.Age,D,false);
 }
}
void FRoadGame::CampFrame(float D){
 auto& Ctx=*Camp;
 auto& Beast=Units[1];auto& P=Units[0];
 const bool Authority=CampHosting();
 Ctx.HitDelay-=D;Ctx.RemoteDelay-=D;
 if(CampOnline()){
  Pose(Ctx.Partner,D);
  if(Authority){
   if(!Beast.Dead())EnemyTick(1,D);
   else if((Beast.Clock+=D)>14){
    Beast.Body->SetActorLocation(Beast.Home+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
    Beast.Body->SetActorEnableCollision(true);Beast.Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Beast.Start(Idle,1);Beast.Posed=false;Beast.Aggro=false;Beast.HP=Beast.Max;Beast.CD=.8f;
    Beast.Exposed=Beast.React=0;Beast.Push=V::ZeroVector;
    ++Ctx.Send.Round;
    OwnPing=FriendPing=FEnemyMark();
   }
  }else Beast.Aggro=Ctx.Remote.Wolf.Action==Strike;
  const int Won=Authority?Ctx.Send.Victory:Ctx.Remote.Victory;
  if(Won>Ctx.LastReward){
   Ctx.LastReward=Won;Sheet.Coins=35*Won;Sheet.Cargo[4]=2*Won;
   Notice(TEXT("Greyfang defeated"),TEXT("Both players    +35 silver    +2 hides    /    Practice only"),4.f);
   Burst(Beast.Feet()+Up*50,Ink("ffc462"),23,349);Sound(TEXT("rank"),.54f);
   ROAD_LOG(Display,TEXT("ROAD party reward %d coins %d host hits %d guest hits %d"),Won,Sheet.Coins,Ctx.OurHits,Ctx.GuestHits);
  }
  if(Beast.Dead())Hint=FString::Printf(TEXT("Next hunt   %d s"),FMath::Max(1,14-int(Beast.Clock)));
  else if(!Beast.Aggro&&V::Dist(P.Feet(),Beast.Feet())>620)
   Hint=FString::Printf(TEXT("Greyfang    /    %d m"),int(V::Dist(P.Feet(),Beast.Feet())/100));
  if(P.Feet().Size2D()>4800)Hint=TEXT("Edge of the hunt    /    Return to the mill");
 }
 if(!Authority)Beast.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
 if(Ctx.Wire.Connected()&&(Ctx.Since-=LastDt)<=0){
  Ctx.Since=1.f/30;
  Ctx.Send.HeroPose.Take(P,Guard);
  Ctx.Send.PingLeft=PingTarget(OwnPing)==1?FMath::Clamp(OwnPing.Until-Time,0.f,PingLife):0.f;
  if(Authority)Ctx.Send.Wolf.Take(Beast,false);
  TArray<uint8> Bytes;FMemoryWriter Wrt(Bytes);Ctx.Send.Stream(Wrt,Authority);
  Ctx.Wire.Send(Bytes); // Send drops a backed-up peer and preserves the host.
 }
}

void FRoadGame::CampProof(){
 const bool HostTest=FParse::Param(FCommandLine::Get(),TEXT("CampHostProof"));
 static double Began=FPlatformTime::Seconds();
 static int Stage=0,Step=0;
 static bool TestTimeout=FParse::Param(FCommandLine::Get(),TEXT("CampTimeoutProof"));
 auto Fail=[](const TCHAR* Cause){ROAD_LOG(Error,TEXT("ROAD party proof failed %s"),Cause);FPlatformMisc::RequestExit(false);};
 if(FPlatformTime::Seconds()-Began>115){Fail(TEXT("time limit"));return;}
 if(!Stage&&Frame==4){
  if(!OpenCamp(HostTest,TEXT("127.0.0.1"))){Fail(TEXT("open"));return;}
  Stage=1;ROAD_LOG(Display,TEXT("ROAD party opened %d"),int(HostTest));
 }
 if(!Stage)return;
 // Optional extra reconnect with a live wolf and both markers still up.
 // A second guest ping acknowledges the host marker before forcing timeout.
 if(TestTimeout){
  if(Stage==7){
   if(CampOnline())return;
   if(OwnPing.Actor.IsValid()||FriendPing.Actor.IsValid()){Fail(TEXT("live ping after disconnect"));return;}
   if(HostTest){
    if(!CampHosting()||Camp->Send.PingSeq||Camp->Remote.PingSeq){Fail(TEXT("timeout listener or stale serial"));return;}
   }else{
    if(!TitleVisible()||CampActive()){Fail(TEXT("guest timeout return"));return;}
    if(++Step<30)return;
    if(!OpenCamp(false,TEXT("127.0.0.1"))){Fail(TEXT("live rejoin"));return;}
   }
   ROAD_LOG(Display,TEXT("ROAD party live timeout cleared %s"),HostTest?TEXT("host"):TEXT("guest"));
   Stage=1;Step=0;TestTimeout=false;return;
  }
  if(!CampOnline())return;
  if(++Step==8||(!HostTest&&Step>=35&&Camp->Send.PingSeq==1&&PingTarget(FriendPing)==1)){
   Input(EKeys::MiddleMouseButton,IE_Pressed,1);Input(EKeys::MiddleMouseButton,IE_Released,0);
   if(PingTarget(OwnPing)!=1){Fail(TEXT("timeout test ping"));return;}
  }
  if((HostTest?Camp->Remote.PingSeq:Camp->Send.PingSeq)==2){
   if(PingTarget(FriendPing)!=1||PingTarget(OwnPing)!=1){Fail(TEXT("live ping before timeout"));return;}
   if(HostTest){
    Camp->Age=5.1f;
    if(!Camp->CheckTimeout()){Fail(TEXT("timeout not triggered"));return;}
   }
   Stage=7;Step=0;
  }else if(Step>220)Fail(TEXT("timeout acknowledgement"));
  return;
 }
 if(Stage==4&&!HostTest){
  if(++Step==65){
   if(!OpenCamp(false,TEXT("127.0.0.1")))Fail(TEXT("rejoin"));
   Stage=5;Step=0;
  }
  return;
 }
 if(!CampOnline()){
  if(Stage==3&&HostTest){Stage=5;Step=0;}
  if(Stage==5&&HostTest&&Step>0){
   LeaveCamp();ROAD_LOG(Display,TEXT("ROAD party complete host"));Stage=6;FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Stage==5){
  ++Step;
  if(OwnPing.Actor.IsValid()||FriendPing.Actor.IsValid()||Camp->Remote.PingSeq){Fail(TEXT("stale ping on rejoin"));return;}
  if(HostTest){
   if(Sheet.Coins!=35||!Units[1].Dead()){Fail(TEXT("host rejoin"));return;}
   return; // Wait for the guest to confirm the matching result and disconnect.
  }
  if(Step<28)return;
  if(Sheet.Coins!=35||!Units[1].Dead()){Fail(TEXT("rejoined state"));return;}
  LeaveCamp();
  if(CampActive()||!TitleVisible()||Trial){Fail(TEXT("return"));return;}
  ROAD_LOG(Display,TEXT("ROAD party complete %s"),HostTest?TEXT("host"):TEXT("guest"));
  Stage=6;FPlatformMisc::RequestExit(false);return;
 }
 auto& P=Units[0];auto& E=Units[1];
 if(Stage==1){
  ++Step;
  if(Step==8){
   Input(EKeys::MiddleMouseButton,IE_Pressed,1);Input(EKeys::MiddleMouseButton,IE_Released,0);
   if(PingTarget(OwnPing)!=1||Locked>=0){Fail(TEXT("local ping"));return;}
   FEnemyMark Expired=OwnPing;Expired.Until=Time;
   if(PingTarget(Expired)>=0){Fail(TEXT("expired ping"));return;}
  }
  if(Step<26){Held.Add(EKeys::W);return;}
  Held.Reset();
  if(Step==30){
   if(P.Feet().X<40){Fail(TEXT("movement"));return;}
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(HostTest?TEXT("HostView.png"):TEXT("GuestView.png"))),false,false);
  }
  if(Step>60){
   if(PingTarget(FriendPing)!=1){
    if(Step>220)Fail(TEXT("missing peer ping"));
    return;
   }
   ROAD_LOG(Display,TEXT("ROAD party ping received %s"),HostTest?TEXT("host"):TEXT("guest"));
   Stage=2;Step=0;
  }
  return;
 }
 if(Stage==2){
  if(E.Dead()){
   if(PingTarget(OwnPing)>=0||PingTarget(FriendPing)>=0){Fail(TEXT("dead target ping"));return;}
   if(HostTest&&(Camp->OurHits<1||Camp->GuestHits<1)){Fail(TEXT("both fighters"));return;}
   Stage=3;Step=0;return;
  }
  // Walk toward the moving target. The regular attack and contact rules decide the result.
  V Aim=E.Feet()-P.Feet();
  Yaw=Aim.Rotation().Yaw;
  if(Aim.Size2D()>142)Held.Add(EKeys::W);else Held.Remove(EKeys::W);
  if(Aim.Size()<247&&P.Mode==Idle)Attack(-1);
  return;
 }
 if(Stage==3&&!HostTest&&++Step>55){
  if(Sheet.Coins!=35){Fail(TEXT("guest reward"));return;}
  LeaveCamp();Stage=4;Step=0;
 }
}
