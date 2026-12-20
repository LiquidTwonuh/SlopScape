#pragma once
#include "CoreMinimal.h"
#include "ReferenceSkeleton.h"

namespace MillHeroRig {
// Bind space centimetres. All armor tiers share this hierarchy. The part index
// references the original bind mesh, independent of weapon or dye.
struct BoneDef { const TCHAR* Name; int Parent,Part; FVector Pivot; };
inline const BoneDef Bones[]={
 {TEXT("pelvis"),-1,1,{0,0,95}},
 {TEXT("spine_01"),0,-1,{0,0,102}},
 {TEXT("spine_02"),1,2,{0,0,108}},
 {TEXT("head"),2,3,{2.3,0,156}},
 {TEXT("clavicle_r"),2,-1,{0,8,147.8}},
 {TEXT("upperarm_r"),4,4,{0,21.1,147.8}},
 {TEXT("lowerarm_r"),5,5,{-1.5,32.5,118.4}},
 {TEXT("hand_r"),6,6,{8.2,39.4,92.6}},
 {TEXT("pauldron_r"),4,7,{0,21.1,147.8}},
 {TEXT("clavicle_l"),2,-1,{0,-8,147.8}},
 {TEXT("upperarm_l"),9,8,{0,-21.1,147.8}},
 {TEXT("lowerarm_l"),10,9,{-1.5,-32.5,118.4}},
 {TEXT("hand_l"),11,10,{8.2,-39.4,92.6}},
 {TEXT("pauldron_l"),9,11,{0,-21.1,147.8}},
 {TEXT("thigh_r"),0,12,{0,9.8,95.1}},
 {TEXT("calf_r"),14,13,{4.6,12.2,51.6}},
 {TEXT("foot_r"),15,14,{0,14,10.2}},
 {TEXT("thigh_l"),0,15,{0,-9.8,95.1}},
 {TEXT("calf_l"),17,16,{4.6,-12.2,51.6}},
 {TEXT("foot_l"),18,17,{0,-14,10.2}},
 {TEXT("mantle"),2,0,{-13,0,155}},
 {TEXT("sail_l_1"),20,-1,{-17,-22,130}},
 {TEXT("sail_c_1"),20,-1,{-17,0,130}},
 {TEXT("sail_r_1"),20,-1,{-17,22,130}},
 {TEXT("sail_l_2"),21,-1,{-21,-22,105}},
 {TEXT("sail_c_2"),22,-1,{-21,0,105}},
 {TEXT("sail_r_2"),23,-1,{-21,22,105}},
 {TEXT("sail_l_3"),24,-1,{-25,-22,80}},
 {TEXT("hem"),25,-1,{-25,0,80}},
 {TEXT("sail_r_3"),26,-1,{-25,22,80}},
 {TEXT("sail_l_4"),27,-1,{-29,-22,55}},
 {TEXT("sail_c_4"),28,-1,{-29,0,55}},
 {TEXT("sail_r_4"),29,-1,{-29,22,55}},
 {TEXT("sail_l_5"),30,-1,{-33,-22,30}},
 {TEXT("sail_c_5"),31,-1,{-33,0,30}},
 {TEXT("sail_r_5"),32,-1,{-33,22,30}}
};
inline constexpr int CountBones=UE_ARRAY_COUNT(Bones);

// The editor can prepend a floor root. The runtime always starts at pelvis.
inline void AddBones(FReferenceSkeletonModifier& Ref,int32 Offset){
 for(const auto& B:Bones){
  const FTransform Rest(B.Pivot-(B.Parent<0?FVector::ZeroVector:Bones[B.Parent].Pivot));
  Ref.Add(FMeshBoneInfo(FName(B.Name),FString(B.Name),B.Parent+Offset),Rest);
 }
}
}
