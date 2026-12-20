#include "Road.h"
#include "Story.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif
#include "Components/PointLightComponent.h"
using namespace Road;
namespace {
const int Limits[]={0,30,60,90,120,144,165,240};
void Extras(OptionSet& O,bool Write){
 auto Field=[&](const TCHAR* Key,int& N,int Min,int Max){
  if(Write)GConfig->SetInt(TEXT("MillRoad"),Key,N,GGameUserSettingsIni);
  else {GConfig->GetInt(TEXT("MillRoad"),Key,N,GGameUserSettingsIni);N=FMath::Clamp(N,Min,Max);}
 };
 Field(TEXT("Screen"),O.Mode,0,2);Field(TEXT("ResX"),O.Size.X,960,10000);Field(TEXT("ResY"),O.Size.Y,540,7000);
 Field(TEXT("Scale"),O.Scale,50,100);Field(TEXT("Preset"),O.Quality,0,3);Field(TEXT("Shadows"),O.Shadows,0,3);
 Field(TEXT("AA"),O.AA,0,3);Field(TEXT("FX"),O.Effects,0,3);Field(TEXT("Limit"),O.FPS,0,300);
 Field(TEXT("Sync"),O.Sync,0,1);Field(TEXT("FOV"),O.FOV,65,110);Field(TEXT("Master"),O.Volume,0,100);
 Field(TEXT("Music"),O.Music,0,100);Field(TEXT("Look"),O.Sensitivity,20,240);Field(TEXT("Invert"),O.Invert,0,1);
 Field(TEXT("MinimumLoot"),O.LootFloor,0,3);
 Field(TEXT("ShowMaterials"),O.ShowMaterials,0,1);
 if(!Write){O.Range=O.Grass=O.Sea=O.Mist=O.Texture=O.Quality;O.Breeze=O.Quality>0;}
 Field(TEXT("Scenery"),O.Range,0,3);Field(TEXT("Meadow"),O.Grass,0,3);
 Field(TEXT("Water"),O.Sea,0,3);Field(TEXT("Fog"),O.Mist,0,3);
 Field(TEXT("Wind"),O.Breeze,0,1);Field(TEXT("Texture"),O.Texture,0,3);
 for(const auto& Setting:HudSettings)Field(Setting.Key,O.*Setting.Value,0,Setting.Context?2:1);
 if(Write)GConfig->Flush(false,GGameUserSettingsIni);
}
}
void FRoadGame::SetupOptions(){
 LoadKeys();
 bool ShowFPS=false;
 if(!Proof)GConfig->GetBool(TEXT("MillRoad"),TEXT("ShowFPS"),ShowFPS,GGameUserSettingsIni);
 FrameMeter.Set(ShowFPS);
 auto* User=GEngine->GetGameUserSettings();
 FIntPoint Native=User->GetDesktopResolution();
#if PLATFORM_WINDOWS
 // The offscreen Slate startup window and the desktop can have different sizes.
 DEVMODEW Desktop={};Desktop.dmSize=sizeof(Desktop);
 if(::EnumDisplaySettingsW(nullptr,ENUM_CURRENT_SETTINGS,&Desktop))
  Native=FIntPoint(Desktop.dmPelsWidth,Desktop.dmPelsHeight);
#endif
 if(Native.X<960)Native=FIntPoint(1920,1080);
 Video.Size=Native;
 for(FIntPoint R:{FIntPoint(1280,720),FIntPoint(1600,900),FIntPoint(1920,1080),FIntPoint(2560,1440),FIntPoint(3200,1800),FIntPoint(3840,2160)})
  if(R.X<=Native.X&&R.Y<=Native.Y&&FMath::Abs(double(R.X)/R.Y-double(Native.X)/Native.Y)<.05)Sizes.AddUnique(R);
 if(Sizes.IsEmpty()&&Native.X>1280)Sizes.Add(FIntPoint(1280,720));
 Sizes.AddUnique(Native);
 if(!Proof)Extras(Video,false);
 if(!Sizes.Contains(Video.Size))Video.Size=Native;
 if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("ForceRes"))){
  int X=Native.X,Y=Native.Y;
  FParse::Value(FCommandLine::Get(),TEXT("ResX="),X);
  FParse::Value(FCommandLine::Get(),TEXT("ResY="),Y);
  Video.Size=FIntPoint(X,Y);Video.Mode=2;Video.FPS=FParse::Param(FCommandLine::Get(),TEXT("RoadPerf"))?0:60;
 }
 Edit=Video;Apply(false);
}
void FRoadGame::Apply(bool Commit){
 auto* User=GEngine->GetGameUserSettings();
 if(Edit.Mode==1&&!Proof)Edit.Size=Sizes.Last();
 {
  User->SetFullscreenMode(EWindowMode::Type(Edit.Mode));
  User->SetScreenResolution(Edit.Size);User->ApplyResolutionSettings(false);
 }
 User->SetOverallScalabilityLevel(Edit.Quality);User->SetShadowQuality(Edit.Shadows);User->SetAntiAliasingQuality(Edit.AA);
 User->SetVisualEffectQuality(Edit.Effects);User->SetPostProcessingQuality(Edit.Effects);
 User->SetViewDistanceQuality(Edit.Range);User->SetTextureQuality(Edit.Texture);
 User->SetFoliageQuality(Edit.Grass);
 User->SetResolutionScaleValueEx(Edit.Scale);User->SetVSyncEnabled(Edit.Sync!=0);User->SetFrameRateLimit(Edit.FPS);
 User->ApplyNonResolutionSettings();
 auto Set=[](const TCHAR* Key,int N){if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Key))Var->Set(N,ECVF_SetByCode);};
 // Use the explicit distances in TuneWorld, without multiplying by
 // a second hidden scalability factor.
 Set(TEXT("r.ViewDistanceScale"),1);
 Set(TEXT("r.VolumetricFog"),Edit.Mist?1:0);
 Set(TEXT("r.VolumetricFog.GridPixelSize"),Edit.Mist==3?8:Edit.Mist==2?12:18);
 Set(TEXT("r.VolumetricFog.GridSizeZ"),Edit.Mist==3?96:Edit.Mist==2?64:40);
 Host->TuneWorld(Edit.Range,Edit.Grass,Edit.Sea,Edit.Mist,Edit.Shadows);
 Set(TEXT("r.Shadow.MinResolution"),8);Set(TEXT("r.Shadow.FadeResolution"),16);
 if(auto* Var=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.RadiusThreshold")))Var->Set(.005f,ECVF_SetByCode);
 Set(TEXT("r.ScreenPercentage"),Edit.Scale);Set(TEXT("t.MaxFPS"),Edit.FPS);Set(TEXT("r.VSync"),Edit.Sync);
 Set(TEXT("r.AntiAliasingMethod"),Edit.AA==0?0:(Edit.AA==1?1:2));
 for(auto& A:Voices)if(A.Channel.IsValid())A.Channel->SetVolumeMultiplier(A.Volume*Edit.Volume*.01f*(A.Music?Edit.Music*.01f:1.f));
 if(Commit){
  Video=Edit;
  if(!Proof){User->ConfirmVideoMode();User->SaveSettings();Extras(Video,true);}
 }
 ROAD_LOG(Display,TEXT("ROAD options %dx%d mode %d scale %d AA %d save %d"),Edit.Size.X,Edit.Size.Y,Edit.Mode,Edit.Scale,Edit.AA,Commit?1:0);
}
void FRoadGame::Change(int I,int D){
 auto Cycle=[D](int N,int Count){return (N+D+Count)%Count;};
 auto Slide=[D](int N,int A,int B,int Step=5){return FMath::Clamp(N+Step*D,A,B);};
 Row=I;
 switch(I){
 case 0:Edit.Mode=Cycle(Edit.Mode,3);if(Edit.Mode==1)Edit.Size=Sizes.Last();break;
 case 1:Edit.Size=Sizes[Cycle(Sizes.IndexOfByKey(Edit.Size),Sizes.Num())];if(Edit.Mode==1)Edit.Mode=2;break;
 case 2:Edit.Scale=Slide(Edit.Scale,50,100);break;
 case 3:{int N=0;while(N<7&&Limits[N]!=Edit.FPS)N++;Edit.FPS=Limits[Cycle(N,8)];break;}
 case 4:Edit.Sync=1-Edit.Sync;break;
 case 5:Edit.FOV=Slide(Edit.FOV,65,110);break;
 case 6:Edit.Quality=Cycle(Edit.Quality,4);Edit.AA=Edit.Effects=Edit.Shadows=Edit.Range=Edit.Grass=Edit.Sea=Edit.Mist=Edit.Texture=Edit.Quality;Edit.Breeze=Edit.Quality>0;break;
 case 7:Edit.Shadows=Cycle(Edit.Shadows,4);break;
 case 8:Edit.AA=Cycle(Edit.AA,4);break;
 case 9:Edit.Effects=Cycle(Edit.Effects,4);break;
 case 10:Edit.Volume=Slide(Edit.Volume,0,100);break;
 case 11:Edit.Music=Slide(Edit.Music,0,100);break;
 case 12:Edit.Sensitivity=Slide(Edit.Sensitivity,20,240,10);break;
 case 13:Edit.Invert=1-Edit.Invert;break;
 case 14:Edit.Range=Cycle(Edit.Range,4);break;
 case 15:Edit.Grass=Cycle(Edit.Grass,4);break;
 case 16:Edit.Sea=Cycle(Edit.Sea,4);break;
 case 17:Edit.Mist=Cycle(Edit.Mist,4);break;
 case 18:Edit.Breeze=1-Edit.Breeze;break;
 case 19:Edit.Texture=Cycle(Edit.Texture,4);break;
 default:
  if(I>=OptionRows[HudTab]&&I<OptionRows[OptionTabs]){
   const auto& Setting=HudSettings[I-OptionRows[HudTab]];
   int& Value=Edit.*Setting.Value;
   Value=Cycle(Value,Setting.Context?3:2);
  }
  break;
 }
}
void FRoadGame::SetPage(int P){
 SwordPanel=0;
 if(P!=Journal)MasterDesk=-1;
 JournalHunt=-1;
 if(Menu==LastMasterPage&&P!=LastMasterPage)LastMasterExit();
 if(Menu==Conversation&&P!=Conversation)TalkExit();
 if(CampActive()&&P!=Play&&P!=Pause&&P!=Options&&P!=Confirm&&P!=Bindings&&P!=TitleScreen)return;
 if(P==Play||P==TitleScreen)FrontOptions=false;
 CancelTrade();WorkTarget=-1;GuildItem=-1;
 if(Menu==Bag&&P!=Bag&&Units.Num()){if(Softbox)Softbox->SetVisibility(false);Units[0].Posed=false;Pose(Units[0],0);Mannequin=Unit();WeaponGlow(Units[0],Host->Eye->GetActorLocation(),Time);}
 if(P!=Market)Shop=0;
 ClearInput();FinishCapture();KeyFeedback.Empty();Wardrobe=false;Menu=P;Buttons.Reset();Row=0;Tab=0;Held.Reset();Buffer=0;BindSlot=-1;
 if(P!=Play){Prime=-1;RollQueue=JumpQueue=Parry=0;Guard=false;}
 if(P==Options)Edit=Video;
 TakeHeld=0;
 if(P==Bag){PackPage=FMath::Max(0,Selected/50);DirtyPortrait=true;FittingTime=Time;}
 if(P==Lab){
  TrialStyle=Sheet.Style();TrialTier=Sheet.Kit[5].Tier;Sandbox.EditMonkRank=Sheet.MonkStaff();
  Sandbox.Level=Sheet.Level;LabNote.Empty();
 }
  MonkPage=P==Tree&&Sheet.MonkKnown()&&Sheet.MonkStaff();
  if(P==Tree){PerkPage=false;InspectFamily(Sheet.Style());}
 PC->bShowMouseCursor=P!=Play;
 if(P==Play)PC->SetInputMode(FInputModeGameOnly());
 else PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
 for(auto* Group:{&Units,&Servants})for(auto& U:*Group){
  const bool Puppet=CampActive()&&!CampHosting()&&Group==&Units&& &U!=&Units[0];
  U.Body->GetCharacterMovement()->SetComponentTickEnabled(!U.Wild()&&!Puppet&&(P==Play||CampActive()));
 }
 if(P!=Play&&Units.Num()&&Units[0].Mode==Draw)Units[0].Start(Idle,1);
}
void FRoadGame::Button(int Id){
 if(Menu==Journal&&Id>=9870&&Id<=9879){FrostButton(Id);return;}
 if(Menu==Tree&&Id>=9830&&Id<=9835){SwordButton(Id);return;}
 if(Menu==Training&&Id>=9800&&Id<=9815){TrainingButton(Id);return;}
 if(Menu==Tree&&Id>=9600&&Id<=9603){
  if(!Sheet.MonkKnown())return;
  if(Id==9600){
   SwordPanel=0;CancelDrag();FinishCapture();PickingArt=BindSlot=-1;KeyFeedback.Empty();MonkPage=!MonkPage;Buttons.Reset();
  }else if(MonkPage&&Sheet.TrainMonk(Id-9601)){Sound(TEXT("point"));Save(false);}
  return;
 }
 if(Id==9699||(Menu==Smithy&&Id>=9700&&Id<=9755)){SmithButton(Id);return;}
 if(Menu==Bag&&Id>=9600&&Id<9700){
  PackButton(Id);
  if(Id<9603&&!Proof)Extras(Video,true);
  return;
 }
 if(Menu==LastMasterPage){LastMasterButton(Id);return;}
 if(Menu==Journal&&Id>=9670&&Id<=9675){
  const bool Ash=(Id&1)!=0;
  if(ShowContracts||!HuntVisible(Ash))return;
  if(Id>=9674){VisitHuntGiver(Ash);return;}
  if(Id>=9672){JournalHunt=JournalHunt==int(Ash)?-1:int(Ash);Buttons.Reset();return;}
  if(!(Sheet.Marks&(Ash?Hero::AshClosed:Hero::ReefClosed)))PinHunt(Ash);
  Save(false);return;
 }
 if(Menu==Conversation){if(Id>=9000&&Id<9500)TalkButton(Id);return;}
 if((Id>=8000&&Id<8150)||(Menu==Tree&&Id==531)){KeyButton(Id);return;}
 if(Menu==Tree&&(Id==510||Id==511)){KeyButton(8000+Id-500);return;}
 if(Menu==Tree&&Id==534){
  if(BrowseStyle<0||BrowseStyle>=7)return;
  PickingArt=BindSlot=-1;
  if(BrowseStyle!=Sheet.Style()){
   KeyFeedback=FString(TEXT("Equip "))+Styles[BrowseStyle]+TEXT(" to use this Unique.");
  }else if(Flying||AtSea||CampActive()||Units[0].Dead()){
   KeyFeedback=TEXT("Unique abilities are available on foot in solo play.");
  }else if(Aura<0&&Mana<10){
   KeyFeedback=TEXT("You need 10 MP to activate this Unique.");
  }else{
   const int PreviousAura=Aura;
   ToggleAura();
   KeyFeedback=Aura==PreviousAura?Detail:FString(Auras[BrowseStyle].Name)+(Aura<0?TEXT(" dismissed."):TEXT(" active."));
  }
  return;
 }
 if(Menu==TitleScreen){FrontAction(Id);return;}
 if(Menu==Pause&&Id==5820){LeaveCamp();return;}
 if(Menu==Options&&Tab==HudTab&&Id>=940&&Id<940+3*int(UE_ARRAY_COUNT(HudSettings))){
  const int Index=(Id-940)/3,Choice=(Id-940)%3;
  const auto& Setting=HudSettings[Index];
  Row=OptionRows[Tab]+Index;
  if(Choice<2||Setting.Context)Edit.*Setting.Value=Choice;
  return;
 }
 if(CampActive()&&Id!=1&&Id!=2&&Id!=6&&Id!=7&&!(Id>=50&&Id<50+OptionTabs)&&!(Id>=100&&Id<OptionsEnd)&&!(Id>=900&&Id<904))return;
 if(Menu==Bag&&Id>=7000&&Id<7140){WearLook(Id);return;}
 if(Id==860){
  ShowContracts=false;SelectedStory=Story::Pinned(*this);
  JournalTier=SelectedStory>=0?SelectedStory/10:Region;
  JournalNote.Empty();SetPage(Journal);
  if(TrackReef())JournalHunt=int(AshTracked());
  else if(FrostTracked()){JournalHunt=2;JournalTier=3;}
  return;
 }
 if(Id==861){SetPage(Guild);return;}
 if(Id>=3000&&Id<4000){QuestButton(Id);return;}
 if(Id>=4000&&Id<5000){GuildButton(Id);return;}
 if(Menu==Tree&&Id>=540&&Id<547){
  InspectFamily(Id-540);
  Sound(TEXT("point"),.15f);return;
 }
 if(Menu==Stats&&Id>=550&&Id<557){SetPage(Tree);MonkPage=false;InspectFamily(Id-550);return;}
 if(Menu==Stats&&Id==550+Hero::MonkFamily&&Sheet.MonkKnown()){SetPage(Tree);MonkPage=true;return;}
 int PathStyle=Menu==Tree&&BrowseStyle>=0&&BrowseStyle<7?BrowseStyle:Sheet.Style();
 if(Menu==Lab&&Id==FFrameMeter::ButtonId){
  FrameMeter.Set(!FrameMeter.Enabled);
  if(!Proof){
   GConfig->SetBool(TEXT("MillRoad"),TEXT("ShowFPS"),FrameMeter.Enabled,GGameUserSettingsIni);
   GConfig->Flush(false,GGameUserSettingsIni);
  }
  return;
 }
 if(Menu==Lab&&Id>=1500){SandboxButton(Id);return;}
 if(Menu==Tree&&(Id==532||Id==533)){
  PerkPage=Id==533;PickingArt=BindSlot=-1;KeyFeedback.Empty();Buttons.Reset();return;
 }
 if(Menu==Tree&&PathStyle==4&&Id>=630&&Id<633){
  if(Sheet.Bonded(Id-629)){
   CallBeast(Id-629);BindSlot=PickingArt=-1;
   KeyFeedback=Sheet.Style()==4?TEXT("Companion called"):TEXT("Companion selected. Equip a bow to call it.");
  }
  return;
 }
 if(Menu==Tree&&Id>=600&&Id<620){
  int Art=Id-600;InspectSkill=Art;KeyFeedback.Empty();
  if(!SkillReady(PathStyle,Art)){
   KeyFeedback=TEXT("Trains at rank ")+FString::FromInt(ArtRank(PathStyle,Art));
   BindSlot=PickingArt=-1;return;
  }
  if(BindSlot>=0){
   ChangeLayout(PathStyle,Art,BindSlot);BindSlot=PickingArt=-1;return;
  }
  PickingArt=PickingArt==Art?-1:Art;return;
 }
 if(Id>=1000&&Id<1256){Travel(Id-1000);return;}
 if(Id>=1300&&Id<1400){Barter(Id-1300);return;}
 if(Id==9){SetPage(Chart);return;}
 if(Id==1){SetPage(Play);return;}
 if(Id==2){SetPage(Options);return;}
 if(Id==3){SetPage(Bag);return;}
 if(Id==4){SetPage(Tree);return;}
 if(Id==5){SetPage(Lab);return;}
 if(Id==6){Save(false);FPlatformMisc::RequestExit(false);return;}
 if(Id==7){SetPage(FrontOptions?TitleScreen:Pause);return;}
 if(Id==8){SetPage(Stats);return;}
 if(Menu==Tree&&Id>=500&&Id<510){
  int Slot=Id-500;
  if(PickingArt<0&&BindSlot<0){
   BindSlot=Slot;InspectSkill=Sheet.Order[PathStyle][Slot];KeyFeedback.Empty();return;
  }
  ChangeLayout(PathStyle,PickingArt>=0?PickingArt:Sheet.Order[PathStyle][BindSlot],Slot);
  BindSlot=PickingArt=-1;return;
 }
 if(Menu==Tree&&Id>=520&&Id<526){
  int Node=Id-520;
  if(Sheet.Points>0&&Sheet.CanLearn(PathStyle,Node)){
   Sheet.Nodes[PathStyle]|=1<<Node;Sheet.Points--;Sound(TEXT("point"));Save(false);
  }
  return;
 }
 if(Menu==Tree&&Id==530){
  // Restoring a trial always restores the original Sheet and point pool.
  for(int I=0;I<6;I++)if(Sheet.Nodes[PathStyle]&(1<<I))Sheet.Points++;
  Sheet.Nodes[PathStyle]=0;
  for(auto& Rank:Sheet.Perks[PathStyle]){Sheet.Points+=Rank;Rank=0;}
  Save(false);return;
 }
 if(Id==900){
  if(Edit.Size!=Video.Size||Edit.Mode!=Video.Mode){ConfirmTime=15;Apply(false);SetPage(Confirm);}
  else{Apply(true);SetPage(FrontOptions?TitleScreen:Pause);}return;
 }
 if(Id==901){Apply(true);SetPage(FrontOptions?TitleScreen:Pause);return;}
 if(Id==902){Edit=Video;Apply(false);SetPage(Options);return;}
 if(Id==903){
  if(Tab==HudTab){
   const OptionSet Defaults;
   for(const auto& Setting:HudSettings)Edit.*Setting.Value=Defaults.*Setting.Value;
  }else{
   Edit=OptionSet();Edit.Size=Sizes.Last();
  }
  return;
 }
 if(Id>=50&&Id<50+OptionTabs){Tab=Id-50;Row=OptionRows[Tab];return;}
 if(Id>=100&&Id<OptionsEnd){Change((Id-100)/2,Id%2?1:-1);return;}
 if(Id>=200&&Id<250){
  GuildItem=-1;
  const int Index=PackPage*50+Id-200;
  Selected=Index<Sheet.PackUsed()?Index:-1;
  return;
 }
 if(Id==252||Id==253){PortraitAngle+=Id==252?-35:35;DirtyPortrait=true;return;}
 if(Id==250&&Sheet.Items.IsValidIndex(Selected)){
  GuildItem=-1;Gear& G=Sheet.Items[Selected];Swap(G,Sheet.Kit[G.Slot]);Sync();DirtyPortrait=true;Save(false);Sound(TEXT("point"));return;
 }
 if(Id==251&&Sheet.Items.IsValidIndex(Selected)&&Sheet.Items[Selected].Power>0){
  if(Sheet.Items[Selected].Bound()){Notice(TEXT("Bound weapon"));return;}
  GuildItem=-1;Sheet.Coins+=Sheet.Items[Selected].Power*2;Sheet.Items.RemoveAt(Selected);Selected=FMath::Max(Selected-1,0);Save(false);return;
 }
 if(Id>=300&&Id<303&&Sheet.Points>0){
  int& P=Sheet.Perks[PathStyle][Id-300];if(P<5){P++;Sheet.Points--;Sound(TEXT("point"));Save(false);}return;
 }
 if(Id>=320&&Id<325&&Sheet.StatPoints>0){
  Sheet.Attributes[Id-320]++;Sheet.StatPoints--;Units[0].Max=Sheet.HP();Save(false);return;
 }
 if(Id>=400&&Id<449){TrialBuild((Id-400)/7,(Id-400)%7);return;}
 if(Id==450&&Trial)LeaveTrial();
}
void FRoadGame::Input(const FKey& K,EInputEvent E,float Amount){
 if(K==EKeys::MouseX||K==EKeys::MouseY){
  if(Menu==Play){
   float Delta=Amount*Video.Sensitivity*.00149f*(1-.47f*Scope);
   if(K==EKeys::MouseX&&Locked>0&&!SoftTarget()){
    if(FlickTime<=0)Flick=0;
    Flick+=Amount;FlickTime=.2;
    if(FMath::Abs(Flick)>90){CycleTarget(Flick);Flick=0;}
   }
   if(K==EKeys::MouseX&&(Locked<0||SoftTarget()))Yaw=FMath::UnwindDegrees(Yaw+Delta);
   if(K==EKeys::MouseY)Pitch=FMath::Clamp(Pitch+Delta*(Video.Invert?-1:1),-70.f,54.f);
  }
  return;
 }
 if(E==IE_Axis||E==IE_Repeat||!Units.Num())return;
 if(KeyInput(K,E))return;
 DispatchKey(K,ResolveKey(K));
}
void FRoadGame::DispatchKey(FKey K,int ActionId){
 if(K==EKeys::MouseScrollUp||K==EKeys::MouseScrollDown){
  const bool UpWheel=K==EKeys::MouseScrollUp;
  if(Menu==Bag&&!Wardrobe){PackButton(UpWheel?9603:9604);return;}
  if(Menu==Play&&!Flying&&!AtSea&&!CampActive()&&!Units[0].Dead()&&CycleLoot(UpWheel?-1:1))return;
 }
 if(Passage&&Menu==Play&&K!=EKeys::F12&&K!=EKeys::Escape){if(ActionId==10)PassageTick(8);return;}
 if(Menu==LastMasterPage&&K!=EKeys::LeftMouseButton){LastMasterInput(K);return;}
 if(Menu==Conversation||Menu==LastMasterPage){
  if(K!=EKeys::LeftMouseButton){TalkInput(K);return;}
  float X,Y;if(!Proof&&PC->GetMousePosition(X,Y))Cursor=FVector2D(X,Y);
  for(const auto& B:Buttons)if(B.Bounds.IsInside(Cursor)){int Code=B.Code;Button(Code);return;}
  return;
 }
 if(Menu==TitleScreen){
  if(K==EKeys::F12){FPlatformMisc::RequestExit(false);return;}
  if(K==EKeys::F11&&!CampJoining()){
   FrontOptions=true;SetPage(Options);Edit=Video;Edit.Mode=Video.Mode==1?2:1;
   Edit.Size=Edit.Mode==2?Sizes[0]:Sizes.Last();Button(900);return;
  }
  FrontInput(K);return;
 }
 if(!CampActive()&&ActionId==41&&(Menu==Play||(Menu==Lab&&!K.IsMouseButton()))){ToggleFlight();return;}
 if(K==EKeys::F12){Button(6);return;}
 if(Menu==Smithy&&K==EKeys::Escape){SmithButton(9744);return;}
 if(Menu==Confirm){if(K==EKeys::Escape){Button(902);return;}if(K==EKeys::Enter){Button(901);return;}}
 else{
  if(K==EKeys::Escape||(ActionId==44&&(Menu==Play||(Menu==Pause&&!K.IsMouseButton())))){
   if(Menu==Tree&&SwordPanel){SwordPanel=0;Buttons.Reset();return;}
   if(Menu==Bag&&Wardrobe){WearLook(7000);return;}
   if(Menu==Play&&VaultAiming()){LowerVault();return;}
   if(Menu==Play&&TravelAim.Slot>=0){TravelAim={};Buffer=0;Next=Prime=-1;return;}
   if(Prime>=0&&Menu==Play){if(Next==Prime){Next=-1;Buffer=0;}Prime=-1;return;}
   if(Menu==Play&&Locked>0){Locked=-1;return;}
   SetPage(Menu==Play?Pause:Menu==Options?(FrontOptions?TitleScreen:Pause):Play);return;
  }
  if(K==EKeys::F11){Edit=Video;Edit.Mode=Video.Mode==1?2:1;Edit.Size=Edit.Mode==2?Sizes[0]:Sizes.Last();Button(900);return;}
  const int Destinations[]={Bag,Stats,Tree,Guild,Journal,Chart,Lab};
  const bool Nav=Menu==Play||(!K.IsMouseButton()&&Menu!=Options);
  int Toggle=Nav&&ActionId>=34&&ActionId<=40?Destinations[ActionId-34]:0;
  if(Toggle&&(CampActive()||TitleVisible()))return;
  if(Toggle==Journal&&Menu!=Journal){Button(860);return;}
  if(Toggle){SetPage(Toggle==Menu?Play:Toggle);return;}
 }
 const int Skill=ActionId>=0&&ActionId<10?ActionId:-1;
 if(Menu!=Play){
  if(Menu==Tree&&Skill>=0&&!K.IsMouseButton()){if(!MonkPage)Button(500+Skill);return;}
  if(K==EKeys::LeftMouseButton){
   float X,Y;if(!Proof&&PC->GetMousePosition(X,Y))Cursor=FVector2D(X,Y);
   for(const auto& B:Buttons)if(B.Bounds.IsInside(Cursor)){int Code=B.Code;Button(Code);return;}
  }
  if(Menu==Pause&&K==EKeys::Enter){SetPage(Play);return;}
  if(Menu==Options){
   const int First=OptionRows[Tab],Count=OptionRows[Tab+1]-First;
   if(K==EKeys::Tab)Button(50+(Tab+1)%OptionTabs);
   if(K==EKeys::Down)Row=First+(Row-First+1)%Count;
   if(K==EKeys::Up)Row=First+(Row-First+Count-1)%Count;
   if(K==EKeys::Left||K==EKeys::Right)Change(Row,K==EKeys::Left?-1:1);
   if(K==EKeys::Enter)Button(900);
  }else if(Menu==Bag&&Wardrobe){
   if(K==EKeys::Tab)WearLook(7001+(1-LookPage));
   if(K==EKeys::Left||K==EKeys::Right)Button(K==EKeys::Left?252:253);
   const FKey TierKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
   for(int I=0;I<7;I++)if(K==TierKeys[I])WearLook(7010+I);
  }else if(Menu==Bag){if(HoveredSlot>=0&&HoveredSlot!=Selected)return;if(ActionId==10&&!K.IsMouseButton())Button(250);else if(K==EKeys::R&&!ModifierBits())Button(251);}
  else if(Menu==Lab&&Sandbox.Page==0){
   if(K==EKeys::Down||K==EKeys::Up)TrialTier=(TrialTier+(K==EKeys::Down?1:6))%7;
   if(K==EKeys::Left||K==EKeys::Right)TrialStyle=(TrialStyle+(K==EKeys::Right?1:6))%7;
   if(K==EKeys::Enter)TrialBuild(TrialTier,TrialStyle);
  }
  return;
 }
 if(ActionId>=0)ActionInput(K,ActionId);
}
