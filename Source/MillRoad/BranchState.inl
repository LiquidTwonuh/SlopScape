// Runtime-only art state. No enemy indices survive a region transition.
 struct BranchWave {
  FVector Point;
  float Radius,Delay,Period,Scale;
  int Code,Left;
 };
 TArray<BranchWave> BranchWaves;
 bool BranchCrit=false;
 int BranchCounter=-1;
 float BranchCounterTime=0,BranchStepTime=0;
 FVector BranchStride=FVector::ZeroVector;
 void BranchGuard(int Index,float Damage);
 void BranchSummon(FVector Pos);
 void BranchReset();
