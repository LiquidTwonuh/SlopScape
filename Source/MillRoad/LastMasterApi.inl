 // Hester is independent of the seven regional contract lists.
 static constexpr int LastMasterPage=Road::Training+1;
 Road::Unit ReefMaster,AshMaster;
 struct FReefConversation {
  FTransform Eye,Head;
  float Fov=0,Elapsed=0;
  bool HidePlayer=false,Asking=false,Ash=false;
 } ReefTalk;
 void SpawnLastMaster();
 void SpawnAshHollow();
 void LastMasterTick(float Dt);
 FVector LastMasterApproach()const;
 FVector AshApproach()const;
 bool NearLastMaster()const;
 bool NearAshMaster()const;
 void LastMasterHint();
 bool LastMasterUse();
 int LastMasterChoice()const;
 void LastMasterButton(int Id);
 void LastMasterInput(FKey Key);
 void LastMasterExit();
