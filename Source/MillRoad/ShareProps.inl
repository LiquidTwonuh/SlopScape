// The King's Share. One flat-shaded, non-interactive mesh for each state.
// Local -X faces the road. Measurements are in centimetres.
struct FShareMesh {
 TArray<V> Points,Normals;
 TArray<FColor> Colors;
 TArray<int32> Indices;
 void Triangle(V A,V B,V D,FColor Paint){
  const V Normal=((D-A)^(B-A)).GetSafeNormal();
  for(const V& Corner:{A,B,D}){
   Indices.Add(Points.Num());Points.Add(Corner);Normals.Add(Normal);Colors.Add(Paint);
  }
 }
 void Quad(V A,V B,V D,V E,FColor Paint){
  Triangle(A,B,D,Paint);Triangle(A,D,E,Paint);
 }
 void Block(V Mid,V Size,FColor Paint,float Turn=0){
  const V Axes[]={Dir(Turn)*(.5*Size.X),Dir(Turn+90)*(.5*Size.Y),Up*(.5*Size.Z)};
  for(int J=0;J<3;++J)for(double Sign:{-1.,1.}){
   const V P=Mid+Axes[J]*Sign,X=Axes[(J+1)%3]*Sign,Y=Axes[(J+2)%3];
   Quad(P-X-Y,P-X+Y,P+X+Y,P+X-Y,Paint);
  }
 }
 void Shaft(V A,V B,double R,double Tip,FColor Paint,int Sides=7){
  const V Axis=(B-A).GetSafeNormal();
  const V Start=(Axis^(FMath::Abs(Axis.Z)>.95?Right:Up)).GetSafeNormal();
  V Prev=Start;
  for(int J=1;J<=Sides;++J){
   const V Out=Start.RotateAngleAxis(360.*J/Sides,Axis);
   Quad(A+Prev*R,B+Prev*Tip,B+Out*Tip,A+Out*R,Paint);
   Triangle(A,A+Prev*R,A+Out*R,Paint);Triangle(B,B+Out*Tip,B+Prev*Tip,Paint);
   Prev=Out;
  }
 }
 // Waggon wheels, rope coils and hoops. Leave the centre open.
 void Hoop(V At,double Radius,double Width,FColor Paint){
  V Prev=Right;
  for(int J=1;J<=16;++J){
   const V Out=Right.RotateAngleAxis(22.5*J,Front);
   for(double Sign:{-1.,1.}){
    const V Edge=Front*Sign*Width*.5;
    const double R=Radius+Sign*Width*.5;
    Quad(At-Edge+Prev*R,At+Edge+Prev*R,At+Edge+Out*R,At-Edge+Out*R,Paint);
    Quad(At+Edge+Prev*(R-Sign*Width),At+Edge+Out*(R-Sign*Width),At+Edge+Out*R,At+Edge+Prev*R,Paint);
   }
   Prev=Out;
  }
 }
} Art;
auto Dye=[](const char* Code){return Ink(Code).ToFColor(false);};
const FColor Tar=Dye("33252a"),Oak=Dye("8f5334"),Grain=Dye("bf7742"),Hemp=Dye("e1b677"),
 Steel=Dye("485266"),Iron=Dye("232633"),Brass=Dye("e99c37"),Cream=Dye("fff0c5"),
 Red=Dye("af2232"),Blue=Dye("187278"),Amber=Dye("ffba42"),Stone=Dye("8a8e99");
auto Lantern=[&](V P,double R,bool Lit){
 Art.Shaft(P,P+Up*(.48*R),R,R*.88,Iron);
 Art.Shaft(P+Up*(.48*R),P+Up*(2.3*R),R*.76,R*.9,Lit?Amber:Steel);
 for(int I=0;I<6;++I){
  const V Rail=Dir(30+60*I)*R;
  Art.Shaft(P+Rail*.82,P+Rail*.97+Up*(2.3*R),R*.065,R*.065,Iron,4);
 }
 Art.Shaft(P+Up*(2.3*R),P+Up*(3.*R),R*1.2,R*.28,Brass);
 if(Lit)Art.Shaft(P+V(-.74*R,0,.64*R),P+V(-.89*R,0,1.88*R),.23*R,.08*R,Cream);
};
auto Sack=[&](V P,double R,FColor Cloth){
 Art.Shaft(P,P+Up*R,R*.82,R,Cloth,10);
 Art.Shaft(P+Up*R,P+Up*(2*R),R,R*.27,Cloth,10);
 Art.Shaft(P+Up*(2*R),P+Up*(2.45*R),R*.2,R*.51,Cloth);
 Art.Shaft(P+Up*(1.95*R),P+Up*(2.1*R),R*.32,R*.32,Tar);
};

