#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

// Exercise actual rendered card/slot hit boxes and the normal mouse input path.
void FRoadGame::DragProof(){
 auto Check=[&](bool OK,const TCHAR* TestName){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD drag frame %d failed %s"),Frame,TestName);
 };
 auto Point=[&](int Code){
  for(const auto& AreaHit:Buttons)if(AreaHit.Code==Code){Cursor=AreaHit.Bounds.GetCenter();return;}
  Check(Code<0,TEXT("missing button"));Cursor=FVector2D(-1,-1);
 };
 auto MouseDown=[&](int Code){Point(Code);Input(EKeys::LeftMouseButton,IE_Pressed,1);};
 auto MouseUp=[&](int Code){Point(Code);Input(EKeys::LeftMouseButton,IE_Released,0);};
 if(Frame==3){
  Sheet=Hero();Sync();SetPage(Tree);
  Cool[0]=3.25f;
 }
 if(Frame==9){
  MouseDown(610);MouseUp(501);MouseDown(506);MouseUp(501);
  Check(Sheet.Action(1)==1&&Sheet.Action(6)==6&&!KeyFeedback.IsEmpty(),TEXT("locked drag"));
  Sheet.Training[0]=Hero::PracticeAt(23);
  MouseDown(610);Point(502);
 }
 if(Frame==16){
  Check(ArtDrag.Moving&&Sheet.Action(2)==2,TEXT("drag preview"));
  MouseUp(502);Check(Sheet.Action(2)==10,TEXT("reserve drop"));
  MouseDown(500);MouseUp(502);
  Check(Sheet.Action(0)==10&&Sheet.Action(2)==0&&Cool[2]==3.25f&&Cool[0]==0,TEXT("swap cooldown"));
  MouseDown(613);MouseUp(502);
  Check(Sheet.Action(2)==0&&Cool[2]==3.25f,TEXT("prevent recovery bypass"));
  MouseDown(600);MouseUp(501);
  Check(Sheet.Action(1)==0&&Sheet.Action(2)==1&&Cool[1]==3.25f,TEXT("already assigned spell"));
 }
 if(Frame==21){
  MouseDown(500);MouseUp(-1);MouseDown(500);MouseUp(543);
  Check(BrowseStyle==0&&Sheet.Action(0)==10&&BindSlot<0&&PickingArt<0,TEXT("drop outside"));
  MouseDown(500);Input(EKeys::Escape,IE_Pressed,1);Input(EKeys::Escape,IE_Released,0);MouseUp(501);
  Check(Menu==Tree&&Sheet.Action(0)==10&&ArtDrag.Source<0,TEXT("escape cancels"));
  MouseDown(613);MouseUp(613);Check(PickingArt==13,TEXT("click selects"));
  MouseDown(506);MouseUp(506);Check(Sheet.Action(6)==13&&PickingArt<0,TEXT("click places"));
  Button(542);Sheet.Training[2]=Hero::PracticeAt(23);
 }
 if(Frame==27){
  MouseDown(610);MouseUp(501);MouseDown(501);MouseUp(508);
  Check(Sheet.Order[2][8]==10&&Cool[1]==3.25f&&Sheet.Action(1)==0&&Sheet.Style()==0,TEXT("independent reserve bar"));
  MouseDown(600);SetPage(Play);Check(ArtDrag.Source<0,TEXT("close cancels"));
  Input(EKeys::LeftMouseButton,IE_Released,0);
  ROAD_LOG(Display,TEXT("ROAD drag complete"));
  FPlatformMisc::RequestExit(false);
 }
 if(Frame==13||Frame==19||Frame==24)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Drag-%03d.png"),Frame)),false,false);
}
