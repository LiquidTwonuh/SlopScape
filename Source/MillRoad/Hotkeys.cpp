#include "Road.h"
#include "Misc/ConfigCacheIni.h"
using namespace Road;
namespace {
struct ActionSpec{const TCHAR* Name;FKey Default;uint8 Mods=0;};
// This order is the stable config format. Keep the legacy hotbar at 0–11.
const ActionSpec Actions[]={
 {TEXT("Slot 1"),EKeys::One},{TEXT("Slot 2"),EKeys::Two},{TEXT("Slot 3"),EKeys::Three},
 {TEXT("Slot 4"),EKeys::Four},{TEXT("Slot 5"),EKeys::Five},{TEXT("Slot 6"),EKeys::Six},
 {TEXT("Slot 7"),EKeys::Seven},{TEXT("Slot 8"),EKeys::Eight},{TEXT("Slot 9"),EKeys::Nine},
 {TEXT("Slot 10"),EKeys::Zero},{TEXT("Interact"),EKeys::E},{TEXT("Toggle Unique"),EKeys::V},
 {TEXT("Valor"),EKeys::F5},{TEXT("Refuge"),EKeys::F6},{TEXT("Mercy"),EKeys::F7},
 {TEXT("Forward"),EKeys::W},{TEXT("Backward"),EKeys::S},{TEXT("Strafe left"),EKeys::A},{TEXT("Strafe right"),EKeys::D},
 {TEXT("Sprint / Boost"),EKeys::LeftShift},{TEXT("Jump / Rise"),EKeys::SpaceBar},{TEXT("Dodge / Descend"),EKeys::LeftControl},
 {TEXT("Attack / Cast"),EKeys::LeftMouseButton},{TEXT("Aim / Guard"),EKeys::RightMouseButton},
 {TEXT("Next target"),EKeys::Tab},{TEXT("Previous target"),EKeys::Tab,1},{TEXT("Ping enemy"),EKeys::MiddleMouseButton},
 {TEXT("Walk"),EKeys::Z},{TEXT("Eat meal"),EKeys::H},{TEXT("Life flask"),EKeys::X},{TEXT("Mana flask"),EKeys::Y},
 {TEXT("Life flask • alternate"),EKeys::ThumbMouseButton},{TEXT("Mana flask • alternate"),EKeys::ThumbMouseButton2},
 {TEXT("Clear target"),EKeys::BackSpace},{TEXT("Equipment"),EKeys::B},{TEXT("Character"),EKeys::C},
 {TEXT("Talents"),EKeys::T},{TEXT("Trades"),EKeys::K},{TEXT("Journal"),EKeys::J},{TEXT("World map"),EKeys::M},
 {TEXT("Creative mode"),EKeys::F2},{TEXT("Free flight"),EKeys::F4},{TEXT("Zoom in"),EKeys::MouseScrollUp},
 {TEXT("Zoom out"),EKeys::MouseScrollDown},{TEXT("Pause"),EKeys::Pause},
 {TEXT("Toggle target lock"),EKeys::MiddleMouseButton,1}
};
constexpr int PingAction=26,LockAction=45;
uint8 ModBit(FKey Key){
 if(Key==EKeys::LeftShift||Key==EKeys::RightShift)return 1;
 if(Key==EKeys::LeftControl||Key==EKeys::RightControl)return 2;
 if(Key==EKeys::LeftAlt||Key==EKeys::RightAlt)return 4;
 return 0;
}
bool Wheel(FKey K){return K==EKeys::MouseScrollUp||K==EKeys::MouseScrollDown;}
bool Usable(FKey K,uint8 Mods){
 if(!K.IsValid()||K.IsGamepadKey()||K.IsAxis1D()||K.IsAxis2D()||K.IsAxis3D()||K.IsTouch()||K==EKeys::AnyKey)return false;
 if(K==EKeys::Escape||K==EKeys::F11||K==EKeys::F12||K==EKeys::LeftCommand||K==EKeys::RightCommand)return false;
 if((Mods&4)&&(K==EKeys::F4||K==EKeys::Tab||K==EKeys::Enter))return false;
 return Mods<8&&(!Mods||!ModBit(K));
}
FString ChordName(FKey Key,uint8 Bits,bool Short=false){
 FString S;
 if(Bits&2)S+=Short?TEXT("C+"):TEXT("Ctrl + ");
 if(Bits&4)S+=Short?TEXT("A+"):TEXT("Alt + ");
 if(Bits&1)S+=Short?TEXT("S+"):TEXT("Shift + ");
 if(!Key.IsValid())return S;
 if(Short&&Bits&&(Key.ToString().Len()==1||Key==EKeys::MiddleMouseButton)){
  if(Bits==1)S=TEXT("Shift+");
  if(Bits==2)S=TEXT("Ctrl+");
  if(Bits==4)S=TEXT("Alt+");
 }
 for(int I=0;I<10;I++)if(Key==Actions[I].Default){
  if(Short&&Bits==1)S=TEXT("Shift+");
  if(Short&&Bits==2)S=TEXT("Ctrl+");
  if(Short&&Bits==4)S=TEXT("Alt+");
  return S+FString::FromInt((I+1)%10);
 }
 static const struct {FKey K;const TCHAR* Brief;const TCHAR* Long;} Special[]={
  {EKeys::LeftShift,TEXT("LSh"),TEXT("Left Shift")},{EKeys::RightShift,TEXT("RSh"),TEXT("Right Shift")},
  {EKeys::LeftControl,TEXT("LCt"),TEXT("Left Ctrl")},{EKeys::RightControl,TEXT("RCt"),TEXT("Right Ctrl")},
  {EKeys::LeftAlt,TEXT("LAlt"),TEXT("Left Alt")},{EKeys::RightAlt,TEXT("RAlt"),TEXT("Right Alt")},
  {EKeys::MouseScrollUp,TEXT("Wh+"),TEXT("Wheel up")},{EKeys::MouseScrollDown,TEXT("Wh-"),TEXT("Wheel down")},
  {EKeys::LeftMouseButton,TEXT("LMB"),TEXT("Left mouse")},{EKeys::RightMouseButton,TEXT("RMB"),TEXT("Right mouse")},
  {EKeys::MiddleMouseButton,TEXT("MMB"),TEXT("Middle mouse")},{EKeys::ThumbMouseButton,TEXT("M4"),TEXT("Mouse 4")},
  {EKeys::ThumbMouseButton2,TEXT("M5"),TEXT("Mouse 5")},{EKeys::SpaceBar,TEXT("Spc"),TEXT("Space")},
  {EKeys::BackSpace,TEXT("Bk"),TEXT("Backspace")}
 };
 for(auto& Entry:Special)if(Entry.K==Key)return S+(Short?Entry.Brief:Entry.Long);
 return S+Key.GetDisplayName(!Short).ToString();
}
}
FString FRoadGame::BindingName(int Id)const{
 FString Name=Actions[Id].Name;
 if(Id<10){
  int Family=(Menu==Tree||(Menu==Bindings&&KeyReturn==Tree))&&BrowseStyle>=0&&BrowseStyle<7?BrowseStyle:Sheet.Style();
  const bool StaffSlot=Sheet.MonkStaff()&&(MonkPage||Menu!=Tree)&&!(Menu==Bindings&&KeyReturn==Tree);
  const int OverrideIndex=Family==0?Sheet.SwordIndex(Id):-1;
  Name+=FString(TEXT("   /   "))+(OverrideIndex>=0?SwordArt(Sheet.FrostBlade(),OverrideIndex).Name:
   StaffSlot?StaffMove(Id).Name:ArtName(Family,Sheet.Order[Family][Id]));
 }
 return Name;
}
FString FRoadGame::KeyText(int Index)const{return ChordName(BarKeys[Index],KeyMods[Index],true);}
FString FRoadGame::FullKey(int Id)const{return ChordName(BarKeys[Id],KeyMods[Id]);}
FString FRoadGame::DefaultKey(int Id)const{return ChordName(Actions[Id].Default,Actions[Id].Mods);}
bool FRoadGame::IsDefault(int Id)const{return BarKeys[Id]==Actions[Id].Default&&KeyMods[Id]==Actions[Id].Mods;}
FString FRoadGame::PendingKeyText()const{
 return ConflictKey>=0?ChordName(PendingKey,PendingMods):ChordName(FKey(),ModifierBits());
}
uint8 FRoadGame::ModifierBits()const{
 uint8 Mask=0;for(FKey K:Modifiers)Mask|=ModBit(K);return Mask;
}
int FRoadGame::ResolveKey(FKey Raw)const{
 const uint8 Bits=ModifierBits();
 int Plain=-1;
 for(int I=0;I<BindingCount;I++)if(BarKeys[I]==Raw){
  if(KeyMods[I]==Bits)return I;
  if(!KeyMods[I])Plain=I;
 }
 return Plain;
}

