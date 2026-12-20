#include "Road.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "UnrealClient.h"

using namespace Road;
namespace {
// Reject partial and ambiguous addresses before asking the wire to connect.
// The transport separately enforces a private network for both peers.
bool ReadAddress(const FString& Value){
 if(Value.Len()<7||Value.Len()>15)return false;
 int Field=0,Places=0,Number=0;
 for(auto Ch:Value){
  if(Ch=='.'){
   if(!Places||++Field>3)return false;
   Places=Number=0;
  }else{
   if(Ch<'0'||Ch>'9'||(Places&&!Number)||++Places>3)return false;
   Number=Number*10+Ch-'0';
   if(Number>255)return false;
  }
 }
 return Places>0&&Field==3;
}
}

void FRoadGame::ReadProfiles(){
 for(int I=0;I<5;I++){
  Hero PlayerInfo;
  auto& Slot=SaveRows[I];
  Slot=PortraitSlot();
  if(SlotInfo(I+1,PlayerInfo)){
   Slot.Level=PlayerInfo.Level;
   Slot.Weapon=PlayerInfo.Kit[5];
   Slot.RegionId=Sites.IsValidIndex(PlayerInfo.Refuge)?Sites[PlayerInfo.Refuge].Tier:0;
  }else if(SlotUsed(I+1))Slot.Level=-1;
 }
}

void FRoadGame::ShowTitle(){
 SavePicker=false;Resetting=-1;
 FrontChoice=AddressCaret=0;
 FrontOptions=AddressPage=AddressSelected=false;
 EntryError.Reset();
 TitleOpened=FPlatformTime::Seconds();
 FrontCursor=Cursor;
 SetPage(TitleScreen);
}

void FRoadGame::FrontAction(int Code){
 if(Menu!=TitleScreen)return;
 if(SavePicker){
  Buttons.Reset();
  if(Code==5814){
   if(Resetting>=0){FrontChoice=Resetting;Resetting=-1;}
   else {SavePicker=false;FrontChoice=0;}
   EntryError.Reset();return;
  }
  if(Resetting>=0){
   if(Code==5840){
    if(!ResetSlot(Resetting+1))EntryError=TEXT("Could not back up this slot. No changes made.");
    FrontChoice=Resetting;Resetting=-1;ReadProfiles();
   }
   return;
  }
  if(Code>=5830&&Code<5835&&SaveRows[Code-5830].Level!=0){
   EntryError.Reset();Resetting=Code-5830;FrontChoice=0;return;
  }
  if(Code>=5821&&Code<5826){
   FrontChoice=Code-5821;
   if(SaveRows[FrontChoice].Level<0){EntryError=TEXT("Unreadable save. Reset this slot to use it.");return;}
   ChooseSlot(FrontChoice+1);
  }
  return;
 }
 if(Code==5814){
  if(CampJoining()){LeaveCamp();return;}
  AddressPage=false;FrontChoice=2;EntryError.Reset();
  return;
 }
 if(CampJoining())return;
 switch(Code){
 case 5800:
  Buttons.Reset();SavePicker=true;Resetting=-1;ReadProfiles();
  FrontChoice=0;EntryError.Reset();break;
 case 5801:
  if(!OpenCamp(true,FString()))EntryError=CampStatus();
  break;
 case 5802:
  FrontChoice=0;AddressPage=true;AddressCaret=PeerAddress.Len();
  AddressSelected=!PeerAddress.IsEmpty();EntryError.Reset();Buttons.Reset();break;
 case 5803:FrontOptions=true;FrontChoice=3;SetPage(Options);break;
 case 5804:FPlatformMisc::RequestExit(false);break;
 case 5810:
  FrontChoice=0;AddressCaret=PeerAddress.Len();AddressSelected=false;break;
 case 5811:{
  FString Pasted;
  FPlatformApplicationMisc::ClipboardPaste(Pasted);
  Pasted.TrimStartAndEndInline();
  if(!ReadAddress(Pasted)){
   EntryError=TEXT("Copy just the four numbers and dots of the host address.");return;
  }
  PeerAddress=Pasted;AddressCaret=PeerAddress.Len();
  EntryError.Reset();AddressSelected=false;FrontChoice=0;break;
 }
 case 5812:
  if(!ReadAddress(PeerAddress)){
   EntryError=TEXT("Enter all four parts of the host address.");FrontChoice=0;return;
  }
  EntryError.Reset();AddressSelected=false;
  if(!OpenCamp(false,PeerAddress))EntryError=CampStatus();
  break;
 default:break;
 }
}

