// Full spread. The left margin changes the discipline being inspected.
// It never changes the live weapon, its cooldowns or the mannequin.
const float BookX=M-710,BookY=VCenter-380,A0=BookX+319;
const int School=FMath::Clamp(BrowseStyle,0,6);
const bool Worn=School==Sheet.EquippedFamily();
const auto Accent=Ink(Auras[School].Hue);
const auto Rule=Ink("665137");
Hero View=Sheet;
View.Kit[5].Style=School;
View.Kit[5].Relic=LegendId::None;
Panel(BookX,BookY,1420,760,true);
Box(BookX+34,BookY+102,259,610,Fade(Deep,.43));
Line(BookX+301,BookY+58,BookX+301,BookY+704,Rule);
Label(TEXT("Weapon arts"),BookX+70,BookY+64,28,Ivory,0,true);
const float RowPitch=Sheet.MonkKnown()?66.f:75.f;
for(int RowIndex=0;RowIndex<7+int(Sheet.MonkKnown());++RowIndex){
 const bool Staff=RowIndex==7;
 const int Family=Staff?Hero::MonkFamily:RowIndex;
 const float A=BookX+42,B=BookY+107+RowIndex*RowPitch,HtRow=RowPitch-5.f;
 const bool Over=Hot(Staff?9600:540+Family,A,B,247,HtRow);
 const auto Mark=Staff?Ink("8fdcbe"):Ink(Auras[Family].Hue);
 const bool Active=School==Family,Equipped=Family==Sheet.EquippedFamily();
 if(Active||Over){
  Box(A,B,247,HtRow,Fade(Mark,Active?.16f:.075f));
  Line(A,B,A,B+HtRow,Mark,3);Gem(A+247,B+HtRow*.5f,5,Mark,2);
 }
 Icon(Family,A+34,B+HtRow*.5f,22,Active||Equipped?Mark:Bronze);
 Label(Staff?Families[Family]:Styles[Family],A+66,B+16,17,Active||Over||Equipped?Ivory:Dim,0,true);
 Label(N(Sheet.RankOf(Family)),A+233,B+16,17,Active||Equipped?Mark:Gold,2,true);
 Meter(A+65,B+29,170,7,PracticeBar(Family),Mark);
 Label(Equipped?FString(TEXT("Equipped")):PracticeLeft(Family),A+66,B+48,13,Equipped?Leaf:Dim,0,Equipped);
}
Label(TEXT("Shields"),BookX+65,BookY+661,17,Gold,0,true);
Label(N(Sheet.RankOf(7)),BookX+275,BookY+661,17,Ivory,2,true);
Meter(BookX+65,BookY+675,210,8,PracticeBar(7),Gold);
Label(TEXT("Block and parry to train"),BookX+65,BookY+697,14,Dim);
Label(Families[School],A0,BookY+52,28,Ivory,0,true);
const bool AshPage=School==0&&Sheet.OwnsSword(false);
const bool FrostPage=School==0&&Sheet.OwnsSword(true);
const bool OpenSword=(SwordPanel==1&&AshPage)||(SwordPanel==2&&FrostPage);
Label(PreviewAll()?FString(TEXT("TRIAL    /    ALL SKILLS    /    SAVING OFF")):FString(Worn?TEXT("EQUIPPED"):TEXT("PREVIEW"))+TEXT("     /     Rank ")+N(View.Rank())+TEXT("     /     ")+PracticeLeft(School),
 A0,BookY+83,15,Accent,0,true,AshPage||FrostPage?310:415);
