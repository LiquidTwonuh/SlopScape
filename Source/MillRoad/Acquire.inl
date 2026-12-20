void FRoadGame::Acquire(bool Reverse){
 const V Origin=Units[0].Feet()+Up*95;
 const bool Soft=SoftTarget();
 const float Reach=Soft?3650.f:Sheet.Style()==3?ShadowReach:1800.f;
 int Width,Height;PC->GetViewportSize(Width,Height);
 const bool Cycling=Locked>0&&Units.IsValidIndex(Locked);
 FVector2D Current=FVector2D::ZeroVector;int Best=-1;double Score=1e9;
 auto Center=[](const Unit& U){return U.Feet()+Up*(U.Wild()?U.AimHeight():U.Wolf()?67:98*U.Size());};
 bool FromLock=Cycling&&PC->ProjectWorldLocationToScreen(Center(Units[Locked]),Current);
 for(int I=1;I<Units.Num();I++){
  const auto& U=Units[I];if(U.Dead()||I==Locked)continue;
  const V Spot=Center(U);
  float Range=V::Dist(Origin,Spot);
  FVector2D Point;
  if(Range>Reach||!PC->ProjectWorldLocationToScreen(Spot,Point)||Point.X<0||Point.X>Width||Point.Y<0||Point.Y>Height)continue;
  if(!Visible(Host->Eye->GetActorLocation(),Spot)||!Visible(Origin,Spot))continue;
  double Weight=(Point-FVector2D(Width*.5,Height*.5)).Size()+Width*.16*Range/Reach;
  if(FromLock){
   double Delta=(Point.X-Current.X)*(Reverse?-1:1);
   if(Delta<=0)Delta+=Width;
   Weight=Delta+.06*FMath::Abs(Point.Y-Current.Y);
  }
  if(!Cycling&&U.Wild()&&!U.Aggro)Weight+=Width*2;
  if(Weight<Score){Score=Weight;Best=I;}
 }
 Locked=Best;Flick=FlickTime=HiddenFor=0;
 if(Best<0&&!Cycling)Notice(TEXT("No target in sight"),FString(),.72f);
}
