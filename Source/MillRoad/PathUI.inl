// A common row above three parallel tracks makes it clear that a player
 // can equip the three paths together. Rank increases unlock a whole row.
 auto SlotOf=[&](int Art){
  for(int I=0;I<10;I++)if(View.Action(I)==Art)return I;
  return int(INDEX_NONE);
 };
 auto Card=[&](int Art,float A,float B,Col Hue){
  int OnBar=SlotOf(Art);
  bool CanUse=ReadyArt(Art);
  bool Hover=Hot(600+Art,A,B,342,41);
  bool Pick=Dragging?ArtDrag.Art==Art:PickingArt==Art;
  if(Hover&&!Dragging)InspectSkill=Art;
  Box(A,B,342,41,Pick?Leaf:Hover?Gold:Fade(Rule,CanUse?.82f:.55f));
  Box(A+1,B+1,340,39,Ink("15171a"));
  if(CanUse||Hover)Box(A+1,B+1,340,39,Fade(Hue,Hover?.24f:Pick?.18f:.065f));
  Tile(School,Art,A+3,B+3,35);
  if(!CanUse&&!Hover)Box(A+3,B+3,35,35,Fade(Deep,.39));
  Label(ArtName(School,Art),A+50,B+20,16,CanUse||Hover?Ivory:Dim,0,true);
  if(!CanUse){
   Label(TEXT("Rank ")+N(ArtRank(School,Art)),A+322,B+20,14,Gold,2);
  }else if(OnBar>=0){
   const FString KeyCap=KeyText(OnBar);
   if(KeyCap.Len()>2){
    Line(A+327,B+11,A+327,B+30,Hue,2.f);
    Label(KeyCap,A+319,B+20,14,Ivory,2,true);
   }else{
    Gem(A+316,B+20,14,Hue,1.6f);
    Label(KeyCap,A+316,B+20,13,Ivory,1,true);
   }
  }else{
   Label(Pick?TEXT("Selected"):TEXT("+"),A+323,B+20,17,Pick?Leaf:Hue,2,true);
  }
 };
 if(School==4&&Sheet.Bonds){
  const TCHAR* Species[]={TEXT("Wolf"),TEXT("Bristleback"),TEXT("Ironstinger")};
  for(int I=0;I<3;I++){
   const float Left=A0+115*I;
   if(Sheet.Bonded(I+1))Btn(630+I,Species[I],Left,BookY+104,111,41,Sheet.BeastKind==I+1,15);
   else Label(Species[I],Left+55,BookY+125,14,Dim,1,true);
  }
 }else{
  Label(TEXT("Foundation"),A0+8,BookY+115,20,Ivory,0,true);
  Label(TEXT("Two starting skills"),A0+9,BookY+137,14,Dim);
 }
 for(int I=0;I<2;I++)Card(I,A0+355*(I+1),BookY+104,Gold);
 for(int Path=0;Path<3;Path++){
  float A=A0+355*Path;
  Col Hue=PathTone[Path];
  int Studied=0;
  for(int I=0;I<6;I++)if(ReadyArt(PathArt(School,Path,I)))++Studied;
  Line(A,BookY+157,A+342,BookY+157,Fade(Hue,.64f),1.4);
  Label(PathTitle(School,Path),A+9,BookY+175,21,Hue,0,true);
  for(int I=0;I<6;I++){
   Gem(A+228+I*19,BookY+175,5,I<Studied?Hue:Rule,2);
   if(I<Studied)Gem(A+228+I*19,BookY+175,2,Hue,2);
   Card(PathArt(School,Path,I),A,BookY+194+I*43,Hue);
  }
 }
