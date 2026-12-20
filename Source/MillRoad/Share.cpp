#include "Road.h"
#include "Story.h"
#include "ProceduralMeshComponent.h"
#include "WorldPaint.h"
using namespace Road;

void FRoadGame::ShareProps(int T,V Base,bool Freed){
#include "ShareProps.inl"
}

void FRoadGame::SpawnStoryLeads(){
 for(int T=0;T<7;T++){
  const int Center=Sites.IndexOfByPredicate([&](const Site& S){return S.Tier==T&&!S.Kind;});
  check(Center>=0);
  const V Origin=Sites[Center].At;
  V Place=Ground(Origin+V(615,60,0));
  // Check the speaker, the cart and the player's conversation spot.
  for(const V Offset:{V(615,60,0),V(695,220,0),V(465,320,0),V(-390,370,0),V(850,-40,0),V(-440,-330,0)}){
   const V Here=Ground(Origin+Offset),Approach=Ground(Here-Front*228),Stage=Ground(Here+V(38,245,0));
   if(V::Dist2D(Here,Hunts[T].Mentor)<510||FMath::Abs(Here.Z-Origin.Z)>140||
      FMath::Abs(Here.Z-Approach.Z)>72||FMath::Abs(Here.Z-Stage.Z)>72||
      !Visible(Here+Up*128,Approach+Up*128))continue;
   bool Clear=true;
   for(const V P:{Here,Approach,Stage})
    if(W->OverlapBlockingTestByChannel(P+Up*104,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(46,84)))Clear=false;
   if(Clear){Place=Here;break;}
  }
  Unit& SpeakerUnit=Merchants.AddDefaulted_GetRef();
  SpeakerUnit.Home=Place;SpeakerUnit.Epithet=Story::Resident(T,8);SpeakerUnit.Group=610+T;
  SpeakerUnit.ModelId=Host->Parts.Contains((41+(T+2)%4)*32+3)?41+(T+2)%4:32;
  SpeakerUnit.Type=4;SpeakerUnit.Yaw=180;
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  SpeakerUnit.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Place+Up*94,FRotator::ZeroRotator,Params);
  SpeakerUnit.Body->SetActorEnableCollision(false);
  SpeakerUnit.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
  Dress(SpeakerUnit);SpeakerUnit.Body->SetActorHiddenInGame(true);
  ShareProps(T,Place,false);ShareProps(T,Place,true);
 }
 ShareUpdate();
}

void FRoadGame::ShareUpdate(){
 for(int T=0;T<7;T++){
  const bool Free=(Sheet.Marks&(4<<T))!=0;
  for(int Mode=0;Mode<2;Mode++)if(auto* PartMesh=ShareScenes[T][Mode]){
   if(PartMesh->IsVisible()!=(Mode==int(Free)))PartMesh->SetVisibility(Mode==int(Free));
  }
 }
}
