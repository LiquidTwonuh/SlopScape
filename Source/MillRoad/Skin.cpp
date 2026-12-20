#include "Road.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "StaticMeshResources.h"
#include "HeroRig.inl"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Manny.inl"

using namespace Road;
using MillHeroRig::Bones;
using MillHeroRig::CountBones;
namespace {
static_assert(CountBones==FRoadGame::CapeBoneCount);
constexpr int CapeBone(int Row,int Col){return Row==0?20:21+(Row-1)*3+Col;}
#include "StealthSkin.inl"

// Map authored vertices directly onto a deformable mantle. Duplicate edge
// vertices (piping, trim and lining) receive the same weights. Bind-space
// distances mean a short capelet stops near row 2 instead of stretching.
void StitchCape(FSkinWeightInfo& Weight,FVector3f P){
 const float VPos=FMath::Clamp((155.f-P.Z)/25.f,0.f,5.f);
 const float UPos=FMath::Clamp(1.f+P.Y/22.f,0.f,2.f);
 const int R=FMath::Min(4,int(VPos)),C0=FMath::Min(1,int(UPos));
 const float A=VPos-R,B=UPos-C0;
 const int Bottom=FMath::RoundToInt(A*255);
 int Slot=0;
 for(int K=0;K<2;++K){
  const int Sum=K?Bottom:255-Bottom;
  const int End=(R+K)?FMath::RoundToInt(Sum*B):0;
  for(int L=0;L<2;++L){
   const int Amount=L?End:Sum-End;
   if(Amount){
    Weight.InfluenceBones[Slot]=CapeBone(R+K,C0+L);
    Weight.InfluenceWeights[Slot]=Amount*257;++Slot;
   }
  }
 }
}
struct FMotionProxy: FAnimInstanceProxy{
 TArray<FTransform> Local;
 explicit FMotionProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
 virtual bool Evaluate(FPoseContext& Out) override{
  Out.ResetToRefPose();
  if(Local.Num()==Manny::Body().Total()){
   for(FCompactPoseBoneIndex B:Out.Pose.ForEachBoneIndex()){
    const int I=Out.Pose.GetBoneContainer().MakeMeshPoseIndex(B).GetInt();
    if(Local.IsValidIndex(I))Out.Pose[B]=Local[I];
   }
  }
  return true;
 }
};

// The core spine, head, both arms and legs form a 15-body Chaos articulation.
// Shape axes follow the bind bones. Adjacent bodies never collide.
UPhysicsAsset* MakeBodies(USkeletalMesh* Skin){
 auto* Phys=NewObject<UPhysicsAsset>(Skin);
 const auto& Model=Manny::Body();
 auto JointName=[&](int C){return Model.Joints[Model.Link[C]].Name;};
 auto Body=[&](int I,int Parent,V End,float Radius,float Cone,float Twist){
  const V Span=Model.Frame(I).UnrotateVector(End-Bones[I].Pivot);
  auto* Def=NewObject<USkeletalBodySetup>(Phys);
  Def->BoneName=JointName(I);
  Def->PhysicsType=PhysType_Default;
  Def->CollisionTraceFlag=CTF_UseSimpleAsComplex;
  Def->DefaultInstance.LinearDamping=.65f;
  Def->DefaultInstance.AngularDamping=4;
  FKSphylElem Shape;
  Shape.Center=Span*.5;
  Shape.Rotation=FQuat::FindBetweenNormals(Up,Span.GetSafeNormal()).Rotator();
  Shape.Length=FMath::Max(1.,Span.Size()-Radius*1.25);
  Shape.Radius=Radius;
  Def->AggGeom.SphylElems.Add(Shape);
  int Id=Phys->SkeletalBodySetups.Add(Def);
  if(Parent<0)return;
  auto* Link=NewObject<UPhysicsConstraintTemplate>(Phys);
  auto& J=Link->DefaultInstance;
  J.JointName=J.ConstraintBone1=Def->BoneName;
  J.ConstraintBone2=JointName(Parent);
  J.Pos1=V::ZeroVector;
  J.Pos2=Model.Frame(Parent).UnrotateVector(Bones[I].Pivot-Bones[Parent].Pivot);
  J.PriAxis1=Model.Frame(I).UnrotateVector(Front);
  J.SecAxis1=Model.Frame(I).UnrotateVector(Right);
  J.PriAxis2=Model.Frame(Parent).UnrotateVector(Front);
  J.SecAxis2=Model.Frame(Parent).UnrotateVector(Right);
  J.SetAngularSwing1Limit(ACM_Limited,Cone);
  J.SetAngularSwing2Limit(ACM_Limited,Cone*.82f);
  J.SetAngularTwistLimit(ACM_Limited,Twist);
  J.SetDisableCollision(true);
  Phys->ConstraintSetup.Add(Link);
  for(int K=0;K<Id;++K)if(Phys->SkeletalBodySetups[K]->BoneName==J.ConstraintBone2)Phys->DisableCollision(K,Id);
 };
 Body(0,-1,{0,0,104},13,0,0);
 Body(2,0,{0,0,149},15,30,26);
 Body(3,2,{2,0,181},12,35,37);
 for(int Arm:{5,10}){
  Body(Arm,2,Bones[Arm+1].Pivot,7,87,61);
  Body(Arm+1,Arm,Bones[Arm+2].Pivot,6,69,34);
  Body(Arm+2,Arm+1,Bones[Arm+2].Pivot+V(3,0,-11),5,35,33);
 }
 for(int Leg:{14,17}){
  Body(Leg,0,Bones[Leg+1].Pivot,8,61,28);
  Body(Leg+1,Leg,Bones[Leg+2].Pivot,7,55,17);
  Body(Leg+2,Leg+1,Bones[Leg+2].Pivot+V(15,0,-4),7,29,16);
 }
 Phys->UpdateBodySetupIndexMap();
 Phys->UpdateBoundsBodiesArray();
 return Phys;
}

USkeletalMesh* Sew(const Unit& U,bool Robe,const Manny::FKit& Kit){
 const auto& Model=Manny::Body();
 if(!Model.Ready)return nullptr;
 const int Offset=Model.Joints.Num();
 USkeletalMesh* Mesh=NewObject<USkeletalMesh>(GetTransientPackage(),NAME_None,RF_Transient);
 USkeleton* Rig=NewObject<USkeleton>(Mesh);
 Mesh->SetSkeleton(Rig);
 {
  FReferenceSkeletonModifier Ref(Mesh->GetRefSkeleton(),Rig);
  Model.AddSkeleton(Ref);
 }
 Rig->MergeAllBonesToBoneTree(Mesh,false);
 Mesh->CalculateInvRefMatrices();
 Mesh->SetPhysicsAsset(MakeBodies(Mesh));
 Mesh->SetHasVertexColors(true);
 Mesh->AllocateResourceForRendering();
 Mesh->AddLODInfo().ScreenSize=1.f;
 auto& Data=*Mesh->GetResourceForRendering();
 auto& L=*new FSkeletalMeshLODRenderData;
 Data.LODRenderData.Add(&L);
 auto& Sec=L.RenderSections.AddDefaulted_GetRef();
 int Num=Model.Vertices.Num();
 for(int B=0;B<Model.Total();++B){
  Sec.BoneMap.Add(B);L.ActiveBoneIndices.Add(B);L.RequiredBones.Add(B);
 }
 for(int B=0;B<CountBones;++B){
  int Id=Bones[B].Part;
  if(Id<0||!U.Mesh[Id]||!U.Mesh[Id]->GetStaticMesh())continue;
  Num+=U.Mesh[Id]->GetStaticMesh()->GetRenderData()->LODResources[0].GetNumVertices();
 }
 if(!Num)return nullptr;
 FSkeletalMaterial Mat(U.Mesh[2]->GetMaterial(0));
 Mat.UVChannelData=FMeshUVChannelInfo(1.f);
 Mesh->GetMaterials().Add(Mat);
 auto& VB=L.StaticVertexBuffers;
 VB.PositionVertexBuffer.Init(Num,true);
 VB.StaticMeshVertexBuffer.Init(Num,1,true);
 TArray<FSkinWeightInfo> Weights;
 Weights.SetNumZeroed(Num);
 TArray<FColor> Colors;
 TArray<uint32> Indices;
 int Base=0,Weighted=0;
 // Use the original skin weights even under clothing. Occlusion removes
 // index triples only, leaving the vertex correspondence to the Fab mesh.
 Colors.Reserve(Num);
 Indices.Reserve(Model.Triangles.Num()+Num);
 for(const auto& Vert:Model.Vertices){
  const int K=Base++;
  VB.PositionVertexBuffer.VertexPosition(K)=Vert.Position;
  FVector3f Tx,Ty;
  Vert.Normal.FindBestAxisVectors(Tx,Ty);
  VB.StaticMeshVertexBuffer.SetVertexTangents(K,Tx,Ty,Vert.Normal);
  VB.StaticMeshVertexBuffer.SetVertexUV(K,0,Vert.UV);
  Colors.Add(Kit.Tint(Vert,Manny::PartFor(Model,Vert)));
  // GPU skin uses eight-bit weights. Cumulative rounding keeps the sum at 255.
  int Acc=0,Sent=0,Slot=0;
  for(int I=0;I<8;++I){
   Acc+=Vert.Weight[I];
   const int End=(Acc+128)/257;
   if(End>Sent){
    Weights[K].InfluenceBones[Slot]=Vert.Influence[I];
    Weights[K].InfluenceWeights[Slot++]=(End-Sent)*257;
    Sent=End;
   }
  }
 }
 for(int I=0;I<Model.Triangles.Num();I+=3){
  const auto* Tri=&Model.Triangles[I];
  if(Manny::Exposed(Model.Vertices[Tri[0]],Kit)||Manny::Exposed(Model.Vertices[Tri[1]],Kit)||Manny::Exposed(Model.Vertices[Tri[2]],Kit))
   Indices.Append(Tri,3);
 }
 const int BodyTris=Indices.Num()/3;
 int Removed=0;
 for(int B=0;B<CountBones;++B){
  int Id=Bones[B].Part;
  if(Id<0||!U.Mesh[Id]||!U.Mesh[Id]->GetStaticMesh())continue;
  auto& Source=U.Mesh[Id]->GetStaticMesh()->GetRenderData()->LODResources[0];
  const auto& Verts=Source.VertexBuffers;
  const auto& Tangents=Verts.StaticMeshVertexBuffer;
  for(int J=0;J<Source.GetNumVertices();++J){
   const int K=Base+J;
   FVector3f P=Verts.PositionVertexBuffer.VertexPosition(J);
   const bool Eyes=Id==3&&Kit.Head<=1&&Manny::FKit::Match(Verts.ColorVertexBuffer.VertexColor(J),0xf9edd5);
   if(Eyes){
    P.Y=FMath::Sign(P.Y)*(4.05f+(FMath::Abs(P.Y)-4.0f)*.72f);
    P.X=14.9f+(P.X-11.7f)*.55f-.067f*FMath::Square(FMath::Abs(P.Y)-2.3f);
    P.Z=170.5f+(P.Z-171.2f)*1.07f+.22f*(FMath::Abs(P.Y)-4.05f);
   }
   const float Skirt=B==0&&!Robe?Ease((99.f-P.Z)/21.f):0.f;
   P.X*=1.f+Skirt*.11f;
   P.Y*=1.f+Skirt*.045f;
   VB.PositionVertexBuffer.VertexPosition(K)=P;
   VB.StaticMeshVertexBuffer.SetVertexTangents(K,Tangents.VertexTangentX(J),Tangents.VertexTangentY(J),Tangents.VertexTangentZ(J));
   VB.StaticMeshVertexBuffer.SetVertexUV(K,0,Tangents.GetVertexUV(J,0));
   Colors.Add(Eyes?FColor(255,212,109):Verts.ColorVertexBuffer.VertexColor(J));
   if(B==20){StitchCape(Weights[K],P);++Weighted;continue;}
   // Keep forged plates rigid. Feather leather at articulation points.
   int Parent=Bones[B].Parent;
   float Share=0;
   if(B==2)Share=.47f*Ease((121-P.Z)/13.f);
   else if(B==5||B==10||B==14||B==17||B==6||B==11||B==15||B==18||B==7||B==12)
    Share=.24f*Ease((11-V::Dist(V(P),Bones[B].Pivot))/8.f);
   auto& W=Weights[K];
   W.InfluenceBones[0]=B; W.InfluenceWeights[0]=65535;
   // A travelling split robe. Its waistband stays on the pelvis. The lower
   // panels follow the nearer leg, with a soft overlap at the centre seam.
   if(Robe&&B==0&&P.Z<94){
    const float Drape=.91f*Ease((94.f-P.Z)/36.f);
    const float RightShare=Ease((P.Y+9.f)/18.f);
    const float Calf=.68f*Ease((65.f-P.Z)/32.f);
    const int Near=P.Y>=0?14:17,Far=Near==14?17:14;
    const float Side=P.Y>=0?RightShare:1-RightShare;
    const float Parts[]={Side*(1-Calf),Side*Calf,1-Side};
    const int JointIds[]={Near,Near+1,Far};
    int Influence=1;
    for(int Jt=0;Jt<3;Jt++){
     int Value=FMath::RoundToInt(255*Drape*Parts[Jt]);
     if(Value){
      W.InfluenceBones[Influence]=JointIds[Jt];W.InfluenceWeights[Influence]=Value*257;
      W.InfluenceWeights[0]-=Value*257;++Influence;
     }
    }
    if(Influence>1)++Weighted;
    continue;
   }
   // Hang the faulds from their belt and let the two sides ride the
   // corresponding thighs. Split the centre weight for the front tabard.
   if(Skirt>0){
    const float Side=Ease((P.Y+7.f)/14.f);
    const int Both=FMath::RoundToInt(255*Skirt*.79f);
    const int Rt=FMath::RoundToInt(Side*Both);
    W.InfluenceWeights[0]=(255-Both)*257;
    if(Rt){W.InfluenceBones[1]=14;W.InfluenceWeights[1]=Rt*257;}
    if(Both>Rt){W.InfluenceBones[Rt?2:1]=17;W.InfluenceWeights[Rt?2:1]=(Both-Rt)*257;}
    ++Weighted;continue;
   }
   int Blend=FMath::RoundToInt(255*Share);
   if(Blend){
    W.InfluenceBones[1]=Parent; W.InfluenceWeights[1]=Blend*257;
    W.InfluenceWeights[0]-=W.InfluenceWeights[1];++Weighted;
   }
  }
  // Rebase wardrobe influences onto the sockets attached to the live anatomy.
  for(int K=Base;K<Base+Source.GetNumVertices();++K)
   for(int I=0;I<4;++I)if(Weights[K].InfluenceWeights[I])Weights[K].InfluenceBones[I]+=Offset;
  for(int J=0;J<Source.IndexBuffer.GetNumIndices();J+=3){
   const int K=Base+Source.IndexBuffer.GetIndex(J);
   if(Kit.Remove(Id,Colors[K],VB.PositionVertexBuffer.VertexPosition(K))){++Removed;continue;}
   Indices.Add(K);
   Indices.Add(Base+Source.IndexBuffer.GetIndex(J+1));
   Indices.Add(Base+Source.IndexBuffer.GetIndex(J+2));
  }
  Base+=Source.GetNumVertices();
 }
 VB.ColorVertexBuffer.InitFromColorArray(Colors);
 Sec.MaterialIndex=0;Sec.BaseIndex=0;Sec.BaseVertexIndex=0;
 Sec.NumTriangles=Indices.Num()/3;Sec.NumVertices=Num;Sec.MaxBoneInfluences=8;
 L.SkinWeightVertexBuffer.SetNeedsCPUAccess(true);
 L.SkinWeightVertexBuffer.SetMaxBoneInfluences(8);
 L.SkinWeightVertexBuffer.SetUse16BitBoneIndex(false);
 L.SkinWeightVertexBuffer=Weights;
 L.MultiSizeIndexContainer.RebuildIndexBuffer(Num<65535?2:4,Indices);
 Mesh->SetImportedBounds(FBoxSphereBounds(FBox(V(-112,-120,-36),V(125,120,258))));
 Mesh->InitResources();
 ROAD_LOG(Display,TEXT("ROAD skeletal %d verts %d blended %d bones, Manny %d tris, %d hidden legacy tris"),Num,Weighted,Model.Total(),BodyTris,Removed);
 return Mesh;
}
}

