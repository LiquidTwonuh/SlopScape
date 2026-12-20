#include "Road.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GroundPile.h"
#include "Trades.h"
#include "GuildBook.h"
#include "FieldDrops.h"
#include "UnrealClient.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "ImageCore.h"
// This large automation dispatcher runs only with -RoadProof. Optimizing
// the inlined fixtures dominates incremental builds while testing controls.
UE_DISABLE_OPTIMIZATION_SHIP
void FRoadGame::Test(){
 if(FParse::Param(FCommandLine::Get(),TEXT("IslesProof"))){IslesProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("CopperProof"))){CopperProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("CapeProof"))){CapeProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("WildlifeProof"))){WildlifeProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("TalkProof"))){TalkProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("ShoalProof"))){ShoalProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("ProgressProof"))){ProgressProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("KeysProof"))){KeysProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("DragProof"))){DragProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("OutfitProof"))){OutfitProof();return;}
 using namespace Road;
#include "TrainingProof.inl"
 auto Tap=[&](FKey K,int At,int End=0){
  if(Frame!=At&&Frame!=(End?End:At+2))return;
  FInputKeyEventArgs A;A.Key=K;A.Event=Frame==At?IE_Pressed:IE_Released;A.AmountDepressed=Frame==At?1:0;
  PC->InputKey(A);
 };
 auto Move=[&](float X,float Y,float Heading){
  auto& P=Units[0];P.Body->GetCharacterMovement()->StopMovementImmediately();
  P.Body->SetActorLocation(Ground(V(Y*100,X*100,0))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  P.Yaw=Yaw=Heading;Pitch=-9;Snap=true;Locked=-1;
 };
#include "StealthProof.inl"
#include "PoleProof.inl"
#include "SwordProof.inl"
#include "FrostProof.inl"
 auto CheckChain=[&](){
  TrialBuild(3,0);
  Stamina=12;Cool[0]=3;
  for(int I=0;I<3;I++){
   float Damage=100;bool Critical=true;
   Credited=false;ModifyHit(1,Damage,Critical);
   // Hitting multiple targets with one attack still earns a single link.
   ChainTick(.2f);ModifyHit(1,Damage,Critical);
  }
  bool Valid=Chain==3&&Stamina==20&&Cool[0]>2&&Cool[0]<3&&Frenzy<=0&&Ripples.IsEmpty();
  ChainTick(1.6f);
  Valid&=Chain==0;
  TrialBuild(3,1);Cool[0]=3;OnParry();
  Valid&=Counter>0&&Cool[0]==3;
  TrialBuild(3,2);Units[1].Slow=2;Mana=45;
  float Damage=100;bool Critical=true;
  ModifyHit(1,Damage,Critical);
  Valid&=Units[1].Slow==2&&Mana==45&&Ripples.IsEmpty();
  if(!Valid)ROAD_LOG(Error,TEXT("ROAD chain failed"));
  else ROAD_LOG(Display,TEXT("ROAD chain complete"));
  Button(450);
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("ChainProof"))){
  if(Frame==5){CheckChain();FPlatformMisc::RequestExit(false);}
  return;
 }