void FRoadGame::LoadKeys(bool Defaults){
 static_assert(UE_ARRAY_COUNT(Actions)==BindingCount);
 for(int I=0;I<BindingCount;I++){BarKeys[I]=Actions[I].Default;KeyMods[I]=Actions[I].Mods;}
 if(Defaults){SaveKeys();return;}
 if(Proof&&(!FParse::Param(FCommandLine::Get(),TEXT("KeysProof"))||!FParse::Param(FCommandLine::Get(),TEXT("CheckReload"))))return;
 FString Config;
 if(GConfig->GetString(Proof?TEXT("MillRoadTest"):TEXT("MillRoad"),TEXT("Controls2"),Config,GGameUserSettingsIni))ParseKeys(Config,false);
 else if(GConfig->GetString(TEXT("MillRoad"),TEXT("Hotbar"),Config,GGameUserSettingsIni))ParseKeys(Config,true);
}
void FRoadGame::ParseKeys(const FString& Config,bool Legacy){
 TArray<FString> Codes;Config.ParseIntoArray(Codes,TEXT(","),false);
 const bool OldTarget=!Legacy&&Codes.Num()==LockAction;
 if(Legacy?(Codes.Num()!=11&&Codes.Num()!=12):(!OldTarget&&Codes.Num()!=BindingCount))return;
 FKey Keys[BindingCount];uint8 Bits[BindingCount]={};
 for(int I=0;I<Codes.Num();I++){
  if(Legacy&&(Codes[I].IsEmpty()||Codes[I]==TEXT("J")||Codes[I]==TEXT("K")))continue;
  FString Name=Codes[I];
  if(!Legacy){
   FString Prefix;
   if(!Codes[I].Split(TEXT(":"),&Prefix,&Name)||Prefix.Len()!=1||!Prefix.IsNumeric())return;
   Bits[I]=FCString::Atoi(*Prefix);
  }
  Keys[I]=FKey(FName(*Name));
  if(!Usable(Keys[I],Bits[I]))return;
  for(int J=0;J<I;J++)if(Keys[J]==Keys[I]&&Bits[J]==Bits[I])return;
 }
 // Before ping, 26 was the lock toggle. Preserve custom lock shortcuts.
 // Default profiles get middle mouse to ping and Shift + middle mouse to lock.
 if(OldTarget){
  int Missing=LockAction;
  if(Keys[PingAction]!=Actions[PingAction].Default||Bits[PingAction]){
   Keys[LockAction]=Keys[PingAction];Bits[LockAction]=Bits[PingAction];
   Keys[PingAction]=FKey();Missing=PingAction;
  }
  // The other mouse chords may already be bound. Fill only the new slot.
  for(FKey Choice:{EKeys::MiddleMouseButton,EKeys::G,EKeys::Q,EKeys::R,EKeys::F,EKeys::P}){
   for(int Offset=0;Offset<8;++Offset){
    const uint8 Mask=(Actions[Missing].Mods+Offset)%8;
    bool Taken=false;
    for(int J=0;J<BindingCount;++J)if(Keys[J]==Choice&&Bits[J]==Mask){Taken=true;break;}
    if(!Taken){Keys[Missing]=Choice;Bits[Missing]=Mask;break;}
   }
   if(Keys[Missing].IsValid())break;
  }
 }
 for(int I=BindingCount-1;I>=0;--I)if(!Keys[I].IsValid()){
  Bits[I]=Actions[I].Mods;
  for(FKey Choice:{Actions[I].Default,EKeys::G,EKeys::R,EKeys::Q,EKeys::F,EKeys::I,EKeys::L,EKeys::N,EKeys::O,EKeys::P,EKeys::U,EKeys::E,EKeys::V,EKeys::Zero}){
   bool Taken=false;
   for(int J=0;J<BindingCount;J++)if(Keys[J]==Choice&&Bits[J]==Bits[I])Taken=true;
   if(!Taken){Keys[I]=Choice;break;}
  }
  if(!Keys[I].IsValid())return;
 }
 for(int I=0;I<BindingCount;I++){BarKeys[I]=Keys[I];KeyMods[I]=Bits[I];}
}
void FRoadGame::SaveKeys(){
 if(Proof&&!FParse::Param(FCommandLine::Get(),TEXT("KeysProof")))return;
 TArray<FString> Codes;
 for(int I=0;I<BindingCount;I++)Codes.Add(FString::FromInt(KeyMods[I])+TEXT(":")+BarKeys[I].ToString());
 GConfig->SetString(Proof?TEXT("MillRoadTest"):TEXT("MillRoad"),TEXT("Controls2"),*FString::Join(Codes,TEXT(",")),GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);
}

