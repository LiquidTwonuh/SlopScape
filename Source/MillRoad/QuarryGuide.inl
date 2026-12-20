// The Slayer ledger reads the same rows as the kill reward. Quantities
// here are base yields, before the player's rank bonus shown underneath.
{
 constexpr int Sources=int(UE_ARRAY_COUNT(Road::Harvest::Rows));
 constexpr int PageCount=(Sources+Road::QuarryRows-1)/Road::QuarryRows;
 const int PageIndex=FMath::Clamp(QuarryPage,0,PageCount-1);
 Label(TEXT("Material drops"),Folio,T+344,19,Ivory,0,true);
 Btn(4055,TEXT("Previous"),EndX-228,T+328,85,32,false,14);
 Label(N(PageIndex+1)+TEXT(" / ")+N(PageCount),EndX-107,T+344,15,Gold,1,true);
 Btn(4054,TEXT("Next"),EndX-71,T+328,71,32,false,14);

 const float BaseX=Folio+173,ExtraX=Folio+399;
 Label(TEXT("Source"),Folio+16,T+373,14,Gold,0,true);
 Label(TEXT("Guaranteed base"),BaseX,T+373,14,Gold,0,true);
 Label(TEXT("Extra   ")+N(Harvest::ExtraChanceA)+TEXT("%   /   ")+N(Harvest::ExtraChanceB)+TEXT("%"),ExtraX,T+373,14,Gold,0,true);
 Line(Folio,T+383,EndX,T+383,Bronze);
 for(int Slot=0;Slot<Road::QuarryRows;++Slot){
  const int Index=PageIndex*Road::QuarryRows+Slot;
  if(Index>=Sources)break;
  const auto& Source=Road::Harvest::Rows[Index];
  const float Y0=T+396+24*Slot;
  if(!(Slot%2))Box(Folio,Y0-11,EndX-Folio,23,Fade(Deep,.55f));
  const int TradeId=SupplyTrade(Source.Primary);
  const auto Accent=TradeId<0?Gold:Ink(FieldGuide[TradeId].Color);
  Gem(Folio+7,Y0,3.5f,Accent,1.6f);
  Label(Source.Name,Folio+16,Y0,15,Ivory,0,true);
  auto YieldText=[&](int Id){
   const int Amount=Id==Source.Second?Source.SecondCount():Source.Count;
   return N(Amount)+TEXT(" ")+SupplyName(Id,Amount);
  };
  FString BaseYield=YieldText(Source.Primary);
  if(Source.Second>=0)BaseYield+=TEXT(" + ")+YieldText(Source.Second);
  if(Index>=int(Harvest::Kind::Corsair))BaseYield+=TEXT(" + region bonus");
  Label(BaseYield,BaseX,Y0,15,Ivory);
  FString Bonus;
  for(int Id:{Source.ExtraA,Source.ExtraB})if(Id>=0){
   if(!Bonus.IsEmpty())Bonus+=TEXT("   /   ");
   Bonus+=SupplyName(Id,1);
  }
  Label(Bonus.IsEmpty()?FString(TEXT("—")):Bonus,ExtraX,Y0,15,Dim);
 }
}
