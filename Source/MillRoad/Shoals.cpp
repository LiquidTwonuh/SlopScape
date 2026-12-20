#include "Road.h"
#include "Brook.h"
#include "UnrealClient.h"
using namespace Road;

namespace {
// Each coast has a distinct swimming pattern as well as its paint and fins.
// School spacing is angular, so the outer fish can cover a wider arc.
struct FFeedingRun {
 float Scale,Pace,Width,Spacing,Beat,Jump,Spread;
 const char* Foam;
};
constexpr FFeedingRun Runs[]={
 {1.f,1.f,.8f,.33f,6.4f,1.f,1.f,"bcf5ff"},     // Copperhill • silver trout
 {1.14f,.94f,.91f,.29f,5.3f,1.24f,1.f,"ffe7bb"}, // Emberwood • close, round turns
 {1.22f,.91f,.7f,.49f,7.8f,.93f,.92f,"fff3b2"}, // Sunscar • broad fan
 {1.1f,1.24f,.63f,.35f,6.7f,1.36f,1.08f,"d5fbff"}, // Rimewatch • fast skimming line
 {1.03f,.82f,.97f,.39f,8.1f,.81f,1.09f,"bcffde"}, // Verdant • lazy circles
 {1.18f,1.08f,.85f,.54f,5.7f,1.19f,1.f,"ffdbfa"}, // Nightglass • spreading spiral
 {1.24f,1.19f,.73f,.31f,6.1f,1.44f,1.04f,"ffd7ae"} // Cinder • dense, high leaping
};
static_assert(UE_ARRAY_COUNT(Runs)==UE_ARRAY_COUNT(Regions));
}