void FRoadGame::FinishCapture(){
 CaptureKey=ConflictKey=-1;ResetKeys=false;
 PendingKey=PendingModifier=FKey();PendingMods=0;
}
void FRoadGame::ClearInput(){
 if(!Units.IsEmpty()&&Sheet.Style()==4){
  auto& Archer=Units[0];
  if(Archer.Mode==Draw){Archer.Start(Idle,1);Archer.Charge=0;}
  if(Next<0)Buffer=0;
 }
 TravelAim={};QueuedDraw=0;
 Held.Reset();Modifiers.Reset();PressedActions.Reset();
 DeferredModifiers.Reset();PendingModifier=FKey();CancelDrag();
}
void FRoadGame::ApplyKey(){
 const int Id=CaptureKey;
 if(Id<0||Id>=BindingCount||!PendingKey.IsValid())return;
 if(ConflictKey>=0){
  BarKeys[ConflictKey]=BarKeys[Id];KeyMods[ConflictKey]=KeyMods[Id];
 }
 BarKeys[Id]=PendingKey;KeyMods[Id]=PendingMods;
 KeyFeedback=BindingName(Id)+TEXT("   /   ")+FullKey(Id);
 if(ConflictKey>=0)KeyFeedback+=TEXT("     •     ")+BindingName(ConflictKey)+TEXT("   /   ")+FullKey(ConflictKey);
 SaveKeys();Sound(TEXT("point"),.24f);FinishCapture();
}
void FRoadGame::BindKey(int Index,FKey Key,uint8 Mods){
 if(Index<0||Index>=BindingCount)return;
 CancelDrag();BindSlot=PickingArt=-1;
 if(!Usable(Key,Mods)){
  KeyFeedback=TEXT("Reserved key. Choose a different key or press Esc.");return;
 }
 CaptureKey=Index;PendingKey=Key;PendingMods=Mods;PendingModifier=FKey();
 for(int I=0;I<BindingCount;I++)if(I!=Index&&BarKeys[I]==Key&&KeyMods[I]==Mods){
  ConflictKey=I;Buttons.Reset();KeyFeedback.Empty();return;
 }
 ApplyKey();
}
bool FRoadGame::KeyButton(int Id){
 if(Id==531||(Id>=8050&&Id<=8055)){
  if(Menu!=Bindings){
   KeyReturn=Menu;SetPage(Bindings);
  }
  KeyTab=Id==531?2:Id-8050;
  KeyFeedback.Empty();Buttons.Reset();return true;
 }
 if(Id==8063){FinishCapture();KeyFeedback=TEXT("No keys changed");Buttons.Reset();return true;}
 if(Id==8062){
  if(ResetKeys){LoadKeys(true);FinishCapture();KeyFeedback=TEXT("Default controls restored");}
  else if(ConflictKey>=0)ApplyKey();
  Buttons.Reset();return true;
 }
 if(Id==8060){
  const int Family=BrowseStyle;const bool Perks=PerkPage;
  const auto Prev=Edit;
  SetPage(KeyReturn);
  if(Menu==Tree){InspectFamily(Family);PerkPage=Perks;}
  if(Menu==Options){Edit=Prev;Tab=2;Row=10;}
  return true;
 }
 if(Id==8061){FinishCapture();ResetKeys=true;Buttons.Reset();return true;}
 if(Id>=8100&&Id<8100+BindingCount){
  int I=Id-8100;BindKey(I,Actions[I].Default,Actions[I].Mods);return true;
 }
 if(Id>=8000&&Id<8000+BindingCount){
  FinishCapture();CaptureKey=Id-8000;BindSlot=PickingArt=-1;
  KeyFeedback.Empty();CancelDrag();Buttons.Reset();return true;
 }
 return false;
}

