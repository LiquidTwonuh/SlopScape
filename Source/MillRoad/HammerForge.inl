// The three copies share one design. Bake once on the first summon. Only
// their transforms and trails change with the combat clock. Local +X is
// the striking direction, +Y the seal face and -Z the haft.
void FRoadGame::ForgeHammers(){
 TArray<V> Points,Normals;
 TArray<FColor> Colors;
 TArray<int32> Tris;
 const auto Iron=Ink("38273b"),Leather=Ink("6d3432"),Brass=Ink("b35a1d"),
  Gold=Ink("ffa92f"),Light=Ink("ffe285"),Ivory=Ink("fff6cd"),Fire=Ink("ff720e");
 auto Face=[&](V Core,V A,V B,V D,FLinearColor Tint){
  V Normal=((D-A)^(B-A)).GetSafeNormal();
  if((Normal|(A-Core))<0){Swap(B,D);Normal=-Normal;}
  for(V Pt:{A,B,D}){
   Tris.Add(Points.Num());Points.Add(Pt);Normals.Add(Normal);Colors.Add(Tint.ToFColor(false));
  }
 };
 // Eight-sided turning, from the leather grip to the flared pommel.
 auto Turn=[&](float Bottom,float Top,float Low,float High,FLinearColor Tint){
  V Mid=Up*((Bottom+Top)*.5);
  for(int I=0;I<8;++I){
   V Side=Dir(45*I+22.5f),EdgeDir=Dir(45*I+67.5f);
   V A=Up*Bottom+Side*Low,B=Up*Bottom+EdgeDir*Low,D=Up*Top+EdgeDir*High,E=Up*Top+Side*High;
   Face(Mid,A,B,D,Tint);Face(Mid,D,E,A,Tint);
   Face(Mid,A,B,Up*Bottom,Tint);Face(Mid,D,E,Up*Top,Tint);
  }
 };
 Turn(-73,-63,2.7,7.5,Gold);
 Turn(-63.1,-60,7.5,6,Light);
 Turn(-60.1,-17,4,4,Iron);
 for(int I=0;I<6;++I)Turn(-58+5*I,-54+5*I,4.45,4.8,I%2?Leather:Brass);
 Turn(-29,-25,5.5,6.4,Light);
 Turn(-25.1,-9,5.6,10.5,Brass);
 Turn(-22,-14,8,12,Gold);
 Turn(-16,-10,11,11,Light);
 Turn(11,16,9,7,Gold);
 Turn(15.9,19,5,2,Light);
 // Broad double bell. Leave a dark groove behind each ivory striking face.
 auto Bell=[&](float Left,float RightX,float Depth,float Height,float Bevel,FLinearColor Tint){
  V Core=Front*((Left+RightX)*.5);
  const V Section[]={{0,-Depth+Bevel,Height},{0,Depth-Bevel,Height},{0,Depth,Height-Bevel},
   {0,Depth,-Height+Bevel},{0,Depth-Bevel,-Height},{0,-Depth+Bevel,-Height},
   {0,-Depth,-Height+Bevel},{0,-Depth,Height-Bevel}};
  for(int I=0;I<8;++I){
   const V P=Section[I],Q=Section[(I+1)%8];
   V A=P+Front*Left,B=Q+Front*Left,D=Q+Front*RightX,E=P+Front*RightX;
   const auto Tone=I%2?Light:Tint;
   Face(Core,A,B,D,Tone);Face(Core,D,E,A,Tone);
   Face(Core,A,B,Front*Left,Tint);Face(Core,D,E,Front*RightX,Tint);
  }
 };
 Bell(-29,29,10,12,3,Iron);
 Bell(-19,19,11,13,3.4,Brass);
 for(int Sign:{-1,1}){
  Bell(18*Sign,22*Sign,12,14,4,Light);
  Bell(24*Sign,30*Sign,13,16,4,Gold);
  Bell(29.5*Sign,32.5*Sign,12,15,3,Iron);
  Bell(32*Sign,34*Sign,10,13,3,Ivory);
  // Gilt eight-point sun with a raised amber lens on both sides.
  const V Toward=Right*Sign;
  auto Facets=[&](float Base,float Tip,float Wide,float Tall,FLinearColor Tint,FLinearColor EdgeColor){
   const V Core=Toward*(Base-2);
   auto Ray=[&](int I){
    float Scale=I%2?.51f:I%4?.78f:1.f;
    return Toward*Base+Front*(Wide*Scale*C(I*PI/8))+Up*(Tall*Scale*S(I*PI/8));
   };
   for(int I=0;I<16;I++)Face(Core,Ray(I),Ray(I+1),Toward*Tip,I%2?Tint:EdgeColor);
  };
  Facets(11.2f,15,18,12,Light,Gold);
  Facets(14,17,9,8,Fire,Ivory);
 }
 auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Enamel.M_Enamel"));
 for(auto& ArmMesh:HammerMeshes){
  ArmMesh=NewObject<UProceduralMeshComponent>(Host);
  ArmMesh->SetMobility(EComponentMobility::Movable);
  ArmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  ArmMesh->SetCanEverAffectNavigation(false);
  ArmMesh->SetCastShadow(false);
  ArmMesh->SetVisibility(false);
  ArmMesh->SetMaterial(0,Enamel);
  ArmMesh->CreateMeshSection(0,Points,Tris,Normals,{},Colors,{},false);
  Host->AddInstanceComponent(ArmMesh);ArmMesh->RegisterComponent();
 }
}
