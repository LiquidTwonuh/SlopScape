#include "Mill.h"
#include "ImageUtils.h"
#include "LoadingRoad.h"
#include "Widgets/SWindow.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "Road.h"
#include "Sound/SoundWaveProcedural.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Misc/Crc.h"
#include "Misc/App.h"
using namespace Road;

AMillWalker::AMillWalker(){
 AutoPossessAI=EAutoPossessAI::Disabled;
 bUseControllerRotationYaw=false;
 auto* Motor=GetCharacterMovement();
 Motor->bRunPhysicsWithNoController=true;Motor->bOrientRotationToMovement=false;
 Motor->MaxStepHeight=43;Motor->MaxAcceleration=3200;Motor->BrakingDecelerationWalking=3500;
 Motor->GroundFriction=6;Motor->GravityScale=2.65;Motor->JumpZVelocity=846;Motor->AirControl=.54;
 GetCapsuleComponent()->SetCapsuleSize(34,93);
 GetCapsuleComponent()->CanCharacterStepUpOn=ECB_No;
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
}
AMillMode::AMillMode(){
 PrimaryActorTick.bCanEverTick=true;DefaultPawnClass=nullptr;
 PlayerControllerClass=AMillController::StaticClass();HUDClass=AMillHUD::StaticClass();
}
void AMillMode::BeginPlay(){
 Super::BeginPlay();
 if(GEngine&&GEngine->GameViewport)if(auto Window=GEngine->GameViewport->GetWindow())Window->SetTitle(FText::FromString(TEXT("SlopScape")));
 FLoadingRoad LoadingScreen;
 RaiseValley();
 if(!Error.IsEmpty()){ROAD_LOG(Error,TEXT("Road %s"),*Error);return;}
 Run=MakeShared<FRoadGame>();Run->Init(this);
 // CharacterMovement consumes this frame's input after the mode tick. Solve
 // stance only once the capsule has actually moved. Attack trails, impacts
 // and Chaos still run in the original pre-physics phase.
 FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this,[this](UWorld* World,ELevelTick,float){
  if(World!=GetWorld()||!Run||Run->Units.IsEmpty())return;
  auto& P=Run->Units[0];
  if(P.PoseDebt>0&&P.Body){
   Run->Pose(P,P.PoseDebt);
   if(Run->Proof)P.LastPosedFrame=Run->Frame;
   P.PoseDebt=0;
  }
 });
}
void AMillMode::Tick(float D){Super::Tick(D);if(Run)Run->Update(D);}
void AMillMode::EndPlay(const EEndPlayReason::Type R){
 FWorldDelegates::OnWorldPostActorTick.RemoveAll(this);
 if(Run){Run->End();Run.Reset();}Super::EndPlay(R);}
