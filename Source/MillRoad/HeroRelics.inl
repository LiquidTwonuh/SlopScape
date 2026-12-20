// Geometry is local to the same weapon socket as a normal two-handed cut.
// +Z follows the shaft or blade. The faces of the sword look along +/-X.
struct FRelicSurface {
 TArray<V> Points,Normals;
 TArray<int32> Indices;
 TArray<FColor> Colors;
 static FColor Dye(const char* Code){return Ink(Code).ToFColor(false);}
 void Tri(V A,V B,V D,FColor Color,V Out){
  V Normal=((D-A)^(B-A)).GetSafeNormal();
  if(Normal.IsNearlyZero())return;
  if((Normal|Out)<0){Swap(B,D);Normal=-Normal;}
  for(const V& Corner:{A,B,D}){
   Indices.Add(Points.Num());Points.Add(Corner);Normals.Add(Normal);Colors.Add(Color);
  }
 }
 void Quad(V A,V B,V D,V E,FColor Color,V Out){
  Tri(A,B,D,Color,Out);Tri(A,D,E,Color,Out);
 }
 void Course(double Z,double End,double R,double Tip,FColor Color,bool Cap=false,int Facets=12){
  for(int I=0;I<Facets;++I){
   const V A=Dir(I*360.f/Facets),B=Dir((I+1)*360.f/Facets);
   const V P=Up*Z+A*R,Q=Up*Z+B*R,M=Up*End+A*Tip,N=Up*End+B*Tip;
   Quad(P,M,N,Q,Color,A+B);
   if(Cap){
    const V Top=End>Z?Up:-Up;
    Tri(Up*End,N,M,Color,Top);Tri(Up*Z,P,Q,Color,-Top);
   }
  }
 }
 // A continuous raised seam spirals over the two-handed leather binding.
 void Leather(double Low,double High,double Radius,int Turns){
  Course(Low,High,Radius,Radius,Dye("392425"),true);
  auto Edge=[&](int I,double Dz){
   const double T=double(I)/(Turns*12);
   return Dir(I*30.f)*(Radius+.16)+Up*FMath::Lerp(Low+Dz,High-.64+Dz,T);
  };
  for(int I=0;I<Turns*12;++I){
   const V A=Edge(I,0),B=Edge(I+1,0);
   Quad(A,B,B+Up*.33,A+Up*.33,Dye("1a1017"),Flat(A));
   Quad(A+Up*.33,B+Up*.33,B+Up*.62,A+Up*.62,Dye("996347"),Flat(A));
  }
 }
 UProceduralMeshComponent* Mount(Unit& Owner,AMillMode* Host,const FRelicSurface& Hot)const{
  auto* Mesh=NewObject<UProceduralMeshComponent>(Owner.Body);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);Mesh->SetupAttachment(Owner.Weapon);
  Mesh->SetMaterial(0,SummerPaint(Host));Mesh->SetMaterial(1,SummerPaint(Host));
  Owner.Body->AddInstanceComponent(Mesh);Mesh->RegisterComponent();
  Mesh->CreateMeshSection(0,Points,Indices,Normals,{},Colors,{},false);
  Mesh->CreateMeshSection(1,Hot.Points,Hot.Indices,Hot.Normals,{},Hot.Colors,{},false);
  return Mesh;
 }
};

