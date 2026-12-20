// A moving window of rooted plants. The terrain and its exclusion masks are
// immutable. Only crossed strips need work, even on the largest grass setting.
struct FMeadow
{
 static constexpr int Kinds=6, Regions=7, Tile=32;
 struct FRoot {float Z,Path,Clear,Zone;};
 using FPatch=TArray<UInstancedStaticMeshComponent*>;
 TArray<FRoot> Atlas;
 TArray<TStrongObjectPtr<UStaticMesh>> Models;
 TMap<FIntPoint,FPatch> Live;
 FPatch Pool;
 TArray<FIntPoint> Pending;
 AActor* Owner;
 int Range=13600;
 FVector2D Origin=FVector2D(1.e7,1.e7);

 explicit FMeadow(AActor* Base):Owner(Base){}
 bool Read(FMemoryReader& R){
  const int Size=801*801+275*275;
  if(Models.Num()!=Kinds*Regions||R.TotalSize()-R.Tell()!=Size*sizeof(FRoot))return false;
  Atlas.SetNumUninitialized(Size);
  R.Serialize(Atlas.GetData(),Size*sizeof(FRoot));
  return !R.IsError();
 }
 void SetRange(int NewRange){
  if(Range==NewRange)return;
  Range=NewRange;
  for(auto& Pair:Live)for(auto* C:Pair.Value)C->SetCullDistances(Range*3/4,Range);
  Origin=FVector2D(1.e7,1.e7);
 }

