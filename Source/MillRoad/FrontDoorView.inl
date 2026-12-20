if(Menu==TitleScreen){
 // A chart-maker's crest above the choices. Leave the right two thirds to the village.
 const float T=float(FPlatformTime::Seconds()-TitleOpened);
 const float Axis=354+(SX-1600)*.12f,Top=VCenter-450;
 const Col Sea=Ink("071722"),Brass=Ink("cb9254"),Pearl=Ink("fff2c6"),Surf=Ink("90e3dc");
 const bool Moved=!FrontCursor.Equals(Cursor,.75);
 FrontCursor=Cursor;
 // Adjacent tint bands share pixel edges. Even a half-pixel overlap
 // otherwise draws dark seams across the sky and the active selection.
 auto Wash=[&](float X0,float Y0,float Width,float Height,bool Vertical,Col Tone,float Alpha,int Steps){
  const float Extent=(Vertical?Height:Width)*K;
  const float Origin=(Vertical?Y0:X0)*K;
  float Prior=FMath::RoundToFloat(Origin);
  for(int I=1;I<=Steps;I++){
   const float Edge=FMath::RoundToFloat(Origin+I*Extent/Steps);
   const auto Shade=Fade(Tone,Alpha*(1-Ease((I-.5f)/Steps)));
   if(Edge!=Prior){
    if(Vertical)H->DrawRect(Shade,X0*K,FMath::Min(Prior,Edge),Width*K,FMath::Abs(Edge-Prior));
    else H->DrawRect(Shade,FMath::Min(Prior,Edge),Y0*K,FMath::Abs(Edge-Prior),Height*K);
   }
   Prior=Edge;
  }
 };
 Box(0,0,FMath::RoundToFloat((Axis-218)*K)/K,SY,Fade(Sea,.95f));
 Wash(Axis-218,0,790,SY,false,Sea,.95f,192);
 Wash(0,SY,SX,-224,true,Deep,.51f,60);
 // Rising embers along the boundary of light and shadow.
 for(int I=0;I<34;I++){
  float Phase=FMath::Frac(.618f*I+T*(.039f+.002f*(I%7)));
  float X0=Axis+270+(I*197)%375+36*S(6*Phase+I),Y0=SY*(1-Phase);
  float Alpha=.92f*FMath::Square(S(PI*Phase));
  Line(X0,Y0,X0+2,Y0-2,Fade(I%4?Gold:Ivory,Alpha),I%3+1);
 }
 auto Ruling=[&](float Y0,float Gap){
  for(float Side:{-1.f,1.f}){
   Line(Axis+Side*Gap,Y0,Axis+Side*213,Y0,Fade(Brass,.85f),1.5);
   Gem(Axis+Side*220,Y0,3,Gold,1.5);
  }
 };
 const float Heart=Top+157;
 // A two-sail cutter in the bezel of a brass compass.
 for(int I=0;I<64;I++){
  float Arc=I*PI/32,NextA=(I+1)*PI/32;
  float R0=I%8?I%4?71:66:60;
  Line(Axis+C(Arc)*R0,Heart+S(Arc)*R0,Axis+C(Arc)*75,Heart+S(Arc)*75,I%4?Brass:Pearl,1.4);
  Line(Axis+C(Arc)*78,Heart+S(Arc)*78,Axis+C(NextA)*78,Heart+S(NextA)*78,I<32?Surf:Gold,1.7);
 }
 Ruling(Heart,95);
 for(int I=0;I<4;I++){
  float Arc=I*PI*.5f;
  Gem(Axis+86*C(Arc),Heart+86*S(Arc),6,Gold,2);
 }
 const float Heave=Heart+2.3f*S(T*1.65f);
 TArray<FCanvasUVTri> Sails;
 auto Pennant=[&](float A,float B,float D,float E,float F,float G,Col Light,Col Shade){
  auto& Tri=Sails.AddDefaulted_GetRef();
  Tri.V0_Pos={(A+Axis)*K,(B+Heave)*K};Tri.V1_Pos={(D+Axis)*K,(E+Heave)*K};Tri.V2_Pos={(F+Axis)*K,(G+Heave)*K};
  Tri.V0_Color=Light;Tri.V1_Color=Shade;Tri.V2_Color=Light;
 };
 Pennant(-8,-44,-39,8,-8,3,Pearl,Brass);
 Pennant(-3,-40,40,2,0,-3,Pearl,Brass);
 Pennant(-3,-40,0,5,40,2,Gold,Pearl);
 Pennant(-6,-51,21,-44+2*S(T*2.6f),-6,-39,Gold,Ink("ed6538"));
 Pennant(-45,13,26,25,49,9,Gold,Brass);
 Pennant(-45,13,-26,25,26,25,Gold,Brass);
 H->Surface()->K2_DrawTriangle(nullptr,MoveTemp(Sails));
 Line(Axis-6,Heave-53,Axis-6,Heave+15,Gold,2.1);
 for(int I=0;I<22;I++)for(int J=0;J<2;J++){
  float Left=Axis+(I-11)*(J?2.35f:3.6f);
  auto Tide=[&](int N0){return Heart+31+J*9+2.4f*S(N0*.5f+T*2+J);};
  Line(Left,Tide(I),Left+(J?2.35:3.6),Tide(I+1),J?Surf:Pearl,2);
 }
 const TCHAR* GameTitle=TEXT("SlopScape");
 Label(GameTitle,Axis+2,Top+303,78,Deep,1,true);
 Label(GameTitle,Axis,Top+299,78,Pearl,1,true);
 Ruling(Top+372,15);
 Gem(Axis,Top+372,8,Gold,2);Gem(Axis,Top+372,3,Surf,2);
 if(!AddressPage&&!SavePicker){
  const TCHAR* Choices[]={TEXT("Play solo"),TEXT("Host co-op"),TEXT("Join co-op"),TEXT("Settings"),TEXT("Quit to desktop")};
  const TCHAR* Hints[]={TEXT("Choose a character or begin a new journey."),TEXT("Invite one friend on your local network."),TEXT("Join a friend using their local address."),TEXT("Display, graphics, sound and controls."),TEXT("Close the game.")};
  for(int I=0;I<5;I++){
   const float B=Top+431+65*I;
   if(Hot(5800+I,Axis-214,B-29,428,58)&&Moved)FrontChoice=I;
  }
  for(int I=0;I<5;I++){
   const float B=Top+431+65*I;
   const bool Active=FrontChoice==I;
   if(Active)for(float Side:{-1.f,1.f}){
    Wash(Axis,B-28,Side*225,56,false,Ink("2b7379"),.69f,48);
    for(float D:{-28.f,28.f})Line(Axis,B+D,Axis+189*Side,B+D,Brass);
    float Arrow=Axis+Side*(182+3*S(T*3));
    Gem(Arrow,B,8,Gold,2);Gem(Arrow,B,3,Pearl,2);
   }
   Label(Choices[I],Axis,B-1,Active?31:27,Active?Pearl:Ivory,1,true);
  }
  Label(EntryError.IsEmpty()?FString(Hints[FrontChoice]):EntryError,Axis,Top+767,17,EntryError.IsEmpty()?Surf:Gold,1);
 }else if(SavePicker){
  const float A=Axis-285,B=Top+395;
  Panel(A,B,570,453);
  Label(TEXT("Choose a character"),Axis,B+38,27,Pearl,1,true);
  for(int I=0;I<5;I++){
   const auto& Profile=SaveRows[I];
   const float YY=B+68+63*I;
   if(Resetting<0&&Hot(5821+I,A+32,YY,Profile.Level?410:506,58)&&Moved)FrontChoice=I;
   const bool PickedRow=Resetting<0&&FrontChoice==I;
   Box(A+32,YY,506,58,Fade(PickedRow?Ink("245259"):Sea,.89));
   if(PickedRow)Line(A+32,YY,A+32,YY+58,Surf,2.6);
   Label(N(I+1),A+51,YY+29,15,Dim,1,true);
   if(Profile.Level>0){
    ItemArt(Profile.Weapon,A+92,YY+29,22,Brass);
    Label(FString(Profile.Weapon.Relic==LegendId::SloppyToppy?Families[Hero::MonkFamily]:Styles[Profile.Weapon.Style])+TEXT("    /    Lv ")+N(Profile.Level),A+126,YY+16,17,Ivory,0,true);
    Label(Regions[Profile.RegionId],A+126,YY+41,15,Dim);
    Label(TEXT("Continue"),A+428,YY+29,15,Surf,2,true);
   }else if(Profile.Level<0)Label(TEXT("Unreadable save"),A+83,YY+29,18,Gold);
   else{
    Gem(A+91,YY+29,12,Brass,2);
    Label(TEXT("New character"),A+126,YY+29,17,PickedRow?Pearl:Dim,0,true);
   }
   if(Profile.Level&&Resetting<0)Btn(5830+I,TEXT("Reset"),A+449,YY+9,79,40,false,15);
  }
  Label(EntryError.IsEmpty()?FString(TEXT("Five independent solo saves")):EntryError,A+34,B+408,15,EntryError.IsEmpty()?Dim:Gold);
  if(Resetting<0)Btn(5814,TEXT("Back    Esc"),A+418,B+388,118,40,FrontChoice==5,15);
  else{
   Box(A,B,570,453,Fade(Deep,.86));
   Panel(A+15,B+82,540,269,true);
   Label(TEXT("Reset slot ")+N(Resetting+1)+TEXT("?"),Axis,B+143,29,Gold,1,true);
   auto& Pick=SaveRows[Resetting];
   Label(Pick.Level>0?FString(Pick.Weapon.Relic==LegendId::SloppyToppy?Families[Hero::MonkFamily]:Styles[Pick.Weapon.Style])+TEXT("    /    Level ")+N(Pick.Level)+TEXT("    /    ")+Regions[Pick.RegionId]:TEXT("Unreadable save"),Axis,B+186,17,Ivory,1,true);
   Label(TEXT("All character progress in this slot will be cleared."),Axis,B+222,16,Dim,1);
   Btn(5814,TEXT("Keep character"),Axis-211,B+255,202,49,!FrontChoice);
   Btn(5840,TEXT("Reset slot"),Axis+9,B+255,202,49,FrontChoice==1);
  }
 }else{
  const float A=Axis-262,B=Top+402;
  const bool Busy=CampJoining();
  Panel(A,B,524,379);
  Label(TEXT("Join a friend"),Axis,B+50,31,Pearl,1,true);
  Label(TEXT("Use the address on your host's screen."),Axis,B+91,17,Dim,1);
  Label(TEXT("HOST ADDRESS"),A+40,B+139,14,Gold,0,true);
  if(!Busy&&Hot(5810,A+40,B+156,337,59)&&Moved)FrontChoice=0;
  Box(A+40,B+156,337,59,FrontChoice==0?Gold:Bronze);
  Box(A+42,B+158,333,55,Sea);
  if(PeerAddress.IsEmpty())Label(TEXT("192.168.1.24"),A+57,B+185,22,Fade(Dim,.62));
  if(AddressSelected)Box(A+54,B+165,PeerAddress.Len()*19,40,Fade(Surf,.38));
  for(int C0=0;C0<PeerAddress.Len();C0++)Label(PeerAddress.Mid(C0,1),A+64+C0*19,B+185,23,Ivory,1,true);
  if(!Busy&&FrontChoice==0&&C(T*4)>0)Box(A+54+AddressCaret*19,B+169,2,31,Surf);
  if(!Busy)Btn(5811,TEXT("Paste"),A+387,B+156,97,59,FrontChoice==1);
  FString Info=EntryError;
  if(Info.IsEmpty()&&CampStatus()!=TEXT("Offline"))Info=CampStatus();
  Label(Info.IsEmpty()?FString(TEXT("Both players must be on the same network.")):Info,Axis,B+251,16,Busy?Surf:Info.IsEmpty()?Dim:Gold,1);
  Btn(5814,Busy?TEXT("Cancel"):TEXT("Back    Esc"),A+40,B+285,167,53,FrontChoice==3);
  if(!Busy)Btn(5812,TEXT("Join    Enter"),A+222,B+285,262,53,FrontChoice==2||FrontChoice==0,19);
  else Label(TEXT("Connecting..."),A+353,B+311,22,Surf,1,true);
 }
 Label(TEXT("C O P P E R H I L L"),SX-55,SY-57,16,Pearl,2,true);
 Line(SX-203,SY-37,SX-55,SY-37,Brass,1.3);
 Gem(SX-44,SY-37,4,Gold,1.3);
 return;
}