UProceduralMeshComponent* MakeBo(Unit& Owner,AMillMode* Host){
 FRelicSurface Hull,Hot;
 const auto Dye=FRelicSurface::Dye;
 const FColor Glass=Dye("241826"),Scale=Dye("3a2933"),Gleam=Dye("886260"),
  Ember=Dye("f63a05"),Sun=Dye("ffbf38"),Gold=Dye("da8731"),Bronze=Dye("874123"),White=Dye("fffbe1");
 Hull.Leather(-21,21,2.88,11);
 for(double Side:{-1.,1.}){
  const V Axis=Up*Side;
  auto Band=[&](double A,double B,double R,double T,FColor Hue){
   Hull.Course(A*Side,B*Side,R,T,Hue,true);
  };
  auto Ferrule=[&](double Z,double R){
   Band(Z,Z+.8,R-.43,R,Sun);
   Band(Z+.8,Z+2.8,R,R,Gold);
   Band(Z+2.8,Z+3.5,R,R-.4,Bronze);
   for(int I=0;I<8;++I){
    const V Radial=Dir(45*I),Across=Axis^Radial;
    const V Center=Axis*(Z+1.72)+Radial*(R+.07);
    Hull.Tri(Center-Across,Center+Axis,Center+Across,Sun,Radial);
    Hull.Tri(Center-Across,Center-Axis,Center+Across,Bronze,Radial);
   }
  };
  Ferrule(20.6,3.85);
  Band(23.8,73.5,2.75,3.75,Glass);
  // Narrow seams branch and cross under a sleeve of fractured black glass.
  for(int I=0;I<6;++I){
   auto Crack=[&](int J,float Skip){
    const float Z=24+J*6.f;
    return Axis*Z+Dir(60*I+(J%2?13:-13)+Skip)*(2.92+J*.125);
   };
   for(int J=0;J<8;++J){
    const auto A=Crack(J,0),B=Crack(J+1,0);
    const auto Edge=Crack(J,9),Tip=Crack(J+1,6);
    Hull.Quad(A,B,Tip,Edge,Ember,Flat(A));
    Hull.Tri(A,B,Crack(J+1,4),Sun,Flat(A));
    if((J+I)%2==0)Hull.Tri(A,Crack(J,6),Crack(J+1,-25),Ember,Flat(A));
   }
  }
  Ferrule(70,4.53);
  Band(73,75,4.2,6.15,Bronze);Ferrule(74,6.3);
  Band(77,92,5.8,6.75,Ember);
  // Three offset courses of raised diamond scales. The slits between
  // them expose the molten interior when the pole spins.
  for(int Row=0;Row<3;++Row)for(int I=0;I<8;++I){
   const float Angle=I*45+(Row%2?22.5f:0);
   const V Out=Dir(Angle),Across=Axis^Out;
   const double R=6.03+Row*.39;
   const V P=Axis*(79+Row*5.1)+Out*R;
   const V High=P+Axis*5.35+Out*1.1,Low=P-Axis*4.5;
   const V L=P-Across*2.67,Rt=P+Across*2.67,Ridge=P+Out*1.35;
   Hull.Tri(L,High,Ridge,Gleam,Out);Hull.Tri(Ridge,High,Rt,Scale,Out);
   Hull.Tri(L,Low,Ridge,Scale,Out);Hull.Tri(Ridge,Low,Rt,Glass,Out);
  }
  // Curved talons leave windows through to a white-hot stone on both ends.
  Hot.Course(89*Side,96*Side,3.6,5.55,White,false,10);
  Hot.Course(96*Side,100*Side,5.55,4.1,White,false,10);
  Hot.Course(100*Side,103*Side,4.1,0,White,false,10);
  for(int I=0;I<4;++I){
   const V Out=Dir(90*I),Across=Axis^Out;
   const bool Long=(I%2)!=0;
   const double Depth[]={87,93,98,102,HalfBo};
   const double Spread[]={6,Long?9.1:6.9,Long?9.8:6.5,Long?8.5:4.9,Long?5.8:2.9};
   const double Width[]={3.45,3.13,2.55,1.57,0};
   auto Corner=[&](int J,int K){
    const V Mid=Axis*(Depth[J]-(!Long&&J==4?1.25:0))+Out*Spread[J];
    return Mid+(Across*C(K*PI*.5)+Out*S(K*PI*.5)*.79)*Width[J];
   };
   for(int J=0;J<4;++J)for(int K=0;K<4;++K){
    const V N=Across*C((K+.5f)*PI*.5)+Out*S((K+.5f)*PI*.5);
    Hull.Quad(Corner(J,K),Corner(J+1,K),Corner(J+1,K+1),Corner(J,K+1),
              K==0?Gleam:K==1?Glass:K==2?Ember:Scale,N);
   }
  }
 }
 return Hull.Mount(Owner,Host,Hot);
}

