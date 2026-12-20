#include "Road.h"
#include "FieldDrops.h"
#include "GuildBook.h"
#include "UnrealClient.h"
using namespace Road;

// Check a whole exchange before awarding XP, advancing a station or spending
// inputs. A consumed stack or dismantled item can free room for the result.
bool Hero::Fits(std::initializer_list<TPair<int,int>> Changes,int GearDelta)const{
 int Delta[MaterialTypes]={};
 for(const auto& Entry:Changes){
  if(Entry.Key==-1)continue;
  if(Entry.Key<0||Entry.Key>=MaterialTypes)return false;
  Delta[Entry.Key]+=Entry.Value;
 }
 int Used=Items.Num()+GearDelta;
 if(Used<0)return false;
 for(int Id=0;Id<MaterialTypes;++Id){
  const int Count=Stock(Id)+Delta[Id];
  if(Count<0||Count>1000000)return false;
  Used+=Stacks(Count);
 }
 // Preserve oversized legacy packs while allowing space-neutral exchanges.
 return Used<=PackSize||Used<=PackUsed();
}

int FRoadGame::GuildDistrict()const{
 // Use the physical location of the player; nearby waystones may have neighboring regions.
 int Best=FMath::Clamp(Region,0,6);
 double Min=DBL_MAX;
 for(const auto& LandingSpot:Sites)if(LandingSpot.Kind<=6){
  const double D=V::DistSquared2D(LandingSpot.At,Units[0].Feet());
  if(D<Min){Best=LandingSpot.Tier;Min=D;}
 }
 return FMath::Clamp(Best,0,6);
}
int FRoadGame::GuildNear(int Job)const{
 int Best=-1;
 double Min=DBL_MAX;
 for(int I=0;I<Sites.Num();I++){
  const auto& LandingSpot=Sites[I];
  bool Town=LandingSpot.Kind==1||LandingSpot.Kind==6;
  bool IsCamp=LandingSpot.Kind==2||LandingSpot.Kind==3||LandingSpot.Kind==7||LandingSpot.Kind==8;
  if(Job==13){
   if(!IsCamp||I>=256||(Sheet.Picked[I/64]&(uint64(1)<<(I%64))))continue;
  }else if(Job==17?LandingSpot.Kind!=6:!Town)continue;
  const double D=V::DistSquared2D(LandingSpot.At,Units[0].Feet());
  if(D<Min){Best=I;Min=D;}
 }
 return Best;
}
int FRoadGame::GuildStation(int Job)const{
 int Best=-1;
 double Min=DBL_MAX;
 for(int I=0;I<Stations.Num();I++)if(Stations[I].Job==Job){
  double D=V::DistSquared(Stations[I].Pos,Units[0].Feet());
  if(D<Min){Best=I;Min=D;}
 }
 return Best;
}
void FRoadGame::GuildGain(int Job,int Count){
 if(Count<=0||!TradeExists(Job))return;
 int& XP=Sheet.Trades[Job];
 if(XP>=TradeGate(99))return;
 const int Before=FMath::Max(XP,0);
 XP=FMath::Min(TradeGate(99),Before+Count);
 CreditXP(XPKind::Trade,Job,XP-Before);
}
void FRoadGame::GuildCache(){
 int Bonus=TradeLevel(Sheet.Trades[13]);
 Sheet.Coins+=Bonus*3;
 if(Bonus>=2)DropSupply(7,1+Bonus/20,Units[0].Feet()+Dir(Units[0].Yaw)*80);
}
float FRoadGame::GuildForce()const{
 return (Sheet.Patron==1&&Sheet.Faith>0?1.2f:1.f)*(GuildTonic>0&&GuildTrial==Trial?1.10f:1.f);
}
float FRoadGame::GuildWard()const{
 return Sheet.Patron==2&&Sheet.Faith>0?.78f:1.f;
}
void FRoadGame::GuildReset(){
 GuildStarted=true;GuildTrial=Trial;GuildBatch=1;GuildSlot=5;GuildRune=1;QuarryPage=0;
 GuildSecond=GuildPulse=GuildFlash=GuildGrace=GuildStride=GuildRace=GuildSprint=GuildMeal=GuildTonic=0;
 GuildPin=GuildTrack=GuildCourse=GuildItem=-1;
 GuildJob=TradeExists(Sheet.TrackedTrade)?Sheet.TrackedTrade:0;
 GuildReturnJob=GuildJob==16?0:GuildJob;
 GuildReceipt.Reset();GuildFoot=Units[0].Feet();
 for(int I:Disciplines)GuildLast[I]=Sheet.Trades[I];
}
void FRoadGame::GuildTick(float D){
 if(!GuildStarted||Trial!=GuildTrial)GuildReset();
 auto& P=Units[0];
 GuildFlash=FMath::Max(0.f,GuildFlash-D);
 GuildGrace=FMath::Max(0.f,GuildGrace-D);
 GuildMeal=FMath::Max(0.f,GuildMeal-D);
 GuildTonic=FMath::Max(0.f,GuildTonic-D);
 const float Distance=V::Dist2D(GuildFoot,P.Feet());GuildFoot=P.Feet();
 const bool Land=!Flying&&!AtSea&&P.Floor&&P.Mode==Idle&&Distance<130;
 if(Land&&Held.Contains(EKeys::LeftShift)){
  GuildStride+=Distance;
  if(GuildStride>=5500){GuildStride-=5500;GuildGain(14,12);}
 }
 if(GuildCourse>=0){
  GuildRace-=D;
  if(GuildRace<=0||Distance>500||Flying||AtSea||!Stations.IsValidIndex(GuildCourse)){
   GuildCourse=-1;Notice(TEXT("Trail race ended"),TEXT("Start another in ")+KeyText(37)+TEXT("    /    Agility"));
  }else if(V::Dist(Stations[GuildCourse].Pos,P.Feet())<295){
   GuildGain(14,110);Sheet.Coins+=12;GuildCourse=-1;
   Notice(TEXT("Trail race won"),TEXT("+110 Agility XP    /    +12 silver"));Sound(TEXT("rank"),.35f);Save(false);
  }
 }
 float Recovery=GuildMeal>0?10:0;
 Recovery+=FMath::Min(8.f,(TradeLevel(Sheet.Trades[14])-1)*.25f);
 if(!AtSea&&!Flying)Stamina=FMath::Min(Sheet.Stamina(),Stamina+Recovery*D);
 GuildSecond+=D;
 if(GuildSecond>=1){
  GuildSecond-=1;
  for(int I=0;I<7;++I)if(Sheet.Garden[I]>0&&!--Sheet.Garden[I])
   Notice(TEXT("Feverleaf is ripe"),FString(Regions[I])+TEXT("    /    ")+KeyText(37)+TEXT("   Farming"),2.f);
  if(Sheet.Patron>0&&Sheet.Faith>0&&!Flying){
   bool Hostile=false;
   for(int I=1;I<Units.Num();++I)if(Units[I].Aggro&&!Units[I].Dead()&&V::DistSquared(Units[I].Feet(),P.Feet())<3400.*3400){Hostile=true;break;}
   if(Sheet.Patron==3){
    P.HP=FMath::Min(P.Max,P.HP+.02f*P.Max);Mana=FMath::Min(100.f,Mana+3);
   }
   GuildPulse+=(Hostile||Sheet.Patron==3?1.f:.2f)/(1.f+FMath::Min(1.f,.02f*(TradeLevel(Sheet.Trades[16])-1)));
   if(Hostile)GuildGain(16,5);
   if(GuildPulse>=1.f){
    GuildPulse-=1;
    if(--Sheet.Faith<=0){
     Sheet.Patron=0;Notice(TEXT("Prayer faded"),TEXT("Offer a relic or rest at an inn."));
    }
   }
  }
 }
 int Promoted=-1,Advances=0;
 for(int I:Disciplines){
  int XP=Sheet.Trades[I];
  if(XP>GuildLast[I]){
   if(GuildPin<0)Sheet.TrackedTrade=I;
   if(Sheet.TrackedTrade==I)GuildFlash=1.5f;
   if(TradeLevel(XP)>TradeLevel(GuildLast[I])){
    Promoted=I;Advances++;
   }
  }
  GuildLast[I]=XP;
 }
 if(Advances){
  Sound(TEXT("point"),.25f);
  FString Caption=Advances==1?
   FString::Printf(TEXT("%s   %d"),Tasks[Promoted].Name,TradeLevel(Sheet.Trades[Promoted])):
   FString::Printf(TEXT("%d trades advanced"),Advances);
  Sparks.Add({P.Feet()+Up*194,Up*48,Ink(FieldGuide[Promoted].Color),1.7f,17,Caption});
 }
}

