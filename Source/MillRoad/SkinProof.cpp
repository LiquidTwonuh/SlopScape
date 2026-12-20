#include "Road.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::SkinProof(){
 auto& P=Units[0];auto* Skin=P.Body->GetMesh();
 auto Check=[&](bool OK,const TCHAR* Step){
  if(!OK){ROAD_LOG(Error,TEXT("ROAD skin failed %s frame %d"),Step,Frame);}
 };
 if(Frame==5){
  TrialBuild(6,5);Sandbox.Passive=true;ToastTime=0;
  P.Body->SetActorLocation(Ground(V(200,0,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  P.Yaw=0;Yaw=146;Pitch=-9;Snap=true;Zoom=436;
  Chatter(1,true);
 }
 if(Frame==48||Frame==188||Frame==244){
  Check(Skin->GetSkeletalMeshAsset()&&Skin->GetNumBones()==89+CapeBoneCount&&Skin->GetBoneIndex(TEXT("root"))==0&&Skin->GetBoneIndex(TEXT("spine_05"))>0&&Skin->IsVisible(),TEXT("skeleton"));
  Check(Cast<UMillMotion>(Skin->GetAnimInstance())&&!P.Mesh[3]->IsVisible(),TEXT("skinned render"));
  Check(!Skin->GetBoneTransform(Skin->GetBoneIndex(TEXT("head"))).ContainsNaN(),TEXT("head transform"));
  const V Skull=P.Mesh[3]->GetComponentTransform().TransformPosition(V(2.3,0,156));
  double Gap=V::Distance(Skull,Skin->GetBoneLocation(TEXT("wear_head")));
  ROAD_LOG(Display,TEXT("ROAD skin joint error %.2f cm"),Gap);
  Check(Gap<4,TEXT("joint registration"));
 }
 if(Frame==57){Yaw=0;Pitch=-13;Snap=true;Held.Add(EKeys::W);}
 if(Frame==92){Held.Reset();ToggleAura();ToastTime=0;}
 if(Frame==104)Attack(1);
 if(Frame==152)SetPage(Bag);
 if(Frame==182)SetPage(Play);
 if(Frame==195){
  TrialBuild(1,1);Sheet.Kit[0].Tier=6;Sheet.Kit[1].Tier=5;Dress(P);ToastTime=0;
  P.Yaw=0;Yaw=133;Snap=true;Pitch=-11;Zoom=453;
 }
 if(Frame==250){
  P.Stun=0;Sandbox.Immortal=false;Hurt(100000,P.Feet()+Front*110+Right*40,1);Pitch=-25;Zoom=508;
 }
 if(Frame==303||Frame==362){
  Check(P.Dead()&&ChaosFall&&Skin->Bodies.Num()==15&&Skin->IsSimulatingPhysics(TEXT("pelvis")),TEXT("Chaos simulation"));
  const V Head=Skin->GetBoneLocation(TEXT("head"));
  ROAD_LOG(Display,TEXT("ROAD skin ragdoll head offset %s"),*(Head-P.Feet()).ToString());
  Check(!Head.ContainsNaN()&&V::Dist(Head,P.Feet())<490&&Head.Z>P.Feet().Z-55,TEXT("resting height"));
 }
 if(Frame==423){
  Check(!P.Dead()&&!ChaosFall&&!Skin->IsSimulatingPhysics(TEXT("pelvis"))&&P.HP>0,TEXT("return"));
  TrialBuild(6,2);P.Yaw=0;Yaw=128;ToastTime=0;Snap=true;
 }
 if(Frame==490){ROAD_LOG(Display,TEXT("ROAD skin complete"));FPlatformMisc::RequestExit(false);}
 for(int N:{48,81,132,170,242,268,305,365,469})if(Frame==N)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Skin-%03d.png"),N)),false,false);
}