UProceduralMeshComponent* MakeAsh(Unit& Owner,AMillMode* Host){
 FRelicSurface Hull,Hot;
 const auto Dye=FRelicSurface::Dye;
 const FColor Black=Dye("221c27"),Iron=Dye("44343f"),Hone=Dye("8f7470"),Edge=Dye("edc7a3"),
  Amber=Dye("ff8108"),Fire=Dye("fc3903"),Sun=Dye("fff69a"),Gold=Dye("dc8730"),
  GoldEdge=Dye("ffe28c"),Brass=Dye("945016"),Shade=Dye("562719"),
  Jade=Dye("19b563"),Emerald=Dye("036741"),Mint=Dye("c9ffa0");
 Hull.Leather(-26,9,2.61,10);
 for(double Z:{-27.,6.5}){
  Hull.Course(Z,Z+2,3.65,3.65,Brass,true);
  Hull.Course(Z+.55,Z+1.4,3.87,3.87,GoldEdge,true);
 }
 // Hollow-ground edges flare at the ricasso and again at a pair of hooked
 // shoulders. All cross-sections taper into the existing 144 cm tip.
 struct FBladeRow {double Z,Width,Bevel,Thick,Heat;};
 const FBladeRow Rows[]={
  {12,12,3.3,2.2,1.2},{22,13,3.6,2.25,2.22},{31,14.7,3.9,2.35,2.36},
  {36,18.5,5.8,2.4,2.4},{44,16.1,4.,2.4,2.3},{81,14.1,3.1,2.3,2.1},
  {91,14.7,3.15,2.21,2.24},{97,16.1,4.2,2.16,2.19},{99,19.7,7.1,2.12,2.02},
  {108,17,5.3,2.,1.83},{119,12,3.9,1.8,1.56},{132,5.3,2,1.27,.94},{144,0,0,0,0}};
 for(int I=1;I<int(UE_ARRAY_COUNT(Rows));++I)for(double Side:{-1.,1.})for(double Face:{-1.,1.}){
  const V Out=Front*Face;
  const FColor Color[]={Sun,Amber,Fire,Black,Iron,Hone,Edge};
  auto Profile=[&](const FBladeRow& R,V* P){
   const double Y[]={0,R.Heat*.36,R.Heat*.83,R.Heat,R.Heat*1.42,R.Width-R.Bevel,R.Width-.9*R.Thick,R.Width};
   const double X[]={.91,.87,.79,.78,1.,.82,.39,0.};
   for(int J=0;J<8;++J)P[J]=V(Face*R.Thick*X[J],Y[J]*Side,R.Z);
  };
  V A[8],B[8];Profile(Rows[I-1],A);Profile(Rows[I],B);
  for(int J=0;J<7;++J){
   auto& Surface=J==0?Hot:Hull;
   Surface.Quad(A[J],A[J+1],B[J+1],B[J],Color[J],Out);
  }
 }
 // Bent quillons carry a bright central ridge and a small swept tine.
 auto Wing=[&](double Side,double Y0,double Z0,double W0,double D0,double Y1,double Z1,double W1,double D1){
  for(double Face:{-1.,1.}){
   auto Ridge=[&](double Y,double Z,double W,double D,V* Section){
    Section[0]=V(0,Side*Y,Z-W);Section[1]=V(D*Face*.75,Side*Y,Z-W*.62);
    Section[2]=V(D*Face,Side*Y,Z);Section[3]=V(D*Face*.68,Side*Y,Z+W*.68);
    Section[4]=V(0,Side*Y,Z+W);
   };
   V A[5],B[5];Ridge(Y0,Z0,W0,D0,A);Ridge(Y1,Z1,W1,D1,B);
   const FColor Color[]={Shade,Brass,Gold,GoldEdge};
   for(int J=0;J<4;++J)Hull.Quad(A[J],A[J+1],B[J+1],B[J],Color[J],Front*Face);
  }
 };
 for(double Side:{-1.,1.}){
  Wing(Side,0,12,6,4.5,10,14,5.7,4.2);
  Wing(Side,10,14,5.7,4.2,18,11,5,3.7);
  Wing(Side,18,11,5,3.7,23,8.5,7,3.6);
  Wing(Side,23,8.5,7,3.6,29,11,4.1,2.8);
  Wing(Side,29,11,4.1,2.8,35,19,0,0);
  Wing(Side,12,15,2.1,3,18,17,2,2.8);
  Wing(Side,18,17,2,2.8,21,22,0,0);
  // Paired green inlays cut into the dark steel just above the guard.
  for(double Face:{-1.,1.})for(int J=0;J<2;++J){
   const V Mid(Face*2.54,Side*(8.2-.7*J),26+J*13);
   const V Tip=Mid+Up*(6+J*3)+Right*Side*1.15,Root=Mid-Up*6-Right*Side;
   const V Outside=Mid+Right*Side*2.7,Inside=Mid-Right*Side*2.7;
   Hull.Tri(Outside,Tip,Root,Dye("8cb152"),Front*Face);
   Hull.Tri(Inside,Tip,Root,Dye("c4d77a"),Front*Face);
  }
 }
 // Matching raised emeralds sit inside stepped gold bezels at guard and pommel.
 auto Stone=[&](double Z,double Scale){
  for(double Face:{-1.,1.}){
   auto Corner=[&](int I,double R,double D){
    return Up*Z+Scale*V(Face*D,9.7*R*C(I*PI*.5),10.1*R*S(I*PI*.5));
   };
   const FColor Gems[]={Jade,Mint,Emerald,Dye("19e666")};
   for(int I=0;I<4;++I){
    Hull.Quad(Corner(I,1,0),Corner(I+1,1,0),Corner(I+1,1,4),Corner(I,1,4),Brass,Corner(I,1,0)-Up*Z);
    Hull.Quad(Corner(I,1,4),Corner(I+1,1,4),Corner(I+1,.78,6),Corner(I,.78,6),I<2?GoldEdge:Gold,Front*Face);
    Hull.Quad(Corner(I,.78,6),Corner(I+1,.78,6),Corner(I+1,.66,5.1),Corner(I,.66,5.1),Shade,Front*Face);
    Hull.Tri(Corner(I,.66,5.1),Corner(I+1,.66,5.1),Corner(0,0,8.15),Gems[I],Front*Face);
   }
  }
 };
 Stone(13.5,1);Stone(-30,.66);
 return Hull.Mount(Owner,Host,Hot);
}

