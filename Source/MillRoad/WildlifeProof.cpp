#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

// -RoadProof -WildlifeProof. Fixed steps keep behavioral checks independent
// of render speed. All actors, rig parts, rewards and guild buttons are live.
void FRoadGame::WildlifeProof(){
 if(!Proof||Frame<4)return;
 auto Check=[&](bool Ok,const TCHAR* What){
  if(!Ok)ROAD_LOG(Error,TEXT("ROAD wildlife frame %d failed %s"),Frame,What);
 };
 auto Shot=[&](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Wild-%s.png"),Name)),false,false);
 };
 auto PlacePlayer=[&](V At){
  Units[0].Body->SetActorLocation(At+Up*94,false,nullptr,ETeleportType::TeleportPhysics);
 };
 if(Frame==4){
  TrialBuild(0,0);Sandbox.Passive=true;Sandbox.Immortal=true;GuildReset();
  // Suppress normal camera updates only during the inspection sequence.
  Done=true;
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  PC->HiddenActors.AddUnique(Units[0].Body);
  Units[0].Body->GetCharacterMovement()->DisableMovement();
  WildTick(.016f,false);WildRand.Initialize(11287);
  WildChorus=600;WildSurvey=600;ToastTime=0;
  Check(Trial&&!CampActive(),TEXT("local trial"));
 }
 constexpr int Span=24;
 const int Job=(Frame-4)/Span,Step=(Frame-4)%Span;
 if(Job<4){
  constexpr int SlotsToTest[]={1,5,0,2};
  constexpr int Models[]={64,65,66,67};
  const TCHAR* NamesToTest[]={TEXT("Stag"),TEXT("Bear"),TEXT("Bellwing"),TEXT("Tideclaw")};
  const int Slot=SlotsToTest[Job],Kind=Models[Job];
  const bool Shore=Kind==67;
  auto Locate=[&](){return Units.IndexOfByPredicate([&](const Unit& U){
   return U.Group==7000+Slot&&U.ModelId==Kind&&!U.Body->IsHidden();
  });};
  if(Step==0){
   const V Origin=Ground(Shore?V(35700,-22200,0):V(6300,-3500,0));
   PlacePlayer(Origin);
   Yaw=Shore?0:29;
   Host->GrowMeadow(Origin);
   WildCursor=Slot;WildSurvey=0;WildTick(.016f,true);WildSurvey=600;
   for(int I=0;I<36&&Locate()<0;++I)WildSpawn(Slot,Origin);
   Check(Locate()>0,TEXT("seeded habitat spawn"));
   if(Locate()>0){
    Unit& E=Units[Locate()];
    ROAD_LOG(Display,TEXT("ROAD wildlife %s spawned at %s"),NamesToTest[Job],*E.Feet().ToString());
    Check(E.Wild()&&!E.Body->GetActorEnableCollision()&&E.Mesh[0]&&E.Mesh[0]->GetStaticMesh(),TEXT("wild rig"));
    if(Shore)Check(E.Feet().Z>=-763&&E.Feet().Z<=-551,TEXT("intertidal habitat"));
    Host->GrowMeadow(E.Feet());
   }
  }
  const int Id=Locate();
  if(Id<1)return;
  Unit& E=Units[Id];
  if(Step==9){
   PlacePlayer(E.Feet()+Dir(E.Yaw)*110);
   Hit(Id,1,Front,0);
   Check(E.Mode==Reel&&E.HP<E.Max&&!E.Dead(),TEXT("flinch"));
  }
  if(Step>=9&&Step<20){
   for(int N=0;N<3;N++)WildTick(1.f/30.f,true);
  }
  if(Step==18){
   if(Kind==64)Check(E.Alarm>0&&E.Variant==2&&!E.Aggro,TEXT("stag breaks away"));
   if(Kind==66)Check(E.Variant==3&&E.Feet().Z>E.Home.Z+50,TEXT("bird takes flight"));
   if(Kind==65||Shore)Check(E.Aggro&&E.Mode==Strike,TEXT("defensive windup"));
  }
  if(Step==20){
   const int Material=Shore?1:Kind==66?2:0;
   const int Before=Sheet.Forage[Material];
   Locked=Id;Hit(Id,100000,Front,0);
   Check(E.Dead()&&E.CD>0&&Locked<0,TEXT("death and target release"));
   Check(Sheet.Forage[Material]==Before&&Loot.ContainsByPredicate([&](const Drop& D){return D.Supply==10+Material;}),TEXT("physical animal drop"));
   const V OldFeet=Units[0].Feet();
   if(!Loot.IsEmpty())PlacePlayer(Loot.Last().At);
   for(int J=Loot.Num()-1;J>=0;--J)if(Loot[J].Material())Check(Pickup(J),TEXT("animal materials in reach"));
   PlacePlayer(OldFeet);
   Check(Sheet.Forage[Material]==Before+(Kind==65||Kind==66?2:1),TEXT("wildlife materials"));
   WildTick(.016f,false);
   Check(E.Body->IsHidden(),TEXT("inactive retirement"));
   WildSpawn(Slot,Units[0].Feet());
   Check(Locate()<0,TEXT("respawn cooldown"));
   return;
  }
  // Use the animal's actual pose and a clear three-quarter sightline.
  WildPose(E,Step<9?.035f:.1f);
  const float Range=Kind==66?174:Shore?230:Kind==65?530:518;
  const V Look=E.Feet()+Up*(E.AimHeight()+(Kind==64?11:0));
  V Eye;
  for(float Angle:{56.f,-58.f,91.f,-89.f,28.f,135.f}){
   Eye=Look+Dir(E.Yaw+Angle)*Range+Up*(Shore?73:Kind==66?26:48);
   if(Visible(Look,Eye)&&Ground(Eye).Z<Eye.Z-20)break;
  }
  Host->Eye->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
  Host->Eye->GetCameraComponent()->SetFieldOfView(Kind==64?48:43);
  if(Step==8)Shot(NamesToTest[Job]);
  if(Step==18&&Kind==66)Shot(TEXT("Flight"));
  return;
 }
 if(Job==4&&Step==0){
  Check(Sheet.Forage[0]==3&&Sheet.Forage[1]==1&&Sheet.Forage[2]==2&&Sheet.Cargo[4]==3,TEXT("material ledger"));
  Check(!Sheet.Kills,TEXT("no slayer progress"));
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=true;
  SetPage(Guild);Button(4003);
 }
 if(Job==4&&Step==4)Shot(TEXT("Cooking"));
 if(Job==4&&Step==6){
  const int Meals=Sheet.Cargo[6],XP=Sheet.Trades[3];
  Button(4031);Button(4050);
  Check(Sheet.Forage[0]==3&&Sheet.Cargo[6]==Meals,TEXT("no partial batch"));
  Button(4031);Button(4050);Button(4051);Button(4051);
  Check(Sheet.Forage[0]==2&&!Sheet.Forage[1]&&Sheet.Cargo[6]==Meals+2&&Sheet.Trades[3]==XP+36,TEXT("trail meals"));
  Button(4006);
 }
 if(Job==4&&Step==10)Shot(TEXT("Crafting"));
 if(Job==4&&Step==13){
  const int Silver=Sheet.Coins,XP=Sheet.Trades[6];
  Button(4052);Button(4050);
  Check(Sheet.Forage[2]==1&&Sheet.Coins==Silver+4&&Sheet.Trades[6]==XP+16&&Sheet.Forage[0]==2,TEXT("quill commission and wrong trade guard"));
  SetPage(Play);
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  Units[0].Body->GetCharacterMovement()->DisableMovement();
  TSet<uint32> Notes;
  for(int Note=6;Note<=11;++Note){
   WildCall(Note,.17f);
   const auto* Clip=Samples.Find(FString::Printf(TEXT("wild%d"),Note));
   Check(Clip&&Clip->Channels==1&&Clip->Bytes.Num()>28000&&Clip->Bytes.Num()<88200,TEXT("regional call length"));
   if(Clip)Notes.Add(FCrc::MemCrc32(Clip->Bytes.GetData(),Clip->Bytes.Num()));
  }
  Check(Notes.Num()==6,TEXT("regional calls are distinct"));
 }
 // Travel the real waystones and harbors using the ordinary spawn budget.
 // Reuse the same units including the harvested Copperhill slots above.
 if(Job>=5&&Job<=10){
  const int Biome=Job-4,BeatNo=Step%18;
  const bool Coast=Step>=18;
  if(!BeatNo){
   const auto* Place=Sites.FindByPredicate([&](const auto& Mark){
    return Mark.Tier==Biome&&Mark.Kind==(Coast?6:0);
   });
   Check(Place!=nullptr,TEXT("regional refuge or port"));
   if(!Place)return;
   Region=Biome;PlacePlayer(Place->At);WildTick(.016f,false);
   Host->GrowMeadow(Place->At);
   WildSurvey=0;WildCursor=0;WildRand.Initialize(12371+Job*137+int(Coast));
   for(int N=0;N<180;++N){Time+=1.f/30;WildTick(1.f/30,true);}
   int Live[4]={},Allocated=0;
   for(auto& E:Units)if(E.Wild()){
    ++Allocated;
    if(E.Body->IsHidden())continue;
    const int Id=E.ModelId-64;
    Live[Id]++;
    Check(!E.Dead()&&RegionAt(E.Level)==Biome&&!E.Epithet.IsEmpty(),TEXT("local wildlife rank"));
    const int Coat=110+(Biome-1)*4+Id;
    for(int J=0;J<18;++J)if(E.Mesh[J]){
     const auto* Art=Host->Parts.FindRef(Coat*32+J).Get();
     Check(Art&&E.Mesh[J]->GetStaticMesh()==Art,TEXT("pooled coat swap"));
    }
    if(E.ModelId==67)Check(E.Feet().Z>=-763&&E.Feet().Z<=-551,TEXT("dry shore"));
    WildPose(E,.10f);
   }
   Check(Allocated<=10,TEXT("bounded wildlife pool"));
   Check(Coast?Live[3]>0:(Live[0]>0&&Live[1]==1&&Live[2]>0),TEXT("waystone or harbor population"));
   ROAD_LOG(Display,TEXT("ROAD wildlife %s deer %d bear %d birds %d crabs %d pooled %d"),*Place->Name,Live[0],Live[1],Live[2],Live[3],Allocated);
  }
  const int Id=Step/6;
  const TCHAR* Labels[]={TEXT("Stag"),TEXT("Bear"),TEXT("Bird"),TEXT("Crab")};
  auto* E=Units.FindByPredicate([&](const Unit& A){
   return A.ModelId==64+Id&&!A.Body->IsHidden()&&!A.Dead();
  });
  if(!E)return;
  const float Range=Id==2?205:Id==3?240:Id==1?583:570;
  const V Look=E->Feet()+Up*((Id==0?101:E->AimHeight())*E->WildScale);
  V Eye;
  for(float Angle:{57.f,-55.f,93.f,-92.f,34.f,123.f}){
   Eye=Look+Dir(E->Yaw+Angle)*Range+Up*(Id==3?68:Id==2?28:50);
   if(Visible(Look,Eye)&&Ground(Eye).Z<Eye.Z-28)break;
  }
  Host->Eye->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
  Host->Eye->GetCameraComponent()->SetFieldOfView(Id==0?48:43);
  if(Step%6==5)Shot(*FString::Printf(TEXT("%d-%s"),Biome,Labels[Id]));
 }
 if(Job==11){
  ROAD_LOG(Display,TEXT("ROAD wildlife complete"));
  FPlatformMisc::RequestExit(false);
 }
}