void FRoadGame::GuildButton(int Id){
 if(Menu==Bag&&Id==4850&&Sheet.Items.IsValidIndex(Selected)){
  auto G=Sheet.Items[Selected];
  if(G.Bound()){Notice(TEXT("Bound weapon"));return;}
  if(G.Power<=0){Notice(TEXT("Starter equipment"),TEXT("Only dropped or purchased gear can be salvaged."));return;}
  if(GuildItem!=Selected){GuildItem=Selected;return;}
  GuildItem=-1;
  const int Amount=G.Quality+1,Slot=G.Slot==5?8:4;
  if(!Sheet.Fits({{Slot,Amount},{7,G.Sigil?G.Quality:0}},-1)){
   Notice(TEXT("Backpack full"),TEXT("Make room for the salvage first."));return;
  }
  Sheet.Cargo[Slot]+=Amount;
  if(G.Sigil)Sheet.Cargo[7]+=G.Quality;
  GuildGain(6,18+G.Tier*5);Sheet.Items.RemoveAt(Selected);
  Selected=FMath::Max(0,Selected-1);
  PackPage=Selected/50;
  GuildReceipt=FString::Printf(TEXT("Salvaged %s    /    +%d %s"),*G.Title(),Amount,Goods[Slot]);
  Sound(TEXT("club"),.3f);Save(false);return;
 }
 if(Menu!=Guild)return;
 if(!GuildStarted||Trial!=GuildTrial)GuildReset();
 GuildReceipt.Empty();
 if(Id==4034)Id=4000+GuildReturnJob;
 if(Id==4035)Id=4016;
 if(Id>=4000&&Id<4018&&TradeExists(Id-4000)){
  GuildJob=Id-4000;
  if(GuildJob!=16)GuildReturnJob=GuildJob;
  GuildBatch=1;return;
 }
 if(Id==4030){
  GuildPin=GuildPin==GuildJob?-1:GuildJob;
  Sheet.TrackedTrade=GuildJob;GuildTrack=-1;Save(false);return;
 }
 if(Id==4031){GuildBatch=GuildBatch==1?5:1;return;}
 if(Id==4032){GuildSlot=(GuildSlot+1)%6;return;}
 if(Id==4033){GuildRune=GuildRune%6+1;return;}
 if(Id==4054||Id==4055){
  if(GuildJob!=15)return;
  constexpr int Pages=(int(UE_ARRAY_COUNT(Harvest::Rows))+QuarryRows-1)/QuarryRows;
  QuarryPage=(QuarryPage+(Id==4054?1:Pages-1))%Pages;
  return;
 }
 if(Id==4053){
  if(GuildJob!=16||CampActive())return;
  if(Units.IsEmpty()||Units[0].Dead()||Flying||AtSea){GuildReceipt=TEXT("Return to land to bury bones.");return;}
  const auto Burial=BurialFor(GuildBatch,Sheet.Faith,Sheet.Trades[16]);
  if(!Burial.Useful){
   GuildReceipt=Burial.XP||Burial.Faith?TEXT("Switch to a single burial to avoid wasting bones."):TEXT("Prayer mastered and faith full.");
   return;
  }
  if(Sheet.Bones<Burial.Count){
   GuildReceipt=Sheet.Bones?TEXT("Select a single burial or gather five bones."):TEXT("Gather bones from fallen skeletons.");
   return;
  }
  Sheet.Bones-=Burial.Count;
  Sheet.Faith+=Burial.Faith;
  GuildGain(16,Burial.XP);
  if(GuildPin<0)Sheet.TrackedTrade=16;
  GuildReceipt=Burial.Count==1?TEXT("Buried one bone"):TEXT("Buried five bones");
  if(Burial.Faith)GuildReceipt+=FString::Printf(TEXT("    /    +%d faith"),Burial.Faith);
  if(Burial.XP)GuildReceipt+=FString::Printf(TEXT("    /    +%d Prayer XP"),Burial.XP);
  Sound(TEXT("point"),.35f);Save(false);return;
 }
 if(Id>=4050&&Id<=4052){
  const int Ingredient=Id-4050;
  const bool Quill=Ingredient==2;
  if(GuildJob!=(Quill?6:3)||CampActive())return;
  if(Units.IsEmpty()||Units[0].Dead()||Flying){GuildReceipt=TEXT("Return to the ground first.");return;}
  const int Count=GuildBatch==5?5:1;
  if(Sheet.Forage[Ingredient]<Count){
   GuildReceipt=Quill?TEXT("Gather feathers from birds."):
    Ingredient==1?TEXT("Hunt shore crabs for crab meat."):TEXT("Gather meat from wolves or wild game.");
   return;
  }
  const int Earned=(Quill?16:18)*Count;
  if(!Quill&&!Sheet.Fits({{10+Ingredient,-Count},{6,Count}})){
   GuildReceipt=TEXT("Make room for the meals first.");return;
  }
  Sheet.Forage[Ingredient]-=Count;
  if(Quill){
   Sheet.Coins+=4*Count;
   GuildReceipt=FString::Printf(TEXT("Quills sold    /    +%d silver    /    +%d Crafting XP"),4*Count,Earned);
  }else{
   Sheet.Cargo[6]+=Count;
   GuildReceipt=FString::Printf(TEXT("%s    /    +%d trail meal%s    /    +%d Cooking XP"),
    Ingredient==1?TEXT("Steamed crab"):TEXT("Roast game"),Count,Count>1?TEXT("s"):TEXT(""),Earned);
  }
  GuildGain(GuildJob,Earned);
  if(GuildPin<0)Sheet.TrackedTrade=GuildJob;
  Sound(TEXT("point"),.35f);Save(false);return;
 }
 if(Id>=4100&&Id<4100+int(UE_ARRAY_COUNT(WorkOrders)))GuildOrder(Id-4100);
}

