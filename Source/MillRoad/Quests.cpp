#include "Road.h"
#include "Trades.h"
#include "Slayer.h"
#include "Story.h"
using namespace Road;

namespace {
struct FErrand {
 const TCHAR* Keeper;
 const TCHAR* Title;
 const TCHAR* Need;
 const TCHAR* Captain;
 int Cargo,Count,Target;
};
constexpr FErrand Errands[]={
 {TEXT("Rook"),TEXT("Grain for the watch"),TEXT("The east gallery fell. Our sentries need rations."),TEXT("The Hollow Sexton"),6,2,1},
 {TEXT("Ada Reed"),TEXT("A bitter vintage"),TEXT("A great boar took the orchard. Bring woundwort."),TEXT("Orchard Bailiff"),3,4,0},
 {TEXT("Safi"),TEXT("Caravan without bells"),TEXT("Silence the tollkeeper. We will recast the bells."),TEXT("The Brass Tithe"),8,3,1},
 {TEXT("Yrsa"),TEXT("The white pass"),TEXT("Trap the pack leader. The port needs winter coats."),TEXT("Jarl of Splinters"),4,4,0},
 {TEXT("Tamar"),TEXT("A cure for the grove"),TEXT("Break the grove's curse and bring healing herbs."),TEXT("The Rootbinder"),3,6,2},
 {TEXT("Ivo Dusk"),TEXT("Starless mirrors"),TEXT("Blind the prism guard. We can bind its light again."),TEXT("Mirror Castellan"),7,4,1},
 {TEXT("Veyra"),TEXT("The last crossing"),TEXT("Break the throne. Our ships need new anchors."),TEXT("The Oathbreaker"),8,6,2}
};
}

void FRoadGame::NameWardens(){
 for(int T=0;T<7;++T){
  auto& H=Hunts[T];
  const auto& Data=Errands[T];
  H.Master=Data.Keeper;H.Title=Data.Title;H.Story=Data.Need;
  H.Supplies=Data.Cargo;H.Amount=Data.Count;H.Target=Data.Target;
  H.Chiefs[1]=Data.Captain;H.Chiefs[2]=Lords[T];
  for(const auto& Spot:Sites)if(Spot.Tier==T){
   switch(Spot.Kind){
    case 0:{
     H.Name=Spot.Name;
     H.Mentor=Ground(Spot.At+(T?V(490,-510,0):V(415,670,0)));
     break;
    }
    case 3:H.Boss[1]=Spot.At;break;
    case 4:H.Boss[2]=Spot.At;break;
    case 5:H.Search=Spot.At;H.Landmark=Spot.Name;break;
    case 8:H.Patrol[1]=Spot.At;break;
    case 9:H.Patrol[0]=Spot.At;break;
    case 10:H.Boss[0]=Spot.At;H.Chiefs[0]=Spot.Name;break;
    default:break;
   }
  }
  if(!T){
   H.Landmark=TEXT("West watch");H.Search=V(-5000,-6200,280); // West chest, beneath the watch roof
   H.Patrol[0]=Ground(V(3700,-2200,0));H.Patrol[1]=Ground(V(5000,-6100,0));
   // Copperhill is hand-placed rather than streamed.
   for(auto& E:Units){
    if(E.Group==11&&E.Boss()){E.Hunt=2;E.Epithet=H.Chiefs[2];H.Boss[2]=E.Home;}
    if(E.Group==17&&E.Role==1){
     E.Hunt=1;E.Epithet=H.Chiefs[1];H.Boss[1]=E.Home;E.HP=E.Max*=2.8f;
    }
   }
  }
  // Spawn beside the waystone where the route out of town begins.
  Unit& Mentor=Merchants.AddDefaulted_GetRef();
  Mentor.ModelId=Host->Parts.Contains((41+T%4)*32+3)?41+T%4:32;
  Mentor.Type=4;Mentor.Group=600+T;Mentor.Home=H.Mentor;Mentor.Epithet=H.Master;
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  Mentor.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Mentor.Home+Up*94,FRotator::ZeroRotator,Params);
  Mentor.Body->SetActorEnableCollision(false);Mentor.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
  Mentor.Yaw=T?135:180;Dress(Mentor);Mentor.Body->SetActorHiddenInGame(true);
 }
 SpawnFrost();
}

