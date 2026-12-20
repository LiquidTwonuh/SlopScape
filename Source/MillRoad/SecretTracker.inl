  const bool Ash=AshTracked();
  const bool Done=(Sheet.Marks&(Ash?Hero::AshClosed:Hero::ReefClosed))!=0;
  const bool Ready=(Sheet.Marks&(Ash?Hero::AshGiven:Hero::StaffGiven))!=0;
  const Col Hue=Ready?Leaf:Gold;
  const V Delta=HuntDestination()-P.Feet();
  const float A=SX-344,B=TrackerTop;
  Box(A,B,317,85,Fade(Deep,.86f));
  Line(A+1,B,A+1,B+85,Hue,2.5f);
  Label(Done?TEXT("COMPLETE"):Ready?TEXT("READY TO TURN IN"):Ash||(Sheet.Marks&Hero::ReefChart)?TEXT("ACTIVE    /    HUNT"):TEXT("QUEST AVAILABLE"),A+14,B+17,14,Hue,0,true,205);
  Label(Ash?TEXT("Heart of Adamant"):TEXT("One Last Hunt"),A+14,B+40,18,Ivory,0,true,286);
  Label(ReefGoal(),A+14,B+65,15,Ivory,0,false,286);
  Label(N(FMath::RoundToInt(Delta.Size()*.01))+TEXT(" m"),A+276,B+17,14,Ivory,2,true,52);
  const V Bearing=Dir(Delta.Rotation().Yaw-Yaw);
  for(float Sign:{-1.f,1.f}){
   const V Wing=Dir(Bearing.Rotation().Yaw+Sign*140);
   Line(A+296+Bearing.Y*10,B+17-Bearing.X*10,A+296+Wing.Y*8,B+17-Wing.X*8,Hue,2.4f);
  }
