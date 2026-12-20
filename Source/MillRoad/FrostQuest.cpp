#include "Road.h"
#include "Story.h"
#include "ProceduralMeshComponent.h"
#include "WorldPaint.h"

using namespace Road;

namespace {
// Three bells cast from the same batch of bronze, graded by pitch.
void MakeFrostRack(AMillMode* Host,V Base,V Along){
 TArray<V> Points,Normals;
 TArray<int32> Faces;
 TArray<FColor> Paint;
 auto Shaft=[&](V A,V B,double R0,double R1,const char* Tint){
  const V Axis=(B-A).GetSafeNormal();
  const V Side=(Axis^(FMath::Abs(Axis.Z)>.9?Front:Up)).GetSafeNormal();
  auto Face=[&](V X,V Y,V Z){
   const V Normal=((Z-X)^(Y-X)).GetSafeNormal();
   for(V P:{X,Y,Z}){Faces.Add(Points.Add(P));Normals.Add(Normal);Paint.Add(Ink(Tint).ToFColor(false));}
  };
  V Last=Side;
  for(int I=1;I<=10;I++){
   const V Next=Side.RotateAngleAxis(I*36.,Axis);
   Face(A+Last*R0,B+Last*R1,B+Next*R1);
   Face(A+Last*R0,B+Next*R1,A+Next*R0);
   Face(A,A+Last*R0,A+Next*R0);Face(B,B+Next*R1,B+Last*R1);
   Last=Next;
  }
 };
 for(int I:{-1,1}){
  const V Root=Along*I*117;
  Shaft(Root-Up*50,Root+Up*192,13,8,"573621");
  Shaft(Root+Up*190,Root+Up*200,12,7,"e0efff");
 }
 Shaft(Up*174-Along*139,Up*174+Along*139,10,10,"563e31");
 for(int I=0;I<3;I++){
  const V Cap=Along*((I-1)*74)+Up*144;
  const V Lip=Cap-Up*(38+I*9);
  const double R=18+I*5;
  Shaft(Cap,Cap+Up*40,4,4,"332528");
  Shaft(Lip,Cap,R,R*.61,"ad733e");
  Shaft(Lip-Up*6,Lip+Up*6,R+6,R,"f0bc6a");
  Shaft(Lip-Up*16,Lip,5,3,"573426");
 }
 auto* Mesh=NewObject<UProceduralMeshComponent>(Host);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->SetCanEverAffectNavigation(false);
 Mesh->SetMaterial(0,SummerPaint(Host));Mesh->SetWorldLocation(Base);
 Host->AddInstanceComponent(Mesh);Mesh->RegisterComponent();
 Mesh->CreateMeshSection(0,Points,Faces,Normals,{},Paint,{},false);
 Mesh->SetCullDistance(10800.f);
}
}

void FRoadGame::SpawnFrost(){
 const V Center=Hunts[3].Search;
 V Axis=Front;
 // Pick a clear strip around the landmark, including both interaction points.
 for(int Step=0;Step<16;++Step){
  const V Ray=Dir(22.5f*Step);
  bool Clear=true;
  V Last=Ground(Center+Ray*540);
  for(int I=0;I<=10;++I){
   const V Spot=Ground(Center+Ray*(540+I*105));
   if(Spot.Z< -780||FMath::Abs(Spot.Z-Last.Z)>52||
      W->OverlapBlockingTestByChannel(Spot+Up*104,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(46,85))){
    Clear=false;break;
   }
   Last=Spot;
  }
  if(Clear){Axis=Ray;break;}
 }
 FrostRack=Ground(Center+Axis*540);
 MakeFrostRack(Host,FrostRack,Axis^Up);
 auto& Smith=Bellfounder;
 Smith.Type=4;Smith.Group=619;Smith.Epithet=TEXT("Edda");
 Smith.ModelId=Host->Parts.Contains(43*32+3)?43:32;
 Smith.Home=Ground(Center+Axis*1590);Smith.Yaw=(-Axis).Rotation().Yaw;
 FActorSpawnParameters Params;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 Smith.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Smith.Home+Up*94,FRotator::ZeroRotator,Params);
 Smith.Body->SetActorEnableCollision(false);
 Smith.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
 Dress(Smith);Smith.Body->SetActorHiddenInGame(true);
}

bool FRoadGame::AtFrost(bool Rack)const{
 if(!Bellfounder.Body||Units.IsEmpty()||AtSea||Flying||CampActive()||Units[0].Dead())return false;
 const V Spot=Rack?FrostRack:Bellfounder.Home;
 const V From=Units[0].Feet();
 return V::DistSquared(Spot,From)<330.*330.&&Visible(From+Up*122,Spot+Up*122);
}

V FRoadGame::FrostTarget()const{
 if(Sheet.FrostJob==FrostBells)return FrostRack;
 if(Sheet.FrostJob==FrostHunt)return Hunts[3].Boss[1];
 return Bellfounder.Body?Bellfounder.Home:Hunts[3].Search;
}

FString FRoadGame::FrostGoal()const{
 switch(Sheet.FrostJob){
  case FrostBells:return TEXT("Play the three bells beside Edda");
  case FrostHunt:return TEXT("Slay the Jarl of Splinters at Avalanche Keep");
  case FrostReturn:return TEXT("Return the clapper to Edda at the Bells of Winter");
  case FrostDone:return TEXT("Edda recast the clapper as Frostborn");
  default:return TEXT("Find Edda at the Bells of Winter in Rimewatch");
 }
}