int FRoadGame::NearbyMaster()const{
 if(AtSea||Flying||Units.IsEmpty()||Units[0].Dead())return -1;
 V PlayerFeet=Units[0].Feet();
 for(int T=0;T<7;T++)if(V::DistSquared(PlayerFeet,Hunts[T].Mentor)<370*370&&
     Visible(PlayerFeet+Up*121,Hunts[T].Mentor+Up*121))return T;
 return -1;
}
bool FRoadGame::VisitMaster(){
 int T=NearbyMaster();
 if(T<0)return false;
 MasterDesk=T;ShowContracts=true;JournalTier=T;JournalNote.Empty();
 Chatter(T,true);SetPage(Journal);
 return true;
}

void FRoadGame::QuestHint(){
 const int T=NearbyMaster();
 if(T>=0&&Working<0)Hint=KeyText(10)+TEXT("    Talk to ")+Hunts[T].Master+TEXT("    /    Slayer master");
}

// Five orders per master, stored one-based with zero meaning no task.
int FRoadGame::TaskId()const{
 int ID=Sheet.Ledger[QOrder];
 return ID>=1&&ID<=35?ID-1:-1;
}
int FRoadGame::TaskLevel(int Task)const{
 if(Task<0||Task>=35)return 1;
 const int Slot=Task%5;
 return Slot>=2?Slayer::BossLevel:Slayer::Grounds[Task/5].Level+Slot;
}
int FRoadGame::TaskGoal(int Task)const{
 if(Task<0||Task>=35)return 0;
 const int Required=Sheet.Ledger[QRequired];
 if(Task==TaskId()&&Required>0&&Required<=Slayer::Patrols[Slayer::Last-1].Max)return Required;
 // Grandfather pre-tier contracts, including already-filled ones.
 return Task%5<2?2:1;
}
FString FRoadGame::TaskName(int Task)const{
 if(Task<0||Task>=35)return {};
 if(Task%5>=2)return Hunts[Task/5].Chiefs[Task%5-2];
 if(Slayer::FirstHunt(*this,Task))return TEXT("Tusk boars");
 if(Task%5)return TEXT("Raiders");
 return Slayer::Legacy(*this,Task)?TEXT("Wild beasts"):Slayer::Grounds[Task/5].Prey;
}

void FRoadGame::QuestKill(int I){
 const auto& E=Units[I];
 if(E.Group>=9000)return; // Uncredited practice targets
 Story::OnKill(*this,E);
 FrostKill(E);
 int* Book=Sheet.Ledger;
 const int T=E.Hunt>=0?E.Hunt/3:Sites.IsValidIndex(E.SiteId)?Sites[E.SiteId].Tier:0;
 if(E.Hunt>=0){
  const int Flag=1<<E.Hunt;
  const int BossType=E.Hunt%3;
  if(!(Book[QSlain]&Flag)){
   Book[QSlain]|=Flag;
   DropSupply(7,1+BossType,E.Feet());
   Sound(TEXT("rank"),.56f);
  }
 }
 int Task=TaskId();
 // A filled contract stays in the journal until collection. Only a kill
 // that advances this specific assignment can grant Slayer experience.
 if(!Slayer::Matches(*this,E,Task)||Book[QProgress]<0||Book[QProgress]>=TaskGoal(Task))return;
 Book[QProgress]++;
 const bool Finished=Book[QProgress]==TaskGoal(Task);
 GuildGain(15,Slayer::Terms(*this,Task).XP);
 if(Finished){
  Notice(TEXT("Contract fulfilled"),TEXT("Report to ")+Hunts[T].Master);
  Sound(TEXT("point"),.47f);
 }
 Save(false);
}

