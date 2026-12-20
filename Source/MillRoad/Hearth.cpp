#include "Road.h"
#include "Brook.h"
#include "Trades.h"
#include "Components/PointLightComponent.h"
using namespace Road;

void FRoadGame::ReadStations(){
 TArray<FString> Rows;
 FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("Field/Hearth.field")));
 for(const FString& Line:Rows){
  TArray<FString> Col;Line.ParseIntoArray(Col,TEXT("|"));
  if(Col.Num()!=4)continue;
  int Kind=FCString::Atoi(*Col[0]);
  V At(100*FCString::Atod(*Col[2]),100*FCString::Atod(*Col[1]),100*FCString::Atod(*Col[3]));
  if(Kind==99)Vents.Add(At);
  else if(Kind==0||Kind==1||Kind==3||Kind==4||Kind==8)Stations.Add({At,Kind,0});
 }
 HearthGlow=NewObject<UPointLightComponent>(Host);
 HearthGlow->SetMobility(EComponentMobility::Movable);HearthGlow->SetCastShadows(false);
 HearthGlow->SetAttenuationRadius(395);HearthGlow->SetIntensity(0);HearthGlow->SetLightColor(Ink("ff9c43"));
 Host->AddInstanceComponent(HearthGlow);HearthGlow->RegisterComponent();
 ROAD_LOG(Display,TEXT("ROAD field %d stations %d chimneys"),Stations.Num(),Vents.Num());
}

void FRoadGame::CancelTrade(){
 if(Working<0)return;
 auto& P=Units[0];
 for(auto* Piece:{P.Weapon,P.Off,P.BowString[0],P.BowString[1]})if(Piece)Piece->SetVisibility(true);
 if(HandTool)HandTool->SetVisibility(false);
 Working=-1;Labor=0;
}

void FRoadGame::StartTrade(){
 auto& P=Units[0];
 if(Working>=0||!Stations.IsValidIndex(WorkTarget)||AtSea||Flying||Prime>=0||Guard||P.Mode!=Idle)return;
 auto& Mark=Stations[WorkTarget];int Job=Mark.Job;
 if(Mark.Ready>Time||V::Dist(Mark.Pos,P.Feet())>240)return;
 if(!P.Floor||P.Body->GetVelocity().Size2D()>50){Notice(TEXT("Stop here to work"));return;}
 if(Job==3&&Sheet.Cargo[2]<1){Notice(TEXT("Fresh fish needed"),TEXT("Try casting from the end of a pier"));return;}
 int Key=36*32+Job;
 if(!Host->Parts.FindRef(Key)){Notice(TEXT("Missing field tool"));return;}
 if(!HandTool)HandTool=Part(P.Body,Key);
 HandTool->SetStaticMesh(Host->Parts.FindRef(Key));HandTool->SetVisibility(true);
 for(auto* Piece:{P.Weapon,P.Off,P.BowString[0],P.BowString[1],P.Arrow})if(Piece)Piece->SetVisibility(false);
 Locked=-1;Working=WorkTarget;Labor=0;ToastTime=0;
 if(GuildPin<0)Sheet.TrackedTrade=Job;
 P.Yaw=(Mark.Pos-P.Feet()).Rotation().Yaw;
 if(!Job){
  P.Yaw=180;
  for(const auto& Port:Sites)if(Port.Kind==6&&V::Dist2D(Port.At,Mark.Pos)<4050)P.Yaw=(Mark.Pos-Port.At).Rotation().Yaw;
 }
}

