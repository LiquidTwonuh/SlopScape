// -RoadProof -SmithyProof. Keep the expected costs and powers independent
// of production quotes so a wrong price cannot pass by agreeing with itself.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("SmithyProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Valid,const TCHAR* Why){
  if(!Valid&&++Errors<=30)
   ROAD_LOG(Error,TEXT("ROAD smith failed %d tier=%d mask=%d %s"),Frame,SmithTier,SmithMask,Why);
 };
 constexpr int Ranks[]={1,3,5,7,9,12,15};
 constexpr int ArmorPower[]={5,14,20,26,32,38,44};
 constexpr int WeaponPower[]={7,25,39,54,71,88,104};
 auto ClickSmith=[&](int Id){
  // Resolve a visible button from the preceding HUD draw. Do not call the
  // action directly as a fallback if the player has no way to reach it.
  for(int I=Buttons.Num()-1;I>=0;--I)if(Buttons[I].Code==Id){
   Cursor=Buttons[I].Bounds.GetCenter();
   Input(EKeys::LeftMouseButton,IE_Pressed,1);
   Input(EKeys::LeftMouseButton,IE_Released,0);
   Cursor={-1,-1};return;
  }
  Check(false,TEXT("missing on-screen button"));
  ROAD_LOG(Error,TEXT("ROAD smith missing control %d"),Id);
 };
 auto UseOrder=[&](GuildOp Op){
  for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));++I)if(WorkOrders[I].Op==Op){
   Button(4000+WorkOrders[I].Job);Button(4100+I);return;
  }
  Check(false,TEXT("missing work order"));
 };
 auto Town=[&](int Role){
  TradeSite=Sites.IndexOfByPredicate([](const auto& Place){return Place.Kind==1;});
  if(!Sites.IsValidIndex(TradeSite)){Check(false,TEXT("missing settlement"));return;}
  Units[0].Body->SetActorLocation(Sites[TradeSite].At+Up*96,false,nullptr,ETeleportType::TeleportPhysics);
  SetPage(Market);Shop=Role;MerchPage=0;Invoice.Empty();
 };
 auto Price=[&](int T,int Mask){
  const auto Q=SmithQuote();
  int Cost[Hero::MaterialTypes]={},Pieces=0;
  for(int Slot=0;Slot<6;++Slot)if(Mask&(1<<Slot)){
   ++Pieces;
   Cost[8]+=1+(Slot==2||Slot==5)+T/2;
   Cost[5]+=1+T/3;
   Cost[4]+=1+(Slot==2)+T/3;
   const auto& G=Q.Pieces[Slot];
   const int Base=Slot==5?WeaponPower[T]:ArmorPower[T];
   Check(G.Slot==Slot&&G.Tier==T&&G.Power==Base&&G.Smithed&&G.Quality==1&&
         G.Affix==SmithAffix&&!G.Sigil&&!G.Legend(),TEXT("preview identity or stat"));
   Check(Slot==5?G.Style==SmithStyle:G.Family==SmithFamily,TEXT("wrong wardrobe or weapon"));
   Check(Q.BossPower[Slot]==Base+3,TEXT("boss floor preview"));
  }
  Check(Q.Count==Pieces&&Q.Gate==Ranks[T]&&Q.XP==Pieces*(55+20*T),TEXT("rank, batch count or XP"));
  for(int I=0;I<Hero::MaterialTypes;++I)Check(Q.Need[I]==Cost[I],TEXT("recipe cost"));
 };
 auto Reject=[&](const TCHAR* Why){
  const Hero Before=Sheet;
  Check(!SmithQuote().Block.IsEmpty(),Why);
  Button(9743);
  bool Same=Before.Items.Num()==Sheet.Items.Num()&&Before.Trades[5]==Sheet.Trades[5]&&Before.Coins==Sheet.Coins;
  for(int I=0;I<Hero::MaterialTypes;++I)Same&=Before.Stock(I)==Sheet.Stock(I);
  Check(Same,Why);
 };
 if(Frame==5){
  TrialBuild(6,2);Sandbox.Freeze=true;ToastTime=0;Sheet.Items.Reset();
  GuildReset();SetPage(Guild);Button(4005);Button(9699);
  Check(Menu==Smithy&&SmithMask==(1<<5),TEXT("trade journal entry and default selection"));
  Button(9706);Button(9741);
  Sheet.Level=1;Button(9755);
  Check(Sheet.Level==1&&TradeLevel(Sheet.Trades[5])==15&&!SmithQuote().Block.IsEmpty(),
        TEXT("trial supplies cannot bypass hero level"));
  Sheet.Level=Floors[6];
  Check(SmithQuote().Block.IsEmpty(),TEXT("stock missing trial supplies"));
  const int Funded=Sheet.PackUsed();
  Button(9755);
  Check(Sheet.PackUsed()==Funded,TEXT("stocking a funded trial consumed space"));
  for(int I=0;I<Hero::MaterialTypes;++I)Sheet.Stock(I)=60;
  FRandomStream Dice(63419);
  for(int T=0;T<7;++T){
   Sheet.Level=Floors[T];Sheet.Trades[5]=TradeGate(Ranks[T]);
   Button(9700+T);Button(9741);
   Check(SmithTier==T&&SmithMask==63&&SmithQuote().Block.IsEmpty(),TEXT("exact tier boundary"));
   if(T){
    --Sheet.Level;Reject(TEXT("hero level gate"));++Sheet.Level;
    --Sheet.Trades[5];Reject(TEXT("Smithing rank gate"));++Sheet.Trades[5];
   }
   for(int Family=0;Family<3;++Family)for(int Style=0;Style<7;++Style){
    SmithFamily=Family;SmithStyle=Style;SmithAffix=1+(Style+Family)%4;
    Price(T,63);
   }
   Button(9740);Check(SmithMask==31,TEXT("armor preset"));Price(T,31);
   Button(9742);Check(SmithMask==0,TEXT("clear selection"));Reject(TEXT("empty order"));
   for(int Slot=0;Slot<6;++Slot){
    Button(9730+Slot);
    Check(SmithMask==(1<<Slot)&&SmithFocus==Slot,TEXT("toggle and focus"));Price(T,1<<Slot);
    Button(9730+Slot);
   }
   // Exercise both the 21 authored hunts and bosses without a hunt ID.
   // Non-boss treasure shares Rare=true, but must retain its original rolls.
   int Seen=0;
   for(int J=0;J<640;++J){
    const int Hunt=J%4==3?-1:3*T+J%4;
    const Gear G=Gear::Roll(Floors[T],Hunt>=0,Hunt,J%7,Dice,Hunt<0);
    Seen|=1<<G.Slot;
    Check(!G.Smithed&&G.Quality>=2&&G.Power>=(G.Slot==5?WeaponPower[T]:ArmorPower[T])+3+int(G.Quality==3),
          TEXT("rolled boss floor"));
    const Gear Cache=Gear::Roll(Floors[T],true,-1,J%7,Dice);
    Check(!Cache.Smithed&&Cache.Power==(Cache.Slot==5?3+Floors[T]:1+Floors[T]/3)+2*Cache.Quality,
          TEXT("boss change leaked into cache"));
   }
   Check(Seen==63,TEXT("boss roll coverage"));
   // The field path has to forward the boss marker even when Hunt is absent.
   if(Units.Num()>1){
    Unit Boss=Units[1];Boss.Type=3;Boss.Hunt=Boss.ModelId=Boss.SiteId=-1;Boss.Level=Floors[T];
    const int Drops=Loot.Num();
    GuildLoot(Boss);
    Check(Loot.Num()>Drops&&!Loot.Last().Material(),TEXT("guaranteed boss equipment"));
    if(Loot.Num()>Drops){
     const Gear& G=Loot.Last().Item;
     Check(G.Tier==T&&G.Power>=(G.Slot==5?WeaponPower[T]:ArmorPower[T])+3,TEXT("field boss floor"));
    }
   }else Check(false,TEXT("missing trial enemy"));
  }
  Button(9706);Button(9741);Sheet.Coins=0;
  const auto Full=SmithQuote();
  for(int I=0;I<Hero::MaterialTypes;++I)Sheet.Stock(I)=Full.Need[I];
  for(int I:{4,5,8}){
   --Sheet.Stock(I);Reject(TEXT("short by one ingredient"));++Sheet.Stock(I);
  }
  {
   TGuardValue<bool> Normal(Trial,false);
   const V Home=Units[0].Body->GetActorLocation();
   Units[0].Body->SetActorLocation(V(225000,220000,5000));
   Reject(TEXT("field preview must not forge"));
   --Sheet.Cargo[8];Button(9755);
   Check(Sheet.Cargo[8]==Full.Need[8]-1,TEXT("trial grant leaked into normal play"));
   ++Sheet.Cargo[8];
   for(int Kind:{1,6}){
    int SiteIndex=Sites.IndexOfByPredicate([&](const auto& Place){return Place.Kind==Kind;});
    if(!Sites.IsValidIndex(SiteIndex)){Check(false,TEXT("missing town or harbor"));continue;}
    Units[0].Body->SetActorLocation(Sites[SiteIndex].At+Up*96);
    Check(SmithQuote().Block.IsEmpty(),TEXT("normal town or harbor eligibility"));
   }
   Units[0].Body->SetActorLocation(Home);
  }
  Sheet.Items.SetNum(95);Reject(TEXT("would overflow by one slot"));
  Sheet.Items.Pop();
  const int Before=Sheet.Trades[5];
  Check(Sheet.PackUsed()==97&&SmithQuote().Block.IsEmpty(),TEXT("ingredients free three slots"));
  Button(9743);
  Check(Sheet.PackUsed()==100&&Sheet.Items.Num()==100&&Sheet.Trades[5]==Before+1050&&Sheet.Coins==0,
        TEXT("exact full-pack set"));
  for(int I=0;I<Hero::MaterialTypes;++I)Check(Sheet.Stock(I)==0,TEXT("batch debit"));
  Reject(TEXT("repeat click on consumed order"));
  Button(9742);Button(9731);Button(9735);Button(9755);
  Check(Sheet.PackUsed()==100&&Sheet.Cargo[8]==0,TEXT("full test pack must not receive partial supplies"));
  Sheet.Items.SetNum(97);Button(9755);
  Check(Sheet.PackUsed()==100&&SmithQuote().Block.IsEmpty(),TEXT("net space in a full pack"));
  Button(9743);
  Check(Sheet.Items.Num()==99&&Sheet.Items[97].Slot==1&&Sheet.Items[98].Slot==5&&Sheet.PackUsed()==99,
        TEXT("only selected pieces issued"));
  ROAD_LOG(Display,TEXT("ROAD smith verified 7 tiers, 147 set quotes, 4480 boss and 4480 cache rolls"));
 }
 if(Frame==8){
  TrialBuild(4,2);Sandbox.Freeze=true;ToastTime=0;Sheet.Items.Reset();
  Sheet.Coins=117;Sheet.Trades[5]=TradeGate(10);
  Sheet.Cargo[8]=39;Sheet.Cargo[5]=31;Sheet.Cargo[4]=26;
  GuildReset();SetPage(Guild);Button(4005);
 }
 if(Frame==14)ClickSmith(9699);
 if(Frame==16){
  Check(Menu==Smithy,TEXT("journal button route"));
  Button(9706);Button(9741);
  Check(!SmithQuote().Block.IsEmpty(),TEXT("locked Dragon visible"));
 }
 if(Frame==23){
  Button(9704);Button(9722);Button(9711);Button(9752);Button(9742);
  Button(9730);Button(9732);Button(9735);
  Check(SmithTier==4&&SmithFamily==1&&SmithStyle==2&&SmithAffix==2&&SmithMask==37,TEXT("custom mage selection"));
  Price(4,37);
 }
 if(Frame==30)ClickSmith(9741);
 if(Frame==33){Check(SmithMask==63,TEXT("visible full set action"));Price(4,63);}
 if(Frame==38)ClickSmith(9743);
 if(Frame==39){
  Check(Sheet.Items.Num()==6&&Sheet.Coins==117&&Sheet.Trades[5]==TradeGate(10)+810&&
        Sheet.Cargo[8]==19&&Sheet.Cargo[5]==19&&Sheet.Cargo[4]==13,TEXT("crafted batch and wallet"));
 }
 if(Frame==45)ClickSmith(9745);
 if(Frame==46)Check(Menu==Bag,TEXT("view backpack"));
 if(Frame==52){
  for(int I=0;I<6&&Sheet.Items.IsValidIndex(I);++I){Button(200+I);Button(250);}
  for(int Slot=0;Slot<6;++Slot){
   const Gear& Piece=Sheet.Kit[Slot];
   Check(Piece.Smithed&&Piece.Affix==2&&Piece.Quality==1&&!Piece.Sigil&&Piece.Tier==4&&
         (Slot==5?Piece.Style==2:Piece.Family==1),TEXT("crafted piece equip"));
  }
  Check(FMath::IsNearlyEqual(Sheet.Mod(2),.028f*6,.00001f),TEXT("equipped cooldown bonus"));
  Town(1);
 }
 if(Frame==58)ClickSmith(9699);
 if(Frame==60){
  Check(Menu==Smithy,TEXT("blacksmith entry"));Button(9744);
  Check(Menu==Market&&Shop==1,TEXT("back to blacksmith"));
  Town(0);
 }
 if(Frame==62)ClickSmith(1341); // Workshop tab at the exchange
 if(Frame==66)ClickSmith(9699);
 if(Frame==68){
  Check(Menu==Smithy,TEXT("exchange entry"));Button(9744);
  Check(Menu==Market&&!Shop&&MerchPage==1,TEXT("back to exchange"));
  Barter(33);
  Check(Sheet.Kit[5].Power==73&&Sheet.Cargo[8]==18&&Sheet.Cargo[5]==17,TEXT("one weapon temper"));
  Barter(33);SetPage(Guild);UseOrder(GuildOp::Temper);
  Check(Sheet.Kit[5].Power==73&&Sheet.Cargo[8]==18&&Sheet.Cargo[5]==17,TEXT("no cross-route temper bypass"));
  Sheet.Cargo[9]=8;Sheet.Trades[6]=TradeGate(5);
  for(int I=0;I<6;++I)UseOrder(GuildOp::Stitch);
  for(int Slot=0;Slot<5;++Slot)Check(Sheet.Kit[Slot].Power==34,TEXT("each armor upgrade capped"));
  Check(Sheet.Cargo[4]==3&&Sheet.Cargo[9]==3,TEXT("no charges after upgrade cap"));
  ROAD_LOG(Display,TEXT("ROAD smith complete failures=%d"),Errors);
  FPlatformMisc::RequestExit(false);
 }
 if(Frame==12||Frame==21||Frame==28||Frame==36||Frame==43||Frame==50||Frame==56||Frame==64)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Smithy-%03d.png"),Frame)),false,false);
 return;
}
