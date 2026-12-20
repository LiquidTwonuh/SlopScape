// Use the same measurements on the field and when reviewing the session.
const bool ShowPractice=PracticeMeter.Hits>0&&PracticeMeter.Idle<10.f;
auto DrawPractice=[&](float Top){
 const auto& Record=PracticeMeter;
 const bool Running=Record.Hits>0&&Record.Idle<4.f;
 const Col Accent=Running?Leaf:Gold;
 const float Origin=M-340;
 Box(Origin,Top,680,70,Fade(Deep,.91f));
 Line(Origin,Top,Origin+680,Top,Bronze,1.5f);
 Box(Origin,Top,3,70,Accent);
 Box(Origin+3,Top+1,137,68,Fade(Accent,.065f));
 auto Stat=[&](float StartX,float Width,const TCHAR* Caption,const FString& Value,bool Main=false){
  const float Mid=Origin+StartX+Width*.5f;
  if(StartX>0)Line(Origin+StartX,Top+12,Origin+StartX,Top+58,Fade(Bronze,.6f));
  Label(Caption,Mid,Top+18,13,Main?Accent:Dim,1,true,Width-12);
  Label(Value,Mid,Top+45,Main?26:19,Main?Accent:Ivory,1,true,Width-14);
 };
 const int Tenths=FMath::RoundToInt(Record.Elapsed*10.f);
 Stat(0,140,Record.Hits&&!Running?TEXT("FINAL DPS"):TEXT("DPS"),
      Record.Hits?FString::Printf(TEXT("%.1f"),Record.DPS()):FString(TEXT("0")),true);
 Stat(140,130,TEXT("DAMAGE"),N(Record.Damage));
 Stat(270,110,TEXT("TIME"),FString::Printf(TEXT("%d:%02d.%d"),Tenths/600,(Tenths/10)%60,Tenths%10));
 Stat(380,96,TEXT("HITS"),N(Record.Hits));
 Stat(476,106,TEXT("CRIT RATE"),FString::Printf(TEXT("%.1f%%"),100.f*Record.Crits/FMath::Max(1,Record.Hits)));
 Stat(582,98,TEXT("RESETS"),N(Record.Resets));
};