bool AMillController::InputKey(const FInputKeyEventArgs& A){
 auto* M=GetWorld()->GetAuthGameMode<AMillMode>();
 if(!M||!M->Run)return Super::InputKey(A);
 M->Run->Input(A.Key,A.Event,A.AmountDepressed);return true;
}
void AMillController::FlushPressedKeys(){
 Super::FlushPressedKeys();
 if(GetWorld())if(auto* M=GetWorld()->GetAuthGameMode<AMillMode>())if(M->Run)M->Run->ClearInput();
}
void AMillHUD::DrawHUD(){
 Super::DrawHUD();auto* M=GetWorld()->GetAuthGameMode<AMillMode>();
 if(!M||!Canvas)return;
 if(M->Run&&M->Run->Proof&&FParse::Param(FCommandLine::Get(),TEXT("StrideFilm")))return;
 if(M->Run)M->Run->Display(this);else DrawText(M->Error,FLinearColor::White,66,80);
}
V FRoadGame::Ground(V P)const{
 FHitResult R;
 if(W->LineTraceSingleByChannel(R,Flat(P)+Up*28000,Flat(P)-Up*5000,ECC_Visibility))P.Z=R.ImpactPoint.Z;
 else if(P.SizeSquared2D()>13600.*13600)P.Z=-1900; // No collision mesh beyond the tidal shelf.
 if(P.Y>9580&&P.Y<11020&&P.X>-3350&&P.X<2180){
  double T=FMath::Clamp((P.X+3400.)/3000.,0.,1.);
  P.Z=325.-945.*T*T*(3.-2.*T);
 }
 return P;
}
bool FRoadGame::Visible(V A,V B)const{
 return !W->LineTraceTestByChannel(A,B,ECC_Visibility);
}
UStaticMeshComponent* FRoadGame::Part(AActor* Owner,int Key){
 auto* M=NewObject<UStaticMeshComponent>(Owner);
 M->SetMobility(EComponentMobility::Movable);
 M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
 M->SetStaticMesh(Host->Parts.FindRef(Key));M->SetGenerateOverlapEvents(false);
 if(Owner->GetRootComponent())M->SetupAttachment(Owner->GetRootComponent());
 Owner->AddInstanceComponent(M);M->RegisterComponent();return M;
}
void FRoadGame::Dress(Unit& U){
 auto Mesh=[&](int& Model,int B,UStaticMeshComponent*& PartPtr){
  int K=Model*32+B;
  if(!PartPtr&&Host->Parts.Contains(K))PartPtr=Part(U.Body,K);
  if(PartPtr)PartPtr->SetStaticMesh(Host->Parts.FindRef(K));
 };
 for(int I=0;I<18;I++){
  int Slot=I==3?0:(I==4||I==7||I==8||I==11?1:(I>=12?4:(I>=5?3:2)));
  int Model=U.ModelId>=0?U.ModelId:U.Wolf()?9:(U.Boss()?8:(U.Type?7:Sheet.Kit[Slot].Tier));
  const int Look=U.Type?0:ArmorLook(Slot);
  if(Look)Model=49+Look;
  // The armor GLBs are complete outfits. Drawing the naked rig here doubly
  // covers the joints. The Barrow blade is baked onto its hand.
  if(U.Type==2&&U.Role==2&&I==7)continue;
  Mesh(Model,I,U.Mesh[I]);
 }
 int Style=Sheet.Style();
 int Blade=U.Boss()?18:(U.Type?(U.Role==2?16:-1):10+Style);
 int Shield=U.Type?(U.Role==1?17:-1):(Style==1||Style==5?17:(Style==3?13:-1));
 int Tier=U.Type?0:Sheet.Kit[5].Tier;
 Mesh(Blade,Tier,U.Weapon);Mesh(Shield,Tier,U.Off);
 if(!U.Type){
  int Quiver=Style==4?23:-1, StringPart=Style==4?24:-1, Arrow=Style==4?25:-1;
  Mesh(Quiver,Tier,U.Quiver);
  for(auto& Segment:U.BowString)Mesh(StringPart,0,Segment);
  Mesh(Arrow,0,U.Arrow);
 }
 if(!U.Type)WeaveHero(U);
 U.Posed=false;
}
void FRoadGame::Spawn(int Type,int Role,int Level,int Group,float East,float North){
 Unit& U=Units.AddDefaulted_GetRef();U.Type=Type;U.Role=Role;U.Level=Level;U.Group=Group;
 U.Home=Ground(V(North*100,East*100,0));
 FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 float Height=U.Boss()?189:(U.Wolf()?61:93);
 U.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),U.Home+(Height+4)*Up,FRotator::ZeroRotator,Params);
 U.Body->GetCapsuleComponent()->SetCapsuleSize(U.Boss()?76:(U.Wolf()?44:34),Height);
 U.Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 U.Yaw=Type?FMath::FRandRange(-180.f,180.f):3;U.Phase=Group*.41;
 U.HP=U.Max=Type?(22+6.6*(Level-1))*1.18*1.08*(U.Boss()?18:(Role==1?4.8:(U.Wolf()||Role==2?3.36:3.75))):Sheet.HP();
 Dress(U);
}
void FRoadGame::Init(AMillMode* Owner){
 Host=Owner;
 // The four shared paint instances cover the whole archipelago. Regional
 // light and fog still transition in Survey. Keep the old grade for A/B QA.
 SunbreakOff=FParse::Param(FCommandLine::Get(),TEXT("AnvilLight"));
 Host->SetCopperLight(SunbreakOff?0.f:1.f);
 // Reduce high-frequency brush texture before sampling small hotbar cells.
 // UVs are normalized against the masters, shared by every skill view.
 auto ReadPaint=[](const TCHAR* File)->UTexture2D*{
  FImage Image,Cells;
  if(!FImageUtils::LoadImage(*(FPaths::ProjectContentDir()/File),Image))return nullptr;
  Image.ResizeTo(Cells,960,672,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
  // Pick out the painted edges at hotbar scale, once on load. Add the
  // same small luma correction to each channel to keep family hues intact.
  auto Pixels=Cells.AsBGRA8();
  const int Width=Cells.SizeX;
  TArray<uint8> Tone;
  Tone.SetNumUninitialized(Width*Cells.SizeY);
  for(int I=0;I<Tone.Num();++I){
   const FColor& P=Pixels[I];
   Tone[I]=(54*P.R+183*P.G+19*P.B)>>8;
  }
  for(int Y=1;Y<Cells.SizeY-1;++Y)for(int X=1;X<Width-1;++X){
   const int I=Y*Width+X;
   const int Surround=Tone[I-1]+Tone[I+1]+Tone[I-Width]+Tone[I+Width];
   const int BrushEdge=FMath::Clamp((4*Tone[I]-Surround)/10,-12,12);
   const int Lift=BrushEdge+(int(Tone[I])-148)/20;
   FColor& P=Pixels[I];
   P.R=FMath::Clamp(P.R+Lift,0,255);
   P.G=FMath::Clamp(P.G+Lift,0,255);
   P.B=FMath::Clamp(P.B+Lift,0,255);
  }
  return FImageUtils::CreateTexture2DFromImage(Cells);
 };
 Host->BranchArtbook=ReadPaint(TEXT("FieldArt/Paths.png"));
 Host->Art=ReadPaint(TEXT("FieldArt/Arts.png"));
#include "SkillBooks.inl"
 Host->FrameArt=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("FieldArt/Millwork.png"));
 TArray<uint8> Atlas;
 if(FFileHelper::LoadFileToArray(Atlas,*(FPaths::ProjectContentDir()/TEXT("Field/Portraits.field")))&&Atlas.Num()==1920*1120*4){
  Host->ArmorArt=UTexture2D::CreateTransient(1920,1120,PF_B8G8R8A8,NAME_None,Atlas);
  Host->ArmorArt->SRGB=true;
  Host->ArmorArt->UpdateResource();
 }
 TArray<uint8> Tiles;
 if(FFileHelper::LoadFileToArray(Tiles,*(FPaths::ProjectContentDir()/TEXT("FieldArt/WardrobeIcons.field")))&&Tiles.Num()==800*2240*4){
  Host->LookArt=UTexture2D::CreateTransient(800,2240,PF_B8G8R8A8,NAME_None,Tiles);
  Host->LookArt->SRGB=true;Host->LookArt->UpdateResource();
 }else ROAD_LOG(Error,TEXT("ROAD missing wardrobe atlas"));
 // Downsample once on load. The field manual uses cells just 24-55 px wide.
 FImage TradesMaster;
 if(FImageUtils::LoadImage(*(FPaths::ProjectContentDir()/TEXT("FieldArt/Trades.png")),TradesMaster)){
  FImage Cells;
  TradesMaster.ResizeTo(Cells,256,256,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
  Host->TradeArt=FImageUtils::CreateTexture2DFromImage(Cells);
 }
 if(!Host->TradeArt||!Host->Art||!Host->BranchArtbook||!Host->ArmorArt||!Host->FrameArt)ROAD_LOG(Error,TEXT("ROAD missing field atlas"));
 // AGameModeBase inherits AInfo's hidden flag. Its loot and chest components
 // must participate in scene rendering and shadow passes.
 Host->SetActorHiddenInGame(false);
 W=Host->GetWorld();PC=CastChecked<AMillController>(W->GetFirstPlayerController());
 Proof=FParse::Param(FCommandLine::Get(),TEXT("RoadProof"));
 // Installed Shipping builds can ignore the engine benchmark switch. The
 // character movement component and the proof clock must use the same step.
 if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("benchmark"))){
  int Rate=60;
  FParse::Value(FCommandLine::Get(),TEXT("fps="),Rate);
  FApp::SetFixedDeltaTime(1.0/FMath::Clamp(Rate,20,240));
  FApp::SetUseFixedTimeStep(true);
 }
 SetupOptions();if(Proof)Save(true);
 ReadWorld();ReadStations();
 Spawn(0,0,1,0,0,0);

 PC->bAutoManageActiveCameraTarget=false;PC->Possess(Units[0].Body);
 Host->Eye=W->SpawnActor<ACameraActor>();
 auto* Cam=Host->Eye->GetCameraComponent();Cam->SetConstraintAspectRatio(false);
 auto& P=Cam->PostProcessSettings;
 P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.24;
 P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(1,1,1,1.04);
 P.bOverride_BloomIntensity=true;P.BloomIntensity=.39;
 P.bOverride_AutoExposureBias=true;P.AutoExposureBias=-.22f;
 P.bOverride_ColorContrast=true;P.ColorContrast=FVector4(1,1,1,1.056);
 P.bOverride_AmbientOcclusionIntensity=true;P.AmbientOcclusionIntensity=1;
 PC->SetViewTarget(Host->Eye); SetPage(Play);
 const int Camps[][6]={
 {1,0,1,1,5,14},{1,0,2,2,-21,34},{1,0,2,2,-25,40},
 {2,1,5,3,-43,50},{2,0,4,3,-51,43},{2,0,7,4,-67,51},{2,2,6,4,-61,52},
 {2,0,5,5,18,65},{2,2,5,5,25,66},{1,0,4,6,-62,-10},{1,0,3,6,-60,-6},
 {2,1,6,7,55,45},{2,0,5,7,58,41},{2,2,6,7,62,49},{1,0,7,8,70,-64},{1,0,5,9,-76,17},
 {2,0,4,10,-20,-50},{2,1,5,10,-25,-51},{2,2,5,10,-28,-57},
 {3,0,11,11,-64,66},
 {1,0,5,12,-68,-32},{1,0,5,12,-58,-30},{2,1,6,13,-69,-41},{2,2,6,13,-56,-44},{2,0,7,14,-61,-48},
 {1,0,6,15,102,-16},{2,0,7,16,104,-6},{2,1,8,16,101,4},{2,2,8,17,106,10},{2,1,9,17,103,15}};
 for(auto& A:Camps)Spawn(A[0],A[1],A[2],A[3],A[4],A[5]);
 NameWardens();
 SpawnTraining();
 SpawnStoryLeads();
 DressSpeakers();
 SpawnLastMaster();
 CopperRoutes();
 for(V At:{V(-5000,-6200,280),V(1800,10300,-620)}){
  auto* Base=Part(Host,19*32);Base->SetWorldLocation(At);
  auto* Lid=Part(Host,21*32);Lid->SetWorldLocation(At+Up*42);
  Chests.Add({At,Lid});
 }
 for(auto& U:Units)Pose(U,0);
 Camera(0);
 {
  TArray<uint8> File;
  if(FFileHelper::LoadFileToArray(File,*(FPaths::ProjectContentDir()/TEXT("Field/Music.field")))){
   FMemoryReader R(File);
   while(!R.AtEnd()){
    ANSICHAR Key[25]={};R.Serialize(Key,24);
    int Channels,Bytes;R<<Channels<<Bytes;
    if(Bytes<0||Bytes>R.TotalSize()-R.Tell())break;
    Road::Sound& Sample=Samples.Add(ANSI_TO_TCHAR(Key));Sample.Channels=Channels;
    Sample.Bytes.SetNumUninitialized(Bytes);R.Serialize(Sample.Bytes.GetData(),Bytes);
   }
  }
 }
 if(!Proof||FParse::Param(FCommandLine::Get(),TEXT("CampMenuProof"))){
  ShowTitle();TitleCamera(0);
 }
 {
  Road::Sound Overture;
  if(FFileHelper::LoadFileToArray(Overture.Bytes,*(FPaths::ProjectContentDir()/TEXT("FieldArt/TideSong.field")))&&Overture.Bytes.Num()>176400&&Overture.Bytes.Num()%4==0){
   Overture.Channels=2;Samples.Add(TEXT("tide_song"),MoveTemp(Overture));
   ROAD_LOG(Display,TEXT("ROAD title score ready"));
  }
 }
 FieldRolls.GenerateNewSeed();
 PrepareFlintSounds();
 PreparePursuitSounds();
 ROAD_LOG(Display,TEXT("ROAD audio samples %d"),Samples.Num());
 ROAD_LOG(Display,TEXT("ROAD ready actors %d parts %d ground %.1f"),Units.Num(),Host->Parts.Num(),Units[0].Home.Z);
}
static constexpr int HeroArchiveVersion=13;
static bool SerializeHero(FArchive& R,Hero& H,int Version=HeroArchiveVersion){
  R<<Version;if(Version<1||Version>HeroArchiveVersion)return false;
  R<<H.Level<<H.XP<<H.Points<<H.StatPoints<<H.Kills<<H.Coins<<H.Marks<<H.Flasks<<H.ManaPots;
  R.Serialize(H.Training,sizeof(H.Training));R.Serialize(H.Perks,sizeof(H.Perks));R.Serialize(H.Attributes,sizeof(H.Attributes));
  int Count=H.Items.Num();R<<Count;if(Count<0||Count>(Version>=10?Hero::PackSize:50))return false;
  if(R.IsLoading())H.Items.SetNum(Count);
  auto Item=[&](Gear& G){
   R<<G.Slot<<G.Tier<<G.Style<<G.Level<<G.Quality<<G.Power<<G.Affix;
   // Versions 3 onward reserve a word for the retired gear sigil. Consume
   // old values without restoring an effect, and write zero on the next save.
   if(Version>=3){
    int32 Retired=0;R<<Retired;
    if(Retired<0||Retired>6)R.SetError();
   }
   // Armor style was random data before v9. Every existing piece was plate.
   // The wardrobe override is still a separate per-character preference.
   if(Version>=9)R<<G.Family;
   else if(R.IsLoading())G.Family=0;
   if(Version>=10){
    uint16 Identity=uint16(G.Relic);
    if(R.IsSaving()&&G.Legend())Identity=uint16(G.Legend()->Id);
    R<<Identity;
    if(R.IsLoading())G.Relic=LegendId(Identity);
   }else if(R.IsLoading())G.AssignLegend();
   if(Version>=11){
    uint8 Forged=G.Smithed?1:0;R<<Forged;
    if(Forged>1)R.SetError();
    if(R.IsLoading())G.Smithed=Forged!=0;
   }else if(R.IsLoading())G.Smithed=false;
  };
  for(auto& G:H.Kit)Item(G);
  for(auto& G:H.Items)Item(G);
  for(int I=-6;I<Count;I++){
   const Gear& G=I<0?H.Kit[I+6]:H.Items[I];
   if(G.Affix<0||G.Affix>4||(I<0&&G.Slot!=I+6))return false;
   if(G.Slot<0||G.Slot>5||G.Tier<0||G.Tier>6||G.Quality<0||G.Quality>3||G.Style<0||G.Style>6)return false;
   if(G.Quality==3){
    if(!G.Legend()||(R.IsLoading()&&G.Relic==LegendId::None))return false;
   }else if(G.Relic!=LegendId::None)return false;
   if(G.Family<0||G.Family>2||(G.Slot==5&&G.Family!=0))return false;
   if(G.Smithed){
    const int Base=Gear::SmithPower(G.Tier,G.Slot);
    if(G.Quality!=1||(G.Power!=Base&&G.Power!=Base+2))return false;
   }
  }
  if(Version>=2){
   R.Serialize(H.Order,sizeof(H.Order));R.Serialize(H.Nodes,sizeof(H.Nodes));
   for(auto& Bar:H.Order){
    int Seen=0;
    for(int Key:Bar){if(Key<0||Key>(Version>=6?19:9)||(Seen&(1<<Key)))return false;Seen|=1<<Key;}
   }
  }
  if(Version>=4){
   R<<H.Roads<<H.Refuge<<H.Skiff;
   R.Serialize(H.Finds,sizeof H.Finds);R.Serialize(H.Trades,sizeof H.Trades);R.Serialize(H.Cargo,sizeof H.Cargo);
   if(H.Refuge<0||H.Refuge>=256||H.Skiff<0||H.Skiff>3)return false;
  }
  if(Version>=5){
   R<<H.ShieldTraining;
   R.Serialize(H.Ledger,sizeof H.Ledger);
  }
  if(Version>=6){
   R<<H.BeastKind<<H.Bonds;
   if(H.Bonds<0||H.Bonds>7||H.BeastKind<0||H.BeastKind>3)return false;
   if(H.BeastKind?!H.Bonded(H.BeastKind):H.Bonds!=0)return false;
  }
  if(!H.GuildArchive(R,Version))return false;
  if(Version>=7){
   R.Serialize(H.Forage,sizeof H.Forage);
   for(int Stock:H.Forage)if(Stock<0||Stock>1000000)return false;
  }
  // Append to the v7 format. The fixed-width cargo and forage arrays
  // stay byte-for-byte identical so existing characters can load.
  if(Version>=8){
   R<<H.Bones;
   if(H.Bones<0||H.Bones>1000000)return false;
  }else if(R.IsLoading())H.Bones=0;
  if(Version>=10){
   R<<H.HearthCD;
   if(!FMath::IsFinite(H.HearthCD)||H.HearthCD<0||H.HearthCD>90)return false;
  }else if(R.IsLoading())H.HearthCD=0;
  // Append independent staff practice. Old sword XP cannot tell us how much
  // came from the staff, so keep every existing proficiency intact.
  if(Version>=12){
   R<<H.MonkTraining;
   if(H.MonkTraining<0||H.MonkTraining>Hero::PracticeAt(99))return false;
  }else if(R.IsLoading()){
   H.MonkTraining=0;
   // Only a validated relic proves ownership. Winning with a full pack
   // leaves the reward unclaimed, so ReefWon alone must never grant it.
   if(!(H.Marks&Hero::StaffGiven)&&(H.MonkStaff()||H.Items.ContainsByPredicate(
      [](const Gear& G){return G.Relic==LegendId::SloppyToppy;})))H.Marks|=Hero::StaffGiven;
  }
  if(Version>=13){
   R<<H.FrostJob<<H.SwordDisabled[0]<<H.SwordDisabled[1];
   if(H.FrostJob<0||H.FrostJob>5||H.SwordDisabled[0]>7||H.SwordDisabled[1]>7)return false;
  }else if(R.IsLoading()){
   H.FrostJob=0;H.SwordDisabled[0]=H.SwordDisabled[1]=0;
  }
  for(int I=0;I<Hero::MaterialTypes;++I)if(H.Stock(I)<0||H.Stock(I)>1000000)return false;
  return !R.IsError()&&H.Level>=1&&H.Level<=99;
 }
