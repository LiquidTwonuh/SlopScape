// -RoadProof -QuestProof -StoryProof. Play through the dialogue and objective
// handlers in a trial. Travel and combat events are supplied by the fixture.
if(FParse::Param(FCommandLine::Get(),TEXT("StoryProof"))){
 namespace QS=Road::Story;
 using Kind=QS::Action;
 constexpr int Total=UE_ARRAY_COUNT(QS::Jobs);
 static_assert(Total==70);
 static int Failures=0,StepsTaken=0,Paid=0,WardensFought=0;
 auto Verify=[&](bool Valid,int Id,const TCHAR* What){
  if(!Valid){
   ++Failures;
   Check(false,*FString::Printf(TEXT("story %d / %s"),Id,What));
  }
  return Valid;
 };
 auto Arrive=[&](int Id){
  const V Place=QS::Destination(*this,Id);
  const FString DestinationName=QS::Location(*this,Id).TrimEnd();
  Verify(!Place.ContainsNaN()&&V::Dist2D(Place,V::ZeroVector)<370000&&
         !DestinationName.IsEmpty()&&!DestinationName.EndsWith(TEXT("/")),Id,TEXT("destination"));
  auto* Body=Units[0].Body;
  Body->GetCharacterMovement()->StopMovementImmediately();
  Body->SetActorLocation(Place+Up*(Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),false,nullptr,ETeleportType::TeleportPhysics);
  Snap=true;
 };
 auto OpenStory=[&](int Id){
  if(Menu!=Journal)SetPage(Journal);
  ShowContracts=false;Button(3000+Id/10);Button(3100+Id);
  Verify(QS::Selected(*this)==Id,Id,TEXT("journal selection"));
 };
 auto VisitGiver=[&](int Id){
  OpenStory(Id);
  Button(3400+Id);
  Verify(Menu==Play&&Region==Id/10&&QS::Pinned(*this)==Id&&QS::NearGiver(*this,Id),Id,TEXT("trial travel to giver"));
 };
 auto Tap=[&](const FKey& Key){
  Input(Key,IE_Pressed,1);Input(Key,IE_Released,0);
 };
 auto FaceMara=[&](){
  const int Who=Residents[ShareVoice];
  if(!Verify(Merchants.IsValidIndex(Who),0,TEXT("Mara spawned")))return;
  auto& PlayerUnit=Units[0];
  PlayerUnit.Body->GetCharacterMovement()->StopMovementImmediately();
  PlayerUnit.Body->SetActorLocation(Ground(Merchants[Who].Home-Front*265-Right*75)+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  PlayerUnit.Yaw=Yaw=0;Pitch=-9;SurveyIn=0;Snap=true;ToastTime=0;
 };
 auto SpeakToLead=[&](int Id){
  Hint.Reset();TalkHint();
  Verify(Hint.Contains(QS::GiverName(Id)),Id,TEXT("main giver prompt"));
  Tap(EKeys::E);
  Verify(Menu==Conversation&&Talk.Tier==Id/10&&Talk.Role==8&&Talk.Voice==ShareVoice+Id/10&&
         Talk.Name==QS::GiverName(Id)&&QS::Offer(*this,Talk.Tier,8)==Id,Id,TEXT("main giver dialogue"));
 };
 auto Review=[&](int Id){
  const int Stage=QS::State(*this,Id);
  Verify(!QS::Accept(*this,Id)&&!QS::TurnIn(*this,Id),Id,TEXT("greeting alone cannot start or pay"));
  Tap(QS::Jobs[Id].Main?EKeys::Enter:EKeys::Three);
  Verify(Menu==Conversation&&Talk.Topic==10+Id&&QS::State(*this,Id)==Stage&&!Talk.Line.IsEmpty(),Id,TEXT("review with giver"));
  if(!Stage)Verify(Talk.Line==QS::Jobs[Id].Request,Id,TEXT("quest request"));
  Button(9004);
 };
 auto TalkToGiver=[&](int Id){
  SetPage(Play);SurveyIn=0;
  if(QS::Jobs[Id].Main)SpeakToLead(Id);
  else Verify(TalkUse()&&Talk.Tier==Id/10&&Talk.Role==QS::Jobs[Id].Giver,Id,TEXT("talk to side giver"));
  Review(Id);
 };
 auto TryJournal=[&](int Id){
  const int Stage=QS::State(*this,Id),Silver=Sheet.Coins;
  OpenStory(Id);
  Button(3200+Id);Button(3300+Id);
  Verify(!QS::Accept(*this,Id)&&!QS::TurnIn(*this,Id)&&QS::State(*this,Id)==Stage&&
         Sheet.Coins==Silver,Id,TEXT("journal cannot start or pay beside giver"));
  OpenStory(Id);
 };
 auto RejectMasterClaim=[&](int Id){
  // Use the real Slayer travel button and try to claim a completed main
  // quest while standing at the master's counter in the same region.
  OpenStory(Id);Button(3504);Button(3010);
  Verify(NearbyMaster()==Id/10&&!QS::NearGiver(*this,Id),Id,TEXT("separate master and main giver"));
  const int Other=QS::Offer(*this,Id/10,5);
  Verify(Other<0||!QS::Jobs[Other].Main,Id,TEXT("master offers only side quests"));
  const int Silver=Sheet.Coins;
  Verify(TalkUse()&&Talk.Role==5&&!QS::TurnIn(*this,Id),Id,TEXT("wrong resident rejected"));
  OpenStory(Id);Button(3300+Id);
  Verify(QS::State(*this,Id)==4&&Sheet.Coins==Silver,Id,TEXT("no story claim at Slayer master"));
 };
 if(Frame==4){
  ROAD_LOG(Display,TEXT("ROAD story visiting first giver"));
  Failures=StepsTaken=Paid=WardensFought=0;
  TrialBuild(0,0);Sandbox.Freeze=Sandbox.Immortal=true;ToastTime=0;
  TSet<FString> StoryTitles,LeadNames;
  const TCHAR* Leads[]={TEXT("Mara"),TEXT("Tobin"),TEXT("Sura"),TEXT("Hal"),TEXT("Elspeth"),TEXT("Oren"),TEXT("Maud")};
  int MainTotal=0;
  for(int Zone=0;Zone<7;++Zone){
   int MainCount=0,FinalHunt=-1,LastMain=-1;
   TSet<int> Givers;
   LeadNames.Add(QS::GiverName(Zone*10));
   for(int I=0;I<10;++I){
    const int Id=Zone*10+I;
    const auto& Job=QS::Jobs[Id];
    MainCount+=int(Job.Main);Givers.Add(Job.Giver);
    Verify(Job.Prereq>=-1&&Job.Prereq<I,Id,TEXT("prerequisite order"));
    Verify(QS::Unlocked(*this,Id)==(Job.Prereq<0),Id,TEXT("initial lock"));
    if(Job.Main){
     Verify(Job.Giver==8&&QS::GiverName(Id)==Leads[Zone],Id,TEXT("dedicated main giver"));
     Verify(Job.Prereq==LastMain,Id,TEXT("continuous main chain"));
     LastMain=I;
     for(const auto& Step:Job.Steps)if(Step.Kind==Kind::Hunt&&Step.Target==4){
      Verify(FinalHunt<0&&Step.Region==Zone&&Step.Count==1,Id,TEXT("one local Warden"));
      FinalHunt=I;
     }
    }else Verify(Job.Giver>=0&&Job.Giver<(Zone?8:6)&&!QS::GiverName(Id).IsEmpty(),Id,TEXT("side giver"));
    Verify(*Job.Title&&*Job.Request&&*Job.Reply&&!StoryTitles.Contains(Job.Title),Id,TEXT("unique title and dialogue"));
    StoryTitles.Add(Job.Title);
    const FString Start=QS::GiverDirections(*this,Id,false);
    Verify(FCString::Strlen(QS::Summary(Id))>=30&&Start.Contains(QS::GiverName(Id))&&
           QS::GiverDirections(*this,Id,true).Contains(QS::GiverName(Id)),Id,TEXT("journal summary and named start"));
    Verify(QS::Count(Id)>0&&QS::Count(Id)<=3&&!QS::Reward(Id).IsEmpty(),Id,TEXT("steps and reward"));
   }
   Verify(MainCount>=3&&MainCount<=5&&Givers.Num()>1,Zone*10,TEXT("main and side mix"));
   Verify(FinalHunt==LastMain&&FinalHunt>=0,Zone*10,TEXT("Warden in regional finale"));
   MainTotal+=MainCount;
  }
  Verify(MainTotal==28&&LeadNames.Num()==7,0,TEXT("seven independent main chains"));
  // Adjacent six-bit entries must not corrupt one another or the Slayer order.
  for(int I=0;I<Total;++I)QS::SetState(*this,I,I%6);
  for(int I=0;I<Total;++I){
   Verify(QS::State(*this,I)==I%6,I,TEXT("packed progress"));
   QS::SetState(*this,I,0);
  }
  VisitGiver(0);
  TryJournal(0);Button(3500);
 }
 if(Frame==6){
  Verify(!Buttons.ContainsByPredicate([](const auto& B){return B.Code>=3200&&B.Code<3400;}),0,TEXT("no journal acceptance control"));
  Shot();
 }
 if(Frame==7){SetPage(Play);FaceMara();}
 if(Frame==10){
  SpeakToLead(0);
  if(Menu==Conversation)Tap(EKeys::SpaceBar);
 }
 if(Frame==18){
  Verify(Buttons.ContainsByPredicate([](const auto& B){return B.Code==9000;})&&
         !Buttons.ContainsByPredicate([](const auto& B){return B.Code==9005;}),0,TEXT("single main quest button"));
  Review(0);
  Tap(EKeys::BackSpace);
  Verify(Menu==Conversation&&QS::State(*this,0)==0,0,TEXT("decline keeps quest available"));
  Review(0);
 }
 if(Frame==8||Frame==16||Frame==24||Frame==28||Frame==30||Frame==40||Frame==48||Frame==56||Frame==62)Shot();
 if(Frame==26){
  Book[QOrder]=Book[QSignedTier]=1;Book[QRequired]=10;Book[QTrack]=36;
 }
 if(Frame==29){
  OpenStory(0);
  Button(3504);Verify(ShowContracts,0,TEXT("Slayer tab"));
  Button(3503);Verify(!ShowContracts,0,TEXT("quests tab"));
  Button(3505);Verify(!QS::Tracker(*this),0,TEXT("hide tracker"));
  Button(3505);Verify(QS::Tracker(*this),0,TEXT("show tracker"));
 }
 constexpr int FirstClaim=64;
 if(Frame==FirstClaim+1){
  Tap(EKeys::Enter);
  Verify(Menu==Conversation&&Talk.Topic==11&&QS::State(*this,1)==0,1,TEXT("next offer requires separate acceptance"));
 }
 if(Frame==26||(Frame>FirstClaim&&Frame<FirstClaim+Total)){
  const int Id=Frame==26?0:Frame-FirstClaim;
  if(Id>0){
   VisitGiver(Id);TryJournal(Id);Button(3500);TalkToGiver(Id);
  }
  Verify(QS::NearGiver(*this,Id)&&QS::Unlocked(*this,Id),Id,TEXT("giver in reach and unlocked"));
  Tap(EKeys::Enter);
  Verify(QS::State(*this,Id)==1&&Menu==Conversation&&Talk.Topic==10+Id&&
         !QS::Instruction(*this,Id).IsEmpty()&&ToastTime>0,Id,TEXT("accept in dialogue"));
  Verify(QS::Pinned(*this)==Id,Id,TEXT("auto-track"));
  Button(9004);
 }
 if(Frame==32){
  Verify(TaskId()==0&&Book[QTrack]!=36,0,TEXT("story takes tracker precedence"));
  Button(3500);
  Verify(QS::Pinned(*this)<0&&TaskId()==0&&QS::Tracker(*this),0,TEXT("restore Slayer tracker"));
  Book[QOrder]=Book[QSignedTier]=Book[QRequired]=Book[QTrack]=0;
  OpenStory(0);Button(3400);
  Verify(QS::Pinned(*this)==0&&Menu==Play&&QS::AtSite(*this,0),0,TEXT("travel and track"));
  // Frame Rook's available side quest with the tracked main story in view.
  auto& PlayerUnit=Units[0];
  PlayerUnit.Body->GetCharacterMovement()->StopMovementImmediately();
  PlayerUnit.Body->SetActorLocation(Ground(Hunts[0].Mentor-Front*430-Right*155)+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  PlayerUnit.Yaw=Yaw=0;Pitch=-9;SurveyIn=0;Snap=true;ToastTime=0;
 }
 if(Frame==42||(Frame>FirstClaim&&Frame<FirstClaim+Total)){
  const int Id=Frame==42?0:Frame-FirstClaim;
  const auto& Job=QS::Jobs[Id];
  for(int I=0;I<QS::Count(Id);++I){
   const auto& Step=Job.Steps[I];
   if(!Verify(QS::State(*this,Id)==I+1&&Step.Region>=0&&Step.Region<7&&
               !QS::Objective(*this,Id,I).IsEmpty(),Id,TEXT("objective")))break;
   SetPage(Play);Arrive(Id);
   switch(Step.Kind){
    case Kind::Talk:
     Verify(TalkUse()&&Talk.Topic==10+Id&&!Talk.Line.IsEmpty(),Id,TEXT("witness dialogue"));break;
    case Kind::Deliver:
     if(!Verify(Step.Target>=0&&Step.Target<int(UE_ARRAY_COUNT(Sheet.Cargo))&&Step.Count>0,Id,TEXT("cargo range")))break;
     Sheet.Cargo[Step.Target]=0;TalkUse();
     Verify(QS::State(*this,Id)==I+1,Id,TEXT("empty delivery rejected"));
     SetPage(Play);Sheet.Cargo[Step.Target]=Step.Count;TalkUse();
     Verify(!Sheet.Cargo[Step.Target],Id,TEXT("delivery consumed"));break;
    case Kind::KeepWatch:
     for(int N=0;N<20*Step.Count+3&&QS::State(*this,Id)==I+1;++N)QS::Tick(*this,.05f);
     break;
    case Kind::Hunt:{
     if(!Verify(Step.Target>=0&&Step.Target<5&&Step.Count>0&&Step.Count<=7,Id,TEXT("hunt range")))break;
     Unit Foe;
     Foe.Body=Units[0].Body;Foe.Type=FMath::Min(3,1+Step.Target);
     Foe.SiteId=Sites.IndexOfByPredicate([&](const Site& Spot){return Spot.Tier==Step.Region&&Spot.Kind==0;});
     Foe.Hunt=Step.Target<2?-1:Step.Region*3+Step.Target-2;
     const FString BeforeHunt=QS::Objective(*this,Id,I);
     Foe.Group=9000;QS::OnKill(*this,Foe);Foe.Group=0;
     Verify(QS::State(*this,Id)==I+1&&QS::Objective(*this,Id,I)==BeforeHunt,Id,TEXT("ignore practice kills"));
     if(Step.Target==4){
      Foe.Hunt=((Step.Region+1)%7)*3+2;
      QS::OnKill(*this,Foe);
      Verify(QS::State(*this,Id)==I+1&&QS::Objective(*this,Id,I)==BeforeHunt,Id,TEXT("wrong Warden rejected"));
      Foe.Hunt=Step.Region*3+2;
     }
     for(int N=0;N<Step.Count;++N)QS::OnKill(*this,Foe);
     break;
    }
    case Kind::Choose:{
     FString AnswerA,AnswerB;
     Verify(FString(Step.Text).Split(TEXT("|"),&AnswerA,&AnswerB)&&!AnswerA.IsEmpty()&&!AnswerB.IsEmpty(),Id,TEXT("choice labels"));
     Verify(QS::Use(*this)&&Menu==Journal&&QS::Selected(*this)==Id,Id,TEXT("choice interaction"));
     Button(3501+Id%2);
     Verify(QS::Objective(*this,Id,I)==(Id%2?AnswerB:AnswerA),Id,TEXT("record choice"));break;
    }
    default:Verify(QS::Use(*this),Id,TEXT("interact"));break;
   }
   if(!Verify(QS::State(*this,Id)==(I+1==QS::Count(Id)?4:I+2),Id,TEXT("advance exactly one step")))break;
   if(Job.Main&&Step.Kind==Kind::Hunt&&Step.Target==4)WardensFought|=1<<Step.Region;
   ++StepsTaken;
  }
  if(Job.Main)RejectMasterClaim(Id);
  VisitGiver(Id);TryJournal(Id);
  Verify(QS::State(*this,Id)==4&&QS::NearGiver(*this,Id),Id,TEXT("ready at giver"));
  if(Id>0)TalkToGiver(Id);
 }
 if(Frame==50){
  SetPage(Play);FaceMara();
 }
 if(Frame==58){
  SpeakToLead(0);Review(0);
 }
 if(Frame>=FirstClaim&&Frame<FirstClaim+Total){
  const int Id=Frame-FirstClaim;
  const int BeforeCoins=Sheet.Coins;
  Tap(EKeys::Enter);
  if(Verify(QS::State(*this,Id)==5&&Sheet.Coins>BeforeCoins&&Menu==Conversation&&Talk.Line==QS::Jobs[Id].Reply,
            Id,TEXT("reward and reply")))++Paid;
  const int AfterCoins=Sheet.Coins;
  Button(9006);
  Verify(Sheet.Coins==AfterCoins,Id,TEXT("duplicate claim"));
  if(Id==0){
   Verify(QS::Pinned(*this)==1&&QS::State(*this,1)==0,Id,TEXT("next chapter highlighted, still unaccepted"));
   Button(9004);Shot();
  }
 }
 if(Frame==FirstClaim+Total){
  for(int I=0;I<Total;++I)Verify(QS::State(*this,I)==5,I,TEXT("retained completion"));
  Verify(WardensFought==127&&StepsTaken==184,0,TEXT("all seven Warden fights and every step"));
  for(int Zone=0;Zone<7;++Zone)Verify(QS::Offer(*this,Zone,8)<0,Zone*10,TEXT("closed regional chain"));
  Verify(Trial&&Book[QOrder]==0&&!Book[QProgress],0,TEXT("isolated trial and untouched Slayer counter"));
  ROAD_LOG(Display,TEXT("ROAD story complete quests=%d steps=%d failures=%d"),Paid,StepsTaken,Failures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