 // X north, Y east. Split along the same SW-NE diagonal as the walk mesh.
 void Populate(FIntPoint Cell){
  auto& Patch=Live.Add(Cell);
  FRandomStream Dice(uint32(Cell.X)*73856093u ^ uint32(Cell.Y)*19349663u ^ 0x9720u);
  TMap<int,TArray<FTransform>> Groups;
  for(int I=0;I<Tile*Tile;++I){
   const double X=Cell.X*Tile+I/Tile+Dice.FRand();
   const double Y=Cell.Y*Tile+I%Tile+Dice.FRand();
   const double Edge=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
   if(Edge<78||Edge>2720)continue;
   const bool Fine=Edge<137;
   const int N=Fine?275:801;
   const double Step=Fine?1.:6.85;
   const double U=X/Step+N/2,V=Y/Step+N/2;
   int Row=int(U),Col=int(V);
   const FRoot* A=Atlas.GetData()+(Fine?801*801:0)+N*Row+Col;
   const auto& B=A[N];
   const auto& C=A[1];
   const auto& D=A[N+1];
   float S=U-Row,T=V-Col;
   auto Interpolate=[&](float a,float b,float c,float d){
    return a*(1-FMath::Max(S,T))+d*FMath::Min(S,T)+b*FMath::Max(S-T,0.f)+c*FMath::Max(T-S,0.f);
   };
   const float Z=Interpolate(A->Z,B.Z,C.Z,D.Z);
   const float Road=Interpolate(A->Path,B.Path,C.Path,D.Path);
   const float Clear=Interpolate(A->Clear,B.Clear,C.Clear,D.Clear);
   if(Z< -4.6f||Clear<0||Road<(Fine?3.12f:4.35f))continue;
   const double Dx=(S>T?B.Z-A->Z:D.Z-C.Z)/Step;
   const double Dy=(S>T?D.Z-B.Z:C.Z-A->Z)/Step;
   const float Grade=Dx*Dx+Dy*Dy;
   if(Grade>.62f)continue;
   const int Zone=int(A[(S>Dice.FRand()?N:0)+(T>Dice.FRand()?1:0)].Zone);
   if(Zone<0||Zone>=Regions)continue;
   // Interleaved drifts, narrow belts of blooms and intermittent hummocks.
   const FVector2D P(X,Y);
   const float Field=FMath::PerlinNoise2D(P*.061);
   const float Drift=FMath::PerlinNoise2D(P*.186+FVector2D(73.2,9.7));
   const float Bloom=FMath::PerlinNoise2D(P*.101+FVector2D(11.6,32.4));
   const float Crown=FMath::PerlinNoise2D(P*.089+FVector2D(94.7,7.2));
   constexpr float Cover[]={.89f,.82f,.38f,.54f,1.08f,.67f,.42f};
   const float Density=Cover[Zone]+.58f*Field+.34f*Drift-.54f*Grade;
   // Blend into the denser hand-planted interior, then thin dry shorelines.
   const float Fringe=FMath::SmoothStep(78.f,116.f,float(Edge))*(.46f+.54f*FMath::SmoothStep(-4.6f,.5f,Z));
   const float Size=Dice.FRandRange(.84f,1.37f)*FMath::Clamp(1.f+.48f*Field+.29f*Drift,.56f,1.55f);
   const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-Dx,-Dy,1).GetSafeNormal());
   auto Put=[&](int Kind,float Scale){
    const FQuat Spin(FVector::UpVector,Dice.FRand()*2*PI);
    Groups.FindOrAdd(Zone*Kinds+Kind).Emplace(Tilt*Spin,FVector(X*100,Y*100,Z*100-1.5),FVector(Scale));
   };
   if(Dice.FRand()<Density*Fringe)Put(Field+.5f*Drift+Dice.FRand()*.42f>.48f?1:0,Size);
   if(FMath::Abs(Bloom)>.28f&&Dice.FRand()<(FMath::Abs(Bloom)-.23f)*1.45f*Cover[Zone])
    Put(Bloom>0?2:3,Dice.FRandRange(.72f,1.19f));
   if(Clear>1.3f&&Road>5.2f&&Crown>.12f&&Dice.FRand()<Crown*.66f*Cover[Zone])
    Put(Crown>.38f&&Road>7&&Dice.FRand()<.33f?5:4,Dice.FRandRange(.78f,1.57f));
  }
  for(auto& Pair:Groups){
   auto* C=Pool.IsEmpty()?Part<UInstancedStaticMeshComponent>(Owner):Pool.Pop(EAllowShrinking::No);
   if(!C->IsRegistered()){
    C->SetCanEverAffectNavigation(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCastShadow(false);
   }
   C->SetStaticMesh(Models[Pair.Key].Get());
   C->SetCullDistances(Range*3/4,Range);
   C->AddInstances(Pair.Value,false,false,false);
   if(!C->IsRegistered())C->RegisterComponent();
   Patch.Add(C);
  }
 }
 void Tick(const FVector& Feet){
  const FVector2D Center(Feet.X*.01,Feet.Y*.01);
  if((Center-Origin).SizeSquared()>36.){
   Origin=Center;
   const double Reach=Range*.01;
   auto Dist=[&](FIntPoint K){
    return (Center-FVector2D((K.X+.5)*Tile,(K.Y+.5)*Tile)).SizeSquared();
   };
   for(auto It=Live.CreateIterator();It;++It){
    if(Dist(It.Key())<=FMath::Square(Reach+56.))continue;
    for(auto* C:It.Value()){C->ClearInstances();Pool.Add(C);}
    It.RemoveCurrent();
   }
   Pending.Reset();
   const int Radius=FMath::CeilToInt((Reach+35.)/Tile);
   for(int I=-Radius;I<=Radius;++I)for(int J=-Radius;J<=Radius;++J){
    FIntPoint K(FMath::FloorToInt(Center.X/Tile)+I,FMath::FloorToInt(Center.Y/Tile)+J);
    if(!Live.Contains(K)&&Dist(K)<FMath::Square(Reach+35.))Pending.Add(K);
   }
   Pending.Sort([&](FIntPoint A,FIntPoint B){return Dist(A)>Dist(B);});
  }
  // On a warp, plant all tiles touching the camera before the first draw.
  // Amortize the outer ring while the player walks.
  for(int I=0;!Pending.IsEmpty();++I){
   auto K=Pending.Last();
   if(I>=2&&(Center-FVector2D((K.X+.5)*Tile,(K.Y+.5)*Tile)).SizeSquared()>32*32)break;
   Populate(Pending.Pop(EAllowShrinking::No));
  }
 }
};

void AMillMode::GrowMeadow(const FVector& Feet)
{
 if(MeadowLayer)MeadowLayer->Tick(Feet);
}
