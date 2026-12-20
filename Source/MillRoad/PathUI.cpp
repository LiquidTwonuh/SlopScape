#include "Road.h"
using namespace Road;

void FRoadGame::InspectFamily(int Family){
 SwordPanel=0;
 CancelDrag();
 BrowseStyle=FMath::Clamp(Family,0,6);
 BindSlot=PickingArt=-1;
 InspectSkill=Sheet.Order[BrowseStyle][0];
 KeyFeedback.Empty();
}

void FRoadGame::CancelDrag(){
 ArtDrag=FArtDrag{};
}

// Delay the click until release. A drag never executes the source click or
// the button beneath a rejected drop, even when the pointer leaves the book.
bool FRoadGame::DragInput(const FKey& Raw,EInputEvent E){
 if(Menu!=Tree)return false;
 if(Raw!=EKeys::LeftMouseButton){
  if(ArtDrag.Source<0||E==IE_Released)return false;
  if(Raw==EKeys::Escape||Raw==EKeys::RightMouseButton){
   CancelDrag();PickingArt=BindSlot=-1;KeyFeedback.Reset();
  }
  return true;
 }
 const bool Release=E==IE_Released;
 if(Release&&ArtDrag.Source<0)return false;
 if(!Release&&E!=IE_Pressed&&E!=IE_DoubleClick)return ArtDrag.Source>=0;
 if(!Proof){
  float X,Y;
  if(!PC->GetMousePosition(X,Y)){CancelDrag();return true;}
  Cursor={X,Y};
 }
 int Code=-1;
 for(const auto& HitBox:Buttons)if(HitBox.Bounds.IsInside(Cursor)){Code=HitBox.Code;break;}
 const bool Slot=Code>=500&&Code<510;
 if(!Release){
  CancelDrag();
  if(!Slot&&(Code<600||Code>=620))return false;
  if(BrowseStyle<0||BrowseStyle>=7)return false;
  ArtDrag.Source=Code;
  ArtDrag.Start=Cursor;
  ArtDrag.Family=BrowseStyle;
  ArtDrag.Art=Slot?Sheet.Order[BrowseStyle][Code-500]:Code-600;
  return true;
 }
 const FArtDrag HeldArt=ArtDrag;
 CancelDrag();
 if(HeldArt.Family!=BrowseStyle)return true;
 if(Code==HeldArt.Source&&!HeldArt.Moving){Button(Code);return true;}
 PickingArt=BindSlot=-1;
 KeyFeedback.Reset();
 if(!Slot)return true;
 if(!SkillReady(BrowseStyle,HeldArt.Art)){
  KeyFeedback=TEXT("Available at weapon rank ")+FString::FromInt(ArtRank(BrowseStyle,HeldArt.Art));
  return true;
 }
 ChangeLayout(BrowseStyle,HeldArt.Art,Code-500);
 return true;
}

// Existing arts trade places with their remaining cooldown. A reserve art
// may never displace one still cooling and thereby erase its recovery.
bool FRoadGame::ChangeLayout(int Family,int Art,int Slot){
 if(Menu!=Tree||Family<0||Family>=7||Art<0||Art>=20||Slot<0||Slot>=10)return false;
 auto& Bar=Sheet.Order[Family];
 int Old=INDEX_NONE;
 for(int I=0;I<10;I++)if(Bar[I]==Art)Old=I;
 const bool Equipped=Sheet.EquippedFamily()==Family;
 if(Old==Slot){KeyFeedback.Reset();return false;}
 // An equipped sword art stays on its key when the normal bar changes.
 // Never move its recovery to another skill or import a different timer.
 if(Equipped&&(Sheet.SwordIndex(Slot)>=0||Sheet.SwordIndex(Old)>=0)&&
    (Cool[Slot]>0||(Old!=INDEX_NONE&&Cool[Old]>0))){
  KeyFeedback=TEXT("Wait for these skills to recover before swapping.");return false;
 }
 if(Old!=INDEX_NONE){
  Swap(Bar[Slot],Bar[Old]);
  if(Equipped)Swap(Cool[Slot],Cool[Old]);
 }else{
  if(!SkillReady(Family,Art)){
   KeyFeedback=TEXT("Available at weapon rank ")+FString::FromInt(ArtRank(Family,Art));return false;
  }
  if(Equipped&&Cool[Slot]>0){
   KeyFeedback=TEXT("That skill is recovering. Choose another slot.");return false;
  }
  Bar[Slot]=Art;
 }
 InspectSkill=Art;
 KeyFeedback=FString(ArtName(Family,Art))+TEXT("   /   ")+KeyText(Slot);
 Sound(TEXT("point"),.32f);Save(false);return true;
}
