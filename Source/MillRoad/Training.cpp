#include "Road.h"
using namespace Road;

void FRoadGame::SpawnTraining(){
 // A three-post line on the approach to Copperhill, facing the waystone.
 constexpr const TCHAR* Names[]={TEXT("Straw Jack"),TEXT("Mill Guard"),TEXT("The Warden's Man")};
 for(int Id=0;Id<3;++Id){
  auto& U=Units.AddDefaulted_GetRef();
  U.Dummy=Id;U.Type=2;U.Role=0;U.Group=8100+Id;U.Yaw=0;
  U.Home=Ground(V(-1590,(Id-1)*315,0));
  U.Epithet=Names[Id];
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  U.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),U.Home+Up*95,FRotator::ZeroRotator,Params);
  U.Body->GetCapsuleComponent()->SetCapsuleSize(34,93);
  U.Body->GetCharacterMovement()->DisableMovement();
  ResetPost(U);
 }
}

void FRoadGame::ResetPost(Unit& U){
 const auto& Settings=Drill[U.Dummy];
 U.Level=Settings.Level;U.Max=Settings.Life();
 U.HP=FMath::RoundToFloat(U.Max*Settings.Start*.01f);
 U.IceRoot=U.Slow=U.Poison=U.Exposed=U.SunBurn=U.SunPower=U.Flash=U.React=U.Stun=0;
 U.Venom=0;U.Push=V::ZeroVector;U.Aggro=false;U.Start(Idle,1);
}

int FRoadGame::NearbyPost()const{
 if(AtSea||Flying||CampActive()||Units.IsEmpty()||Units[0].Dead())return -1;
 int Nearest=-1;
 const V Here=Units[0].Feet();
 double Best=230.*230.;
 for(const Unit& U:Units)if(U.Dummy>=0){
  const double Gap=V::DistSquared(Here,U.Feet());
  if(Gap<Best){Nearest=U.Dummy;Best=Gap;}
 }
 return Nearest;
}

void FRoadGame::TrainingButton(int Id){
 if(Id==9814){SetPage(Play);return;}
 if(Trainer<0||Trainer>=3)return;
 auto& TargetPost=Drill[Trainer];
 auto Cycle=[Id](int Current,const TArrayView<const int> Choices,int Down){
  const int Num=Choices.Num();
  return Choices[(Choices.IndexOfByKey(Current)+(Id==Down?Num-1:1))%Num];
 };
 constexpr int StartValues[]={100,50,35,10},ResistValues[]={0,10,25,50};
 switch(Id){
  case 9800:case 9801:case 9802:case 9803:{
   constexpr int StepsBy[]={-1,1,-10,10};
   TargetPost.Level=FMath::Clamp(TargetPost.Level+StepsBy[Id-9800],1,99);
   break;
  }
  case 9804:TargetPost.Level=Sheet.Level;break;
  case 9805:case 9806:TargetPost.Pool=(TargetPost.Pool+(Id==9805?5:1))%6;break;
  case 9807:case 9808:TargetPost.Start=Cycle(TargetPost.Start,StartValues,9807);break;
  case 9809:case 9810:TargetPost.Guard=Cycle(TargetPost.Guard,ResistValues,9809);break;
  case 9811:TargetPost.Fixed=!TargetPost.Fixed;break;
  case 9812:break;
  case 9813:TargetPost={};break;
  case 9815:for(auto& Other:Drill)Other=TargetPost;break;
  default:return;
 }
 PracticeMeter={};
 for(auto& U:Units)if(U.Dummy>=0)ResetPost(U);
}
