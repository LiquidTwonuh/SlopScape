// Shared by the settings ledger and the quick-bind targets in Weapon arts.
auto DrawBindPopup=[&](){
 if(CaptureKey<0&&!ResetKeys)return;
 // The underlying ledger is still visible but must never receive this click.
 Buttons.Reset();
 Box(0,0,SX,SY,Fade(Deep,.80f));
 const bool Swapping=ConflictKey>=0&&!ResetKeys;
 const float Top=VCenter-(Swapping?202.f:161.f);
 const float Half=Swapping?536.f:415.f;
 Panel(M-Half,Top,2*Half,2*(VCenter-Top),true);
 for(float Side:{-1.f,1.f}){
  Line(M+Side*91,Top+53,M+Side*(Half-77),Top+53,Bronze);
  Gem(M+Side*86,Top+53,5,Gold,2);
 }
 Label(Swapping?TEXT("KEY IN USE"):ResetKeys?TEXT("ALL CONTROLS"):TEXT("NEW BINDING"),M,Top+53,15,Gold,1,true);
 if(ResetKeys){
  Label(TEXT("Restore all default keys?"),M,Top+108,32,Ivory,1,true);
  Label(TEXT("All custom shortcuts will be replaced, including prayer and skill keys."),M,Top+160,17,Ivory,1);
  Label(TEXT("Spells stay in their current slots."),M,Top+191,17,Dim,1);
 }else if(Swapping){
  Label(TEXT("Swap these bindings?"),M,Top+103,32,Ivory,1,true);
  const float A=M-479;
  Label(TEXT("ACTION"),A+18,Top+156,14,Dim,0,true);
  Label(TEXT("CURRENT KEY"),M+27,Top+156,14,Dim,1,true);
  Label(TEXT("AFTER SWAP"),M+334,Top+156,14,Leaf,1,true);
  for(int I=0;I<2;I++){
   const int Id=I?ConflictKey:CaptureKey;
   const int Other=I?CaptureKey:ConflictKey;
   const float B=Top+201+I*57;
   Box(A,B-25,958,50,Fade(Deep,.84f));
   Line(A,B-25,A,B+25,I?Bronze:Gold,3);
   Label(BindingName(Id),A+18,B,17,Ivory,0,true);
   const FString OldKey=FullKey(Id),NewKey=FullKey(Other);
   Label(OldKey,M+27,B,OldKey.Len()>24?14:17,Dim,1);
   Line(M+168,B,M+186,B,Bronze,2);
   Line(M+180,B-6,M+186,B,Gold,2);Line(M+180,B+6,M+186,B,Gold,2);
   Label(NewKey,M+334,B,NewKey.Len()>24?14:17,Leaf,1,true);
  }
 }else{
  Label(BindingName(CaptureKey),M,Top+101,28,Ivory,1,true);
  const FString ChordText=PendingKeyText();
  Box(M-289,Top+136,578,50,Fade(Deep,.85f));
  Line(M-289,Top+186,M+289,Top+186,Bronze);
  Label(ChordText.IsEmpty()?FString(TEXT("Press a key or mouse button")):ChordText,M,Top+161,19,Gold,1,true);
  if(KeyFeedback.IsEmpty())Label(TEXT("Hold Shift, Ctrl or Alt and press another key to combine them."),M,Top+217,16,Dim,1);
  else Label(KeyFeedback,M,Top+217,16,Ink("ffab89"),1,true);
  Label(TEXT("Esc    Cancel"),M,Top+259,16,Ivory,1,true);
  return;
 }
 const float BtnY=2*VCenter-Top-104;
 Btn(8063,TEXT("Cancel    Esc"),M-291,BtnY,238,48);
 Btn(8062,ResetKeys?TEXT("Restore defaults    Enter"):TEXT("Swap keys    Enter"),M-39,BtnY,330,48,true);
};

