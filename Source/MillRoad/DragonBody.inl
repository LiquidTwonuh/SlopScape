// The wing ribs, folds, plates and lips follow the same joints as their
// supporting anatomy. All coordinates are centimetres from the capsule feet.
namespace Road::DragonSculpt {
using Tone=FLinearColor;
struct Shell {
 TArray<V> Positions,Normals;
 TArray<FColor> Paint;
 float Flash;
 Shell(float Hit):Flash(Hit){
  Positions.Reserve(18000);Normals.Reserve(18000);Paint.Reserve(18000);
 }
 void Tri(V A,V B,V D,Tone Dye){
  const V N=((D-A)^(B-A)).GetSafeNormal();
  const FColor Pigment=(Dye+(Tone::White-Dye)*Flash).ToFColor(false);
  for(const V& Point:{A,B,D}){
   Positions.Add(Point);Normals.Add(N);Paint.Add(Pigment);
  }
 }
 void Sail(V A,V B,V D,Tone Dye){
  Tri(A,B,D,Dye);Tri(A,D,B,Dye);
 }
 void Publish(UProceduralMeshComponent* Part){
  // Topology is stable across poses. Each corner owns a normal for the
  // fractured light on the glass and the hard edge of each scale.
  const FProcMeshSection* Existing=Part->GetProcMeshSection(0);
  if(Existing&&Existing->ProcVertexBuffer.Num()==Positions.Num()){
   Part->UpdateMeshSection(0,Positions,Normals,{},Paint,{});
  }else{
   TArray<int32> Faces;
   Faces.Reserve(Positions.Num());
   for(int I=0;I<Positions.Num();++I)Faces.Add(I);
   Part->CreateMeshSection(0,Positions,Faces,Normals,{},Paint,{},false);
  }
 }
 // Join elliptical hoops with a lighter ventral band on the throat.
 struct Hoop {
  V O,Y,Z;
  V At(float A)const{return O+Y*C(A)+Z*S(A);}
 };
 void Join(Hoop A,Hoop B,Tone Hide,Tone Under,int Sides=10){
  V P=A.At(0),Q=B.At(0);
  for(int I=1;I<=Sides;++I){
   const float Angle=I*(2*PI/Sides);
   const V R=A.At(Angle),T=B.At(Angle);
   const float Height=S(Angle-PI/Sides);
   const Tone Dye=Height<-.68f?Under:Hide*(.90f+.13f*Height);
   Tri(P,Q,R,Dye);Tri(R,Q,T,Dye);
   P=R;Q=T;
  }
 }
 void Rod(V A,V B,float Base,float Tip,Tone Dye,int Sides=6){
  const V X=(B-A).GetSafeNormal();
  const V Y=((FMath::Abs(X.Z)>.94?Right:Up)^X).GetSafeNormal(),Z=X^Y;
  V First=Y;
  for(int J=1;J<=Sides;++J){
   const float Angle=J*(2*PI/Sides);
   const V Last=Y*C(Angle)+Z*S(Angle);
   const V P=A+First*Base,Q=B+First*Tip,R=A+Last*Base,T=B+Last*Tip;
   Tri(P,Q,R,Dye);Tri(A,P,R,Dye);
   if(Tip>0){Tri(R,Q,T,Dye);Tri(B,T,Q,Dye);}
   First=Last;
  }
 }
 void Jewel(V Centre,V X,V Y,V Z,Tone Dye,int Sides=7){
  const Hoop A{Centre-X,Y*.001,Z*.001},B{Centre-X*.45,Y*.88,Z*.88},
             D{Centre+X*.4,Y*.91,Z*.91},E{Centre+X,Y*.001,Z*.001};
  Join(A,B,Dye,Dye,Sides);Join(B,D,Dye,Dye,Sides);Join(D,E,Dye,Dye,Sides);
 }
 void Mass(V Centre,V Radii,Tone Dye,int Sides=7){
  Jewel(Centre,Front*Radii.X,Right*Radii.Y,Up*Radii.Z,Dye,Sides);
 }
 // Pointed overlapping armor, with a keel along the centre line.
 void Scale(V Centre,V Tip,V Width,V Rise,Tone Dye){
  const V A=Centre-Tip,B=Centre-Width,D=Centre+Tip*1.4,E=Centre+Width,L=Centre+Rise;
  const V Corners[]={A,B,D,E,A};
  for(int J=0;J<4;++J){
   const Tone Face=Dye*(J==0||J==3?1.08f:.80f);
   Sail(Corners[J],Corners[J+1],L,Face);
  }
 }
};
struct Pigments {
 Tone Hide,High,Scale,Low,Belly,Bone,Edge,Vein,Silk, WebShade,Core,Eye;
 explicit Pigments(bool Glass,bool Adamant){
  if(Adamant){
   Hide=Ink("1a4244");High=Ink("86ba9c");Scale=Ink("387567");Low=Ink("172231");
   Belly=Ink("afae81");Bone=Ink("ffe3a1");Edge=Ink("bbad67");Vein=Ink("8affa7");
   Silk=Ink("468a6e");WebShade=Ink("1c393e");Core=Ink("9aff8b");Eye=Ink("fff5b5");
   return;
  }
  Hide=Ink(Glass?"302843":"ac2331");
  High=Ink(Glass?"665798":"fa5432");
  Scale=Ink(Glass?"443968":"df3430");
  Low=Ink(Glass?"18162d":"631c33");
  Belly=Ink(Glass?"706083":"f2a557");
  Bone=Ink(Glass?"c7b3ec":"ffe4a0");
  Edge=Ink(Glass?"9387c4":"e69944");
  Vein=Ink(Glass?"e450ff":"ff8222");
  Silk=Ink(Glass?"683798":"de4a28");
  WebShade=Ink(Glass?"36184d":"8e1b35");
  Core=Ink(Glass?"ff6320":"ffa82e");
  Eye=Ink(Glass?"b8ffff":"fff36a");
 }
};
struct Sculpture {
 Shell Mesh;
 const bool Glass;
 const Pigments P;
 float Age,Dead,Inhale,Release,Climb,Spread,Swipe,Windup,Jaw,Turn,Stride,Speed;
 V Hip,Chest,Throat,Skull,Mouth;
 explicit Sculpture(const Unit& U):
  Mesh(.30f*Sat(U.Flash*7)),Glass(U.DragonKind==2),P(Glass,U.DragonKind==3){
  Dead=U.Dead()?Ease(U.Clock/1.05f):0;
  Age=U.DragonAge;
  const float Live=1-Dead,Beat=U.DragonPhase;
  const float Load=Ease(Beat/.48f)*(1-Ease((Beat-.50f)/.14f))*Live;
  const float Burst=Ease((Beat-.48f)/.12f)*(1-Ease((Beat-.78f)/.22f))*Live;
  const bool Jump=U.DragonMove==1,Fire=U.DragonMove==2,
   Rift=U.DragonMove==3,BeatWings=U.DragonMove==4;
  const float Melee=U.Mode==Strike&&!U.DragonMove?U.Alpha():0;
  const float Contact=FMath::Clamp(U.Impact/FMath::Max(U.Duration,.05f),.2f,.78f);
  Swipe=Ease((Melee-Contact+.17f)/.20f)*(1-Ease((Melee-Contact-.04f)/.26f))*Live;
  Windup=Ease(Melee/Contact)*(1-Ease((Melee-Contact+.13f)/.14f))*Live;
  Inhale=(Fire||Rift)?Load:0;
  Release=(Fire||Rift)?Burst:0;
  const float Leap=Jump?S(PI*Sat((Beat-.41f)/.39f))*Live:0;
  Climb=Leap+(BeatWings?.75f*S(PI*Sat((Beat-.28f)/.59f))*Live:0);
  Spread=BeatWings?Load-.77f*Burst:Jump?.80f*Load-.46f*Burst:
   .17f*Inhale+.32f*Release;
  Speed=Sat(float(U.Body->GetVelocity().Size2D())/370.f)*Live*(1-Climb);
  Stride=Age*6.6f;
  const float Breath=S(Age*2.2f)*Live;
  const float Compression=Jump?Load:0;
  const float Rear=Rift?Load:0,Stomp=Rift?Burst:0;
  const float Rock=6*Breath+6*C(Stride*2)*Speed-31*Compression+111*Climb;
  const float Shift=28*Swipe-19*Windup+12*Release-21*Inhale-22*Rear;
  const float Side=8*S(Stride)*Speed+6*S(Age*1.6f)*Live;
  Hip=V(-108+Shift*.45,-Side,177+Rock*.92-100*Dead);
  Chest=V(58+Shift,Side,208+Rock+23*Inhale-32*Swipe-128*Dead+59*Rear-20*Stomp);
  const float Aim=U.DragonMove?FMath::Clamp(float(FRotator::NormalizeAxis(U.DragonAim-U.Yaw)),-30.f,30.f):0;
  Turn=Aim*.55f+(Fire?(-26*Load+52*(Ease((Beat-.55f)/.23f)-.5f)*Burst):0)
    +12*Windup-18*Swipe+4*S(Age*1.07f)*Live-38*Dead;
  Jaw=6+3*Breath+14*Inhale+29*Release+17*Windup+7*Swipe+2*Dead;
  const V Look=Dir(Turn);
  Throat=Chest+Front*(51+19*Release)+Look*24+Up*(78+16*Inhale-32*Release-29*Swipe-82*Dead);
  Skull=Chest+Front*48+Look*(57+19*Release+16*Swipe)+
   Up*(147+21*Inhale-71*Release-76*Swipe-160*Dead+5*Breath);
 }

