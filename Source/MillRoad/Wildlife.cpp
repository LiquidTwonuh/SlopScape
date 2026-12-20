#include "Road.h"
using namespace Road;

namespace {
constexpr int Kinds[]={66,64,67,66,64,65,67,66,64,67};
constexpr int BaseGroup=7000;
// Relative scale, distance to the rest of a small herd, flight height,
// natural takeoff frequency, vigilance and time between local birdsongs.
struct RangeProfile {
 const TCHAR* Names[4];
 float Scale[4],Gather,Height,Takeoff,Alert,Quiet;
};
const RangeProfile Habitats[]={
 {{TEXT("Meadow stag"),TEXT("Honeyback bear"),TEXT("Bellwing"),TEXT("Tideclaw")},{1,1,1,1},1,1,0,1,1},
 {{TEXT("Orchard stag"),TEXT("Cinnamon bear"),TEXT("Lantern finch"),TEXT("Redcap crab")},{1,1.05f,.95f,1},.76f,.9f,.17f,.90f,.87f},
 {{TEXT("Dune stag"),TEXT("Sandstone bear"),TEXT("Saffron swift"),TEXT("Sun claw")},{.91f,.96f,1,.93f},1.65f,1.48f,.29f,1.27f,1.21f},
 {{TEXT("Hoarfrost stag"),TEXT("Glacier bear"),TEXT("Rime jay"),TEXT("Frostclaw")},{1.12f,1.16f,1.12f,1.02f},.65f,.89f,.15f,1.06f,1.25f},
 {{TEXT("Fern stag"),TEXT("Mossback bear"),TEXT("Orchidwing"),TEXT("Reef crab")},{.91f,1,1.11f,1.06f},.87f,1.03f,.32f,.88f,.71f},
 {{TEXT("Moon stag"),TEXT("Dusk bear"),TEXT("Pearlwing"),TEXT("Prism crab")},{1.03f,1.03f,1.08f,.98f},1.26f,1.23f,.23f,1.16f,1.05f},
 {{TEXT("Ash stag"),TEXT("Coalhide bear"),TEXT("Cinder kite"),TEXT("Basalt claw")},{1.06f,1.12f,1.14f,1.09f},1.48f,1.64f,.26f,1.22f,1.2f}
};
static_assert(UE_ARRAY_COUNT(Habitats)==UE_ARRAY_COUNT(Regions));
}

bool FRoadGame::WildSpot(V& At,int Model)const{
 const V Floor=Ground(At);
 if(Model==67){
  // A narrow strip of exposed sand, above the high wash.
  if(Floor.Z<-762||Floor.Z>-552||Floor.SizeSquared2D()<19500.*19500.)return false;
 }else if(Floor.Z<(Model==66&&Region?-695:-495)||Floor.Z>(Region?15700:4400))return false;
 for(const auto& Room:Rooms){
  V Rel=Floor-Room.Floor;
  if(Rel.SizeSquared2D()<1450.*1450.&&FMath::Abs(Rel|Room.Out)<Room.Frontage+310&&FMath::Abs(Rel|(Up^Room.Out))<750)return false;
 }
 if(Floor.Y>9500&&Floor.Y<11200&&Floor.X>-3700&&Floor.X<2500)return false;
 At=Floor;
 return true;
}

