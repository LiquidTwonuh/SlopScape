using namespace Road;

namespace {
struct FHiddenHunt {
 bool Taken,Won,Given,Closed;
 FHiddenHunt(const Hero& Player,bool Ash){
  Taken=(Player.Marks&(Ash?Hero::AshAccepted:Hero::ReefChart))!=0;
  Won=(Player.Marks&(Ash?Hero::AshWon:Hero::ReefWon))!=0;
  Given=(Player.Marks&(Ash?Hero::AshGiven:Hero::StaffGiven))!=0;
  Closed=(Player.Marks&(Ash?Hero::AshClosed:Hero::ReefClosed))!=0;
 }
};
}
#include "LastMasterCave.inl"

// The road to the final waystone stays in reach of Maud and the docks.
// Keep Hester out of Merchants so shop streaming cannot reveal her early.
void FRoadGame::SpawnLastMaster(){
 if(ReefMaster.Body)return;
 const int Center=Sites.IndexOfByPredicate([](const Site& Spot){return Spot.Tier==6&&Spot.Kind==0;});
 if(Center<0)return;
 const V Origin=Sites[Center].At;
 auto Place=[&](V Offset){
  const V Home=Ground(Origin+Offset);
  const V Approach=Ground(Home-Offset.GetSafeNormal()*232);
  if(FMath::Abs(Home.Z-Origin.Z)>132||FMath::Abs(Home.Z-Approach.Z)>56||
     !Visible(Home+Up*145,Approach+Up*145))return false;
  for(const auto& Townsman:Merchants){
   if(V::DistSquared2D(Home,Townsman.Home)<750.*750.||
      V::DistSquared2D(Approach,Townsman.Home)<420.*420.)return false;
  }
  // Check the ground and a standing capsule every metre along the walk
  // from the edge of the waystone, including the conversation position.
  V Last=Home;
  const int WalkCount=FMath::CeilToInt((Offset.Size()-232.)/100.);
  for(int K=0;K<=WalkCount;++K){
   const V Point=K==0?Home:Ground(FMath::Lerp(Approach,Origin,double(K-1)/WalkCount));
   if(FMath::Abs(Point.Z-Last.Z)>60||
      W->OverlapBlockingTestByChannel(Point+Up*102,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(39,85)))return false;
   Last=Point;
  }
  ReefMaster.Home=Home;ReefMaster.Aim=Approach;
  return true;
 };
 bool Placed=Place(V(-400,795,0));
 for(int Radius:{880,1060,1250})for(int I=0;!Placed&&I<16;++I)Placed=Place(Dir(90+22.5f*I)*Radius);
 if(!Placed){
  ROAD_LOG(Warning,TEXT("ROAD Hester using fallback near the final waystone"));
  ReefMaster.Home=Ground(Origin+V(-400,795,0));
  ReefMaster.Aim=Ground(ReefMaster.Home+Dir(-63)*232);
 }
 ReefMaster.Type=4;ReefMaster.Role=2;ReefMaster.Group=617;
 ReefMaster.Epithet=TEXT("Hester");
 ReefMaster.ModelId=Host->Parts.Contains(44*32+3)?44:32;
 ReefMaster.Yaw=(ReefMaster.Aim-ReefMaster.Home).Rotation().Yaw;
 FActorSpawnParameters Params;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 ReefMaster.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),ReefMaster.Home+Up*94,FRotator::ZeroRotator,Params);
 if(!ReefMaster.Body)return;
 ReefMaster.Body->SetActorHiddenInGame(true);
 ReefMaster.Body->SetActorEnableCollision(false);
 ReefMaster.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
 Dress(ReefMaster);
 if(ReefMaster.Mesh[3])if(UStaticMesh* HeadMesh=Host->Parts.FindRef(174*32+4))ReefMaster.Mesh[3]->SetStaticMesh(HeadMesh);
 Pose(ReefMaster,0);
 SpawnAshHollow();
}

