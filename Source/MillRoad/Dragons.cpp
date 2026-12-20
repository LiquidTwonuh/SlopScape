#include "Road.h"
#include "ProceduralMeshComponent.h"
#include "WorldPaint.h"
#include "UnrealClient.h"
using namespace Road;

#include "Story.h"
#include "LastMaster.inl"
#include "HuntPassage.inl"
#include "DragonBody.inl"
#include "DragonCombat.inl"

void FRoadGame::DragonStart(Unit& U,int Kind){
 U.DragonKind=Kind;
 U.HP=U.Max=Kind==3?19500.f:Kind==2?50000.f:26000.f;
 U.Level=Kind==3?89:Kind==2?99:95;
 U.Epithet=Kind==3?TEXT("Silex, the Adamantite Dragon"):Kind==2?TEXT("Vesperax, the Obsidian Dragon"):Lords[6];
 U.Yaw=(Units[0].Feet()-U.Home).Rotation().Yaw;
 U.DragonAim=U.Yaw;
 U.Body->GetCapsuleComponent()->SetCapsuleSize(119,189);
 for(auto* Piece:U.Mesh)if(Piece)Piece->SetVisibility(false);
 for(auto* Piece:U.Base)if(Piece)Piece->SetVisibility(false);
 if(U.Weapon)U.Weapon->SetVisibility(false);
 if(U.Off)U.Off->SetVisibility(false);
 DragonPose(U,0);
}

void FRoadGame::DragonOffer(){
 const int I=DragonSite(*this);
 if(I<0)return;
 const bool Ash=Sites[I].Tier==5;
 const FHiddenHunt Hunt(Sheet,Ash);
 const int Kind=Ash?3:2;
 if(Hunt.Won&&!Hunt.Given)Hint=KeyText(10)+TEXT("    Recover ")+(Ash?TEXT("Assbringer"):TEXT("Sloppy Toppy"));
 else if(Hunt.Given&&!Hunt.Closed)Hint=KeyText(10)+TEXT("    Take passage back to ")+(Ash?TEXT("Garran"):TEXT("Hester"));
 else if(!Units.ContainsByPredicate([Kind](const Unit& E){return E.DragonKind==Kind&&!E.Dead();}))
  Hint=KeyText(10)+(Ash?TEXT("    Ring the drowned bell    /    Level 89"):TEXT("    Strike the black glass    /    Level 99"));
}
bool FRoadGame::DragonUse(){
 const int Index=DragonSite(*this);
 if(Index<0)return false;
 const bool Ash=Sites[Index].Tier==5;
 const int Kind=Ash?3:2;
 const FHiddenHunt Hunt(Sheet,Ash);
 if(Hunt.Won&&!Hunt.Given){DragonWin(Kind);return true;}
 if(Hunt.Given&&!Hunt.Closed){
  const int Port=Sites.IndexOfByPredicate([Ash](const Site& Place){return Place.Kind==(Ash?5:0)&&Place.Tier==(Ash?5:6);});
  if(Port>=0){
   Travel(Port,true);
   auto& P=Units[0];
   const V Here=Ash?AshApproach():LastMasterApproach();
   P.Body->SetActorLocation(Here+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
   P.Yaw=Yaw=((Ash?AshMaster:ReefMaster).Home-Here).Rotation().Yaw;Snap=true;
   for(auto& Ally:Servants)Ally.Body->SetActorLocation(Here+Right*180+Up*96);
  }
  return true;
 }
 for(auto& E:Units)if(E.DragonKind==Kind){
  if(!E.Dead())return false;
  if(E.Clock<7){Notice(TEXT("The glass is still hot"));return true;}
  E.Body->SetActorLocation(E.Home+Up*193);E.Body->SetActorHiddenInGame(false);
  E.Body->SetActorEnableCollision(true);E.Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  E.Start(Idle,1);E.Variant=E.DragonMove=E.DragonBeat=0;E.DragonPhase=E.DragonAge=E.CD=0;
  E.Venom=0;E.Vigil=0;E.Slow=E.Poison=E.Exposed=E.React=0;E.Push=V::ZeroVector;E.Spent=false;E.Chase={};E.HuntRun={};
  DragonStart(E,Kind);E.Aggro=true;return true;
 }
 const V At=Units[0].Feet();
 V Den=Sites[Index].At;
 bool Found=false;
 for(int Arc=0;Arc<16;++Arc){
  const V TestPoint=Ground(At+Dir(Yaw+((Arc+1)/2)*(Arc%2?22.5f:-22.5f))*1090);
  if(FMath::Abs(TestPoint.Z-At.Z)>275||TestPoint.Z< -750||!Visible(At+Up*135,TestPoint+Up*135))continue;
  if(W->OverlapBlockingTestByChannel(TestPoint+Up*199,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(116,186)))continue;
  Den=TestPoint;Found=true;break;
 }
 if(!Found){Notice(TEXT("Stand on the high ground of the reef"));return true;}
 Spawn(3,0,Ash?89:99,(Trial?9809:8809)+Kind,Den.Y*.01,Den.X*.01);
 Unit& Beast=Units.Last();Beast.SiteId=Index;Beast.Hunt=-1;DragonStart(Beast,Kind);
 Beast.Aggro=true;Beast.CD=1.15f;Destination=-1;
 Burst(Den+Up*150,Ink(Ash?"8effb4":"bd8bf7"),60,680);Sound(TEXT("thunder"));
 Notice(Beast.Name(),Ash?TEXT("Level 89    /    The drowned bell"):TEXT("Level 99    /    The last debt"));return true;
}
void FRoadGame::DragonWin(int Kind){
 const bool Ash=Kind==3;
 const FHiddenHunt Hunt(Sheet,Ash);
 if(!Hunt.Taken)return;
 if(Ash){
  Sheet.Marks|=Hero::AshWon;
  if(Hunt.Given){Notice(TEXT("Silex defeated"));return;}
  if(Sheet.PackUsed()>=Hero::PackSize){
   Notice(TEXT("Assbringer held at Mirror Atoll"),TEXT("Clear one pack slot and ring the bell again."),6);
  }else{
   Gear Sword;Sword.Slot=5;Sword.Style=0;Sword.Tier=5;Sword.Quality=3;Sword.Power=132;Sword.Level=89;
   Sword.Affix=3;Sword.Sigil=1;Sword.Relic=LegendId::Assbringer;
   Sheet.Items.Add(Sword);Sheet.Marks|=Hero::AshGiven;
   Sound(TEXT("rank"));Notice(Sword.Title(),TEXT("Legendary greatsword    /    Return to Garran"),6);
  }
  Save(false);return;
 }
 Sheet.Marks|=Hero::ReefWon;
 if(Sheet.MonkKnown()){Notice(TEXT("Vesperax defeated"));return;}
 if(Sheet.PackUsed()>=Hero::PackSize){
  Notice(TEXT("Staff held at Furnace Reef"),TEXT("Clear one pack slot and strike the glass again."),6);
 }else{
  Gear Staff;Staff.Slot=5;Staff.Style=0;Staff.Tier=6;Staff.Quality=3;Staff.Power=145;Staff.Level=99;
  Staff.Affix=3;Staff.Sigil=1;Staff.Relic=LegendId::SloppyToppy;
  Sheet.Items.Add(Staff);Sheet.Marks|=Hero::StaffGiven;Sheet.Points+=3;
  Sound(TEXT("rank"));Notice(Staff.Title(),TEXT("Battle staff proficiency and monk arts unlocked    /    +3 points    /    ")+KeyText(36),6);
 }
 Save(false);
}

#include "DragonTests.inl"
