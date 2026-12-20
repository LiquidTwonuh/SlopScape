// Uses Valley's vertex-painted mesh builder. Each pickup has one static
// component, including bundles. The world owns a single mesh per material.
#include "FieldDrops.h"

namespace {
struct FFieldModel {
 using V=FVector;
 TArray<FPaintTriangle> Faces;

 // Stamp consumes east / north / height in metres. The shapes below are
 // authored in engine coordinates and centimetres, in their resting pose.
 void Face(V A,V B,V C,V Out,uint32 RGB){
  const V N=(C-A)^(B-A);
  if(N.SizeSquared()<.000001)return;
  if((N|Out)<0)Swap(B,C);
  Faces.Add({{float(A.Y*.01),float(A.X*.01),float(A.Z*.01),
              float(B.Y*.01),float(B.X*.01),float(B.Z*.01),
              float(C.Y*.01),float(C.X*.01),float(C.Z*.01)},
             uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255});
 }
 void Quad(V A,V B,V C,V D,V Out,uint32 RGB){
  Face(A,B,C,Out,RGB);Face(A,C,D,Out,RGB);
 }
 void Tube(V A,V B,double R,double EndR,uint32 RGB,uint32 Cap=0,int Sides=8){
  const V Axis=(B-A).GetSafeNormal();
  V X,Y;Axis.FindBestAxisVectors(X,Y);
  auto At=[&](int I){
   double T=2.*UE_DOUBLE_PI*(I%Sides)/Sides;
   return X*FMath::Cos(T)+Y*FMath::Sin(T);
  };
  for(int I=0;I<Sides;I++){
   const V L=At(I),H=At(I+1);
   Quad(A+L*R,B+L*EndR,B+H*EndR,A+H*R,L+H,RGB);
   Face(A,A+L*R,A+H*R,-Axis,Cap?Cap:RGB);
   Face(B,B+L*EndR,B+H*EndR,Axis,Cap?Cap:RGB);
  }
 }
 void Pebble(V Center,V Extent,uint32 RGB,int Sides=8){
  auto At=[&](int I,int J){
   const double Z=J*.5;
   const double Radius=FMath::Sqrt(1.-Z*Z);
   return Center+Extent*(Road::Dir(360.f*(I%Sides)/Sides)*Radius+Road::Up*Z);
  };
  for(int I=0;I<Sides;++I)for(int J=-2;J<2;++J){
   const V A=At(I,J),B=At(I+1,J),C=At(I+1,J+1),D=At(I,J+1);
   Quad(A,B,C,D,A+B+C+D-Center*4,RGB);
  }
 }
 void Blade(V Base,V Tip,double Width,uint32 Light,uint32 Dark){
  const V Across=Road::Flat(Tip-Base).GetSafeNormal();
  const V Mid=Base+(Tip-Base)*.48;
  const V Offset=(Across^Road::Up)*Width;
  const V Ridge=Mid+Road::Up*(Width*.55);
  Face(Base,Mid+Offset,Ridge,Road::Up,Light);Face(Tip,Mid+Offset,Ridge,Road::Up,Light);
  Face(Base,Mid-Offset,Ridge,Road::Up,Dark);Face(Tip,Mid-Offset,Ridge,Road::Up,Dark);
  Quad(Base,Mid+Offset,Tip,Mid-Offset,-Road::Up,Dark);
 }
 void Bone(V A,V B){
  const V Axis=(B-A).GetSafeNormal();
  const V Side=(Axis^Road::Up).GetSafeNormal();
  Tube(A+Axis*6,B-Axis*6,3.25,2.9,0xffebb6);
  for(int Sign:{-1,1}){
   const V End=Sign>0?B:A;
   Tube(End-Axis*Sign*8,End,3,5.4,0xeccf94);
   for(int Half:{-1,1})
    Pebble(End+Side*Half*2.9,V(4.6,4.5,5.3),Half<0?0xfff2cb:0xffe4a7);
  }
 }
 void Bar(V Base){
  using namespace Road;
  const V X=Front*17,Y=Right*7,U=Up*8;
  Quad(Base-X-Y,Base-X+Y,Base+X+Y,Base+X-Y,-Up,0x984c25);
  Quad(Base+U-X*.85-Y*.76,Base+U-X*.85+Y*.76,Base+U+X*.85+Y*.76,Base+U+X*.85-Y*.76,Up,0xffce73);
  for(int I:{-1,1}){
   Quad(Base-X+Y*I,Base+X+Y*I,Base+U+X*.85+Y*I*.76,Base+U-X*.85+Y*I*.76,Y*I,0xe1873b);
   Quad(Base-Y+X*I,Base+Y+X*I,Base+U+Y*.76+X*I*.85,Base+U-Y*.76+X*I*.85,X*I,0xb65928);
  }
  Tube(Base+U,Base+U*1.08,4,3,0xa95427,0xdb782e,4);
 }
 void Build(int Id){
  using namespace Road;
  using namespace Road::Harvest;
  switch(Id){
  case Bones:
   Bone(V(-22,-14,5),V(20,15,5));
   Bone(V(-20,15,7),V(21,-14,16));
   break;
  case Logs:
   for(V Mid:{V(-2,-8,7),V(1,8,7),V(0,0,20)}){
    Tube(Mid-Front*22,Mid+Front*22,7,7.6,0x874825,0xeeb975,10);
    for(int I:{-1,1}){
     const V End=Mid+Front*I*22;
     Tube(End,End+Front*I*.3,4.5,4.5,0xc77a3c,0xd99448);
     Tube(Mid+Front*I*10,Mid+Front*I*12,8,8,0xefca80);
    }
   }
   break;
  case Ore:
  case Coal:{
   const bool Rich=Id==Ore;
   Pebble(V(-7,2,10),V(14,14,11),Rich?0x485769:0x242438,5);
   Pebble(V(8,6,8),V(13,9,9),Rich?0x627289:0x353349,6);
   Pebble(V(4,-9,5),V(13,8,6),Rich?0x596678:0x20212b,5);
   if(Rich){
    Tube(V(-4,2,11),V(3,0,25),7,4,0xe38744,0xffc672,5);
    Tube(V(8,4,11),V(15,9,19),4,3,0xc46735,0xffb95d,5);
    Tube(V(-3,-7,8),V(-1,-12,15),4,2,0xf3a05f,0xffc672,5);
   }else Pebble(V(-2,-2,16),V(10,9,8),0x3f4059,5);
   break;
  }
  case Fish:
   Pebble(V(1,0,7),V(22,10,7),0x3698af,10);
   Pebble(V(3,-4,7),V(19,6.5,6),0xcaecdf);
   for(int I:{-1,1})Blade(V(-13,0,5),V(-29,I*11,3),5,0x5cceb8,0x246889);
   Pebble(V(13,1,13),V(2.4,2.4,1.4),0xfcd982);
   Pebble(V(13,1,14),V(1.5,1.5,1),0x182f47);
   break;
  case Herbs:
  case Feathers:{
   const bool Leaf=Id==Herbs;
   for(int I=-2;I<=2;++I){
    const V Base(-21,I*2,4),Tip(20-FMath::Abs(I)*2,I*9,17-FMath::Abs(I)*4);
    const V Stem=Base+(Tip-Base)*.25;
    Tube(Base,Tip,1.1,.4,Leaf?0x7f9833:0xd8a859);
    Blade(Stem,Tip,Leaf?7:5,Leaf?0x98dd50:0xfff2d2,Leaf?0x3a9145:0xa1cde0);
    if(Leaf&&I%2==0)Pebble(Tip,V(3.8,3.8,3.8),0xc182ec,5);
   }
   Tube(V(-16,0,5),V(-12,0,6),6,7,0xbd7334);
   break;
  }
  case Hides:{
   const V Rim[]={{-23,-17,5},{-10,-12,4},{4,-14,4},{23,-18,2},{16,0,5},{21,17,3},
                  {5,13,4},{-10,14,4},{-24,18,3},{-17,0,6}};
   for(int I=0;I<10;++I){
    const V A=Rim[I],B=Rim[(I+1)%10];
    Face(A,B,Up*11,Up,0xb66832);Face(A,B,V::ZeroVector,-Up,0xd99550);
    Quad(A,B,B*.8+Up*3,A*.8+Up*3,Up,0xf4c484);
   }
   Tube(V(-16,-17,10),V(-16,17,10),7,7,0x86401e,0xf3ba72);
   for(int I:{-1,1})Tube(V(-16,I*6,10),V(-16,I*9,10),7.5,7.5,0x482822);
   break;
  }
  case Meals:
   Tube(V::ZeroVector,Up*6,14,19,0x9e5632,0xe3a85c,12);
   Pebble(V(1,1,11),V(17,10,8),0xe09030);
   for(int I=-1;I<=1;++I)Tube(V(I*7-2,-6,17),V(I*7+2,6,17),1.5,1,0xffda72);
   Blade(V(7,-6,8),V(-6,-17,12),4,0xb3db4a,0x749534);
   break;
  case Relics:
   Tube(V::ZeroVector,Up*5,17,20,0x714219,0xffbc49,8);
   Tube(Up*5,Up*8,17,16,0xd68627,0x38537d,8);
   Tube(Up*8,Up*17,13,4,0x26c9cf,0xadffff,4);
   for(int I=0;I<4;++I)Pebble(Dir(I*90.f)*14+Up*8,V(2.9),0xffe594,5);
   break;
  case Ingots:
   Bar(Right*7.5);Bar(-Right*7.5);Bar(Up*9);
   break;
  case Cord:
   for(int I=0;I<24;++I){
    const V A=Dir(I*30.f)*16+Up*(3+I*.45);
    const V B=Dir((I+1)*30.f)*16+Up*(3+(I+1)*.45);
    Tube(A,B,3.3,3.3,I%2?0xffcc7c:0xd6954f,0,6);
   }
   Tube(V(16,-3,2),V(16,-3,15),5,5,0x884422);
   Tube(V(16,0,14),V(24,16,3),3,2.5,0xf0b560);
   break;
  case GameMeat:
   Pebble(V(-3,0,9),V(19,14,9),0xefba8e,10);
   Pebble(V(-4,-1,11),V(17,12,8.5),0xbf4234,10);
   Pebble(V(0,-3,18),V(5,4,2.5),0xffdbaa);
   Tube(V(7,0,9),V(23,4,9),4,3,0xffddab);
   for(int I:{-1,1})Pebble(V(22,4+I*3,9),V(4.5),0xffefc5);
   break;
  case CrabMeat:
   Tube(V(-21,1,6),V(-5,1,8),5,8,0xffddba);
   Pebble(V(-5,1,10),V(12,13,10),0xd74927);
   for(int I:{-1,1}){
    Tube(V(0,I*5,9),V(12,I*9,9),7,5,0xf65c25);
    Tube(V(12,I*9,9),V(23,I*3,9),5,.6,0xfe963b);
   }
   break;
  case Silver:
   for(int I=-1;I<=1;++I)for(int J=0;J<6-I*I*3;++J){
    const V Base(I*14,I*I*10-6,J*2.8);
    Tube(Base,Base+Up*2.5,8,8,0x768ea9,0xe1f5ff,10);
    Tube(Base+Up*2.5,Base+Up*2.75,4,4,0x9bbad6,0xb1cce2,4);
   }
   break;
  }
 }
};
}

