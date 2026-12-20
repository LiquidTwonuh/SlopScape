#include "Story.h"
#include "Trades.h"

namespace Road::Story {
#include "RegionQuests.inl"
#include "QuestSummaries.inl"

// A save already has 32 ledger words. Five journeys fit in each of the
// fourteen spare words. Low three bits are the stage, high three are the
// current kill count. Neither old contracts nor the archive size change.
constexpr int Total=UE_ARRAY_COUNT(Jobs),Ready=4,Paid=5;
constexpr int PinMask=127,Hidden=128;
static int Read(const FRoadGame& G,int Id){
 return (G.Sheet.Ledger[FRoadGame::QStories+Id/5]>>(Id%5*6))&63;
}
static void Write(FRoadGame& G,int Id,int Value){
 const int Shift=Id%5*6;
 int& Word=G.Sheet.Ledger[FRoadGame::QStories+Id/5];
 Word=(Word&~(63<<Shift))|((Value&63)<<Shift);
}
int State(const FRoadGame& G,int Id){return Id>=0&&Id<Total?Read(G,Id)&7:0;}
void SetState(FRoadGame& G,int Id,int Stage){Write(G,Id,Stage);}
int Count(int Id){return Jobs[Id].Steps[2].Kind==Action::None?2:3;}
static const FStep* Current(const FRoadGame& G,int Id){
 const int Stage=State(G,Id);
 return Stage>=1&&Stage<=3&&Stage<=Count(Id)?&Jobs[Id].Steps[Stage-1]:nullptr;
}
bool Unlocked(const FRoadGame& G,int Id){
 const int Prior=Jobs[Id].Prereq;
 // A saved acceptance stays valid if its chain is revised.
 return State(G,Id)>0||Prior<0||State(G,Id/10*10+Prior)==Paid;
}
int Pinned(const FRoadGame& G){
 const int Id=(G.Sheet.Ledger[FRoadGame::QStoryPin]&PinMask)-1;
 return Id>=0&&Id<Total&&State(G,Id)!=Paid?Id:-1;
}
bool Tracker(const FRoadGame& G){return !(G.Sheet.Ledger[FRoadGame::QStoryPin]&Hidden);}
void Unpin(FRoadGame& G){G.Sheet.Ledger[FRoadGame::QStoryPin]&=~PinMask;}
static void Pin(FRoadGame& G,int Id){
 Unpin(G);
 G.Sheet.Marks&=~Hero::ReefPinned;
 G.Sheet.Ledger[FRoadGame::QStoryPin]|=Id+1;
 G.Sheet.Ledger[FRoadGame::QTrack]=0;
}
int Selected(const FRoadGame& G){
 const int First=G.JournalIndex()*10;
 for(int Id:{G.SelectedStory,Pinned(G)})if(Id>=First&&Id<First+10)return Id;
 int Best=First,Priority=0;
 for(int Id=First;Id<First+10;++Id){
  const int Stage=State(G,Id);
  const int Rank=Stage==Paid?0:Stage==Ready?3:Stage>0?2:Unlocked(G,Id)?1:0;
  if(Rank>Priority){Best=Id;Priority=Rank;}
 }
 return Best;
}
int Next(const FRoadGame& G,int Id){
 if(Id<0||Id>=Total)return -1;
 // Prefer a direct continuation. When the local chain ends, the first
 // open chapter in the next unfinished region is a lead, never an acceptance.
 const int First=Id/10*10;
 for(int I=First;I<First+10;++I)
  if(Jobs[I].Prereq==Id%10&&State(G,I)!=Paid)return I;
 if(Jobs[Id].Main)for(int Offset=1;Offset<Total;++Offset){
  const int I=(Id+Offset)%Total;
  if(Jobs[I].Main&&State(G,I)!=Paid&&Unlocked(G,I))return I;
 }
 return -1;
}
static int Pay(int Id){return (Id/10+1)*(Jobs[Id].Main?65:35);}
static int Experience(int Id){return (Id/10+1)*(Jobs[Id].Main?400:205);}
FString Reward(int Id){return FString::Printf(TEXT("%d XP    ·    %d silver"),Experience(Id),Pay(Id));}
FString GiverName(int Id){return Resident(Id/10,Jobs[Id].Giver);}
const TCHAR* Summary(int Id){return Id>=0&&Id<Total?Summaries[Id]:TEXT("");}

FString WaystoneName(const FRoadGame& G,int Area){
 if(Area<0||Area>=int(UE_ARRAY_COUNT(Regions)))return {};
 FString Name=G.Hunts[Area].Name;
 if(Name.IsEmpty())Name=Regions[Area];
 Name.RemoveFromStart(TEXT("The "));
 return Name+TEXT(" waystone");
}

// Masters and witnesses stand by the waystone. Each inland town and port
// has its own exchange. Use the same sites as ReadWorld and ReadRooms.
static const FRoadGame::Site* SpeakerSite(const FRoadGame& G,int Area,int Role){
 const int Kind=Role==5||Role==8?0:Role==6||Role==7?6:1;
 return G.Sites.FindByPredicate([&](const FRoadGame::Site& Place){return Place.Tier==Area&&Place.Kind==Kind;});
}
static FString SpeakerLocation(const FRoadGame& G,int Area,int Role){
 const auto* Site=SpeakerSite(G,Area,Role);
 if(!Site)return Regions[Area];
 if(!Site->Kind)return WaystoneName(G,Area);
 return FString(Regions[Area])+TEXT(" / ")+Site->Name;
}

static const TCHAR* Bearing(V Delta){
 // The atlas plots +X north and +Y east.
 static constexpr const TCHAR* Points[]={TEXT("north"),TEXT("northeast"),TEXT("east"),TEXT("southeast"),
  TEXT("south"),TEXT("southwest"),TEXT("west"),TEXT("northwest")};
 return Points[FMath::RoundToInt(Delta.Rotation().Yaw/45.)&7];
}
FString GiverDirections(const FRoadGame& G,int Id,bool Returning){
 if(Id<0||Id>=Total)return {};
 const int Area=Id/10,Role=Jobs[Id].Giver;
 const FString Start=FString(Returning?TEXT("Return to "):TEXT("Find "))+GiverName(Id);
 const auto* Site=SpeakerSite(G,Area,Role);
 if(!Site)return Start+TEXT(" in ")+Regions[Area]+TEXT(".");
 if(Role==8){
  // The cart changes its load after Flintjaw falls. Other landmarks in
  // ShareProps keep their silhouettes when the road reopens.
  static constexpr const TCHAR* Props[]={TEXT("flour wagon"),TEXT("cider barrels"),TEXT("well"),
   TEXT("rescue sled"),TEXT("three headstones"),TEXT("three lanterns"),TEXT("pay desk")};
  static_assert(UE_ARRAY_COUNT(Props)==UE_ARRAY_COUNT(Regions));
  const TCHAR* Prop=Area==0&&(G.Sheet.Marks&4)?TEXT("bread cart"):Props[Area];
  return Start+TEXT(" by the ")+Prop+TEXT(" near the ")+WaystoneName(G,Area)+TEXT(".");
 }
 if(Role==5)return Start+TEXT(" just ")+Bearing(G.Hunts[Area].Mentor-Site->At)+TEXT(" of the ")+WaystoneName(G,Area)+TEXT(".");
 const FString Exchange=Site->Name+TEXT(" exchange");
 if(Role==0||Role==6){
  const auto* Stone=SpeakerSite(G,Area,5);
  if(!Stone)return Start+TEXT(" at the ")+Exchange+TEXT(".");
  return Start+TEXT(" at the ")+Exchange+TEXT(", ")+Bearing(Site->At-Stone->At)+TEXT(" of the ")+WaystoneName(G,Area)+TEXT(".");
 }
 const TCHAR* Shop=Role==1?TEXT("forge"):Role==2?TEXT("general store"):Role==3?TEXT("inn"):
                   Role==4?TEXT("apothecary"):TEXT("shipyard");
 // Measure from the outdoor trader to the shopkeeper, using the same
 // resident slots as Talk. This also covers the port's shipwright.
 const int First=Area?6+(Area-1)*8:0;
 const int Seller=G.Residents[First+(Role==7?6:0)],Clerk=G.Residents[First+Role];
 const FString Inside=Start+TEXT(" inside the ")+Shop;
 if(!G.Merchants.IsValidIndex(Clerk)||!G.Merchants.IsValidIndex(Seller))return Inside+TEXT(" at ")+Site->Name+TEXT(".");
 return Inside+TEXT(" ")+Bearing(G.Merchants[Clerk].Home-G.Merchants[Seller].Home)+TEXT(" of the ")+Exchange+TEXT(".");
}

static V Door(const FRoadGame& G,int Area,int Role){
 if(Role==8){
  const int Who=G.Residents[FRoadGame::ShareVoice+Area];
  if(G.Merchants.IsValidIndex(Who))return G.Ground(G.Merchants[Who].Home-Front*228);
 }
 if(Role==5)return G.Hunts[Area].Mentor-Front*180;
 if(Role==0||Role==6){
  for(const auto& Site:G.Sites)if(Site.Tier==Area&&Site.Kind==(Role?6:1))return Site.At;
 }else{
  for(const auto& Room:G.Rooms)if(Room.Role==(Role==7?5:Role)&&G.Sites[Room.SiteIndex].Tier==Area)return Room.Floor;
 }
 return G.Hunts[Area].Mentor;
}
static bool Present(const FRoadGame& G,int Area,int Role){
 if(G.Units.IsEmpty()||G.Flying||G.AtSea||G.Units[0].Dead()||G.CampActive())return false;
 if(Role==5)return G.NearbyMaster()==Area;
 if(Role==0||Role==6||Role==8){
  const int Voice=Role==8?FRoadGame::ShareVoice+Area:Area?6+8*(Area-1)+Role:Role;
  const int Who=G.Residents[Voice];
  if(!G.Merchants.IsValidIndex(Who))return false;
  const V Where=G.Merchants[Who].Home,Feet=G.Units[0].Feet();
  return V::DistSquared(Feet,Where)<370.*370.&&G.Visible(Feet+Up*135,Where+Up*135);
 }
 const int Shop=G.NearbyShopDesk();
 if(!G.Rooms.IsValidIndex(Shop))return false;
 const auto& Room=G.Rooms[Shop];
 return Room.Role==(Role==7?5:Role)&&G.Sites[Room.SiteIndex].Tier==Area;
}
bool NearGiver(const FRoadGame& G,int Id){return Present(G,Id/10,Jobs[Id].Giver);}
static bool IsSpeaker(const FStep& S,int Id,int Area,int Role){
 return (S.Kind==Action::Talk&&S.Region==Area&&S.Target==Role)||
        (S.Kind==Action::Deliver&&Id/10==Area&&Jobs[Id].Giver==Role);
}
bool WantsSpeaker(const FRoadGame& G,int Area,int Role){
 for(int Id=0;Id<Total;++Id)if(const auto* S=Current(G,Id))if(IsSpeaker(*S,Id,Area,Role))return true;
 return false;
}
int Offer(const FRoadGame& G,int Area,int Role){
 int Best=-1,Weight=-1;
 for(int Id=Area*10;Id<Area*10+10;Id++){
  if(Jobs[Id].Giver!=Role||!Unlocked(G,Id)||State(G,Id)==Paid)continue;
  const int Rank=(State(G,Id)==Ready?8:0)+(State(G,Id)==0?4:0)+(Pinned(G)==Id?2:0)+int(Jobs[Id].Main);
  if(Rank>Weight){Best=Id;Weight=Rank;}
 }
 return Best;
}
static bool SiteAction(Action K){return K!=Action::Talk&&K!=Action::Hunt&&K!=Action::Deliver&&K!=Action::None;}
static const FRoadGame::Site* FindSite(const FRoadGame& G,const FStep& S){
 int Which=S.Target==2&&S.Kind!=Action::KeepWatch?S.Count:1;
 for(const auto& Site:G.Sites)if(Site.Tier==S.Region&&Site.Kind==S.Target&&--Which==0)return &Site;
 return nullptr;
}
static bool Match(const FRoadGame& G,const FStep& S,const Unit& E){
 if(E.Group>=9000||E.Wild())return false;
 if(S.Target>=2)return E.Hunt==3*S.Region+S.Target-2;
 const int Area=G.Sites.IsValidIndex(E.SiteId)?G.Sites[E.SiteId].Tier:0;
 return S.Region==Area&&E.Hunt<0&&(S.Target==0?E.Wolf():E.Type==2);
}
V Destination(const FRoadGame& G,int Id){
 const auto* S=Current(G,Id);
 if(!S||S->Kind==Action::Deliver)return Door(G,Id/10,Jobs[Id].Giver);
 if(S->Kind==Action::Talk)return Door(G,S->Region,S->Target);
 const auto& Area=G.Hunts[S->Region];
 if(S->Kind==Action::Hunt){
  if(S->Target>=2)return Area.Boss[S->Target-2];
  V Target=Area.Patrol[S->Target];double Best=DBL_MAX;
  for(const auto& E:G.Units)if(!E.Dead()&&Match(G,*S,E)){
   const double D=V::DistSquared2D(E.Feet(),G.Units[0].Feet());
   if(D<Best){Target=E.Feet();Best=D;}
  }
  return Target;
 }
 if(S->Region==0&&S->Target==5)return Area.Search;
 const auto* Site=FindSite(G,*S);
 return Site?Site->At:Area.Search;
}
FString Location(const FRoadGame& G,int Id){
 if(Id<0||Id>=Total)return {};
 const auto* S=Current(G,Id);
 if(!S||S->Kind==Action::Deliver)return SpeakerLocation(G,Id/10,Jobs[Id].Giver);
 if(S->Kind==Action::Talk)return SpeakerLocation(G,S->Region,S->Target);
 FString Place;
 if(S->Kind==Action::Hunt)Place=S->Target>=2?G.Hunts[S->Region].Chiefs[S->Target-2]:FString(S->Target?TEXT("Raiders"):TEXT("Beasts"));
 else if(!S->Region&&S->Target==5)Place=G.Hunts[0].Landmark;
 else if(const auto* Site=FindSite(G,*S))Place=Site->Name;
 return FString(Regions[S->Region])+TEXT("    /    ")+Place;
}
bool AtSite(const FRoadGame& G,int Id){
 if(G.Units.IsEmpty()||G.Units[0].Dead()||G.Flying||G.AtSea||G.CampActive())return false;
 const auto* S=Current(G,Id);
 if(!S||!SiteAction(S->Kind))return false;
 const V Delta=G.Units[0].Feet()-Destination(G,Id);
 return Delta.SizeSquared2D()<=800.*800.&&FMath::Abs(Delta.Z)<440;
}
FString Objective(const FRoadGame& G,int Id,int StepIndex){
 const auto& S=Jobs[Id].Steps[StepIndex];
 const bool Active=State(G,Id)==StepIndex+1;
 if(S.Kind==Action::Choose){
  FString A,B;
  FString(S.Text).Split(TEXT("|"),&A,&B);
  if(State(G,Id)>StepIndex+1)return (G.Sheet.Ledger[FRoadGame::QStoryPin]&(1<<(8+Id/10)))?B:A;
  return FString(TEXT("Choose    /    "))+A+TEXT(" or ")+B;
 }
 FString Text=S.Text;
 if(Active&&S.Kind==Action::Hunt)Text+=FString::Printf(TEXT("    %d/%d"),Read(G,Id)>>3,S.Count);
 if(Active&&S.Kind==Action::Deliver)Text+=FString::Printf(TEXT("    %d/%d"),FMath::Min(G.Sheet.Cargo[S.Target],S.Count),S.Count);
 if(Active&&S.Kind==Action::KeepWatch)Text+=FString::Printf(TEXT("    %ds"),S.Count-(G.WatchQuest==Id?int(G.WatchTime):0));
 return Text;
}
FString Instruction(const FRoadGame& G,int Id){
 if(Id<0||Id>=Total)return {};
 const int Stage=State(G,Id);
 if(Stage==Paid){
  const int Lead=Next(G,Id);
  return Lead>=0?Instruction(G,Lead):FString(TEXT("Quest complete"));
 }
 if(!Unlocked(G,Id))return TEXT("Finish ")+FString(Jobs[Id/10*10+Jobs[Id].Prereq].Title)+TEXT(" first");
 if(const auto* Step=Current(G,Id)){
  if(Step->Kind==Action::Choose&&!AtSite(G,Id))return TEXT("Decide at ")+Location(G,Id);
  return Objective(G,Id,Stage-1);
 }
 const int Area=Id/10;
 const auto* Site=SpeakerSite(G,Area,Jobs[Id].Giver);
 const FString What=FString(Stage==Ready?TEXT("Return to "):TEXT("Speak to "))+GiverName(Id);
 if(!Site)return What+TEXT(" in ")+Regions[Area];
 if(!Site->Kind)return What+TEXT(" by the ")+WaystoneName(G,Area);
 return What+(Area?TEXT(" in "):TEXT(" on "))+Site->Name;
}
// Remember only the tracked choice for interaction, but let kills and
// conversations advance any accepted story, even when its panel is hidden.
static void StartStep(FRoadGame& G,int Id){
 const auto* Step=Current(G,Id);
 if(!Step||Step->Kind!=Action::Hunt||Step->Target<2)return;
 // Regional victories belong to the character, even if the Warden fell
 // before this conversation. A Slayer contract always needs fresh kills.
 if(Step->Target==4&&(G.Sheet.Marks&(4<<Step->Region))){Advance(G,Id);return;}
 G.RecallHunt(Step->Region*5+Step->Target);
}
void Advance(FRoadGame& G,int Id){
 const int Stage=State(G,Id);
 if(!Current(G,Id))return;
 const bool Done=Stage==Count(Id);
 SetState(G,Id,Done?Ready:Stage+1);
 if(G.WatchQuest==Id){G.WatchQuest=-1;G.WatchTime=0;}
 G.Notice(FString(Done?TEXT("Ready to turn in    /    "):TEXT("Quest updated    /    "))+Jobs[Id].Title,Instruction(G,Id),3.2f);
 StartStep(G,Id);
 G.Sound(TEXT("point"),.38f);
 G.Save(false);
}
void OnKill(FRoadGame& G,const Unit& E){
 if(E.Group>=9000||E.Wild())return;
 for(int Id=0;Id<Total;++Id){
  const auto* S=Current(G,Id);
  if(!S||S->Kind!=Action::Hunt||!Match(G,*S,E))continue;
  if((Read(G,Id)>>3)+1>=S->Count)Advance(G,Id);
  else {Write(G,Id,Read(G,Id)+8);G.Save(false);}
 }
}
static bool InConversation(const FRoadGame& G,int Area,int Role){
 const auto& Talk=G.Talk;
 return G.Menu==Conversation&&Talk.Tier==Area&&Talk.Role==Role&&
        Talk.Voice>=0&&Talk.Voice<FRoadGame::SpeakerCount&&G.Merchants.IsValidIndex(Talk.Speaker)&&
        G.Residents[Talk.Voice]==Talk.Speaker&&Present(G,Area,Role);
}
int Speak(FRoadGame& G,int Area,int Role){
 if(!InConversation(G,Area,Role))return -1;
 int Spoken=-1;
 for(int Id=0;Id<Total;++Id){
  const auto* S=Current(G,Id);
  if(!S||!IsSpeaker(*S,Id,Area,Role))continue;
  if(S->Kind==Action::Deliver){
   if(G.Sheet.Cargo[S->Target]<S->Count)continue;
   G.Sheet.Cargo[S->Target]-=S->Count;
  }
  if(Spoken<0||Pinned(G)==Id)Spoken=Id;
  Advance(G,Id);
 }
 return Spoken;
}
static int Nearby(const FRoadGame& G){
 const int Focus=Pinned(G);
 if(AtSite(G,Focus))return Focus;
 for(int Id=0;Id<Total;++Id)if(AtSite(G,Id))return Id;
 return -1;
}
static bool InPursuit(const FRoadGame& G){
 for(const auto& E:G.Units)if(E.Dummy<0&&E.Aggro&&!E.Dead()&&V::DistSquared2D(E.Feet(),G.Units[0].Feet())<1200.*1200.)return true;
 return false;
}
void Tick(FRoadGame& G,float D){
 const int Id=Nearby(G);
 const auto* S=Current(G,Id);
 if(G.WatchQuest!=Id){G.WatchTime=0;G.WatchQuest=Id;}
 if(!S)return;
 if(S->Kind==Action::KeepWatch){
  G.WatchTime+=D;
  G.Hint=Objective(G,Id,State(G,Id)-1);
  if(G.WatchTime>=S->Count)Advance(G,Id);
 }else if(S->Kind==Action::Sneak&&InPursuit(G))G.Hint=TEXT("Lose your pursuers to slip through");
 else G.Hint=G.KeyText(10)+TEXT("    ")+(S->Kind==Action::Choose?FString(Jobs[Id].Title):FString(S->Text));
}
bool Use(FRoadGame& G){
 const int Id=Nearby(G);
 const auto* S=Current(G,Id);
 if(!S||S->Kind==Action::KeepWatch)return false;
 if(S->Kind==Action::Sneak&&InPursuit(G)){G.Notice(TEXT("Lose your pursuers"));return true;}
 if(S->Kind==Action::Choose){
  G.JournalTier=Id/10;G.SelectedStory=Id;G.ShowContracts=false;
  G.JournalNote=TEXT("Choose a course. Your decision stays in this journal.");
  G.SetPage(Journal);return true;
 }
 const bool Signal=S->Kind==Action::Signal;
 const V Origin=G.Units[0].Feet()+Up*95;
 if(Signal){
  G.Burst(Origin+Up*330,Ink("ff8331"),54,360);
  for(int I=0;I<14;I++)G.Sparks.Add({Origin+Up*(I*23.),Up*320,Ink("ffbe69"),.8f,6.f,{}});
 }else if(S->Kind==Action::Recover)G.Burst(Origin,Ink("efcd8e"),14,76);
 Advance(G,Id);return true;
}
static void Visit(FRoadGame& G,int Id){
 const V Point=Destination(G,Id);
 const auto* S=Current(G,Id);
 const int Area=S?S->Region:Id/10;
 const int Anchor=G.Sites.IndexOfByPredicate([&](const FRoadGame::Site& Site){return Site.Kind==0&&Site.Tier==Area;});
 if(Anchor<0)return;
 G.Travel(Anchor);
 V Spot=Point;
 if(S&&(SiteAction(S->Kind)||S->Kind==Action::Hunt)){
  // Avoid landing inside a chest or on top of the target.
  for(int I=0;I<16;++I){
   const V Approach=G.Ground(Point+Dir(I*45)*(I<8?590.:340.));
   if(Approach.Z< -780||FMath::Abs(Approach.Z-Point.Z)>380)continue;
   if(G.W->OverlapBlockingTestByChannel(Approach+Up*101,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(33,81)))continue;
   Spot=Approach;break;
  }
 }
 auto& P=G.Units[0];P.Body->SetActorLocation(Spot+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
 P.Yaw=G.Yaw=V::Dist2D(Point,Spot)>5?(Point-Spot).Rotation().Yaw:90.f;
 for(auto& Ally:G.Servants)Ally.Body->SetActorLocation(Spot+Right*182+Up*96);
 G.Snap=true;
}
// Proximity alone cannot start or settle a quest. The resident must be
// showing this offer in the current face-to-face conversation.
static bool Reviewing(const FRoadGame& G,int Id){
 return Id>=0&&Id<Total&&G.Talk.Topic==10+Id&&InConversation(G,Id/10,Jobs[Id].Giver);
}
bool Accept(FRoadGame& G,int Id){
 if(!Reviewing(G,Id)||State(G,Id)!=0||!Unlocked(G,Id))return false;
 SetState(G,Id,1);Pin(G,Id);
 StartStep(G,Id);
 G.Notice(TEXT("Quest started    /    ")+FString(Jobs[Id].Title),Instruction(G,Id),4.f);
 G.Sound(TEXT("point"),.45f);G.Save(false);
 return true;
}
bool TurnIn(FRoadGame& G,int Id){
 if(!Reviewing(G,Id)||State(G,Id)!=Ready)return false;
 const bool Follow=Pinned(G)==Id;
 SetState(G,Id,Paid);
 if(Follow){
  const int Lead=Next(G,Id);
  if(Lead>=0)Pin(G,Lead);
  else Unpin(G);
 }
 G.Sheet.Coins+=Pay(Id);G.Gain(Experience(Id));
 G.Notice(TEXT("Quest complete    /    ")+FString(Jobs[Id].Title),Reward(Id),4.f);
 G.Sound(TEXT("point"),.45f);G.Save(false);
 return true;
}
bool Button(FRoadGame& G,int Key){
 if(Key==3503||Key==3504){G.ShowContracts=Key==3504;return true;}
 if(Key==3505){
  G.Sheet.Ledger[FRoadGame::QStoryPin]^=Hidden;
  if(Tracker(G)&&!G.Video.Objectives)G.JournalNote=TEXT("Enable objectives in HUD settings to see the tracker.");
  G.Save(false);return true;
 }
 if(Key==3500){Unpin(G);G.Save(false);return true;}
 if(Key==3501||Key==3502){
  const int Id=Selected(G);
  const auto* S=Current(G,Id);
  if(!S||S->Kind!=Action::Choose||!AtSite(G,Id))return true;
  // Each region has one irreversible decision. Record the selected line
  // and grant its salvage immediately, even if the pack is full.
  const bool Second=Key==3502;
  if(Second)G.Sheet.Ledger[FRoadGame::QStoryPin]|=1<<(8+Id/10);
  if(Second)G.StoreOrDrop(7,1,G.Units[0].Feet());
  else G.Sheet.Coins+=20*(Id/10+1);
  G.JournalNote=Second?FString(TEXT("One relic recovered")):FString::Printf(TEXT("Recovered %d silver"),20*(Id/10+1));
  Advance(G,Id);return true;
 }
 if(Key<3100||Key>=3500)return false;
 const int Id=Key%100;
 if(Id>=Total)return true;
 G.JournalTier=Id/10;G.SelectedStory=Id;G.ShowContracts=false;
 if(Key<3200)return true;
 if(!Unlocked(G,Id)){G.JournalNote=TEXT("Finish the previous quest first.");return true;}
 const int Stage=State(G,Id);
 if(Key>=3400){
  if(Stage==Paid)return true;
  Pin(G,Id);
  const bool BesideGiver=(Stage==0||Stage==Ready)&&NearGiver(G,Id);
  if(G.Trial&&!BesideGiver&&!G.Units[0].Dead())Visit(G,Id);
  else {G.Save(false);G.SetPage(Play);}
  return true;
 }
 // Legacy journal action IDs are read-only, even beside the right giver.
 G.JournalNote=Instruction(G,Id);
 return true;
}
}
