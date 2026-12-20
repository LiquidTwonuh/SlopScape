#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::PathsProof(){
 constexpr int Span=47;
 if(Frame<5)return;
 int N=(Frame-5)/Span,BeatAt=(Frame-5)%Span;
 if(N>=70){
  LeaveTrial();
  if(Sheet.BeastKind||!Servants.IsEmpty())ROAD_LOG(Error,TEXT("ROAD companion leaked out of trial"));
  ROAD_LOG(Display,TEXT("ROAD paths complete"));FPlatformMisc::RequestExit(false);return;
 }
 int St=N/10,Art=N%10+10;
 if(BeatAt==0){
  TrialBuild(5,St);Sandbox.Passive=true;
  auto& P=Units[0];P.Body->SetActorLocation(Ground(V(150,0,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  P.Yaw=Yaw=0;Pitch=-13;Snap=true;ToastTime=0;P.Stun=1;
  auto& E=Units[1];E.Body->SetActorLocation(Ground(V(310,10,0))+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
  E.Max=3000;E.HP=1200;E.Hunt=-1;E.ModelId=N==43?9:-1;
  Sheet.Order[St][9]=Art;
 }
 auto Tap=[&](FKey K){Input(K,IE_Pressed,1);Input(K,IE_Released,0);};
 if(BeatAt==4)Tap(EKeys::Zero);
 if(BeatAt==7&&Sheet.Aimed(Art))Tap(EKeys::LeftMouseButton);
 if(BeatAt==12&&(BranchArt!=Art||Prime>=0||Cool[9]<=0)){
  ROAD_LOG(Error,TEXT("ROAD paths cast failed %d / %d"),N,BranchArt);
 }
 if(BeatAt==29&&(N==5||N==21||N==23||N==29||N==43||N==48||N==63||N==69)){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Path-%02d.png"),N)),false,false);
 }
 if(BeatAt==45){
  if(!Beats)ROAD_LOG(Error,TEXT("ROAD paths no impact %d"),N);
  if(N==43&&(!Sheet.BeastKind||Servants.IsEmpty()||!Servants[0].Wolf()||Units[1].HP>0))ROAD_LOG(Error,TEXT("ROAD paths tame failed"));
  if(N==43){
   auto& Wild=Units[1];
   for(int Kind=2;Kind<=3;Kind++){
    Wild.Start(Idle,1);Wild.HP=Wild.Max=72;Wild.ModelId=Kind==2?26:27;Wild.Hunt=-1;
    Wild.Body->SetActorLocation(Ground(Units[0].Feet()+Front*191)+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
    Locked=1;Hit(1,9000,Front,0);
    if(Wild.HP!=1)ROAD_LOG(Error,TEXT("ROAD paths mark protection failed %d"),Kind);
    TameBeast();
    if(!Sheet.Bonded(Kind)||Servants.Num()!=1||Servants[0].ModelId!=Wild.ModelId)ROAD_LOG(Error,TEXT("ROAD paths bond failed %d"),Kind);
   }
   SetPage(Tree);InspectFamily(4);Button(630);
   if(Sheet.Bonds!=7||Servants.Num()!=1||Servants[0].ModelId!=9)ROAD_LOG(Error,TEXT("ROAD paths call failed"));
   SetPage(Play);
  }
  if(N%10==9)ROAD_LOG(Display,TEXT("ROAD paths checked %d"),St);
 }
}