void FRoadGame::InvokeShortcut(int Patron){
 if(Patron<1||Patron>3||Menu!=Play||CampActive())return;
 for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));I++){
  const auto& Vow=WorkOrders[I];
  if(VowId(Vow.Op)!=Patron)continue;
  // A field invocation must not change the selected trade, batch or recipe feedback.
  TGuardValue<FString> Previous(GuildReceipt,FString());
  GuildOrder(I,true);
  Notice(Blessings[Patron],Sheet.Patron==Patron?FString(Vow.Effect):GuildReceipt,1.1f);
  return;
 }
}

void FRoadGame::GuildOrder(int Which,bool Shortcut){
 const auto& Order=WorkOrders[Which];
 const auto Op=Order.Op;
 if(Shortcut?!VowId(Op):Order.Job!=GuildJob)return;
 const int Level=TradeLevel(Sheet.Trades[Order.Job]);
 if(Level<Order.Rank){GuildReceipt=FString::Printf(TEXT("Reach %s rank %d first."),Tasks[Order.Job].Name,Order.Rank);return;}
 if(Units.IsEmpty()||Units[0].Dead()||Flying){GuildReceipt=TEXT("Return to the ground first.");return;}
 if(const int Vow=VowId(Op)){
  if(!Sheet.Faith){GuildReceipt=TEXT("Restore faith at an inn or offer a relic.");return;}
  Sheet.Patron=Sheet.Patron==Vow?0:Vow;
  GuildReceipt=Sheet.Patron?FString(Order.Name)+TEXT(" invoked"):FString(TEXT("Prayer paused"));
  if(!Shortcut&&GuildPin<0)Sheet.TrackedTrade=Order.Job;
  Sound(TEXT("point"),.35f);Save(false);return;
 }
 auto& P=Units[0];
 const int District=GuildDistrict();
 int& Crop=Sheet.Harvest[District];int& Wait=Sheet.Garden[District];
 auto& Stock=Sheet.Cargo;
 auto Fail=[&](const TCHAR* Detail){GuildReceipt=Detail;};
 const int Packs=GuildBulk(Op)?GuildBatch:1;
 const int UnitCost=Order.CostAt(Level);
 if((Order.A>=0&&Stock[Order.A]<UnitCost*Packs)||(Order.B>=0&&Stock[Order.B]<Order.Qty*Packs))
  return Fail(TEXT("Gather the highlighted supplies first."));
 auto Produce=[&](int Output,int Amount,int Extra=-1,int Bonus=0){
  if(!Sheet.Fits({{Order.A,-UnitCost*Packs},{Order.B,-Order.Qty*Packs},{Output,Amount},{Extra,Bonus}})){
   Fail(TEXT("Backpack full. Free space or try a smaller batch."));return false;
  }
  Stock[Output]+=Amount;
  if(Extra>=0)Stock[Extra]+=Bonus;
  return true;
 };
 const int Local=GuildStation(GuildJob);
 auto Close=[&](int Distance){return Stations.IsValidIndex(Local)&&V::Dist(P.Feet(),Stations[Local].Pos)<=Distance;};
 auto Town=[&](){
  int Index=GuildNear(5);
  return Sites.IsValidIndex(Index)&&V::Dist(P.Feet(),Sites[Index].At)<5500?Index:-1;
 };
 bool AtPlot=Close(450);
 auto& GearSlot=Sheet.Kit[GuildSlot];
 switch(Op){
 case GuildOp::Track:
  if(Local<0)return Fail(TEXT("No field station nearby."));
  GuildTrack=Local;GuildPin=GuildJob;Sheet.TrackedTrade=GuildJob;
  SetPage(Play);Notice(Tasks[GuildJob].Name,TEXT("Follow the marker on the left to the field site."));return;
 case GuildOp::Net:
  if(!AtSea||!Sheet.Skiff)return Fail(TEXT("Set sail to use a net."));
  if(GuildGrace>0)return Fail(TEXT("Wait for the next shoal."));
  if(!Produce(2,9,7,1))return;
  GuildGrace=20;break;
 case GuildOp::Basket:
  if(!Close(450))return Fail(TEXT("Stand within 4 m of a fishing pier."));
  if(Stations[Local].Ready>Time)return Fail(TEXT("Let the shoal recover first."));
  if(!Produce(2,6))return;
  Stations[Local].Ready=Time+9;break;
 case GuildOp::Kiln:if(!Produce(5,3*Packs))return;break;
 case GuildOp::Line:if(!Produce(9,2*Packs))return;break;
 case GuildOp::Mill:if(!Produce(7,Packs))return;break;
 case GuildOp::Roast:if(!Produce(6,4*Packs))return;break;
 case GuildOp::Feast:
  if(GuildMeal>120)return Fail(TEXT("Already well fed."));
  P.HP=P.Max;GuildMeal=180;break;
 case GuildOp::Steel:if(!Produce(8,Packs))return;break;
 case GuildOp::Temper:{
  if(Town()<0)return Fail(TEXT("Use a forge in town or at a harbor."));
  auto& G=Sheet.Kit[5];
  if(!G.CanImprove(Level))return Fail(TEXT("Weapon fully tempered."));
  G.Power+=2;GuildReceipt=G.Title()+FString::Printf(TEXT("   /   +2 power   ·   +%d XP"),Order.XP*Packs);break;
 }
 case GuildOp::Thread:if(!Produce(9,3*Packs))return;break;
 case GuildOp::Stitch:{
  int Pick=-1;
  for(int I=0;I<5;I++){
   const Gear& G=Sheet.Kit[I];
   if(!G.CanImprove(Level))continue;
   if(Pick<0||G.Power<Sheet.Kit[Pick].Power)Pick=I;
  }
  if(Pick<0)return Fail(TEXT("Every worn piece is fully lined."));
  Sheet.Kit[Pick].Power+=2;
  GuildReceipt=Sheet.Kit[Pick].Title()+TEXT("    /    +2 armor");break;
 }
 case GuildOp::Plant:
  if(!AtPlot)return Fail(TEXT("Stand within 4 m of an herb bed."));
  if(Crop)return Fail(TEXT("This region already has a crop."));
  Crop=6+FMath::Min(14,Level/3);Wait=90;break;
 case GuildOp::Tend:
  if(!AtPlot||Wait<=0)return Fail(TEXT("Feed a growing crop at its bed."));
  Wait=FMath::Max(0,Wait-30);Crop+=2;break;
 case GuildOp::Reap:
  if(!AtPlot||!Crop||Wait>0)return Fail(TEXT("Stand by a ripe herb bed to harvest."));
  if(!Produce(3,Crop))return;
  GuildReceipt=FString::Printf(TEXT("Feverleaf harvested    /    +%d herbs"),Crop);
  Crop=0;break;
 case GuildOp::Life:
  if(Sheet.Flasks>=5)return Fail(TEXT("Five life flasks packed."));
  Sheet.Flasks++;break;
 case GuildOp::Mana:
  if(Sheet.ManaPots>=5)return Fail(TEXT("Five mana vials packed."));
  Sheet.ManaPots++;break;
 case GuildOp::Storm:
  if(GuildTonic>60)return Fail(TEXT("Storm draught still active."));
  GuildTonic=120+2*(Level-1);break;
 case GuildOp::Engrave:
  if(GearSlot.Sigil==GuildRune)return Fail(TEXT("Already inscribed with this sigil."));
  GearSlot.Sigil=GuildRune;break;
 case GuildOp::Etch:GearSlot.Affix=GearSlot.Affix%4+1;break;
 case GuildOp::Lift:{
  int SiteId=GuildNear(13);
  if(SiteId<0)return Fail(TEXT("All caches picked."));
  if(V::Dist(P.Feet(),Sites[SiteId].At)>1150){
   Destination=SiteId;
   GuildReceipt=TEXT("Camp marked. Get within 11 m and break enemy pursuit.");return;
  }
  for(const auto& E:Units)if(E.Aggro&&!E.Dead()&&V::Dist(P.Feet(),E.Feet())<2000)
   return Fail(TEXT("Break enemy pursuit first."));
  if(!Produce(4,2,7,1))return;
  Sheet.Picked[SiteId/64]|=uint64(1)<<(SiteId%64);
  Sheet.Coins+=18+Level*2;break;
 }
 case GuildOp::Smuggle:{
  int Index=GuildNear(17);
  if(Index<0||V::Dist(P.Feet(),Sites[Index].At)>2000)return Fail(TEXT("Go to a harbor to trade."));
  Sheet.Coins+=65;break;
 }

 case GuildOp::Run:{
  if(GuildCourse>=0){GuildCourse=-1;return Fail(TEXT("Race cancelled."));}
  int Index=-1;
  double Best=17500;
  for(int I=0;I<Stations.Num();I++){
   double Distance=V::Dist(Stations[I].Pos,P.Feet());
   if(Distance>2300&&Distance<Best){Index=I;Best=Distance;}
  }
  if(Index<0||AtSea)return Fail(TEXT("Start near a village on land."));
  GuildCourse=Index;GuildRace=7+Best/580;GuildPin=14;Sheet.TrackedTrade=14;
  GuildFoot=P.Feet();SetPage(Play);
  Notice(TEXT("Trail race"),TEXT("Follow the compass to the marked field site."));return;
 }
 case GuildOp::Breath:
  if(GuildMeal>60)return Fail(TEXT("Already well fed."));
  GuildMeal=90;Stamina=Sheet.Stamina();break;
 case GuildOp::Dispatch:ShowContracts=true;JournalTier=Region;JournalNote.Empty();SetPage(Journal);return;
 case GuildOp::Valor:case GuildOp::Refuge:case GuildOp::Mercy:return;
 case GuildOp::Offer:
  if(Sheet.Faith>=100)return Fail(TEXT("Your faith is full."));
  Sheet.Faith=FMath::Min(100,Sheet.Faith+RelicFaith);break;
 case GuildOp::Hull:{
  int Index=Town();
  if(Index<0){
   Destination=GuildNear(5);return Fail(TEXT("Travel to the marked settlement or harbor."));
  }
  TradeSite=Index;Shop=0;MerchPage=3;Invoice.Empty();SetPage(Market);return;
 }
 case GuildOp::Repair:
  if(!AtSea||!Sheet.Skiff||HullHealth<=0||HullHealth>=80+Sheet.Skiff*40)return Fail(TEXT("Use aboard a damaged ship."));
  HullHealth=FMath::Min(HullHealth+75.f,float(80+Sheet.Skiff*40));break;
 case GuildOp::Survey:
  if(!AtSea||!Sheet.Skiff)return Fail(TEXT("Set sail to find submerged relics."));
  if(GuildGrace>0)return Fail(TEXT("Wait until your deck crew recovers."));
  if(!Produce(7,2))return;
  GuildGrace=30;break;
 }
 if(GuildTrack==Local&&AtPlot)GuildTrack=-1;
 if(Order.A>=0)Stock[Order.A]-=UnitCost*Packs;
 if(Order.B>=0)Stock[Order.B]-=Order.Qty*Packs;
 GuildGain(GuildJob,Order.XP*Packs);
 if(Op==GuildOp::Engrave||Op==GuildOp::Etch){
  GuildReceipt=GearSlot.Title()+TEXT("   /   ");
  if(Op==GuildOp::Etch)GuildReceipt+=GearSlot.BonusText();
  else if(GearSlot.Quality==3)GuildReceipt+=RuneNames[GearSlot.Sigil];
  else GuildReceipt+=TEXT("Inscribed");
  GuildReceipt+=FString::Printf(TEXT("   ·   +%d XP"),Order.XP*Packs);
 }
 if(GuildReceipt.IsEmpty())GuildReceipt=FString::Printf(TEXT("%s   /   +%d %s XP"),Order.Name,Order.XP*Packs,Tasks[GuildJob].Name);
 if(GuildPin<0)Sheet.TrackedTrade=GuildJob;
 Sound(TEXT("point"),.35f);Save(false);
}

#include "GuildProof.inl"
