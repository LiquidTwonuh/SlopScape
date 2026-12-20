// Bottom right, clear of the orbs, reticle, XP totals and quest tracker.
// Loot labels set to All adds a short use hint in the trade's own color.
if(Video.LootNames&&!CampActive())for(const auto& Entry:SupplyRows){
 if(Entry.Lane<0)continue;
 const int Job=SupplyTrade(Entry.Id);
 const bool Coin=Entry.Id==14;
 const float Intro=Ease(Entry.Visible/.15f),Out=Ease((Entry.Age-1.90f)/.45f);
 const float Opacity=Intro*(1-Out);
 const float A=SX-34+12*(1-Intro)+8*Out;
 const float B=SY-190-(Coin?0:29*(1+Entry.Lane));
 const auto Accent=Job<0?Gold:Ink(FieldGuide[Job].Color);
 const auto Highlight=FLinearColor::LerpUsingHSV(Accent,Ivory,.27f+.51f*Entry.Flash);
 const bool DetailOn=Video.LootNames==2&&Job>=0;
 const float Mark=A-(DetailOn?105:0);
 if(DetailOn)Label(Tasks[Job].Name,A,B,15,Fade(Highlight,Opacity),2,true);
 Gem(Mark-6,B,4+Entry.Flash,Fade(Accent,Opacity),1.7f);
 Label(SupplyName(Entry.Id,Entry.Amount),Mark-20,B,17,Fade(Coin?Gold:Ivory,Opacity),2,true);
 Label(TEXT("+")+N(Entry.Amount),Mark-128,B,17,Fade(Highlight,Opacity),2,true);
}
