#include "Road.h"
using namespace Road;

namespace {
int WildKind(const Unit& U){
 if(!U.Wolf()||U.Hunt>=0||U.Group==-2||U.Dead())return 0;
 switch(U.ModelId){
  case -1:case 9:return 1;
  case 26:return 2;
  case 27:return 3;
  default:return 0;
 }
}
constexpr const TCHAR* BeastNames[]={TEXT(""),TEXT("Wolf"),TEXT("Bristleback"),TEXT("Ironstinger")};
}

bool FRoadGame::SeekingBeast(const Unit& Wild)const{
 const int Kind=WildKind(Wild);
 if(!Kind||Sheet.Style()!=4||Sheet.Bonded(Kind)||(!SkillReady(4,13)))return false;
 for(int Art:Sheet.Order[4])if(Art==13)return true;
 return false;
}

void FRoadGame::CallBeast(int Kind){
 if(!Sheet.Bonded(Kind))return;
 if(Sheet.BeastKind!=Kind){
  for(int I=Servants.Num()-1;I>=0;--I)if(Servants[I].Group==-2){
   if(IsValid(Servants[I].Body))Servants[I].Body->Destroy();
   Servants.RemoveAtSwap(I);
  }
  Sheet.BeastKind=Kind;
 }
 BringPet();Save(false);
}

// The bond belongs to the save slot. Its companion actor only accompanies a bow.
void FRoadGame::BringPet(){
 if(!Sheet.Bonded(Sheet.BeastKind)||Sheet.Style()!=4||Flying||AtSea||CampActive()||Units.IsEmpty()||Units[0].Dead())return;
 if(Servants.ContainsByPredicate([](const Unit& U){return U.Group==-2;}))return;
 auto& P=Units[0];const V Behind=P.Feet()+Dir(P.Yaw+138)*149;
 const V Feet=Ground(Behind);
 FActorSpawnParameters Args;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Feet+Up*65,FRotator(0,P.Yaw,0),Args);
 if(!Body)return;
 Body->GetCapsuleComponent()->SetCapsuleSize(44,61);
 Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto& U=Servants.AddDefaulted_GetRef();
 U.Type=1;U.Group=-2;U.Role=0;U.Body=Body;U.Home=Feet;U.Ward=22;U.Yaw=P.Yaw;
 constexpr int Models[]={-1,9,26,27};
 U.ModelId=Models[Sheet.BeastKind];U.Epithet=BeastNames[Sheet.BeastKind];
 Dress(U);Pose(U,0);Burst(Feet+Up*50,Ink("94e3b0"),17,220);
}

void FRoadGame::TameBeast(){
 auto& P=Units[0];
 if(CampActive()||P.Dead()||Sheet.Style()!=4)return;
 int Match=INDEX_NONE;float Best=800;
 for(int I=1;I<Units.Num();I++){
  const auto& U=Units[I];
  const int Kind=WildKind(U);
  if(!Kind||Sheet.Bonded(Kind)||U.HP>U.Max*.5||U.HP<=0||!IsValid(U.Body))continue;
  if(Locked>0&&Locked!=I)continue;
  const float Range=V::Dist(P.Feet(),U.Feet());
  if(Range<=Best&&Visible(P.Feet()+Up*98,U.Feet()+Up*75)){Match=I;Best=Range;}
 }
 if(Match<0&&Sheet.BeastKind){
  BringPet();
  for(auto& Ally:Servants)if(Ally.Group==-2&&IsValid(Ally.Body)){
   Ally.Body->GetCharacterMovement()->StopMovementImmediately();
   Ally.Body->SetActorLocation(Ground(P.Feet()+Dir(P.Yaw+137)*145)+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
   Ally.Start(Idle,1);Ally.CD=0;Ally.Posed=false;
   Burst(Ally.Feet()+Up*71,Ink("9beac7"),21,230);Sound(TEXT("point"));Notice(TEXT("Companion recalled"));return;
  }
  return;
 }
 if(Match<0){
  Notice(TEXT("Tame Beast"),TEXT("Weaken a wolf, Bristleback or Ironstinger to half life and approach within 8 m."),3);
  Mana=FMath::Min(100.f,Mana+Sheet.Cost(13));
  for(int I=0;I<10;I++)if(Sheet.Action(I)==13)Cool[I]=.65f;
  return;
 }
 auto& Wild=Units[Match];const V Here=Wild.Feet();const int Kind=WildKind(Wild);
 // A tame never counts as a kill, quest credit or loot. The wild spawn can repopulate later.
 Wild.Start(Fall,.68f);Wild.Clock=7;Wild.CD=75;Wild.HP=0;Wild.Spent=true;Wild.Aggro=false;
 Wild.Body->SetActorEnableCollision(false);Wild.Body->SetActorHiddenInGame(true);
 Wild.Body->GetCharacterMovement()->DisableMovement();if(Locked==Match)Locked=-1;
 Sheet.Bonds|=1<<(Kind-1);CallBeast(Kind);
 for(auto& U:Servants)if(U.Group==-2)U.Body->SetActorLocation(Here+Up*65,false,nullptr,ETeleportType::TeleportPhysics);
 Burst(Here+Up*87,Ink("9ef2bf"),42,330);Sound(TEXT("rank"));
 Notice(FString(BeastNames[Kind])+TEXT(" befriended"),KeyText(36)+TEXT("   /   Bows to choose a companion. Cast Tame Beast again to recall it."),4);
}