 void Crown(){
  const V Y=Up^Dir(Turn);
  const float Pitch=-.22f+.07f*Inhale-.08f*Release+.35f*Dead;
  const V X=Dir(Turn)*C(Pitch)+Up*S(Pitch),Z=X^Y;
  auto At=[&](float Ahead,float Side,float Rise){return Skull+X*Ahead+Y*Side+Z*Rise;};
  auto Socket=[&](float A,float L,float W,float H){
   return Shell::Hoop{At(A,0,L),Y*W,Z*H};
  };
  // Back of the skull, eyebrow shelf, pinched bridge and flaring muzzle.
  const Shell::Hoop Face[]={
   Socket(-54,10,12,17),Socket(-29,12,59,49),Socket(12,15,74,56),
   Socket(53,14,59,45),Socket(88,6,43,34),Socket(123,4,48,32),Socket(145,3,38,26),
   Socket(150,2,1,1)
  };
  for(int I=0;I<7;++I)Mesh.Join(Face[I],Face[I+1],I==6?P.Low:I==2?P.Scale:P.Hide,P.Low,12);
  const float Open=Jaw*(PI/180.f);
  const V Fang=X*C(Open)-Z*S(Open),Rise=Fang^Y,Hinge=At(9,0,-22);
  auto Bite=[&](float A,float B,float H){return Hinge+Fang*A+Y*B+Rise*H;};
  auto Lip=[&](float A,float W,float H){return Shell::Hoop{Bite(A,0,-5),Y*W,Rise*H};};
  const Shell::Hoop Chin[]={Lip(-29,28,12),Lip(0,61,29),Lip(62,43,23),Lip(118,44,19),Lip(137,27,12),Lip(139,.2f,.2f)};
  for(int K=0;K<5;K++)Mesh.Join(Chin[K],Chin[K+1],P.Low,P.Belly);
  Mesh.Jewel(Bite(76,0,14),Fang*64,Y*37,Rise*7,Ink("481029"));
  Mesh.Jewel(Bite(75,0,19),Fang*49,Y*22,Rise*6,Release>.2f?P.Core:Ink("d13749"));
  Mesh.Jewel(At(73,0,-23),X*53,Y*39,Z*7,Ink("380d22"));
  Mesh.Rod(Bite(14,0,8),At(33,0,-17),29,26,P.Core);
  Mouth=(Bite(124,0,16)+At(138,0,-21))*.5;
  for(float Sign:{-1.f,1.f}){
   const V Out=Y*Sign;
   // Horns have a heavy ridged base, an outward curl and an ivory crown.
   V Root=At(-2,Sign*49,48);
   const V Curve[]={Root,At(-31,Sign*69,72),At(-72,Sign*91,88),
    At(-106,Sign*96,Glass?102:112),At(-132,Sign*(Glass?112:85),Glass?139:151)};
   Mesh.Mass(Root,V(28,28,26),P.Low);
   const float Widths[]={24,21,14,9,0};
   for(int K=0;K<4;K++){
    Mesh.Rod(Curve[K],Curve[K+1],Widths[K],Widths[K+1],K==0?P.Edge:P.Bone,8);
    if(K<3){
     Mesh.Rod(Curve[K],Curve[K]*.83+Curve[K+1]*.17,Widths[K]+2,Widths[K]+1,
      K?P.Edge:P.Low,8);
    }
   }
   // A recessed dark socket with a luminous iris under an overhanging brow.
   const V Eye=At(52,Sign*54,28);
   const V Across=(X-Out*.55-Z*.24).GetSafeNormal(),EyeSide=(Z^Across).GetSafeNormal();
   const V Outside=EyeSide*Sign;
   Mesh.Jewel(Eye,Across*27,EyeSide*11,Z*16,P.Low);
   Mesh.Jewel(Eye+Outside*8,Across*22,EyeSide*7,Z*11,P.Vein);
   Mesh.Jewel(Eye+Outside*12,Across*17,EyeSide*6,Z*9,P.Eye);
   Mesh.Jewel(Eye+Outside*17,Across*3,EyeSide*2,Z*8,Ink("180f21"),5);
   Mesh.Rod(At(73,Sign*46,31),At(20,Sign*64,52),8,17,P.High,5);
   Mesh.Rod(At(20,Sign*64,52),At(-52,Sign*85,75),17,0,P.Scale,5);
   // Three layers of geometric cheek fins, flared back from the jaw hinge.
   for(int K=0;K<3;K++){
    const V Base=At(20-K*8,Sign*(60-K*2),19-K*20);
    const V End=At(-82+9*K,Sign*(103-K*4),42-K*39);
    Mesh.Rod(Base,End,20-K*2,0,K==1?P.High:P.Scale,5);
    Mesh.Scale(Base-X*7,-X*31+Z*(9-K*8),Z*15,Out*19,K==0?P.High:P.Hide);
   }
   Mesh.Rod(At(-6,Sign*46,-15),At(-47,Sign*82,-78),15,0,P.Edge,6);
   Mesh.Jewel(At(133,Sign*24,22),X*16,Y*14,Z*9,P.High);
   Mesh.Jewel(At(141,Sign*24,27),X*12,Y*8,Z*5,P.Low);
   Mesh.Jewel(At(144,Sign*24,29),X*8,Y*5,Z*4,P.Core);
   for(int K=0;K<6;K++){
    const float A=46+17*K,W=Sign*(K<2?45:37);
    const float Tooth=K==4?33:K==0?25:16;
    Mesh.Rod(At(A,W,-10),At(A-4,W*1.05f,-12-Tooth),K==4?8:6,0,P.Bone);
    Mesh.Rod(Bite(A-4,W*.92f,3),Bite(A-1,W*.9f,K==1?27:17),5,0,P.Bone,5);
   }
  }
  Mesh.Rod(At(6,0,54),At(-36,0,Glass?129:104),22,0,P.High);
  Mesh.Rod(At(110,0,29),At(94,0,71),13,0,P.Edge);
  for(int K=0;K<3;K++)
   Mesh.Scale(At(8+32*K,0,67-K*13),-X*23+Z*8,Y*(28-5*K),Z*12,K?P.Scale:P.High);
 }
 void Trunk(){
  // The sternum runs under the head, so the silhouette reads in front
  // view too. Hoops turn gradually from the pelvis up the long throat.
  const V Rump=Hip-Front*73-Up*11;
  auto Ring=[](V Centre,float Width,float Height,float Tilt){
   return Shell::Hoop{Centre,Right*Width,(Up*C(Tilt)-Front*S(Tilt))*Height};
  };
  const Shell::Hoop Spine[]={
   Ring(Rump,50,53,-.11f),Ring(Hip,88,86,-.02f),Ring(Hip*.56+Chest*.44,86,87,.18f),
   Ring(Chest-Front*25,106,105,.29f),Ring(Chest+Front*25,104,102,.63f),
   Ring(Throat-Front*9-Up*18,78,76,1.12f),Ring(Throat,67,65,1.19f),
   Ring((Throat+Skull)*.5,55,57,1.19f),Ring(Skull,53,48,.7f)
  };
  for(int I=0;I<8;I++){
   const auto& A=Spine[I];const auto& B=Spine[I+1];
   Mesh.Join(A,B,P.Hide,P.Belly,12);
   const V Normal=A.Z.GetSafeNormal();
   const V Ridge=A.O+A.Z*.91;
   const float Length=(I<3?42:63)*(Glass?1.25f:1.f);
   Mesh.Rod(Ridge,Ridge+Normal*Length-Front*(I<5?36:12)+Up*12,I<5?21:12,0,
    I%2?P.High:P.Scale,5);
   const V Forward=(B.O-A.O).GetSafeNormal();
   const V Keel=A.O-A.Z*.985;
   Mesh.Scale(Keel,-Forward*23,Right*(I<5?61:35),-Normal*10,I%2?P.Edge:P.Belly);
   for(float Side:{-1.f,1.f}){
    for(int J=0;J<3;J++){
     const float Angle=.82f-J*.49f;
     const V At=A.O+A.Y*(C(Angle)*Side*.965)+A.Z*(S(Angle)*.97);
     const V Rise=(At-A.O).GetSafeNormal();
     V Ortho=(Forward^Rise).GetSafeNormal();
     Mesh.Scale(At-Forward*(J%2?9:0),-Forward*(I<5?33:18),Ortho*(I<5?27:19),
      Rise*(I<4?17:12),(I+J)%3==1?P.Scale:P.Hide);
     if(Glass||J==0){
      const V Seam=At+Rise*10;
      Mesh.Rod(Seam-Ortho*11,Seam+Forward*16+Ortho*10,2.8,1,Glass&&I%2?P.Core:P.Vein,4);
     }
    }
   }
  }
 }

