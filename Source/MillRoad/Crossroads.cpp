#include "Road.h"
#include "ImageUtils.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Texture2D.h"
using namespace Road;

void FRoadGame::ReadWorld(){
 Host->WorldMap=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("FieldArt/Map.png"));
 TArray<FString> Lines;
 FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("Field/Atlas.field")));
 MarkedSites=Lines.Num();
 TArray<FString> Ramble;
 FFileHelper::LoadFileToStringArray(Ramble,*(FPaths::ProjectContentDir()/TEXT("Field/Wayfarers.field")));
 Lines.Append(Ramble);
 for(const FString& Line:Lines){
  TArray<FString> Col;Line.ParseIntoArray(Col,TEXT("|"));
  if(Col.Num()!=5||Sites.Num()>=256)continue;
  int Tier=FCString::Atoi(*Col[0]),Kind=FCString::Atoi(*Col[1]);
  if(Tier<0||Tier>6||Kind<0||Kind>10)continue;
  V Point=Ground(V(FCString::Atof(*Col[3])*100,FCString::Atof(*Col[2])*100,0));
  Site& Place=Sites.AddDefaulted_GetRef();
  Place.At=Point;Place.Kind=Kind;Place.Tier=Tier;Place.Name=Col[4];
  if((Kind==1||Kind==6)&&Host->Parts.Contains(32*32+3)){
   Unit& Vendor=Merchants.AddDefaulted_GetRef();
   Vendor.ModelId=32;Vendor.Type=4;Vendor.SiteId=Sites.Num()-1;
   Vendor.Home=Ground(Point+Right*148);
   FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   Vendor.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Vendor.Home+Up*94,FRotator::ZeroRotator,Params);
   Vendor.Body->SetActorEnableCollision(false);Vendor.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
   Vendor.Yaw=180;Vendor.Group=Sites.Num();
   Dress(Vendor);Vendor.Body->SetActorHiddenInGame(true);
  }
  if(Kind==3||Kind==7){
   auto* Base=Part(Host,19*32);Base->SetWorldLocation(Point);
   Place.Lid=Part(Host,21*32);Place.Lid->SetWorldLocation(Point+Up*42);
   Base->SetCullDistance(12600);Place.Lid->SetCullDistance(12600);
  }
 }
 ReadRooms();
 if(!Host->WorldMap||Sites.Num()<55){ROAD_LOG(Error,TEXT("ROAD world data missing"));}
 else ROAD_LOG(Display,TEXT("ROAD world loaded %d sites"),Sites.Num());
 Sheet.Finds[0]|=1;
}

bool FRoadGame::Discovered(int I)const{
 return Sites.IsValidIndex(I)&&I<256&&Sites[I].Kind!=RoamingSite&&(Sheet.Finds[I/64]&(uint64(1)<<(I%64)));
}
bool FRoadGame::Discover(int I){
 if(!Sites.IsValidIndex(I)||I>=256||Sites[I].Kind==RoamingSite||Discovered(I))return false;
 Sheet.Finds[I/64]|=uint64(1)<<(I%64);
 return true;
}