void FRoadGame::HuntStrike(int I,float Damage){
 const Unit& E=Units[I];
 if(E.Hunt<0)return;
 const int T=E.Hunt/3;
 const int Rank=E.Hunt%3;
 // The regional lords already have seven specific impact patterns.
 if(Rank==2&&T!=0)return;
 const V Origin=E.Feet(),Here=Units[0].Feet();
 const V Fwd=Dir(E.Yaw),Side=Dir(E.Yaw+90);
 const float Pressure=E.HP<E.Max*.5f?1.f:0.f;
 const float Delay=.97f-.18f*Pressure;
 auto Mark=[&](V At,float BeatDelay,float R){
  V Pos=Ground(At)+Up*5;
  if(FMath::Abs(Pos.Z-Origin.Z)<340&&Visible(Origin+Up*89,Pos+Up*66))
   Warnings.Add({Pos,Delay+BeatDelay,R,Damage*(.45f+T*.027f),T});
 };
 auto Ring=[&](V Pivot,int Count,float R,float Angle){
  for(int J=0;J<Count;++J)Mark(Pivot+Dir(Angle+360.f*J/Count)*R,J*.061f,134);
 };
 if(Rank==2){ // Flintjaw splits the ground in a V-shaped wake.
  for(int J=1;J<=3;J++)for(int Sign:{-1,1})
   Mark(Origin+Dir(E.Yaw+Sign*29)*J*202,J*.142f,127);
 }else if(!Rank){
  switch(T){
   case 0:Mark(Here,0,169);Mark(Origin,.32f,199);break; // Double pounce
   case 1:for(int J=1;J<=4;J++)Mark(Origin+Fwd*J*212,J*.082f,138);break;
   case 2:Ring(Here,5,286,E.Yaw);Mark(Here,.58f,157);break;
   case 3:for(int J=-2;J<=2;J++)Mark(Here+Side*J*196,.11f*(2-FMath::Abs(J)),126);break;
   case 4:Ring(Origin,5,355,E.Yaw+90);Ring(Here,3,124,E.Yaw);break;
   case 5:for(int J=0;J<7;J++)Mark(Origin+Dir(E.Yaw+J*49)*(110+J*61),J*.11f,142);break;
   case 6:for(int J=-2;J<=2;J++)Mark(Origin+Dir(E.Yaw+J*32)*340,.15f*FMath::Abs(J),151);Mark(Here,.68f,183);break;
  }
 }else{
  switch(T){
   case 0:for(int J=-1;J<=1;++J)Mark(Origin+Fwd*J*154,J*.055f+.11f,116);break;
   case 1:Ring(Origin,6,427,E.Yaw+30);Mark(Here,0,160);break;
   case 2:for(int J=0;J<=3;J++)Mark(Here-Fwd*J*210+Side*134*(J%2?1:-1),.19f*J,138);break;
   case 3:for(int Sign:{-1,1})for(int J=0;J<=2;J++)Mark(Here+Fwd*(J-1)*233+Side*Sign*217,J*.134f,123);break;
   case 4:Ring(Here,5,391,E.Yaw+15);Ring(Here,4,192,E.Yaw-30);break;
   case 5:for(int J=0;J<8;J++)Mark(Here+Dir(J*45)*(J%2?149:342),.071f*J,130);break;
   case 6:for(int J=-1;J<=1;J++)for(int Sign:{-1,1})Mark(Here+Dir(E.Yaw+Sign*45)*J*290,.16f*(J+1),152);break;
  }
 }
}