FAnimInstanceProxy* UMillMotion::CreateAnimInstanceProxy(){return new FMotionProxy(this);}
void UMillMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete Proxy;}
void UMillMotion::ApplyPose(TArray<FTransform>&& Local){
 GetProxyOnGameThread<FMotionProxy>().Local=MoveTemp(Local);
}

void FRoadGame::WeaveHero(Unit& U){
 VeilHero(U,false);
 if(&U==&Units[0])StopFall(U);
 int Shape=0;
 int Models[5];
 for(int I=0;I<5;++I){
  const int Look=ArmorLook(I);
  Models[I]=Look?49+Look:FMath::Clamp(int(Sheet.Kit[I].Tier),0,6);
  Shape=Shape*22+(Look?6+Look:Models[I]);
 }
 auto* Skin=U.Body->GetMesh();
 if(Shape==ArmorShape&&Skin->GetSkeletalMeshAsset())return;
 USkeletalMesh* Sewn=Sew(U,Models[2]>=50&&Models[2]<57,{Models[1],Models[3],Models[4],Models[0],Models[2]});
 if(!Sewn){ROAD_LOG(Error,TEXT("ROAD missing or invalid Field/Manny.mny"));return;}
 ArmorShape=Shape;
 Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Skin->SetCollisionObjectType(ECC_PhysicsBody);
 Skin->SetCollisionResponseToAllChannels(ECR_Ignore);
 Skin->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
 Skin->SetGenerateOverlapEvents(false);
 Skin->SetSkeletalMesh(Sewn);
 Skin->SetRelativeTransform(FTransform::Identity);
 Skin->SetAnimInstanceClass(UMillMotion::StaticClass());
 Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 Skin->SetBoundsScale(2);
 for(auto* ProxyPiece:U.Mesh)if(ProxyPiece){
  ProxyPiece->SetVisibility(false);ProxyPiece->SetCastShadow(false);
 }
}

