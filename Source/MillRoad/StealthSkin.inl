// Only the opaque enamel has a cooked skeletal permutation. Use the
// existing joint-mounted outfit for the translucent pass. Its source
// meshes keep CPU-readable triangles for the normal tailoring path.
void VeilHero(Unit& U,bool Concealed){
 static const FName Mantle(TEXT("MillStealth"));
 auto* BodyMesh=U.Body->GetMesh();
 if(BodyMesh->ComponentHasTag(Mantle)==Concealed)return;
 UMaterialInterface* Paint=nullptr;
 if(Concealed){
  Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Spell.M_Spell"));
  if(!Paint)return;
 }
 auto DressShadow=[&](UStaticMeshComponent* Piece,bool Blade){
  if(!Piece)return;
  UProceduralMeshComponent* Shade=nullptr;
  for(USceneComponent* Child:Piece->GetAttachChildren()){
   if(Child&&Child->ComponentHasTag(Mantle)){
    Shade=Cast<UProceduralMeshComponent>(Child);
    break;
   }
  }
  if(!Concealed){
   if(Shade)Shade->SetVisibility(false);
   if(Blade)Piece->SetVisibility(true);
   return;
  }
  UStaticMesh* Source=Piece->GetStaticMesh();
  if(!Source)return;
  // Cache one copy per body part. Swapping gear only recuts the changed
  // pieces, and no geometry or texture data needs streaming during play.
  if(!Shade){
   Shade=NewObject<UProceduralMeshComponent>(U.Body);
   Shade->ComponentTags.Add(Mantle);
   Shade->SetupAttachment(Piece);
   Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Shade->SetCanEverAffectNavigation(false);
   Shade->SetCastShadow(false);
   Shade->SetMaterial(0,Paint);
   U.Body->AddInstanceComponent(Shade);
   Shade->RegisterComponent();
  }
  if(!Shade->ComponentHasTag(Source->GetFName())){
   const auto& Geometry=Source->GetRenderData()->LODResources[0];
   const auto& VB=Geometry.VertexBuffers;
   const int Count=Geometry.GetNumVertices();
   TArray<V> Points,Normals;
   TArray<FColor> Colors;
   TArray<int32> Faces;
   Points.Reserve(Count);Normals.Reserve(Count);Colors.Reserve(Count);
   for(int I=0;I<Count;++I){
    const V P(VB.PositionVertexBuffer.VertexPosition(I));
    const FVector4f Normal=VB.StaticMeshVertexBuffer.VertexTangentZ(I);
    const V N(Normal.X,Normal.Y,Normal.Z);
    Points.Add(P);Normals.Add(N);
    // The centre of the spell brush multiplies linear paint by 5.7.
    // Cool glints pick out the shoulders, blades and upper edges.
    const int Glint=FMath::RoundToInt(4.*FMath::Max(0.,N.Z));
    Colors.Add(Blade?FColor(8,6,16,123):
       FColor(1+Glint,1+Glint,3+2*Glint,68+3*Glint));
   }
   Faces.Reserve(Geometry.IndexBuffer.GetNumIndices());
   for(int I=0;I<Geometry.IndexBuffer.GetNumIndices();++I)Faces.Add(Geometry.IndexBuffer.GetIndex(I));
   // Zero brush coordinate selects the full-strength, constant-alpha
   // centre. M_Spell depth-fades into the floor and tests scene depth.
   Shade->CreateMeshSection(0,Points,Faces,Normals,{},Colors,{},false);
   Shade->ComponentTags.SetNum(1);
   Shade->ComponentTags.Add(Source->GetFName());
  }
  if(Blade)Piece->SetVisibility(false);
  Shade->SetVisibility(true);
 };
 for(auto* JointPiece:U.Mesh)DressShadow(JointPiece,false);
 DressShadow(U.Weapon,true);
 DressShadow(U.Off,true);
 if(Concealed)BodyMesh->ComponentTags.Add(Mantle);
 else BodyMesh->ComponentTags.Remove(Mantle);
 BodyMesh->SetVisibility(!Concealed);
}
