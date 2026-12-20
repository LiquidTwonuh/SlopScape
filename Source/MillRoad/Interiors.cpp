#include "Road.h"
#include "Components/PointLightComponent.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::ReadRooms(){
 TArray<FString> Lines;
 FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("Field/Rooms.field")));
 for(const FString& RoomLine:Lines){
  TArray<FString> Col;RoomLine.ParseIntoArray(Col,TEXT("|"));if(Col.Num()!=7)continue;
  int Tier=FCString::Atoi(*Col[6]),Role=FCString::Atoi(*Col[5]);
  if(Role<0||Role>5)continue;
  const int SiteIndex=Sites.IndexOfByPredicate([&](const Site& S){return S.Tier==Tier&&S.Kind==(Role==5?6:1);});
  if(SiteIndex<0)continue;
  V Floor(FCString::Atod(*Col[1])*100,FCString::Atod(*Col[0])*100,FCString::Atod(*Col[2])*100+32.);
  double Angle=FCString::Atod(*Col[3]);
  V Out(FMath::Sin(Angle),FMath::Cos(Angle),0);
  Rooms.Add({Floor,Out,FCString::Atof(*Col[4])*100,Role,SiteIndex});
  auto* Lamp=NewObject<UPointLightComponent>(Host);
  Host->AddInstanceComponent(Lamp);Lamp->SetMobility(EComponentMobility::Movable);
  Lamp->SetWorldLocation(Floor+Up*268+Out*21);
  Lamp->SetCastShadows(false);Lamp->SetLightColor(Role==1?Ink("ff994a"):Ink("ffda9a"));
  Lamp->SetIntensity(5400);Lamp->SetAttenuationRadius(480);Lamp->SetVolumetricScatteringIntensity(.23f);
  Lamp->MaxDrawDistance=3000;Lamp->RegisterComponent();
  if(!Role||!Host->Parts.Contains(32*32+3))continue;
  Unit& Clerk=Merchants.AddDefaulted_GetRef();
  Clerk.ModelId=40+Role;Clerk.Type=4;Clerk.SiteId=SiteIndex;
  Clerk.Home=Floor-Out*214-(Up^Out)*112;
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  Clerk.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Clerk.Home+Up*94,FRotator::ZeroRotator,Params);
  Clerk.Body->SetActorEnableCollision(false);Clerk.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
  Clerk.Yaw=Out.Rotation().Yaw;Clerk.Group=Rooms.Num()+128;
  Dress(Clerk);Clerk.Body->SetActorHiddenInGame(true);
 }
 ROAD_LOG(Display,TEXT("ROAD rooms %d"),Rooms.Num());
}
int FRoadGame::NearbyShopDesk()const{
 if(Flying||AtSea)return -1;
 V At=Units[0].Feet();
 for(int I=0;I<Rooms.Num();I++){
  const auto& R=Rooms[I];V Local=At-R.Floor;
  if(!R.Role||Local.SizeSquared2D()>370.*370.||FMath::Abs(Local.Z)>125)continue;
  if(FMath::Abs(Local|(Up^R.Out))<212&&(Local|R.Out)<192)return I;
 }
 return -1;
}

void FRoadGame::DoorProof(){
 auto Check=[](bool OK,const TCHAR* Message,int I){if(!OK)ROAD_LOG(Error,TEXT("ROAD interior %s %d"),Message,I);};
 auto Shot=[](int Id){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Door-%03d.png"),Id)),false,false);
 };
 auto Stand=[&](V Feet,V Aim){
  auto& P=Units[0];P.Body->GetCharacterMovement()->StopMovementImmediately();
  P.Body->SetActorLocation(Feet+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  P.Yaw=Yaw=Aim.Rotation().Yaw;Pitch=-9;Snap=true;Locked=-1;ToastTime=0;P.Stun=55;Held.Reset();
 };
 if(Frame==5){
  TrialBuild(1,0);Sandbox.Passive=true;Sandbox.Immortal=true;
  Check(Rooms.Num()>=30,TEXT("room count"),Rooms.Num());
  for(int I=0;I<Rooms.Num();I++){
   auto& R=Rooms[I];
   V A=R.Floor+Up*136;
   for(int Side=-1;Side<=1;Side++){
    V Start=A+(Up^R.Out)*Side*50;
    FHitResult Obstacle;
    bool Blocked=W->SweepSingleByChannel(Obstacle,Start,Start+R.Out*(R.Frontage+242),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(40,114));
    Check(!Blocked,TEXT("blocked entrance"),I);
   }
  }
 }
 if(Frame<8||Rooms.Num()<8)return;
 int J=(Frame-8)/179,T=(Frame-8)%179;
 if(J<10){
  int Id=J<8?J:J==8?Rooms.Num()/2:Rooms.Num()-1;
  const auto& R=Rooms[Id];
  if(T==0){Stand(R.Floor+R.Out*(R.Frontage+272),-R.Out);Pitch=-6;}
  if(T==7)Shot(10+J);
  if(T==49)Shot(70+J);
  if(T==9)Held.Add(EKeys::W);
  if(T==85)Held.Reset();
  if(T==91){
   V Local=Units[0].Feet()-R.Floor;
   ROAD_LOG(Display,TEXT("ROAD door %d distance %.1f height %.1f"),Id,Local|R.Out,Local.Z);
   Check(Local.Size2D()<190&&FMath::Abs(Local.Z)<22,TEXT("entry"),Id);
   Shot(30+J);
  }
  if(T==94&&R.Role){
   Use();if(Menu==Conversation)Button(9000);Check(Menu==Market&&Shop==R.Role,TEXT("shop"),Id);
   Sheet.Coins=300;Sheet.Cargo[1]=2;Sheet.Cargo[8]=0;
   if(R.Role==1){Barter(5);Check(Sheet.Cargo[8]==1,TEXT("ingot"),Id);}
   if(R.Role==2){Barter(51);Check(Sheet.Coins==291&&Sheet.Cargo[1]==4,TEXT("trade"),Id);}
  }
  if(T==97&&R.Role)Shot(50+J);
  if(T==100){SetPage(Play);Yaw=R.Out.Rotation().Yaw;Snap=true;Held.Add(EKeys::W);}
  if(T==176){Held.Reset();Check(((Units[0].Feet()-R.Floor)|R.Out)>R.Frontage+105,TEXT("exit"),Id);}
 }else{
  int Elapsed=Frame-8-1790;
  if(Elapsed==0){Stand(Ground(V(-3310,10300,0)),Front);Pitch=-11;Held.Add(EKeys::W);}
  if(Elapsed==15||Elapsed==136||Elapsed==310||Elapsed==527)Shot(100+Elapsed);
  if(Elapsed==595){
   Held.Reset();V End=Units[0].Feet();
   ROAD_LOG(Display,TEXT("ROAD grotto %.1f %.1f %.1f"),End.X,End.Y,End.Z);
   Check(End.X>1250&&End.Z< -560,TEXT("grotto"),0);
   Stand(V(100,0,4),FRotator(0,-112,0).Vector());Pitch=19;
  }
  if(Elapsed==611)Shot(800);
  if(Elapsed==624){ROAD_LOG(Display,TEXT("ROAD doors complete"));FPlatformMisc::RequestExit(false);}
 }
}
