// Prayer can be opened directly from the tab or from its discipline tile.
const auto VowTint=Ink(VowColor[Sheet.Patron]);
const float Inner=Start+19,RightEdge=Spine-39;
Line(Spine,T+146,Spine,T+638,Bronze);
TradeIcon(9,Inner,T+154,72,Highlight);
Label(TEXT("Prayer"),Inner+91,T+179,29,Ivory,0,true);
Label(TEXT("Rank ")+N(RankNow)+TEXT("    /    ")+N(XPNow)+TEXT(" XP"),Inner+92,T+211,16,Gold,0,true);
Btn(4030,GuildPin==16?TEXT("Unpin"):TEXT("Pin to HUD"),RightEdge-102,T+172,102,37,GuildPin==16,15);
Meter(Inner,T+246,RightEdge-Inner,11,TradeProgress(XPNow),Highlight);
Label(RankNow==99?FString(TEXT("Mastered")):N(TradeGate(RankNow+1)-XPNow)+TEXT(" XP to rank ")+N(RankNow+1),Inner,T+277,15,Dim);
Label(TEXT("Train by burying bones or fighting under a vow."),Inner,T+304,15,Ivory);
Line(Inner,T+324,RightEdge,T+324,Bronze);
Label(TEXT("F A I T H"),Inner,T+349,15,Gold,0,true);
Label(N(Sheet.Faith)+TEXT("   /   100"),RightEdge,T+349,20,Sheet.Faith>0?Ivory:Ruby,2,true);
Meter(Inner,T+369,RightEdge-Inner,15,Sheet.Faith/100.f,VowTint);
Label(TEXT("Rest at an inn to restore all faith."),Inner,T+406,16,Dim);
Line(Inner,T+431,RightEdge,T+431,Bronze);
Label(TEXT("Relics    ")+N(Sheet.Cargo[7]),Inner,T+459,18,Ivory,0,true);
Line(Inner,T+511,RightEdge,T+511,Bronze);
const auto Burial=BurialFor(GuildBatch,Sheet.Faith,XPNow);
const bool CanBury=Burial.Useful&&Sheet.Bones>=Burial.Count&&!Flying&&!AtSea;
Label(TEXT("Bones    ")+N(Sheet.Bones),Inner,T+538,18,Ivory,0,true);
Btn(4053,Burial.Count==1?TEXT("Bury 1 bone"):TEXT("Bury 5 bones"),RightEdge-147,T+525,147,44,CanBury,16);
FString Benefit;
if(!Burial.Useful)Benefit=Burial.Faith||Burial.XP?TEXT("Choose a single burial"):TEXT("Mastered    /    Full faith");
else{
 if(Burial.Faith)Benefit=TEXT("+")+N(Burial.Faith)+TEXT(" faith");
 if(Burial.XP){
  if(!Benefit.IsEmpty())Benefit+=TEXT("   /   ");
  Benefit+=TEXT("+")+N(Burial.XP)+TEXT(" XP");
 }
}
Label(Benefit,Inner,T+562,15,CanBury?Gold:Dim);
Label(TEXT("Gathered from skeletons"),Inner,T+602,15,Dim);
Btn(4031,TEXT("Batch   × ")+N(Burial.Count),RightEdge-147,T+584,147,36,Burial.Count==5,15);
Label(TEXT("V O W S"),Folio,T+165,15,Gold,0,true);
Label(Sheet.Patron?FString(Blessings[Sheet.Patron])+TEXT(" active"):FString(TEXT("No active vow")),EndX-18,T+165,17,VowTint,2,true);
Label(TEXT("Invoke one vow at a time. Press its key again to pause it."),Folio,T+201,17,Ivory);
for(int I=0;I<int(UE_ARRAY_COUNT(WorkOrders));I++){
 const auto& Wk=WorkOrders[I];
 if(Wk.Op==GuildOp::Offer){
  Btn(4100+I,TEXT("Offer ")+N(Wk.Amount)+TEXT(" relic"),RightEdge-147,T+447,147,44,Sheet.Cargo[7]>0&&Sheet.Faith<100,16);
  const int Gift=FMath::Min(RelicFaith,100-Sheet.Faith);
  FString RewardText=Gift>0?TEXT("+")+N(Gift)+TEXT(" faith"):FString(TEXT("Faith full"));
  if(Gift>0&&RankNow<99)RewardText+=TEXT("   /   +")+N(FMath::Min(Wk.XP,TradeGate(99)-XPNow))+TEXT(" XP");
  Label(RewardText,Inner,T+483,15,Dim);
 }
 const int Id=VowId(Wk.Op);
 if(!Id)continue;
 const bool Active=Sheet.Patron==Id,Ready=RankNow>=Wk.Rank;
 const auto Tone=Ink(VowColor[Id]);
 const float A=Folio,B=T+233+(Id-1)*106,Width=EndX-18-A;
 const bool Over=Hot(4100+I,A,B,Width,95);
 Box(A,B,Width,95,Over?Gold:Active?Tone:Ink("584635"));
 Box(A+1,B+1,Width-2,93,Ink("17181a"));
 if(Active||Over)Box(A+1,B+1,Width-2,93,Fade(Tone,Over?.17f:.09f));
 Line(A+1,B+4,A+1,B+91,Ready?Tone:Bronze,3);
 Box(A+21,B+27,93,41,Ready?Tone:Bronze);
 Box(A+22,B+28,91,39,Deep);
 const FString ShortcutLabel=KeyText(11+Id);
 Label(ShortcutLabel,A+67,B+47,ShortcutLabel.Len()>8?13:17,Ready?Ivory:Dim,1,true);
 Label(Wk.Name,A+135,B+30,23,Ready?Tone:Dim,0,true);
 Label(Wk.Effect,A+135,B+65,16,Ready?Ivory:Dim);
 const FString State=!Ready?TEXT("Rank ")+N(Wk.Rank):Active?TEXT("Pause"):Sheet.Faith?TEXT("Invoke"):TEXT("No faith");
 Label(State,A+Width-19,B+31,15,Active?Tone:Dim,2,true);
}
Btn(8055,TEXT("Change prayer keys"),Folio,T+571,EndX-18-Folio,46,false,18);
Line(Inner,T+642,EndX-18,T+642,Bronze);
Label(GuildReceipt.IsEmpty()?TEXT("Higher Prayer ranks slow faith loss. Mercy drains at combat speed even when safe."):GuildReceipt,M,T+666,15,GuildReceipt.IsEmpty()?Dim:Gold,1);
