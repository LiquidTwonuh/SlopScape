// -RoadProof -NamesProof. Exercise the actual save archive, pickup order,
// equipment swap, rune bench and item forge using a disposable character.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("NamesProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Valid,const TCHAR* Reason){
  if(!Valid&&++Errors<12)ROAD_LOG(Error,TEXT("ROAD names failed frame=%d %s"),Frame,Reason);
 };
 auto Piece=[](int Slot,int Family,int Tier,int Grade,int Affix,int Sigil,int Style=0){
  Gear G;
  G.Slot=Slot;G.Family=Family;G.Tier=Tier;G.Quality=Grade;
  G.Affix=Affix;G.Sigil=Sigil;G.Style=Style;G.Level=Floors[Tier]+4;
  G.Power=(Slot==5?G.Level+3:1+G.Level/3)+2*Grade;
  return G;
 };
 auto InspectHead=[&](){
  int ViewW,ViewH;PC->GetViewportSize(ViewW,ViewH);
  const float Scale=FMath::Min(ViewW/1600.f,ViewH/900.f);
  Cursor={ViewW*.5-618*Scale,ViewH*.5-199*Scale};
 };
 auto CheckLook=[&](int Expected){
  const int Model=Expected?49+Expected:Sheet.Kit[0].Tier;
  auto* Head=Units[0].Mesh[3];
  Check(ArmorLook(0)==Expected&&Head&&Head->GetStaticMesh()&&
        Head->GetStaticMesh()==Host->Parts.FindRef(Model*32+3).Get(),TEXT("equipped head mesh"));
 };
 if(Frame==5){
  int Cases=0;
  FString Longest;
  // Armor style on older items was arbitrary. Vary it independently from
  // the worn family. Every combination in the item forge must be readable.
  for(int Slot=0;Slot<6;++Slot)for(int Family=0;Family<(Slot==5?1:3);++Family)
  for(int Tier=0;Tier<7;++Tier)for(int Style=0;Style<7;++Style)
  for(int Grade=0;Grade<4;++Grade)for(int Sigil=0;Sigil<7;++Sigil){
   TSet<FString> Titles;
   for(int Affix=0;Affix<5;++Affix){
    Gear G=Piece(Slot,Family,Tier,Grade,Affix,Sigil,Style);
    const FString Base=G.BaseTitle(),Title=G.Title();
    Check(!Base.IsEmpty()&&(Grade==3||Title.Contains(Base))&&Title==G.Title()&&!Title.Contains(TEXT("  ")),TEXT("stable title"));
    Check(G.Look()==(Family?1+Tier+7*(Family-1):0),TEXT("look mapping"));
    if(Grade==3)Check(G.Legend()&&Title==G.Legend()->Name&&Title!=Base,TEXT("authored legendary"));
    else if(!Sigil&&!Affix)Check(Title==Base,TEXT("no invented modifier"));
    else if(Sigil)Check(Title.StartsWith(FString(RuneNames[Sigil])+TEXT(" ")),TEXT("signature"));
    if(Slot<5){G.Style=0;Check(G.Title()==Title,TEXT("armor independent of weapon style"));}
    if(Title.Len()>Longest.Len())Longest=Title;
    Titles.Add(Title);++Cases;
   }
   Check(Titles.Num()==(Grade==3?1:5),TEXT("distinct affix names"));
  }
  ROAD_LOG(Display,TEXT("ROAD names matrix=%d longest=%s"),Cases,*Longest);
  const TCHAR* Cues[][4]={
   {TEXT("Keen "),TEXT(" of Reprise"),TEXT("Swift "),TEXT("Leeching ")},
   {TEXT(" of Precision"),TEXT(" of Borrowed Time"),TEXT(" of Haste"),TEXT(" of the Vampire")},
   {TEXT(" of Precision"),TEXT(" of Reprise"),TEXT(" of Haste"),TEXT(" of Thirst")}
  };
  for(int Q=0;Q<3;++Q)for(int A=1;A<=4;++A)
   Check(Piece(0,0,0,Q,A,0).Title().Contains(Cues[Q][A-1]),TEXT("bonus meaning"));
  Check(Piece(0,1,0,0,0,0).BaseTitle()==TEXT("Apprentice Hat"),TEXT("mage"));
  Check(Piece(0,2,0,0,0,0).BaseTitle()==TEXT("Copper Hood"),TEXT("ranger"));
  {
   // Save() only accepts the frame reserved by the silent round-trip test.
   TGuardValue<int> RoundTripFrame(Frame,1290);
   TGuardValue<Hero> OriginalHero(Sheet,Hero());
   for(int I=0;I<6;++I)Sheet.Kit[I]=Piece(I,I<5?I%3:0,I,2,I%4+1,I+1,4);
   Sheet.Items.Reset();
   for(int I=0;I<Hero::PackSize;++I)Sheet.Items.Add(Piece(I%5,I%3,I%7,I%4,I%5,I%7,I%7));
   const Hero Before=Sheet;
   Save(false);Sheet=Hero();Save(true);
   auto Same=[](const Gear& A,const Gear& B){
    return A.Title()==B.Title()&&A.Family==B.Family&&A.Slot==B.Slot&&A.Style==B.Style&&
     A.Tier==B.Tier&&A.Quality==B.Quality&&A.Level==B.Level&&A.Power==B.Power&&A.Affix==B.Affix&&A.Sigil==B.Sigil;
   };
   Check(Sheet.Items.Num()==Hero::PackSize,TEXT("full pack load"));
   for(int I=0;I<6;++I)Check(Same(Sheet.Kit[I],Before.Kit[I]),TEXT("worn title round trip"));
   for(int I=0;I<Hero::PackSize;++I)Check(Sheet.Items.IsValidIndex(I)&&Same(Sheet.Items[I],Before.Items[I]),TEXT("pack title round trip"));
  }
  // Exercise the same gear generator as field kills, hunt rewards and chests.
  // Weapon style may change type, but cannot change rarity, power, or slot.
  {
   TSet<FString> Bases;
   for(int Tier=0;Tier<7;Tier++){
    for(int Slot=0;Slot<=5;Slot++){
     for(int J=0;J<(Slot==5?7:3);J++){
      const auto G=Piece(Slot,Slot==5?0:J,Tier,0,0,0,Slot==5?J:0);
      Bases.Add(G.BaseTitle());
      if(G.Look()){
       Check(Host->LookArt!=nullptr,TEXT("wardrobe icon sheet"));
       const int PartIndex[]={3,4,0,5,12};
       Check(Host->Parts.FindRef((49+G.Look())*32+PartIndex[Slot])!=nullptr,TEXT("armor model present"));
      }
     }
    }
   }
   Check(Bases.Num()==154,TEXT("distinct armor and weapon bases"));
   constexpr int Expected[]={0,0,1,2,2,0,1};
   constexpr int Trials=70000;
   for(int Style=0;Style<7;++Style){
    FRandomStream Dice(294+Style),Control(294+Style);
    int Weapon[7]={},Armor[3]={},Weapons=0;
    bool Stable=true,Valid=true;
    for(int I=0;I<Trials;++I){
     const int L=1+I%99;
     const auto G=Gear::Roll(L,false,-1,Style,Dice);
     const auto Other=Gear::Roll(L,false,-1,(Style+1)%7,Control);
     Stable&=G.Power==Other.Power&&G.Quality==Other.Quality&&G.Slot==Other.Slot&&G.Affix==Other.Affix&&G.Sigil==Other.Sigil;
     Valid&=G.Tier==RegionAt(L)&&G.Level==L&&G.Affix>=1&&G.Affix<=4&&((G.Quality>=2)==(G.Sigil>0));
     if(G.Slot==5){Weapon[G.Style]++;Weapons++;Valid&=G.Family==0;}
     else Armor[G.Family]++;
    }
    auto Near=[](int Count,int Total,double Chance){return Total>0&&FMath::Abs(double(Count)/Total-Chance)<.015;};
    Check(Stable&&Valid,TEXT("unchanged slot and bonus rolls"));
    Check(Near(Weapons,Trials,2./7.),TEXT("weapon vs armor weighting"));
    for(int I=0;I<7;I++)Check(Near(Weapon[I],Weapons,I==Style?.52:.08),TEXT("weapon weights"));
    for(int I=0;I<3;I++)Check(Near(Armor[I],Trials-Weapons,I==Expected[Style]?.50:.25),TEXT("armor weights"));
    ROAD_LOG(Display,TEXT("ROAD names style=%d weapons=%d/%d family=%d armor=%d/%d"),Style,Weapon[Style],Weapons,Expected[Style],Armor[Expected[Style]],Trials-Weapons);
   }
  }
  LoadKeys(true);TrialBuild(0,2);Sandbox.Freeze=true;Video.LootNames=2;
  Move(0,-5.8f,0);Pitch=-11;Zoom=485;ToastTime=0;
 }
 if(Frame==14){
  auto Place=[&](Gear G,float Ahead,float Side){
   DropGear(G.Level,Ground(Units[0].Feet()+Front*Ahead+Right*Side),false);
   Loot.Last().Item=G;
  };
  Place(Piece(1,2,4,1,2,4),586,214);
  Place(Piece(0,1,0,2,2,3),546,212);
  Place(Piece(0,2,0,2,3,5),507,208);
  Place(Piece(0,0,0,0,4,0),205,120);
  Place(Piece(0,0,0,0,1,0),195,124);
 }
 if(Frame==35||Frame==45){
  const FString Expected=Frame==35?TEXT("Keen Copper Helm"):TEXT("Leeching Copper Helm");
  const int Count=Sheet.Items.Num();
  Use();
  Check(Sheet.Items.Num()==Count+1&&Sheet.Items.Last().Title()==Expected&&Message==Expected,TEXT("pickup and notification"));
 }
 if(Frame==47){
  SetPage(Bag);Button(200+Sheet.Items.Num()-2);Button(250);Button(200+Sheet.Items.Num()-1);InspectHead();
  Check(Sheet.Kit[0].Title()==TEXT("Keen Copper Helm"),TEXT("equipped helm"));
 }
 if(Frame==61){
  Cursor={-1,-1};GuildReset();SetPage(Guild);Button(4012);
  Sheet.Trades[12]=TradeGate(5);Sheet.Cargo[7]=20;Sheet.Cargo[8]=20;
  GuildSlot=0;GuildRune=4;
  for(auto Op:{GuildOp::Etch,GuildOp::Engrave})
   for(int J=0;J<int(UE_ARRAY_COUNT(WorkOrders));++J)if(WorkOrders[J].Op==Op)Button(4100+J);
  Check(Sheet.Kit[0].Title()==TEXT("Nightstride Copper Helm of Reprise"),TEXT("reforge and inscription"));
  SetPage(Lab);Button(1502);Button(1551);Button(1782);Button(1544);
  Button(1522);Button(1561);Button(1572);Button(1584);Button(1675);
  Button(1630);SetPage(Bag);
 }
 if(Frame==68){
  SetPage(Lab);Button(1502);Button(1544);Button(1675);
  Check(Sandbox.MakeGear(Sandbox.Slot,TrialTier,TrialStyle).Title()==Sheet.Items.Last().Title(),TEXT("preview matches item"));
 }
 if(Frame==75){
  Button(1550);Button(1781);Button(1632);CheckLook(5);
  Button(1782);Button(1562);Button(1573);Button(1585);Button(1630);
  Check(Sheet.Items.Last().Family==2&&LabNote.Contains(Sheet.Items.Last().Title()),TEXT("forge result"));
  SetPage(Bag);InspectHead();
 }
 if(Frame==95){
  Button(250);CheckLook(12);
  const auto Worn=Sheet.Kit[0].Title();
  Button(7000);Button(7001);Button(7010);CheckLook(1);
  Check(Sheet.Kit[0].Title()==Worn&&Sheet.Kit[0].Family==2,TEXT("wardrobe leaves gear intact"));
  Button(7003);CheckLook(12);Button(7000);
  SetPage(Lab);Button(1502);Button(1550);Button(1782);Button(1544);Button(1524);Button(1632);
  SetPage(Bag);InspectHead();CheckLook(12);
 }
 if(Frame==114){
  Cursor={-1,-1};SetPage(Play);
  // Collect the remaining stack before the gameplay camera capture.
  for(auto& GroundItem:Loot)GroundItem.At=Units[0].Feet();
  for(int I=0;I<3;++I)Use();
  Check(!Loot.Num(),TEXT("remaining gear collected"));ToastTime=0;
  Move(0,-5.8f,0);Units[0].Yaw=180;
 }
 if(Frame==32||Frame==42||Frame==57||Frame==66||Frame==72||Frame==91||Frame==110||Frame==126)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Names-%03d.png"),Frame)),false,false);
 if(Frame==131){
  ROAD_LOG(Display,TEXT("ROAD names complete failures=%d"),Errors);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