void FRoadGame::FrontInput(const FKey& Key){
 using Keys=EKeys;
 if(Key==Keys::Escape||Key==Keys::RightMouseButton){
  if(AddressPage||SavePicker)FrontAction(5814);
  return;
 }
 if(Key==Keys::LeftMouseButton){
  float X,Y;if(!Proof&&PC->GetMousePosition(X,Y))Cursor=FVector2D(X,Y);
  for(const auto& B:Buttons)if(B.Bounds.IsInside(Cursor)){int Id=B.Code;FrontAction(Id);return;}
  return;
 }
 if(CampJoining())return;
 if(Key==Keys::Up||Key==Keys::Down||Key==Keys::Tab){
  int Count=SavePicker?(Resetting>=0?2:6):AddressPage?4:5;
  bool Prev=Key==Keys::Up||(Key==Keys::Tab&&FSlateApplication::Get().GetModifierKeys().IsShiftDown());
  FrontChoice=(FrontChoice+(Prev?Count-1:1))%Count;
  return;
 }
 if(SavePicker){
  if(Resetting>=0&&(Key==Keys::Left||Key==Keys::Right)){FrontChoice=1-FrontChoice;return;}
  if(Resetting<0&&FrontChoice<5&&Key==Keys::Delete)FrontAction(5830+FrontChoice);
  else if(Key==Keys::Enter||Key==Keys::SpaceBar){
   if(Resetting>=0)FrontAction(FrontChoice?5840:5814);
   else FrontAction(FrontChoice==5?5814:5821+FrontChoice);
  }
  return;
 }
 if(Key==Keys::Enter||Key==Keys::SpaceBar){
  if(!AddressPage)FrontAction(5800+FrontChoice);
  else FrontAction(FrontChoice==3?5814:FrontChoice==1?5811:5812);
  return;
 }
 if(!AddressPage)return;
 if(FSlateApplication::Get().GetModifierKeys().IsControlDown()){
  if(Key==Keys::V)FrontAction(5811);
  if(Key==Keys::A){AddressSelected=!PeerAddress.IsEmpty();FrontChoice=0;}
  return;
 }
 if(Key==Keys::Left||Key==Keys::Right||Key==Keys::Home||Key==Keys::End){
  if(Key==Keys::Home||(Key==Keys::Left&&AddressSelected))AddressCaret=0;
  else if(Key==Keys::End||AddressSelected)AddressCaret=PeerAddress.Len();
  else AddressCaret=FMath::Clamp(AddressCaret+(Key==Keys::Left?-1:1),0,PeerAddress.Len());
  AddressSelected=false;FrontChoice=0;return;
 }
 static const FKey RowDigits[]={Keys::Zero,Keys::One,Keys::Two,Keys::Three,Keys::Four,Keys::Five,Keys::Six,Keys::Seven,Keys::Eight,Keys::Nine};
 static const FKey PadDigits[]={Keys::NumPadZero,Keys::NumPadOne,Keys::NumPadTwo,Keys::NumPadThree,Keys::NumPadFour,Keys::NumPadFive,Keys::NumPadSix,Keys::NumPadSeven,Keys::NumPadEight,Keys::NumPadNine};
 TCHAR Add=0;
 for(int Digit=0;Digit<10;Digit++)if(Key==RowDigits[Digit]||Key==PadDigits[Digit])Add='0'+Digit;
 if(Key==Keys::Period||Key==Keys::Decimal)Add='.';
 if(!Add&&Key!=Keys::BackSpace&&Key!=Keys::Delete)return;
 FrontChoice=0;EntryError.Reset();
 if(AddressSelected){
  PeerAddress.Reset();AddressCaret=0;AddressSelected=false;
  if(!Add)return;
 }
 if(Add){
  if(PeerAddress.Len()<15){PeerAddress.InsertAt(AddressCaret,Add);++AddressCaret;}
 }else if(Key==Keys::BackSpace){
  if(AddressCaret>0)PeerAddress.RemoveAt(--AddressCaret,1);
 }else if(AddressCaret<PeerAddress.Len())PeerAddress.RemoveAt(AddressCaret,1);
}

