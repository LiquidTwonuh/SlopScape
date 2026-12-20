if(FParse::Param(FCommandLine::Get(),TEXT("AnvilProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Valid,const TCHAR* Why){
  if(!Valid){++Errors;ROAD_LOG(Error,TEXT("ROAD anvil failed %d %s"),Frame,Why);}
 };
 if(Frame==5){
  TrialBuild(1,2);Sandbox.Freeze=true;LoadKeys(true);
  {
   TGuardValue<int> RoundTripFrame(Frame,1290);
   TGuardValue<bool> RealSlot(Trial,false);
   TGuardValue<Hero> Clean(Sheet,Hero());
   Sheet.Level=18;Sheet.Trades[5]=TradeGate(3);
   const int Town=Sites.IndexOfByPredicate([](const auto& Place){return Place.Kind==1;});
   if(!Sites.IsValidIndex(Town)){Check(false,TEXT("town"));FPlatformMisc::RequestExit(false);return;}
   Units[0].Body->SetActorLocation(Sites[Town].At+Up*97);
   Sheet.Items.Reset();Sheet.Cargo[8]=4;Sheet.Cargo[5]=2;Sheet.Cargo[4]=3;
   SetPage(Guild);Button(4005);Button(9699);Button(9711);Button(9722);Button(9732);
   Check(SmithTier==1&&SmithMask==36&&SmithQuote().Block.IsEmpty(),TEXT("level 18 Iron chest & staff"));
   Button(9743);Sheet=Hero();Save(true);
   Check(Sheet.Items.Num()==2&&Sheet.Items[0].Smithed&&Sheet.Items[0].Family==1&&Sheet.Items[0].Power==14&&
         Sheet.Items[1].Smithed&&Sheet.Items[1].Slot==5&&Sheet.Items[1].Style==2&&
         Sheet.Trades[5]==TradeGate(3)+150&&!Sheet.Cargo[8],TEXT("saved order and supplies"));
   if(Sheet.Items.Num()==2){
    Sheet.Kit[2]=Sheet.Items[0];Sheet.Items.RemoveAt(0);
    Sheet.Kit[2].Power+=2;Sheet.Kit[2].Sigil=3;
    Save(false);Sheet=Hero();Save(true);
    Check(Sheet.Kit[2].Smithed&&Sheet.Kit[2].Power==16&&!Sheet.Kit[2].CanImprove(99)&&
          Sheet.Kit[2].Sigil==3&&Sheet.Items.Num()==1&&Sheet.Items[0].CanImprove(99),TEXT("worn lining after reload"));
   }
  }
  SetPage(Play);Move(0,-5.8f,0);ToastTime=0;Zoom=225;Pitch=-14;
  Video.LootNames=2;Video.ShowMaterials=1;Video.LootFloor=0;
  const V Here=Units[0].Feet()+Front*115;
  for(int I=0;I<7;I++)DropSupply(I,3,Here);
  DropGear(31,Here,true);
  DropSupply(13,4,Here);
  Workshop Staff;Staff.Rarity=3;Staff.Level=28;Staff.Affix=1;Staff.Sigil=3;
  DropGear(28,Here,true);Loot.Last().Item=Staff.MakeGear(5,2,2);DressDrop(Loot.Last());
  FocusDrop=-1;
  const GroundPile Close(*this);
  Check(Close.Count==10&&Close.Rows.Num()==3&&Close.Rows[0]==9&&Close.Rows[1]==8&&
        Close.Height()<=131&&Close.Width<=270,TEXT("ten drops condensed at max zoom"));
  for(int J=0;J<10;++J){
   const GroundPile Stack(*this);
   DispatchKey(EKeys::MouseScrollDown,43);
   Check(Stack.Rows.Num()>1&&Stack.Rows[1]==PickupIndex()&&Zoom==225,TEXT("wheel matches preview and wraps"));
  }
  Video.ShowMaterials=0;const GroundPile Filtered(*this);
  Check(Filtered.Count==2&&Filtered.Rows.Num()==2&&Filtered.Rows[0]==9&&Filtered.Rows[1]==7,TEXT("filtered rows"));
  Video.LootNames=0;Check(GroundPile(*this).Rows.Num()==1,TEXT("only interaction prompt when off"));
  Video.ShowMaterials=1;Video.LootNames=2;
 }
 if(Frame==18)DispatchKey(EKeys::MouseScrollDown,43);
 if(Frame==27){Zoom=486;Snap=true;}
 if(Frame==38){Zoom=790;Snap=true;}
 if(Frame==15||Frame==24||Frame==35||Frame==48)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Anvil-%03d.png"),Frame)),false,false);
 if(Frame==51){
  const GroundPile Wide(*this);
  Check(Wide.Selected&&Wide.Rows.Num()>=3&&Wide.Rows.Num()<=5&&Wide.Height()<=203,TEXT("bounded expanded pile"));
  Use();Check(Sheet.Bones==4&&Loot.Num()==9,TEXT("picked highlighted bones"));
  ROAD_LOG(Display,TEXT("ROAD anvil complete failures=%d"),Errors);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