V FRoadGame::LastMasterApproach()const{return ReefMaster.Aim;}
V FRoadGame::AshApproach()const{return AshMaster.Aim;}
bool FRoadGame::NearAshMaster()const{
 if(!AshMaster.Body||CampActive()||AtSea||Flying||Units.IsEmpty()||Units[0].Dead())return false;
 const V Feet=Units[0].Feet();
 return V::DistSquared(Feet,AshMaster.Home)<370.*370.&&Visible(Feet+Up*132,AshMaster.Home+Up*132);
}
bool FRoadGame::NearLastMaster()const{
 if(!(Sheet.Marks&(4<<6))||!ReefMaster.Body||CampActive()||AtSea||Flying||Units.IsEmpty()||Units[0].Dead())return false;
 const V Feet=Units[0].Feet();
 return V::DistSquared(Feet,ReefMaster.Home)<370.*370.&&Visible(Feet+Up*132,ReefMaster.Home+Up*132);
}
void FRoadGame::LastMasterTick(float Dt){
 if(Units.IsEmpty())return;
 for(Unit* Person:{&ReefMaster,&AshMaster}){
 if(!Person->Body)continue;
 const V Delta=Units[0].Feet()-Person->Home;
 const bool Show=(Person==&AshMaster||(Sheet.Marks&(4<<6)))&&!TitleVisible()&&!CampActive()&&
                 Delta.SizeSquared()<FMath::Square(8800.+Video.Range*2900.);
 if(Person->Body->IsHidden()==Show)Person->Body->SetActorHiddenInGame(!Show);
 if(!Show)continue;
 if(Menu==LastMasterPage&&(Person==&AshMaster)==ReefTalk.Ash){
  ReefTalk.Elapsed+=Dt;
  if(auto* Head=Person->Mesh[3]){
   const float T=ReefTalk.Elapsed;
   const FQuat Facing=FRotator(0,Person->Yaw,0).Quaternion();
   const FQuat Tilt=Facing*FRotator(1.7*S(T*3)-3*FMath::Exp(-T*3),3*S(T*1.4f),1.2*S(T*2)).Quaternion()*Facing.Inverse();
   const V Neck=Person->Home+Up*151;
   Head->SetWorldLocationAndRotation(Neck+Tilt.RotateVector(ReefTalk.Head.GetLocation()-Neck),Tilt*ReefTalk.Head.GetRotation());
  }
 }else if(Menu==Play){
  const V Look=Delta.SizeSquared()<850.*850.?Delta:Person->Aim-Person->Home;
  Person->Yaw=FMath::FixedTurn(Person->Yaw,float(Look.Rotation().Yaw),Dt*122.f);
  Pose(*Person,Dt);
 }
 }
}
void FRoadGame::LastMasterHint(){
 if(Menu!=Play||Working>=0)return;
 if(NearLastMaster()&&PickupIndex()<0)Hint=KeyText(10)+TEXT("    Talk to Hester    /    Slayer master");
 else if(NearAshMaster()&&PickupIndex()<0)Hint=KeyText(10)+TEXT("    Talk to Garran    /    Bellfounder");
}
bool FRoadGame::LastMasterUse(){
 const bool Ash=NearAshMaster();
 if(Menu!=Play||Working>=0||(!Ash&&!NearLastMaster()))return false;
 Unit& Person=Ash?AshMaster:ReefMaster;
 SetPage(LastMasterPage);
 ReefTalk=FReefConversation();
 ReefTalk.Ash=Ash;
 ReefTalk.Eye=Host->Eye->GetActorTransform();
 ReefTalk.Fov=Host->Eye->GetCameraComponent()->FieldOfView;
 ReefTalk.HidePlayer=!PC->HiddenActors.Contains(Units[0].Body);
 if(ReefTalk.HidePlayer)PC->HiddenActors.AddUnique(Units[0].Body);
 Person.Body->SetActorHiddenInGame(false);
 // Use the tested approach for the camera without moving the hero.
 const V Face=Flat(Person.Aim-Person.Home).GetSafeNormal();
 const V Eye=Person.Home+Face*224+Up*158;
 Person.Yaw=Face.Rotation().Yaw;
 Host->Eye->SetActorLocationAndRotation(Eye,(Person.Home+Up*136-Eye).Rotation());
 Host->Eye->GetCameraComponent()->SetFieldOfView(57.f);
 Pose(Person,0);
 if(Person.Mesh[3])ReefTalk.Head=Person.Mesh[3]->GetComponentTransform();
 Chatter(Ash?0:6,true);
 return true;
}
void FRoadGame::LastMasterExit(){
 if(ReefTalk.HidePlayer&&Units.Num())PC->HiddenActors.Remove(Units[0].Body);
 Host->Eye->SetActorTransform(ReefTalk.Eye);
 Host->Eye->GetCameraComponent()->SetFieldOfView(ReefTalk.Fov);
 Unit& Person=ReefTalk.Ash?AshMaster:ReefMaster;
 if(Person.Body)Pose(Person,0);
 ReefTalk=FReefConversation();
}
int FRoadGame::LastMasterChoice()const{
 const FHiddenHunt Hunt(Sheet,ReefTalk.Ash);
 if(Hunt.Closed)return 9863;
 if(Hunt.Won&&Hunt.Given)return 9862;
 return Hunt.Taken?9861:9860;
}
void FRoadGame::LastMasterButton(int Id){
 if(Menu!=LastMasterPage)return;
 const bool Ash=ReefTalk.Ash;
 if(Id==9863||!(Ash?NearAshMaster():NearLastMaster())){SetPage(Play);return;}
 if(Id==9864||Id==9865){
  ReefTalk.Asking=Id==9864;ReefTalk.Elapsed=0;Buttons.Reset();
  if(Ash&&ReefTalk.Asking)Sound(TEXT("bell"));else Chatter(Ash?0:6,true);
  return;
 }
 const FHiddenHunt Hunt(Sheet,Ash);
 const bool SailingAgain=Id==9861&&Hunt.Taken&&Hunt.Won;
 if(ReefTalk.Asking||(Id!=LastMasterChoice()&&!SailingAgain))return;
 SetPage(Play);
 if(Ash){
  if(Id==9860)AcceptAsh();
  if(Id==9861)BoardAsh();
  if(Id==9862)CloseAsh();
 }else{
  if(Id==9860)AcceptReef();
  if(Id==9861)BoardReef();
  if(Id==9862)CloseReef();
 }
}
void FRoadGame::LastMasterInput(FKey Key){
 if(Key==EKeys::Escape)LastMasterButton(ReefTalk.Asking?9865:9863);
 else if(Key==EKeys::One)LastMasterButton(ReefTalk.Asking?9865:9864);
 else if(Key==EKeys::Two&&FHiddenHunt(Sheet,ReefTalk.Ash).Won)LastMasterButton(9861);
 else if(Key==EKeys::Enter||ResolveKey(Key)==10)LastMasterButton(ReefTalk.Asking?9865:LastMasterChoice());
}
