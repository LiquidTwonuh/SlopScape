#include "UnrealClient.h"

// -RoadProof -QuestProof -DragonProof at 60 Hz. Player placement and
// encounter selection are fixtures. Actor motion, attacks, loot and the
// talent buttons run through the ordinary game paths in a temporary trial.
void FRoadGame::DragonProof(){
 if(Frame<4)return;
 struct FRecord {
  int Errors=0,Seen=0,Impacts=0,Shots=0,Beat=-1;
  float FirstGap=0,Closest=0,Heading=0,Lens=60,Before=0;
  V View=V::ZeroVector,Look=V::ZeroVector,Committed=V::ZeroVector;
  bool Camera=false;
 };
 static FRecord Log;
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){++Log.Errors;ROAD_LOG(Error,TEXT("ROAD dragon failed frame=%d %s"),Frame,What);}
  return OK;
 };
 auto Shot=[&](const TCHAR* Label){
  ++Log.Shots;
  const FString File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Dragon-%s.png"),Label);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(File),false,false);
 };
 auto Pan=[&](V FocusPoint,float Angle,float Distance,float Height,float Lens){
  Log.Camera=true;Log.Look=FocusPoint;Log.Lens=Lens;
  Log.View=FocusPoint+Dir(Angle)*Distance+Up*Height;
 };
 if(Frame==4){
  Log=FRecord{};
  TrialBuild(6,0);
  Check(Trial&&!Sheet.MonkKnown()&&!Sheet.MonkStaff(),TEXT("fresh trial"));
  SetPage(Tree);Button(9600);Check(!MonkPage,TEXT("staff page gated"));SetPage(Play);
  Sandbox.Immortal=Sandbox.Freeze=true;
  FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Host,[this](UWorld* Current,ELevelTick,float){
   if(Current!=W||!Log.Camera)return;
   Host->Eye->SetActorLocationAndRotation(Log.View,(Log.Look-Log.View).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(Log.Lens);
   PC->UpdateCameraManager(0.f);
  });
 }
 constexpr int Span=524;
 const int Sequence=(Frame-4)/Span,T=(Frame-4)%Span;
 auto HUD=[&](bool On){if(auto* Hud=PC->GetHUD())Hud->bShowHUD=On;};
 auto Arrive=[&](V Point){
  auto& HeroUnit=Units[0];
  HeroUnit.Body->GetCharacterMovement()->StopMovementImmediately();
  HeroUnit.Start(Idle,1);HeroUnit.Stun=0;HeroUnit.Push=V::ZeroVector;
  HeroUnit.Body->SetActorLocation(Point+Up*(HeroUnit.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),
                                 false,nullptr,ETeleportType::TeleportPhysics);
  Snap=true;SurveyIn=0;
 };
