// Keep the actor rather than a Units index. Streaming can swap an unrelated
// enemy into the same slot while the marker is visible.
int FRoadGame::PingTarget(const FEnemyMark& Mark)const{
 if(Mark.Until<=Time)return -1;
 const AActor* Marked=Mark.Actor.Get();
 if(!Marked||Marked->IsHidden())return -1;
 for(int I=1;I<Units.Num();++I){
  const auto& U=Units[I];
  if(U.Body==Marked)return U.Dead()||U.HP<=0?-1:I;
 }
 return -1;
}
void FRoadGame::TickPing(){
 if(Flying||AtSea||(CampActive()&&!CampOnline())){
  OwnPing=FriendPing=FEnemyMark();return;
 }
 if(PingTarget(OwnPing)<0)OwnPing=FEnemyMark();
 if(PingTarget(FriendPing)<0)FriendPing=FEnemyMark();
}
void FRoadGame::PingEnemy(){
 if(Menu!=Play||Flying||AtSea||Time<PingReady||Units.IsEmpty()||Units[0].Dead()||(CampActive()&&!CampOnline()))return;
 PingReady=Time+.35f;
 int Width,Height;PC->GetViewportSize(Width,Height);
 int SelectedEnemy=-1;double Best=1.e9;
 const V Eye=Host->Eye->GetActorLocation();
 for(int I=1;I<Units.Num();++I){
  const auto& U=Units[I];
  if(U.Dead()||U.HP<=0||U.Body->IsHidden()||(U.Wild()&&!U.Aggro))continue;
  const V AimAt=U.Feet()+Up*(U.Wild()?U.AimHeight():U.Wolf()?67:98*U.Size());
  FVector2D Screen;
  if(!PC->ProjectWorldLocationToScreen(AimAt,Screen)||Screen.X<0||Screen.Y<0||Screen.X>Width||Screen.Y>Height)continue;
  const double Range=V::Dist(Eye,AimAt);
  const double Error=(Screen-FVector2D(Width*.5,Height*.5)).Size();
  if(Range>9000||(!CampActive()&&I!=Locked&&Error>Height*.28))continue;
  const double Weight=Error+.006*Range-(I==Locked?Height*.06:0.);
  if(Weight<Best&&Visible(Eye,AimAt)){Best=Weight;SelectedEnemy=I;}
 }
 if(SelectedEnemy<0){Notice(TEXT("Aim at an enemy"),FString(),.7f);return;}
 OwnPing.Actor=Units[SelectedEnemy].Body;OwnPing.Until=Time+PingLife;
 if(CampOnline()){
  auto& Msg=Camp->Send;
  Msg.PingSeq=Msg.PingSeq%999999+1;
  Msg.PingRound=CampHosting()?Msg.Round:Camp->Remote.Round;
 }
 Sound(TEXT("point"),.36f);
}