void FRoadGame::WildSpawn(int Slot,V Origin){
 const int Kind=Kinds[Slot],Id=Kind-64,Group=BaseGroup+Slot;
 Unit* Existing=Units.FindByPredicate([&](const Unit& U){return U.Group==Group&&U.Wild();});
 if(Existing&&(!Existing->Body->IsHidden()||WildReturn[Region][Slot]>Time||
               (RegionAt(Existing->Level)==Region&&Existing->CD>0)))return;
 const auto& Habitat=Habitats[Region];
 bool Beach=Kind==67;
 if(Beach&&Origin.SizeSquared2D()<18000.*18000.)return;
 if(!Beach&&(AtSea||(Origin.Z<-590&&(!Region||Kind!=66))))return;
 // Save twelve fruitless sea-floor probes when the shore is out of reach.
 if(Beach&&Region&&(Origin.Z>710||(AtSea&&Ground(Origin).Z<-1850)))return;
 V Spot;
 bool Found=false;
 for(int Attempt=0;Attempt<(Beach?12:5);Attempt++){
  const float Turn=WildRand.FRandRange(-165,165);
  float Range=WildRand.FRandRange(Kind==66?790.f:Kind==65?3250.f:1600.f,Kind==66?2040.f:Kind==65?4940.f:3560.f);
  if(Beach)Range=WildRand.FRandRange(Region?945.f:520.f,Region?2900.f:2480.f);
  // Initial visits put a few animals in sight. Replenishment stays further
  // out or behind the viewer to avoid appearing in the middle of a fight.
  float Angle=Yaw+Turn;
  if(!Existing&&!Attempt)Angle=Yaw+(Slot%2?21.f:-24.f);
  const bool Arriving=!Existing||V::DistSquared2D(Existing->Feet(),Origin)>10800.*10800.;
  if(Region&&Arriving&&Attempt==0)Angle=Yaw+(Slot%2?21.f:-24.f);
  if(Existing&&(!Region||!Arriving)&&!Beach&&FMath::Abs(Turn)<57&&Range<2700)continue;
  Spot=Origin+Dir(Angle)*Range;
  if(Kind==64&&Slot!=1&&Attempt<2){
   for(const Unit& Other:Units)if(Other.ModelId==64&&!Other.Dead()&&Other.Alarm<=0&&V::DistSquared2D(Other.Feet(),Origin)<3700.*3700.){
    Spot=Other.Feet()+Dir(Turn)*WildRand.FRandRange(340,690)*Habitat.Gather;break;
   }
  }
  if(V::DistSquared2D(Spot,Origin)<490.*490.||!WildSpot(Spot,Kind))continue;
  if(Kind==65&&Spot.SizeSquared2D()<4400.*4400.)continue;
  if(Region){
   // Prefer nearby slopes and keep dangerous animals out of towns,
   // away from merchants, the mouth of the pier and waystone arrivals.
   if(!Beach&&FMath::Abs(Spot.Z-Origin.Z)>250+.58*Range)continue;
   if(Kind==65||Beach){
    const double Safe=Beach?1070.:2930.;
    bool Refuge=false;
    for(const auto& Place:Sites)if((Place.Kind==0||Place.Kind==1||Place.Kind==6)&&V::DistSquared2D(Spot,Place.At)<Safe*Safe){Refuge=true;break;}
    if(Refuge)continue;
   }
  }
  // Reject flat roofs, walls and cliffs. Test for a sea-facing shore.
  if(Beach){
   bool Tidal=false;
   for(const V& Axis:{Front,Right,-Front,-Right})if(Ground(Spot+Axis*(Region?1250.:815.)).Z<-820){Tidal=true;break;}
   if(!Tidal)continue;
  }
  if(FMath::Abs(Ground(Spot+Front*105).Z-Spot.Z)>46||FMath::Abs(Ground(Spot-Right*105).Z-Spot.Z)>46)continue;
  if(Units.ContainsByPredicate([&](const Unit& U){return !U.Dead()&&V::DistSquared2D(U.Feet(),Spot)<235.*235.;}))continue;
  Found=true;break;
 }
 if(!Found)return;
 constexpr float Radius[]={34,52,11,28},Height[]={62,70,15,28},Health[]={48,216,9,40};
 if(!Existing){
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Actor=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Spot+Up*Height[Id],FRotator::ZeroRotator,Params);
  if(!Actor)return;
  Actor->SetActorEnableCollision(false);
  Actor->GetCapsuleComponent()->SetCapsuleSize(Radius[Id],Height[Id]);
  Actor->GetCharacterMovement()->DisableMovement();Actor->GetCharacterMovement()->SetComponentTickEnabled(false);
  Actor->SetActorTickEnabled(false);
  Existing=&Units.AddDefaulted_GetRef();
  Existing->Body=Actor;Existing->ModelId=Kind;Existing->Type=1;Existing->Group=Group;
  Dress(*Existing);
  // The pose writes absolute mesh transforms. Don't also move every bone
  // as a child of the travelling capsule before the animation pass.
  for(auto* Piece:Existing->Mesh)if(Piece)Piece->SetAbsolute(true,true,true);
  for(auto* Component:Actor->GetComponents())Component->SetComponentTickEnabled(false);
 }
 Unit& U=*Existing;
 // ModelId stays in the wildlife range for combat, inventory and posing.
 // Only the visuals change when a pooled body crosses to another habitat.
 const int Coat=Region?110+(Region-1)*4+Id:Kind;
 if(U.Mesh[0]&&U.Mesh[0]->GetStaticMesh()!=Host->Parts.FindRef(Coat*32).Get()){
  for(int J=0;J<18;++J)if(U.Mesh[J]){
   if(auto* Asset=Host->Parts.FindRef(Coat*32+J).Get())U.Mesh[J]->SetStaticMesh(Asset);
  }
 }
 U.Epithet=Habitat.Names[Id];U.Level=Floors[Region]+(Kind==65?4:0);
 U.Body->SetActorLocation(Spot+Up*Height[Id],false,nullptr,ETeleportType::TeleportPhysics);
 U.Body->SetActorHiddenInGame(false);
 U.Home=U.Aim=U.WildGoal=Spot;
 // Use the existing zone floor and combatant health curve for threats.
 constexpr float PerLevel[]={1.1f,27.f,.18f,9.f};
 U.HP=U.Max=Health[Id]+(Floors[Region]-1)*PerLevel[Id];U.Yaw=WildRand.FRandRange(-175,175);
 U.TravelDir=Dir(U.Yaw);U.Push=V::ZeroVector;
 U.Phase=WildRand.FRandRange(0,6);U.WildScale=WildRand.FRandRange(.91f,1.06f)*Habitat.Scale[Id];
 U.Alarm=U.PathTime=U.PoseDebt=U.Move=U.React=U.Stun=U.Slow=U.Flash=U.Exposed=U.Poison=U.CD=U.AimBlend=U.WildPoseBlend=0;
 U.Venom=0;U.Spent=U.Posed=U.Aggro=false;U.Variant=Kind==64||Kind==66?1:0;
 U.Decision=WildRand.FRandRange(1.3f,4.f);
 U.Start(Idle,1);
}