void FRoadGame::StopFall(Unit& U){
 if(!ChaosFall)return;
 auto* Skin=U.Body->GetMesh();
 Skin->SetSimulatePhysics(false);
 Skin->SetAllBodiesSimulatePhysics(false);
 Skin->SetAllBodiesPhysicsBlendWeight(0);
 Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Skin->AttachToComponent(U.Body->GetRootComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
 Skin->SetRelativeTransform(FTransform::Identity);
 for(auto* Gear:{U.Weapon,U.Off,U.Quiver}){
  if(Gear)Gear->AttachToComponent(U.Body->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
 }
 for(auto* Line:U.BowString)if(Line)Line->SetVisibility(true);
 U.Posed=false;ChaosFall=false;
}

#include "CapeMotion.inl"

void FRoadGame::DriveHero(Unit& U){
 auto* Skin=U.Body->GetMesh();
 VeilHero(U,&U==&Units[0]&&Aura==3&&Sheet.Style()==3&&!AtSea&&!Flying&&!U.Dead()&&
          U.Mode!=Strike&&U.Mode!=Lunge&&U.Mode!=Channel);
 if(U.Dead()&& &U==&Units[0]){
  if(!ChaosFall){
   ChaosFall=true;
   for(auto* Gear:{U.Weapon,U.Off,U.Quiver}){
    if(!Gear||!Gear->GetStaticMesh())continue;
    int I=Gear==U.Quiver?0:Gear==U.Off||Sheet.Style()==4?12:7;
    Gear->AttachToComponent(Skin,FAttachmentTransformRules::KeepWorldTransform,FName(Bones[I].Name));
   }
   for(auto* Line:U.BowString)if(Line)Line->SetVisibility(false);
   if(U.Arrow)U.Arrow->SetVisibility(false);
   Skin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
   Skin->SetSimulatePhysics(true);
   Skin->SetAllBodiesSimulatePhysics(true);
   Skin->SetAllBodiesPhysicsBlendWeight(1);
   Skin->SetAllPhysicsLinearVelocity(U.Push.GetClampedToMaxSize(270)+Up*61);
   Skin->WakeAllRigidBodies();
   const V Knock=Flat(U.Push).GetSafeNormal();
   Skin->AddImpulse((Knock.IsNearlyZero()?-Dir(U.Yaw):Knock)*205+Up*55,TEXT("spine_02"),true);
   ROAD_LOG(Display,TEXT("ROAD chaos bodies %d active %d"),Skin->Bodies.Num(),Skin->IsSimulatingPhysics(TEXT("pelvis")));
  }
  return;
 }
 if(ChaosFall&& &U==&Units[0])return;
 auto* Anim=Cast<UMillMotion>(Skin->GetAnimInstance());
 if(!Anim)return;
 TArray<FTransform> CS;
 CS.Init(FTransform::Identity,CountBones);
 for(int I=0;I<CountBones;++I){
  auto B=Bones[I];
  if(B.Part>=0&&U.Mesh[B.Part]){
   FTransform T=U.Mesh[B.Part]->GetRelativeTransform();
   CS[I]=FTransform(T.GetRotation(),T.TransformPosition(B.Pivot));
  }
 }
 for(int I:{1,4,9}){
  const auto& A=CS[Bones[I].Parent];const auto& B=CS[I+1];
  CS[I]=FTransform(FQuat::Slerp(A.GetRotation(),B.GetRotation(),.43),
   A.TransformPosition(Bones[I].Pivot-Bones[Bones[I].Parent].Pivot));
 }
 FoldCape(U,CS);
 Anim->ApplyPose(Manny::LocalPose(U,Sheet.Style(),CS));
 Skin->RefreshBoneTransforms();
}
