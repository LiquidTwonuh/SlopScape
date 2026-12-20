{
 const bool WinterSteel=Sheet.FrostBlade();
 const auto Solar=WinterSteel?Rime:Ink("ffbc44"),WhiteHot=WinterSteel?Snow:Ink("fffbc6"),
  Cinder=WinterSteel?Ink("50b5ff"):Ink("ff541c"),Blood=WinterSteel?Ink("83f6ff"):Ink("ff3667"),
  Soul=WinterSteel?Snow:Ink("42ffbd");
 static const FLinearColor Ice=Ink("8deeff"),Moss=Ink("a9f677"),Venom=Ink("71ff88"),
  Onyx=Ink("bf77ff"),Ivory=Ink("fff4dc");
 const bool Fine=Video.Effects>=2;
 // Broad cutting stroke with a bright leading edge and feathered ends.
 auto Slice=[&](V At,V Look,V Cross,float R,float Start,float Length,FLinearColor HueArt,float Strength){
  V LastPoint=At,LastBase=At;
  const int N=Fine?21:14;
  for(int J=0;J<=N;J++){
   float T=float(J)/N;
   float A=FMath::DegreesToRadians(Start+Length*T);
   float Weight=FMath::Sqrt(FMath::Max(0.f,S(PI*T)));
   V Ray=Look*C(A)+Cross*S(A);
   V Point=At+Ray*(R*(.87+.13*T));
   V Base=Point-Ray*(R*.32*Weight);
   if(J){
    Quad(LastPoint,Point,Base,LastBase,HueArt,Strength*.74f,0);
    Stroke(LastPoint,Point,4,WhiteHot,Weight*Strength);
   }
   LastPoint=Point;LastBase=Base;
  }
 };
 // Double-ended shard. Its silhouette follows the flight vector.
 auto Thorn=[&](V Base,V Tip,float Width,FLinearColor H,float Strength){
  V Span=((Tip-Base)^(Eye-Base)).GetSafeNormal()*Width;
  V Heart=Base+(Tip-Base)*.28;
  Quad(Heart+Span,Heart-Span,Tip,Tip,H,Strength,.3f);
  Quad(Heart-Span,Heart+Span,Base,Base,H,Strength,.1f);
  Stroke(Base,Tip,Width*.35,Ivory,Strength);
 };
 for(const auto& B:Shots){
  if(B.Elemental()||B.Enemy||B.Action<0||B.Radius>=400||B.Action==3||B.Kind==2)continue;
  V Head=B.VisualAt(Sat(B.Age/B.Life));
  V Axis=(B.End-B.P).GetSafeNormal(),Side=(Axis^Up).GetSafeNormal(),Rise=Side^Axis;
  const bool Dagger=B.Kind==8||B.Kind==9;
  {
   const auto H=B.Kind==7?(B.Action==9?Ivory:Soul):B.Kind==10?Solar:B.Kind==0?Cinder:Dagger?Onyx:Moss;
   Thorn(Head-Axis*(Dagger?36:84),Head+Axis*26,Dagger?9:14,H,1);
   if(B.Kind==10){
    // Barbed line stays physically attached during flight.
    Stroke(B.P,Head,2,Solar,.64);
    for(int Sign:{-1,1})Thorn(Head+Axis*7,Head-Axis*29+Side*18*Sign,6,Ivory,1);
   }else if(B.Kind==7||B.Action==9||B.Action==0){
    for(int Sign:{-1,1}){
     V LastPoint=Head;
     for(int I=1;I<=13;I++){
      float Q=Time*17-I*.43f;
      V At=Head-Axis*I*18+(Side*S(Q)+Rise*C(Q))*Sign*29*S(I*.24f);
      Stroke(LastPoint,At,9-I*.59f,H,.75);LastPoint=At;
     }
    }
   }
  }
 }
 for(const ArtEcho& Echo:ArtEchoes){
  const int Id=Echo.Id;
  if((Id>=20&&Id<=29)||(Id>=120&&Id<=122)||Id==126)continue;
  const float Age=Time-Echo.Birth,T=Sat(Age/Echo.Life);
  const float Fade=1-Ease((T-.13f)/.87f);
  const float KickArc=1-FMath::Square(1-Sat(Age/.34f));
  const float Pop=1-Ease(Age/.36f);
  const V Fwd=Dir(Echo.Yaw),Side=Up^Fwd;
  const V FloorPt=Echo.A+Up*8,Chest=Echo.A+Up*102,FrontPt=Chest+Fwd*101;
  const V GroundPt=Echo.B+Up*10;
  auto Cut=[&](float Tilt,float Size,FLinearColor H,float Shift=0.f){
   float Rad=FMath::DegreesToRadians(Tilt);
   Slice(Chest,Fwd,Side*C(Rad)+Up*S(Rad),Size*(.69f+.31f*KickArc),Shift-117+KickArc*49,141,H,Fade);
  };
  auto Nova=[&](V At,float Radius,float Height,int Spikes,FLinearColor H){
   Pool(At,35+(Radius*1.18-35)*KickArc,H,Pop,Age*4);
   Bounce(At+Up*60,H,6100*Pop);
   for(int J=0;J<Spikes;J++){
    V Ray=Dir(Echo.Yaw+J*360.f/Spikes);
    const V To=At+Ray*(Radius*(.64+.26*C(J*7))*KickArc);
    V Tip=To+Ray*45+Up*(Height*(.72+.25*C(J*17))*(1-T*.6));
    BrushAt(WinterSteel?Glass:Fire,(To+Tip)*.5,Tip-To,27,V::Dist(Tip,To),H,Fade*.87,J+Age*5);
    if(Fine&&J%3==0)Star(Tip,10,H,Fade);
   }
  };
  auto Halo=[&](V At,float Radius,int Count,FLinearColor H){
   float A=1-Ease((T-.67f)/.33f);
   for(int J=0;J<Count;J++){
    float Angle=Echo.Yaw+J*360.f/Count+Age*88;
    V Ray=Dir(Angle);
    Arc(At,Radius,Angle+6,360.f/Count-12,H,A*.77,9);
    V Glyph=At+Ray*Radius;
    Thorn(Glyph-Ray*31,Glyph+Ray*22,10,H,A);
    if(Fine)Star(Glyph,11,H,A*.72f);
   }
  };
  auto Crown=[&](V At,int Petals,float Height,float Width,FLinearColor H,bool Inward=false){
   for(int J=0;J<Petals;J++){
    float Phase=T;
    if(Echo.Life>1)Phase=FMath::Frac(Age*1.24f+J*.474f);
    V Ray=Dir(Echo.Yaw+J*360.f/Petals+Age*57);
    V Origin=At+Ray*(Width*(Inward?1-Phase:Phase)*.82);
    V Tip=Origin+Ray*(Inward?-47:47)+Up*Height*(.45+.55*S(Phase*PI));
    BrushAt(WinterSteel?Glass:Fire,(Origin+Tip)*.5,Tip-Origin,Width*.12,Height*.84,H,Fade*S(Phase*PI),J+Age*4);
    DotAt(Glint,Tip,18,H,Fade*S(Phase*PI));
   }
  };
  auto Pillar=[&](V At,float Radius,float Height,FLinearColor H,float Power){
   for(int J=0;J<7;J++){
    V Ray=Dir(J*360.f/7+Time*122);
    V Base=At+Ray*Radius;
    BrushAt(WinterSteel?Glass:Fire,Base+Up*Height*.41,Up-Ray*.17,Radius*.6,Height*(.53+.21*C(J*17)),H,.69*Power,J+Age*4);
   }
   Stroke(At,At+Up*Height,Radius*.46,WhiteHot,.89f*Power);
   Star(At+Up*56,Radius,H,Power);
   Bounce(At+Up*120,H,Power*8530);
  };
  auto Wings=[&](FLinearColor H,float Lift){
   for(int Sign:{-1,1})for(int J=0;J<5;J++){
    V A=Chest-Fwd*(27+J*11)+Side*(18*Sign)+Up*(22-J*12);
    V B=A+Side*Sign*(96+(1-J*.11)*114*KickArc)+Up*(Lift-31*J)-Fwd*(66+13*J);
    Thorn(A,B,15,H,Fade);
   }
  };
  auto GuardArc=[&](V At,float Radius,FLinearColor H,float Spin){
   Slice(At,Side,Up,Radius,Spin,178,H,Fade);
   Slice(At,Side,Up,Radius,180+Spin,178,H,Fade);
  };
  auto Flights=[&](int Count,float Angle,float Size,FLinearColor H){
   for(int J=0;J<Count;J++){
    V Ray=Fwd.RotateAngleAxis((J-.5*(Count-1))*Angle,Up);
    V Start=Chest+Up*29+Ray*(29+Size*KickArc*.51);
    Thorn(Start,Start+Ray*Size*.49,11,H,Pop);
   }
  };
  switch(Id){
   // Greatsword. Iron Cyclone and Quake use their own persistent geometry.
   case 0:Cut(13,281,Solar);Flights(3,9,345,WhiteHot);break;
   case 2:Nova(FloorPt,300,162,11,Solar);Pillar(FloorPt,76,565,Solar,Pop);break;
   case 3:Cut(-86,235,Cinder);break;
   case 4:Cut(-39,271,Ice,14);break;
   case 5:Cut(65,261,WhiteHot);Wings(Ice,51);break;
   case 6:Cut(-76,290,Solar);Pillar(FloorPt+Fwd*165,56,460,Cinder,Pop);break;
   case 8:for(int J=0;J<3;J++)Cut(J*19-17,239+J*31,Ice,120*J+236*KickArc);break;
   case 9:Cut(6,320,Blood);Crown(FloorPt,11,144,355,Blood,true);break;
   case 103:Nova(FloorPt,145,230,5,Cinder);break;
   // Shield strikes and wards move along the guard normal.
   case 10:Nova(FloorPt,370,107,12,Ice);Halo(FloorPt,173,4,WhiteHot);break;
   case 11:GuardArc(FrontPt+Fwd*(81*KickArc),94*KickArc+45,Solar,0);Star(FrontPt,94,Solar,Pop);break;
   case 12:Wings(Ice,136);Halo(FloorPt,171,6,Ice);break;
   case 13:Cut(26,251,Solar);GuardArc(FrontPt,91,WhiteHot,150*KickArc);break;
   case 14:Flights(5,16,225,Solar);GuardArc(FrontPt,134,Ice,84);break;
   case 15:Cut(-24,201,Ice,-46);Cut(6,229,Ice,-63);break;
   case 16:for(int J=0;J<3;J++)Arc(FloorPt+Up*J*39,45+(301-62*J)*KickArc,0,360,Solar,Fade,17);break;
   case 17:Flights(2,13,259,Solar);Cut(38,200,WhiteHot,26);break;
   case 18:Cut(-64,236,Blood);Crown(FloorPt+Fwd*189,6,196,99,Solar);break;
   case 19:for(int J=0;J<5;J++){
    V Ray=Dir(Echo.Yaw+J*72+Age*93);
    Slice(P.Feet()+Up*101+Ray*136,Up^Ray,Up,78,0,353,Ice,Fade);
   }break;
   case 145:Nova(FloorPt,315,119,8,Cinder);Pillar(FloorPt,51,295,Solar,Pop);break;
   // Daggers: paired cuts, rising hooks and short punctures.
   case 30:Cut(-27,209,Onyx);Flights(1,0,333,Ivory);break;
   case 31:Flights(7,9,259,Ivory);break;
   case 32:Cut(42,228,Onyx);GuardArc(Chest-Fwd*155,133,Onyx,188*KickArc);break;
   case 33:Cut(-65,195,Blood);Crown(FloorPt+Fwd*126,7,139,105,Venom);break;
   case 34:Wings(Onyx,44);Cut(22,260,Onyx,143);break;
   case 35:Cut(-44,193,Onyx);Cut(44,193,Ivory);break;
   case 36:Cut(83,247,Ivory);Crown(FloorPt,7,286,285,Onyx);break;
   case 37:Cut(13,186,Venom);Cut(-22,224,Venom,34);break;
   case 38:for(int J=0;J<6;J++)Cut(16,245,Onyx,60*J+221*KickArc);break;
   case 39:Flights(7,19,205,Venom);break;
   case 131:case 139:Star(Echo.A,33,Id==131?Ivory:Venom,Fade);break;
   // Bows: fletching wakes, twisting gusts and tethered shafts.
   case 40:Flights(1,0,420,Moss);GuardArc(FrontPt+Up*36,49+65*KickArc,Moss,115*KickArc);break;
   case 41:for(int J=0;J<12;J++){
    float Phase=FMath::Frac(Age*1.8f+J*.754f);
    V Base=GroundPt+Dir(J*137)*(61+346*FMath::Frac(J*.322f));
    V At=Base+(Up*612-Fwd*214)*(1-Phase);
    Thorn(At,At-Up*91+Fwd*29,9,Ivory,S(Phase*PI)*Fade);
   }break;
   case 42:Flights(1,0,272,Solar);Wings(Ivory,21);break;
   case 43:Halo(GroundPt,329,8,Ice);Crown(GroundPt,11,104,376,Ice,true);break;
   case 44:Flights(5,7,304,Moss);break;
   case 45:Star(FrontPt+Up*31,93,Cinder,Pop);Flights(1,0,219,Solar);break;
   case 46:GuardArc(FrontPt+Fwd*KickArc*158+Up*42,64,Solar,45);break;
   case 47:Cut(19,205,Ice,74);Wings(Moss,116);break;
   case 48:Flights(1,0,323,Venom);Crown(FloorPt,6,90,107,Moss,true);break;
   case 49:for(int J=0;J<3;J++)GuardArc(FrontPt+Up*34+Fwd*(KickArc*447+J*81),102-J*18,Ice,Time*181+J*30);break;
   case 142:case 144:case 147:case 146:Star(Echo.A,63,Id==146?Solar:Moss,Pop);break;
   case 148:Crown(FloorPt-Up*56,7,180,86,Moss,true);break;
   // Paladin: radial seals, shafts of light and swept gold feathers.
   case 50:Cut(-77,206,Solar);Pillar(FloorPt+Fwd*144,37,376,WhiteHot,Pop);break;
   case 51:Halo(FloorPt,276,9,Solar);Halo(FloorPt,125,3,WhiteHot);break;
   case 52:Crown(FloorPt,10,269,171,Solar,true);Wings(WhiteHot,164);break;
   case 53:Pillar(GroundPt,99,826,Solar,.68f*Fade);Halo(GroundPt,370,5,Ivory);break;
   case 54:Wings(Solar,127);Flights(3,11,343,WhiteHot);break;
   case 55:Nova(FloorPt,400,178,15,Solar);Pillar(FloorPt+Fwd*149,115,785,WhiteHot,Pop);break;
   case 56:Halo(FloorPt,146,6,Solar);for(int J=0;J<5;J++){
    V Ray=Dir(Echo.Yaw+J*36);
    Slice(P.Feet()+Up*3,Ray,Up,209,0,180,Solar,Fade*.84);
   }break;
   case 57:for(int J=0;J<4;J++)Cut(8,195+290*KickArc,Solar,90*J+142*KickArc);break;
   case 58:Wings(WhiteHot,115);Nova(FloorPt,400,245,13,Solar);break;
   case 59:Wings(Solar,54);Cut(-54,276,WhiteHot,39);break;
   // Necromancer: rising teeth, folding petals and pulled souls.
   case 60:Flights(1,0,356,Soul);GuardArc(FrontPt,57,Soul,186*KickArc);break;
   case 61:Nova(GroundPt,372,107,13,Soul);Crown(GroundPt,8,261,270,Onyx);break;
   case 62:case 67:{
    V Hand=Chest+Fwd*39+Up*29;
    const int N=Id==62?3:5;
    for(int J=0;J<N;J++){
     V LastPoint=Hand;
     for(int K=1;K<=16;K++){
      float Phase=K/16.f;
      float Angle=PI*2*J/N+T*11-Phase*6;
      V At=Hand+(GroundPt+Up*85-Hand)*Phase+(Up*S(Angle)+Side*C(Angle))*59*S(PI*Phase);
      Stroke(LastPoint,At,12,Id==62?Soul:Onyx,Fade*.52f);
      if(K==int((1-T)*16))Star(At,18,Ivory,Fade);
      LastPoint=At;
     }
    }
   }break;
   case 63:Crown(GroundPt,12,441,420,Onyx,true);break;
   case 64:Pillar(GroundPt,89,320,Soul,Fade);Halo(GroundPt,162,5,Onyx);break;
   case 65:Nova(GroundPt,450,256,17,Blood);Crown(GroundPt,7,211,244,Soul);break;
   case 66:Wings(Soul,52);Cut(-17,239,Onyx,131);break;
   case 68:for(int J=0;J<9;J++){
    V At=GroundPt+Dir(40*J+Echo.Yaw)*353;
    Thorn(At,At+Up*(91+32*C(J*7+Time*3)),18,Soul,1-Ease((T-.74f)/.26f));
   }Halo(GroundPt,354,9,Soul);break;
   case 69:Flights(1,0,416,Ivory);GuardArc(FrontPt+Up*32,82,Soul,93*KickArc);break;
   case 160:Crown(FloorPt,6,88,121,Soul,true);break;
   default:break;
  }
 }
}
