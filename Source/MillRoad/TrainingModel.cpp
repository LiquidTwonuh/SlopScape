#include "ProceduralMeshComponent.h"
#include "Road.h"
#include "WorldPaint.h"
using namespace Road;

namespace {
// All measurements start at the foot of the post. The painted face points
// along local +X. Build once, with hard normals on the adze-cut timbers.
struct FPracticePost {
 TArray<V> Vertices,Normals;
 TArray<FColor> Dyes;
 TArray<int32> Indices;
 using Tone=FLinearColor;
 void Face(V A,V B,V C0,V Outside,Tone Pigment){
  V N=((C0-A)^(B-A)).GetSafeNormal();
  if((N|Outside)<0){Swap(B,C0);N=-N;}
  const FColor Color=Pigment.ToFColor(false);
  for(V P:{A,B,C0}){
   Indices.Add(Vertices.Add(P));Normals.Add(N);Dyes.Add(Color);
  }
 }
 void Piece(V A,V B,double R0,double R1,Tone Dye,int Sides=7,double Depth=1.){
  const V Along=(B-A).GetSafeNormal();
  const V Radial=FMath::Abs(Along.Z)>.94?Front:((Along^Up).GetSafeNormal());
  const V X=V::VectorPlaneProject(Radial,Along).GetSafeNormal()*Depth;
  const V Y=(Along^X).GetSafeNormal();
  V Prev=X;
  for(int I=1;I<=Sides;++I){
   const float T=I*(2*PI/Sides);
   const V Next=X*C(T)+Y*S(T);
   const V P=A+Prev*R0,Q=A+Next*R0,R=B+Next*R1,W=B+Prev*R1;
   const Tone Fiber=Dye*(.92f+.055f*((I*7+2)%4));
   Face(P,Q,R,Prev+Next,Fiber);Face(R,W,P,Prev+Next,Fiber);
   Face(P,Q,A,-Along,Dye);Face(R,W,B,Along,Dye);
   Prev=Next;
  }
 }
 void Build(int Station){
  const Tone Oak=Ink("62391e"),Bark=Ink("402619"),Cut=Ink("a56937");
  const Tone Hemp=Ink("cb9149"),Twine=Ink("f1c577"),Straw=Ink("e6aa41");
  const Tone Sack=Ink("b88248"),Linen=Ink("efd398"),Tar=Ink("281a17");
  const Tone Paint=Ink("bb2f1d"),Chalk=Ink("ffe4a9");
  const Tone Sashes[]={Ink("b73923"),Ink("255773"),Ink("78435e")};
  const Tone Cloth=Sashes[FMath::Clamp(Station,0,2)];
  // Splayed split logs and a pegged central tenon.
  Piece(V(-6,0,-4),V(-6,0,168),9,6,Oak,8);
  for(int I=0;I<4;++I){
   const V End=Dir(45+90*I)*43+V(-6,0,3);
   Piece(End,V(-6,0,5),6,8,Bark,5);
   Piece(End,V(-6,0,37),5,4,Cut,5);
   Piece(End+Up*6,End-Up*3,2.4,2,Oak,5);
  }
  for(int I=0;I<4;++I)Piece(V(-6,0,34+3*I),V(-6,0,37+3*I),10,10,Hemp,9);
  // The hands are bundles of straw lashed over a crooked crosspiece.
  for(int Side:{-1,1}){
   auto Arm=[Side](double Y){return V(-4,Y*Side,127-Y*.082);};
   Piece(Arm(0),Arm(86),8,4.5,Oak);
   Piece(Arm(23),Arm(49),13,9,Sack,9);
   Piece(Arm(42),Arm(49),11,10,Cloth,9);
   for(int I=0;I<10;++I){
    const V Bristle=V(C(I*2.4f),0,S(I*2.4f));
    Piece(Arm(54)+Bristle*4,Arm(77+I*5%11)+Bristle*(7+I%4),2,1.1,
          I%3?Straw:Twine,4);
   }
   Piece(Arm(55),Arm(70),8,9,Hemp);
   for(int I=0;I<3;++I)Piece(Arm(60+I*3),Arm(62+I*3),9.6,9.8,Bark,8);
  }
  // Stuffed linen tapers at the waist. Leave a ragged straw skirt below.
  for(int I=0;I<27;++I){
   const V Axis=Dir(I*360.f/27);
   Piece(Axis*18+Up*78,Axis*(20+I%5)+Up*(58-I*7%13),3.3,1.4,
         I%3?Straw:Twine,4);
  }
  auto Wrap=[&](double Z,double End,double R0,double R1,Tone Dye){
   Piece(Up*Z,Up*End,R0,R1,Dye,14,.78);
  };
  Wrap(65,83,22,29,Sack);
  Wrap(83,122,29,34,Hemp);
  Wrap(122,138,34,22,Sack);
  Wrap(66,80,24,29,Cloth);
  Wrap(69,72,26,27,Twine);Wrap(73,76,27,28,Hemp);
  Wrap(132,145,28,18,Cloth);
  for(int I=0;I<2;++I){
   const V Knot(11,20,136);
   const V Tip(21+4*I,32+9*I,102+12*I);
   Face(Knot,Tip,Tip-Right*10,Front,Cloth);
   Face(Knot,Knot-Right*9,Tip-Right*10,Front,Cloth);
  }
  // Round painted target with a dark timber edge and four iron tacks.
  auto Disk=[&](double X,double End,double Radius,Tone Dye){
   Piece(V(X,0,105),V(End,0,105),Radius,Radius,Dye,20);
  };
  Disk(18,27,26,Bark);
  Disk(27,28,23,Chalk);Disk(28,29,18,Paint);
  Disk(29,30,12,Chalk);Disk(30,31,6.8,Paint);
  for(int I=0;I<4;++I){
   const V Pin(27,17.1*C(I*PI*.5f+.7854f),105+17.1*S(I*PI*.5f+.7854f));
   Piece(Pin,Pin+Front*3,1.5,1,Tar,6);
  }
  // Sackcloth head, crossed stitches and the tied top of the bag.
  Wrap(141,150,11,17,Linen);Wrap(150,169,17,18,Linen);
  Wrap(169,178,18,8,Sack);Wrap(166,172,19,17,Cloth);
  Wrap(177,181,9,8,Oak);Wrap(181,188,6,11,Hemp);
  for(int Side:{-1,1}){
   const V Eye(12.8,Side*6,160);
   for(int Slant:{-1,1}){
    const V Stitch(-Side*1.1,2.5,Slant*3);
    Piece(Eye-Stitch,Eye+Stitch,1,1,Tar,4);
   }
  }
  Piece(V(12.7,-5,150),V(12.7,5,151),.95,.95,Tar,4);
 }
};
}

void FRoadGame::PoseDummy(Unit& U,float){
 if(!U.DummyMesh){
  FPracticePost Post;
  Post.Build(U.Dummy);
  auto* Mesh=NewObject<UProceduralMeshComponent>(U.Body);
  Mesh->SetupAttachment(U.Body->GetRootComponent());
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);
  Mesh->SetMaterial(0,SummerPaint(Host));
  U.Body->AddInstanceComponent(Mesh);
  Mesh->RegisterComponent();
  Mesh->CreateMeshSection(0,Post.Vertices,Post.Indices,Post.Normals,{},Post.Dyes,{},false);
  U.DummyMesh=Mesh;
 }
 U.Body->SetActorRotation(FRotator(0,U.Yaw,0));
 // Rock around the post's foot. The collision capsule stays fixed.
 const float Load=Sat(U.React);
 U.DummyMesh->SetRelativeLocationAndRotation(
  -Up*(U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.9),
  FRotator(4*Load,1.6f*Load*S(8*Load),0));
 U.Posed=true;
}