if(Menu==Bindings){
 // Keep navigation and the first action anchored while switching categories.
 const float A=M-650,B=VCenter-397,Ledge=A+48,Spine=A+322,Start=A+348;
 const float KeyAxis=Start+563,ResetAxis=Start+806;
 const Col Copper=Ink("a87044"),Rule=Ink("59432f"),Inlay=Ink("17181a");
 Box(0,0,SX,SY,Fade(Deep,.71f));
 Panel(A,B,1300,794,true);
 // Wind rose from the chart, set into the top of the ledger.
 const float RoseX=Ledge+33,RoseY=B+73;
 for(int I=0;I<8;I++){
  const float Angle=PI*.25f*I;
  const float Dx=C(Angle),Dy=S(Angle),Extent=I%2?17:28;
  for(float Side:{-1.f,1.f}){
   Line(RoseX+Dx*Extent,RoseY+Dy*Extent,RoseX+Dx*9+Dy*Side*4,RoseY+Dy*9-Dx*Side*4,I%2?Copper:Gold,1.6f);
  }
 }
 Gem(RoseX,RoseY,6,Leaf,2);
 Label(TEXT("Key bindings"),Ledge+82,B+73,28,Ivory,0,true);
 Label(TEXT("Hover an action and press a key, or click to record a shortcut."),Start,B+74,17,Dim);
 Btn(8060,TEXT("Back    Esc"),A+1087,B+52,164,43);
 Line(Ledge,B+116,A+1251,B+116,Copper);
 Line(Spine,B+116,Spine,B+699,Rule);
 Gem(Spine,B+116,5,Gold,1.5f);

 const TCHAR* Sections[]={TEXT("Essentials"),TEXT("Combat"),TEXT("Skill bar"),TEXT("Menus"),TEXT("Extras"),TEXT("Prayer")};
 // The first tab keeps Interact in reach, even when its current key is unknown.
 static constexpr int FirstId[]={15,22,0,34,41,12};
 static constexpr int Counts[]={9,13,10,7,4,3};
 static constexpr float Stride[]={58,40,53,73,62,91};
 auto EntryId=[](int Section,int Index){
  if(Section==0)return Index<2?10+Index:FirstId[Section]+Index-2;
  if(Section==1&&Index>=5)return Index==5?45:FirstId[Section]+Index-1;
  return FirstId[Section]+Index;
 };
 Label(TEXT("KEYBOARD  &  MOUSE"),Ledge+13,B+147,14,Gold,0,true);
 for(int I=0;I<6;I++){
  const float Top=B+176+I*56;
  const bool Over=Hot(8050+I,Ledge,Top,254,49),Chosen=KeyTab==I;
  int Changed=0;
  for(int J=0;J<Counts[I];J++)if(!IsDefault(EntryId(I,J)))Changed++;
  Box(Ledge,Top,254,49,Chosen?Ink("5a3623"):Over?Ink("432e22"):Fade(Deep,.49f));
  if(Chosen)Line(Ledge,Top,Ledge,Top+49,Gold,3);
  Gem(Ledge+24,Top+24,7,Chosen||Over?Gold:Bronze,1.5f);
  if(Chosen)Gem(Ledge+24,Top+24,3,Ivory,2);
  Label(Sections[I],Ledge+48,Top+24,18,Chosen||Over?Ivory:Dim,0,true);
  if(Changed)Label(N(Changed),Ledge+234,Top+24,15,Leaf,2,true);
 }
 Line(Ledge+9,B+532,Spine-29,B+532,Rule);
 Label(TEXT("COMBINATIONS"),Ledge+13,B+564,14,Gold,0,true);
 for(int I=0;I<2;I++){
  const float Left=Ledge+13+I*120,Width=I?46:83;
  Box(Left,B+589,Width,35,Copper);Box(Left+1,B+590,Width-2,32,Coal);
  Label(I?TEXT("1"):TEXT("Shift"),Left+Width*.5f,B+606,16,Ivory,1,true);
 }
 Label(TEXT("+"),Ledge+115,B+606,18,Gold,1,true);
 Label(TEXT("Hold Shift, Ctrl or Alt,"),Ledge+13,B+651,16,Dim);
 Label(TEXT("then press another key."),Ledge+13,B+674,16,Dim);

 Label(TEXT("ACTION"),Start+17,B+147,14,Gold,0,true);
 Label(TEXT("CURRENT KEY"),KeyAxis,B+147,14,Gold,1,true);
 Label(TEXT("DEFAULT"),ResetAxis,B+147,14,Gold,1,true);
 for(int I=0;I<Counts[KeyTab];I++){
  const int Id=EntryId(KeyTab,I);
  const float PitchY=Stride[KeyTab],Top=B+170+I*PitchY,Height=PitchY-4,Mid=Top+.5f*Height;
  const bool Changed=!IsDefault(Id);
  const bool Over=Hot(8000+Id,Start,Top,Changed?712:904,Height);
  const Col Accent=Over?Gold:Changed?Leaf:Dim;
  Box(Start,Top,904,Height,Over?Ink("432f23"):Fade(Inlay,I%2?.79f:.98f));
  if(Over||Changed)Line(Start,Top,Start,Top+Height,Accent,3);
  float TextX=Start+17;
  if(KeyTab==2){
   const int Family=KeyReturn==Tree&&BrowseStyle>=0&&BrowseStyle<7?BrowseStyle:Sheet.Style();
   const bool StaffSlot=Sheet.MonkStaff()&&KeyReturn!=Tree;
   Tile(StaffSlot?7:Family,StaffSlot?Id:Sheet.Order[Family][Id],Start+9,Mid-20,40);
   TextX=Start+63;
  }
  if(KeyTab==5){
   const int Vow=Id-11;
   const auto Tone=Ink(VowColor[Vow]);
   Gem(Start+35,Mid,16,Tone,2);Gem(Start+35,Mid,9,Tone);
   if(Sheet.Patron==Vow)Gem(Start+35,Mid,4,Ivory,3);
   Label(BindingName(Id),Start+72,Mid-12,18,Tone,0,true);
   for(const auto& Order:WorkOrders)if(VowId(Order.Op)==Vow)
    Label(Order.Effect,Start+72,Mid+14,15,Dim);
  }else Label(BindingName(Id),TextX,Mid,17,Over?Ivory:Dim,0,true);
  const float KeyHeight=FMath::Min(39.f,Height-6);
  Box(KeyAxis-145,Mid-KeyHeight*.5f,290,KeyHeight,Over||Changed?Accent:Rule);
  Box(KeyAxis-144,Mid-KeyHeight*.5f+1,288,KeyHeight-3,Over?Ink("714226"):Ink("201f1e"));
  const FString KeyLabel=FullKey(Id);
  Label(KeyLabel,KeyAxis,Mid-1,KeyLabel.Len()>24?14:17,Over?Ivory:Changed?Leaf:Gold,1,true);
  if(Changed)Btn(8100+Id,TEXT("Reset to  ")+DefaultKey(Id),ResetAxis-91,Mid-KeyHeight*.5f,182,KeyHeight,false,15);
  else Label(DefaultKey(Id),ResetAxis,Mid,16,Dim,1);
 }
 if(KeyTab==4){
  Line(Start,B+450,Start+904,B+450,Rule);
  Label(TEXT("RESERVED KEYS"),Start+17,B+485,14,Gold,0,true);
  const TCHAR* FixedKeys[]={TEXT("Esc"),TEXT("F11"),TEXT("F12")};
  const TCHAR* FixedActions[]={TEXT("Cancel or go back"),TEXT("Toggle fullscreen"),TEXT("Quit to desktop")};
  for(int I=0;I<3;I++){
   const float Mid=B+535+I*54;
   Label(FixedActions[I],Start+17,Mid,17,Dim);
   Label(FixedKeys[I],KeyAxis,Mid,17,Gold,1,true);
  }
 }
 if(KeyTab==5){
  TradeIcon(9,Start+19,B+492,61,Bronze);
  Label(TEXT("Prayer"),Start+98,B+505,25,Ivory,0,true);
  Label(TEXT("Rank  ")+N(TradeLevel(Sheet.Trades[16]))+TEXT("     /     ")+N(Sheet.Faith)+TEXT(" faith"),Start+98,B+539,16,Gold);
  Meter(Start+19,B+575,865,8,Sheet.Faith/100.f,Ink(VowColor[Sheet.Patron]));
  Label(TEXT("Only one vow can be active. Press its shortcut again to pause it."),Start+19,B+621,17,Ivory);
  Label(TEXT("Offer relics to renew your faith. Mercy unlocks at prayer rank 2."),Start+19,B+656,16,Dim);
 }
 Line(Ledge,B+701,A+1251,B+701,Copper);
 Gem(Spine,B+701,5,Gold,1.5f);
 if(KeyFeedback.IsEmpty()&&KeyTab==1)
  Label(KeyText(26)+TEXT("   Ping an enemy for five seconds       ")+KeyText(45)+TEXT("   Toggle target lock"),Ledge+13,B+739,16,Dim,0,false,920);
 else if(KeyFeedback.IsEmpty())Label(TEXT("Changes save automatically. You can review any key conflict before swapping."),Ledge+13,B+739,16,Dim);
 else Label(KeyFeedback,Ledge+13,B+739,16,Leaf,0,true);
 Btn(8061,TEXT("Restore all defaults"),A+1008,B+718,243,42);
 DrawBindPopup();
 return;
}