void FRoadGame::FieldTick(float D){
 auto& P=Units[0];V Here=P.Feet();
 WorkTarget=-1;
 float Range=215,LightDistance=1500;
 for(int I=0;I<Stations.Num();I++){
  const auto& Mark=Stations[I];float Dist=V::Dist(Here,Mark.Pos);
  if(Mark.Job==3&&Dist<LightDistance){
   LightDistance=Dist;HearthGlow->SetWorldLocation(Mark.Pos+Up*43);
  }
  if(Dist<Range){Range=Dist;WorkTarget=I;}
 }
 HearthGlow->SetIntensity((320+45*S(Time*9)+18*S(Time*17))*Sat((1500-LightDistance)/400));
 if(AtSea||Flying||Prime>=0||P.Mode!=Idle||Guard){CancelTrade();WorkTarget=-1;return;}
 if(Working>=0&&(WorkTarget!=Working||!P.Floor||P.Body->GetVelocity().Size2D()>50)){CancelTrade();return;}
 if(WorkTarget<0)return;
 auto& Mark=Stations[WorkTarget];const int Job=Mark.Job;const auto& Recipe=Tasks[Job];
 if(Working<0){
  if(PickupIndex()>=0)return;
  for(int I=0;I<Chests.Num();I++)if(!(Sheet.Marks&(1<<I))&&V::Dist(Here,Chests[I].At)<=310)return;
  if(Mark.Ready>Time)Hint=FString::Printf(TEXT("%s    /    %d s"),Recipe.Name,FMath::CeilToInt(Mark.Ready-Time));
  else if(Job==8&&Sheet.Harvest[GuildDistrict()]){
   int HereTier=GuildDistrict();
   Hint=Sheet.Garden[HereTier]?FString::Printf(TEXT("E    Gather herbs   /   %s   Tend crop   %ds"),*KeyText(37),Sheet.Garden[HereTier])
    :FString::Printf(TEXT("E    Reap feverleaf   /   +%d herbs"),Sheet.Harvest[HereTier]);
  }else Hint=FString::Printf(TEXT("E    %s%s"),Recipe.Name,Job==3?TEXT("    /    1 Fish"):Job==8?*(TEXT("   /   ")+KeyText(37)+TEXT("   Plant a crop")):TEXT(""));
  return;
 }
 Hint=Recipe.Name;
 float Old=Labor;
 const int Rank=TradeLevel(Sheet.Trades[Job]);
 const float Haste=1.f+FMath::Min(.7f,.018f*(Rank-1));
 Labor+=D*Haste/(Job==0?2.3f:Job==3?1.8f:1.24f);
 if(Old<.56f&&Labor>=.56f){
  bool IsFishing=Job==0;
  V Point=IsFishing?Mark.Pos+Dir(P.Yaw)*320-Up*60:Mark.Pos+Up*(Job==4?105:Job==1?68:46);
  if(IsFishing)Point.Z=Mark.Pos.Z>0?Brook::Surface(Point.Y)+6:-795;
  Burst(Point,Ink(IsFishing?"95efff":Job==4?"a3dfff":Job==8?"b6ee74":"ffac54"),16,129);
  Sound(IsFishing?TEXT("water"):Job==4||Job==1?TEXT("club"):TEXT("point"),.24);
 }
 if(Labor<1)return;
 int Take=Recipe.Amount+1+Rank/5;
 if(Recipe.Input>=0){
  if(Sheet.Cargo[Recipe.Input]<Recipe.Cost){CancelTrade();return;}
  if(!Sheet.Fits({{Recipe.Input,-Recipe.Cost},{Recipe.Output,Take}})){
   CancelTrade();Notice(TEXT("Backpack full"),TEXT("Make room for the finished goods first."));return;
  }
  Sheet.Cargo[Recipe.Input]-=Recipe.Cost;
 }
 const int HereTier=GuildDistrict();
 int Earn=42+HereTier*9;
 if(Job==8&&Sheet.Harvest[HereTier]&&!Sheet.Garden[HereTier]){
  Take=Sheet.Harvest[HereTier];Sheet.Harvest[HereTier]=0;Earn=125;
 }
 bool Overflow=Sheet.CanCarry(Recipe.Output)<Take;
 StoreOrDrop(Recipe.Output,Take,Here);
 GuildGain(Job,Earn);Mark.Ready=Time+6/Haste;
 if(Job==4&&Rank>=3){
  Overflow|=Sheet.CanCarry(5)<1;
  StoreOrDrop(5,1,Here);
 }
 if(GuildTrack==WorkTarget)GuildTrack=-1;
 if(!Overflow)Notice(FString::Printf(TEXT("+%d   %s%s"),Take,Goods[Recipe.Output],Job==4&&Rank>=3?TEXT("   +1 coal"):TEXT("")),
  FString::Printf(TEXT("%s    /    +%d XP"),Recipe.Name,Earn));
 Sound(TEXT("point"),.31);CancelTrade();Save(false);
}