// A red royal tally hangs above the confiscated goods. On a free road,
// the same iron hook carries a traveller's lantern.
Art.Block(V(68,84,99),V(13,13,216),Tar);
Art.Block(V(68,52,200),V(14,106,12),Oak);
Art.Shaft(V(68,84,155),V(68,43,198),5,5,Grain,4);
for(int Z:{14,178,210})Art.Block(V(68,84,Z),V(15,15,6),Steel);
if(!Freed){
 Art.Block(V(57,33,155),V(3,59,92),Red);
 for(int Y:{6,60})Art.Block(V(55, Y,155),V(2,3,92),Brass);
 Art.Block(V(54,33,137),V(2,35,5),Brass);
 for(int J=-1;J<=1;++J){
  Art.Shaft(V(54,33+J*10,144),V(54,33+J*17,J?166:178),6,2,Brass,5);
 }
 // Seven cuts on the hem.
 for(int I=0;I<7;++I)Art.Block(V(54,12+7*I,117),V(2,3,9),Cream);
}else{
 Art.Shaft(V(68,18,179),V(68,18,200),2,2,Iron);
 Lantern(V(68,18,125),18,true);
}
if(T==0){
 // Mill cart. One high load destined for the Crown, or a low bread stall.
 for(int Side:{-1,1}){
  const V Hub(58*Side,-19,33);
  Art.Hoop(Hub,31,6,Tar);
  for(int J=0;J<5;++J){
   const V Spoke=Right.RotateAngleAxis(36.*J,Front)*30;
   Art.Shaft(Hub-Spoke,Hub+Spoke,2.4,2.4,Grain,5);
  }
  Art.Shaft(Hub-Front*8,Hub+Front*8,8,8,Steel);
  Art.Block(V(36*Side,27,56),V(8,196,8),Oak);
  Art.Block(V(39*Side,48,25),V(8,8,58),Tar);
  for(int End:{-1,1})Art.Block(V(46*Side,66*End-5,78),V(8,8,47),Tar);
  for(int J=0;J<2;++J)Art.Block(V(45*Side,-5,72+J*15),V(6,139,13),J?Grain:Oak);
 }
 Art.Shaft(V(-58,-19,33),V(58,-19,33),6,6,Tar);
 for(int I=0;I<7;++I)Art.Block(V(0,I*20-65,62),V(95,19,6),I%2?Oak:Grain);
 for(int End:{-1,1})Art.Block(V(0,66*End-5,79),V(94,5,28),Oak);
 if(!Freed){
  for(int I=0;I<3;++I)for(int J:{-1,1})Sack(V(21*J,I*42-47,65),21,(I+J)%2?Hemp:Cream);
  Sack(V(0,-19,103),22,Cream);
  for(int Y:{-31,-8})Art.Shaft(V(-49,Y,90),V(0,Y,157),2.6,2.6,Iron);
 }else{
  Art.Block(V(0,-4,95),V(96,140,6),Blue);
  Art.Block(V(-49,-4,78),V(4,120,36),Blue);
  Art.Block(V(-52,-4,65),V(2,120,4),Hemp);
  Sack(V(7,-45,98),18,Cream);
  for(int I=0;I<5;++I){
   const V P(-26+27*(I%3),-5+33*(I/3),108);
   Art.Shaft(P-Right*14,P+Right*14,11,10,Amber,10);
   for(int J=-1;J<=1;++J)Art.Shaft(P+V(-9,J*8-3,6),P+V(1,J*8+3,12),1.7,1.7,Oak);
  }
 }
}else if(T==1){
 // Orchard barrels bow out at the belly. Open one for cider apples.
 for(int I=0;I<3;++I){
  const V P=I==0?V(21,-46,-4):I==1?V(16,34,-4):V(-48,-8,-4);
  const double H=I==0?124.:I==1?100.:79.;
  Art.Shaft(P,P+Up*(.5*H),32,39,Oak,12);
  Art.Shaft(P+Up*(.5*H),P+Up*H,39,32,Grain,12);
  for(double K:{.09,.47,.92}){
   const double R=41.-FMath::Abs(.5-K)*13.;
   Art.Shaft(P+Up*(K*H),P+Up*(K*H+6),R,R,Steel,12);
  }
  Art.Shaft(P+Up*H,P+Up*(H+2),29,29,Tar,12);
  if(!Freed||I==0){
   Art.Shaft(P+Up*(H+2),P+Up*(H+5),27,27,Hemp,12);
   Art.Block(P+Up*(H+7),V(61,10,4),Tar,I*33);
  }else{
   for(int J=0;J<12;++J){
    const V Apple=P+Up*(H+4+6*(J/8))+Dir(J*45.f)*(J<8?20:8);
    Art.Shaft(Apple-Up*6,Apple+Up*6,8,6,J%3?Red:Amber);
    Art.Shaft(Apple+Up*6,Apple+V(3,2,12),1,1,Tar,4);
   }
  }
 }
}else if(T==2){
 // A seized well with a windlass and a bolted cover.
 for(int RowIndex=0;RowIndex<4;++RowIndex)for(int I=0;I<12;++I){
  const float A=30*I+15*(RowIndex%2);
  const bool Rim=RowIndex==3;
  Art.Block(Dir(A)*61+Up*(RowIndex*20+6),V(Rim?27:21,32,19),Rim?Hemp:(I%3?Stone:Steel),A);
 }
 for(int Y:{-76,76})Art.Block(V(0,Y,85),V(14,14,185),Tar);
 Art.Shaft(V(0,-93,152),V(0,105,152),7,7,Grain);
 Art.Shaft(V(0,-20,152),V(0,20,152),11,11,Hemp,12);
 Art.Shaft(V(0,104,152),V(0,104,127),4,4,Steel);
 Art.Shaft(V(0,104,127),V(0,121,127),4,4,Oak);
 if(!Freed){
  for(int I=-2;I<=2;++I)Art.Block(V(0,24*I,80),V(126-I*I*10,23,7),I%2?Oak:Grain);
  Art.Block(V(0,0,86),V(12,145,6),Steel);
  Art.Block(V(-67,0,62),V(24,26,27),Brass);
 }else{
  Art.Shaft(V(0,0,64),V(0,0,70),55,55,Dye("41c7e2"),16);
  Art.Shaft(V(0,0,114),V(0,0,152),1.8,1.8,Hemp);
  Art.Shaft(V(0,0,86),V(0,0,115),14,18,Oak,10);
  Art.Shaft(V(0,0,110),V(0,0,114),19,19,Brass,10);
 }
}else if(T==3){
 // Sledge with curving runners, rope and rescue blankets.
 for(int Side:{-1,1}){
  const V X=Front*(Side*35);
  Art.Block(X,V(9,165,12),Tar);
  Art.Shaft(X+V(0,80,1),X+V(0,107,32),6,5,Oak);
  Art.Shaft(X+V(0,107,32),X+V(0,102,53),5,4,Grain);
  Art.Block(X+V(0,-65,40),V(8,9,90),Tar);
  Art.Block(X+V(0,55,16),V(8,9,30),Tar);
  Art.Block(X+V(0,0,31),V(9,162,12),Grain);
 }
 Art.Block(V(0,-3,37),V(76,152,9),Oak);
 Art.Block(V(0,-65,64),V(73,7,34),Grain);
 for(int I=0;I<3;++I)Art.Hoop(V(-40-I*4,-49,56),15+I*4,4,Hemp);
 if(Freed){
  for(int J=0;J<4;++J)Art.Block(V(0,-24,47+J*12),V(67,62,12),J%2?Blue:Cream,J%2?4:-2);
  Art.Shaft(V(-31,41,59),V(31,41,59),18,18,Red,10);
  for(int X:{-22,22})Art.Shaft(V(X-3,41,59),V(X+3,41,59),19,19,Hemp,10);
 }else{
  Art.Block(V(0,-10,57),V(65,94,32),Steel);
  for(int Y:{-42,24})Art.Block(V(0,Y,56),V(73,9,39),Iron);
 }
}else if(T==4){
 // The graves settle. Lanterns and new flowers replace the moving roots.
 for(int I=-1;I<=1;++I){
  const V P(I?0:20,64*I,0);
  const double H=I?68:109;
  Art.Block(P+Up*4,V(50,62,18),Steel);
  Art.Block(P+Up*(H*.5),V(25,46,H),Stone);
  Art.Shaft(P+Up*H-Front*12,P+Up*H+Front*12,23,23,Stone,12);
  for(int J=0;J<3;++J)Art.Block(P+V(-13,0,H-J*8),V(2,29-4*J,3),Steel);
  if(Freed){
   for(int J=0;J<6;++J){
    const V Stem=P+V(-32,8*J-23,0),Bloom=Stem+V(-6,J%2?-6:6,33+J%3*9);
    Art.Shaft(Stem,Bloom,2,1,Dye("42775b"),4);
    Art.Shaft(Bloom-Up*6,Bloom+Up*4,3,8,J%2?Cream:Dye("e788ba"));
   }
   Lantern(P+V(-35,1,2),7,true);
  }else for(int J:{-1,1}){
   const V Knot=P+V(-22,21*J,34);
   Art.Shaft(P+V(-54,-9*J,0),Knot,11,8,Tar);
   Art.Shaft(Knot,P+V(-11,-18*J,H+18),8,3,Oak);
  }
 }
}else if(T==5){
 // Three heights of harbour lanterns on pitch-black mooring posts.
 for(int I=-1;I<=1;++I){
  const V P(I*21,63*I,0);
  const double H=I==0?82.:I<0?47.:30.;
  Art.Shaft(P-Up*9,P+Up*H,18,15,Tar,9);
  Art.Shaft(P+Up*(H-18),P+Up*(H-8),18,18,Hemp,9);
  Art.Shaft(P+Up*(H-5),P+Up*H,23,23,Brass);
  Lantern(P+Up*H,19,Freed);
 }
}else{
 // A harbour pay desk. A locked coffer gives way to seven wage purses.
 for(int X:{-32,32})for(int Y:{-73,73})Art.Block(V(X,Y,31),V(11,11,82),Tar);
 Art.Block(V(0,0,68),V(78,168,17),Oak);
 Art.Block(V(0,0,78),V(90,178,7),Grain);
 Art.Block(V(0,0,83),V(90,122,3),Freed?Blue:Red);
 Art.Block(V(-46,0,60),V(4,122,52),Freed?Blue:Red);
 for(int J:{-1,1})Art.Block(V(-49,J*55,60),V(3,5,52),Brass);
 Art.Block(V(-20,-44,87),V(32,52,4),Tar);
 for(int Y:{-56,-32})Art.Block(V(-20,Y,90),V(29,22,3),Cream);
 for(int J=0;J<8;++J)Art.Block(V(-31+J*3,-56,92),V(1,15,1),Tar);
 if(Freed){
  for(int J=0;J<7;++J)Sack(V(J%2?21:-12,(J/2)*29-5,85),13,J%2?Hemp:Cream);
  for(int J=0;J<5;++J)Art.Shaft(V(-34,J*15,85),V(-34,J*15,87+J*2),6,6,Amber,9);
 }else{
  Art.Block(V(0,33,106),V(62,77,43),Oak);
  for(int Y:{8,58})Art.Block(V(0,Y,107),V(65,9,47),Steel);
  Art.Block(V(-34,33,108),V(7,18,20),Brass);
 }
}
auto* Scene=NewObject<UProceduralMeshComponent>(Host);
Scene->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Scene->SetCanEverAffectNavigation(false);
Scene->SetCastShadow(true);
Scene->SetMaterial(0,SummerPaint(Host));
Scene->SetWorldLocation(Ground(Base+V(38,245,0)));
Host->AddInstanceComponent(Scene);Scene->RegisterComponent();
Scene->CreateMeshSection(0,Art.Points,Art.Indices,Art.Normals,{},Art.Colors,{},false);
Scene->SetCullDistance(9800.f);
ShareScenes[T][Freed?1:0]=Scene;