void FRoadGame::TitleProof(){
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD title failed %s frame %d"),What,Frame);
 };
 auto Tap=[&](FKey Key){Input(Key,IE_Pressed,1);Input(Key,IE_Released,0);};
 if(Frame==8){
  Check(Menu==TitleScreen&&TitleVisible(),TEXT("open"));
  // SlotPath routes this test to Automation/SlotChecks.
  const int Previous=CurrentSlot;
  for(int I=1;I<5;++I){
   CurrentSlot=I;Sheet=Hero();Sheet.Level=I*7;Sheet.Coins=I*35;Sheet.BeastKind=I%2?3:0;Sheet.Bonds=I%2?7:0;
   Sheet.Kit[2].Family=0;Sheet.Kit[2].Tier=6;
   SoloOpen=true;Save(false);SoloOpen=false;
  }
  CurrentSlot=Previous;Sheet=Hero();
  Check(ReadAddress(TEXT("192.168.10.11"))&&!ReadAddress(TEXT("127.0.0.256"))&&!ReadAddress(TEXT("10.0.1."))&&!ReadAddress(TEXT("10..0.2"))&&!ReadAddress(TEXT("10.0.00.3")),TEXT("address validation"));
 }
 if(Frame==45){
  Tap(EKeys::Down);Tap(EKeys::Down);Tap(EKeys::Enter);
  Check(AddressPage,TEXT("join page"));
  Tap(EKeys::One);Tap(EKeys::Zero);Tap(EKeys::Period);Tap(EKeys::Enter);
  Check(!EntryError.IsEmpty()&&!CampJoining(),TEXT("invalid"));
  for(auto Key:{EKeys::NumPadZero,EKeys::Decimal,EKeys::Zero,EKeys::Period,EKeys::Three,EKeys::BackSpace,EKeys::Two})Tap(Key);
  Check(PeerAddress==TEXT("10.0.0.2")&&EntryError.IsEmpty(),TEXT("typing"));
 }
 if(Frame==62){
  Tap(EKeys::Escape);Tap(EKeys::Down);Tap(EKeys::Enter);
  Check(Menu==Options&&TitleVisible(),TEXT("settings"));
  Tap(EKeys::K);Check(Menu==Options,TEXT("profile blocked"));
 }
 if(Frame==76){
  Tap(EKeys::Escape);
  Check(Menu==TitleScreen&&!AddressPage,TEXT("return"));
  FrontChoice=0;Tap(EKeys::Enter);
  Check(SavePicker,TEXT("picker"));
 }
 if(Frame==85){
  FrontChoice=4;Tap(EKeys::Enter);
  Check(Menu==Play&&!TitleVisible()&&!CampActive(),TEXT("solo"));
  Save(false);
 }
 if(Frame==103){
  Check(Sheet.Level==1&&Sheet.Bonds==0&&Discovered(0),TEXT("fresh hero"));
  Check(Sheet.Armor()==0&&Sheet.Damage()==19&&Sheet.Items.Num()==6,TEXT("starter stats"));
  for(int I=0;I<5;++I)Check(!Looks[I]&&ArmorLook(I)==8&&Sheet.Kit[I].Power==0,TEXT("traveler clothes"));
  Check(!Sheet.Kit[5].Tier&&!Sheet.Kit[5].Power,TEXT("training weapon"));
  for(const Gear& Item:Sheet.Items)Check(Item.Slot==5&&!Item.Tier&&!Item.Power,TEXT("reserve weapons"));
  Sheet.Kit[2].Family=0;Sheet.Kit[2].Tier=1;Dress(Units[0]);Save(false);
  Hero Reopened;
  Check(ArmorLook(2)==0&&ArmorLook(1)==8&&SlotInfo(5,Reopened)&&Reopened.Kit[2].Tier==1&&Reopened.Kit[2].Family==0,TEXT("first upgrade"));
  ROAD_LOG(Display,TEXT("ROAD title starter armor %d damage %d reserves %d"),Sheet.Armor(),Sheet.Damage(),Sheet.Items.Num());
  Tap(EKeys::Escape);
 }
 if(Frame==118){
  Check(Menu==Pause,TEXT("pause"));
  Button(5820);
  Check(Menu==TitleScreen&&TitleVisible()&&!CampActive(),TEXT("exit"));
  FrontAction(5800);
  Check(SaveRows[4].Level>0,TEXT("slot 5"));
 }
 if(Frame==126){
  FrontAction(5834);Tap(EKeys::Enter);
  Check(Resetting<0&&SlotUsed(5),TEXT("reset cancel"));
  FrontAction(5834);
 }
 if(Frame==138){
  Tap(EKeys::Right);Tap(EKeys::Enter);
  Check(!SlotUsed(5)&&SaveRows[4].Level==0,TEXT("reset"));
  for(int I=1;I<5;++I){
   Hero Other;
   Check(SlotInfo(I,Other)&&Other.Level==I*7&&Other.Coins==I*35&&Other.BeastKind==(I%2?3:0)&&Other.Bonds==(I%2?7:0),TEXT("other heroes"));
   Check(Other.Kit[2].Tier==6&&Other.Kit[2].Family==0,TEXT("saved armor"));
  }
  Tap(EKeys::Escape);
 }
 for(int At:{40,55,72,81,94,110,122,132,145})if(Frame==At)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Title-%03d.png"),Frame)),false,false);
 if(Frame==150){
  ROAD_LOG(Display,TEXT("ROAD title complete"));FPlatformMisc::RequestExit(false);
 }
}
