 case LegendId::Frostborn:{
  const float Breath=.69f+.18f*S(T*3.1f)+.11f*S(T*5.3f);
  // Keep the cold light on the camera side of the two-faced gemstone.
  const double NearFace=(Viewer-World.GetLocation())|X;
  const double Face=NearFace<0?-1.:1.;
  const V Stone=Local(0,Face*10.8,17);
  Paint.Mark(Glow,Stone,Z,24,27,Ice,Power*Breath*.81f);
  Paint.Mark(Glint,Stone,Z,8,12,Moon,Power*Pulse);
  const float Tide=FMath::Frac(T*.41f);
  Paint.Mark(Glint,Local(0,Face*3.6,36+80*Tide),Y,4,9,Moon,Power*S(Tide*PI));
  // Luminous thread just outside the sharpened edge. A thin inner
  // filament catches the light under alternating turns of the braid.
  for(int Side:{-1,1}){
   Paint.Ribbon(20,1.5f,Ice,Power*Breath,[&](float U){
    return Local(Side*(12.1f-4.2f*U+1.25f*S(17*U)),Face*2.3,27+102*U);
   },.58f);
   Paint.Ribbon(30,.94f,Moon,Power*Breath,[&](float U){
    return Local(Side*2.35*S(10*PI*U),Face*3.61,36+80*U);
   },.13f);
  }
  // Vapor spills down in world space. Isolated facets orbit the blade
  // for one cycle before vanishing, with no extra gameplay particles.
  const int Count=Rich?12:6;
  for(int I=0;I<Count;++I){
   const float Seed=I*2.399963f,Age=FMath::Frac(.75f*T+.618f*I);
   const float Life=S(Age*PI)*Power;
   const V Ray=X*C(Seed+Age)+Y*S(Seed+Age);
   const V Spot=Local(0,0,28+99*FMath::Frac(.382f*I+.17f))+Ray*(11+14*Age)-Up*(31*Age*Age);
   if(I%2==0)Paint.Mark(ERelicBrush::Mist,Spot,Up,11,18,Ice,.35f*Life,Seed);
   else Paint.Mark(Glint,Spot,Z,2.4,4.2,Moon,.92f*Life);
  }
  break;
 }
 case LegendId::SloppyToppy:
 case LegendId::Assbringer:{
  const bool Staff=Relic->Id==LegendId::SloppyToppy;
  const float CoalPulse=Sat(.72f+.2f*S(4.8f*T)+.08f*C(10.9f*T));
  const auto White=Ink("fff4ba"),Blood=Ink("fa2906");
  const int Tongues=Rich?5:3;
  if(Staff){
   for(int End:{-1,1}){
    const V Center=Local(0,0,End*96);
    const V Rise=Up*1.08+Z*(End*.37);
    const V Bright=Center+(Viewer-Center).GetSafeNormal()*5.2;
    Paint.Mark(Glow,Bright,Z,23,29,Ember,Power*CoalPulse*.9f);
    Paint.Mark(Glint,Bright,Z,11,14,White,Power*Pulse);
    // Fire climbs against gravity independently of the axis of the pole.
    for(int N=0;N<Tongues;++N){
     const float Seed=N*2.41f+End,Phase=Seed+T*7;
     const V Ray=Y*C(Seed)+X*S(Seed);
     const V Plume=Rise+Ray*(.32+.2*S(Phase));
     const V At=Center+Ray*(6.5+S(Phase)*1.1);
     const float Size=14+4*S(Phase)+3*C(Phase*.7f);
     Paint.Mark(ERelicBrush::Fire,At+Plume*8,Plume,7.8,Size,Ember,.76f*Power,Seed);
     Paint.Mark(ERelicBrush::Fire,At+Plume*3,Plume,4.3,Size*.62f,Sun,Power,Seed+.5f);
     const float Age=FMath::Frac(1.25f*T+.618f*N+.13f*End);
     Paint.Mark(Glint,At+Plume*(14+Age*29)+Ray*4*S(Age*4),Up,2,4,Sun,S(Age*PI)*Power);
    }
    // Keep the seams bright at a distance without tinting the leather.
    for(int I=0;I<3;++I){
     Paint.Ribbon(8,.95f,Ember,Power*CoalPulse,[&](float U){
      const V Radial=World.TransformVector(Dir(I*120+13*C(U*8*PI))*(2.98+U));
      return Local(0,0,End*(24+U*46))+Radial;
     },.1f);
    }
   }
  }else{
   const double Face=((Viewer-World.GetLocation())|X)>0?1.:-1.;
   auto Seam=[&](float U){
    return Local(.19*S(U*26+T*4),Face*(2.42-1.9*U*U*U*U),21+U*121.5);
   };
   Paint.Ribbon(14,7.8f,Blood,Power*(.57f+.2f*CoalPulse),Seam,.52f);
   Paint.Ribbon(14,3.5f,Sun,Power,Seam,.66f);
   Paint.Ribbon(14,1.4f,White,Power*CoalPulse,Seam,.72f);
   for(int N=0;N<Tongues*2;++N){
    const float Seed=N*2.38f;
    const float Age=FMath::Frac(T*.79f+N*.618f);
    const V At=Seam(.1f+.84f*N/(Tongues*2));
    const V Plume=Up*.82+Y*(N%2?.59:-.59)+Z*.23;
    Paint.Mark(ERelicBrush::Fire,At+Plume*(1+3*Age),Plume,4.7f,8+3*C(Seed+T*7),Ember,.64f*Power,Seed);
    Paint.Mark(Glint,At+Plume*(6+Age*23),Plume,2.4f,4,Sun,S(PI*Age)*Power,Seed);
   }
   for(double Jewel:{13.5,-30.}){
    const V At=Local(0,Face*(Jewel>0?8.25:5.5),Jewel);
    Paint.Mark(Glow,At,Z,12,16,Ink("15fd73"),.48f*Power*CoalPulse);
    Paint.Mark(Glint,At,Z,4,7,Ink("c2ffcb"),Power*Pulse);
   }
  }
  // Shed small sparks into the game's ballistic particle pool. Once
  // released, they follow gravity instead of snapping back with the blade.
  const float Rate=Rich?21.f:10.f;
  const int Tick=FMath::FloorToInt(T*Rate);
  if(!Portrait&&Menu==Play&&Power>.2f&&Sparks.Num()<164&&Tick>FMath::FloorToInt((T-LastDt)*Rate)){
   const V Start=Staff?Local(0,0,Tick%2?96:-96):Local(0,0,36+100*FMath::Frac(Tick*.618f));
   const V Drift=Dir(Tick*137.5f)*(64+27*C(Tick))+Up*(142+41*S(Tick*1.3f));
   Sparks.Add({Start,Drift,Tick%3?Sun:Ember,.35f,1.08f,{}});
  }
  break;
 }