void FRoadGame::WildSleep(Unit& U){
 if(Units.IsValidIndex(Locked) && &Units[Locked]==&U)Locked=-1;
 U.Body->SetActorHiddenInGame(true);U.Aggro=false;U.Start(Fall,.68f);U.Clock=7;U.Spent=true;
}

void FRoadGame::WildReward(int I){
 Unit& U=Units[I];
 const int Kind=U.ModelId;
 U.Aggro=false;U.CD=Kind==65?88:Kind==66?28:45;
 if(Locked==I)Locked=-1;
 // A long hunt cooldown stays in its original area after fast travel.
 if(U.Group>=BaseGroup&&U.Group<BaseGroup+int(UE_ARRAY_COUNT(Kinds)))WildReturn[RegionAt(U.Level)][U.Group-BaseGroup]=Time+U.CD;
 GuildLoot(U);
 Sound(TEXT("point"),.23f);
 if(Kind==65||Kind==67)Gain((Kind==65?80:23)+(Floors[RegionAt(U.Level)]-1)*(Kind==65?10:3));
 else Save(false);
}

void FRoadGame::WildTick(float D,bool Active){
 if(CampActive())return;
 const V Origin=Units[0].Feet();
 WildAlarmSound-=D;
 if(Active&&!Flying&&!Units[0].Dead()){
  if((WildChorus-=D)<=0){
   WildChorus=WildRand.FRandRange(3.4f,7.4f)*Habitats[Region].Quiet;
   const bool Coast=AtSea||Origin.Z<-500;
   const bool Local=Region&&!AtSea&&WildRand.FRand()<.61f;
   WildCall(Local?5+Region:Coast?5:WildRand.RandRange(0,1),.17f);
  }
  if((WildSurvey-=D)<=0){
   WildSpawn(WildCursor,Origin);
   WildCursor=(WildCursor+1)%int(UE_ARRAY_COUNT(Kinds));
   WildSurvey=Time<3?.085f:.18f;
  }
 }
 for(int I=1;I<Units.Num();I++){
  Unit& U=Units[I];if(!U.Wild())continue;
  U.CD-=D;
  if(U.Body->IsHidden())continue;
  U.Clock+=D;
  if(!Active||V::DistSquared(Origin,U.Feet())>6100.*6100.||(U.Dead()&&U.Clock>2.8)){
   WildSleep(U);continue;
  }
  if(!U.Dead()&&!Flying&&!(Trial&&Sandbox.Freeze))WildStep(I,D);
 }
}

