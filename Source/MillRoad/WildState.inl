 // The ten roaming slots are keyed by group so a streamed patrol can
 // remove or swap combat entries without invalidating a wildlife index.
 FRandomStream WildRand{971831};
 int WildCursor=0;
 float WildReturn[7][10]={};
 float WildSurvey=0,WildChorus=.6f,WildAlarmSound=0;
 void WildPose(Road::Unit& U,float D);
 void WildTick(float D,bool Active);
 void WildSpawn(int Slot,FVector Origin);
 bool WildSpot(FVector& At,int Model)const;
 void WildStep(int I,float D);
 void WildSleep(Road::Unit& U);
 void WildReward(int I);
 void WildCall(int Kind,float Gain);
 void WildlifeProof();

 int CopperFirst=INDEX_NONE;
 void OutpostArt(int Post,FVector Center,FVector Face,int Tier);
 void CopperRoutes();
 void CopperSpawn(int Index);
 FVector CopperPatrol(const Road::Unit& U)const;
 void CopperProof();
