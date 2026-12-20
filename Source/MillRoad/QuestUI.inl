{
 const int District=JournalIndex(),Bit=1<<District;
 const auto& AreaBook=Hunts[District];
 const int* Book=Sheet.Ledger;
 const int Order=TaskId(),Rank=TradeLevel(Sheet.Trades[15]);
 const bool Present=NearbyMaster()==District;
 const bool Open=(Book[QAccepted]&Bit)!=0,DoneStory=(Book[QFinished]&Bit)!=0;
 const bool Completed=Order>=0&&Book[QProgress]>=TaskGoal(Order);
 const bool Permitted=(Book[QUnlocked]&Bit)&&Slayer::BossOpen(Book);
 const int TierShown=Slayer::TierOf(*this),Highest=Slayer::Highest(Book);
 const float Left=L+46,RightPane=L+518;
 for(int I=0;I<7;++I){
  float A=Left+151*I;
  Btn(3000+I,Regions[I],A,T+135,145,35,District==I,14);
  for(int J=0;J<3;J++)Box(A+48*J,T+170,47,2,
    (Book[QSlain]&(1<<(I*3+J)))?Leaf:Bronze);
 }
 // Left leaf, one local quest and its keeper. The map is a live crop
 // of the same atlas used for travel, centred precisely on the master.
 Box(Left,T+190,450,404,Fade(Deep,.84));
 if(Host->WorldMap){
  float U=.5+AreaBook.Mentor.Y/520000.,V0=.5-AreaBook.Mentor.X/520000.;
  H->DrawTexture(Host->WorldMap,(Left+1)*K,(T+191)*K,448*K,84*K,U-.085,V0-.016,.17,.032,FLinearColor::White,BLEND_Opaque);
  Box(Left+1,T+191,448,84,Fade(Deep,.65));
  Gem(Left+225,T+233,13,Deep,5);Gem(Left+225,T+233,13,Gold,2);Gem(Left+225,T+233,5,Leaf,2);
 }
 Label(TEXT("S L A Y E R   M A S T E R"),Left+17,T+213,12,Gold,0,true);
 Label(AreaBook.Master,Left+17,T+246,26,Ivory,0,true);
 if(Present&&MasterDesk==District)Label(TEXT("In conversation"),Left+426,T+235,17,Leaf,2,true);
 else Btn(3010,Trial?TEXT("Travel to master"):TEXT("Find master"),Left+275,T+212,157,41,false,15);
 Box(Left,T+275,450,2,Bronze);
 Label(DoneStory?TEXT("QUEST COMPLETE"):Open?TEXT("REGIONAL QUEST   /   ACTIVE"):TEXT("REGIONAL QUEST"),Left+17,T+300,13,DoneStory?Leaf:Gold,0,true);
 Label(AreaBook.Title,Left+17,T+332,24,Ivory);
 const FString HomeBase=Story::WaystoneName(*this,District);
 Label(AreaBook.Master+TEXT("    /    ")+HomeBase,Left+17,T+359,15,Gold,0,true,418);
 int Count=Sheet.Cargo[AreaBook.Supplies];
 bool Surveyed=Book[QSearched]&Bit;
 bool Victorious=Book[QSlain]&(1<<(District*3+AreaBook.Target));
 bool Ready=Surveyed&&Victorious&&Count>=AreaBook.Amount;
 auto Entry=[&](float Y0,FString Caption,bool Achieved){
  Col Shade=Achieved||DoneStory?Leaf:Dim;
  Gem(Left+25,T+Y0,7,Shade,1.5f);
  if(Achieved||DoneStory)Gem(Left+25,T+Y0,3,Leaf,2.f);
  Label(Caption,Left+46,T+Y0,16,Shade);
 };
 Entry(399,TEXT("Scout ")+AreaBook.Landmark,Surveyed);
 Entry(431,TEXT("Defeat ")+AreaBook.Chiefs[AreaBook.Target],Victorious);
 Entry(463,FString::Printf(TEXT("Deliver %d %s"),AreaBook.Amount,Goods[AreaBook.Supplies]),Count>=AreaBook.Amount);
 if(!DoneStory)Label(N(Count)+TEXT(" held"),Left+429,T+463,14,Dim,2);
 Line(Left+16,T+486,Left+434,T+486,Bronze);
 Label(FString::Printf(TEXT("+1 talent     /     %d silver     /     %d XP"),60*(District+1),360*(District+1)),Left+17,T+510,16,Gold,0,true);
 if(DoneStory)Label(TEXT("Reward collected"),Left+225,T+555,17,Leaf,1,true);
 else{
  if(Present&&MasterDesk==District)Btn(3011,Open?TEXT("Turn in"):TEXT("Accept quest"),Left+16,T+538,194,39,!Open||Ready);
  else if(Open)Label(TEXT("Return to ")+AreaBook.Master,Left+17,T+558,16,Ready?Leaf:Dim);
  else Label(TEXT("Speak to ")+AreaBook.Master+TEXT(" and choose View contracts."),Left+17,T+558,15,Dim,0,false,412);
  if(Open)Btn(3012,Trial?TEXT("Travel to objective"):TEXT("Track quest"),Left+220,T+538,213,39,Book[QTrack]==8+District,15);
  else if(Present&&MasterDesk==District)Label(TEXT("Regional bounty"),Left+425,T+558,15,Dim,2);
 }
 Box(RightPane,T+190,578,404,Fade(Deep,.84));
 Label(TEXT("Slayer ")+N(Rank),RightPane+17,T+217,20,Ivory);
 for(int I=1;I<=Slayer::Last;I++){
  const float TabX=RightPane+154+I*69;
  if(I<=Highest&&Order<0)Btn(3039+I,TEXT("T")+N(I),TabX,T+201,60,30,TierShown==I,14);
  else Label(TEXT("T")+N(I),TabX+30,T+216,15,TierShown==I?Gold:Dim,1,true);
 }
 if(Order>=0){
  const FString Contract=(Order%5<2?TEXT("Tier ")+N(TierShown):FString(TEXT("Boss")))+TEXT("    /    ")+TaskName(Order);
  Label(Contract+(Completed?TEXT("    ·    Ready to claim"):TEXT("    ·    ")+N(Book[QProgress])+TEXT(" / ")+N(TaskGoal(Order))),RightPane+17,T+249,15,Leaf,0,true);
 }else{
  const int Paid=Book[QPaidByTier+Highest-1];
  FString Progress=FString::Printf(TEXT("Tier %d    ·    %d / %d paid to unlock %s"),Highest,Paid,Slayer::PerTier,
       Highest<Slayer::Last?*FString::Printf(TEXT("tier %d"),Highest+1):TEXT("bosses"));
  if(Slayer::BossOpen(Book))Progress=Permitted?TEXT("Boss seals    ·    20% chance    ·    +20% silver on future bounties"):TEXT("Collect one local patrol bounty for boss hunts here.");
  Label(Progress,RightPane+17,T+249,15,Gold,0,true);
 }
 for(int J=0;J<5;J++){
  int JobId=District*5+J;
  int Sigil=1+(District*3+J-2)%6;
  bool BossJob=J>=2;
  bool Eligible=(!BossJob||Permitted)&&Rank>=TaskLevel(JobId);
  const auto Terms=Slayer::Terms(*this,JobId);
  bool Active=Order==JobId;
  bool Slain=BossJob&&(Book[QSlain]&(1<<(District*3+J-2)));
  float B=T+270+J*53;
  Box(RightPane+12,B,554,49,Active?Ink("244335"):Ink("242322"));
  Box(RightPane+12,B,3,49,Active?Leaf:BossJob?Ink(RuneColors[Sigil]):Bronze);
  Label(TaskName(JobId),RightPane+27,B+15,16,Slain?Gold:Ivory,0,true);
  const FString Quantity=Active?N(TaskGoal(Order)):Terms.Min==Terms.Max||Slayer::FirstHunt(*this,JobId)?N(Terms.Min):N(Terms.Min)+TEXT("–")+N(Terms.Max);
  FString Desc=Quantity+(Quantity==TEXT("1")?TEXT(" kill    ·    "):TEXT(" kills    ·    "))+N(Terms.XP)+TEXT(" XP each");
  if(BossJob&&(Book[QTrophies]&Slayer::Seal(JobId)))Desc+=TEXT("    ·    Seal");
  Label(Desc,RightPane+27,B+35,13,BossJob?Ink(RuneColors[Sigil]):Dim);
  if(BossJob)Btn(3030+J-2,Trial?TEXT("Travel"):TEXT("Locate"),RightPane+288,B+9,99,31,Book[QTrack]==15+District*3+J-2,14);
  if(Active)Label(Completed?TEXT("Complete"):N(Book[QProgress])+TEXT(" / ")+N(TaskGoal(Order)),RightPane+547,B+25,16,Leaf,2,true);
  else if(!Eligible){
   const FString Gate=!BossJob||Permitted?TEXT("Slayer ")+N(TaskLevel(JobId)):
      Slayer::BossOpen(Book)?FString(TEXT("Local patrol")):TEXT("Lv ")+N(Slayer::BossLevel)+TEXT("  ·  3 × T5");
   Label(Gate,RightPane+547,B+25,14,Dim,2);
  }
  else if(Order<0&&Present)Btn(3020+J,TEXT("Take    /    ")+N(Terms.Silver)+TEXT(" silver"),RightPane+401,B+8,153,33,false,14);
  else Label(N(Terms.Silver)+TEXT(" silver"),RightPane+547,B+25,15,Gold,2);
 }
 if(Order<0){
  Label(Present?TEXT("One contract at a time. Return here for payment."):TEXT("Meet the local master to sign a contract."),RightPane+17,T+562,15,Dim);
 }else{
  if(Order/5!=District)Btn(3016,Regions[Order/5],RightPane+12,T+544,202,37,false,15);
  else if(!Completed)Btn(3014,TEXT("Release contract"),RightPane+12,T+544,202,37,false,15);
  else if(Present)Btn(3015,TEXT("Claim reward"),RightPane+12,T+544,202,37,true,16);
  else Label(TEXT("Return to ")+AreaBook.Master,RightPane+18,T+562,15,Leaf,0,true);
  Btn(3013,Trial?TEXT("Travel to contract"):TEXT("Track contract"),RightPane+225,T+544,328,37,Book[QTrack]==36,16);
 }
 Line(Left,T+611,L+1096,T+611,Bronze);
 if(!JournalNote.IsEmpty())Label(JournalNote,Left+38,T+644,16,Gold);
 else{
  V Pin;FString Caption;
  Label(QuestPin(Pin,Caption)?TEXT("Tracking    /    ")+Caption:AreaBook.Story,Left+38,T+644,17,Gold,0,false,765);
 }
 if(Book[QTrack])Btn(3017,TEXT("Stop tracking"),L+871,T+625,195,38,false,15);
}
