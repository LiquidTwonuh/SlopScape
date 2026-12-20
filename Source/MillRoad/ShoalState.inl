 // Decorative fish never participate in combat, targeting or saves.
 struct Shoal {
  FVector Center=FVector::ZeroVector;
  float Age=0,Heading=0;
  int Coast=0;
  float Offset=0,Dive=0;
  bool Live=false;
 };
 Shoal Schools[3];
 TArray<Road::Unit> Fish;
 float FishSurvey=0,FishReturn=0;
 bool ShoalJumpCaptured=false;
 void SwimSchools(float D,bool Active);
 void ShoalProof();
