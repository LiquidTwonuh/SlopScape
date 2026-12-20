 // Runtime-only contact state. No raw enemy indices across streamed cells.
 AMillWalker* ClipDash(FVector From,FVector& Delta)const;
 TWeakObjectPtr<AMillWalker> DashFoe;
 TArray<TWeakObjectPtr<AMillWalker>> TrailFoes;
 bool BranchMove=false;
 float DashPower=0;
 void DashStrike(int I,int Code,FVector Delta);
 void DashFollow(int Code);