void FRoadGame::DressDrop(Road::Drop& L){
 using namespace Road;
 UStaticMesh* Skin=nullptr;
 double Scale=1;
 FRotator Facing(0,FMath::Fmod(L.At.X*.43+L.At.Y*.71,360.),0);
 if(L.Material()){
  // Negative keys keep field bundles separate from the baked model indices.
  const int Key=-4096-L.Supply;
  Skin=Host->Parts.FindRef(Key).Get();
  if(!Skin){
   FFieldModel Model;
   Model.Build(L.Supply);
   if(!Model.Faces.IsEmpty()){
    Skin=Stamp(Model.Faces,Host->Parts.FindRef(3)->GetMaterial(0),true);
    Host->Parts.Add(Key,Skin);
   }
  }
 }else{
  const Gear& G=L.Item;
  const int Piece[]={3,7,2,5,13}; // helm, mantle, breastplate, bracer, greave
  const int Look=G.Look();
  const int Key=G.Slot==5?(10+G.Style)*32+G.Tier:(Look?49+Look:G.Tier)*32+Piece[G.Slot];
  Skin=Host->Parts.FindRef(Key).Get();
  // All weapons have a vertical local axis. Rest on the broad side, with
  // the bow's limbs visible and the helm upright.
  if(G.Slot==5&&G.Style==4)Facing.Roll=-90;
  else if(G.Slot!=0)Facing.Pitch=90;
  if(Skin){
   const double Span=2.*Skin->GetBounds().BoxExtent.GetMax();
   Scale=FMath::Clamp((G.Slot==5?100.:58.)/FMath::Max(1.,Span),.55,1.3);
  }
 }
 if(!Skin){L.Orb->SetWorldLocation(L.At+Up*10);return;}
 L.Orb->SetStaticMesh(Skin);
 V NormalUp=Up,Base=L.At;
 FHitResult FloorHit;
 if(W->LineTraceSingleByChannel(FloorHit,L.At+Up*60,L.At-Up*75,ECC_Visibility)&&FloorHit.ImpactNormal.Z>.5){
  NormalUp=FloorHit.ImpactNormal;Base=FloorHit.ImpactPoint;
 }
 // Armor is stored at its bind-pose offset. Center by bounds, then put
 // the lowest edge against the actual tangent plane, even on a hillside.
 const FQuat FlatPose=Facing.Quaternion();
 const FQuat Spin=FQuat::FindBetweenNormals(Up,NormalUp)*FlatPose;
 const auto Bounds=Skin->GetBounds();
 const double Height=Scale*(Bounds.BoxExtent|FlatPose.UnrotateVector(Up).GetAbs());
 const V Pivot=Base+NormalUp*(Height+1.5)-Spin.RotateVector(Bounds.Origin*Scale);
 L.Orb->SetWorldTransform(FTransform(Spin,Pivot,V(Scale)));
}