bool FRoadGame::CheckSwordSave(){
 Hero Source=Sheet,Loaded;
 FBufferArchive Bytes;
 if(!SerializeHero(Bytes,Source))return false;
 FMemoryReader Reader(Bytes);
 return SerializeHero(Reader,Loaded)&&Reader.Tell()==Bytes.Num()&&
  Loaded.FrostJob==Sheet.FrostJob&&Loaded.AshBlade()==Sheet.AshBlade()&&
  Loaded.FrostBlade()==Sheet.FrostBlade()&&Loaded.Kit[5].Relic==Sheet.Kit[5].Relic&&
  Loaded.SwordDisabled[0]==Sheet.SwordDisabled[0]&&Loaded.SwordDisabled[1]==Sheet.SwordDisabled[1]&&
  Loaded.Items.Num()==Sheet.Items.Num()&&Loaded.OwnsSword(true)==Sheet.OwnsSword(true)&&
  Loaded.OwnsSword(false)==Sheet.OwnsSword(false)&&
  FMemory::Memcmp(Loaded.Order,Sheet.Order,sizeof Sheet.Order)==0;
}
bool FRoadGame::CheckMonkSave(){
 auto RoundTrip=[](Hero& Source,int Version,int ExpectedMarks){
  FBufferArchive Bytes;
  if(!SerializeHero(Bytes,Source,Version))return false;
  FMemoryReader Reader(Bytes);
  Hero Loaded;
  Loaded.MonkTraining=-1;
  return SerializeHero(Reader,Loaded)&&Reader.Tell()==Bytes.Num()&&
   Loaded.MonkTraining==(Version>=12?Source.MonkTraining:0)&&
   Loaded.ShieldTraining==Source.ShieldTraining&&
   FMemory::Memcmp(Loaded.Training,Source.Training,sizeof Source.Training)==0&&
   Loaded.MonkKnown()==((ExpectedMarks&Hero::StaffGiven)!=0)&&Loaded.MonkStaff()==Source.MonkStaff()&&
   Loaded.Marks==ExpectedMarks&&Loaded.Points==Source.Points;
 };
 Hero Source=Sheet;
 if(!Source.MonkKnown()||!Source.MonkStaff()||!RoundTrip(Source,HeroArchiveVersion,Sheet.Marks))return false;
 Source.Training[0]=Hero::PracticeAt(24)+5;
 Source.ShieldTraining=Hero::PracticeAt(13)+9;
 Source.MonkTraining=Hero::PracticeAt(37)+13;
 if(!RoundTrip(Source,HeroArchiveVersion,Sheet.Marks)||!RoundTrip(Source,11,Sheet.Marks))return false;
 Source.MonkTraining=Hero::PracticeAt(99);
 if(!RoundTrip(Source,HeroArchiveVersion,Sheet.Marks))return false;
 for(int Invalid:{-1,Hero::PracticeAt(99)+1}){
  FBufferArchive Bytes;
  Source.MonkTraining=Invalid;
  if(SerializeHero(Bytes,Source))return false;
  FMemoryReader Reader(Bytes);
  Hero Loaded;
  if(SerializeHero(Reader,Loaded))return false;
 }
 Source=Sheet;
 Source.Marks&=~Hero::StaffGiven;
 if(!RoundTrip(Source,11,Sheet.Marks))return false;
 Source.Items.Reset();
 Source.Items.Add(Source.Kit[5]);
 Source.Kit[5]=Gear();Source.Kit[5].Slot=5;
 if(!RoundTrip(Source,11,Sheet.Marks))return false;
 Source.Marks=Sheet.Marks;Source.MonkTraining=Hero::PracticeAt(8)+1;
 if(!RoundTrip(Source,HeroArchiveVersion,Sheet.Marks))return false;
 Source.Items.Reset();
 Source.Marks=Hero::ReefChart|Hero::ReefWon;
 return RoundTrip(Source,11,Source.Marks);
}
FString FRoadGame::SlotPath(int Id)const{
 const FString File=FString::Printf(TEXT("MillRoad%02d.sav"),Id);
 if(Proof)return FPaths::ProjectSavedDir()/TEXT("Automation/SlotChecks")/File;
 // Existing portable installations must keep the same slots even when
 // opened from the bare Windows launcher without the shortcut's flags.
 const FString Portable=FPaths::ProjectDir()/TEXT("Saved/SaveGames");
 if(FPaths::ShouldSaveToUserDir()&&IFileManager::Get().DirectoryExists(*Portable))return Portable/File;
 return FPaths::ProjectSavedDir()/TEXT("SaveGames")/File;
}
bool FRoadGame::SlotUsed(int Id)const{
 return Id>=1&&Id<=5&&IFileManager::Get().FileExists(*SlotPath(Id));
}
bool FRoadGame::SlotInfo(int Id,Hero& Out){
 if(!SlotUsed(Id))return false;
 const FString Path=SlotPath(Id);
 if(IFileManager::Get().FileSize(*Path)>131072)return false;
 TArray<uint8> Data;
 if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()<8)return false;
 uint32 Sum;FMemory::Memcpy(&Sum,Data.GetData()+Data.Num()-4,4);
 if(Sum!=FCrc::MemCrc32(Data.GetData(),Data.Num()-4))return false;
 FMemoryReader Reader(Data);Hero Copy;
 if(!SerializeHero(Reader,Copy)||Reader.Tell()!=Data.Num()-4)return false;
 Out=MoveTemp(Copy);return true;
}
bool FRoadGame::ResetSlot(int Id){
 if(SoloOpen||CampActive()||!SlotUsed(Id)||!TitleVisible())return false;
 const FString Path=SlotPath(Id);
 // Archive first. A failed same-directory rename leaves the old hero selected.
 const FString Backup=Path+TEXT(".before-reset-")+FGuid::NewGuid().ToString()+TEXT(".bak");
 return IFileManager::Get().Move(*Backup,*Path,false);
}
void FRoadGame::ChooseSlot(int Id){
 if(Id<1||Id>5||CampActive())return;
 Hero Chosen;
 if(SlotUsed(Id)&&!SlotInfo(Id,Chosen)){
  EntryError=TEXT("Save unreadable. It has been left intact.");return;
 }
 Chosen.Finds[0]|=1;CurrentSlot=Id;Sheet=MoveTemp(Chosen);LoadLooks(!SlotUsed(Id));
 StartSolo();Save(false);
}
void FRoadGame::Save(bool Read){
 const bool SlotTest=Proof&&FParse::Param(FCommandLine::Get(),TEXT("CampMenuProof"));
 if(Trial||CampActive()||(Proof&&!SlotTest&&Frame!=1290))return;
 if(!Read&&(!Proof||SlotTest)&&!SoloOpen)return;
 const FString Path=Proof&&!SlotTest?FPaths::ProjectSavedDir()/TEXT("Automation/RoadRoundTrip.sav"):SlotPath(CurrentSlot);
 FBufferArchive Bytes;
 if(Read){
  if(!Proof||SlotTest){SlotInfo(CurrentSlot,Sheet);return;}
  if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<8)return;
  uint32 Check;FMemory::Memcpy(&Check,Bytes.GetData()+Bytes.Num()-4,4);
  if(FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4)!=Check)return;
 }
 if(Proof&&!SlotTest&&!Read){
  FString Fixture;
  if(FParse::Value(FCommandLine::Get(),TEXT("RoadFixture="),Fixture)){
   TArray<uint8> Data;Hero Copy;
   if(FFileHelper::LoadFileToArray(Data,*Fixture)&&Data.Num()>8){
    FMemoryReader Reader(Data);uint32 Digest=0;
    if(SerializeHero(Reader,Copy)&&Reader.Tell()==Data.Num()-4)Reader<<Digest;
    if(Digest!=FCrc::MemCrc32(Data.GetData(),Data.Num()-4)){
     ROAD_LOG(Error,TEXT("ROAD reference save load failed"));
    }else{ROAD_LOG(Display,TEXT("ROAD reference save loaded"));}
   }else{ROAD_LOG(Error,TEXT("ROAD missing fixture"));}
  }
  for(int Legacy=1;Legacy<=HeroArchiveVersion;Legacy++){
   FBufferArchive Old;Hero Past=Sheet;
   Past.MonkTraining=Hero::PracticeAt(18)+3;
   Past.FrostJob=3;Past.SwordDisabled[0]=2;Past.SwordDisabled[1]=5;
   Past.Kit[1].Smithed=true;Past.Kit[1].Quality=1;Past.Kit[1].Relic=LegendId::None;
   Past.Kit[1].Power=Gear::SmithPower(Past.Kit[1].Tier,1)+2;
   Past.Kit[3].Smithed=false;Past.Kit[3].Power=37;Past.Kit[3].Family=1;Past.HearthCD=76.5f;
   Past.Kit[3].Quality=3;Past.Kit[3].Affix=4;Past.Kit[3].AssignLegend();
   if(Legacy<10&&Past.Items.Num()>50)Past.Items.SetNum(50);
   if(Past.Items.IsEmpty())Past.Items.AddDefaulted();
   Past.Items[0].Smithed=false;Past.Items[0].Slot=0;Past.Items[0].Family=2;Past.Items[0].Quality=3;Past.Items[0].AssignLegend();
   for(auto& Bar:Past.Order)for(int J=0;J<10;J++)if(Bar[J]>=10)Bar[J]=J;
   const bool Written=SerializeHero(Old,Past,Legacy);FMemoryReader Reader(Old);Hero Loaded;
   if(!Written||!SerializeHero(Reader,Loaded)||Reader.Tell()!=Old.Num()||Loaded.Bones!=(Legacy>=8?Past.Bones:0)||
      Loaded.Kit[1].Smithed!=(Legacy>=11)||Loaded.Kit[1].Power!=Past.Kit[1].Power||
      (Legacy>=11&&Loaded.Kit[1].CanImprove(99))||
      Loaded.Items[0].Relic!=LegendId::Vigil||!Loaded.Wears(LegendId::Hours)||Loaded.Kit[3].Affix!=4||
      Loaded.HearthCD!=(Legacy>=10?76.5f:0.f)||Loaded.MonkTraining!=(Legacy>=12?Past.MonkTraining:0)||
      Loaded.FrostJob!=(Legacy>=13?3:0)||Loaded.SwordDisabled[0]!=(Legacy>=13?2:0)||Loaded.SwordDisabled[1]!=(Legacy>=13?5:0)||
      Loaded.Coins!=Past.Coins||Loaded.Kit[3].Power!=37||
      Loaded.Action(9)!=(Legacy==1?9:Past.Action(9))||Loaded.Items.Num()!=Past.Items.Num()||
      Loaded.Kit[3].Family!=(Legacy>=9?1:0)||Loaded.Items[0].Family!=(Legacy>=9?2:0)){
    ROAD_LOG(Error,TEXT("ROAD compatibility failed for %d"),Legacy);
   }
  }
 }
 if(Read){FMemoryReader R(Bytes);Hero H;if(SerializeHero(R,H))Sheet=H;}
 else if(SerializeHero(Bytes,Sheet)){
  uint32 Check=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());Bytes<<Check;
  IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
  FString Tmp=Path+TEXT(".tmp");
  if(FFileHelper::SaveArrayToFile(Bytes,*Tmp))IFileManager::Get().Move(*Path,*Tmp,true);
 }
}
void FRoadGame::End(){
 Camp.Reset();
 if(Menu==Confirm){Edit=Video;Apply(false);}
 Save(false);
 for(auto& A:Voices)if(A.Channel.IsValid())A.Channel->Stop();
}
void FRoadGame::Sound(const TCHAR* Id,float Gain,bool Theme){
 if(Proof)return;
 FString Pick(Id);
 if(!Theme){
  const int Take=FMath::RandRange(1,Samples.Contains(Pick+TEXT("_4"))?4:3);
  const FString Variant=Pick+FString::Printf(TEXT("_%d"),Take);
  if(Samples.Contains(Variant))Pick=Variant;
 }
 auto* Data=Samples.Find(Pick);if(!Data||Voices.Num()>28)return;
 auto* Stream=NewObject<USoundWaveProcedural>(Host);
 Stream->NumChannels=Data->Channels;Stream->SetSampleRate(44100);
 float Len=float(Data->Bytes.Num())/(88200*Data->Channels);
 Stream->Duration=Len;Stream->bLooping=false;Stream->QueueAudio(Data->Bytes.GetData(),Data->Bytes.Num());
 if(auto* AC=UGameplayStatics::SpawnSound2D(Host,Stream,Gain*(Theme?Video.Music*.01f:1.f)*Video.Volume*.01f,Theme?1.f:FMath::FRandRange(.97f,1.03f))){
  Voices.Add({AC,Len+.14f,Gain,Theme});
 }
}
void FRoadGame::Audio(float D){
 for(int I=Voices.Num()-1;I>=0;I--){
  auto& A=Voices[I];A.Left-=D;
  if(!A.Channel.IsValid()||A.Left<=0){if(A.Channel.IsValid())A.Channel->Stop();Voices.RemoveAtSwap(I);}
 }
 if((MusicLeft-=D)<=0){
  if(const auto* Theme=Samples.Find(TEXT("tide_song"));Theme&&(TitleVisible()||CampActive()||AtSea)){
   MusicLeft=Theme->Bytes.Num()/176400.f;Sound(TEXT("tide_song"),.53,true);
  }else{Sound(TEXT("fields"),.33,true);MusicLeft=64;}
 }
 if((Wind-=D)<=0){Sound(TEXT("wind"),.13,true);Wind=34;}
}
void FRoadGame::Notice(const FString& A,const FString& B,float Seconds){Message=A;Detail=B;ToastTime=Seconds;}
V FRoadGame::AimPoint(float Range)const{
 auto* Eye=Host->Eye.Get();
 V From=Eye->GetActorLocation(),To=From+Eye->GetActorForwardVector()*Range;
 FHitResult H;if(W->LineTraceSingleByChannel(H,From,To,ECC_Visibility))return H.ImpactPoint;return To;
}
// Captured cuts can turn well over 40 degrees between rendered frames.
// Subdivide the shaft rotation instead of cutting chords through the arc.
static void TraceMeleeEdge(TArray<Wake>& Trail,const FTransform& Tool,float Delta,float Inner,float Outer,float Life){
 const V Grip=Tool.GetLocation(),Axis=Tool.GetUnitAxis(EAxis::Z);
 if(!Trail.IsEmpty()){
  const auto Previous=Trail.Last();
  if(!FMath::IsNearlyEqual(Previous.Life+Delta,Life,.0001f)){
   Trail.Reset(); // a different stroke
  }else{
   const V From=(Previous.Outer-Previous.Inner).GetSafeNormal();
   const V Base=Previous.Inner-From*Inner;
   const FQuat Turn=FQuat::FindBetweenNormals(From,Axis);
   const int Steps=FMath::Clamp(FMath::CeilToInt(Turn.GetAngle()/.15),1,14);
   for(int I=1;I<Steps;I++){
    const float T=float(I)/Steps;
    const V At=FMath::Lerp(Base,Grip,T);
    const V Shaft=FQuat::Slerp(FQuat::Identity,Turn,T).RotateVector(From);
    Trail.Add({At+Shaft*Inner,At+Shaft*Outer,Life-Delta*(1-T)});
   }
  }
 }
 Trail.Add({Grip+Axis*Inner,Grip+Axis*Outer,Life});
}
void FRoadGame::Update(float Dt){
 Frame++;Dt=FMath::Min(.05f,Dt);LastDt=Dt;
 if(Proof)Test();
 if(!Proof&&Frame>90&&PC->GetLocalPlayer()&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){
  bool Active=GEngine->GameViewport->Viewport->HasFocus();
  if(HaveFocus&&!Active&&Menu==Play)SetPage(Pause);
  HaveFocus=Active;
 }
 if(Menu==Confirm&&(ConfirmTime-=Dt)<=0)Button(902);
 AgeXP(Dt);AgeSupplies(Dt);
 Audio(Dt);
 if(Menu==Conversation)TalkTick(Dt);
 if(Camp)CampNet(Dt);
 LastMasterTick(Dt);
 if(TitleVisible()){TitleCamera(Dt);return;}
 if(Menu==Bag){FittingTime+=Dt;CaptureGear();DirtyPortrait=false;}
 if((Menu!=Play&&!CampActive())||Done)return;
 PracticeMeter.Advance(Dt);
 Time+=Dt;ToastTime-=Dt;Shake=FMath::Max(0.f,Shake-55*Dt);
 TickPing();
 if(Host->Wheel)Host->Wheel->AddLocalRotation(FRotator(0,0,Dt*24));
 if(Host->Sails)Host->Sails->AddLocalRotation(FRotator(0,0,Dt*21.5f));
 for(int I=0;I<Host->Glints.Num();I++){
  float T=Time*(.71f+I*.17f)+I*2;Host->Glints[I]->SetWorldLocation(V(39*S(T*.91),68*C(T*.58),27*S(T*1.67)));
 }
 // The movement component ticks independently from the game clock.
 // Its time scale must follow contact frames to keep planted feet in place.
 const bool Freeze=Stop>0;
 if(Freeze){Stop-=Dt;Dt*=.12;}
 for(auto& U:Units)U.Body->CustomTimeDilation=Freeze?.12f:1.f;
 Counter-=Dt;Brand-=Dt;AfterRoll-=Dt;FlickTime-=LastDt;
 if(Units[0].Mode==Roll)AfterRoll=3;
 if(!CampActive())Survey(Dt);
 const bool OutsideCamp=!CampActive();
 WildTick(Dt,OutsideCamp);
 SwimSchools(Dt,OutsideCamp);
 ChainTick(Dt);GameTick(Dt);
 if(CampActive())CampFrame(Dt);
 if(AtSea&&Sheet.Skiff>0&&!Passage)Corsairs(Dt);
 else if(RaidSite>=0||!Salvos.IsEmpty()||HullHealth>0)CastOff();
 if(!CampActive())for(int I=1;I<Units.Num();I++)if(!Units[I].Wild()&&(V::DistSquared(Units[I].Feet(),Units[0].Feet())<14800.*14800||Units[I].Aggro))EnemyTick(I,Dt);
 const V ViewRay=Host->Eye->GetActorForwardVector(),EyeAt=Host->Eye->GetActorLocation();
 const V PlayerAt=Units[0].Feet();
 for(Unit& U:Units){
  if(U.Type&&U.Body->IsHidden())continue;
  // Keep nearby motion and combat at frame rate. Budget visual pose
  // updates separately from AI, damage and the simulation clock.
  const V Root=U.Feet();
  const float Range=V::Dist(Root,PlayerAt);
  const bool ActivePose=U.Aggro||!U.Posed||U.Mode!=Idle;
  if(U.Type&&!U.Wild()&&!CampActive()){
   // A distant walk cycle doesn't need a per-frame floor sweep. Keep the
   // character motor fully responsive as soon as it enters combat range.
   auto* Motor=U.Body->GetCharacterMovement();
   const float Stride=ActivePose||Range<3600?0.f:Range<7200?.033f:.05f;
   if(Motor->GetComponentTickInterval()!=Stride)Motor->SetComponentTickInterval(Stride);
  }
  if(Range>15000+Video.Range*2400&&U.Posed&&!U.Aggro)continue;
  // Never reduce sampling within 18 m, even directly behind the camera.
  // Evaluate immediately on turning back toward a moving pack.
  const bool Behind=Range>1800&&((Root-EyeAt)|ViewRay)<0;
  const float Interval=ActivePose?0.f:Behind?.125f:
   U.Wild()?Sat((Range-2000.f)/1700.f)/20.f:Sat((Range-2300.f)/3200.f)/30.f;
  U.PoseDebt+=Dt;
  if(U.PoseDebt<Interval)continue;
  if(&U==&Units[0]&&(U.Mode==Idle||U.Mode==Draw)&&!AtSea&&!Flying&&!ChaosFall){
   U.Body->SetActorRotation(FRotator(0,U.Yaw,0));
   continue;
  }
  Pose(U,U.PoseDebt);
  if(Proof)U.LastPosedFrame=Frame;
  U.PoseDebt=0;
 }
 auto& Player=Units[0];
 // Impact is dispatched before Pose. Resolve the visual socket now, once
 // on the launch frame, so a quick cast never uses the previous wrist position.
 if(Sheet.Mage()&&Player.Weapon&&Player.Mode==Channel&&Player.Hit){
  for(auto& Shot:Shots)if(Shot.HasTip&&Shot.Age==0&&!Shot.Enemy)
   Shot.Tip=Player.Weapon->GetComponentTransform().TransformPosition(Up*88);
 }
 // Keep a suspended blow legible. The body pauses on impact, but the old
 // part of a basic swing's ribbon keeps dissipating in real time.
 const float EdgeDt=Player.Mode==Strike&&Player.Skill<0?LastDt:Dt;
 for(int I=Edge.Num()-1;I>=0;I--){Edge[I].Life-=EdgeDt;if(Edge[I].Life<=0)Edge.RemoveAt(I);}
 if(Player.Weapon&&Sheet.Style()!=2&&(Player.Mode==Strike||Player.Mode==Lunge)&&Player.Clock>Player.Impact-.135f&&Player.Clock<Player.Impact+.136f){
  auto* Blade=(Sheet.Style()==3&&Player.Off&&Player.Variant%2==1)?Player.Off:Player.Weapon;
  auto X=Sheet.FrostBlade()&&Player.FrostMesh?Player.FrostMesh->GetComponentTransform():Blade->GetComponentTransform();
  float Lengths[]={144,101,106,60,80,76,102};
  // Keep separate contacts separate, particularly alternating knives.
  const int Style=Sheet.Style();
  if(Style==5&&Player.Skill<0){
   if(Player.Alpha()>.25f&&Player.Alpha()<.61f)TraceMeleeEdge(Edge,X,EdgeDt,49,84,.105f);
  }else if((Player.Skill<0&&(Style==0||Style==1||Style==3))||(IsShadowstep(Style,BranchArt)&&Player.Mode==Lunge)){
   const float Phase=Player.Alpha(),Contact=Player.Impact/Player.Duration;
   if(Phase>Contact*.58f&&Phase<Contact+.205f){
    TraceMeleeEdge(Edge,X,EdgeDt,Style==3?18.f:30.f,Lengths[Style],Style==3?.078f:.132f);
   }
  }else Edge.Add({X.TransformPosition(Up*30),X.TransformPosition(Up*Lengths[Sheet.Style()]),.136f});
 }
 Host->GrowMeadow(Player.Feet());
 Camera(LastDt);Effects();
 if(Proof && FParse::Param(FCommandLine::Get(),TEXT("StrideFilm"))){
  const auto& P=Units[0];
  const FRotator SideView(-7.,Frame<174?112.:Frame<322?96.:75.,0.);
  const V Center=P.Feet()+Up*100+Dir(184)*12;
  Host->Eye->SetActorLocationAndRotation(Center-SideView.Vector()*328,SideView);
  Host->Eye->GetCameraComponent()->SetFieldOfView(67);
 }
}
