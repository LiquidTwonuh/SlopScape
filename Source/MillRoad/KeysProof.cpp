#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::KeysProof(){
 auto Check=[&](bool OK,const TCHAR* TestName){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD keys failed f%d %s"),Frame,TestName);
 };
 auto Event=[&](FKey Key,EInputEvent EventType){
  FInputKeyEventArgs A;A.Key=Key;A.Event=EventType;
  A.AmountDepressed=EventType==IE_Pressed?1:0;PC->InputKey(A);
 };
 auto Down=[&](FKey K){Event(K,IE_Pressed);};
 auto UpKey=[&](FKey K){Event(K,IE_Released);};
 auto Tap=[&](FKey K){Down(K);UpKey(K);};
 auto Point=[&](int Id){
  for(const auto& B:Buttons)if(B.Code==Id){Cursor=B.Bounds.GetCenter();return;}
  Check(false,TEXT("missing UI target"));Cursor={-1,-1};
 };
 auto ClickId=[&](int Id){Point(Id);Tap(EKeys::LeftMouseButton);};
 auto VerifySaved=[&](){
  Check(IsDefault(10)&&BarKeys[5]==EKeys::U&&BarKeys[9]==EKeys::G,TEXT("E restored, U/G kept"));
  Check(BarKeys[1]==EKeys::One&&KeyMods[1]==1&&IsDefault(0),TEXT("Shift 1 and plain 1"));
  Check(BarKeys[12]==EKeys::E&&KeyMods[12]==2,TEXT("Ctrl E"));
  Check(BarKeys[13]==EKeys::Q&&KeyMods[13]==5,TEXT("Alt Shift Q"));
  Check(BarKeys[15]==EKeys::Up&&BarKeys[22]==EKeys::MiddleMouseButton&&BarKeys[26]==EKeys::LeftMouseButton,TEXT("movement mouse"));
  Check(BarKeys[45]==EKeys::R&&KeyMods[45]==3,TEXT("independent lock shortcut"));
  for(int I=0;I<BindingCount;I++)for(int J=0;J<I;J++)Check(BarKeys[I]!=BarKeys[J]||KeyMods[I]!=KeyMods[J],TEXT("unique"));
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("CheckReload"))){
  if(Frame==6){
   VerifySaved();
   ROAD_LOG(Display,TEXT("ROAD keys relaunch complete"));FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Frame==4){
  LoadKeys(true);
  TArray<FString> Previous;
  for(int I=0;I<45;++I)Previous.Add(FString::FromInt(KeyMods[I])+TEXT(":")+BarKeys[I].ToString());
  ParseKeys(FString::Join(Previous,TEXT(",")),false);
  Check(IsDefault(26)&&IsDefault(45)&&KeyText(45)==TEXT("Shift+MMB"),TEXT("old default target upgrade"));
  Previous[22]=TEXT("0:MiddleMouseButton");Previous[26]=TEXT("0:LeftMouseButton");
  ParseKeys(FString::Join(Previous,TEXT(",")),false);
  Check(BarKeys[22]==EKeys::MiddleMouseButton&&BarKeys[45]==EKeys::LeftMouseButton&&KeyMods[45]==0&&
        BarKeys[26]==EKeys::MiddleMouseButton&&KeyMods[26]==1,TEXT("old custom lock and occupied ping"));
  Previous[22]=TEXT("1:MiddleMouseButton");Previous[26]=TEXT("0:MiddleMouseButton");
  ParseKeys(FString::Join(Previous,TEXT(",")),false);
  Check(IsDefault(26)&&KeyMods[22]==1&&BarKeys[45]==EKeys::MiddleMouseButton&&KeyMods[45]==2,TEXT("occupied lock chord"));
  ParseKeys(TEXT("One,Two,Three,Four,Five,U,F,Q,R,G,Six,V"),true);
  Check(BarKeys[10]==EKeys::Six&&ResolveKey(EKeys::E)<0,TEXT("original layout"));
  Locked=-1;Tap(EKeys::Escape);Check(Menu==Pause,TEXT("pause"));
 }
 if(Frame==7)ClickId(8050);
 if(Frame==12){ClickId(8010);Check(CaptureKey==10,TEXT("click interact"));}
 if(Frame==16){Tap(EKeys::E);Check(IsDefault(10)&&CaptureKey<0,TEXT("record E"));}
 if(Frame==19)ClickId(8052);
 if(Frame==22){
  Point(8001);Tap(EKeys::E);
  Check(ConflictKey==10&&IsDefault(10)&&IsDefault(1),TEXT("no silent swap"));
 }
 if(Frame==26){ClickId(8063);Check(ConflictKey<0&&IsDefault(10)&&IsDefault(1),TEXT("mouse cancel"));}
 if(Frame==29){Point(8001);Tap(EKeys::E);Tap(EKeys::Enter);Check(BarKeys[10]==EKeys::Two,TEXT("confirm"));}
 if(Frame==32)ClickId(8050);
 if(Frame==35){ClickId(8110);Check(ConflictKey==1&&BarKeys[10]==EKeys::Two,TEXT("reset warns"));}
 if(Frame==38){ClickId(8062);Check(IsDefault(10)&&IsDefault(1),TEXT("get E back"));}
 if(Frame==41){ClickId(8015);Tap(EKeys::Up);Check(BarKeys[15]==EKeys::Up,TEXT("arrow capture"));}
 if(Frame==44)ClickId(8051);
 if(Frame==47){ClickId(8022);Tap(EKeys::MiddleMouseButton);Tap(EKeys::Enter);}
 if(Frame==49){
  ClickId(8045);Down(EKeys::LeftControl);Down(EKeys::RightShift);Tap(EKeys::R);UpKey(EKeys::RightShift);UpKey(EKeys::LeftControl);
 }
 if(Frame==50)ClickId(8055);
 if(Frame==53){
  Point(8012);Down(EKeys::LeftControl);Tap(EKeys::E);UpKey(EKeys::LeftControl);
  ClickId(8013);Down(EKeys::RightAlt);Down(EKeys::LeftShift);Tap(EKeys::Q);UpKey(EKeys::LeftShift);UpKey(EKeys::RightAlt);
 }
 if(Frame==58){ClickId(8061);Check(ResetKeys,TEXT("restore confirmation"));Tap(EKeys::Escape);}
 if(Frame==61){Tap(EKeys::Escape);Check(Menu==Pause,TEXT("back to pause"));Tap(EKeys::Escape);Tap(EKeys::T);}
 if(Frame==64){
  ClickId(510);Check(CaptureKey==10,TEXT("talents click interact"));Tap(EKeys::E);
 }
 if(Frame==67){Point(501);Down(EKeys::LeftShift);Tap(EKeys::One);UpKey(EKeys::LeftShift);VerifySaved();}
 if(Frame==72){
  SetPage(Play);TrialBuild(6,0);Sandbox.Passive=true;
  Down(EKeys::RightShift);Down(EKeys::One);
  Check(Held.Contains(EKeys::Two)&&!Held.Contains(EKeys::One)&&Next==1,TEXT("shifted cast only"));
  UpKey(EKeys::RightShift);UpKey(EKeys::One);Check(Held.IsEmpty(),TEXT("release modifier first"));
  Next=-1;Tap(EKeys::One);Check(Next==0,TEXT("plain cast"));Next=-1;Buffer=0;
  Down(EKeys::Up);Check(Held.Contains(EKeys::W),TEXT("move"));UpKey(EKeys::Up);
  Down(EKeys::MiddleMouseButton);Check(Held.Contains(EKeys::LeftMouseButton)&&Locked<0,TEXT("attack"));UpKey(EKeys::MiddleMouseButton);Buffer=0;
  Locked=1;PingReady=0;Tap(EKeys::LeftMouseButton);
  Check(PingReady>Time&&Locked==1,TEXT("remapped ping keeps lock"));
  RollQueue=0;Down(EKeys::RightShift);Down(EKeys::LeftControl);Tap(EKeys::R);UpKey(EKeys::LeftControl);UpKey(EKeys::RightShift);
  Check(Locked<0&&!RollQueue,TEXT("remapped lock without roll"));
  RollQueue=0;Sheet.Faith=100;Sheet.Patron=0;
  Down(EKeys::LeftControl);Tap(EKeys::E);UpKey(EKeys::LeftControl);
  Check(!RollQueue&&Sheet.Patron==1&&Menu==Play,TEXT("ctrl invocation without roll"));
  Tap(EKeys::LeftControl);Check(RollQueue>0,TEXT("plain roll"));RollQueue=0;
  Down(EKeys::LeftShift);Down(EKeys::LeftAlt);Tap(EKeys::Q);UpKey(EKeys::LeftAlt);UpKey(EKeys::LeftShift);
  Check(Sheet.Patron==2&&Held.IsEmpty(),TEXT("two modifier invocation"));
  NearSite=WorkTarget=-1;
  Units[0].Body->SetActorLocation(V(4400,-400,467),false,nullptr,ETeleportType::TeleportPhysics);
  Sheet.Flasks=0;Tap(EKeys::E);Check(Sheet.Flasks>=3,TEXT("E actually rests at Exchange"));
  SetPage(Tree);
 }
 if(Frame==75){ClickId(531);Check(Menu==Bindings&&KeyTab==2,TEXT("talents link"));}
 if(Frame==80){
  Tap(EKeys::Escape);Check(Menu==Tree,TEXT("return to talents"));
  SetPage(Options);Edit.Volume=37;Button(8050);Tap(EKeys::Escape);
  Check(Menu==Options&&Edit.Volume==37,TEXT("preserve settings draft"));
  SetPage(Play);Tap(EKeys::K);Button(4035);Button(8055);
  Check(Menu==Bindings&&KeyTab==5,TEXT("prayer link"));Tap(EKeys::Escape);
  Check(Menu==Guild&&GuildJob==16,TEXT("return to prayer"));
  KeyButton(8050);Button(8061);Tap(EKeys::Enter);
  for(int I=0;I<BindingCount;I++)Check(IsDefault(I),TEXT("reset all"));
  ParseKeys(TEXT("One,Two,Three,Four,Five,U,F,Q,R,G,Six,V"),true);
  BindKey(10,EKeys::E);BindKey(1,EKeys::One,1);BindKey(12,EKeys::E,2);BindKey(13,EKeys::Q,5);
  BindKey(15,EKeys::Up);BindKey(22,EKeys::MiddleMouseButton);KeyButton(8062);BindKey(45,EKeys::R,3);VerifySaved();
  ROAD_LOG(Display,TEXT("ROAD keys complete"));FPlatformMisc::RequestExit(false);
 }
 for(int At:{10,14,18,24,36,46,56,69,78})if(Frame==At)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Keys-%03d.png"),Frame)),false,false);
}
