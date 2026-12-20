// The dressing book shares the live mannequin and its camera with Equipment.
if(Wardrobe){
 const bool Ranger=LookPage==1;
 const auto Accent=Ranger?Ink("b8daa5"):Ink("bcb9fe");
 const auto Shadow=Ink("161619");
 Label(TEXT("Wardrobe"),Q+53,Y0+55,32,Ivory,0,true);
 Btn(7001,TEXT("Mage"),Q+370,Y0+34,135,43,!Ranger,19);
 Btn(7002,TEXT("Ranger"),Q+512,Y0+34,135,43,Ranger,19);
 Btn(7000,TEXT("Back"),Q+663,Y0+34,105,43);
 Label(TEXT("Choose a piece or wear the whole set. Your equipment stats stay the same."),Q+54,Y0+101,16,Dim);
 Line(Q+50,Y0+124,Q+770,Y0+124,Bronze);
 Label(TEXT("TIER"),Q+97,Y0+148,13,Gold,1,true);
 Gear Sample;Sample.Family=Ranger?2:1;
 for(int J=0;J<5;J++){
  Sample.Slot=J;
  Label(Sample.TypeName(),Q+196+88*J,Y0+148,15,Gold,1,true,85);
 }
 Label(TEXT("FULL SET"),Q+687,Y0+148,13,Gold,1,true);
 const TCHAR* Marks[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII")};
 for(int I=0;I<7;I++){
  const float YRow=Y0+200+I*71;
  const int RowId=7*LookPage+I;
  int Matching=0;
  for(int Current:Looks)Matching+=int(Current==RowId+1);
  if(Matching||I%2==0)Box(Q+50,YRow-34,720,68,Fade(Matching?Accent:Dim,Matching?.10f:.035f));
  Sample.Tier=I;
  Gem(Q+97,YRow-9,16,Matching?Accent:Bronze,1.35);
  Label(Marks[I],Q+97,YRow-9,15,Matching?Accent:Ivory,1,true);
  Label(Sample.Series(),Q+97,YRow+19,14,Matching?Accent:Dim,1,false,97);
  for(int J=0;J<5;J++){
   const float A=Q+196+88*J;
   const bool Hover=Hot(7100+5*I+J,A-37,YRow-33,74,66);
   const bool Worn=Looks[J]==RowId+1;
   if(Hover||Worn)Box(A-33,YRow-33,66,66,Hover?Gold:Accent);
   Box(A-31,YRow-31,62,62,Shadow);
   if(Hover||Worn)Box(A-31,YRow-31,62,62,Fade(Hover?Gold:Accent,.18f));
   LookTile(RowId,J,A,YRow,31);
   if(Worn){
    Gem(A+25,YRow+24,9,Accent,2.2);
    Line(A+21,YRow+24,A+24,YRow+27,Accent,2);
    Line(A+24,YRow+27,A+30,YRow+20,Accent,2);
   }
  }
  Btn(7010+I,Matching==5?FString(TEXT("Wearing")):FString(TEXT("Wear set    "))+N(I+1),Q+610,YRow-21,151,42,Matching==5,17);
 }
 Line(Q+50,Y0+675,Q+770,Y0+675,Bronze);
 Label(TEXT("Click a worn piece again to clear its look."),Q+53,Y0+699,15,Dim);
 Label(Trial?TEXT("Trial looks reset when you restore your hero."):TEXT("Looks are saved for this hero on this PC."),Q+53,Y0+724,15,Accent);
 Btn(7003,TEXT("Show equipped gear"),Q+536,Y0+693,232,44,false,17);
 return;
}
