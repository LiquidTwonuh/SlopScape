  {
   const int AllyTarget=PingTarget(FriendPing);
   const int MarkIndex=AllyTarget>0?AllyTarget:PingTarget(OwnPing);
   if(MarkIndex>0){
    const auto& Marked=Units[MarkIndex];
    const V MarkFeet=Marked.Feet();
    const V MarkHead=MarkFeet+Up*(Marked.Wild()?Marked.AimHeight()*2+52:Marked.Wolf()?161:217*Marked.Size());
    const V DeltaToMark=MarkFeet-P.Feet();
    FVector2D MarkAt;
    if(Project(MarkHead,MarkAt)&&MarkAt.X>96&&MarkAt.X<SX-96&&MarkAt.Y>170&&MarkAt.Y<SY-118&&Visible(Host->Eye->GetActorLocation(),MarkHead)){
     MarkAt.Y-=54;
    }else{
     const V Bearing=Dir(DeltaToMark.Rotation().Yaw-Yaw);
     MarkAt=FVector2D(M+Bearing.Y*(M-88),VCenter-Bearing.X*(VCenter-162));
    }
    const Col MarkInk=AllyTarget>0?Leaf:Gold;
    const float MarkX=MarkAt.X,MarkY=MarkAt.Y;
    const FString MarkName=AllyTarget>0?TEXT("Ally ping"):TEXT("Ping");
    const FString DistText=N(FMath::RoundToInt(DeltaToMark.Size()*.01))+TEXT(" m");
    const float HalfWidth=AllyTarget>0?71.f:53.f;
    Box(MarkX-HalfWidth,MarkY-13,HalfWidth*2,26,Fade(Deep,.93));
    Gem(MarkX-HalfWidth+13,MarkY,5,MarkInk,2);
    Label(MarkName+TEXT("   ")+DistText,MarkX+7,MarkY,15,MarkInk,1,true,HalfWidth*2-24);
    Line(MarkX-8,MarkY+14,MarkX,MarkY+21,MarkInk,3);
    Line(MarkX,MarkY+21,MarkX+8,MarkY+14,MarkInk,3);
   }
  }