bool FRoadGame::KeyInput(FKey Raw,EInputEvent E){
 const uint8 Bit=ModBit(Raw);
 if(E==IE_Released){
  Modifiers.Remove(Raw);
  if(PendingModifier==Raw){
   PendingModifier=FKey();
   if(CaptureKey>=0&&ConflictKey<0&&!ResetKeys)BindKey(CaptureKey,Raw);
   return true;
  }
  if(DeferredModifiers.Remove(Raw)&&Menu==Play)DispatchKey(Raw,ResolveKey(Raw));
  if(Menu==Tree&&!MonkPage&&CaptureKey<0&&DragInput(Raw,E))return true;
  // Remember the action selected on key-down, even if Shift came up first.
  FKey Logical;
  if(PressedActions.RemoveAndCopyValue(Raw,Logical)){
   Held.Remove(Logical);
   if(TravelAim.Raw==Raw)ReleaseGuide();
   if(Logical==EKeys::LeftMouseButton&&Menu==Play&&Sheet.Style()==4){
    if(Units[0].Mode==Draw)Attack(-1);
    else if(Next<0){Buffer=0;QueuedDraw=0;}
   }
  }
  return true;
 }
 if(Bit)Modifiers.Add(Raw);
 if(!Proof&&Menu!=Play){
  float X,Y;if(PC->GetMousePosition(X,Y))Cursor={X,Y};
 }
 if(ConflictKey>=0||ResetKeys){
  if(Raw==EKeys::Escape)KeyButton(8063);
  else if(Raw==EKeys::Enter)KeyButton(8062);
  else if(Raw==EKeys::LeftMouseButton){
   for(const auto& B:Buttons)if((B.Code==8062||B.Code==8063)&&B.Bounds.IsInside(Cursor)){
    const int Code=B.Code;KeyButton(Code);break;
   }
  }
  return true;
 }
 if(CaptureKey>=0){
  if(Raw==EKeys::Escape){KeyButton(8063);return true;}
  if(Bit){PendingModifier=Raw;return true;}
  PendingModifier=FKey();BindKey(CaptureKey,Raw,ModifierBits());return true;
 }
 if(Menu==Tree&&!MonkPage&&DragInput(Raw,E))return true;
 if(Menu==Tree&&Raw==EKeys::RightMouseButton){PickingArt=BindSlot=-1;KeyFeedback.Empty();return true;}
 if((Menu==Bindings||(Menu==Tree&&PickingArt<0&&BindSlot<0))&&!Bit&&
    Raw!=EKeys::Escape&&Raw!=EKeys::LeftMouseButton&&Raw!=EKeys::RightMouseButton&&
    Raw!=EKeys::F11&&Raw!=EKeys::F12&&!Wheel(Raw)){
  for(const auto& B:Buttons)if(B.Bounds.IsInside(Cursor)){
   int Id=Menu==Bindings?B.Code-8000:B.Code-500;
   if(Id>=0&&Id<(Menu==Bindings?BindingCount:12)){
    BindKey(Id,Raw,ModifierBits());return true;
   }
  }
 }
 if(Menu==Bindings){
  if(Raw==EKeys::Escape)KeyButton(8060);
  else if(Raw==EKeys::LeftMouseButton){
   for(const auto& B:Buttons)if(B.Bounds.IsInside(Cursor)){const int Id=B.Code;KeyButton(Id);break;}
  }
  return true;
 }
 if(Menu!=Play)return false;
 // A standalone modifier with a tap action (notably Ctrl for roll) must
 // wait for release if the same modifier is also part of a gameplay chord.
 const int Id=ResolveKey(Raw);
 if(!Bit&&Id>=0&&KeyMods[Id]){
  for(auto It=DeferredModifiers.CreateIterator();It;++It)if(KeyMods[Id]&ModBit(*It))It.RemoveCurrent();
 }
 if(Bit&&Id>=0&&!Flying&&!(Id>=15&&Id<=19)&&Id!=27&&!(Id==22&&Sheet.Style()==4)){
  for(uint8 Mask:KeyMods)if(Mask&Bit){DeferredModifiers.Add(Raw);return true;}
 }
 return false;
}

