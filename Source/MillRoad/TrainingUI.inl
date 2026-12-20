// The field names and the selected target share a single source of truth.
const int PostId=FMath::Clamp(Trainer,0,2);
const auto& Setup=Drill[PostId];
const auto* Post=Units.FindByPredicate([PostId](const Unit& U){return U.Dummy==PostId;});
const float Top=VCenter-327,StartX=M-340,EndX=M+340;
Box(0,0,SX,SY,Fade(Deep,.34f));
Panel(M-398,Top,796,654,true);
// A target cut into the brass frame, with a sight at each cardinal point.
const float SealX=StartX+23,SealY=Top+64;
Gem(SealX,SealY,23,Bronze,2);
Gem(SealX,SealY,14,Gold,2);
Gem(SealX,SealY,5,Leaf,4);
for(float Side:{-1.f,1.f}){
 Line(SealX+18*Side,SealY,SealX+28*Side,SealY,Gold,2);
 Line(SealX,SealY+18*Side,SealX,SealY+28*Side,Gold,2);
}
Label(TEXT("TRAINING GROUNDS     /     TARGET  ")+N(PostId+1),StartX+65,Top+48,13,Gold,0,true);
Label(Post?Post->Epithet:FString(TEXT("Training dummy")),StartX+64,Top+78,30,Ivory,0,true,423);
Btn(9814,TEXT("Close     Esc"),EndX-145,Top+42,145,44,false,16);

DrawPractice(Top+111);
Label(TEXT("Damage counts health lost across all targets. The drill ends after 4 seconds without a hit."),
      M,Top+201,14,Dim,1,false,680);

auto Setting=[&](int Index,const TCHAR* Name,const FString& Help){
 const float Mid=Top+256+Index*61;
 Line(StartX,Mid-30,EndX,Mid-30,Fade(Bronze,.57f));
 Label(Name,StartX,Mid-10,17,Ivory,0,true);
 Label(Help,StartX,Mid+12,14,Dim,0,false,Index==0?237:354);
 return Mid;
};
auto CycleValue=[&](int Id,float Mid,const FString& Value){
 Btn(Id,TEXT("<"),EndX-296,Mid-19,44,38);
 Label(Value,EndX-148,Mid,17,Gold,1,true,196);
 Btn(Id+1,TEXT(">"),EndX-44,Mid-19,44,38);
};
const float LevelY=Setting(0,TEXT("Target level"),TEXT("Adjust by one or ten levels."));
Btn(9802,TEXT("-10"),EndX-421,LevelY-19,50,38,false,15);
Btn(9800,TEXT("-"),EndX-365,LevelY-19,41,38);
Label(N(Setup.Level),EndX-293,LevelY,19,Gold,1,true,56);
Btn(9801,TEXT("+"),EndX-262,LevelY-19,41,38);
Btn(9803,TEXT("+10"),EndX-215,LevelY-19,50,38,false,15);
Btn(9804,TEXT("Match my level"),EndX-148,LevelY-19,148,38,false,15);
const int FullHP=FMath::RoundToInt(Setup.Life());
const FString HpText=N(FullHP)+TEXT(" HP");
CycleValue(9805,Setting(1,TEXT("Maximum health"),TEXT("Auto scales health with the target's level.")),
           Setup.Pool?HpText:TEXT("Auto   /   ")+HpText);
CycleValue(9807,Setting(2,TEXT("Starting health"),TEXT("Health after each reset.")),
           N(Setup.Start)+TEXT("%   /   ")+N(FMath::RoundToInt(FullHP*Setup.Start*.01f))+TEXT(" HP"));
CycleValue(9809,Setting(3,TEXT("Damage reduction"),TEXT("Reduce the damage of incoming hits.")),
           N(Setup.Guard)+TEXT("%"));
const float RollsY=Setting(4,TEXT("Fixed damage"),TEXT("Skip random rolls. Guaranteed crits still land."));
Btn(9811,Setup.Fixed?TEXT("On"):TEXT("Off"),EndX-296,RollsY-19,296,38,Setup.Fixed,16);
Line(StartX,Top+531,EndX,Top+531,Bronze);
Label(TEXT("Changes take effect immediately and reset the meter and all targets."),M,Top+552,15,Gold,1,true);
Btn(9813,TEXT("Defaults"),StartX,Top+574,147,42,false,16);
Btn(9815,TEXT("Copy settings to all"),StartX+157,Top+574,219,42,false,16);
Btn(9812,TEXT("Reset meter and all targets"),StartX+386,Top+574,294,42,true,16);