void FRoadGame::SwimSchools(float D,bool Active){
 // Two feeding schools and a solitary jumper. None enter the encounter list.
 constexpr int Start[]={0,5,10,11};
 auto Retire=[&](int I){
  if(!Schools[I].Live)return;
  Schools[I].Live=false;
  for(int J=Start[I];J<Start[I+1];++J)Fish[J].Body->SetActorHiddenInGame(true);
 };
 const V Pilot=Units[0].Feet();
 if(!Active||Flying||Pilot.SizeSquared2D()<22000.*22000.||Pilot.Z>500){
  for(int I=0;I<3;++I)Retire(I);
  FishReturn=FishSurvey=0;
  return;
 }
 FishReturn=FMath::Max(0.f,FishReturn-D);
 for(int I=0;I<3;++I)if(Schools[I].Live){
  const double Drift=V::DistSquared2D(Pilot,Schools[I].Center);
  if(Drift>3450.*3450.)Retire(I);
  if(Drift>24000.*24000.)FishReturn=FishSurvey=0;
 }

 // Find room in front of the traveler, then hold a world-space feeding
 // ground. Check the bed once on admission, never raycast each swimmer.
 FishSurvey-=D;
 if(FishSurvey<=0){
  FishSurvey=.38f;
  for(int I=0;I<3;++I){
   auto& Pod=Schools[I];
   if(Pod.Live)continue;
   const bool Large=I==2;
   if(Large&&FishReturn>0)continue;
   // Lead the boat at full sail so a school has time to surface before
   // sailing past it. At anchor the player can turn to watch it feed.
   const float SailSpeed=AtSea?Sat(Units[0].Aim.Size2D()/1600.f):0.f;
   const float Bearing=Yaw+(I==0?-26.f:I==1?32.f:3.f)+(Large?11*SailSpeed:8*SailSpeed*S(Time*.83f+I*3));
   for(int N=0;N<16;++N){
    const V Forward=Dir(Bearing+((N/2+1)/2)*(N%4<2?-45:45));
    const float AheadOfHull=N%2?(AtSea?1950.f:2300.f):980.f+SailSpeed*1150;
    const V At=Flat(Pilot)+Forward*(AheadOfHull+(I==1?270:0))+Up*(-800);
    bool Crowded=false;
    for(const auto& Other:Schools)if(Other.Live&&V::DistSquared2D(At,Other.Center)<735.*735.)Crowded=true;
    if(Crowded||Ground(At).Z>(Large?-1020:-884))continue;
    bool Room=true;
    for(const V& Corner:{Front,Right,-Front,-Right})if(Ground(At+Corner*458).Z>-867){Room=false;break;}
    if(!Room)continue;
    // Pin the colour at admission. Adjacent shoals may mingle at a
    // navigational border, but no visible animal changes colour there.
    const int Zone=FMath::Clamp(Region,0,int(UE_ARRAY_COUNT(Runs))-1);
    while(Fish.Num()<Start[3]){
     FActorSpawnParameters Params;
     Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
     auto* Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),At,FRotator::ZeroRotator,Params);
     if(!Body)return;
     Body->SetActorHiddenInGame(true);Body->SetActorEnableCollision(false);
     Body->GetCapsuleComponent()->SetCapsuleSize(7,12);
     Body->GetCharacterMovement()->DisableMovement();
     Body->SetActorTickEnabled(false);
     auto& Swimmer=Fish.AddDefaulted_GetRef();
     Swimmer.Body=Body;Swimmer.Type=1;Swimmer.ModelId=68;
     Swimmer.Phase=2.4f*Fish.Num();Dress(Swimmer);
     for(auto* Piece:Swimmer.Mesh)if(Piece)Piece->SetCastShadow(false);
     for(auto* Component:Body->GetComponents())Component->SetComponentTickEnabled(false);
    }
    Pod.Center=At;Pod.Heading=Forward.Rotation().Yaw;
    Pod.Coast=Zone;
    Pod.Offset=Zone?S(At.X*.0083f+At.Y*.0059f)*1.8f:0.f;
    // Avoid a fresh splash every time the next section of water streams in.
    Pod.Dive=Large?0.f:SailSpeed*FMath::Abs(S(At.Y*.0036f+I))*1.65f;
    Pod.Live=true;Pod.Age=0;
    for(int J=Start[I];J<Start[I+1];++J){
     Unit& U=Fish[J];
     U.WildScale=(Large?2.75f:1.04f+.21f*S(J*5.42f))*Runs[Zone].Scale;
     U.Hit=false;
     const int Model=Zone?139+Zone:68;
     for(int Piece=0;Piece<2;++Piece)if(U.Mesh[Piece]){
      if(auto* Skin=Host->Parts.FindRef(Model*32+Piece).Get())U.Mesh[Piece]->SetStaticMesh(Skin);
     }
    }
    break;
   }
   // A single new center per survey also staggers arrival, ripples and jumps.
   break;
  }
 }

 for(int I=0;I<3;++I){
  auto& Pod=Schools[I];
  if(!Pod.Live)continue;
  Pod.Age+=D;
  const bool Large=I==2;
  const V Along=Dir(Pod.Heading),Across=Up^Along;
  const auto& Run=Runs[Pod.Coast];
  const float Speed=(Large?1.18f:(I==1?1.04f:1.26f))*Run.Pace;
  const float Period=Large?4.4f+Run.Beat:Run.Beat+I;
  for(int J=Start[I];J<Start[I+1];++J){
   Unit& U=Fish[J];
   const int K=J-Start[I];
   // An offset column of fish peels around the turn. Its leader jumps
   // first. The response runs down the column like a wave.
   const float T=Pod.Age*Speed-Run.Spacing*K+I*2.12f+Pod.Offset+.09f*S(Pod.Age*3.1f+J);
   const float Radius=Large?340:(233+(K%2?62:-39)+17*S(J*3.76f))*Run.Spread;
   V At=Pod.Center+Along*Radius*C(T)+Across*Radius*Run.Width*S(T);
   V Course=(-Along*S(T)+Across*Run.Width*C(T)).GetSafeNormal();
   const float Distance=V::Dist2D(Pilot,At);
   const float Hull=Sheet.Skiff&&AtSea?315+65*(Sheet.Skiff-1):80;
   const float Cover=Ease((Distance-Hull)/138.f)*
    Ease((3000-Distance)/740.f)*Ease(Pod.Age/.35f);
   const float Lag=Pod.Coast==2?.074f:Pod.Coast==5?.192f:.136f;
   const float Cycle=FMath::Fmod(Pod.Age+Period-.39f-Lag*K-Pod.Dive,Period);
   const float Air=Large?1.13f:.68f;
   const float FlightT=Sat(Cycle/Air);
   const float Arc=4*FlightT*(1-FlightT);
   const float Spring=(Large?168.f:67.f+18*S(J))*Run.Jump;
   const float Show=Large?Ease((3.6f-Cycle)/1.4f)+Ease((Cycle-Period+1.1f)/.78f):1;
   const float Height=Brook::Ocean(At,Time,W->GetTimeSeconds());
   At.Z=Height+U.WildScale*(-3.2+7.5*S(3.7f*Pod.Age+J*2.7f))-132*(1-Cover*Show)+Spring*Arc*Cover;
   const bool InAir=Arc>0&&Cover>.92f;
   if(U.Hit!=InAir&&Cover>.92f){
    if(Large&&InAir)FishReturn=Period;
    V Surface=At;Surface.Z=Height+7;
    Waves.Add({Surface,0,Large?1.13f:.42f});
    const auto Foam=Ink(Run.Foam);
    for(int N=0;N<(Large?10:4);++N)
     Sparks.Add({Surface,Dir(N*137+J*71)*(Large?148:90)+Up*(106+N*17),Foam,.29f,Large?4.2f:2.5f,{}});
    if(!InAir&&Large&&Distance<1800)Sound(TEXT("water"),.24f);
   }
   U.Hit=InAir;
   const bool Hidden=At.Z<Height-U.WildScale*24;
   if(U.Body->IsHidden()!=Hidden)U.Body->SetActorHiddenInGame(Hidden);
   if(Hidden)continue;
   U.Yaw=Course.Rotation().Yaw;
   // Lift the snout before breaking the surface and follow through
   // underwater instead of snapping to horizontal on either contact.
   const float LeadIn=Ease((Cycle-Period+.17f)/.17f);
   const float Landing=1-Ease((Cycle-Air)/.22f);
   U.Aim.Z=FMath::Lerp(4*C(Pod.Age*3.7f+J*2.7f),49.f*(1-2*FlightT),Landing)+49*LeadIn;
   U.Move=InAir?.98f:.65f+.18f*C(T*3);
   U.Body->SetActorLocation(At+Up*12,false,nullptr,ETeleportType::TeleportPhysics);
   WildPose(U,D);
  }
 }
}

