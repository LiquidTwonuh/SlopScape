// The directory and the play HUD share the same XP gates and palette.
{
 const int JobId=TradeExists(GuildJob)?GuildJob:0;
 const int XPNow=Sheet.Trades[JobId],RankNow=TradeLevel(XPNow);
 const auto Highlight=Ink(FieldGuide[JobId].Color);
 const float Start=L+45,Spine=L+470,Folio=L+493,EndX=L+1095;
 Btn(4034,TEXT("Trades"),L+529,T+43,159,45,JobId!=16);
 Btn(4035,TEXT("Prayer"),L+695,T+43,159,45,JobId==16);
 if(JobId==16){
#include "GuildPrayer.inl"
  return;
 }
 int TotalRanks=0;
 for(int J:Disciplines)TotalRanks+=TradeLevel(Sheet.Trades[J]);
 Label(TEXT("D I S C I P L I N E S"),Start,T+147,14,Gold,0,true);
 Label(N(TotalRanks)+TEXT(" total ranks"),Spine-20,T+147,15,Dim,2);
 Line(Spine,T+138,Spine,T+560,Bronze);
 for(int J=0;J<int(UE_ARRAY_COUNT(Disciplines));++J){
  const int Id=Disciplines[J];
  const bool Focused=Id==JobId;
  const auto Tone=Ink(FieldGuide[Id].Color);
  const float A=Start+(J%2)*207,B=T+167+(J/2)*57;
  const bool Over=Hot(4000+Id,A,B,198,51);
  Box(A,B,198,51,Focused?Tone:Over?Gold:Ink("503d2e"));
  Box(A+1,B+1,196,49,Ink("17181a"));
  if(Focused||Over)Box(A+1,B+1,196,49,Fade(Tone,Focused?.15:.06));
  TradeIcon(J,A+6,B+6,39,Focused||Over?Tone:Bronze);
  Label(N(TradeLevel(Sheet.Trades[Id])),A+187,B+18,16,Focused?Ivory:Tone,2,true);
  Label(Tasks[Id].Name,A+54,B+18,16,Focused?Ivory:Dim,0,true);
  Meter(A+53,B+32,134,8,TradeProgress(Sheet.Trades[Id]),Tone);
  if(Id==GuildPin)Gem(A+45,B+7,5,Gold,3);
 }
 // A stable recipe ledger. The button to the right shows the exact ingredient price.
 Label(Tasks[JobId].Name,Folio,T+155,28,Highlight,0,true);
 Btn(4030,GuildPin==JobId?TEXT("Unpin"):TEXT("Pin to HUD"),EndX-127,T+134,127,38,GuildPin==JobId,15);
 Label(FString::Printf(TEXT("Rank  %d    /    %d XP"),RankNow,XPNow),Folio,T+196,16,Ivory,0,true);
 Label(RankNow==99?FString(TEXT("Mastered")):N(TradeGate(RankNow+1)-XPNow)+TEXT(" XP to rank ")+N(RankNow+1),EndX,T+196,15,Dim,2);
 Meter(Folio,T+211,EndX-Folio,10,TradeProgress(XPNow),Highlight);
 FString FieldHint=FieldGuide[JobId].Tip;
 if(JobId==3)FieldHint+=TEXT("    Eat   ")+KeyText(28);
 if(JobId==6)FieldHint+=TEXT("    Gear   ")+KeyText(34);
 if(JobId==9)FieldHint+=TEXT("    Life   ")+KeyText(29)+TEXT("      Mana   ")+KeyText(30);
 Label(FieldHint,Folio,T+243,15,Ivory);
 int Entry=0,NextRank=100;
 bool AllowsBatch=false;
 int Needed[10]={};
 for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));I++){
  const auto& Wk=WorkOrders[I];
  if(Wk.Job!=JobId)continue;
  const float A=Folio,B=T+266+Entry*57;
  const bool LockedOrder=Wk.Rank>RankNow;
  const int Packs=GuildBulk(Wk.Op)?GuildBatch:1;
  if(GuildBulk(Wk.Op))AllowsBatch=true;
  bool Supplied=true;
  FString Price;
  auto Ingredient=[&](int Item,int Qty){
   if(Item<0)return;
   Needed[Item]=FMath::Max(Needed[Item],Qty*Packs);
   if(Sheet.Cargo[Item]<Qty*Packs)Supplied=false;
   if(!Price.IsEmpty())Price+=TEXT(" + ");
   Price+=N(Qty*Packs)+TEXT(" ")+MaterialName(Item,Qty*Packs);
  };
  Ingredient(Wk.A,Wk.Amount);Ingredient(Wk.B,Wk.Qty);
  if(LockedOrder){NextRank=FMath::Min(Wk.Rank,NextRank);Price=TEXT("Rank  ")+N(Wk.Rank);}
  else if(Price.IsEmpty()){
   switch(Wk.Op){
    case GuildOp::Track:Price=TEXT("Find site");break;
    case GuildOp::Run:Price=GuildCourse<0?TEXT("Start race"):TEXT("Retire");break;
    case GuildOp::Hull:Price=TEXT("Shipyard");break;
    case GuildOp::Reap:Price=TEXT("Collect");break;
    case GuildOp::Dispatch:Price=TEXT("Open journal");break;
    default:break;
   }
  }
  bool Over=Hot(4100+I,A,B,EndX-A,53);
  Box(A,B,EndX-A,53,Ink("17181a"));
  if(Over)Box(A,B,EndX-A,53,Fade(Highlight,.105));
  Line(A,B+3,A,B+50,LockedOrder?Bronze:Highlight,2);
  Label((Packs>1?N(Packs)+TEXT(" × "):FString())+Wk.Name,A+14,B+15,16,LockedOrder?Dim:Ivory,0,true);
  if(Wk.XP>0)Label(TEXT("+")+N(Wk.XP*Packs)+TEXT(" XP"),EndX-211,B+15,13,Dim,2);
  FString EffectText=Wk.Effect;
  if(Wk.Op==GuildOp::Storm)EffectText=TEXT("+10% direct damage for ")+N(120+2*(RankNow-1))+TEXT(" seconds");
  if((Wk.Op==GuildOp::Survey||Wk.Op==GuildOp::Net)&&GuildGrace>0)
   EffectText=TEXT("Crew resting   /   ")+N(FMath::CeilToInt(GuildGrace))+TEXT(" s");
  Label(EffectText,A+14,B+37,14,Dim);
  const float PriceX=EndX-194;
  Box(PriceX,B+7,187,39,Over?Gold:Bronze);
  Box(PriceX+1,B+8,185,37,Over?Ink("643422"):Ink("322420"));
  Label(Price,PriceX+94,B+26,14,LockedOrder?Dim:Supplied?Gold:Ink("ff9480"),1,true);
  Entry++;
 }

 // Wildlife goods live outside the original cargo slots. Keep recipes on
 // their own discipline pages and honor the batch shown in the footer.
 if(JobId==3||JobId==6){
  auto WildlifeRecipe=[&](int Mat,const TCHAR* Recipe,const TCHAR* Cost,float A,float Width){
   const int Packs=GuildBatch==5?5:1;
   const bool Quill=Mat==2,Ready=Sheet.Forage[Mat]>=Packs;
   const float B=T+266+Entry*57;
   const bool Over=Hot(4050+Mat,A,B,Width,53);
   Box(A,B,Width,53,Ink("17181a"));
   if(Over)Box(A,B,Width,53,Fade(Highlight,.105));
   Line(A,B+3,A,B+50,Over?Gold:Highlight,2);
   Label(Recipe,A+14,B+15,16,Ivory,0,true);
   Label(N(Packs)+TEXT(" ")+Cost,A+Width-12,B+15,14,Ready?Gold:Ink("ff9480"),2,true);
   const FString Result=Quill?N(4*Packs)+TEXT(" silver"):N(Packs)+(Packs==1?TEXT(" trail meal"):TEXT(" trail meals"));
   Label(Result+TEXT("    /    +")+N((Quill?16:18)*Packs)+TEXT(" XP"),A+14,B+37,14,Dim);
  };
  if(JobId==3){
   WildlifeRecipe(0,TEXT("Roast game"),TEXT("game meat"),Folio,298);
   WildlifeRecipe(1,TEXT("Steamed crab"),TEXT("crab meat"),Folio+304,298);
  }else WildlifeRecipe(2,TEXT("Make and sell quills"),GuildBatch==5?TEXT("feathers"):TEXT("feather"),Folio,EndX-Folio);
 }
 if(JobId==15){
#include "QuarryGuide.inl"
 }
 const float JournalY=T+506;
 FString Tip;
 if(JobId==8){
  int Here=GuildDistrict();
  Tip=FString(Regions[Here])+TEXT("   /   ");
  Tip+=Sheet.Harvest[Here]?N(Sheet.Harvest[Here])+TEXT(" herbs    ·    ")+(Sheet.Garden[Here]?N(Sheet.Garden[Here])+TEXT("s left"):FString(TEXT("Ripe"))):FString(TEXT("Empty bed"));
 }else if(JobId==12){
  const auto& Worn=Sheet.Kit[GuildSlot];
  auto NextPiece=Worn;
  NextPiece.Affix=ReforgedAffix(Worn.Affix);
  Btn(4032,Slots[GuildSlot],Folio,T+341,168,40,false,15);
  Label(Worn.Title(),Folio+186,T+361,17,Ink(Palette[Worn.Quality]),0,true,EndX-Folio-186);
  Label(TEXT("Current bonus"),Folio,T+412,15,Dim);
  Label(Worn.Affix?Worn.BonusText():FString(TEXT("None")),Folio+186,T+412,16,Ivory);
  Label(TEXT("After reforge"),Folio,T+449,15,Dim);
  Label(NextPiece.BonusText(),Folio+186,T+449,16,Highlight,0,true);
  Tip=TEXT("Salvage rare or legendary gear for relics. Smelt ore into ingots.");
 }else if(JobId==5){
  Btn(9699,TEXT("Forge equipment    /    Weapons and armor"),Folio,T+389,EndX-Folio,52,true,18);
  Label(TEXT("Choose a bonus and preview any tier. Forge in a settlement or harbor."),Folio,T+461,15,Dim,0,false,EndX-Folio);
  const auto& HeldGear=Sheet.Kit[5];
  Tip=TEXT("Power    /    ")+N(HeldGear.Power)+TEXT(" of ")+N(HeldGear.Smithed?Gear::SmithPower(HeldGear.Tier,5)+2:HeldGear.Level+14+2*HeldGear.Quality+2*(RankNow/10))+TEXT(" at this rank");
 }else if(JobId==6&&RankNow>=2){
  Tip=TEXT("Gain +2 lining capacity per piece every 15 ranks");
 }else if(JobId==17){
  Tip=TEXT("Hull    /    ")+FString(Hulls[Sheet.Skiff])+TEXT("     ·     +")+N(FMath::Min(24,int(.7f*(RankNow-1))))+TEXT("% full sail speed");
 }else if(JobId==13){
  Tip=TEXT("Cache bonus    /    +")+N(3*RankNow)+TEXT(" silver   ·   +")+N(RankNow>=2?1+RankNow/20:0)+TEXT(" relics");
 }else if(JobId==14){
  Tip=FString::Printf(TEXT("Recovery    /    +%.2f stamina per second"),FMath::Min(8.f,(RankNow-1)*.25f));
 }else if(JobId==15){
  Tip=RankNow<25?TEXT("At rank 25, land enemies yield one extra primary material."):TEXT("Land enemies    +")+N(RankNow/25)+TEXT(" primary materials    /    Wildlife excluded");
 }else if(NextRank<100)Tip=TEXT("Next recipe    /    Rank ")+N(NextRank);
 else if(JobId==0||JobId==1||JobId==3||JobId==4)
  Tip=FString::Printf(TEXT("Field work   ·   +%d yield   ·   +%d%% speed"),RankNow/5,FMath::Min(70,int(1.8f*(RankNow-1))));
 else Tip=TEXT("All recipes available");
 if(AllowsBatch)Btn(4031,TEXT("Batch   × ")+N(GuildBatch),EndX-133,JournalY-18,133,36,GuildBatch>1,15);
 Label(Tip,Folio,JournalY,15,Highlight,0,true);
 // Supply shortcuts share the discipline buttons. Hover text replaces
 // the hint while the pointer is here, leaving the last receipt intact.
 static constexpr const TCHAR* Uses[]={
  TEXT("Turn logs into coal or cord."),TEXT("Smelt two ore into an ingot."),
  TEXT("Smoke fish with coal for trail meals."),TEXT("Brew flasks, vials and storm draughts."),
  TEXT("Cut leather strips or line your armor."),TEXT("Temper a weapon with coal and an ingot."),
  TEXT("Cook chowder with herbs for stamina recovery."),TEXT("Reforge a bonus stat or make a prayer offering."),
  TEXT("Temper a weapon or upgrade a ship."),TEXT("Rig sails and patch a damaged hull."),
  TEXT("Roast game for trail meals."),TEXT("Steam crab for trail meals."),
  TEXT("Make quills and sell them for silver."),TEXT("Bury bones to train Prayer and restore faith.")
 };
 FString UseHint;
 auto SupplyLink=[&](int Id,float A,float B,float Width,float Height){
  const int Job=SupplyTrade(Id);
  if(Job<0||!Hot(4000+Job,A,B,Width,Height))return false;
  Box(A+1,B,Width-2,Height,Fade(Gold,.09f));
  Line(A+3,B+Height-1,A+Width-3,B+Height-1,Gold,2);
  UseHint=FString(Tasks[Job].Name)+TEXT("    /    ")+Uses[Id];
  return true;
 };
 Line(Start,T+574,EndX,T+574,Bronze);
 Label(TEXT("S U P P L I E S"),Start,T+597,14,Gold,0,true);
 for(int I=0;I<4;++I){
  const float SupplyX=Start+134+I*183;
  const bool Over=SupplyLink(10+I,SupplyX,T+581,182,31);
  const int Count=I==3?Sheet.Bones:Sheet.Forage[I];
  Label(SupplyName(10+I,2),SupplyX+10,T+597,15,Over?Gold:Dim);
  Label(N(Count),SupplyX+170,T+597,16,Count?Ivory:Dim,2,true);
 }
 Label(N(Sheet.Coins)+TEXT(" silver"),EndX,T+597,16,Gold,2,true);
 for(int I=0;I<10;I++){
  const float A=Start+105*I;
  const bool Over=SupplyLink(I,A,T+615,105,51);
  const bool Missing=Needed[I]>Sheet.Cargo[I];
  const auto Tint=Missing?Ink("ff9480"):Needed[I]?Highlight:Dim;
  if(I)Line(A,T+615,A,T+665,Bronze);
  Label(Goods[I],A+52,T+627,15,Over?Gold:Tint,1);
  Label(N(Sheet.Cargo[I]),A+52,T+650,19,Needed[I]?Tint:Ivory,1,true);
 }
 if(!UseHint.IsEmpty())Label(UseHint,Folio,T+549,15,Gold);
 else if(JobId==15&&GuildReceipt.IsEmpty()){
  Label(TEXT("Gear chance     Field  ")+N(100/Harvest::FieldOdds)+TEXT("%      Elite  ")+N(100/Harvest::EliteOdds)+TEXT("%      Boss  100%      Wildlife  0%"),Folio,T+549,15,Gold,0,true);
 }
 else Label(GuildReceipt.IsEmpty()?TEXT("Select a supply below to see how to use it."):GuildReceipt,Folio,T+549,15,GuildReceipt.IsEmpty()?Dim:Gold,0,false,EndX-Folio);
}
