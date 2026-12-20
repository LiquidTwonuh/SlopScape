// Included before the usual dialogue overlay. Both conversations have
// their own close-up, leaving the upper part of the scene unobstructed.
if(Menu==LastMasterPage){
 auto DrawLastHunt=[&](){
  const bool Ash=ReefTalk.Ash;
  const bool Won=(Sheet.Marks&(Ash?Hero::AshWon:Hero::ReefWon))!=0;
  const bool Claimed=(Sheet.Marks&(Ash?Hero::AshGiven:Hero::StaffGiven))!=0;
  const int Choice=LastMasterChoice();
  const Col Accent=Ash?Ink("83ddcf"):Ink("dfb2fa");
  const float Left=M-576,Top=SY-319;
  for(int I=0;I<16;++I)Box(0,Top-64+I*4,SX,4,Fade(Deep,.023f*I));
  Panel(Left,Top,1152,295,true);
  // A clapper beneath a pair of sloping bells for Garran, a split
  // obsidian point and twin barbs for Hester.
  const float CrestX=Left+62,CrestY=Top+53;
  for(float Sign:{-1.f,1.f}){
   Line(CrestX,CrestY-17,CrestX+Sign*10,CrestY-9,Accent,2);
   Line(CrestX+Sign*10,CrestY-9,CrestX+Sign*15,CrestY+8,Accent,2);
   Line(CrestX+Sign*15,CrestY+8,CrestX,CrestY+(Ash?8:1),Gold,2);
  }
  Gem(CrestX,CrestY+(Ash?13:1),Ash?3:8,Accent,2);
  if(!Ash)Line(CrestX,CrestY+3,CrestX,CrestY+18,Gold,2);
  Label(Ash?TEXT("Garran"):TEXT("Hester"),Left+94,Top+53,29,Ivory,0,true);
  Label(Ash?TEXT("B E L L F O U N D E R"):TEXT("S L A Y E R    M A S T E R"),Left+249,Top+55,13,Accent,0,true);
  Label(Ash?TEXT("Heart of Adamant"):TEXT("One Last Hunt"),Left+1096,Top+53,23,Gold,2,true);
  Line(Left+52,Top+83,Left+1100,Top+83,Bronze);

  const TCHAR *FirstLine,*SecondLine,*Objective;
  if(ReefTalk.Asking){
   if(Ash){
    FirstLine=Won?TEXT("Hear that? Just the fork this time."):TEXT("Wait for the second note. There. Feel it in your teeth?");
    SecondLine=Won?TEXT("I'd forgotten how short a sound it makes."):TEXT("That's him answering. There's half a mile of sea between us.");
    Objective=TEXT("The broken fork    /    Ringing Hollow");
   }else{
    FirstLine=TEXT("I taught the Sovereign to tie a harpoon knot. He was nine.");
    SecondLine=TEXT("He used it to fasten a chain to the thing that taught him to burn.");
    Objective=TEXT("Vesperax    /    Furnace Reef");
   }
  }else if(Choice==9860){
   FirstLine=Ash?TEXT("I put the last of my son's steel into a bell."):TEXT("When the Sovereign died, something hauled his chain back out to sea.");
   SecondLine=Ash?TEXT("The dragon swallowed it whole. I can hear it every time he turns."):
                       TEXT("His end was still warm. I need a hunter for the other end.");
   Objective=Ash?TEXT("Hunt Silex, the adamantite dragon    /    Mirror Atoll    /    Level 89    /    Assbringer, a greatsword"):
                 TEXT("Hunt Vesperax, the Obsidian Dragon    /    Furnace Reef    /    Level 99    /    Monk battle staff");
  }else if(Choice==9863){
   FirstLine=Ash?TEXT("I cast a little handbell for the ferry."):TEXT("Maud came by to ask what to put down for my occupation.");
   SecondLine=Ash?TEXT("First time the boatman rang it, I slept right through."):TEXT("Told her I might try fishing.");
   Objective=Ash?TEXT("Heart of Adamant    /    Complete"):TEXT("One Last Hunt    /    Complete");
  }else if(Choice==9862){
   FirstLine=Ash?TEXT("Assbringer. That was what my son called his first blade."):TEXT("Found the far end of the chain in the shallows.");
   SecondLine=Ash?TEXT("He made it out of a nail. Carried it everywhere."):TEXT("I'd like to hang it from the pier. Give the mussels something to grow on.");
   Objective=Ash?TEXT("Dragon slain    /    Assbringer recovered"):TEXT("Vesperax slain    /    Battle staff recovered");
  }else if(Won&&!Claimed){
   FirstLine=Ash?TEXT("You left the sword on Mirror Atoll."):TEXT("Your staff is still out on Furnace Reef.");
   SecondLine=TEXT("Make room in your pack. I'll see you back across.");
   Objective=Ash?TEXT("Free one pack slot and return for Assbringer."):TEXT("Free one pack slot and return for the battle staff.");
  }else{
   FirstLine=Ash?TEXT("The ferryman knows that note. He'll take you across."):TEXT("There's a skiff waiting. Keep your hands off the chain.");
   SecondLine=Ash?TEXT("When you reach Mirror Atoll, listen for the bell."):TEXT("Strike the black glass on Furnace Reef. He'll come up for air.");
   Objective=Ash?TEXT("Take passage to Mirror Atoll    /    Ring the drowned bell and slay Silex    /    Level 89"):
                 TEXT("Take passage to Furnace Reef    /    Defeat Vesperax    /    Level 99");
  }
  Label(FirstLine,Left+56,Top+109,21,Ivory,0,false,1040);
  Label(SecondLine,Left+56,Top+140,21,Ivory,0,false,1040);
  Label(Objective,Left+56,Top+181,17,Accent,0,true,1040);
  const float RowY=Top+210;
  if(ReefTalk.Asking){
   Btn(9865,TEXT("Enter    Back"),Left+55,RowY,299,49,true,16);
   Btn(9863,TEXT("Farewell"),Left+843,RowY,254,49,false,16);
   return;
  }
  const TCHAR* Primary=Choice==9860?TEXT("Enter    Accept hunt"):Choice==9861?TEXT("Enter    Take passage"):
                       Choice==9862?TEXT("Enter    Close the hunt"):TEXT("Enter    Farewell");
  Btn(Choice,Primary,Left+55,RowY,272,49,true,16);
  Btn(9864,Ash?TEXT("1    Sound the fork"):TEXT("1    Whose chain?"),Left+339,RowY,247,49,false,16);
  if(Won&&Claimed)Btn(9861,TEXT("2    Take passage"),Left+598,RowY,231,49,false,16);
  if(Choice!=9863)Btn(9863,TEXT("Esc    Farewell"),Left+841,RowY,256,49,false,16);
 };
 DrawLastHunt();
 return;
}
if(Menu==Play&&Video.ExploreHints&&!AtSea&&!Flying&&!CampActive()){
 for(const auto* Person:{&ReefMaster,&AshMaster}){
  const bool Ash=Person==&AshMaster;
  if(!Person->Body||Person->Body->IsHidden()||(!Ash&&!(Sheet.Marks&(4<<6))))continue;
  const double Dist=V::DistSquared(Units[0].Feet(),Person->Home);
  if(Dist>2350.*2350.)continue;
  FVector2D Pin;
  if(!PC->ProjectWorldLocationToScreen(Person->Home+Up*221,Pin))continue;
  Pin/=K;
  if(Pin.X<90||Pin.X>SX-90||Pin.Y<92||Pin.Y>SY-185||
     (Pin.X>SX-412&&Pin.Y<241)||(Pin.X<310&&Pin.Y<220)||
     !Visible(Host->Eye->GetActorLocation(),Person->Home+Up*153))continue;
  const bool Closed=(Sheet.Marks&(Ash?Hero::AshClosed:Hero::ReefClosed))!=0;
  const bool Ready=!Closed&&(Sheet.Marks&(Ash?Hero::AshWon:Hero::ReefWon))&&(Sheet.Marks&(Ash?Hero::AshGiven:Hero::StaffGiven));
  const bool Offer=!Closed&&!(Sheet.Marks&(Ash?Hero::AshAccepted:Hero::ReefChart));
  const Col Hue=Ready?Leaf:Offer?Gold:Dim;
  const float PinX=Pin.X,PinY=Pin.Y;
  if(Offer||Ready){
   Box(PinX-14,PinY-17,28,34,Fade(Deep,.93f));
   Line(PinX-14,PinY-17,PinX+14,PinY-17,Hue,2);
   for(float Sign:{-1.f,1.f}){
    Line(PinX+Sign*13,PinY-17,PinX+Sign*13,PinY+10,Bronze,2);
    Line(PinX+Sign*13,PinY+10,PinX,PinY+19,Hue,2);
   }
   Gem(PinX,PinY-17,3,Hue,2);
   Label(Ready?TEXT("?"):TEXT("!"),PinX,PinY-1,26,Hue,1,true);
  }else{
   Gem(PinX,PinY,9,Deep,5);Gem(PinX,PinY,9,Hue,2);
  }
  if(PinY>180&&(Dist<850.*850.||Video.ExploreHints==2)){
   Box(PinX-83,PinY-66,166,45,Fade(Deep,.88f));
   Label(Person->Epithet,PinX,PinY-53,16,Ivory,1,true);
   Label(Ash?TEXT("B E L L F O U N D E R"):TEXT("S L A Y E R    M A S T E R"),PinX,PinY-33,11,Gold,1,true);
  }
 }
}
