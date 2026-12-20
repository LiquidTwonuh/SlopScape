// The same quote is used at the anvil and on commit. Looking at a piece
// should never change the selection, cost, or result of the next click.
{
 const auto Q=SmithQuote();
 const float BenchX=M-700,BenchY=VCenter-389;
 const float RackX=BenchX+50,SlateX=BenchX+853,EndX=BenchX+1350;
 const int RankNow=TradeLevel(Sheet.Trades[5]);
 const bool CanForge=Q.Count>0&&Q.Block.IsEmpty();
 const Col Copper=Ink("e7a057"),CoalBlue=Ink("151a20"),Warn=Ink("ff9b80");
 const Col Cold=Ink("6896af"),Steel=Ink("92d4f7");
 Panel(BenchX,BenchY,1400,778,true);
 // The hammer head, current rank and pack space stay visible at every tier.
 TradeIcon(5,RackX,BenchY+38,57,Copper);
 Label(TEXT("Smithing bench"),RackX+74,BenchY+54,31,Ivory,0,true,310);
 Label(Trial?TEXT("Trial equipment    /    Saving off"):TEXT("Forge in town or at a harbor"),RackX+75,BenchY+84,15,Gold);
 Label(TEXT("Smithing   ·   Rank ")+N(RankNow),BenchX+477,BenchY+55,17,Ivory,0,true);
 Label(RankNow==99?FString(TEXT("Mastered")):N(TradeGate(RankNow+1)-Sheet.Trades[5])+TEXT(" XP to next rank"),
       BenchX+824,BenchY+55,14,Dim,2,false,173);
 Meter(BenchX+477,BenchY+75,347,11,TradeProgress(Sheet.Trades[5]),Copper);
 Label(TEXT("Level ")+N(Sheet.Level),BenchX+908,BenchY+54,18,Ivory,0,true);
 Label(FString::Printf(TEXT("Pack   %d / %d"),Sheet.PackUsed(),Hero::PackSize),BenchX+908,BenchY+81,16,Dim,0,true);
 Btn(9744,TEXT("Back    Esc"),EndX-139,BenchY+43,139,44);

 // The amber edge signals a selection. Red gates never prevent browsing.
 auto Plate=[&](int Code,float A,float B,float Width,float Height,bool Chosen){
  const bool Over=Hot(Code,A,B,Width,Height);
  Box(A,B,Width,Height,Over?Ivory:Chosen?Copper:Ink("493f35"));
  Box(A+1,B+1,Width-2,Height-2,Chosen?Ink("483022"):Over?Ink("353335"):CoalBlue);
  if(Chosen)Line(A+2,B+Height-2,A+Width-2,B+Height-2,Gold,2);
  return Over;
 };
 for(int J=0;J<7;++J){
  const float A=RackX+187*J,B=BenchY+113;
  const bool Chosen=J==SmithTier;
  const bool Over=Plate(9700+J,A,B,178,68,Chosen);
  Gear Sample=Q.Pieces[0];Sample.Tier=J;
  ItemArt(Sample,A+29,B+34,22,Chosen?Gold:Bronze);
  Label(Tiers[J],A+60,B+15,17,Chosen||Over?Gold:Ivory,0,true,110);
  Label(FString::Printf(TEXT("Lv %d–%d"),Floors[J],Floors[J+1]-1),A+60,B+35,14,Sheet.Level<Floors[J]?Warn:Dim);
  Label(TEXT("Rank ")+N(ForgeRanks[J]),A+60,B+52,14,RankNow<ForgeRanks[J]?Warn:Dim);
 }
 auto Heading=[&](const TCHAR* Caption,float Offset,const FString& SideNote){
  Label(Caption,RackX,BenchY+Offset,17,Ivory,0,true);
  Label(SideNote,RackX+775,BenchY+Offset,15,Dim,2,false,530);
 };
 Heading(TEXT("Armor family"),207,(SmithMask&31)?TEXT("Applies to selected armor"):TEXT("Select armor pieces below to include them"));
 for(int J=0;J<3;++J){
  Gear Sample=Q.Pieces[2];Sample.Family=J;
  const float A=RackX+261*J,B=BenchY+223;
  const bool Chosen=J==SmithFamily;
  const bool Over=Plate(9710+J,A,B,253,52,Chosen);
  ItemArt(Sample,A+27,B+26,20,Chosen?Gold:Bronze);
  Label(Sample.FamilyName(),A+59,B+16,16,Chosen||Over?Gold:Ivory,0,true);
  Label(Sample.BaseTitle(),A+59,B+36,14,Dim,0,false,188);
 }
 Heading(TEXT("Weapon"),296,(SmithMask&32)?TEXT("Weapon included"):TEXT("Select the weapon slot below to include it"));
 for(int J=0;J<7;++J){
  Gear Sample=Q.Pieces[5];Sample.Style=J;
  const float A=RackX+112*J,B=BenchY+312;
  const bool Chosen=J==SmithStyle;
  const bool Over=Plate(9720+J,A,B,104,70,Chosen);
  ItemArt(Sample,A+52,B+25,19,Chosen?Gold:Bronze);
  Label(Styles[J],A+52,B+56,14,Chosen||Over?Gold:Ivory,1,true,98);
 }
 Heading(TEXT("Bonus per piece"),404,Q.Pieces[0].BonusText()+TEXT("    ·    No starting sigil"));
 for(int J=0;J<4;++J){
  const float A=RackX+196*J,B=BenchY+420;
  const bool Chosen=J+1==SmithAffix;
  const bool Over=Plate(9751+J,A,B,188,38,Chosen);
  Label(Affixes[J+1],A+94,B+18,16,Chosen||Over?Gold:Ivory,1,true,178);
 }
 Label(TEXT("Pieces to forge"),RackX,BenchY+489,18,Ivory,0,true);
 Label(N(Q.Count)+TEXT(" / 6"),RackX+169,BenchY+489,17,Gold,0,true);
 Btn(9740,TEXT("Armor only"),RackX+380,BenchY+472,134,34,SmithMask==31,15);
 Btn(9741,TEXT("Full kit"),RackX+522,BenchY+472,125,34,SmithMask==63,15);
 Btn(9742,TEXT("Clear"),RackX+655,BenchY+472,120,34,false,15);
 int Inspect=FMath::Clamp(SmithFocus,0,5);
 for(int J=0;J<6;++J){
  const float A=RackX+131*J,B=BenchY+515;
  const Gear& Piece=Q.Pieces[J];
  const bool Chosen=(SmithMask&(1<<J))!=0;
  const bool Over=Plate(9730+J,A,B,120,104,Chosen);
  if(Over)Inspect=J;
  ItemArt(Piece,A+60,B+31,24,Chosen?Gold:Cold);
  Box(A+7,B+8,15,15,Chosen?Gold:Bronze);
  Box(A+8,B+9,13,13,Deep);
  if(Chosen){
   Line(A+10,B+15,A+14,B+19,Gold,2);
   Line(A+14,B+19,A+20,B+11,Gold,2);
  }
  Label(Piece.TypeName(),A+60,B+69,15,Chosen||Over?Ivory:Dim,1,true,111);
  Label(N(Piece.Power)+(J==5?TEXT(" damage"):TEXT(" armor")),A+60,B+88,14,Chosen?Gold:Steel,1,true,111);
 }
 if(Trial){
  Label(TEXT("Materials"),RackX,BenchY+641,17,Ivory,0,true);
  Label(TEXT("Trial only   ·   Hero level stays the same"),RackX+540,BenchY+641,14,Dim,2,false,355);
  Btn(9755,TEXT("Stock & raise Smithing"),RackX+553,BenchY+625,222,30,false,15);
 }else Heading(TEXT("Materials"),642,TEXT("Total for the selected pieces"));
 int TileNum=0;
 for(int Id:{8,5,4}){
  const int Need=Q.Need[Id],HeldCount=Sheet.Stock(Id);
  const float A=RackX+261*TileNum++,B=BenchY+660;
  const Col Hue=HeldCount<Need?Warn:Need?Leaf:Dim;
  Box(A,B,253,68,Fade(Deep,.78f));
  SupplyArt(Id,A+34,B+34,24,Need?Bronze:Coal);
  Label(FString(MaterialName(Id,Need))+TEXT("   × ")+N(Need),A+71,B+21,17,Need?Ivory:Dim,0,true,167);
  FString Owned=N(HeldCount)+TEXT(" owned");
  if(HeldCount<Need)Owned+=TEXT("   ·   ")+N(Need-HeldCount)+TEXT(" short");
  Label(Owned,A+71,B+47,15,Hue,0,true,170);
 }

 // One inspected slot drives both comparison rows and the boss benchmark.
 const Gear& Proposal=Q.Pieces[Inspect];
 const Gear& Equipped=Sheet.Kit[Inspect];
 const int PowerDelta=Proposal.Power-Equipped.Power;
 const TCHAR* UnitName=Inspect==5?TEXT("damage"):TEXT("armor");
 const bool Included=(SmithMask&(1<<Inspect))!=0;
 Box(SlateX,BenchY+198,497,530,Fade(Deep,.85f));
 Line(SlateX,BenchY+198,EndX,BenchY+198,Bronze,2);
 Label(TEXT("Item comparison"),SlateX+19,BenchY+225,21,Ivory,0,true);
 Label(FString::Printf(TEXT("%+d %s"),PowerDelta,UnitName),EndX-18,BenchY+225,18,PowerDelta>0?Leaf:PowerDelta<0?Warn:Dim,2,true);
 auto CompareSlot=[&](const Gear& Piece,float Offset,bool NewPiece){
  const float A=SlateX+19,B=BenchY+Offset;
  const Col Tone=Ink(Palette[Piece.Quality]);
  ItemArt(Piece,A+39,B+47,38,Tone);
  Label(NewPiece?(Included?TEXT("TO FORGE"):TEXT("PREVIEW ONLY")):TEXT("EQUIPPED"),A+93,B+12,13,NewPiece?Gold:Dim,0,true);
  Label(FString(Grades[Piece.Quality])+TEXT("   ·   Lv ")+N(Piece.Level),EndX-18,B+12,14,Tone,2,true,193);
  GearTitle(Piece,A+93,B+42,364,17,18,Tone);
  FString StatsLine=N(Piece.Power)+TEXT(" ")+UnitName;
  if(Piece.Affix)StatsLine+=TEXT("   ·   ")+Piece.BonusText();
  Label(StatsLine,A+93,B+72,15,Ivory,0,true,365);
  if(!NewPiece){
   FString Effect;
   if(const auto* Named=Piece.Legend())Effect=Named->Short;
   if(Piece.Sigil){
    if(!Effect.IsEmpty())Effect+=TEXT("   ·   ");
    Effect+=FString(RuneNames[Piece.Sigil])+TEXT(" sigil");
   }
   if(!Effect.IsEmpty())Label(Effect,A+93,B+92,14,Gold,0,true,365);
  }
 };
 CompareSlot(Proposal,246,true);
 Line(SlateX+19,BenchY+336,EndX-19,BenchY+336,Fade(Bronze,.6f));
 CompareSlot(Equipped,345,false);
 const int BossMin=Q.BossPower[Inspect];
 const float RuleY=BenchY+457;
 Box(SlateX+16,RuleY,465,79,Ink("222328"));
 Line(SlateX+16,RuleY,SlateX+16,RuleY+79,Copper,2);
 Label(Inspect==5?TEXT("Temper once   +2"):TEXT("Line once   +2"),SlateX+32,RuleY+21,16,Steel,0,true);
 Label(N(Proposal.Power+2)+TEXT(" ")+UnitName,EndX-31,RuleY+21,16,Ivory,2,true);
 Label(TEXT("Boss drop minimum"),SlateX+32,RuleY+46,16,Gold,0,true);
 Label(N(BossMin)+TEXT(" ")+UnitName,EndX-31,RuleY+46,16,Gold,2,true);
 Label(FString(Tiers[SmithTier])+TEXT("    /    ")+Regions[SmithTier],SlateX+32,RuleY+65,13,Dim,0,false,429);

 const FString AmountText=Q.Count==1?FString(TEXT("1 piece")):N(Q.Count)+TEXT(" pieces");
 Label(AmountText+TEXT(" to pack"),SlateX+19,BenchY+565,18,Ivory,0,true);
 Label(TEXT("+")+N(Q.XP)+TEXT(" Smithing XP"),EndX-19,BenchY+565,17,Gold,2,true,255);
 const FString Readiness=Q.Block.IsEmpty()?TEXT("Hover to compare. Select any pieces to forge."):Q.Block;
 Label(Readiness,SlateX+19,BenchY+601,16,Q.Block.IsEmpty()||!Q.Count?Dim:Warn,0,true,459);
 if(!SmithNote.IsEmpty())Label(SmithNote,SlateX+19,BenchY+627,16,Q.Count?Gold:Leaf,0,true,459);
 else Label(FString::Printf(TEXT("Requires level %d    ·    Smithing rank %d"),Floors[SmithTier],Q.Gate),SlateX+19,BenchY+627,15,Dim,0,false,459);
 const float PressX=SlateX+19,PressY=BenchY+654;
 const bool Lit=CanForge&&Hot(9743,PressX,PressY,290,54);
 Box(PressX,PressY,290,54,CanForge?Gold:Bronze);
 Box(PressX+2,PressY+2,286,50,Lit?Ink("9e4c20"):CanForge?Ink("793818"):Coal);
 if(CanForge){
  Gem(PressX+22,PressY+27,6,Gold,2);
  Gem(PressX+268,PressY+27,6,Gold,2);
 }
 Label(Q.Count?TEXT("Forge ")+AmountText:FString(TEXT("Select pieces")),PressX+145,PressY+27,21,CanForge?Ivory:Dim,1,true,218);
 Btn(9745,TEXT("View pack"),EndX-171,PressY,152,54,!Q.Count&&!SmithNote.IsEmpty(),17);
}