void FRoadGame::FrostHint(){
 if(!Bellfounder.Body||Units.IsEmpty())return;
 const V Delta=Units[0].Feet()-Bellfounder.Home;
 const bool Far=Delta.SizeSquared()>FMath::Square(8800.+Video.Range*2900.);
 if(Bellfounder.Body->IsHidden()!=Far)Bellfounder.Body->SetActorHiddenInGame(Far);
 if(Far)return;
 const float D=W->GetDeltaSeconds();
 const float Facing=(Delta.SizeSquared()<850.*850.?Delta:FrostRack-Bellfounder.Home).Rotation().Yaw;
 Bellfounder.Yaw=FMath::FixedTurn(Bellfounder.Yaw,Facing,D*115.f);
 Pose(Bellfounder,D);
 if(Working>=0||Sheet.FrostJob==FrostDone)return;
 if(AtFrost())Hint=KeyText(10)+TEXT("    Edda    /    Bellfounder");
 else if(Sheet.FrostJob==FrostBells&&AtFrost(true))Hint=KeyText(10)+TEXT("    Play the bells");
}

bool FRoadGame::FrostUse(){
 if(Menu!=Play||Working>=0||Sheet.FrostJob==FrostDone||
    (!AtFrost()&&!(Sheet.FrostJob==FrostBells&&AtFrost(true))))return false;
 if(Sheet.FrostJob==0){Sheet.FrostJob=FrostLead;Save(false);}
 FrostNotes=0;JournalNote.Empty();JournalTier=3;ShowContracts=false;
 SetPage(Journal);JournalHunt=2;return true;
}

void FRoadGame::FrostKill(const Unit& Foe){
 if(Sheet.FrostJob!=FrostHunt||Foe.Hunt!=10||Foe.Group>=9000)return;
 Sheet.FrostJob=FrostReturn;
 Notice(TEXT("The silent clapper"),TEXT("Return to Edda at the Bells of Winter"),3);
 Save(false);
}

void FRoadGame::FrostButton(int Id){
 if(Menu!=Journal||ShowContracts||!FrostVisible())return;
 JournalNote.Empty();Buttons.Reset();
 if(Id==9870){JournalHunt=JournalHunt==2?-1:2;FrostNotes=0;return;}
 if(JournalHunt!=2||Sheet.FrostJob==FrostDone)return;
 auto Pin=[&](){
  Story::Unpin(*this);Sheet.Marks&=~Hero::ReefPinned;Sheet.Ledger[QTrack]=FrostPin;
 };
 if(Id==9871&&Sheet.FrostJob){
  if(FrostTracked())Sheet.Ledger[QTrack]=0;
  else Pin();
  Save(false);return;
 }
 if(Id==9872&&Sheet.FrostJob==FrostLead&&AtFrost()){
  Sheet.FrostJob=FrostBells;FrostNotes=0;Pin();
  SetPage(Play);Notice(TEXT("The Last Casting"),FrostGoal());Save(false);return;
 }
 if(Id>=9874&&Id<=9876&&Sheet.FrostJob==FrostBells&&AtFrost(true)){
  // Deep bell for the dead, high bell for the child, middle bell for home.
  constexpr int Song[]={9876,9874,9875};
  if(Id!=Song[FrostNotes]){
   FrostNotes=0;JournalNote=TEXT("The echo dies. Begin again.");Sound(TEXT("club"),.3f);return;
  }
  Sound(TEXT("point"),.4f);
  if(++FrostNotes<3)return;
  FrostNotes=0;Sheet.FrostJob=FrostHunt;
  // A previous victory, including one in the main story, never solves or blocks this hunt.
  RecallHunt(3*5+3);Pin();Save(false);
  JournalNote=TEXT("A fourth bell answers from Avalanche Keep.");return;
 }
 if(Id==9873&&Sheet.FrostJob==FrostReturn&&AtFrost()){
  if(!Sheet.OwnsSword(true)){
   if(!Sheet.Fits({},1)){JournalNote=TEXT("Free one pack slot. Edda will keep Frostborn safe.");return;}
   Sheet.Items.Add(FrostSword());
  }
  if(FrostTracked())Sheet.Ledger[QTrack]=0;
  Sheet.FrostJob=FrostDone;Save(false);
  Sound(TEXT("rank"));Notice(TEXT("Frostborn"),TEXT("Legendary greatsword    /    The Last Casting"),4);
  return;
 }
 if(Id==9877&&Trial&&!Units.IsEmpty()&&!Units[0].Dead()&&Bellfounder.Body){
  const bool Keep=Sheet.FrostJob==FrostHunt;
  const int Index=Sites.IndexOfByPredicate([Keep](const Site& S){return S.Tier==3&&S.Kind==(Keep?3:5);});
  if(Index<0)return;
  Travel(Index);
  if(Keep)return;
  const V Spot=FrostTarget(),Other=Sheet.FrostJob==FrostBells?Bellfounder.Home:FrostRack;
  const V Foot=Ground(Spot+Flat(Other-Spot).GetSafeNormal()*210);
  auto& P=Units[0];
  P.Body->SetActorLocation(Foot+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  P.Yaw=Yaw=(Spot-Foot).Rotation().Yaw;Snap=true;
 }
}