#include "FrostBlade.inl"

// Only the exposed cores change temperature. Keep the main mesh and its
// collision, bounds and sockets intact while the emissive layer flickers.
void PulseRelic(UProceduralMeshComponent* Relic,bool IsStaff,float Seconds,bool Frozen=false){
 if(!Relic||!Relic->IsVisible())return;
 const FProcMeshSection* Core=Relic->GetProcMeshSection(1);
 if(!Core)return;
 TArray<V> Positions;
 TArray<FColor> Colors;
 Positions.Reserve(Core->ProcVertexBuffer.Num());Colors.Reserve(Core->ProcVertexBuffer.Num());
 for(const auto& Vertex:Core->ProcVertexBuffer){
  const V At=Vertex.Position;
  const float T=Seconds*4.8f-float(At.Z)*(IsStaff?.037f:.092f);
  const float Heat=Sat(.67f+.24f*S(T)+.09f*S(3.9f*T+1.6f));
  Positions.Add(At);
  if(Frozen){
   const float Gleam=Sat(.54f+.35f*S(Seconds*3.1f-At.Z*.09f)+.1f*C(At.Y*1.4+T));
   Colors.Emplace(uint8(9+Gleam*120),uint8(144+Gleam*111),255,255);
  }else Colors.Emplace(255,uint8(125+Heat*130),uint8(15+Heat*(IsStaff?220:146)),255);
 }
 Relic->UpdateMeshSection(1,Positions,{}, {},Colors,{});
}
