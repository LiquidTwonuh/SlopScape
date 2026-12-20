// Resolve marks against the actual residents, including port merchants.
// A resident gets one marker even when they also run the Slayer ledger.
{
 namespace Tales=Road::Story;
 const int StoryId=Tales::Pinned(*this);
 const bool ShowJournal=Video.Objectives&&Tales::Tracker(*this);
 const bool ShowStory=ShowJournal&&StoryId>=0&&Tales::State(*this,StoryId)<5;
 const float TrackerTop=Video.Objectives==2||Destination>=0?98.f:63.f;
 if(Video.ExploreHints&&!AtSea){
  struct FQuestMark {
   FVector2D At;
   int Tier,Role,Priority;
   double Distance;
   bool Return,Speak,Offer;
  };
  TArray<FQuestMark,TInlineAllocator<8>> Marks;
  const auto Eye=Host->Eye->GetActorLocation();
  for(int VoiceId=0;VoiceId<SpeakerCount;++VoiceId){
   const int ResidentId=Residents[VoiceId];
   if(!Merchants.IsValidIndex(ResidentId))continue;
   const auto& Seller=Merchants[ResidentId];
   const double D2=V::DistSquared(P.Feet(),Seller.Home);
   if(D2>2350.*2350.||!Seller.Body||Seller.Body->IsHidden())continue;
   const int Tier=VoiceId>=ShareVoice?VoiceId-ShareVoice:VoiceId<6?0:1+(VoiceId-6)/8;
   const int Role=VoiceId>=ShareVoice?8:VoiceId<6?VoiceId:(VoiceId-6)%8;
   const int OfferId=Tales::Offer(*this,Tier,Role);
   const bool Returning=OfferId>=0&&Tales::State(*this,OfferId)==4;
   const bool Available=OfferId>=0&&Tales::State(*this,OfferId)==0;
   const bool Speaking=Tales::WantsSpeaker(*this,Tier,Role);
   if(!Returning&&!Available&&!Speaking&&Role!=5)continue;
   FVector2D Pin;
   if(!Project(Seller.Home+Up*222,Pin)||Pin.X<24||Pin.X>SX-24||Pin.Y<96||Pin.Y>SY-195)continue;
   if((Pin.X>SX-365&&Pin.Y<TrackerTop+130)||(Pin.X<300&&Pin.Y<216))continue;
   if(ToastTime>0&&FMath::Abs(Pin.X-M)<294&&Pin.Y<210)continue;
   if(PileExclusion.bIsValid&&PileExclusion.IsInside(Pin))continue;
   if(!Visible(Eye,Seller.Home+Up*157))continue;
   const int Priority=Returning?4:Speaking?3:Available&&OfferId==StoryId?2:Available?1:0;
   Marks.Add(FQuestMark{Pin,Tier,Role,Priority,D2,Returning,Speaking,Available});
  }
  if(Bellfounder.Body&&Sheet.FrostJob<FrostDone){
   const auto& Smith=Bellfounder;FVector2D Pin;
   const double Gap=V::DistSquared(P.Feet(),Smith.Home);
   if(Gap<1750.*1750.&&!Smith.Body->IsHidden()&&Visible(Eye,Smith.Home+Up*157)&&
      Project(Smith.Home+Up*222,Pin)&&Pin.X>=24&&Pin.X<SX-24&&Pin.Y>=96&&Pin.Y<SY-195){
    const bool Open=Sheet.FrostJob<=FrostLead,Ready=Sheet.FrostJob==FrostReturn;
    Marks.Add(FQuestMark{Pin,3,9,Ready?4:1,Gap,Ready,!Open&&!Ready,Open});
   }
  }
  if(Sheet.FrostJob==FrostBells&&V::DistSquared(P.Feet(),FrostRack)<1500.*1500.){
   FVector2D At;
   if(Project(FrostRack+Up*222,At)&&Visible(Eye,FrostRack+Up*176)){
    Gem(At.X,At.Y,10,Deep,5);Gem(At.X,At.Y,10,Ink("8bdcda"),2);
   }
  }
  // On a crowded street reserve the nearest return or conversation first.
  Marks.Sort([](const FQuestMark& A,const FQuestMark& B){
   return A.Priority==B.Priority?A.Distance<B.Distance:A.Priority>B.Priority;
  });
  TArray<FVector2D,TInlineAllocator<8>> Placed;
  for(const auto& Mark:Marks){
   const float A=Mark.At.X,B=Mark.At.Y;
   if(Placed.ContainsByPredicate([&](FVector2D Other){
    return FMath::Abs(Other.X-A)<35&&FMath::Abs(Other.Y-B)<46;
   }))continue;
   Placed.Add(Mark.At);
   const Col Hue=Mark.Return?Leaf:Mark.Speak?Ink("8bdcda"):Gold;
   if(Mark.Return||Mark.Speak||Mark.Offer){
    // A notched brass seal hangs from the name, with a point towards the speaker.
    Box(A-14,B-17,28,33,Fade(Deep,.94f));
    Line(A-14,B-16,A+14,B-16,Hue,1.6f);
    for(const float Sign:{-1.f,1.f}){
     Line(A+Sign*13,B-16,A+Sign*13,B+11,Bronze,2.f);
     Line(A+Sign*13,B+11,A,B+19,Deep,4.f);
     Line(A+Sign*13,B+11,A,B+19,Hue,1.6f);
    }
    Gem(A,B-16,3,Hue,2.f);
    if(Mark.Speak&&!Mark.Return){
     for(int I=-1;I<=1;++I)Gem(A+I*6,B,1.5f,Hue,2.3f);
    }else Label(Mark.Return?TEXT("?"):TEXT("!"),A,B-1,26,Hue,1,true);
   }else{
    Gem(A,B,8,Deep,5);
    Gem(A,B,8,Gold,2);
   }
   if((Mark.Role==5||Mark.Role==8||Mark.Role==9)&&B>188&&A>90&&A<SX-90&&(A<SX-432||B>TrackerTop+161)&&
      (Video.ExploreHints==2||Mark.Distance<850.*850.)){
    Box(A-79,B-66,158,45,Fade(Deep,.85f));
    Label(Mark.Role==9?FString(TEXT("Edda")):Tales::Resident(Mark.Tier,Mark.Role),A,B-53,16,Ivory,1,true);
    Label(Mark.Role==9?TEXT("BELLFOUNDER"):Mark.Role==8?TEXT("THE KING'S SHARE"):TEXT("S L A Y E R    M A S T E R"),A,B-33,11,Gold,1,true);
   }
  }
 }
 if(ShowJournal&&TrackReef()){
#include "SecretTracker.inl"
 }else if(ShowStory||(ShowJournal&&FrostTracked())){
  const bool Frost=FrostTracked();
  const int Stage=Frost?Sheet.FrostJob-1:Tales::State(*this,StoryId);
  const bool Ready=Frost?Sheet.FrostJob==FrostReturn:Stage==4;
  const Col Hue=Ready?Leaf:Stage?Ink("8bdcda"):Gold;
  const V Delta=(Frost?FrostTarget():Tales::Destination(*this,StoryId))-P.Feet();
  const FString Goal=Frost?FrostGoal():Tales::Instruction(*this,StoryId);
  const FString Phase=Stage==0?FString(TEXT("NOT STARTED")):Ready?FString(TEXT("READY TO TURN IN")):
    TEXT("ACTIVE    /    STEP ")+N(Stage)+TEXT(" OF ")+N(Frost?2:Tales::Count(StoryId));
  const float A=SX-344,B=TrackerTop;
  // One current objective, split between words on narrower displays.
  const auto Face=Typeface(15,false);
  int BreakAt=0;
  if(TextMetrics->Measure(Goal,Face).X>286*K)
   for(int I=1;I<Goal.Len();++I)if(Goal[I]==' '&&
     (!BreakAt||FMath::Abs(2*I-Goal.Len())<FMath::Abs(2*BreakAt-Goal.Len())))BreakAt=I;
  const float Height=BreakAt?104:85;
  Box(A,B,317,Height,Fade(Deep,.86f));
  Line(A+1,B,A+1,B+Height,Hue,2.5f);
  Label(Phase,A+14,B+17,14,Hue,0,true,205);
  Label(Frost?TEXT("The Last Casting"):Tales::Jobs[StoryId].Title,A+14,B+40,18,Ivory,0,true,286);
  Label(N(FMath::RoundToInt(Delta.Size()*.01))+TEXT(" m"),A+276,B+17,14,Ivory,2,true,52);
  const V Bearing=Dir(Delta.Rotation().Yaw-Yaw);
  for(float Sign:{-1.f,1.f}){
   const V Wing=Dir(Bearing.Rotation().Yaw+Sign*140);
   Line(A+296+Bearing.Y*10,B+17-Bearing.X*10,A+296+Wing.Y*8,B+17-Wing.X*8,Hue,2.4f);
  }
  Label(BreakAt?Goal.Left(BreakAt):Goal,A+14,B+65,15,Ivory,0,false,286);
  if(BreakAt)Label(Goal.Mid(BreakAt+1),A+14,B+84,15,Ivory,0,false,286);
 }else if(ShowJournal){
  V Point;
  FString Name;
  int Order=TaskId();
  bool Tracking=QuestPin(Point,Name);
  if(Tracking||Order>=0){
   const float A=SX-344,B=TrackerTop;
   Box(A,B,317,Tracking?68:34,Fade(Deep,.80));
   Box(A,B,3,Tracking?68:34,Gold);
   if(Order>=0){
    const bool Ready=Sheet.Ledger[QProgress]>=TaskGoal(Order);
    Label(KeyText(38)+TEXT("    /    ")+TaskName(Order),A+13,B+17,14,Ready?Leaf:Ivory,0,true);
    Label(Ready?FString(TEXT("Return")):N(Sheet.Ledger[QProgress])+TEXT(" / ")+N(TaskGoal(Order)),A+304,B+17,14,Ready?Leaf:Gold,2,true);
   }else Label(KeyText(38)+TEXT("    /    TRACKED"),A+13,B+17,13,Gold,0,true);
   if(Tracking){
    V Bearing=Dir((Point-P.Feet()).Rotation().Yaw-Yaw);
    float ArrowX=A+296,ArrowY=B+48;
    for(float Sign:{-1.f,1.f}){
     V Wing=Dir(Bearing.Rotation().Yaw+Sign*142);
     Line(ArrowX+Bearing.Y*10,ArrowY-Bearing.X*10,ArrowX+Wing.Y*9,ArrowY-Wing.X*9,Gold,2.3);
    }
    Label(Name,A+13,B+47,15,Gold,0,true);
    Label(N(FMath::RoundToInt(V::Dist(P.Feet(),Point)*.01))+TEXT(" m"),A+277,B+47,14,Ivory,2);
   }
  }else if(Video.ExploreHints&&!Tales::State(*this,0)&&Region==0&&!AtSea&&Destination<0){
   const float AtY=Video.Objectives==2?99.f:63.f;
   Box(SX-344,AtY,317,34,Fade(Deep,.79));
   Label(KeyText(38)+TEXT("    The King's Share    /    Meet Mara"),SX-44,AtY+17,15,Gold,2,true);
  }
 }
}