#include "PassageProof.inl"
 if(Sequence>=2){
  if(T==0){
   Sandbox.Immortal=Sandbox.Freeze=true;
   Log.Camera=false;HUD(true);Units[0].Body->SetActorHiddenInGame(false);
   const int Staff=Sheet.Items.IndexOfByPredicate([](const Gear& G){return G.Relic==LegendId::SloppyToppy;});
   if(!Check(Staff>=0&&Sheet.MonkKnown(),TEXT("staff awarded"))){FPlatformMisc::RequestExit(false);return;}
   SetPage(Bag);PackPage=Staff/50;Button(200+Staff%50);
   Button(251);Button(4850);Button(4850);
   Check(Sheet.Items.IsValidIndex(Staff)&&Sheet.Items[Staff].Relic==LegendId::SloppyToppy,TEXT("staff protected"));
   Button(250);
   Check(Sheet.MonkStaff(),TEXT("equip staff"));
  }
  if(T==7)Shot(TEXT("StaffBag"));
  if(T==10){
   SetPage(Play);
   const int Village=Sites.IndexOfByPredicate([](const Site& S){return !S.Tier&&!S.Kind;});
   if(Village>=0)Travel(Village);
   Units[0].Yaw=Yaw=0;Pitch=-11;Snap=true;ToastTime=0;HUD(false);
  }
  if(T>=13&&T<28)Pan(Units[0].Feet()+Up*99,37,382,33,60);
  if(T==22){
   Check(Units[0].MonkMesh&&Units[0].MonkMesh->IsVisible(),TEXT("staff rendered"));
   Shot(TEXT("Staff"));
  }
  if(T==28){
   HUD(true);Log.Camera=false;SetPage(Tree);
   Check(MonkPage,TEXT("Monk page on equip"));
   Button(9600);Check(!MonkPage,TEXT("weapon arts toggle"));
  }
  if(T==32)Shot(TEXT("WeaponArts"));
  if(T==35){
   Button(9600);Check(MonkPage,TEXT("return to monk arts"));
   const int OldPoints=Sheet.Points;
   for(int J=0;J<3;J++){Button(9601+J);Check(Sheet.MonkRank(J)==1,TEXT("train staff art"));}
   Check(Sheet.Points==OldPoints-3,TEXT("talent expenditure"));
   Check(CheckMonkSave(),TEXT("staff, ranks and points survive the character archive"));
  }
  if(T==42)Shot(TEXT("MonkArts"));
  if(T==44){
   SetPage(Lab);Button(1795);
   Check(Trial&&Sheet.AshBlade()&&Menu==Play&&Sheet.Level==99,TEXT("isolated sword loadout"));
   SetPage(Lab);Button(1793);
   Check(Trial&&(Sheet.Marks&Hero::AshAccepted)&&Region==5&&DragonUse(),TEXT("adamantite trial"));
   SetPage(Lab);Button(1794);
   Check(Trial&&Sheet.MonkStaff()&&Sheet.MonkKnown()&&Menu==Play&&Sheet.Level==99,TEXT("isolated staff loadout"));
  }
  if(T==47)Shot(TEXT("MonkBar"));
  if(T==48){
   LeaveTrial();
   Check(!Trial&&!Sheet.MonkKnown()&&!Units.ContainsByPredicate([](const Unit& U){return U.DragonKind==2;}),TEXT("trial cleanup"));
   Check(Log.Shots>=12,TEXT("dragon and staff captures"));
   ROAD_LOG(Display,TEXT("ROAD dragon complete failures=%d captures=%d"),Log.Errors,Log.Shots);
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 const bool Black=Sequence!=0;
 const int SiteNo=Sites.IndexOfByPredicate([&](const Site& S){return S.Tier==6&&S.Kind==(Black?7:4);});
 if(!Check(SiteNo>=0,TEXT("boss arena"))){FPlatformMisc::RequestExit(false);return;}
 if(T==0){
  Log.Camera=false;Log.Seen=Log.Impacts=0;Log.Beat=-1;HUD(false);
  Sandbox.Immortal=Sandbox.Freeze=true;
  if(Black){
   const int Ribs=Sites.IndexOfByPredicate([](const Site& S){return S.Tier==6&&S.Kind==5;});
   if(!Check(Ribs>=0,TEXT("ribs landmark"))){FPlatformMisc::RequestExit(false);return;}
   Travel(Ribs);
   Check(!DragonUse()&&!(Sheet.Marks&Hero::ReefChart),TEXT("ribs cannot bypass Hester"));
   Travel(SiteNo);
   Check(!DragonUse()&&!(Sheet.Marks&Hero::ReefChart),TEXT("unaccepted hunt cannot summon"));
  }
  SetPage(Lab);Button(Black?1792:1791);
  Check(Trial&&Menu==Play&&Sheet.Level==99&&V::Dist2D(Units[0].Feet(),Sites[SiteNo].At)<1400,TEXT("dragon trial button"));
  ToastTime=0;
 }
 if(T==8&&Black){
  Use();
  if(!Check(Units.ContainsByPredicate([](const Unit& U){return U.DragonKind==2;}),TEXT("Furnace Reef summons obsidian dragon"))){
   FPlatformMisc::RequestExit(false);return;
  }
 }
 if(T<13||T>=507)return;
 const int BossId=Units.IndexOfByPredicate([&](const Unit& U){return U.DragonKind==(Black?2:1)&&U.SiteId==SiteNo;});
 if(!Check(BossId>0,TEXT("missing spawned dragon"))){FPlatformMisc::RequestExit(false);return;}
 auto& E=Units[BossId];
 auto& PlayerUnit=Units[0];
 const V At=E.Feet();
 if(T==13){
  Check(E.Level==(Black?99:95)&&E.Max==(Black?50000.f:26000.f),TEXT("level and health"));
  const auto* Section=E.DragonMesh?E.DragonMesh->GetProcMeshSection(0):nullptr;
  if(Check(Section&&Section->ProcVertexBuffer.Num()>5000,TEXT("sculpted mesh"))){
   const auto Dimensions=Section->SectionLocalBox.GetSize();
   Check(!Dimensions.ContainsNaN()&&Dimensions.X>800&&Dimensions.Y>980&&Dimensions.Z>390,TEXT("wings and tail"));
  }
  Check(!E.DragonMouth.ContainsNaN()&&V::Dist(E.DragonMouth,At)>230,TEXT("animated mouth"));
  Log.Heading=float((PlayerUnit.Feet()-At).Rotation().Yaw);
  // Pick a walkable approach with room for the committed landing.
  for(int J=0;J<16;J++){
   const float Angle=Log.Heading+J*22.5f;
   V Prior=At;bool Open=true;
   for(int N=1;N<=12;N++){
    const V Spot=Ground(At+Dir(Angle)*(N*98));
    if(Spot.Z< -790||FMath::Abs(Spot.Z-Prior.Z)>43){Open=false;break;}
    Prior=Spot;
   }
   if(Open&&Visible(At+Up*136,Prior+Up*87)){Log.Heading=Angle;break;}
  }
  E.Yaw=Log.Heading;
  PlayerUnit.Body->SetActorHiddenInGame(true);
  Pan(At+Up*255,Log.Heading+27,1350,162,65);
 }
 if(T==18)Shot(Black?TEXT("Obsidian"):TEXT("Red"));
 if(T==19)Pan(At+Dir(Log.Heading)*194+Up*370,Log.Heading-36,514,36,56);
 if(T==24)Shot(Black?TEXT("ObsidianFace"):TEXT("RedFace"));

 constexpr int Begins[]={27,133,247,345,427};
 constexpr int Moves[]={1,2,3,4,0};
 if(T>=27&&T<497){
  for(int J=0;J<5;++J)if(T==Begins[J]){
   Log.Beat=J;
   E.Start(Idle,1);E.DragonMove=0;E.DragonBeat=J==0?0:J==4?0:J;
   E.Aggro=true;E.CD=0;E.Push=V::ZeroVector;
   E.Body->GetCharacterMovement()->StopMovementImmediately();
   if(Black&&J==1)E.HP=E.Max*.48f;
   Sandbox.Freeze=false;Sandbox.Immortal=J!=4;
   const V Station=Ground(At+Dir(Log.Heading)*(J==0?1176:310));
   Arrive(Station);
   PlayerUnit.Yaw=Yaw=Log.Heading+180;PlayerUnit.HP=PlayerUnit.Max;Log.Before=PlayerUnit.HP;
   if(!J)Log.Closest=Log.FirstGap=V::Dist2D(At,Station);
   Pan(At+Up*246,Log.Heading+38,1370,198,67);
  }
  const int J=Log.Beat;
  const int DeltaFrames=T-Begins[J];
  if(DeltaFrames==1){
   Check(E.Mode==Strike&&E.DragonMove==Moves[J],TEXT("selected attack"));
   if(Black&&J>=1)Check(E.Variant==1,TEXT("obsidian enrage"));
   Log.Committed=E.DragonTarget;
   ROAD_LOG(Display,TEXT("ROAD dragon kind=%d move=%d duration=%.2f aggro=%d rage=%d"),
          E.DragonKind,E.DragonMove,E.DragonLength,E.Aggro,E.Variant);
  }
  if(DeltaFrames>0&&E.Mode==Strike&&E.DragonMove==Moves[J]){
   if(E.DragonPhase>.20f&&E.DragonPhase<.48f){
    Check(V::Dist2D(E.DragonTarget,Log.Committed)<.1&&!E.Hit,TEXT("committed tell"));
    Log.Seen|=1<<J;
   }
   if(E.Hit)Log.Impacts|=1<<J;
   if(!J)Log.Closest=FMath::Min(Log.Closest,float(V::Dist2D(At,PlayerUnit.Feet())));
  }
  if(J==0){
   Pan(At+Up*292,Log.Heading+63,1450,148,64);
   if(DeltaFrames==(Black?54:64))Shot(Black?TEXT("ObsidianLeap"):TEXT("RedLeap"));
  }
  if(J==1){
   Pan(At+Dir(E.Yaw)*418+Up*188,Log.Heading+67,1540,423,69);
   if(DeltaFrames==(Black?67:86))Shot(Black?TEXT("ObsidianBreath"):TEXT("RedBreath"));
  }
  if(J==2){
   Pan(At+Dir(E.Yaw)*210+Up*116,Log.Heading+33,1300,1020,68);
   if(DeltaFrames==38)Shot(Black?TEXT("ObsidianVents"):TEXT("RedVents"));
  }
  if(J==3&&DeltaFrames==35)Shot(Black?TEXT("ObsidianWings"):TEXT("RedWings"));
 }
 if(T==497){
  Check(Log.Closest<Log.FirstGap*.55f,TEXT("pounce closed distance"));
  Check(Log.Seen==31&&Log.Impacts==31,TEXT("all five tells and impacts"));
  Check(PlayerUnit.HP<Log.Before&&!PlayerUnit.Dead(),TEXT("claw damage"));
  ROAD_LOG(Display,TEXT("ROAD dragon kind=%d seen=%d hit=%d gap=%.1f to %.1f claw=%.1f"),
    E.DragonKind,Log.Seen,Log.Impacts,Log.FirstGap,Log.Closest,Log.Before-PlayerUnit.HP);
  Sandbox.Freeze=Sandbox.Immortal=true;
  Hit(BossId,1000000,Front,0);
  Check(E.Dead(),TEXT("kill through combat"));
  if(Black)Check((Sheet.Marks&Hero::ReefWon)&&Sheet.MonkKnown(),TEXT("obsidian credit"));
  else Check((Sheet.Marks&(4<<6))&&!Sheet.MonkKnown(),TEXT("red Warden credit"));
 }
}