void FRoadGame::WildStep(int I,float D){
 Unit& U=Units[I];
 const int Kind=U.ModelId;
 const bool Bird=Kind==66,Deer=Kind==64,Bear=Kind==65,Prey=Deer||Bird;
 const int HomeRegion=RegionAt(U.Level);
 const auto& Habitat=Habitats[HomeRegion];
 const V Pos=U.Feet(),Player=Units[0].Feet();
 const float Gap=V::Dist(Player,Pos);
 V Seek=Flat(Player-Pos).GetSafeNormal();
 U.Decision-=D;U.PathTime-=D;
 U.Flash=FMath::Max(0.f,U.Flash-D);U.React=FMath::Max(0.f,U.React-D*3.6f);
 U.Exposed=FMath::Max(0.f,U.Exposed-D);U.Slow=FMath::Max(0.f,U.Slow-D);
 if(U.Poison>0){
  float Previous=U.Poison;
  U.Poison=FMath::Max(0.f,U.Poison-D);
  if(FMath::CeilToInt(Previous*2)!=FMath::CeilToInt(U.Poison*2)&&!Units[0].Dead()){
   TGuardValue<bool> GuardTick(TickDamage,true);
   Hit(I,Sheet.Damage()*.08f*U.Venom,-Seek,0);
   if(U.Dead())return;
  }
  if(U.Poison<=0)U.Venom=0;
 }
 if(U.Mode==Reel){
  if(U.Clock<U.Duration){U.Move=0;return;}
  U.Start(Idle,1);
 }
 auto Call=[&](int Note){
  if(WildAlarmSound<=0&&Gap<1480){WildCall(Note,.42f*Sat(1-Gap/1700));WildAlarmSound=.45f;}
 };
 // Each bird has its own takeoff delay and landing point. An arc reaches
 // the next perch without projecting a flying animal back onto the terrain.
 if(Bird&&U.Variant==3){
  float T=Sat(1-U.Decision/2.95f);
  V At=FMath::Lerp(U.Home,U.Aim,double(T));
  At.Z+=S(PI*T)*(480+22*(U.Group%4))*Habitat.Height+42*S(4*PI*T);
  U.Body->SetActorLocation(At+Up*15,false,nullptr,ETeleportType::TeleportPhysics);
  U.Move=.74f;U.Aggro=false;U.Push=V::ZeroVector;
  if(T>=1){U.Home=U.WildGoal=U.Aim;U.Variant=1;U.Move=0;U.Decision=2;}
  return;
 }
 const bool Live=!Units[0].Dead()&&!AtSea;
 if(Prey){
  const bool Flee=U.Aggro||(Live&&Gap<AlertReach(U,(Bird?515:955)*Habitat.Alert)&&Visible(Pos+Up*U.AimHeight(),Player+Up*90));
  // Unthreatened birds make occasional calls and cross the player's view
  // on their own. Decide only at the end of a perch, never per frame.
  const bool FlyBy=HomeRegion&&Bird&&Live&&!Flee&&U.Variant==1&&U.PathTime<=0&&U.Decision<=0&&WildRand.FRand()<Habitat.Takeoff;
  if(Flee||FlyBy){
   if(Bird){
    for(int N=0;N<6;N++){
     const float Angle=FlyBy?float(Seek.Rotation().Yaw)+(U.Group%2?32:-32):float((-Seek).Rotation().Yaw);
     V Goal=Pos+Dir(Angle+WildRand.FRandRange(-74,74))*WildRand.FRandRange(1630,2360);
     if(!WildSpot(Goal,Kind)||FMath::Abs(Goal.Z-Pos.Z)>285||!Visible(Pos+Up*80,Goal+Up*170))continue;
     U.Home=Pos;U.Aim=Goal;U.Yaw=(Goal-Pos).Rotation().Yaw;
     U.Variant=3;U.Decision=2.95f;U.Aggro=false;Call(FlyBy?5+HomeRegion:3);return;
    }
   }
   if(Flee){
    if(U.Alarm<=0){
     Call(Deer?2:3);U.PathTime=0;U.Decision=0;
     // A startled stag warns the nearby herd once, with staggered breaks.
     if(Deer&&HomeRegion)for(Unit& Mate:Units){
      if(&Mate==&U||Mate.ModelId!=Kind||Mate.Dead()||Mate.Alarm>0||V::DistSquared2D(Pos,Mate.Feet())>1240.*1240.)continue;
      Mate.Alarm=WildRand.FRandRange(1.9f,2.8f);Mate.Decision=0;
     }
    }
    U.Alarm=Deer?3.2f:.8f;U.Aggro=false;
   }
  }
 }else{
  if(!Live||Gap>2050||V::DistSquared2D(Pos,U.Home)>2450.*2450.)U.Aggro=false;
  else if(!U.Aggro&&Gap<AlertReach(U,Bear?570.f:460.f)&&Visible(Pos+Up*U.AimHeight(),Player+Up*94)){
   RevealDagger(true);
   U.Aggro=true;U.CD=Bear?.62f:.2f;U.PathTime=0;
   if(Bear)Call(4);
  }
  if(U.Mode==Strike){
   U.Move=0;
   if(U.Clock<U.Impact*.56)U.Yaw=FMath::FixedTurn(U.Yaw,float(Seek.Rotation().Yaw),D*192);
   if(!U.Hit&&U.Clock>=U.Impact){
    U.Hit=true;
    if(U.Aggro&&Gap<(Bear?276:172)&&(Seek|Dir(U.Yaw))>.2&&Visible(Pos+Up*U.AimHeight(),Player+Up*92))
     Hurt((Bear?22.f:9.f)+(Floors[HomeRegion]-1)*(Bear?2.45f:1.16f),Pos,I);
   }
   if(U.Mode==Strike&&U.Clock>=U.Duration)U.Start(Idle,1);
   return;
  }
  if(U.Aggro&&U.CD<=0&&Gap<(Bear?206:130)){
   U.Start(Strike,Bear?1.23f:.82f,Bear?.62f:.36f);U.CD=Bear?2.12f:1.5f;
   U.Yaw=Seek.Rotation().Yaw;U.Variant=2;U.Move=0;U.PathTime=0;return;
  }
 }
 U.Alarm-=D;
 if(U.PathTime<=0){
  if(U.Decision<=0){
   const bool Wander=U.Variant!=0||U.Alarm>0;
   U.Variant=Wander?0:1;
   U.Decision=WildRand.FRandRange(1.2f,3.5f);
   U.TravelDir=Dir(U.Yaw+WildRand.FRandRange(-100,100));
  }
  V Heading=U.TravelDir;
  float Speed=U.Variant==0?(Bird?42:Deer?101:Bear?72:49):0;
  if(!Prey&&V::DistSquared2D(U.Home,Pos)>800.*800.){Heading=Flat(U.Home-Pos).GetSafeNormal();Speed=Bear?190:116;}
  if(U.Aggro){
   U.Variant=2;Heading=Seek;
   Speed=Gap>(Bear?152:101)?(Bear?416:258):0;
  }else if(U.Alarm>0){
   U.Variant=2;Heading=(-Seek+.34*U.TravelDir).GetSafeNormal();
   Speed=(Bird?214:812)*Sat(U.Alarm*1.6f);
  }else if(U.Variant==2){U.Variant=1;U.Decision=1.8f;Speed=0;}
  if(U.Slow>0)Speed*=.5f;
  U.PathTime=WildRand.FRandRange(.115f,.175f);
  U.WildGoal=Pos;
  if(Speed>0||U.Push.SizeSquared()>10){
   for(float Offset:{0.f,62.f,-65.f,138.f}){
    V Step=Heading.RotateAngleAxis(Offset,Up)*Speed+U.Push*.4;
    V Aim=Pos+Step*U.PathTime;
    if(!WildSpot(Aim,Kind)||FMath::Abs(Aim.Z-Pos.Z)>9+.5*Step.Size()*U.PathTime||
       !Visible(Pos+Up*U.AimHeight(),Aim+Up*U.AimHeight()))continue;
    U.WildGoal=Aim;
    if(Offset!=0&&!U.Aggro)U.TravelDir=Step.GetSafeNormal();
    break;
   }
  }
  U.Push=V::ZeroVector;
 }
 const V Delta=U.WildGoal-Pos;
 float Velocity=Delta.Size2D()/FMath::Max(.01f,U.PathTime);
 U.Move+=(Sat(Velocity/(Bird?118:Deer?720:Bear?416:258))-U.Move)*Sat(10*D);
 if(Delta.SizeSquared2D()>.04||U.Aggro){
  V Face=U.Aggro?Seek:Delta;
  U.Yaw=FMath::FixedTurn(U.Yaw,float(Face.Rotation().Yaw)+(Kind==67&&!U.Aggro?78:0),D*450);
 }
 if(!Delta.IsNearlyZero())U.Body->SetActorLocation(Pos+Delta*Sat(D/U.PathTime)+Up*U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),false,nullptr,ETeleportType::TeleportPhysics);
}