 void Tail(){
  V Last=Hip-Front*73-Up*11;
  Shell::Hoop Ring{Last,Right*50,Up*53};
  const float Live=1-Dead;
  for(int I=1;I<=14;++I){
   const float T=I/14.f;
   const float Radius=49*(1-T)+7;
   const float Wave=S(Age*1.58f-5*T);
   // The first few vertebrae descend to the floor. Distal motion travels
   // down the tail after the shoulders have changed direction.
   const V Next(Hip.X-73-451*T+42*T*T*T,T*T*(94+120*Wave*Live)-T*Turn*1.4,
    (Hip.Z-11)*(1-Ease(T*1.39f))+(23+T*T*(68+Live*46*S(Age*2-4*T)))*Ease(T*1.39f)
     +T*Climb*69-52*T*T*Dead);
   const V X=(Next-Last).GetSafeNormal(),Y=(X^Up).GetSafeNormal(),Z=Y^X;
   const Shell::Hoop Tip{Next,Y*Radius,Z*Radius};
   Mesh.Join(Tip,Ring,I%2?P.Scale:P.Hide,P.Belly,8);
   Mesh.Rod(Next+Z*(Radius*.85),Next+Z*(Radius*1.47+10)+X*29,13-7*T,0,
    I%3?P.High:P.Edge,5);
   if(I%2==0)for(float Side:{-1.f,1.f}){
    const V Start=Next+Y*Side*Radius*.91;
    Mesh.Scale(Start,X*21,Z*Radius*.6,Y*Side*12,P.Scale);
   }
   if(I==14){
    Mesh.Scale(Next+X*15,X*49,Y*39,Z*17,P.High);
    Mesh.Scale(Next+X*15,X*49,Y*39,-Z*14,P.Hide);
    Mesh.Rod(Next,Next+X*89,12,0,P.Edge);
   }
   Last=Next;Ring=Tip;
  }
 }
 void Leg(float Side,bool Fore){
  const float Live=1-Dead;
  const float Step=Stride+(Side>0?0:PI)+(Fore?0:PI);
  const float Reach=Fore?(Side>0?Swipe:0):0;
  const float Lift=Fore?(Side>0?Windup:0):0;
  const V Joint=(Fore?Chest:Hip)+V(Fore?2:-8,Side*(Fore?73:70),1);
  const V Ankle((Fore?120:-112)+Side*18+Speed*41*S(Step)+Reach*127-Lift*26+
               Climb*(Fore?39:-64),Side*((Fore?121:111)+20*Lift+52*Dead),
               26+Speed*38*FMath::Max(0.f,C(Step))+Climb*143+Reach*52+Lift*108);
  const V Bend=Joint*.56+Ankle*.44+V(Fore?-65:69,Side*(28+22*Dead),Fore?2:13);
  const V Hock=Ankle+V(Fore?-21:-70,Side*(Fore?3:9),Live*(Fore?47:54)+5);
  const float Bulk=Fore?52:61;
  Mesh.Mass(Joint,V(Bulk*1.13,Bulk,Bulk*1.40),P.Hide,9);
  Mesh.Rod(Joint,Bend,Bulk*.96f,Bulk*.76f,P.Hide,8);
  Mesh.Mass(Bend,V(43,42,44),P.Scale);
  Mesh.Rod(Bend,Hock,39,24,P.Hide,8);
  Mesh.Rod(Hock,Ankle,25,27,P.Low,7);
  Mesh.Rod(Hock,Hock+V(-46,Side*13,7),13,0,P.Edge);
  const V Out=Right*Side;
  for(int I=0;I<3;I++){
   const V Patch=Joint+Out*(Bulk*.88)+V(I*(-13),0,37-I*24);
   Mesh.Scale(Patch,V(-38,0,-22),V(-14,0,23),Out*(19-I*2),I==0?P.High:P.Scale);
  }
  const V Spur=Bend+Out*26;
  Mesh.Rod(Spur,Spur+V(-50,Side*36,20),18,0,P.Edge);
  Mesh.Mass(Ankle+Front*14,V(51,45,28),P.Hide);
  for(int I=-1;I<=1;++I){
   const V Digit=Dir(I*20+Side*8);
   const V Knuckle=Ankle+Digit*(I?40:49)+Right*I*13-Up*6;
   Mesh.Mass(Knuckle,V(29,17,17),P.Scale,6);
   const V Claw=Knuckle+Digit*22+Up*1;
   Mesh.Rod(Knuckle,Claw,14,10,P.Edge);
   Mesh.Rod(Claw,Claw+Digit*23-Up*18,10,0,P.Bone);
  }
 }
 void Wing(float Side){
  // A folded humerus, a swept forearm and five distinct fingers. Rotation
  // at the shoulder pulls the web taut and the wrist follows the downbeat.
  const V Shoulder=Chest+V(-42,Side*70,49);
  const float Live=1-Dead;
  const float Slow=S(Age*1.85f+.15f*Side);
  const float Sweep=.064f*Slow+.41f*Spread+.17f*Climb;
  auto Point=[&](float Ahead,float Wide,float High){
   const float Theta=Sweep*(.36f+.64f*Wide/560.f);
   const float Lateral=Wide*C(Theta)-High*S(Theta);
   const float Height=High*C(Theta)+Wide*S(Theta);
   return Shoulder+V(Ahead-Dead*Wide*.35f,Side*Lateral*(1-.44f*Dead),
                     Height*Live-Dead*(79+Lateral*.051f));
  };
  const V Elbow=Point(-100,129,91);
  const V Wrist=Point(21,244,234+6*Slow);
  const V Tips[]={Point(-54,562,93),Point(-235,506,-15),Point(-356,393,-77),
                  Point(-376,221,-97),Point(-251,69,-97),Hip+V(0,Side*58,18)};
  const V Hinge=Point(14,388,220);
  Mesh.Mass(Shoulder,V(59,49,54),P.Hide);
  Mesh.Rod(Shoulder,Elbow,43,29,P.Hide,8);
  Mesh.Rod(Elbow,Wrist,30,23,P.Scale,8);
  Mesh.Rod(Elbow,Elbow+V(-67,Side*19,19),17,0,P.Edge);
  Mesh.Mass(Wrist,V(29,27,33),P.Scale);
  Mesh.Rod(Wrist,Wrist+V(3,Side*21,46),18,11,P.Edge);
  Mesh.Rod(Wrist+V(3,Side*21,46),Wrist+V(33,Side*23,69),11,0,P.Bone);
  Mesh.Sail(Elbow,Wrist,Tips[5],P.WebShade);
  Mesh.Sail(Shoulder,Elbow,Tips[5],P.WebShade);
  auto Knuckle=[&](int I){
   return I==0?Hinge:Wrist*.55+Tips[I]*.45+Up*(Live*(37-I*3))+Front*(I==1?22:0);
  };
  auto Rib=[&](int I,float T){
   const V Middle=Knuckle(I);
   if(T<.5f)return Wrist+(Middle-Wrist)*(2*T);
   return Middle+(Tips[I]-Middle)*(2*T-1);
  };
  for(int I=0;I<5;I++){
   const V Bend=Knuckle(I);
   const float Thickness=I==0?18:11;
   Mesh.Rod(Wrist,Bend,Thickness,Thickness*.78f,I==0?P.Scale:P.Hide);
   Mesh.Rod(Bend,Tips[I],Thickness*.81f,5,I==0?P.High:P.Hide);
   Mesh.Rod(Tips[I],Tips[I]+(Tips[I]-Bend).GetSafeNormal()*31,7,0,P.Bone);
   if(I==0){
    Mesh.Rod(Bend,Bend+V(10,Side*37,38),12,0,P.Bone);
    Mesh.Rod(Wrist+Up*13,Bend+Up*13,4,3,P.Edge,4);
   }
   auto Web=[&](int Row,int Col){
    const float Across=Col*.25f,T=Row*.25f;
    const float Bow=S(PI*Across);
    const V A=Rib(I,T),B=Rib(I+1,T);
    const V Span=A+(B-A)*Across;
    // Scallop the trailing edge and let the centre billow between spars.
    const float Notch=(I==0?.16f:.22f)*Bow*T*T*T;
    return Span+(Wrist-Span)*Notch+Up*(Live*Bow*S(PI*T)*(17+9*Spread));
   };
   for(int Row=0;Row<4;Row++)for(int Col=0;Col<4;Col++){
    const V A=Web(Row,Col),B=Web(Row+1,Col),E=Web(Row+1,Col+1),F=Web(Row,Col+1);
    const float Fade=.15f+.19f*Row;
    const Tone Dye=(P.Silk*(1-Fade)+P.WebShade*Fade)*(1.f+.055f*(Col%2)+.19f*Inhale);
    Mesh.Sail(A,B,E,Dye);
    if(Row)Mesh.Sail(A,E,F,Dye);
    if(Row==3)Mesh.Rod(B,E,3.6,3.6,P.Low,4);
   }
   if(Glass){
    const V Fracture[]={Wrist,Web(1,1),Web(2,1),Web(2,2),Web(3,2)};
    for(int J=0;J<4;J++)
     Mesh.Rod(Fracture[J],Fracture[J+1],3.6f-.53f*J,3.1f-.58f*J,J==0?P.Core:P.Vein,4);
    Mesh.Rod(Web(2,1),Web(3,0),1.6f,.35f,P.Core,4);
   }
  }
 }
};
}
void FRoadGame::DragonPose(Road::Unit& U,float D){
 if(!U.Body||!U.DragonKind)return;
 // DragonAge and DragonPhase advance in the combat simulation. This mesh
 // can be resampled with a zero delta for the very first frame.
 (void)D;
 if(!U.DragonMesh){
  auto* Part=NewObject<UProceduralMeshComponent>(U.Body);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetCanEverAffectNavigation(false);
  Part->SetCastShadow(true);
  Part->SetupAttachment(U.Body->GetRootComponent());
  Part->SetAbsolute(false,true,true);
  Part->SetMaterial(0,SummerPaint(Host));
  U.Body->AddInstanceComponent(Part);
  Part->RegisterComponent();
  U.DragonMesh=Part;
 }
 const FRotator Facing(0,U.Yaw,0);
 U.DragonMesh->SetWorldLocationAndRotation(U.Feet(),Facing);
 U.DragonMesh->SetVisibility(true);
 Road::DragonSculpt::Sculpture Dragon(U);
 Dragon.Trunk();
 Dragon.Tail();
 for(float Side:{-1.f,1.f}){
  Dragon.Leg(Side,false);Dragon.Leg(Side,true);Dragon.Wing(Side);
 }
 Dragon.Crown();
 U.DragonMouth=U.Feet()+Facing.RotateVector(Dragon.Mouth);
 Dragon.Mesh.Publish(U.DragonMesh);
}
