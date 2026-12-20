// Narrative journal. District selection is shared with the Slayer ledger.
// The left page keeps all ten entries in view, including finished stories.
{
 namespace QS=Road::Story;
 const int District=JournalIndex(),FirstId=District*10;
 const int Viewed=QS::Selected(*this),Pinned=QS::Pinned(*this);
 const float Left=L+46,Spine=L+461,RightEdge=L+1098;
 const Col Muted=Ink("a79882"),Rule=Ink("715339"),CurrentInk=Ink("8bdcda");
 const auto& Entry=QS::Jobs[Viewed];
 const int Stage=QS::State(*this,Viewed);
 const bool Delivered=Stage==5,Returning=Stage==4,Underway=Stage>0&&Stage<4;
 const bool Sealed=Stage==0&&!QS::Unlocked(*this,Viewed);
 const bool AtGiver=(Returning||Stage==0)&&!Sealed&&QS::NearGiver(*this,Viewed);
 const bool IsPinned=Pinned==Viewed;
 const bool Choosing=Underway&&Entry.Steps[Stage-1].Kind==QS::Action::Choose&&QS::AtSite(*this,Viewed);
 const bool ReadFrost=JournalHunt==2&&FrostVisible();
 const bool ReadHunt=ReadFrost||((JournalHunt==0||JournalHunt==1)&&HuntVisible(JournalHunt==1));

 // A thin bookmark under a district stays visible while browsing elsewhere.
 for(int I=0;I<7;++I){
  const float X0=Left+151*I;
  Btn(3000+I,Regions[I],X0,T+133,145,36,I==District,15);
  if((Pinned>=0&&Pinned/10==I)||(I==3&&FrostTracked())){
   Line(X0+51,T+171,X0+94,T+171,CurrentInk,2);
   Gem(X0+72,T+171,4,CurrentInk,2);
  }
 }

 Box(Left,T+184,399,420,Fade(Deep,.83f));
 Box(Spine,T+184,RightEdge-Spine,420,Fade(Deep,.89f));
 auto CheckMark=[&](float A,float B){
  Line(A-6,B,A-2,B+4,Leaf,2.3f);
  Line(A-2,B+4,A+6,B-5,Leaf,2.3f);
 };
 // Group by story type without changing the stable order used for saves.
 float ListY=T+184;
 int RegionFinished=0;
 for(bool IsMain : {true,false}){
  int GroupSize=0,GroupDone=0;
  for(int I=FirstId;I<FirstId+10;++I)if(QS::Jobs[I].Main==IsMain){
   ++GroupSize;
   if(QS::State(*this,I)==5)++GroupDone;
  }
  RegionFinished+=GroupDone;
  Box(Left,ListY,399,30,Ink("302720"));
  Label(IsMain?TEXT("MAIN STORY"):TEXT("SIDE QUESTS"),Left+15,ListY+15,14,Gold,0,true);
  Label(N(GroupDone)+TEXT(" / ")+N(GroupSize),Left+382,ListY+15,14,GroupDone==GroupSize?Leaf:Dim,2,true);
  ListY+=30;
  for(int I=FirstId;I<FirstId+10;++I){
   if(QS::Jobs[I].Main!=IsMain)continue;
   const int Status=QS::State(*this,I);
   const bool Chosen=!ReadHunt&&I==Viewed,Over=Hot(3100+I,Left,ListY,399,36);
   const bool Blocked=Status==0&&!QS::Unlocked(*this,I);
   if(Chosen||Over){
    Box(Left,ListY,399,36,Ink(Chosen?"553421":"393029"));
    Line(Left+1,ListY+1,Left+1,ListY+35,Chosen?Gold:Bronze,3);
   }
   const float A=Left+22,B=ListY+18;
   if(Status==5)CheckMark(A,B);
   else if(Blocked){
    Box(A-5,B-1,10,8,Muted);
    Line(A-3,B-1,A-3,B-5,Muted,1.7f);
    Line(A+3,B-1,A+3,B-5,Muted,1.7f);
    Line(A-3,B-5,A+3,B-5,Muted,1.7f);
    Box(A-1,B+1,2,4,Deep);
   }else if(Status==4||Status==0){
    Label(Status==4?TEXT("?"):TEXT("!"),A,B,19,Status==4?Leaf:Gold,1,true);
   }else{
    Gem(A,B,7,CurrentInk,1.7f);
    if(Pinned==I)Gem(A,B,3,CurrentInk,2);
   }
   const TCHAR* Tag=Status==4?TEXT("READY"):Status>0&&Status<4?TEXT("ACTIVE"):
                    Pinned==I?TEXT("FIND"):TEXT("");
   const Col Tone=Chosen||Over?Ivory:Blocked?Muted:Status==5?Dim:Status==4?Leaf:Status>0?CurrentInk:Ivory;
   Label(QS::Jobs[I].Title,Left+41,B,17,Tone,0,Chosen,*Tag?249:337);
   if(*Tag)Label(Tag,Left+383,B,14,Status==4?Leaf:Status==0?Gold:CurrentInk,2,true,79);
   ListY+=36;
  }
 }

 // The map follows the selected giver or the active objective.
 const float Inset=Spine+22,Far=RightEdge-22,Width=Far-Inset;
 auto TwoLines=[&](const FString& Text,float MidY,int Size,Col Tone){
  if(TextMetrics->Measure(Text,Typeface(Size,false)).X<=Width*K){
   Label(Text,Inset,MidY,Size,Tone,0,false,Width);return;
  }
  int Cut=0;
  for(int I=1;I<Text.Len();++I)if(Text[I]==' '&&FMath::Abs(2*I-Text.Len())<FMath::Abs(2*Cut-Text.Len()))Cut=I;
  Label(Text.Left(Cut),Inset,MidY-12,Size,Tone,0,false,Width);
  Label(Text.Mid(Cut+1),Inset,MidY+12,Size,Tone,0,false,Width);
 };
 if(ReadFrost){
#include "FrostJournal.inl"
 }else if(ReadHunt){
#include "HuntJournal.inl"
 }else{
 // An atlas detail of the home district with the dialogue's copper mill seal.
 const float BannerW=RightEdge-Spine;
 if(Host->WorldMap){
  const V Home=QS::Destination(*this,Viewed);
  const float Span=.30f,Height=Span*100.f/BannerW;
  const float U0=FMath::Clamp(.5f+float(Home.Y/520000.)-.78f*Span,0.f,1.f-Span);
  const float V0=FMath::Clamp(.5f-float(Home.X/520000.)-.5f*Height,0.f,1.f-Height);
  H->DrawTexture(Host->WorldMap,Spine*K,(T+184)*K,BannerW*K,100*K,U0,V0,Span,Height,FLinearColor::White,BLEND_Opaque);
  Box(Spine,T+184,BannerW-224,100,Fade(Deep,.82f));
  for(int I=0;I<16;++I)Box(RightEdge-224+14*I,T+184,14,100,Fade(Deep,.82f-.036f*I));
 }
 const float SealX=Far-43,SealY=T+234;
 for(int I=0;I<4;++I){
  const float Angle=I*HALF_PI+.34f,Dx=C(Angle),Dy=S(Angle);
  Line(SealX,SealY,SealX+Dx*27,SealY+Dy*27,Deep,5);
  Line(SealX,SealY,SealX+Dx*27,SealY+Dy*27,Gold,2);
  Line(SealX+Dx*10-Dy*4,SealY+Dy*10+Dx*4,SealX+Dx*24-Dy*4,SealY+Dy*24+Dx*4,Gold,5);
 }
 Gem(SealX,SealY,7,Deep,5);Gem(SealX,SealY,7,Gold,2);
 Line(Spine,T+284,RightEdge,T+284,Bronze,1.5f);
 const TCHAR* PhaseName=Delivered?TEXT("COMPLETE"):Returning?TEXT("READY TO TURN IN"):
                         Underway?TEXT("ACTIVE"):Sealed?TEXT("LOCKED"):TEXT("NOT STARTED");
 const Col PhaseInk=Delivered||Returning?Leaf:Underway?CurrentInk:Gold;
 Label(FString(PhaseName)+(Entry.Main?TEXT("    /    THE KING'S SHARE"):TEXT("    /    SIDE QUEST")),
       Inset,T+205,16,PhaseInk,0,true,Width-100);
 Label(Entry.Title,Inset,T+235,29,Ivory,0,true,Width-100);
 Label(QS::GiverName(Viewed)+TEXT("    /    ")+Regions[District],Inset,T+265,16,Dim,0,true,Width-100);

 TwoLines(QS::Summary(Viewed),T+324,17,Ivory);
 Line(Inset,T+365,Far,T+365,Rule);
 if(Sealed){
  Label(TEXT("REQUIRES"),Inset,T+389,14,Gold,0,true);
  Label(TEXT("Finish the previous quest to continue."),Inset,T+419,18,Ivory,0,false,Width);
  if(Entry.Prereq>=0){
   const int PriorId=FirstId+Entry.Prereq;
   Btn(3100+PriorId,QS::Jobs[PriorId].Title,Inset,T+439,Width,39,true,17);
  }
 }else if(!Underway&&!Delivered){
  Label(Returning?TEXT("ALL OBJECTIVES COMPLETE"):TEXT("TO START THIS QUEST"),Inset,T+389,15,PhaseInk,0,true);
  Label(QS::Location(*this,Viewed),Inset,T+414,20,Ivory,0,true,Width);
  TwoLines(QS::GiverDirections(*this,Viewed,Returning),T+452,17,Dim);
 }else{
  const int StepsInStory=QS::Count(Viewed);
  const FString Progress=Delivered?FString(TEXT("COMPLETED")):TEXT("STEP ")+N(Stage)+TEXT(" OF ")+N(StepsInStory);
  Label(Progress,Inset,T+386,15,PhaseInk,0,true);
  if(Underway)Label(QS::Location(*this,Viewed),Far,T+386,15,Dim,2,true,Width-125);
  for(int I=0;I<StepsInStory;++I){
   const bool Passed=Delivered||Stage>I+1,Now=Stage==I+1;
   const float B=T+413+27*I;
   if(Now)Box(Inset-5,B-13,Width+10,26,Ink("193638"));
   if(Passed)CheckMark(Inset+8,B);
   else{
    Gem(Inset+8,B,6,Now?CurrentInk:Rule,1.7f);
    if(Now)Box(Inset+6,B-2,4,4,CurrentInk);
   }
   Label(QS::Objective(*this,Viewed,I),Inset+29,B,17,Now?Ivory:Dim,0,Now,Width-29);
  }
 }
 Line(Inset,T+490,Far,T+490,Rule);
 Label(Delivered?TEXT("COLLECTED"):TEXT("REWARD"),Inset,T+515,14,Gold,0,true);
 Label(QS::Reward(Viewed),Far,T+515,17,Delivered?Leaf:Ivory,2,true,Width-115);

 if(Choosing){
  FString FirstAnswer,SecondAnswer;
  FString(Entry.Steps[Stage-1].Text).Split(TEXT("|"),&FirstAnswer,&SecondAnswer);
  const float HalfWidth=(Width-12)*.5f;
  Btn(3501,FirstAnswer.TrimStartAndEnd(),Inset,T+543,HalfWidth,43,false,16);
  Btn(3502,SecondAnswer.TrimStartAndEnd(),Far-HalfWidth,T+543,HalfWidth,43,false,16);
 }else if(Delivered){
  const int FollowId=QS::Next(*this,Viewed);
  if(FollowId>=0)Btn(3100+FollowId,FString(TEXT("Next    /    "))+QS::Jobs[FollowId].Title,Inset,T+543,Width,43,false,17);
  else Label(TEXT("Quest complete"),(Inset+Far)*.5f,T+564,17,Leaf,1,true);
 }else if(AtGiver){
  Label(TEXT("Close journal    /    ")+KeyText(10)+TEXT(" to talk"),Inset,T+565,17,PhaseInk,0,true,Width-245);
  if(!IsPinned)Btn(3400+Viewed,Returning?TEXT("Track return"):TEXT("Track this offer"),Far-230,T+543,230,43,false,17);
 }else if(!Sealed){
  const bool Unpin=IsPinned&&!Trial;
  const TCHAR* Call=Trial?(Underway?TEXT("Travel to objective"):TEXT("Travel to giver")):
                        Unpin?TEXT("Untrack"):Underway?TEXT("Track objective"):TEXT("Track giver");
  const TCHAR* HintText=IsPinned?(QS::Tracker(*this)&&Video.Objectives?TEXT("Tracked"):TEXT("Tracked    /    HUD hidden")):
                        Underway?TEXT("Follow the current step"):TEXT("Find the quest giver");
  Label(HintText,Inset,T+565,16,IsPinned?CurrentInk:Dim,0,true,Width-245);
  Btn(Unpin?3500:3400+Viewed,Call,Far-230,T+543,230,43,!Unpin,17);
 }
 }
 Line(Left,T+615,RightEdge,T+615,Bronze);
 float FooterEdge=RightEdge-22;
 auto FooterBtn=[&](int Code,const TCHAR* Caption,float Span,bool Active=false){
  FooterEdge-=Span;
  Btn(Code,Caption,FooterEdge,T+624,Span,35,Active,15);
  FooterEdge-=9;
 };
 const bool ShowJump=Pinned>=0&&Pinned!=Viewed;
 if(!ReadHunt&&Pinned>=0&&(Trial||ShowJump||AtGiver||Choosing))FooterBtn(3500,TEXT("Untrack"),117);
 if(ShowJump&&!ReadHunt)FooterBtn(3100+Pinned,TEXT("View tracked"),142);
 if(FrostVisible())FooterBtn(9870,TEXT("Frostborn"),114,ReadFrost);
 if(HuntVisible(true))FooterBtn(9673,TEXT("Heart of Adamant"),161,JournalHunt==1);
 if(HuntVisible(false))FooterBtn(9672,TEXT("One Last Hunt"),148,JournalHunt==0);
 const float FooterWidth=FooterEdge-Left-32;
 int Freed=0;
 for(int Warden=0;Warden<7;++Warden)Freed+=int((Sheet.Marks&(4<<Warden))!=0);
 FString MainProgress=TEXT("Wardens    ")+N(Freed)+TEXT(" / 7    ·    ")+FString(Lords[District])+
   (Sheet.Marks&(4<<District)?TEXT(" defeated"):TEXT(" still collects"));
 if(Freed==7)MainProgress=TEXT("All seven Wardens defeated");
 const FString Footer=!JournalNote.IsEmpty()?JournalNote:Entry.Main?MainProgress:Pinned>=0?
   FString(TEXT("Tracking    /    "))+Regions[Pinned/10]+TEXT("    /    ")+QS::Jobs[Pinned].Title:
   FString(Regions[District])+TEXT("    /    ")+N(RegionFinished)+TEXT(" of 10 quests completed");
 if(FrostTracked()){
  Label(TEXT("THE LAST CASTING    /    TRACKED"),Left+18,T+629,14,Gold,0,true,FooterWidth);
  Label(FrostGoal(),Left+18,T+651,17,Ivory,0,true,FooterWidth);
 }else if(TrackReef()){
  Label(AshTracked()?TEXT("ADAMANT    /    TRACKED"):TEXT("ONE LAST HUNT    /    TRACKED"),Left+18,T+629,14,Gold,0,true,FooterWidth);
  Label(ReefGoal(),Left+18,T+651,17,Ivory,0,true,FooterWidth);
 }else Label(ReadHunt?FString(TEXT("Select a quest on the left to return.")):Footer,Left+18,T+641,16,JournalNote.IsEmpty()?Dim:Gold,0,true,FooterWidth);
}