void FRoadGame::ActionInput(FKey Raw,int Id){
 // Existing movement, combat, ship and flight code read stable logical keys.
 const int Skill=Id<10?Id:-1;
 if(CampActive()&&(Id<=14||Id==28))return;
 const FKey K=Actions[Id].Default;
 auto& P=Units[0];
 if(TravelAim.Slot>=0&&(Skill>=0||Id==10||(Id>=20&&Id<=23))){
  TravelAim={};Buffer=0;Next=-1;
  if(K==EKeys::RightMouseButton)return;
 }
 if(!Wheel(Raw)){PressedActions.Add(Raw,K);Held.Add(K);}
 if(Working>=0&&Id!=10)CancelTrade();
 if(Flying){
  if(K==EKeys::MouseScrollUp||K==EKeys::MouseScrollDown)Sandbox.Speed=FMath::Clamp(Sandbox.Speed*(K==EKeys::MouseScrollUp?1.5f:1.f/1.5f),.125f,4.f);
  return;
 }
 if(P.Dead())return;
 if(K==EKeys::MouseScrollUp||K==EKeys::MouseScrollDown)Zoom=FMath::Clamp(Zoom+(K==EKeys::MouseScrollUp?-38.f:38.f),225.f,790.f);
 if(AtSea)return;
 if(K==EKeys::SpaceBar){if(Held.Contains(EKeys::RightMouseButton))RollQueue=.2;else JumpQueue=.15;}
 if(K==EKeys::LeftControl)RollQueue=.22;
 if(K==EKeys::RightMouseButton){
  if(Prime>=0){if(Next==Prime){Next=-1;Buffer=0;}Prime=-1;return;}
  if(GuardCD<=0){Parry=.184f+(Sheet.Shields()?(Sheet.RankOf(7)-1)*.0005f:0.f)+Sheet.Perk(2)*.012f+((Sheet.Style()==1&&Sheet.Has(1))?.09f:0.f);GuardCD=.47;}
 }
 if(Id==33){Locked=-1;return;}
 if(Id==PingAction){PingEnemy();return;}
 if(Id==24||Id==25||Id==LockAction){
  if(Id==LockAction&&Locked>=0)Locked=-1;
  else Acquire(Id==25);
  return;
 }
 if(Id>=12&&Id<=14){InvokeShortcut(Id-11);return;}
 if(Id==11){ToggleAura();return;}
 if(Id==10){Use();return;}
 if(K==EKeys::H&&Sheet.Cargo[6]>0&&P.HP<P.Max){
  Sheet.Cargo[6]--;P.HP=FMath::Min(P.Max,P.HP+.35f*P.Max);
  Sound(TEXT("point"));Notice(TEXT("Meal eaten"),TEXT("Restored 35% life"));Save(false);
 }
 if(K==EKeys::X||K==EKeys::ThumbMouseButton){
  if(Sheet.Flasks>0&&P.HP<P.Max){Sheet.Flasks--;FlaskAt[0]=Time;P.HP=FMath::Min(P.Max,P.HP+.52f*P.Max);Sound(TEXT("point"));Save(false);}
 }
 if(K==EKeys::Y||K==EKeys::ThumbMouseButton2){
  if(Sheet.ManaPots>0&&Mana<100){Sheet.ManaPots--;FlaskAt[1]=Time;Mana=100;Sound(TEXT("point"));Save(false);}
 }

 if(Skill>=0){
  if(Skill==0&&VaultAiming()){PoleVault.Recast=true;return;}
  const int RelicArt=Sheet.SwordIndex(Skill);
  if(RelicArt>=0){
   const auto& Move=SwordArt(Sheet.FrostBlade(),RelicArt);
   if(Cool[Skill]>0||Mana<Move.Cost){Notice(Move.Name,TEXT("Wait for recovery or restore mana."),1);return;}
   Prime=-1;Next=Skill;Buffer=.24f;return;
  }
  const int Action=Sheet.Action(Skill);
  if(!SkillReady(Sheet.EquippedFamily(),Action)){
   Notice(ArtName(Sheet.Style(),Action),FString::Printf(TEXT("Requires %s rank %d    /    %s to browse"),Families[Sheet.Style()],ArtRank(Sheet.Style(),Action),*KeyText(36)),1.5f);return;
  }
  if(!Sheet.MonkStaff()&&Sheet.Style()==0&&Action==1)CycloneKey=K;
  if(Cool[Skill]>0||Mana<Sheet.Cost(Action)){Notice(TEXT("Skill unavailable"),TEXT("Wait for recovery or restore mana"),1);return;}
  if(P.Mode==Draw)P.Start(Idle,1);
  if(!Wheel(Raw)&&!Sheet.MonkStaff()&&CanGuide(Sheet.Style(),Action)){
   TravelAim.Raw=Raw;TravelAim.Since=Time;
   TravelAim.Slot=Skill;TravelAim.Art=Action;TravelAim.Family=Sheet.Style();
   Prime=Next=-1;Buffer=0;
   return;
  }
  if(Sheet.Aimed(Action)){Prime=Skill;if(!Sheet.Mage()&&Sheet.Style()!=4)Locked=-1;Buffer=0;Next=-1;return;}
  Prime=-1;
  Next=Skill;Buffer=.24;
 }
 if(K==EKeys::LeftMouseButton){
  if(Prime<0&&Sheet.Style()==4){
   if(Wheel(Raw)){
    Notice(TEXT("Bow draw"),TEXT("Bind Attack to a button you can hold."),1.5f);
    return;
   }
   QueuedDraw=0;Next=-1;Buffer=0;
   if(P.Mode==Idle)Attack(-1);
   else if(P.Mode!=Draw&&P.Mode!=Reel)Buffer=FMath::Max(.38f,P.Duration-P.Clock+.08f);
   return;
  }
  Next=Prime;Buffer=.25;
 }
}

#include "Acquire.inl"
