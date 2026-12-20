#include "Road.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UnrealClient.h"
using namespace Road;

// -RoadProof -CapeProof. Real skinned render, followed by a deterministic
// load-and-release test driven entirely through the same pose evaluation.
void FRoadGame::CapeProof(){
 static int Failures=0;
 auto Check=[&](bool Good,const TCHAR* What){
  if(!Good){++Failures;ROAD_LOG(Error,TEXT("ROAD cape failed %s frame %d"),What,Frame);}
 };
 if(Frame<5)return;
 const int Family=(Frame-5)/104,T=(Frame-5)%104;
 if(Family<3){
  if(!T){
   TrialBuild(6,Family==0?0:Family==1?2:4);
   Sandbox.Passive=true;Sandbox.Immortal=true;
   auto& P=Units[0];P.Yaw=0;P.Stun=0;
   if(Family){for(int& Look:Looks)Look=(Family==1?7:11);Dress(P);}
   P.Body->SetActorLocation(Ground(V(100,0,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
   P.Body->GetCharacterMovement()->StopMovementImmediately();
   Yaw=0;Pitch=-10;Snap=true;Zoom=414;ToastTime=0;
  }
  if(T==15)Held.Add(EKeys::W);
  if(T==57)Yaw=65;
  if(T==74)Held.Reset();
  if(T==10||T==52||T==63||T==93){
   auto& P=Units[0];auto* Skin=P.Body->GetMesh();
   Check(Skin->GetNumBones()==89+CapeBoneCount&&Skin->GetBoneIndex(TEXT("root"))==0&&Skin->GetBoneIndex(TEXT("spine_05"))>0&&Skin->GetBoneIndex(TEXT("hem"))>=0&&Capes[0].Ready,TEXT("skinned mantle"));
   Check(P.Mesh[0]&&P.Mesh[0]->GetStaticMesh()&&!P.Mesh[0]->IsVisible(),TEXT("no duplicate proxy"));
   const V Neck=Skin->GetBoneLocation(TEXT("mantle"));
   const V End=Skin->GetBoneLocation(TEXT("sail_c_5"));
   Check(!End.ContainsNaN()&&V::Dist(End,Neck)<127,TEXT("finite hem"));
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Cape-%d-%d.png"),Family,T)),false,false);
  }
  return;
 }
 auto& P=Units[0];auto* MoveComp=P.Body->GetCharacterMovement();
 auto& Cloth=Capes[0];
 auto Validate=[&](){
  for(int J=0;J<3;++J)for(int R=1;R<CapeRows;++R){
   const V A=Cloth.Node[R-1][J],B=Cloth.Node[R][J];
   Check(!B.ContainsNaN()&&FMath::Abs((B-A).SizeSquared()-641)<.05,TEXT("strand length"));
   Check(B.Z<A.Z,TEXT("hem folded overhead"));
  }
 };
 P.Start(Idle,1);P.Yaw=0;P.Stun=0;
 for(int Hz:{30,120}){
  float Dt=1.f/Hz;
  MoveComp->StopMovementImmediately();Pose(P,0);
  for(int I=0;I<Hz;++I)Pose(P,Dt);
  Validate();const V Rest=Cloth.Node[5][1];
  MoveComp->Velocity=Front*760;
  for(int I=0;I<Hz/2;++I)Pose(P,Dt);
  Validate();const V Dragged=Cloth.Node[5][1];
  Check(Dragged.X<Rest.X-12,TEXT("slipstream"));
  P.Yaw+=52;Pose(P,Dt);
  Validate();
  MoveComp->StopMovementImmediately();Pose(P,Dt);
  const V Release=Cloth.Node[5][1];
  for(int I=0;I<Hz;++I)Pose(P,Dt);
  Validate();const V Still=Cloth.Node[5][1];
  Check(V::Dist(Release,Still)>10,TEXT("braking and settling"));
  ROAD_LOG(Display,TEXT("ROAD cape %d Hz rest %.1f run %.1f brake %.1f settled %.1f"),Hz,Rest.X,Dragged.X,Release.X,Still.X);
  P.Yaw=0;
 }
 P.Body->SetActorLocation(P.Body->GetActorLocation()+Front*720,false,nullptr,ETeleportType::TeleportPhysics);
 Pose(P,.016f);Validate();
 for(int Tier=0;Tier<7;Tier++){
  TrialBuild(Tier,0);
  Unit& HeroUnit=Units[0];
  Pose(HeroUnit,0);
  Check(Cloth.Ready&&HeroUnit.Mesh[0]&&HeroUnit.Mesh[0]->GetStaticMesh(),TEXT("plate cape separated"));
  HeroUnit.Start(Roll,.56f);
  for(int Turn=0;Turn<34;++Turn){
   HeroUnit.Clock=Turn/60.f;
   Pose(HeroUnit,1.f/60);
   Check(!Cloth.Node[5][1].ContainsNaN()&&Cloth.Node[5][1].Size()<135,TEXT("roll"));
  }
  HeroUnit.Start(Idle,1);
 }
 ROAD_LOG(Display,TEXT("ROAD cape seven plate tiers and rolls"));
 ROAD_LOG(Display,TEXT("ROAD cape complete failures=%d"),Failures);
 FPlatformMisc::RequestExit(false);
}
