// Hero, live wardrobe view and co-op partner own separate cosmetic histories.
// No speculative state in the save, movement controller or network packet.
 static constexpr int CapeRows=6,CapeCols=3,CapeBoneCount=21+(CapeRows-1)*CapeCols;
 struct FCapeHistory {
  FVector Node[CapeRows][CapeCols],Speed[CapeRows][CapeCols];
  FVector LastRoot=FVector::ZeroVector,LastVelocity=FVector::ZeroVector;
  FQuat LastBasis=FQuat::Identity;
  bool Ready=false;
 };
 FCapeHistory Capes[3];
 FQuat CapeBasis=FQuat::Identity;
 float CapeDt=0;
 void FoldCape(Road::Unit& U,TArray<FTransform>& CS);
 void CapeProof();