void FRoadGame::Travel(int Index,bool ByShip){
 if(!Sites.IsValidIndex(Index)||Units.IsEmpty())return;
 const auto& Place=Sites[Index];
 if(!Trial&&!ByShip&&(Place.Kind!=0||!Discovered(Index))){
  Destination=Destination==Index?-1:Index;SetPage(Play);
  if(Destination>=0)Notice(Place.Name,TEXT("Marked on your compass"));
  return;
 }
 if(!Trial&&Menu==Chart){
  if(RaidSite>=0||Units[0].Dead()){SetPage(Play);Notice(TEXT("Cannot travel yet"));return;}
  for(const auto& E:Units)if(E.Dummy<0&&E.Aggro&&!E.Dead()&&V::Dist(E.Feet(),Units[0].Feet())<1650){
   SetPage(Play);Notice(TEXT("In combat"),TEXT("Lose your pursuers to travel"));return;
  }
 }
 if(Place.Kind==0&&!Trial)Sheet.Refuge=Index;
 CancelTrade();WorkTarget=-1;
 auto& P=Units[0];P.Home=Place.At;
 V Spot=Place.At;
 const bool Outpost=IsPost(Index);
 if(Outpost)Spot=Ground(Place.At+Roadside[Index-CopperFirst].Axis()*2420);
 else if(Place.Kind>=2&&Place.Kind<=4)Spot=Ground(Spot-Front*1220);
 else if(Place.Kind==7)Spot=Ground(Spot-Front*440);
 if(Boat)Boat->SetVisibility(false);
 if(RaidSite>=0||HullHealth>0)CastOff();
 Flying=AtSea=false;Locked=Destination=NearSite=-1;SurveyIn=0;
 P.Body->SetActorHiddenInGame(false);P.Body->SetActorEnableCollision(true);
 auto* Move=P.Body->GetCharacterMovement();Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Walking);
 P.Body->SetActorLocation(Spot+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
 for(auto& Ally:Servants)Ally.Body->SetActorLocation(Spot+Right*180+Up*96);
 QuakeAge=10;Ripples.Reset();Waves.Reset();
 P.Start(Idle,1);P.Posed=false;P.Skill=-1;P.Push=V::ZeroVector;P.Yaw=Yaw=Outpost?(Place.At-Spot).Rotation().Yaw:3;Pitch=-11;Snap=true;
 Warnings.Reset();Shots.Reset();Storms.Reset();Edge.Reset();Sparks.Reset();ArtEchoes.Reset();SpellWake.Reset();
 SetPage(Play);Region=Place.Tier;
 if(Host->Eye){Notice(Place.Name,Regions[Region]);Save(false);}
}

void FRoadGame::StreamCamps(){
 const V Pos=Units[0].Feet();
 for(int I=0;I<Sites.Num();++I){
  Site& Place=Sites[I];const int Kind=Place.Kind,T=Place.Tier;
  if((Kind<2||Kind>4)&&Kind<7)continue;
  const double Dist=V::Dist2D(Pos,Place.At);
  const bool Local=CopperFirst>=0&&I>=CopperFirst;
  if(Local&&!Roadside[I-CopperFirst].Enabled)continue;
  const double SpawnRange=Local?5600.+Video.Range*580.:10600.+Video.Range*2400.;
  if(Place.Active&&Dist>SpawnRange+(Local?2600:4700)){
   for(int J=Units.Num()-1;J>0;--J)if(Units[J].SiteId==I){
    Units[J].Body->Destroy();
    // Swap removal preserves indices of every other active enemy.
    int Last=Units.Num()-1;
    if(Locked==J)Locked=-1;else if(Locked==Last)Locked=J;
    SweepHits.Remove(J);if(SweepHits.Remove(Last)&&Last!=J)SweepHits.Add(J);
    HammerReady.Remove(J);
    if(auto* Wait=HammerReady.Find(Last)){
     const float Remaining=*Wait;HammerReady.Remove(Last);HammerReady.Add(J,Remaining);
    }
    Units.RemoveAtSwap(J,1,EAllowShrinking::No);
   }
   Place.Active=false;
  }
  if(Place.Active||Dist>SpawnRange||Place.Refresh>Time)continue;
  Place.Active=true;
  if(Local){CopperSpawn(I);continue;}
  const bool Lord=Kind==4;
  const int Formation=(I+2*T)%4;
  const int Count=Lord||Kind==10?1:Kind>=8?2+I%2:Kind==3?6:Kind==7?2:2+Formation%3;
  for(int J=0;J<Count;++J){
   const bool Beast=!Lord&&(Kind==7||Kind==9||Kind==10||(Kind!=8&&((Formation==0&&Kind!=3)||((Formation==2||Kind==3)&&J<2))));
   int Type=Lord?3:Beast?1:2;
   int Role=Type!=2?0:J==Count-1&&Count>=3?2:(J%2);
   int Level=Lord&&T==6?95:Floors[T+1]-1;
   if(!Lord)Level=FMath::Min(Level,Floors[T]+(Kind==3?10:(I*3+J)%9));
   V Offset=Dir(I*43+J*(360.f/Count))*(Lord?0:(J==Count-1?682:340+91*(J%3)));
   if(!Lord&&Formation==1)Offset=Right*(J-Count*.5)*276+Front*(Role==2?540:0);
   const V Spot=Place.At+Offset;
   Spawn(Type,Role,Level,I+100,Spot.Y*.01,Spot.X*.01);
   Unit& E=Units.Last();E.SiteId=I;
   constexpr int Guardians[]={8,33,34,28,29,35,31};
   if(Lord){
    E.ModelId=Guardians[T];E.Epithet=Lords[T];E.HP=E.Max*=1.15f+.126f*T;
   }else if(Beast){
    E.ModelId=(T==0&&Kind==9)||T==1||T==4?26:T==2||T==6?27:9;
    E.Epithet=T==0&&Kind==9?TEXT("Tusk boar"):E.ModelId==26?TEXT("Bristleback"):E.ModelId==27?TEXT("Ironstinger"):T==3?TEXT("Snowfang"):TEXT("Gloam wolf");
   }else{
    if((T>=5||Kind==7)&&Role!=2)E.ModelId=30;
    const TCHAR* Armies[]={TEXT("Barrow"),TEXT("Orchard"),TEXT("Salt"),TEXT("Rime"),TEXT("Briar"),TEXT("Hollow"),TEXT("Ash")};
    E.Epithet=FString(Armies[T])+(Role==2?TEXT(" mystic"):Role?TEXT(" sentinel"):TEXT(" reaver"));
   }
   if(Kind==10){
    E.Epithet=Place.Name;E.HP=E.Max*=3.2f;
    if(T==0)E.ModelId=26;
   }
   if(Kind==3){E.HP=E.Max*=1.55f;E.Epithet=TEXT("Elite ")+E.Epithet;}
   // Promote the named roamer and the last stronghold defender. Keep
   // their native rigs and attack sets. Their second attacks are HuntStrike.
   if(Kind==10||Lord||(Kind==3&&J==Count-1)){
    E.Hunt=T*3+(Lord?2:Kind==3?1:0);
    E.Epithet=Hunts[T].Chiefs[E.Hunt%3];
    if(Kind==3)E.HP=E.Max*=2.65f;
    if(Kind==10)E.HP=E.Max*=1.30f;
   }
   if(E.ModelId>=0)Dress(E);
   if(Lord&&T==6)DragonStart(E,1);
   E.Phase=I*.56f+J*.75f;
  }
 }
}

