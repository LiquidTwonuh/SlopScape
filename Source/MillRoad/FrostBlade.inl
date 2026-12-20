// Frostborn. A cold iron backbone traps two plates of splintered ice.
// The quillons curve up past the guard to cradle a hexagonal star stone.
UProceduralMeshComponent* MakeFrostborn(Unit& Owner,AMillMode* Host){
 FRelicSurface Hull,Light;
 const auto Dye=FRelicSurface::Dye;
 const FColor Night=Dye("111824"),Iron=Dye("25364a"),Nickel=Dye("77899b"),
  Steel=Dye("496784"),Rime=Dye("d9fbff"),Glacier=Dye("64dbfa"),Floe=Dye("bdedfc"),
  Core=Dye("2e96d0"),Blue=Dye("095a86"),Pool=Dye("144273"),GlowInk=Dye("71f6ff");
 Hull.Leather(-28,10,2.67,12);
 for(double H:{-29.,6.}){
  Hull.Course(H,H+3.5,3.9,4.6,Iron,true);
  Hull.Course(H+1,H+1.9,4.4,4.61,Nickel,true);
 }
 // Chipped, irregular bevels. Stagger the fractures on either edge,
 // keeping the ice faces planar on the centreline under the inlay.
 struct FRow {double H,Left,RightWidth,Thickness;};
 const FRow Rows[]={
  {13,8,8,3.2},{24,13,12,3.2},{32,14,16,3.2},{38,17,12,3.2},
  {46,13,11,3.2},{54,12,12,3.2},{56,8,12,3.2},{59,12,11,3.2},
  {73,10,13,3.2},{76,11,8,3.2},{81,12,13,3.2},{94,13,12,3.2},
  {102,10,11,3.2},{105,15,10,3.2},{112,12,14,3.2},{117,10,11,3.2},
  {127,7,8,2.1},{135,4,5,1.2}
 };
 for(double Side:{-1.,1.})for(double Face:{-1.,1.}){
  const V Out=Front*Face;
  auto Profile=[&](FRow Row,V (&Points)[6]){
   const double W=Side>0?Row.RightWidth:Row.Left;
   const double Spoke=FMath::Min(3.65,.43*W);
   const double Y[]={0.,Spoke,Spoke+.74,W*.71,W*.91,W};
   const double X[]={1.,1.,.89,.73,.29,0.};
   for(int J=0;J<6;++J)Points[J]=V(Face*Row.Thickness*X[J],Side*Y[J],Row.H);
  };
  V A[6],B[6];
  Profile(Rows[0],A);
  for(int I=1;I<int(UE_ARRAY_COUNT(Rows));++I){
   Profile(Rows[I],B);
   const bool Glint=((I+(Side<0?2:0))%5)<2;
   const FColor Shade[]={Night,Steel,Glint?Pool:Blue,Glint?Core:Glacier,Floe};
   const FColor Facet[]={Iron,Nickel,Glint?Core:Pool,Glint?Glacier:Core,Rime};
   for(int J=0;J<5;++J){
    Hull.Tri(A[J],A[J+1],B[J],Shade[J],Out);
    Hull.Tri(A[J+1],B[J+1],B[J],Facet[J],Out);
   }
   for(int J=0;J<6;++J)A[J]=B[J];
  }
  for(int J=0;J<5;++J)Hull.Tri(A[J],A[J+1],Up*144,J<2?Blue:J==2?Core:J==3?Glacier:Rime,Out);
  // Short, angular enamel strokes follow the ridge in an alternating braid.
  auto Filament=[&](double Y0,double Z0,double Y1,double Z1,double W){
   const V P(Face*3.29,Y0*Side,Z0),Q(Face*3.29,Y1*Side,Z1);
   const V Radius=((Q-P)^Out).GetSafeNormal()*W;
   Light.Quad(P-Radius,P+Radius,Q+Radius,Q-Radius,GlowInk,Out);
  };
  for(int J=0;J<5;++J){
   const double H=36+16*J;
   const bool Over=(J%2)==(Side>0?1:0);
   Filament(0,H,2.76,H+3.6,.56);
   Filament(2.76,H+3.6,Over?-.94:.59,H+(Over?11.1:8.4),.59);
   Filament(Over?-1.28:.31,H+(Over?11.6:9.64),-2.62,H+13.22,.48);
   Filament(2.62,H+13.22,.12,H+16,.45);
  }
  // Forks of hoarfrost run out into the two ice faces.
  for(int J=0;J<3;++J){
   const double H=40+29*J+(Side<0?6:-3);
   Hull.Tri(V(Face*3.33,3.5*Side,H),V(Face*3.33,3.5*Side,H+2),
            V(Face*2.1,9*Side,H+8),Floe,Out);
  }
 }
 // Cast diamond-section antlers. One point grips the blade and the
 // other extends outboard around a hollow for the counterweight.
 auto Thorn=[&](V From,V To,double Radius,double Width,bool Frozen){
  const V Plane=((To-From)^Front).GetSafeNormal();
  for(double Face:{-1.,1.})for(double Side:{-1.,1.}){
   const V N=Front*Face+Plane*Side;
   const V A=From+Front*(Face*Radius*.87),B=From+Plane*(Side*Radius);
   const V D=To+Front*(Face*Width*.87),E=To+Plane*(Side*Width);
   const FColor Edge=Frozen?(Side>0?Rime:Glacier):(Side>0?Nickel:Steel);
   const V Ridge=Mix(A,B,.14),End=Mix(D,E,.14);
   Hull.Tri(Ridge,B,End,Frozen?(Side>0?Glacier:Core):(Side>0?Steel:Iron),N);
   if(Width>0){
    Hull.Tri(B,End,E,Edge,N);
    Hull.Quad(A,Ridge,End,D,Edge,N);
   }else Hull.Tri(A,Ridge,D,Edge,N);
  }
 };
 for(double Side:{-1.,1.}){
  auto Pin=[Side](double Y,double Z){return V(0,Y*Side,Z);};
  Thorn(Pin(0,14),Pin(20,10),7,5.4,false);
  Thorn(Pin(17,10),Pin(29,17),6.2,4.2,false);
  Thorn(Pin(26,15),Pin(35,31),5.5,0,true);
  Thorn(Pin(18,10),Pin(21,30),4.5,0,false);
  Thorn(Pin(7,16),Pin(14,47),5.2,0,false);
  Thorn(Pin(21,11),Pin(27,2),3.2,0,false);
  Thorn(Pin(15,24),Pin(26,39),4.,0,true);
  Thorn(Pin(0,-30),Pin(5,-40),3.1,0,false);
 }
 auto Stone=[&](double Height,double Scale){
  for(double Face:{-1.,1.}){
   auto Vertex=[&](int I,double Radius,double Depth){
    const float Angle=PI*.5f+I*PI/3;
    return Up*Height+V(Depth*Face,11.4*Radius*C(Angle),13.5*Radius*S(Angle))*Scale;
   };
   const V Out=Front*Face;
   for(int I=0;I<6;++I){
    const V A=Vertex(I,1.,5.4),B=Vertex(I+1,1.,5.4);
    const V D=Vertex(I,.72,7.3),E=Vertex(I+1,.72,7.3);
    Hull.Quad(Vertex(I,1.,0),Vertex(I+1,1.,0),B,A,Iron,A-Up*Height);
    Hull.Quad(A,B,E,D,I<3?Nickel:Iron,Out);
    Hull.Quad(D,E,Vertex(I+1,.59,7.5),Vertex(I,.59,7.5),Night,Out);
    const FColor Facets[]={Rime,Glacier,Blue,Pool,Core,Floe};
    Hull.Tri(Vertex(I,.59,7.5),Vertex(I+1,.59,7.5),Vertex(0,0,10.),Facets[I],Out);
    Light.Tri(Vertex(I,.23,9.96),Vertex(I+1,.23,9.96),Vertex(0,0,10.6),GlowInk,Out);
   }
  }
 };
 Stone(17,1);Stone(-31,.56);
 return Hull.Mount(Owner,Host,Light);
}