if(AshPage||FrostPage){
 if(OpenSword)Btn(9830,TEXT("Back to weapon arts"),A0+322,BookY+40,278,43,false,16);
 else{
  Btn(532,TEXT("Skill paths"),A0+322,BookY+40,122,43,!PerkPage,16);
  Btn(533,TEXT("Talents   /   ")+N(Sheet.Points),A0+452,BookY+40,148,43,PerkPage,16);
 }
 auto BladeTab=[&](bool Frost,float A){
  const int Code=Frost?9832:9831;
  const bool On=SwordPanel==(Frost?2:1);
  const bool Hover=Hot(Code,A,BookY+40,154,43);
  const Col BladeTint=SwordHue(Frost);
  Box(A,BookY+40,154,43,On||Hover?BladeTint:Rule);
  Box(A+1,BookY+41,152,41,Deep);
  Box(A+1,BookY+41,152,41,Fade(BladeTint,On?.22f:Hover?.15f:.05f));
  Label(Frost?TEXT("Frostborn"):TEXT("Assbringer"),A+77,BookY+61,16,Hover||On?Ivory:BladeTint,1,true);
  if(On)Line(A,BookY+82,A+154,BookY+82,BladeTint,3);
 };
 if(AshPage)BladeTab(false,A0+608);
 if(FrostPage)BladeTab(true,A0+(AshPage?770:608));
 Btn(1,TEXT("Close   Esc"),A0+932,BookY+40,120,43,false,15);
}else{
 Btn(532,TEXT("Skill paths"),A0+428,BookY+40,150,43,!PerkPage,17);
 Btn(533,TEXT("Talents    /    ")+N(Sheet.Points)+(Sheet.Points==1?TEXT(" pt"):TEXT(" pts")),A0+586,BookY+40,226,43,PerkPage,17);
 Btn(1,TEXT("Close    Esc"),A0+871,BookY+40,172,43,false,16);
}
Line(A0,BookY+95,A0+1052,BookY+95,Rule);
if(OpenSword){
#include "SwordArtsUI.inl"
 DrawBindPopup();
 return;
}
const Col PathTone[]={Ink("eaba7c"),Ink("83dcca"),Ink("b9b5ff")};
auto ReadyArt=[&](int Id){return SkillReady(School,Id);};
if(ArtDrag.Source>=0){
 if(!HaveFocus)CancelDrag();
 else if((Cursor-ArtDrag.Start).SizeSquared()>FMath::Square(7.f*K))ArtDrag.Moving=true;
}
const bool Dragging=ArtDrag.Moving;
const bool DragReady=Dragging&&ReadyArt(ArtDrag.Art);
int DragSlot=-1;
if(Dragging)for(int I=0;I<10;I++)if(View.Action(I)==ArtDrag.Art)DragSlot=I;
if(PerkPage){
#include "PathTalents.inl"
}else{
#include "PathUI.inl"
}
// Legendary arts cover positions on the live bar. Expose the original
// assignments for editing, so a drag only moves the underlying skills.
const bool Editing=Dragging||PickingArt>=0||BindSlot>=0;
const bool BladeWorn=School==0&&(Sheet.AshBlade()||Sheet.FrostBlade());
Label(TEXT("A C T I O N    B A R"),A0,BookY+472,14,Gold,0,true);
FString BarHelp;
if(Dragging){
 BarHelp=FString(ArtName(School,ArtDrag.Art))+TEXT("    /    ");
 if(!DragReady)BarHelp+=TEXT("Unlocks at rank ")+N(ArtRank(School,ArtDrag.Art));
 else BarHelp+=DragSlot>=0?TEXT("Drop on another slot to swap. Drop outside to cancel."):TEXT("Drop on a slot to equip. Drop outside to cancel.");
}
else if(PickingArt>=0)BarHelp=FString(ArtName(School,PickingArt))+TEXT("    /    Click a slot or press its key. Right-click cancels.");
else if(BindSlot>=0)BarHelp=PerkPage?TEXT("Choose a second slot. Right-click cancels."):TEXT("Choose a skill or a second slot. Right-click cancels.");
else if(!KeyFeedback.IsEmpty()){
 Label(KeyFeedback,A0+141,BookY+472,KeyFeedback.Len()>70?14:16,Leaf,0,true);
 if(KeyFeedback.Len()<54)BarHelp=TEXT("Hover a slot and press a key to rebind.");
}
else if(BladeWorn)BarHelp=FString(TEXT("Open "))+Sheet.Kit[5].Title()+TEXT(" above to switch arts. Drag to edit your regular skills.");
else BarHelp=PerkPage?TEXT("Drag slots to swap. Hover a slot and press a key to rebind."):TEXT("Drag a skill here to equip it. Drag slots to swap. Hover a slot and press a key to rebind.");
Label(BarHelp,A0+1049,BookY+472,16,Dragging?(DragReady?Leaf:Gold):(PickingArt<0&&BindSlot<0?Dim:Leaf),2);
int OverSlot=-1,OverBlade=-1;
for(int I=0;I<10;I++){
 const float A=A0+2+I*106,B=BookY+491;
 const int Art=View.Action(I),Path=ArtPath(School,Art);
 const int BladeMove=BladeWorn&&!Editing?Sheet.SwordIndex(I):-1;
 const bool AvailableNow=BladeMove>=0||ReadyArt(Art);
 const Col Hue=BladeMove>=0?SwordHue(Sheet.FrostBlade()):Path<0?Gold:PathTone[Path];
 const bool Hover=Hot(500+I,A,B,94,68),Pick=Dragging?I==DragSlot:I==BindSlot||Art==PickingArt;
 const bool CanDrop=DragReady&&!Pick&&(DragSlot>=0||!Worn||Cool[I]<=0);
 if(Hover){OverSlot=I;OverBlade=BladeMove;if(!Dragging&&PickingArt<0&&BladeMove<0)InspectSkill=Art;}
 const auto Rim=Dragging?(Pick?Gold:CanDrop?(Hover?Ivory:Leaf):Hover?Ruby:Rule):(Pick?Leaf:Hover?Gold:Rule);
 if(Dragging&&Hover)Box(A-2,B-2,98,72,Rim);
 Box(A,B,94,68,Rim);Box(A+1,B+1,92,66,Deep);
 if(BladeMove>=0)SwordTile(Sheet.FrostBlade(),BladeMove,A+3,B+3,61);
 else Tile(School,Art,A+3,B+3,61);
 if(!AvailableNow){
  Box(A+2,B+2,63,63,Fade(Deep,.63));
  Label(TEXT("R ")+N(ArtRank(School,Art)),A+33,B+34,15,Gold,1,true);
 }else if(Worn&&Cool[I]>0){
  Box(A+2,B+2,63,63,Fade(Deep,.57));
  Label(FString::Printf(TEXT("%.1f"),Cool[I]),A+33,B+34,16,Ivory,1,true);
 }
 if(Worn&&ReadyArt(Art)&&IsBlink(School,Art))BlinkMeter(A+33,B+3);
 if(Dragging&&Pick)Box(A+2,B+2,63,63,Fade(Deep,.66f));
 if(CanDrop&&Hover)Box(A+2,B+2,90,64,Fade(Leaf,.21f));
 const FString KeyCap=KeyText(I);
 if(KeyCap.Len()>2){
  Box(A+2,B+44,90,21,Fade(Deep,.92f));
  Label(KeyCap,A+47,B+54,KeyCap.Len()>8?12:15,BladeMove>=0?Hue:AvailableNow?Ivory:Dim,1,true,86);
 }else{
  if(Pick||Hover)Box(A+66,B+2,26,63,Fade(Rim,.21f));
  Label(KeyCap,A+79,B+34,17,BladeMove>=0?Hue:AvailableNow?Ivory:Dim,1,true);
 }
 Line(A+2,B+67,A+92,B+67,Pick||Hover?Rim:AvailableNow?Hue:Rule,2);
}
const float Ht=BookY+577;
if(OverBlade>=0){
 const bool Frost=Sheet.FrostBlade();
 const auto& Move=SwordArt(Frost,OverBlade);
 SwordTile(Frost,OverBlade,A0,Ht,57);
 Label(Move.Name,A0+70,Ht+11,21,SwordHue(Frost),0,true);
 Label(FString::Printf(TEXT("%s    /    %d MP    /    %.1f s cooldown"),*Sheet.Kit[5].Title(),Move.Cost,SwordCooldown(Move)),
       A0+1044,Ht+11,16,Dim,2,true,552);
 Label(FString(Move.Effect)+TEXT("    /    Replaces ")+ArtName(0,View.Action(OverSlot)),A0+70,Ht+43,16,Ivory,0,false,965);
}else{
#include "LedgerMoves.inl"
const int Ability=Dragging?ArtDrag.Art:PickingArt>=0&&OverSlot>=0?PickingArt:FMath::Clamp(InspectSkill,0,19);
const bool CanLearn=ReadyArt(Ability);
const int Branch=ArtPath(School,Ability);
const auto DetailHue=Branch<0?Gold:PathTone[Branch];
Tile(School,Ability,A0,Ht,57);
Label(ArtName(School,Ability),A0+70,Ht+11,21,DetailHue,0,true);
const bool BlinkArt=IsBlink(School,Ability);
if(BlinkArt){
 const bool ShowLive=Worn&&CanLearn;
 FString Charges=ShowLive?FString::Printf(TEXT("%d / %d charges"),Blink.Count,Blink.Max)
                          :FString::Printf(TEXT("%d charges"),Blink.Max);
 if(ShowLive&&Blink.Count<Blink.Max)Charges+=FString::Printf(TEXT("    /    Next in %.1f s"),Blink.Remaining);
 Label(Charges,A0+160,Ht+11,16,ShowLive?Leaf:Dim,0,true);
}
const TCHAR* CastMode=CanGuide(School,Ability)?TEXT("Hold to aim"):View.Aimed(Ability)?TEXT("Aim"):
 School==0&&Ability==1?TEXT("Hold"):TEXT("Cast");
const int Required=ArtRank(School,Ability);
Label(FString::Printf(TEXT("%s %d    /    %s    /    %d MP    /    %.1f s %s"),
 CanLearn?TEXT("Rank"):TEXT("Unlocks at rank"),Required,CastMode,View.Cost(Ability),
 View.Delay(Ability)*FMath::Max(.35f,1-View.Mod(2)-.05f*View.Perk(1)),BlinkArt?TEXT("per charge"):TEXT("cooldown")),
 A0+1044,Ht+11,16,CanLearn?Dim:Gold,2,true);
const FString Tip=Ability<10?FString(UTF8_TO_TCHAR(Motion[School][Ability])):FString(NewArtTip(School,Ability));
Label(Tip,A0+70,Ht+43,Tip.Len()>103?15:16,Ivory);
}
Line(A0,BookY+644,A0+1052,BookY+644,Rule);
// The Unique lives outside the ten combat slots. Keep the cast target
// separate from the key chip so a summon never starts key capture.
{
 const float Y0=BookY+656;
 const bool CanInvoke=Style==School;
 const bool Lit=Aura==School;
 const bool Hover=Hot(534,A0,Y0,230,58);
 const auto Tone=Lit?Accent:Hover?Gold:Rule;
 Box(A0,Y0,230,58,Tone);Box(A0+1,Y0+1,228,56,Deep);
 Box(A0+1,Y0+1,228,56,Fade(Accent,Lit?.17f:Hover?.11f:.04f));
 if(School==5)Tile(5,0,A0+7,Y0+7,44);
 else Icon(School,A0+29,Y0+29,22,Tone);
 Label(Auras[School].Name,A0+61,Y0+18,17,Lit?Accent:Ivory,0,true);
 FString Action=!CanInvoke?FString(TEXT("Equip "))+Styles[School]:Lit?TEXT("ACTIVE   /   Dismiss"):
  Mana<10?TEXT("Needs 10 MP"):School==5?TEXT("Summon hammers"):TEXT("Activate Unique");
 Label(Action,A0+61,Y0+40,13,Lit?Leaf:CanInvoke?Gold:Dim,0,true);
 Label(Auras[School].Bonus,A0+245,Y0+17,15,Ivory,0,false,367);
 Label(TEXT("10 MP to activate    /    Regenerate 4 fewer MP per second"),A0+245,Y0+41,13,Dim,0,false,367);
 Btn(511,TEXT("Bind Unique   ")+KeyText(11),A0+622,Y0+7,137,44,false,KeyText(11).Len()>5?12:14);
 Btn(510,TEXT("Interact   ")+KeyText(10),A0+766,Y0+7,134,44,false,KeyText(10).Len()>5?12:14);
 Btn(531,TEXT("Key bindings"),A0+907,Y0+7,137,44,false,15);
}
if(Dragging){
 const float A=FMath::Clamp(float(Cursor.X/K)+12.f,4.f,SX-64.f);
 const float B=FMath::Clamp(float(Cursor.Y/K)-70.f,4.f,SY-64.f);
 const bool Blocked=!DragReady||(OverSlot>=0&&DragSlot<0&&Worn&&Cool[OverSlot]>0);
 const auto DragRim=Blocked?Ruby:OverSlot>=0?Leaf:Gold;
 Box(A+4,B+5,59,59,Fade(Deep,.71f));
 Box(A,B,59,59,DragRim);Box(A+2,B+2,55,55,Deep);
 Tile(School,ArtDrag.Art,A+4,B+4,51);
 if(Blocked){
  Box(A+2,B+2,55,55,Fade(Deep,.65f));
  Label(DragReady?TEXT("Wait"):TEXT("Locked"),A+30,B+30,14,Ivory,1,true);
 }
}