void FRoadGame::Challenge(int I){
 auto& E=Units[I];int T=E.SiteId>=0?Sites[E.SiteId].Tier:0;
 const bool Final=T==6&&!(Sheet.Marks&(4<<6));
 Sheet.Marks|=4<<T;
 if(Final&&!TrackReef()&&!Sheet.Ledger[QTrack]&&!Sheet.Ledger[QStoryPin])PinHunt(false);
 ShareUpdate();
 DropSupply(7,1+T,E.Feet());
 Notice(E.Name()+TEXT(" defeated"),T<6?FString(TEXT("Next road    /    "))+Regions[T+1]:FString(TEXT("Hester waits by the Cinder Throne waystone")),4);
}

void FRoadGame::Survey(float D){
 const V Pos=Units[0].Feet();
 if(Host->Horizon)Host->Horizon->SetWorldLocation(Pos);
 if(Host->Tide){
  const V XY=Flat(Pos);
  // Snap one cell at a time. The central 39.5 m is a uniform grid,
  // so a moving player keeps sampling the same world-space wave vertices.
  V Center=XY.GridSnap(76);
  if(!Center.Equals(Host->Tide->GetComponentLocation(),.5))Host->Tide->SetWorldLocation(Center);
 }
 for(int I=Warnings.Num()-1;I>=0;--I){
  auto& Z=Warnings[I];Z.Remaining-=D;
  if(Z.Remaining>0)continue;
  const char* Dust[]={"ff9963","ffaa54","fff69c","99ecff","9eff81","c891ff","ff431c"};
  Burst(Z.P,Ink(Dust[Z.Tier]),31,590);
  if(V::Dist(Pos,Z.P)<Z.Range){
   Hurt(Z.Power,Z.P);Shake=6;
   if(Z.Tier==3)Stamina=FMath::Max(0.f,Stamina-22);
   if(Z.Tier==5)Mana=FMath::Max(0.f,Mana-18);
  }
  Sound(TEXT("club"),.24);Warnings.RemoveAtSwap(I);
 }
 for(auto& Vendor:Merchants){
  double Dist=V::DistSquared(Vendor.Home,Pos);
  if(Dist>FMath::Square(8800.+Video.Range*2900.)){
   if(!Vendor.Body->IsHidden())Vendor.Body->SetActorHiddenInGame(true);
   continue;
  }
  if(Vendor.Body->IsHidden())Vendor.Body->SetActorHiddenInGame(false);
  Vendor.Yaw=FMath::FixedTurn(Vendor.Yaw,Dist<850.*850?float((Pos-Vendor.Home).Rotation().Yaw):float(180+25*S(Time*.56+Vendor.Group)),D*115.f);
  Pose(Vendor,D);
 }
 if((SurveyIn-=D)>0)return;
 ShareUpdate();
 SurveyIn=Flying?.088f:.2f;
 StreamCamps();
 NearSite=-1;float Best=1.e8f,Closest=1.e8f;
 int Current=Region;
 for(int I=0;I<Sites.Num();++I){
  Site& Place=Sites[I];const float Range=V::Dist(Pos,Place.At);
  if(Place.Kind<8&&(CopperFirst<0||I<CopperFirst)&&Range<Best){Best=Range;Current=Place.Tier;}
  if(Place.Lid&&Range<13000){
   Place.Open=FMath::Min(Discovered(I)?1.f:0.f,Place.Open+.29f);
   FRotator Rot(118*Ease(Place.Open),0,0);
   Place.Lid->SetWorldLocationAndRotation(Place.At+Up*42+Front*30-Rot.RotateVector(Front*30),Rot);
  }
  if(Flying)continue;
  if(I==Destination&&Range<750)Destination=-1;
  if(Place.Kind==0&&Range<2300&&Discover(I)){
   Sheet.Roads|=1<<Place.Tier;Sheet.Refuge=I;Units[0].Home=Place.At;
   Gain(225+Place.Tier*225);Notice(Place.Name,TEXT("Waystone lit    /    ")+KeyText(39)+TEXT("   Travel"));Sound(TEXT("rank"));
  }
  if((Place.Kind==5||Place.Kind==1||Place.Kind==6)&&Range<1410&&Discover(I)){
   GuildGain(14,30+Place.Tier*15);
   Gain(80+86*Place.Tier);Notice(Place.Name,TEXT("Discovered    /    Exploration XP"));Sound(TEXT("point"));
  }
  if(Range<Closest&&Range<(Place.Lid?430:Place.Kind==1||Place.Kind==6?980:590)
     &&(Place.Lid?!Discovered(I):Place.Kind==1||Place.Kind==6||Place.Kind==5)){
   NearSite=I;Closest=Range;
  }
 }
 if(!Flying&&!AtSea&&!Units[0].Dead())for(int T=0;T<7;++T){
  int* Book=Sheet.Ledger;
  if((Book[QAccepted]&(1<<T))&&!(Book[QSearched]&(1<<T))&&V::DistSquared(Pos,Hunts[T].Search)<940*940){
   Book[QSearched]|=1<<T;
   Notice(Hunts[T].Title,TEXT("Surveyed    /    ")+Hunts[T].Landmark);
   Sound(TEXT("point"),.36f);Save(false);
  }
 }
 if(Region!=Current){
  Region=Current;
  if(ToastTime<=0&&!Flying)Notice(Regions[Region],FString::Printf(TEXT("Level %d - %d    /    %s"),Floors[Region],Floors[Region+1]-1,Tiers[Region]));
 }
 // Blend adjacent skies over several seconds, including across ridgelines.
 const char* Haze[]={"a5c9eb","dfac90","f8d9aa","bfdaff","8ec9bb","9286c5","e48662"};
 const char* Light[]={"ffe7c9","ffcb94","ffe3ac","deeeff","f7ffcf","d0beff","ff9967"};
 constexpr float Sun[]={6.6,5.9,6.75,4.85,5.4,2.95,4.05};
 constexpr float Fog[]={.026,.033,.024,.039,.042,.048,.042};
 if(Host->Daylight&&Host->MistLayer){
  auto* Key=Host->Daylight.Get();auto* Air=Host->MistLayer.Get();
  Key->SetLightColor(FMath::Lerp(Key->GetLightColor(),Ink(Light[Region]),.096f));
  Key->SetIntensity(FMath::Lerp(Key->Intensity,Sun[Region]+.3f*S(Time*.17),.095f));
  Air->SetFogDensity(FMath::Lerp(Air->FogDensity,Fog[Region]*(1.03f-.09f*Video.Range),.095f));
  Air->SetFogInscatteringColor(FMath::Lerp(Air->FogInscatteringLuminance,Ink(Haze[Region]),.1f));
  Air->SetWorldLocation(Up*FMath::Lerp(Air->GetComponentLocation().Z,FMath::Min(9500.,Pos.Z)-180.,.06));
 }
}