// Pin values 1..7 designate masters, 8..14 story steps, 15..35
// specific bosses, 36 the live contract. Derive the next step on demand.
bool FRoadGame::QuestPin(V& Pt,FString& Title)const{
 const int* Book=Sheet.Ledger;
 const int Pin=Book[QTrack];
 if(FrostTracked()){Pt=FrostTarget();Title=FrostGoal();return true;}
 const int Task=TaskId();
 if(Pin<1||Pin>36||(Pin==36&&Task<0))return false;
 const int T=Pin<=14?(Pin-1)%7:Pin==36?Task/5:(Pin-15)/3;
 const auto& H=Hunts[T];
 Pt=H.Mentor;Title=TEXT("Slayer master ")+H.Master;
 if(Pin>=15&&Pin<=35){
  const int Slot=(Pin-15)%3;
  Pt=H.Boss[Slot];Title=H.Chiefs[Slot];
 }else if(Pin>=8&&Pin<=14){
  if(!(Book[QAccepted]&(1<<T))||(Book[QFinished]&(1<<T)))return true;
  if(!(Book[QSearched]&(1<<T))){Pt=H.Search;Title=H.Landmark;}
  else if(!(Book[QSlain]&(1<<(3*T+H.Target)))){Pt=H.Boss[H.Target];Title=H.Chiefs[H.Target];}
  else if(Sheet.Cargo[H.Supplies]<H.Amount)Title=FString::Printf(TEXT("Bring %d %s to %s"),H.Amount,Goods[H.Supplies],*H.Master);
 }else if(Pin==36&&Book[QProgress]<TaskGoal(Task)){
  int Slot=Task%5;
  Pt=Slot<2?H.Patrol[Slot]:H.Boss[Slot-2];
  if(Slot<2){
   // Rotate to a living patrol as the nearby group is cleared.
   double Best=DBL_MAX;
   for(const auto& Enemy:Units)if(!Enemy.Dead()&&Slayer::Matches(*this,Enemy,Task)){
    const double D=V::DistSquared2D(Enemy.Feet(),Units[0].Feet());
    if(D<Best){Best=D;Pt=Enemy.Feet();}
   }
   // When no prey are loaded, lead the hunter to the next fresh camp.
   // Copperhill wolves and raiders also have permanent hand-placed packs.
   if(Best==DBL_MAX&&(T||Slayer::FirstHunt(*this,Task))){
    for(const auto& Spot:Sites)if(Spot.Tier==T&&Spot.Kind==(Slot?8:9)){
     const double D=V::DistSquared2D(Spot.At,Units[0].Feet())+((Spot.Active||Spot.Refresh>Time)?1.e13:0.);
     if(D<Best){Best=D;Pt=Spot.At;}
    }
   }
  }
  Title=TaskName(Task);
 }
 return true;
}

