#include "Road.h"
#include "ProceduralMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
using namespace Road;

void FRoadGame::CaptureGear(){
 // Borrow the actual equipped components while the simulation is frozen.
 // Only the idle clock advances. No actor is spawned and no readback occurs.
 if(!Host->Mirror){
  Softbox=NewObject<UPointLightComponent>(Host);
  Softbox->SetMobility(EComponentMobility::Movable);Softbox->SetCastShadows(false);
  Softbox->SetAttenuationRadius(480);Softbox->SetSourceRadius(96);
  Softbox->SetLightColor(FLinearColor(1,.88,.73));Softbox->SetIntensity(11600);
  Host->AddInstanceComponent(Softbox);Softbox->RegisterComponent();
  auto* TargetRT=NewObject<UTextureRenderTarget2D>(Host);
  Host->Mirror=TargetRT;
  TargetRT->ClearColor=FLinearColor::Black;
  TargetRT->InitCustomFormat(704,1024,PF_FloatRGBA,true);
  TargetRT->UpdateResourceImmediate(true);
  auto* CameraPart=NewObject<USceneCaptureComponent2D>(Host);
  Host->MirrorCamera=CameraPart;
  CameraPart->bCaptureEveryFrame=false;CameraPart->bCaptureOnMovement=false;
  CameraPart->TextureTarget=TargetRT;
  CameraPart->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
  CameraPart->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
  CameraPart->FOVAngle=18.8;
  CameraPart->ShowFlags.SetAtmosphere(false);CameraPart->ShowFlags.SetFog(false);
  CameraPart->ShowFlags.SetMotionBlur(false);
  auto& Post=CameraPart->PostProcessSettings;
  Post.bOverride_AutoExposureMinBrightness=Post.bOverride_AutoExposureMaxBrightness=true;
  Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=1;
  Post.bOverride_AutoExposureBias=true;Post.AutoExposureBias=0;
  Host->AddInstanceComponent(CameraPart);CameraPart->RegisterComponent();
  if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Portrait.M_Portrait"))){
   Host->Reflection=UMaterialInstanceDynamic::Create(Material,Host);
   Host->Reflection->SetTextureParameterValue(TEXT("MirrorTex"),TargetRT);
  }
 }
 auto* Cap=Host->MirrorCamera.Get();
 if(DirtyPortrait){
  if((Sheet.MonkStaff()&&!Units[0].MonkMesh)||(Sheet.AshBlade()&&!Units[0].AshMesh)||
     (Sheet.FrostBlade()&&!Units[0].FrostMesh))Pose(Units[0],0.f);
  Mannequin=Units[0];
  Mannequin.Start(Idle,1);Mannequin.Skill=-1;
  Mannequin.Move=Mannequin.React=Mannequin.Block=Mannequin.TurnBank=Mannequin.AimBlend=0;
  Mannequin.Charge=Mannequin.AirBlend=Mannequin.Landing=Mannequin.Flash=Mannequin.Back=0;
  Mannequin.Posed=false;
  Cap->ClearShowOnlyComponents();
  Cap->ShowOnlyComponent(Mannequin.Body->GetMesh());
  TInlineComponentArray<UStaticMeshComponent*> Pieces(Mannequin.Body);
  for(auto* Piece:Pieces)Cap->ShowOnlyComponent(Piece);
  if(Mannequin.AshMesh)Cap->ShowOnlyComponent(Mannequin.AshMesh);
  if(Mannequin.FrostMesh)Cap->ShowOnlyComponent(Mannequin.FrostMesh);
  if(Mannequin.MonkMesh)Cap->ShowOnlyComponent(Mannequin.MonkMesh);
 }
 TGuardValue<float> Session(Time,FittingTime);
 Mannequin.Yaw=Units[0].Yaw+4*S(FittingTime*.9f);
 Pose(Mannequin,LastDt);
 const int HeadLook=ArmorLook(0);
 const bool Hat=HeadLook>0&&HeadLook<=7;
 V Center=Mannequin.Feet()+Up*(Hat?117:103);
 V From=Center+Dir(Units[0].Yaw+PortraitAngle)*(Hat?599:555)+Up*43;
 Softbox->SetWorldLocation(Center+Dir(Units[0].Yaw+PortraitAngle-27)*181+Up*109);
 Softbox->SetVisibility(true);
 Cap->SetWorldLocationAndRotation(From,(Center-From).Rotation());
 WeaponGlow(Mannequin,Cap->GetComponentLocation(),FittingTime);
 Cap->CaptureScene();
}
