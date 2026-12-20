#include "Road.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UnrealClient.h"
using namespace Road;

// -RoadProof -OutfitProof. Exercise the actual bag buttons and hero, with the
// same light and camera position for side-by-side comparisons of all outfits.
void FRoadGame::OutfitProof(){
 if(Frame<5)return;
 constexpr int Span=224;
 const bool MageOnly=FParse::Param(FCommandLine::Get(),TEXT("MageOnly"));
 const bool RangerOnly=FParse::Param(FCommandLine::Get(),TEXT("RangerOnly"));
 const int FamilyCount=(MageOnly||RangerOnly)?1:2;
 const int Elapsed=Frame-5,Family=Elapsed/Span;
 const bool Ranger=RangerOnly||Family==1;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD outfit failed %s frame %d"),Why,Frame);
 };
 auto Shot=[&](int Tier,const TCHAR* Angle){
  const FString File=FString::Printf(TEXT("Attire-%s%d-%s.png"),Ranger?TEXT("R"):TEXT("M"),Tier,Angle);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
 };
 auto CheckRig=[&](){
  auto& P=Units[0];auto* Skin=P.Body->GetMesh();
  Check(Skin->GetSkeletalMeshAsset()&&Skin->IsVisible()&&Skin->GetNumBones()==89+CapeBoneCount&&Skin->GetBoneIndex(TEXT("root"))==0&&Skin->GetBoneIndex(TEXT("spine_05"))>0&&
        Cast<UMillMotion>(Skin->GetAnimInstance())&&!Skin->GetBoneTransform(Skin->GetBoneIndex(TEXT("head"))).ContainsNaN(),TEXT("rig"));
  for(int I=0;I<18;++I){
   int Slot=I==3?0:(I==4||I==7||I==8||I==11?1:(I>=12?4:(I>=5?3:2)));
   int Model=ArmorLook(Slot)?49+ArmorLook(Slot):Sheet.Kit[Slot].Tier;
   auto* Expected=Host->Parts.FindRef(Model*32+I).Get();
   Check(Expected&&P.Mesh[I]&&P.Mesh[I]->GetStaticMesh()==Expected&&!P.Mesh[I]->IsVisible(),TEXT("armor part"));
  }
  const int WeaponKey=(10+Sheet.Style())*32+Sheet.Kit[5].Tier;
  Check(P.Weapon&&P.Weapon->GetStaticMesh()&&P.Weapon->GetStaticMesh()==Host->Parts.FindRef(WeaponKey).Get(),TEXT("weapon mesh"));
  const bool Bow=Sheet.Style()==4;
  auto* Hand=P.Mesh[Bow?10:6];
  const V Palm(12.1,Bow?-40.9:40.9,82.7);
  Check(Hand&&P.Weapon&&V::Dist(P.Weapon->GetComponentLocation(),
        Hand->GetComponentTransform().TransformPosition(Palm))<.2,TEXT("weapon grip"));
 };
 auto Open=[&](){
  SetPage(Bag);if(!Wardrobe)Button(7000);
  Check(Wardrobe&&Menu==Bag,TEXT("open wardrobe"));
 };
 auto Wear=[&](int Id){
  const Hero Before=Sheet;
  Button(Id);
  Check(Sheet.Items.Num()==Before.Items.Num()&&Sheet.Coins==Before.Coins&&Sheet.Damage()==Before.Damage()&&
        Sheet.Armor()==Before.Armor()&&Sheet.HP()==Before.HP(),TEXT("inventory and stats"));
  for(int I=0;I<6;++I){
   const auto& A=Before.Kit[I];const auto& B=Sheet.Kit[I];
   Check(A.Slot==B.Slot&&A.Family==B.Family&&A.Style==B.Style&&A.Tier==B.Tier&&A.Level==B.Level&&A.Quality==B.Quality&&
         A.Power==B.Power&&A.Affix==B.Affix&&A.Sigil==B.Sigil,TEXT("item changed"));
  }
 };
 const int T=Elapsed%Span;
 if(Family>=FamilyCount){
  if(T==0){
   TrialBuild(6,0);Sandbox.Passive=true;ToastTime=0;
   Open();Wear(7003);SetPage(Play);
   for(int L:Looks)Check(L==0,TEXT("clear appearance"));
   Yaw=0;Pitch=-11;Snap=true;
  }
  if(T==6){CheckRig();Shot(6,TEXT("restored"));}
  if(T==8)Attack(0);
  if(T==16){
   Check(Units[0].Mode==Lunge&&Units[0].Skill==0,TEXT("Bull Rush"));
   CheckRig();Shot(6,TEXT("rush"));
  }
  if(T==45){
   Open();Button(RangerOnly?7002:7001);Wear(7012);
   Check(Looks[0]!=0,TEXT("trial appearance"));
   LeaveTrial();
   for(int L:Looks)Check(L==0,TEXT("trial restoration"));
  }
  if(T==49){
   Check(!Trial&&Menu==Play,TEXT("return"));
   CheckRig();
   ROAD_LOG(Display,TEXT("ROAD outfit complete %d looks"),FamilyCount*7);
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(T==0){
  TrialBuild(6,Ranger?4:2);Sandbox.Passive=true;ToastTime=0;Locked=-1;
  auto& HeroUnit=Units[0];
  HeroUnit.Body->SetActorLocation(Ground(V(150,0,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  HeroUnit.Yaw=Ranger?188:220;HeroUnit.Stun=8;HeroUnit.Posed=false;
  Yaw=16;Pitch=-10;Zoom=486;Snap=true;
 }
 if(T>=4&&T<116){
  const int Tier=(T-4)/16,BeatAt=(T-4)%16;
  auto& P=Units[0];
  if(BeatAt==0){
   Open();Button(Ranger?7002:7001);Wear(7010+Tier);
   for(int L:Looks)Check(L==(Ranger?8:1)+Tier,TEXT("full set"));
  }
  if(BeatAt==5&&(Tier==0||Tier==6))Shot(Tier,TEXT("wardrobe"));
  if(BeatAt==6){
   SetPage(Play);ToastTime=0;
   if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
   Done=true;
  }
  if(BeatAt>=6&&BeatAt<=13){
   // Freeze only the play camera and world while inspecting the real rig.
   // The back view keeps the same lighting and rotates the character.
   P.Yaw=(Ranger?188:220)+(BeatAt>=10?180:0);
   if(BeatAt==6||BeatAt==10)P.Posed=false;
   Pose(P,LastDt);
   const V Aim=P.Feet()+Up*(Ranger?98:111);
   const V Eye=Aim+Dir(201)*500+Up*36;
   Host->Eye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(Ranger?45:50);
   if(BeatAt==9||BeatAt==13){
    CheckRig();Shot(Tier,BeatAt==9?TEXT("front"):TEXT("back"));
   }
  }
  if(BeatAt==14){
   Done=false;Snap=true;P.Yaw=Yaw=0;P.Posed=false;
   if(auto* Hud=PC->GetHUD())Hud->bShowHUD=true;
  }
 }
 if(T==116){Held.Add(EKeys::W);Held.Add(EKeys::LeftShift);}
 if(T==143){
  Check(Units[0].Move>.35f,TEXT("locomotion"));
  Shot(6,TEXT("play"));
 }
 if(T==152){
  Held.Reset();Input(EKeys::RightMouseButton,IE_Pressed,1);
  if(Ranger)Input(EKeys::LeftMouseButton,IE_Pressed,1);
 }
 if(T>=118&&T<=200)CheckRig();
 if(T==181){
  Check(Scope>.8f&&(!Ranger||Units[0].Mode==Draw),TEXT("aim"));
  Shot(6,TEXT("aim"));
 }
 if(T==(Ranger?186:183)){
  if(!Ranger)Input(EKeys::LeftMouseButton,IE_Pressed,1);
  Input(EKeys::LeftMouseButton,IE_Released,0);
  Input(EKeys::RightMouseButton,IE_Released,0);
 }
 if(T==199)Shot(6,TEXT("release"));
 if(T==206){
  Open();Wear(7003);
  for(int I=0;I<5;++I){
   Button(Ranger?7002:7001);Wear(7100+5*I+I);
   for(int J=0;J<5;++J)Check(Looks[J]==(J<=I?(Ranger?8:1)+J:0),TEXT("single slot"));
  }
 }
 if(T==213)Shot(6,TEXT("mixed"));
 if(T==215)SetPage(Play);
 if(T==221){
  CheckRig();
  ROAD_LOG(Display,TEXT("ROAD outfit checked %s"),Ranger?TEXT("ranger"):TEXT("mage"));
 }
}