void FRoadGame::ShoalProof(){
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD shoal frame %d failed %s"),Frame,Why);
 };
 auto Launch=[&](){
  Travel(0);Sheet.Skiff=1;Zoom=398;Pitch=-27;Yaw=0;Snap=true;ToastTime=0;
  auto& P=Units[0];P.Yaw=Yaw;
  const V Bay=Ground(V(39700,-24300,0));
  Check(Bay.Z<-884,TEXT("bay depth"));
  P.Body->SetActorLocation(V(Bay.X,Bay.Y,-912)+Up*93,false,nullptr,ETeleportType::TeleportPhysics);
 };
 if(Frame==3){TrialBuild(6,4);Sandbox.Passive=true;Launch();}
 if(Frame==48||Frame==84||Frame==146){
  int VisibleCount=0,ActiveCount=0;
  for(const auto& Pod:Schools)if(Pod.Live)++ActiveCount;
  for(const auto& U:Fish){
   Check(U.Body&&!U.Body->GetActorEnableCollision()&&!U.Body->GetCharacterMovement()->IsComponentTickEnabled(),TEXT("isolated movement"));
   Check(!Units.ContainsByPredicate([&](const Unit& Other){return Other.Body==U.Body;}),TEXT("outside combat array"));
   if(!U.Body->IsHidden()){
    ++VisibleCount;
    Check(Ground(U.Feet()).Z<-800,TEXT("over water"));
    bool Geometry=false;
    for(auto* Piece:U.Mesh)if(Piece&&Piece->GetStaticMesh())Geometry=true;
    Check(Geometry,TEXT("visual mesh loaded"));
   }
  }
  ROAD_LOG(Display,TEXT("ROAD shoal frame %d region %d at sea %d groups %d pool %d visible %d"),Frame,Region,int(AtSea),ActiveCount,Fish.Num(),VisibleCount);
  if(Frame==84)Check(!AtSea&&ActiveCount==0&&VisibleCount==0,TEXT("land retirement"));
  else Check(AtSea&&Region==0&&ActiveCount>0&&Fish.Num()==11&&VisibleCount>0,TEXT("bay activity"));
 }
 bool JumpFrame=false;
 if(!ShoalJumpCaptured&&Fish.Num()==11&&Schools[2].Live&&Fish.Last().Hit){
  const V Place=Fish.Last().Feet();
  if(Place.Z>Brook::Ocean(Place,Time,W->GetTimeSeconds())+116&&(Dir(Yaw)|Flat(Place-Units[0].Feet()).GetSafeNormal())>.82){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shoal-Jump.png")),false,false);
   ShoalJumpCaptured=true;
   JumpFrame=true;
   ROAD_LOG(Display,TEXT("ROAD shoal jump frame %d"),Frame);
  }
 }
 if(!JumpFrame&&(Frame==50||Frame==71||Frame==146))
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Shoal-%03d.png"),Frame)),false,false);
 if(Frame==76)Travel(0);
 if(Frame==88)Launch();
 // Exercise the actual F2 sailing launches after Copperhill, then come
 // back to check that the original trout have their own meshes again.
 constexpr int Voyage=230,StopFrames=112;
 const int Leg=(Frame-Voyage)/StopFrames;
 if(Frame>=Voyage&&Leg<7){
  const int Coast=(Leg+1)%7;
  const int Step=(Frame-Voyage)%StopFrames;
  if(!Step){
   if(Leg==0)Check(ShoalJumpCaptured,TEXT("trout breach"));
   if(Coast){
    Sandbox.Harbor=Coast;LaunchShip(1);
    Zoom=398;Pitch=-25;Snap=true;ToastTime=0;
   }else Launch();
  }
  if(Step==52||Step==102){
   const bool Breach=Step==102;
   int Leaping=0;
   Check(AtSea&&Region==Coast&&Fish.Num()==11,TEXT("regional launch and fixed pool"));
   Check(Schools[0].Live&&Schools[1].Live&&Schools[2].Live,TEXT("both schools and a large fish"));
   for(const auto& Pod:Schools)Check(Pod.Coast==Coast,TEXT("native species"));
   for(const auto& U:Fish){
    for(int Piece=0;Piece<2;++Piece){
     const int Model=Coast?139+Coast:68;
     auto* Asset=Host->Parts.FindRef(Model*32+Piece).Get();
     Check(Asset&&U.Mesh[Piece]&&U.Mesh[Piece]->GetStaticMesh()==Asset,TEXT("body and fin palette"));
    }
    if(!U.Body->IsHidden()){
     Check(Ground(U.Feet()).Z<-800,TEXT("open water"));
     if(U.Hit)++Leaping;
    }
   }
   if(Breach)Check(Fish.Num()==11&&Fish.Last().Hit&&!Fish.Last().Body->IsHidden(),TEXT("regional breach"));
   else Check(Leaping>=2,TEXT("school surges"));
   ROAD_LOG(Display,TEXT("ROAD shoal trip %d zone %d age %d pool %d leaping %d"),Coast,Region,Step,Fish.Num(),Leaping);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Shoal-Coast-%d-%d.png"),Coast,Step)),false,false);
  }
 }
 if(Frame>=Voyage+7*StopFrames){
  SwimSchools(.016f,false);
  for(const auto& U:Fish)Check(U.Body->IsHidden(),TEXT("inactive retirement"));
  ROAD_LOG(Display,TEXT("ROAD shoal complete"));
  FPlatformMisc::RequestExit(false);
 }
}