#include "SmithyProof.inl"
#include "DashProof.inl"
#include "AnvilProof.inl"
#include "SunbreakProof.inl"
#include "PursuitProof.inl"
#include "RateProof.inl"
#include "SpoilsProof.inl"
#include "LegendProof.inl"
#include "NamesProof.inl"
#include "PursuitReel.inl"
#include "FlintProof.inl"
#include "XPProof.inl"
#include "StepsProof.inl"
#include "TravelAimProof.inl"
#include "HudProof.inl"
#include "VesselProof.inl"
#include "MonkReel.inl"
#include "MaceProof.inl"
#include "SwingProof.inl"
#include "BladeReel.inl"
#include "ArcanaProof.inl"
#include "ArcaneReel.inl"
#include "FitProof.inl"
#include "StrideProof.inl"
 if(FParse::Param(FCommandLine::Get(),TEXT("PathsProof"))){PathsProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("QuestProof"))){QuestProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("CampMenuProof"))){TitleProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("CampHostProof"))||FParse::Param(FCommandLine::Get(),TEXT("CampGuestProof"))){CampProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("SkinProof"))){SkinProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("GuildProof"))){GuildProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LedgerProof"))){LedgerProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("AuraProof"))){
  auto Check=[](bool OK,const TCHAR* What){
   if(!OK)ROAD_LOG(Error,TEXT("ROAD aura failed %s"),What);
  };
  static FQuat FirstSpin;
  static UProceduralMeshComponent* FirstHammer=nullptr;
  if(Frame==5){
   TrialBuild(6,5);Move(0,2,0);Sandbox.Passive=true;ToastTime=0;
   Units[0].HP*=.45f;
   Mana=3;ToggleAura();Check(Aura<0&&Mana==3,TEXT("cost"));Mana=100;
   BindKey(11,EKeys::One);Check(ConflictKey==0,TEXT("warn"));KeyButton(8062);Check(BarKeys[0]==EKeys::V&&BarKeys[11]==EKeys::One,TEXT("swap"));
   LoadKeys(true);
  }
  if(Frame==12){
   auto& E=Units[1];E.Max=E.HP=50000;
   E.Body->SetActorLocation(Units[0].Body->GetActorLocation()+Front*155,false,nullptr,ETeleportType::TeleportPhysics);
  }
  Tap(EKeys::V,13);
  if(Frame==27){
   Check(Aura==5&&Units[1].HP<50000&&HammerReady.Contains(1),TEXT("hammer contact"));
   for(int Arm=0;Arm<3;Arm++){
    const auto* ArmMesh=HammerMeshes[Arm];
    Check(ArmMesh&&ArmMesh->IsVisible()&&ArmMesh->GetNumSections()==1,TEXT("three solid hammers"));
    Check(ArmMesh&&ArmMesh->GetComponentLocation().Equals(HammerHead(Arm),4),TEXT("hammer head follows contact"));
   }
   FirstHammer=HammerMeshes[0];if(FirstHammer)FirstSpin=FirstHammer->GetComponentQuat();
   Units[1].Body->SetActorLocation(Units[1].Home,false,nullptr,ETeleportType::TeleportPhysics);
   ToastTime=0;
  }
  if(Frame==40){Yaw=161;Pitch=-14;Zoom=515;Snap=true;}
  if(Frame==65)Check(FirstHammer&&FMath::Abs(FirstHammer->GetComponentQuat().GetAxisZ().Z-FirstSpin.GetAxisZ().Z)>.2,TEXT("haft rotates independently of orbit"));
  if(Frame==82){Yaw=0;Pitch=-35;Zoom=680;Snap=true;}
  Tap(EKeys::Two,90);
  if(Frame==128)Check(InSeal(51)&&Units[0].HP>.45f*Units[0].Max,TEXT("consecrate"));
  Tap(EKeys::Seven,142);
  if(Frame==188){
   Check(InSeal(56)&&Units[0].Barrier>0,TEXT("sanctuary"));
   Move(0,9,180);Check(!InSeal(56)&&!InSeal(51),TEXT("world anchored"));
   Pitch=-27;
  }
  Tap(EKeys::Four,200);Tap(EKeys::LeftMouseButton,219);
  if(Frame==252)Check(Storms.ContainsByPredicate([](const Weather& F){return F.Seal==53;}),TEXT("sunfall"));
  Tap(EKeys::V,263);
  if(Frame==270){
   Check(Aura<0,TEXT("release"));SetPage(Tree);
   for(auto* ArmMesh:HammerMeshes)Check(ArmMesh&&!ArmMesh->IsVisible(),TEXT("dismiss hides all hammers"));
  }
  if(Frame==273){
   Mana=100;Button(542);Button(534);
   Check(Aura<0&&Mana==100,TEXT("preview cannot activate a different weapon aura"));
   Button(545);Mana=3;Button(534);
   Check(Aura<0&&Mana==3,TEXT("book respects mana"));Mana=100;
  }
  if(Frame==275){
   for(auto& HitBox:Buttons)if(HitBox.Code==534){Cursor=HitBox.Bounds.GetCenter();break;}
   Input(EKeys::LeftMouseButton,IE_Pressed,1);Input(EKeys::LeftMouseButton,IE_Released,0);
   Check(Aura==5&&Mana==90&&CaptureKey<0&&HammerMeshes[0]==FirstHammer,TEXT("book summons without rebind or reallocation"));
  }
  if(Frame==282){
   Button(534);Check(Aura<0&&Mana==90,TEXT("book dismissal"));
   Button(511);Check(CaptureKey==11,TEXT("aura key still rebinds"));KeyButton(8063);
  }
  if(Frame==286)SetPage(Play);
  if(Frame==292){
   for(int I=0;I<7;++I){
    TrialBuild(6,I);Check(Aura<0&&Storms.IsEmpty(),TEXT("change gear"));
    ToggleAura();Check(Aura==I&&Mana==90,TEXT("toggle"));
    AuraTick(.016f);Check(Aura==I,TEXT("maintain"));
   }
   ROAD_LOG(Display,TEXT("ROAD aura complete"));FPlatformMisc::RequestExit(false);
  }
  for(int N:{34,54,77,128,185,246,272,279})if(Frame==N)
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Aura-%03d.png"),N)),false,false);
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("MeadowProof"))){
  // Both sides of the old village seam, all seven regions, return to spawn.
  const V Tour[]={{136,-52,0},{-21,124,11},{-23,171,-14},{-137,12,165},
    {-844,-174,80},{-421,-1003,-115},{1219,-842,163},{1367,211,-33},
    {1189,1027,-120},{-678,1286,-20},{-190,14,111},{0,2,0},
    {168,822,-95},{-1234,-1927,-79},{1192,330,151},{-149,-79,197}};
  if(Frame==4){TrialBuild(6,2);Sandbox.Passive=true;ToastTime=0;}
  if(Frame>=5){
   int I=(Frame-5)/72;
   if(I>=UE_ARRAY_COUNT(Tour)){
    ROAD_LOG(Display,TEXT("ROAD meadow complete"));
    FPlatformMisc::RequestExit(false);return;
   }
   if((Frame-5)%72==0){Move(Tour[I].X,Tour[I].Y,Tour[I].Z);Pitch=-12;Zoom=435;}
   if((Frame-5)%72==68)
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Leaf-%03d.png"),I)),false,false);
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("MeadowPerf"))){
  static double Last=0;
  static TArray<double> Times;
  if(Frame==4){TrialBuild(6,2);Sandbox.Passive=true;}
  if(Frame>=5)Move(-24+9*FMath::Sin(Frame*.009),101+Frame*.185,0);
  const double Now=FPlatformTime::Seconds();
  if(Frame>100)Times.Add(1000*(Now-Last));
  Last=Now;
  if(Frame==1000){
   Times.Sort();
   ROAD_LOG(Display,TEXT("ROAD meadow travel median %.2f ms p95 %.2f ms p99 %.2f ms"),Times[450],Times[854],Times[890]);
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("DetailProof"))){
  if(Frame==4){TrialBuild(6,2);Move(0,2,0);ToastTime=0;Sandbox.Passive=true;}
  if(Frame==28){SetPage(Options);Button(53);}
  if(Frame==36){for(int N=14;N<20;N++)Button(101+2*N);Button(900);}
  if(Frame==41){
   if(Video.Range||Video.Mist||Video.Texture||Video.Sea||Video.Grass||Video.Breeze)ROAD_LOG(Error,TEXT("ROAD detail low failed"));
   SetPage(Options);Button(53);
  }
  if(Frame==58){for(int N=14;N<20;N++)Button(100+2*N);Button(900);}
  if(Frame==61){
   if(Video.Range!=3||Video.Sea!=3||Video.Mist!=3||Video.Grass!=3||Video.Texture!=3||!Video.Breeze)ROAD_LOG(Error,TEXT("ROAD detail restore failed"));
   SetPage(Play);Move(0,2,0);
  }
  if(Frame==95&&Rooms.Num()>3){
   const auto& R=Rooms[3];auto& U=Units[0];
   U.Body->SetActorLocation(R.Floor+R.Out*(R.Frontage+471)+Up*96,false,nullptr,ETeleportType::TeleportPhysics);
   U.Yaw=Yaw=(-R.Out).Rotation().Yaw;Pitch=3;Zoom=440;Snap=true;
  }
  if((Frame==137||Frame==178||Frame==216)&&Rooms.Num()>0){
   const auto& R=Rooms[0];auto& U=Units[0];V Side=(R.Out^Up);
   // The next shop is angled across this alley. Stay a capsule radius
   // away from its shutters and verify the test position is walkable.
   V Stand=R.Floor+Side*(Frame==137?675:Frame==178?770:605)+R.Out*(Frame==216?-136:0)+Up*97;
   if(W->OverlapBlockingTestByChannel(Stand,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(40,85)))
    ROAD_LOG(Error,TEXT("ROAD detail obstructed wall fixture %d"),Frame);
   U.Body->SetActorLocation(Stand,false,nullptr,ETeleportType::TeleportPhysics);
   U.Yaw=Yaw=(-Side).Rotation().Yaw;Pitch=11;Zoom=472;Snap=true;
  }
  for(int N:{30,48,88,125,169,204,249})if(Frame==N)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Detail-%03d.png"),Frame)),false,false);
  if(Frame==254){ROAD_LOG(Display,TEXT("ROAD detail complete"));FPlatformMisc::RequestExit(false);}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("DoorProof"))){DoorProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LabProof"))){LabProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("CasterProof"))){
  auto Shot=[&](){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Caster-%03d.png"),Frame)),false,false);
  };
  if(Frame==6||Frame==354){
   int Style=Frame==6?2:6;
   TrialBuild(6,Style);Move(0,1,1);Pitch=-6;ToastTime=0;Units[0].Stun=40;
   ROAD_LOG(Display,TEXT("ROAD caster kit %s"),*Sheet.Kit[5].Title());
  }
  Tap(EKeys::RightMouseButton,36,298);Tap(EKeys::RightMouseButton,375,438);
  if(Frame==91||Frame==107){Yaw=Frame==91?91:-111;Snap=true;}
  if(Frame==92||Frame==108){Yaw=1;Snap=true;}
  if(Frame>=123&&Frame<143)Yaw+=1.7f;
  Tap(EKeys::D,128,173);
  if(Frame==160&&FMath::Abs(FMath::FindDeltaAngleDegrees(Units[0].Yaw,Yaw))>3)
   ROAD_LOG(Error,TEXT("ROAD staff aim broke during strafe"));
  if(Frame==183){Yaw=1;Pitch=-23;}
  if(Frame==205)Pitch=-6;
  Tap(EKeys::LeftMouseButton,225);
  for(int Id:{84,212,287,425}){
   if(Frame!=Id)continue;
   auto& P=Units[0];
   V Delta=Host->Eye->GetActorLocation()-P.Feet();
   const float Side=Delta|Dir(Yaw+90);
   const float Lift=Delta.Z+CameraRange*S(FMath::DegreesToRadians(Pitch));
   ROAD_LOG(Display,TEXT("ROAD aim %d side %.0f high %.0f"),Frame,Side,Lift);
   if(Side<83||Lift<171||Scope<.98f)ROAD_LOG(Error,TEXT("ROAD caster framing failed"));
  }
  if(Frame==346&&(Scope>.01f||FMath::Abs(CameraRange-Zoom)>2))ROAD_LOG(Error,TEXT("ROAD zoom release failed"));
  for(int Id:{30,84,91,107,160,203,212,239,287,346,425})if(Frame==Id)Shot();
  if(Frame==447){TrialBuild(6,5);ROAD_LOG(Display,TEXT("ROAD caster kit %s"),*Sheet.Kit[5].Title());}
  if(Frame==455){ROAD_LOG(Display,TEXT("ROAD caster complete"));FPlatformMisc::RequestExit(false);}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("HearthProof"))){HearthProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("WorldProof"))){WorldProof();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("VillageProof"))){
  auto& HeroUnit=Units[0];
  if(Frame==6){TrialBuild(6,0);Move(1.75,15,0);Pitch=-15;Zoom=560;ToastTime=0;HeroUnit.Stun=120;}
  Tap(EKeys::W,49,249);
  if(Frame==131&&Wet)ROAD_LOG(Error,TEXT("ROAD water above bridge"));
  if(Frame==246){
   ROAD_LOG(Display,TEXT("ROAD bridge end %.1f"),HeroUnit.Feet().X);
   if(HeroUnit.Feet().X<3020)ROAD_LOG(Error,TEXT("ROAD blocked crossing"));
  }
  if(Frame==258){Move(-11,27,147);Pitch=-15;Zoom=470;}
  if(Frame==307){Move(6.5,24.7,80);Pitch=-10;Zoom=386;}
  if(Frame==343&&(!Wet||Waves.IsEmpty()))ROAD_LOG(Error,TEXT("ROAD failed to wade"));
  if(Frame==355){Move(2,35,-23);Pitch=-19;Zoom=520;Swap(Sheet.Order[0][1],Sheet.Order[0][9]);}
  Tap(EKeys::Zero,375,492);
  const bool TurnShots=Frame>=375&&Frame<=515&&FParse::Param(FCommandLine::Get(),TEXT("TurnShots"));
  if(Frame>=375&&Frame<=515&&(TurnShots||FParse::Param(FCommandLine::Get(),TEXT("TurnTrace")))){
   const bool Active=HeroUnit.Mode==Strike&&HeroUnit.Skill==1;
   const double Heading=(HeroUnit.Body->GetActorQuat()*CapeBasis).Rotator().Yaw;
   ROAD_LOG(Display,TEXT("ROAD turn %d %d %.5f %.5f %.5f %.4f %d %.2f"),
          Frame,int(Active),SpinTime,SpinExit,SpinPeriod,Heading,Beats,Mana);
   if(TurnShots){
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
      FPaths::ProjectSavedDir()/FString::Printf(TEXT("Turns/F%04d.png"),Frame-375)),false,false);
   }
  }
  if(Frame==471){
   ROAD_LOG(Display,TEXT("ROAD cyclone beats %d mana %.1f"),Beats,Mana);
   if(HeroUnit.Mode!=Strike||Beats<3||Mana>=80)ROAD_LOG(Error,TEXT("ROAD failed held spin"));
  }
  if(Frame==516&&HeroUnit.Mode!=Idle)ROAD_LOG(Error,TEXT("ROAD spin did not stop"));
  Tap(EKeys::Eight,529);
  if(Frame==568&&(QuakeVeins.IsEmpty()||QuakeAge>1))ROAD_LOG(Error,TEXT("ROAD missing fault"));
  if(Frame==628){
   Gear NewItem=Sheet.Kit[0];NewItem.Tier=5;NewItem.Power+=14;NewItem.Affix=3;NewItem.Quality=3;
   Selected=Sheet.Items.Add(NewItem);SetPage(Bag);
  }
  if(Frame==663){Button(250);Button(253);}
  if(Frame==694){
   SetPage(Play);TrialBuild(6,2);Frenzy=3;HeroUnit.Stun=10;Move(1,32,1);ToastTime=0;
   Attack(0);if(BoltLock<.60f)ROAD_LOG(Error,TEXT("ROAD too little recovery"));
  }
  if(Frame==719){Attack(1);if(Cool[1]>0||HeroUnit.Skill==1)ROAD_LOG(Error,TEXT("ROAD bolts bypass recovery"));}
  if(Frame==764){Attack(1);if(Cool[1]<=0)ROAD_LOG(Error,TEXT("ROAD bolt stuck after recovery"));}
  if(Frame==774){Move(-6,31,124);Pitch=-14;Zoom=604;}
  for(int I:{41,127,230,296,337,405,463,546,561,570,594,650,682,803})if(Frame==I&&!TurnShots){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Mill-%03d.png"),Frame)),false,false);
  }
  if(Frame==828){ROAD_LOG(Display,TEXT("ROAD village complete"));FPlatformMisc::RequestExit(false);}
  return;
 }
 // Measure real frame intervals, never the fixed simulation delta.
 if(FParse::Param(FCommandLine::Get(),TEXT("RoadPerf"))){
  static TArray<double> Intervals;
  static int Close=0,Miss=0;
  static double Last=0;
  double Now=FPlatformTime::Seconds();
  if(Frame>150&&Frame<=1050){
   Intervals.Add((Now-Last)*1000);
   for(int I=1;I<Units.Num();I++){
    const auto& Mob=Units[I];
    if(!Mob.Dead()&&V::Dist(Mob.Feet(),Units[0].Feet())<=1050){
     ++Close;
     if(Mob.LastPosedFrame!=Frame-1)++Miss;
    }
   }
  }
  Last=Now;
  if(Frame==4){TrialBuild(6,2);Move(1,6,12);Pitch=-10;Zoom=400;}
  if(Frame==450)Move(-65,60,0);
  if(Frame==750)Move(-62,-45,0);
  for(int Start:{172,480,780}){
   Tap(EKeys::Four,Start);Tap(EKeys::LeftMouseButton,Start+15);
   Tap(EKeys::Six,Start+60);Tap(EKeys::LeftMouseButton,Start+75);
  }
  if(Frame==1051){
   Intervals.Sort();int X,Y;PC->GetViewportSize(X,Y);
   ROAD_LOG(Display,TEXT("ROAD perf %dx%d samples %d median %.2f ms p95 %.2f ms near %d missed %d"),X,Y,Intervals.Num(),Intervals[450],Intervals[854],Close,Miss);
   if(!Close||Miss)ROAD_LOG(Error,TEXT("ROAD nearby animation check failed"));
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 // Optional silent review capture. Write a single MJPEG stream of the actual
 // viewport, one frame per two fixed 60 Hz updates. No desktop or audio capture.
 const bool SpellProof=FParse::Param(FCommandLine::Get(),TEXT("MagicProof"));
 const bool ShieldProof=FParse::Param(FCommandLine::Get(),TEXT("GuardReel"));
 if(ShieldProof||SpellProof||FParse::Param(FCommandLine::Get(),TEXT("MotionReel"))){
  static TUniquePtr<FArchive> Movie;
  static FDelegateHandle Grab;
  if(Frame==1){
   const FString File=FPaths::ProjectSavedDir()/(ShieldProof?TEXT("Automation/Guard.mjpg"):SpellProof?TEXT("Automation/Spells.mjpg"):TEXT("Automation/Movement.mjpg"));
   IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
   Movie.Reset(IFileManager::Get().CreateFileWriter(*File));
   Grab=UGameViewportClient::OnScreenshotCaptured().AddLambda(
    [](int32 Width,int32 Height,const TArray<FColor>& Pixels){
     TArray64<uint8> JPG;
     if(Movie&&FImageUtils::CompressImage(JPG,TEXT("jpg"),FImageView(Pixels.GetData(),Width,Height),91))
      Movie->Serialize(JPG.GetData(),JPG.Num());
    });
   Zoom=322;
  }

  if(ShieldProof){
   auto& PlayerUnit=Units[0];
   if(Frame==4||Frame==360){
    TrialBuild(6,Frame==4?5:1);Move(0,2,0);ToastTime=0;Sandbox.Passive=true;
   }
   if(Frame<=125){
    Zoom=425;Pitch=-12;Yaw=86+81*Ease((Frame-30)/84.f);
   }
   if(Frame==126){Yaw=0;Zoom=483;Pitch=-12;Snap=true;}
   Tap(EKeys::V,130);
   Tap(EKeys::W,145,205);
   Tap(EKeys::Two,209);
   Tap(EKeys::Seven,267);
   if(Frame==223){Zoom=646;Pitch=-29;}
   if(Frame==285)Yaw=120;
   Tap(EKeys::V,339);
   if(Frame>=360&&Frame<442){Zoom=423;Pitch=-11;Yaw=141-59*Ease((Frame-365)/71.f);}
   if(Frame==442){Yaw=0;Snap=true;Zoom=426;}
   Tap(EKeys::RightMouseButton,443,502);
   // Orbit the test camera relative to a fixed guard, outside normal aim.
   if(Frame>=443&&Frame<502){
    Yaw=92+53*Ease((Frame-446)/49.f);
    PlayerUnit.Yaw=-825.f/60.f;
    if(Frame==443)Snap=true;
   }
   if(Frame==502){Yaw=0;Snap=true;}
   Tap(EKeys::LeftMouseButton,513);
   if(Frame==565){Yaw=133;Pitch=-26;Zoom=523;PlayerUnit.Stun=0;Hurt(100000,PlayerUnit.Feet()+Front*130,1);}
   if(Frame==615&&!PlayerUnit.Dead())ROAD_LOG(Error,TEXT("ROAD expected collapse"));
   if(Frame==722&&PlayerUnit.Dead())ROAD_LOG(Error,TEXT("ROAD expected recovery"));
   if(PlayerUnit.Off&&PlayerUnit.Off->GetComponentTransform().ContainsNaN())
    ROAD_LOG(Error,TEXT("ROAD invalid shield transform"));
  }else if(SpellProof){
   constexpr int Start[]={2,86,170,254,402,550,698,810,884,958,1032};
   for(int K=0;K<10;++K){
    int F=Frame-Start[K];
    if(F<0||Frame>=Start[K+1])continue;
    auto& HeroUnit=Units[0];
    if(F==0){
     TrialBuild(6,2);Move(0,2,2);
     ToastTime=0;HeroUnit.Stun=9;Pitch=K==6?-6:-12;Zoom=K>=3?566:464;
    }
    if(F==12){
     Attack(K);
     Target=Ground(HeroUnit.Feet()+Dir(HeroUnit.Yaw)*(K>=3?1050:1360));
     ROAD_LOG(Display,TEXT("ROAD magic %d skill %d duration %.3f"),K,HeroUnit.Skill,HeroUnit.Duration);
     if(HeroUnit.Skill!=K||Mana>=100)ROAD_LOG(Error,TEXT("ROAD magic missing %d"),K);
    }
    if(F>=12){
     const float Pan=Ease((F-12.f)/34.f);
     Yaw=2+(K%2?1.f:-1.f)*(K>=7?21:K<=2?14:12)*Pan;
    }
   }
  }else{
  if(Frame<93){Yaw=FMath::Lerp(148.f,4.f,Ease((Frame-18.f)/74));Pitch=-4;Zoom=320+104*Ease((Frame-26.f)/72);}
  Tap(EKeys::W,88,174);Tap(EKeys::LeftShift,101,165);
  Tap(EKeys::LeftShift,156);Tap(EKeys::MiddleMouseButton,156);Tap(EKeys::LeftMouseButton,164);Tap(EKeys::LeftMouseButton,195);
  Tap(EKeys::One,228);Tap(EKeys::LeftControl,270);
  if(Frame==165){Move(1.75,15,0);Pitch=-11;Zoom=535;Units[0].Stun=30;}
  if(Frame==272){Move(-11,27,135);Pitch=-13;Zoom=494;}
  if(Frame==310){TrialBuild(6,0);Move(-65,60.5,6);Pitch=-8;ToastTime=0;Zoom=442;}
  Tap(EKeys::LeftShift,316);Tap(EKeys::MiddleMouseButton,316);Tap(EKeys::One,327);Tap(EKeys::Two,362,419);Tap(EKeys::Eight,438);
  if(Frame==480){TrialBuild(6,2);Move(0,2,12);ToastTime=0;Pitch=-10;Zoom=385;}
  Tap(EKeys::Four,505);Tap(EKeys::LeftMouseButton,526);
  Tap(EKeys::Six,579);Tap(EKeys::LeftMouseButton,596);
  if(Frame==670){TrialBuild(6,4);Move(-65,53,1);Pitch=-4;ToastTime=0;Zoom=427;}
  Tap(EKeys::RightMouseButton,694,803);Tap(EKeys::LeftMouseButton,706,761);
  Tap(EKeys::LeftMouseButton,778,824);
  if(Frame==846){TrialBuild(2,3);Move(-65,60,7);ToastTime=0;Zoom=389;}
  Tap(EKeys::LeftShift,854);Tap(EKeys::MiddleMouseButton,854);Tap(EKeys::One,863);Tap(EKeys::LeftMouseButton,890,951);Tap(EKeys::Nine,961);
  if(Frame==317||Frame==852){
   auto& LeadHero=Units[0];
   ROAD_LOG(Display,TEXT("ROAD reel pass entry %.0f cm"),LeadHero.Feet().Z);
  }
  if(Frame==1030){TrialBuild(6,0);Move(1.75,21,76);Pitch=-12;ToastTime=0;Zoom=448;}
  if(Frame==1080){Move(6.5,24.7,78);Pitch=-14;Zoom=370;}
  if(Frame==1140){Move(1.75,32,-9);Pitch=-18;Zoom=550;}
  Tap(EKeys::Eight,1150);
  if(Frame==1230)SetPage(Bag);
  if(Frame==1302){SetPage(Play);SetPage(Chart);}
  if(Frame==1378){SetPage(Play);TrialBuild(6,2);Travel(0);Zoom=510;Pitch=-11;ToastTime=0;}
  Tap(EKeys::Seven,1394);Tap(EKeys::LeftMouseButton,1405);
  if(Frame>=1500&&Frame<2100){
   int I=(Frame-1500)/100;
   int T0=(Frame-1500)%100;
   int Ind=Sites.IndexOfByPredicate([&](const Site& A){return A.Tier==I+1&&A.Kind==(I==1||I==4?1:4);});
   if(T0==0&&Ind>=0){Travel(Ind);Zoom=630;Pitch=-11;ToastTime=0;Units[0].Stun=25;}
   if(I==1||I==4)Yaw+=.54f;
   else{if(T0==10)Held.Add(EKeys::W);if(T0==71)Held.Reset();}
  }
  if(Frame==2100){
   Travel(0);Units[0].Body->SetActorLocation(V(-215000,-215000,-814));Units[0].Yaw=Yaw=44;
   Pitch=-14;ToastTime=0;Zoom=580;Held.Add(EKeys::W);
  }
  }
  const int LastFrame=ShieldProof?730:SpellProof?1032:2220;
  if(Frame>=(SpellProof?2:30)&&Frame<LastFrame&&Frame%2==0)FScreenshotRequest::RequestScreenshot(false);
  if(Frame==LastFrame+2){
   UGameViewportClient::OnScreenshotCaptured().Remove(Grab);
   Movie.Reset();ROAD_LOG(Display,TEXT("ROAD reel complete"));
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Frame>2&&Frame<415){
  auto& P=Units[0];
  if(!P.Mesh[6]||!P.Weapon||V::Dist(P.Weapon->GetComponentLocation(),P.Mesh[6]->GetComponentTransform().TransformPosition(V(12.1,40.9,82.7)))>.15){
   ROAD_LOG(Error,TEXT("ROAD detached grip %d"),Frame);
  }
 }
 Tap(EKeys::W,40,194);Tap(EKeys::SpaceBar,88);Tap(EKeys::B,206);Tap(EKeys::B,235);
 Tap(EKeys::LeftShift,251);Tap(EKeys::MiddleMouseButton,251);Tap(EKeys::LeftMouseButton,258);Tap(EKeys::LeftMouseButton,286);Tap(EKeys::LeftMouseButton,315);
 Tap(EKeys::One,356);Tap(EKeys::LeftControl,400);
 if(Frame==422&&!Loot.IsEmpty()){
  auto Spot=Loot[0].At;Move(Spot.Y*.01,Spot.X*.01,0);Use();
  ROAD_LOG(Display,TEXT("ROAD first loot backpack=%d xp=%d"),Sheet.Items.Num(),Sheet.XP);
 }
 Tap(EKeys::Escape,453);if(Frame==478)Button(2);
 Tap(EKeys::Tab,517);Tap(EKeys::Left,539);Tap(EKeys::Enter,566);Tap(EKeys::Escape,581);
 if(Frame==593)Move(2,28,11);
 if(Frame==648)Move(-41,46,-93);
 if(Frame==710)Move(-65,61,16);
 if(Frame==798)Move(103,-28,0);
 Tap(EKeys::F2,840);Tap(EKeys::Right,857);Tap(EKeys::Right,871);Tap(EKeys::Enter,890);
 Tap(EKeys::Four,925);Tap(EKeys::LeftMouseButton,963);Tap(EKeys::T,1030);Tap(EKeys::T,1062);
 Tap(EKeys::F4,1084);Tap(EKeys::SpaceBar,1091,1112);Tap(EKeys::F4,1141);
 if(Frame==1155){Move(1,31,180);Units[0].Yaw=0;}
 const int Pics[]={32,80,114,221,275,326,374,416,469,505,552,632,692,765,824,881,942,1008,1046,1128,1196,1236,1278,1344,1386,1428,1470,1512,1554,1596,1655,1713};
 for(int F:Pics)if(Frame==F){
  FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Road-%04d.png"),Frame));
  FScreenshotRequest::RequestScreenshot(File,false,false);
  V Feet=Units[0].Feet();int X,Y;PC->GetViewportSize(X,Y);
  ROAD_LOG(Display,TEXT("ROAD test %d pos %.0f %.0f %.0f mode %d menu %d health %.0f style %d hits %d screen %dx%d"),Frame,Feet.X,Feet.Y,Feet.Z,Units[0].Mode,Menu,Units[0].HP,Sheet.Style(),TestHits,X,Y);
 }
 if(Frame==1205){SetPage(Options);Edit.Size=FIntPoint(1600,900);Edit.Mode=2;Button(900);}
 if(Frame==1250)ConfirmTime=.001f;
 if(Frame==1285){SetPage(Play);Button(450);}
 if(Frame==1290){
  Hero Before=Sheet;
  SetPage(Tree);Sheet.Points=2;Button(520);Button(522);
  Cool[0]=2.5;Button(500);Button(509);
  if(Sheet.Action(9)!=0||Sheet.Action(0)!=9||Cool[9]!=2.5||Cool[0]!=0||!Sheet.Has(2)||Sheet.Points!=0){
   ROAD_LOG(Error,TEXT("ROAD talent or rebind failed"));
  }
  SetPage(Play);
  Sheet.BeastKind=1;Sheet.Bonds=3;Sheet.Order[4][7]=13;Sheet.Ledger[4]=1;Sheet.Ledger[5]=1;Sheet.Faith=39;Sheet.Garden[0]=7;Sheet.ShieldTraining=315;Sheet.Skiff=2;Sheet.Finds[2]=0x101;Sheet.Trades[17]=441;Sheet.Cargo[6]=7;Sheet.Bones=71;Sheet.Coins=515;Sheet.XP=71;Sheet.Kit[5].Affix=4;Save(false);Sheet=Hero();Save(true);
  if(Sheet.BeastKind!=1||Sheet.Bonds!=3||Sheet.Order[4][7]!=13||Sheet.Ledger[4]!=1||Sheet.Ledger[5]!=1||Sheet.ShieldTraining!=315||Sheet.Faith!=39||Sheet.Garden[0]!=7||Sheet.Skiff!=2||Sheet.Trades[17]!=441||Sheet.Cargo[6]!=7||Sheet.Bones!=71||Sheet.Finds[2]!=0x101||Sheet.Kit[5].Affix!=4||Sheet.Coins!=515||Sheet.XP!=71||Sheet.Action(9)!=0||Sheet.Nodes[0]!=5||Sheet.Order[1][0]!=0){ROAD_LOG(Error,TEXT("ROAD save round trip failed"));}
  else ROAD_LOG(Display,TEXT("ROAD save round trip OK"));
  Sheet=Before;
 }
 for(int I=0;I<7;I++)if(Frame==1310+I*42){TrialBuild(6,I);Move(0,4,180);Units[0].Yaw=0;}
 if(Frame==1610){Button(450);Move(-62,-62,0);}
 if(Frame==1662){Move(-62,-45,180);Units[0].Stun=2;}
 if(Frame==1735){
  TrialBuild(0,1);Guard=true;Parry=.16;Cool[0]=3;auto& P=Units[0];float HP=P.HP;
  Hurt(35,P.Feet()+Dir(P.Yaw)*80,1);
  if(P.HP!=HP||Units[1].Mode!=Reel||Counter<=0||Cool[0]!=3){ROAD_LOG(Error,TEXT("ROAD parry failed"));}
  Button(450);
 }
 // Drive every remapped action via controller input, including placement.
 // Isolate each case, avoid sequencing independent actions through cooldowns.
 if(Frame>=1740&&Frame<1740+70*47){
  constexpr int Span=47;
  int N=(Frame-1740)/Span,F=(Frame-1740)%Span,St=N/10,Key=N%10;
  if(F==0){
   TrialBuild(6,St);Move(0,1,1);Pitch=-14;ToastTime=0;
   auto& P=Units[0];P.Yaw=Yaw;P.Stun=1;
   if(IsShadowstep(St,Key)){
    Unit& Dummy=Units[1];Dummy.Yaw=180;Locked=1;
    Dummy.Body->SetActorLocation(Ground(P.Feet()+Front*355)+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
   }
   Swap(Sheet.Order[St][Key],Sheet.Order[St][9]);
  }
  int Begin=1740+N*Span;
  Tap(EKeys::Zero,Begin+3);
  if(Sheet.Aimed(Key))Tap(EKeys::LeftMouseButton,Begin+7);
  if(F==13){
   auto& P=Units[0];
   if(P.Skill!=Key||P.Mode==Idle||Mana>=100||Prime>=0){
    ROAD_LOG(Error,TEXT("ROAD missing action %d / %d"),St,Key);
   }
  }
  if(F==30&&(N==0||N==6||N==14||N==23||N==24||N==25||N==32||N==41||N==53||N==64)){
   FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Action-%02d.png"),N));
   FScreenshotRequest::RequestScreenshot(Path,false,false);
  }
  if(F==46){
   if(!Beats||(N==64&&Servants.IsEmpty())||(N==23&&Storms.IsEmpty())){
    ROAD_LOG(Error,TEXT("ROAD no impact %d / %d"),St,Key);
   }
   if(Key==9){ROAD_LOG(Display,TEXT("ROAD action bar checked %d"),St);}
  }
 }
 if(Frame==5030){
  TrialBuild(6,4);Move(0,2,0);ToastTime=0;
 }
 Tap(EKeys::LeftMouseButton,5033,5081);
 if(Frame==5074)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Draw.png")),false,false);
 if(Frame==5082&&Units[0].Charge<.95){ROAD_LOG(Error,TEXT("ROAD draw failed"));}
 if(Frame==5104){
  Button(450);
  if(Trial||Sheet.Style()!=0||Sheet.Items.Num()!=7||Sheet.Action(0)!=0||!Servants.IsEmpty()){
   ROAD_LOG(Error,TEXT("ROAD restore failed"));
  }
  CheckChain();
  ROAD_LOG(Display,TEXT("ROAD matrix done"));
 }
 if(Frame>=5108){ROAD_LOG(Display,TEXT("ROAD proof complete"));FPlatformMisc::RequestExit(false);}
}

UE_ENABLE_OPTIMIZATION_SHIP
void FRoadGame::WorldProof(){
 using namespace Road;
 auto Check=[&](bool OK,const TCHAR* Text){if(!OK){ROAD_LOG(Error,TEXT("ROAD journey frame %d failed %s"),Frame,Text);}};
 auto Shot=[&](int Id){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Tour-%03d.png"),Id)),false,false);
 };
 if(Frame==3){
  TrialBuild(6,0);Units[0].Stun=100;
  Check(MarkedSites>=70&&Sites.Num()>=115&&Host->WorldMap!=nullptr,TEXT("field map"));
  SetPage(Chart);
 }
 if(Frame==24)Shot(0);
 if(Frame==27){SetPage(Play);Travel(1);ToastTime=0;}
 if(Frame==37){
  Check(NearSite==1,TEXT("exchange location"));Use();if(Menu==Conversation)Button(9000);
  Check(Menu==Market,TEXT("outfitter"));
  Sheet.Skiff=0;Barter(1);Barter(1);Barter(31);Check(Sheet.Skiff==1,TEXT("boat crafting"));
  Barter(0);Barter(3);Check(Sheet.Cargo[6]==2,TEXT("river meals"));Sheet.Skiff=3;
 }
 if(Frame==45)Shot(1);
 if(Frame==49){SetPage(Play);Input(EKeys::B,IE_Pressed,1);}
 static FTransform First;
 if(Frame==58){Check(Menu==Bag&&Mannequin.Body==Units[0].Body&&Host->Reflection,TEXT("live equipment"));First=Units[0].Mesh[3]->GetRelativeTransform();}
 if(Frame==106){
  Check(!Units[0].Mesh[3]->GetRelativeTransform().Equals(First,.001),TEXT("idle motion"));
  Shot(2);
 }
 if(Frame==109)SetPage(Play);
 const int Span=15;
 if(Frame>=110&&Frame<110+Sites.Num()*Span){
  int Id=(Frame-110)/Span,Step=(Frame-110)%Span;
  auto& Place=Sites[Id];
  if(Step==0){Travel(Id);Units[0].Stun=20;Pitch=-15;Zoom=620;ToastTime=0;}
  if(Step==12){
   auto& P=Units[0];
   Check(P.Feet().Z> -845,TEXT("arrival underwater"));
   Check(FMath::Abs(P.Feet().Z-Ground(P.Feet()).Z)<155,TEXT("arrival ground"));
   Check(Units.Num()<95,TEXT("camp budget"));
   if(Place.Kind==4){
    int Lord=Units.IndexOfByPredicate([&](const Unit& E){return E.SiteId==Id&&E.Boss();});
    Check(Lord>0,TEXT("regional boss"));
    if(Lord>0){Check(Units[Lord].Mesh[3]!=nullptr,TEXT("boss mesh"));ROAD_LOG(Display,TEXT("ROAD lord %s level %d"),*Units[Lord].Name(),Units[Lord].Level);}
   }
   if(Id<MarkedSites&&(Place.Kind!=2||Id==4||Id==13))Shot(10+Id);
  }
  if(Step==14&&Place.Kind==4){
   for(int I=1;I<Units.Num();++I)if(Units[I].SiteId==Id&&Units[I].Boss())Hit(I,1000000,Front,150);
   Check((Sheet.Marks&(4<<Place.Tier))!=0&&!Loot.IsEmpty()&&Loot.Last().Item.Tier==Place.Tier,TEXT("boss credit and loot"));
  }
 }
 int T=Frame-110-Sites.Num()*Span;
 if(T==1){
  Travel(3);TradeSite=3;SetPage(Market);int Count=Sheet.Items.Num();
  Barter(34);Barter(34);Check(Sheet.Items.Num()==Count+1&&Sheet.Items.Last().Quality==3,TEXT("once-only hunt reward"));
  SetPage(Play);Travel(0);Zoom=515;Pitch=-14;
  auto& P=Units[0];P.Body->SetActorLocation(V(-215000,-215000,-907)+Up*93);
  P.Yaw=Yaw=44;P.Stun=5;ToastTime=0;Held.Add(EKeys::W);
 }
 if(T==106){
  Check(AtSea&&Sheet.Trades[17]>0,TEXT("sailing"));Shot(100);
 }
 if(T==119){
  Held.Reset();TrialBuild(6,2);Travel(0);Zoom=463;Pitch=-11;ToastTime=0;
  Check(!AtSea&&Units[0].Body->GetActorEnableCollision(),TEXT("on shore"));
 }
 if(T==130)Input(EKeys::Seven,IE_Pressed,1);
 if(T==133)Input(EKeys::LeftMouseButton,IE_Pressed,1);
 if(T==135){Input(EKeys::Seven,IE_Released,0);Input(EKeys::LeftMouseButton,IE_Released,0);}
 if(T==159||T==165||T==171||T==177||T==183||T==189||T==198||T==206||T==217)Shot(T);
 if(T==235){
  Check(Beats>0,TEXT("comet release"));
  Travel(0);Units[0].Stun=30;
  int Isle=Sites.IndexOfByPredicate([](const Site& Land){return Land.Kind==7;});
  if(Isle>=0){
   V Shore=Flat(Sites[Isle].At);V Out=Shore.GetSafeNormal();
   Units[0].Body->SetActorLocation(Shore+Out*16000-Up*813);Yaw=Units[0].Yaw=(-Out).Rotation().Yaw;
   Zoom=625;Pitch=-13;
  }
 }
 static int Prize=0;
 if(T==248){
  Check(RaidSite>=0,TEXT("island raids"));Prize=Sheet.Coins;
 }
 if(T>=248&&T<555&&RaidSite>=0){
  Yaw=(RaiderPos-Units[0].Feet()).Rotation().Yaw;
  Held.Add(EKeys::LeftMouseButton);
 }
 if(T==280||T==363)Shot(T);
 if(T==556){
  Held.Reset();Check(Sheet.Coins>Prize,TEXT("sea bounty"));
  ROAD_LOG(Display,TEXT("ROAD sea bounty %d"),Sheet.Coins-Prize);

  Button(450);Check(!Trial&&Sheet.Skiff==0,TEXT("trial state"));
  // Walk across the western seam rather than teleporting from map pin to pin.
  auto& P=Units[0];P.Stun=30;Yaw=P.Yaw=-80.f;Pitch=-12;Zoom=560;
  P.Body->SetActorLocation(Ground(V(4460,-12900,0))+Up*97);
  Held.Add(EKeys::W);Held.Add(EKeys::LeftShift);
 }
 if(T==706){
  auto& P=Units[0];Held.Reset();
  ROAD_LOG(Display,TEXT("ROAD trail %.1f %.1f %.1f"),P.Feet().X,P.Feet().Y,P.Feet().Z);
  Check(P.Feet().Y< -14000&&P.Feet().Z> -740,TEXT("west road crossing"));
  Shot(706);
 }
 if(T==712){Attack(-1);}
 if(T==720){SetPage(Bag);}
 if(T==765){
  auto& P=Units[0];float Clock=P.Clock;
  SetPage(Play);Check(P.Mode==Strike&&P.Clock==Clock,TEXT("attack pose after gear"));
 }
 if(T==820){
  Check(Units[0].Mode==Idle,TEXT("finish swing after gear"));
  ROAD_LOG(Display,TEXT("ROAD journey completed %d sites"),Sites.Num());
  FPlatformMisc::RequestExit(false);
 }
}

void FRoadGame::HearthProof(){
 using namespace Road;
 if(Stations.Num()<7){ROAD_LOG(Error,TEXT("Missing stations"));FPlatformMisc::RequestExit(false);return;}
 auto Stand=[&](V Point,float Look,float Tilt,float Range){
  auto& P=Units[0];
  P.Body->GetCharacterMovement()->StopMovementImmediately();
  P.Body->SetActorLocation(Ground(Point)+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
  P.Stun=150;P.Yaw=Yaw=Look;Pitch=Tilt;Zoom=Range;Snap=true;ToastTime=0;
 };
 auto Shot=[&](int Id){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Hearth-%03d.png"),Id)),false,false);
 };
 if(Frame==6){
  TrialBuild(6,0);
  for(auto& Q:Sheet.Cargo)Q=0;
  int Reached=0;
  for(auto& Spot:Stations){
   int Accessible=0;
   for(int J=0;J<12;J++){
    V Floor=Ground(Spot.Pos+Dir(J*30)*137);
    if(FMath::Abs(Floor.Z-Spot.Pos.Z)<62&&Visible(Floor+Up*105,Spot.Pos+Up*154))Accessible++;
   }
   if(Accessible)Reached++;
   else ROAD_LOG(Warning,TEXT("ROAD unreachable station %d %s"),Spot.Job,*Spot.Pos.ToString());
  }
  ROAD_LOG(Display,TEXT("ROAD hearth clear approaches %d / %d"),Reached,Stations.Num());
  Stand(V(3370,230,0),-66,10,731);
 }
 if(Frame==31)ToastTime=0;
 if(Frame==34)Shot(1);
 if(Frame==40)Stand(V(1300,400,0),65,5,600);
 if(Frame==67)Shot(2);
 if(Frame>=72&&Frame<312){
  int Id=(Frame-72)/40,Step=(Frame-72)%40;
  if(!Step){Travel(3+Id*9);
   const float Angles[]={-31,-15,11,17,-37,59};
   Yaw=Angles[Id];Pitch=11;Zoom=530;Snap=true;Units[0].Stun=100;}
  if(Step==22)ToastTime=0;
  if(Step==34)Shot(3+Id);
 }
 if(Frame<312)return;
 int Id=(Frame-312)/176,Step=(Frame-312)%176;
 if(Id>=6){
  if(Sheet.Cargo[0]!=4||Sheet.Cargo[1]!=3||Sheet.Cargo[2]!=2||Sheet.Cargo[3]!=3||Sheet.Cargo[6]!=3)
   ROAD_LOG(Error,TEXT("ROAD hearth wrong cargo"));
  if(Frame<1608){
   const int Index=(Frame-1368)/40;
   const int Local=(Frame-1368)%40;
   if(Local==0){
    if(Index==0)Stand(V(1000,949,0),30,8,725);
    if(Index==1)Stand(V(3550,1580,0),45,12,751);
    if(Index==2)Stand(V(3260,-397,0),-39,14,751);
    if(Index==3)Stand(V(2950,120,0),18,6,640);
    if(Index==4)Stand(V(3390,1580,0),-135,7,761);
    if(Index==5)Stand(V(1900,142,0),7,9,705);
   }
   if(Local==28)ToastTime=0;
   if(Local==36)Shot(30+Index);
   return;
  }
  ROAD_LOG(Display,TEXT("ROAD hearth complete"));
  FPlatformMisc::RequestExit(false);return;
 }
 const auto& Spot=Stations[Id];
 if(Step==0){
  if(!Id)Travel(0);
  float Face=Id==0?180:Id==1?-90:Id==2?90:Id==3?42:-92;
  Stand(Spot.Pos-Dir(Face)*(Id?137:70),Face+(Id?73:46),-11,357);
 }
 if(Step==21){
  Input(EKeys::E,IE_Pressed,1);Input(EKeys::E,IE_Released,0);
  ROAD_LOG(Display,TEXT("ROAD hearth %d target %d active %d range %.1f %s"),Id,WorkTarget,Working,V::Dist(Units[0].Feet(),Spot.Pos),*Hint);
  if(Working!=Id||!HandTool||!HandTool->IsVisible())ROAD_LOG(Error,TEXT("ROAD hearth tool unavailable"));
 }
 if(Step==47)Shot(10+Id);
 if(Step==52&&Id==5){SetPage(Bag);SetPage(Play);}
 if(Step==67)Shot(20+Id);
 if(Step==167){
  if(Working>=0||!Units[0].Weapon->IsVisible()||(HandTool&&HandTool->IsVisible()))ROAD_LOG(Error,TEXT("ROAD hearth cancel"));
  ROAD_LOG(Display,TEXT("ROAD hearth inventory %d %d %d %d %d"),Sheet.Cargo[0],Sheet.Cargo[1],Sheet.Cargo[2],Sheet.Cargo[3],Sheet.Cargo[6]);
 }
}
