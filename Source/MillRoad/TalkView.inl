if(Menu==Conversation){
 const int OfferId=Story::Offer(*this,Talk.Tier,Talk.Role);
 const int JobId=Talk.Topic-10;
 const bool HasQuest=JobId>=0;
 const bool ShopQuest=!HasQuest&&OfferId>=0&&Talk.Role!=8;
 const float Extra=HasQuest||ShopQuest?55.f:0.f;
 const float TalkTop=SY-289-Extra,LeftEdge=M-579;
 const bool Speaking=Talk.Shown<Talk.Line.Len();
 // Keep the lower frame and the dialogue wrap fixed as the voice plays.
 for(int I=0;I<20;++I)Box(0,TalkTop-80+I*5,SX,5,Fade(Deep,.32f*I/20.f));
 Box(0,TalkTop+20,SX,269+Extra,Fade(Deep,.32f));
 Panel(LeftEdge,TalkTop,1158,261+Extra);
 Box(LeftEdge+25,TalkTop+23,1108,215+Extra,Fade(Deep,.58f));
 static constexpr const char* Tints[]={"99d9cc","ffab77","ffda90","a8e3ff","abea9d","d2b5ff","ff9584"};
 const Col Enamel=Talk.Role==1?Ink("ffb476"):Talk.Role==5?Ink("e6c485"):Ink(Tints[Talk.Tier]);
 Line(LeftEdge+59,TalkTop+79,M+522,TalkTop+79,Fade(Bronze,.75f));
 // Four copper mill sails with a bright hub.
 const float HubX=LeftEdge+72,HubY=TalkTop+51;
 for(int Sail=0;Sail<4;Sail++){
  const float Angle=Sail*PI*.5f+.25f*Talk.Elapsed+.35f;
  const float Dx=C(Angle),Dy=S(Angle);
  Line(HubX,HubY,HubX+Dx*18,HubY+Dy*18,Enamel,2);
  Line(HubX+Dx*8-Dy*3,HubY+Dy*8+Dx*3,HubX+Dx*17-Dy*3,HubY+Dy*17+Dx*3,Enamel,4);
 }
 Gem(HubX,HubY,5,Gold,2);
 Label(Talk.Name,LeftEdge+108,TalkTop+49,30,Gold);
 if(HasQuest){
  const auto& Job=Story::Jobs[JobId];
  const int Stage=Story::State(*this,JobId);
  const FString Status=!Stage?FString(TEXT("OFFER")):Stage==5?FString(TEXT("COMPLETE")):Stage==4?FString(TEXT("READY")):
   FString::Printf(TEXT("STEP %d OF %d"),Stage,Story::Count(JobId));
  Label((Job.Main?TEXT("THE KING'S SHARE    /    "):TEXT("SIDE QUEST    /    "))+Status,M+112,TalkTop+51,14,Enamel,2,true,335);
  Label(Job.Title,M+514,TalkTop+50,22,Ivory,2,true,376);
 }else Label((Talk.Tier?FString(Regions[Talk.Tier])+TEXT("   /   ")+Talk.Job:Talk.Job).ToUpper(),M+514,TalkTop+52,15,Enamel,2,true);
 int BreakAt=Talk.Line.Find(TEXT("\n"));
 if(BreakAt<0&&Talk.Line.Len()>70){
  for(int I=1;I<Talk.Line.Len();++I)
   if(Talk.Line[I]==' '&&FMath::Abs(2*I-Talk.Line.Len())<FMath::Abs(2*BreakAt-Talk.Line.Len()))BreakAt=I;
 }
 const FString Spoken=Talk.Line.Left(Talk.Shown);
 Label(BreakAt<0?Spoken:Spoken.Left(BreakAt),LeftEdge+66,TalkTop+(BreakAt<0?123:108),22,Ivory,0,false,1008);
 if(BreakAt>=0&&Talk.Shown>BreakAt)Label(Spoken.Mid(BreakAt+1),LeftEdge+66,TalkTop+141,22,Ivory,0,false,875);
 if(Speaking){
  Hot(9004,LeftEdge+35,TalkTop+84,1086,85);
  Label(TEXT("Space   Skip"),M+515,TalkTop+147,14,Dim,2);
 }
 const float TalkRow=TalkTop+177+Extra;
 if(HasQuest){
  const auto& Job=Story::Jobs[JobId];
  const int Stage=Story::State(*this,JobId);
  const bool Turn=Stage==4&&Talk.Role==Job.Giver&&Talk.Tier==JobId/10;
  const int Follow=Stage==5?Story::Next(*this,JobId):-1;
  const bool ContinueHere=Follow>=0&&Follow==OfferId;
  const FString Direction=!Stage?Story::Objective(*this,JobId,0):
   Turn?FString(TEXT("Ready to turn in")):ContinueHere?TEXT("Next    /    ")+FString(Story::Jobs[Follow].Title):
   Story::Instruction(*this,JobId);
  Box(LeftEdge+54,TalkTop+168,1050,46,Fade(Enamel,.075f));
  Gem(LeftEdge+76,TalkTop+191,5,Stage>=4?Leaf:Gold,2);
  Label(Direction,LeftEdge+95,TalkTop+191,17,Stage>=4?Leaf:Gold,0,true,696);
  if(!Stage||Turn||Stage==5)
   Label((Stage==5?FString(TEXT("Earned    ")):FString())+Story::Reward(JobId),M+508,TalkTop+191,16,Gold,2,true,288);
  else if(Stage<4)Label(Story::Location(*this,JobId),M+508,TalkTop+191,15,Enamel,2,false,288);
  if(!Stage||Turn||ContinueHere){
   Btn(ContinueHere?9008:9006,ContinueHere?TEXT("Enter    Hear the next request"):Turn?TEXT("Enter    Turn in quest"):TEXT("Enter    Accept quest"),
       LeftEdge+54,TalkRow,426,49,true,17);
   Btn(9007,!Stage?TEXT("Backspace    Maybe later"):TEXT("Backspace    Other topics"),LeftEdge+492,TalkRow,340,49,false,16);
   Btn(9003,TEXT("Esc    Farewell"),LeftEdge+844,TalkRow,260,49,false,16);
  }else{
   Btn(9003,TEXT("Enter  /  Esc    Farewell"),LeftEdge+54,TalkRow,540,49,true,17);
   Btn(9007,TEXT("Backspace    Other topics"),LeftEdge+606,TalkRow,498,49,false,16);
  }
  return;
 }
 if(Talk.Role==8&&OfferId<0){
  Btn(9001,TEXT("1    ")+Talk.TopicA,LeftEdge+54,TalkRow,383,49,Talk.Topic==1,16);
  Btn(9002,TEXT("2    ")+Talk.TopicB,LeftEdge+449,TalkRow,383,49,Talk.Topic==2,16);
  Btn(9003,TEXT("Enter  /  Esc    Farewell"),LeftEdge+844,TalkRow,260,49,true,16);
  return;
 }
 if(OfferId>=0){
  const int Stage=Story::State(*this,OfferId);
  const FString Prefix=Stage==4?TEXT("?    "):Stage?TEXT("Review    "):TEXT("!    ");
  if(Talk.Role==8){
   Btn(9000,TEXT("Enter   ")+Prefix+Story::Jobs[OfferId].Title,LeftEdge+54,TalkRow,387,49,true,15);
   Btn(9001,TEXT("1    ")+Talk.TopicA,LeftEdge+453,TalkRow,226,49,Talk.Topic==1,15);
   Btn(9002,TEXT("2    ")+Talk.TopicB,LeftEdge+691,TalkRow,246,49,Talk.Topic==2,15);
   Btn(9003,TEXT("Esc   Farewell"),LeftEdge+949,TalkRow,155,49,false,16);
   return;
  }
  Btn(9005,TEXT("3    ")+Prefix+Story::Jobs[OfferId].Title,LeftEdge+54,TalkTop+169,1050,48,Stage==4,17);
 }
 Btn(9000,TEXT("Enter   ")+Talk.Service,LeftEdge+54,TalkRow,265,49,true,16);
 Btn(9001,TEXT("1    ")+Talk.TopicA,LeftEdge+331,TalkRow,263,49,Talk.Topic==1,15);
 Btn(9002,TEXT("2    ")+Talk.TopicB,LeftEdge+606,TalkRow,302,49,Talk.Topic==2,15);
 Btn(9003,TEXT("Esc   Farewell"),LeftEdge+920,TalkRow,184,49,false,16);
 return;
}
