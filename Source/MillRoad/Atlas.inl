if(Menu==Chart){
  const float Left=M-655,Top=VCenter-403,Side=760,A=Left+22,B=Top+23,Q=A+793;
  Panel(Left,Top,1310,806,true);
  Box(A-2,B-2,Side+4,Side+4,Bronze);
  if(Host->WorldMap)H->DrawTexture(Host->WorldMap,K*A,K*B,K*Side,K*Side,0,0,1,1,FLinearColor::White,BLEND_Opaque);
  const TCHAR* Types[]={TEXT("Waystone"),TEXT("Town"),TEXT("Patrol"),TEXT("Stronghold"),TEXT("Boss"),TEXT("Landmark"),TEXT("Harbor"),TEXT("Island")};
  const char* Tints[]={"fff4b7","ffcb79","eb7753","fa8e4d","f54238","c4ff98","62e6ff","ba93ff"};
  int Over=-1,Found=0,Conquered=0;
  const int Pins=MarkedSites+(CopperFirst>=0?28:0);
  for(int Pin=0;Pin<Pins;++Pin){
   const int I=Pin<MarkedSites?Pin:PostStart((Pin-MarkedSites)/4)+(Pin-MarkedSites)%4;
   const auto& Place=Sites[I];
   const float U=A+Side*(.5+Place.At.Y/520000.),V0=B+Side*(.5-Place.At.X/520000.);
   const bool Known=Discovered(I);
   const int Kind=Place.Kind;
   if(Known)++Found;
   const float R=Kind==0?10:Kind==4?8:Kind==1?7:5;
   bool Hover=Hot(1000+I,U-R-3,V0-R-3,2*R+6,2*R+6);
   if(Hover)Over=I;
   Col Hue=Hover?Ivory:Known&&Kind>=2&&Kind<=4?Leaf:Ink(Tints[Kind]);
   Gem(U,V0,R,Deep,5);Gem(U,V0,R,Hue,2);
   if(Kind==0||Hover||Destination==I)Gem(U,V0,R+4,Hover?Ivory:Gold,1.6);
   if(Kind==0||Kind==4||Known)Box(U-2,V0-2,4,4,Hue);
   if(Kind==0){
    const float NameY=V0+(I==0?45:24);
    Box(U-63,NameY-10,126,20,Fade(Deep,.81));
    Label(Place.Name,U,NameY,13,Ivory,1,true);
   }
  }
  FVector QuestPos;
  FString QuestLabel;
  if(QuestPin(QuestPos,QuestLabel)){
   float MarkX=A+Side*(.5+QuestPos.Y/520000.),MarkY=Top+23+Side*(.5-QuestPos.X/520000.);
   Gem(MarkX,MarkY,16,Deep,5);Gem(MarkX,MarkY,16,Gold,2.3);
   float CenterX=FMath::Clamp(MarkX,A+128,A+Side-128);
   float CenterY=MarkY+(MarkY<Top+69?42:-32);
   Box(CenterX-119,CenterY-12,238,24,Fade(Deep,.9f));
   Label(KeyText(38)+TEXT("    ")+QuestLabel,CenterX,CenterY,14,Gold,1,true);
  }
  float U=A+Side*(.5+P.Feet().Y/520000.),V0=B+Side*(.5-P.Feet().X/520000.);
  V Ray=Dir(Yaw);
  for(int Sign:{1,-1}){
   V Tail=Dir(Yaw+Sign*139);
   Line(U+Ray.Y*13,V0-Ray.X*13,U+Tail.Y*11,V0-Tail.X*11,Deep,7);
   Line(U+Ray.Y*13,V0-Ray.X*13,U+Tail.Y*11,V0-Tail.X*11,Ivory,3.5);
  }
  Label(TEXT("M I L L   R O A D      /      A T L A S"),Q,Top+52,14,Gold,0,true);
  Label(Regions[Region],Q,Top+94,35,Ivory,0,true);
  for(int I=0;I<7;++I)if(Sheet.Marks&(4<<I))++Conquered;
  Label(N(Found)+TEXT(" / ")+N(Pins)+TEXT(" sites     ·     ")+N(Conquered)+TEXT(" / 7 rulers defeated"),Q,Top+133,17,Leaf,0,true);
  for(int I=0;I<7;++I){
   int Way=Sites.IndexOfByPredicate([&](const Site& S0){return S0.Kind==0&&S0.Tier==I;});
   if(Way<0)continue;
   float Y0=Top+166+I*49;
   bool Hover=Hot(1000+Way,Q,Y0,437,45);
   if(Hover)Over=Way;
   Box(Q,Y0,437,45,Hover?Ink("65452c"):I==Region?Ink("483325"):Fade(Deep,.75));
   Gem(Q+20,Y0+22,7,Discovered(Way)||Trial?Gold:Dim,2);
   Label(Regions[I],Q+43,Y0+22,18,Ivory,0,true);
   Label(TEXT("Lv ")+N(Floors[I])+TEXT(" - ")+N(Floors[I+1]-1),Q+420,Y0+22,15,Gold,2,true);
  }
  if(Over<0&&(Destination<MarkedSites||IsPost(Destination))&&Sites.IsValidIndex(Destination))Over=Destination;
  if(Over>=0){
   auto& Place=Sites[Over];
   Label(Place.Kind==4?FString(Lords[Place.Tier]):Place.Name,Q,Top+550,24,Ivory,0,true);
   Label(FString(Types[Place.Kind])+TEXT("    /    ")+N(V::Dist(P.Feet(),Place.At)/100)+TEXT(" m    /    ")+Tiers[Place.Tier],Q,Top+583,17,Gold);
   Label(Trial?TEXT("Click to travel in trial mode"):Place.Kind==0&&Discovered(Over)?TEXT("Click to travel to this waystone"):Destination==Over?TEXT("Click to unpin"):TEXT("Click to mark on your compass"),Q,Top+620,16,Leaf);
  }else{
   for(int I=0;I<8;++I){
    float A1=Q+8+I%4*111,B1=Top+551+I/4*34;
    Gem(A1,B1,5,Ink(Tints[I]),2);Label(Types[I],A1+12,B1,14,Ivory);
   }
   Label(Trial?TEXT("Trial    /    Select any site to travel"):CopperFirst>=0?TEXT("Select an outpost to mark your compass"):TEXT("Visit a waystone to unlock fast travel"),Q,Top+626,17,Leaf);
  }
  if(CopperFirst>=0){
   Line(Q,Top+650,Q+437,Top+650,Bronze);
   Label(TEXT("Outposts"),Q,Top+673,17,Gold,0,true);
   Btn(1,TEXT("Close"),Q+334,Top+656,103,31,false,14);
   Label(FString(Sheet.Marks&(4<<Region)?TEXT("Felled   "):TEXT("Hunt   "))+Lords[Region],Q+316,Top+673,14,Ivory,2,true);
   for(int J=0;J<4;J++){
    int Id=PostStart(Region)+J;
    const float X0=Q+(J%2)*221,Y0=Top+690+(J/2)*44;
    const bool PostHover=Hot(1000+Id,X0,Y0,216,40);
    Box(X0,Y0,216,40,PostHover?Ink("65452c"):Fade(Deep,.82));
    Gem(X0+17,Y0+20,6,Discovered(Id)?Leaf:Ink("ed9054"),2);
    Label(Sites[Id].Name,X0+34,Y0+20,16,Destination==Id||PostHover?Gold:Ivory);
    if(PostHover){
     auto& Place=Sites[Id];
     Gem(A+Side*(.5+Place.At.Y/520000.),B+Side*(.5-Place.At.X/520000.),13,Gold,2);
    }
   }
   return;
  }
  Line(Q,Top+662,Q+437,Top+662,Bronze);
  Label(TEXT("Regional hunt"),Q,Top+699,17,Gold,0,true);
  Label(FString(Sheet.Marks&(4<<Region)?TEXT("Defeated   "):TEXT("Hunt   "))+Lords[Region],Q,Top+733,19,Ivory,0,true);
  Btn(1,TEXT("Close    M"),Q+310,Top+704,127,46);
  return;
 }