void FRoadGame::SetQuestPin(int Value){
 if(Value){Story::Unpin(*this);Sheet.Marks&=~Hero::ReefPinned;}
 Sheet.Ledger[QTrack]=Value;
 V Pt;FString Title;
 if(!QuestPin(Pt,Title)){Save(false);return;}
 SetPage(Play);
 if(Trial&&!Units[0].Dead()){
  const int T=Value<=14?(Value-1)%7:Value==36?TaskId()/5:(Value-15)/3;
  int Anchor=Sites.IndexOfByPredicate([&](const Site& S){return S.Kind==0&&S.Tier==T;});
  if(Anchor>=0){
   Travel(Anchor);
   const bool IsMentor=Pt==Hunts[T].Mentor;
   V Arrive=Ground(Pt+(IsMentor?(T?V(-132,132,0):V(-192,-62,0)):V(-605,0,0)));
   // A tower, cliff or steep shoreline can sit six metres from the pin.
   // Try the other approaches before dropping back to the waystone.
   if(!IsMentor&&(Arrive.Z< -780||FMath::Abs(Arrive.Z-Pt.Z)>=385)){
    for(int J=0;J<16;++J){
     V Spot=Ground(Pt+Dir(J*45)*(J<8?481:280));
     if(Spot.Z< -780||FMath::Abs(Spot.Z-Pt.Z)>=385)continue;
     Arrive=Spot;break;
    }
   }
   auto& P=Units[0];
   if(Arrive.Z> -780&&FMath::Abs(Arrive.Z-Pt.Z)<385){
    P.Body->SetActorLocation(Arrive+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
    Yaw=P.Yaw=(Pt-Arrive).Rotation().Yaw;
    for(auto& Ally:Servants)Ally.Body->SetActorLocation(Arrive+Right*182+Up*96);
   }
  }
 }
 Notice(Title,Trial?TEXT("Trial journey"):TEXT("Tracking    /    ")+KeyText(38)+TEXT("   Journal"),1.65f);
 Save(false);
}

void FRoadGame::RecallHunt(int Task){
 // A contract should still be possible if the target fell before acceptance.
 // Only wake the matching camp and only while the hunter is at the master.
 int T=Task/5,Slot=Task%5;
 int Kind=Slot==0?9:Slot==1?8:Slot==2?10:Slot==3?3:4;
 for(auto& Spot:Sites)if(Spot.Tier==T&&Spot.Kind==Kind)Spot.Refresh=0;
 for(int I=1;I<Units.Num();I++){
  Unit& E=Units[I];
  if(!E.Dead()||E.Group>=9000)continue;
  if(Slot>=2){
   if(E.Hunt!=T*3+Slot-2)continue;
  }else{
   if(!Slayer::Matches(*this,E,Task))continue;
  }
  E.Body->SetActorLocation(E.Home+Up*(E.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),
                           false,nullptr,ETeleportType::TeleportPhysics);
  E.Body->SetActorHiddenInGame(false);E.Body->SetActorEnableCollision(true);
  E.Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  E.HP=E.Max;E.CD=E.Slow=E.Poison=E.Exposed=E.React=0;
  E.HuntRun={};E.Push=V::ZeroVector;E.Venom=0;E.Posed=E.Spent=E.Aggro=false;E.Start(Idle,1);
 }
}

void FRoadGame::QuestButton(int Id){
 if(Menu!=Journal)return;
 int* Book=Sheet.Ledger;
 JournalNote.Empty();
 if((Id>=3000&&Id<3007)||(Id>=3100&&Id<3500)||Id==3503||Id==3504)JournalHunt=-1;
 if(Story::Button(*this,Id))return;
 if(Id>=3000&&Id<3007){JournalTier=Id-3000;return;}
 int T=JournalIndex();
 const auto& H=Hunts[T];
 const int Bit=1<<T;
 int Task=TaskId();
 if(Id>=3040&&Id<3040+Slayer::Last){
  if(Task>=0)return;
  const int Choice=Id-3039;
  if(Choice>Slayer::Highest(Book)){
   JournalNote=FString::Printf(TEXT("Finish %d jobs in tier %d first."),Slayer::PerTier,Choice-1);return;
  }
  PatrolTier=Choice;return;
 }
 if(Id==3010){SetQuestPin(T+1);return;}
 if(Id==3012){SetQuestPin(T+8);return;}
 if(Id==3013&&Task>=0){SetQuestPin(36);return;}
 if(Id==3016&&Task>=0){JournalTier=Task/5;return;}
 if(Id==3017){SetQuestPin(0);return;}
 if(Id>=3030&&Id<3033){SetQuestPin(15+T*3+Id-3030);return;}
 if(Id==3014&&Task>=0&&Book[QProgress]<TaskGoal(Task)){
  Slayer::Clear(Book);
  Save(false);JournalNote=TEXT("Contract released.");return;
 }
 if(T!=NearbyMaster()){
  JournalNote=TEXT("Visit ")+H.Master+TEXT(" at the waystone to sign or claim.");return;
 }
 if(Id==3011){
  if(Menu!=Journal||MasterDesk!=T){JournalNote=TEXT("Speak to ")+H.Master+TEXT(" to accept or turn in this quest.");return;}
  if(Book[QFinished]&Bit)return;
  if(!(Book[QAccepted]&Bit)){
   Story::Unpin(*this);Sheet.Marks&=~Hero::ReefPinned;Book[QAccepted]|=Bit;Book[QTrack]=8+T;
   Chatter(T);Save(false);JournalNote=TEXT("Quest accepted. Your first stop is ")+H.Landmark+TEXT(".");
   return;
  }
  if(!(Book[QSearched]&Bit)||!(Book[QSlain]&(1<<(T*3+H.Target)))||Sheet.Cargo[H.Supplies]<H.Amount){
   JournalNote=TEXT("Finish all three objectives before returning.");return;
  }
  Book[QFinished]|=Bit;Sheet.Cargo[H.Supplies]-=H.Amount;Sheet.Points++;
  if(Book[QTrack]==8+T)Book[QTrack]=0;
  Sheet.Coins+=60*(T+1);
  Chatter(T,true);Gain(360*(T+1));Sound(TEXT("rank"));
  JournalNote=FString::Printf(TEXT("Quest complete    +1 talent    +%d silver    +%d XP"),60*(T+1),360*(T+1));
 }else if(Id>=3020&&Id<3025){
  if(Task>=0){JournalNote=TEXT("Finish or release your current contract first.");return;}
  int Order=5*T+Id-3020;
  if(Order%5>=2&&(!Slayer::BossOpen(Book)||!(Book[QUnlocked]&Bit))){
   JournalNote=!(Book[QUnlocked]&Bit)?TEXT("Collect a local patrol bounty first."):TEXT("Collect three Tier 5 bounties to unlock boss hunts.");return;
  }
  if(TradeLevel(Sheet.Trades[15])<TaskLevel(Order)){
   JournalNote=FString::Printf(TEXT("Reach Slayer %d for this hunt."),TaskLevel(Order));return;
  }
  RecallHunt(Order);
  Story::Unpin(*this);Sheet.Marks&=~Hero::ReefPinned;
  const auto Terms=Slayer::Terms(*this,Order);
  Book[QSignedTier]=Order%5>=2?Slayer::Last+1:Slayer::TierOf(*this);
  Book[QRequired]=Slayer::FirstHunt(*this,Order)?Terms.Min:FMath::RandRange(Terms.Min,Terms.Max);
  Book[QOrder]=Order+1;Book[QProgress]=0;Book[QTrack]=36;
  Chatter(T);Sound(TEXT("point"),.3f);Save(false);
  JournalNote=FString::Printf(TEXT("Signed    %s    0 / %d    +%d Slayer XP each"),*TaskName(Order),TaskGoal(Order),Terms.XP);
 }else if(Id==3015&&Task>=0&&Task/5==T&&Book[QProgress]>=TaskGoal(Task)){
  int K=Task%5;
  const auto Terms=Slayer::Terms(*this,Task);
  const int Silver=Terms.Silver;
  const bool NewSeal=K>=2&&Slayer::Trophy(*this,Task,FMath::RandRange(0,99));
  if(K<2){
   const int Signed=Slayer::TierOf(*this);
   int& Paid=Book[QPaidByTier+Signed-1];
   Paid=FMath::Clamp(Paid,0,Slayer::PerTier-1)+1;
   if(Paid==Slayer::PerTier&&Signed<Slayer::Last&&PatrolTier==Signed)PatrolTier=Signed+1;
  }
  Book[QUnlocked]|=Bit;Book[QTurnIns]++;Slayer::Clear(Book);
  Sheet.Coins+=Silver;
  const int Stock[]={4,3,8,7,7};
  int Count=Terms.Supplies;
  const int Overflow=FMath::Max(0,Count-Sheet.CanCarry(Stock[K]));
  StoreOrDrop(Stock[K],Count,Units[0].Feet());
  Chatter(T,true);Gain(75*(T+1)*(1+K));Sound(TEXT("point"),.48f);
  JournalNote=FString::Printf(TEXT("Paid    +%d silver    +%d %s"),Silver,Count,Goods[Stock[K]]);
  if(Overflow)JournalNote+=FString::Printf(TEXT("    (%d on ground)"),Overflow);
  if(NewSeal){
   Notice(TaskName(Task)+TEXT(" seal"),TEXT("Permanent    +20% silver on this boss's bounties"),4.f);
   JournalNote+=TEXT("    ·    New boss seal!");
  }
  Save(false);
 }
}
