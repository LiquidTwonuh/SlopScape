// Windborne seeds, cinders and snow are continuous in world coordinates.
// Wrap the particle field just outside the view so it stays small at sea.
if(!Flying){
 const char* Veils[]={"ffdc8a","ff8b2e","ffdd9b","d8f6ff","9cffae","c29fff","ff6532"};
 const FLinearColor AirTint=Ink(AtSea?"b6edff":Veils[Region]);
 const bool Snowfall=!AtSea&&Region==3;
 const V Anchor=P.Feet();
 auto Wrap=[](double Delta,double Width){return Delta-Width*FMath::FloorToDouble(Delta/Width+.5);};
 int Count=Video.Effects<=0?32:(Snowfall?490:Region?206:102);
 for(int I=1;I<=Count;++I){
  double Drift=Time*(Snowfall?133.:63.),Wobble=Time*1.77+I*3.7;
  const double Height=Snowfall?-151.:Region==6?98.:Region==1?-55.:21.;
  V Spot=Anchor+V(Wrap(I*2409.12+Drift+S(Wobble)*44-Anchor.X,3900),
                  Wrap(I*1221.31+I*I*.736+Drift*.62+C(Wobble*.53)*86-Anchor.Y,3900),
                  Wrap(I*845.13+Time*Height+S(Wobble*.43)*36-Anchor.Z,1420)+418);
  if(Spot.Z<Anchor.Z-230||Spot.Z< -825)continue;
  float Fade=Sat((1930-V::Dist2D(Spot,Anchor))/420.f)*Sat((V::Dist(Spot,Eye)-120)/211.);
  if(Fade<=0)continue;
  float Size=Snowfall?3.4f:Region==1?5.f:2.6f;
  const V Trail=V(1,.21,Height/98.)*Size;
  Stroke(Spot-Trail,Spot+Trail,Size,AirTint,(.53f+.3f*S(Wobble))*Fade);
 }
 // A passing curl traces the same prevailing direction as the grass.
 // Seed each gust once in world space, never pin its tail to the camera.
 if(Video.Breeze&&Anchor.Z>-870){
  const V Along=V(1,.43,0).GetSafeNormal(),Cross=Up^Along;
  static const FLinearColor Air=Ink("defbff");
  const double PitchX=1460.,PitchY=1130.;
  const int I0=FMath::RoundToInt((Anchor|Along)/PitchX),J0=FMath::RoundToInt((Anchor|Cross)/PitchY);
  for(int I=I0-2;I<=I0+2;++I)for(int J=J0-2;J<=J0+2;++J){
   const float Seed=I*17.45f+J*39.1f;
   float Life=FMath::Frac(Time*.148f+42.f+S(Seed)*12.f);
   if(Life>.36f||Life<0)continue;
   Life/=.36f;
   V Center=Along*(I*PitchX+430*C(Seed*11))+Cross*(J*PitchY+250*S(Seed*7));
   double Dist=V::Dist2D(Anchor,Center);
   if(Dist>2250||Dist<460)continue;
   double Alt=AtSea?-800.:Ground(Center+Up*Anchor.Z).Z;
   if(FMath::Abs(Alt-Anchor.Z)>650)continue;
   Center.Z=Alt+111+83*S(Seed*2);
   float Gain=Ease((Dist-460)/310)*(1-Ease((Dist-1560)/690))*S(Life*PI);
   V Last=Center;
   for(int K=0;K<=31;++K){
    float T=K/31.f,L=Life*1.51f-.52f+.48f*T;
    float Curl=Ease((L-.26f)/.43f);
    float A=Curl*2*PI;
    V Spot=Center+Along*((L-.5)*931+92*S(A))+Cross*(41*S(L*9+Seed));
    Spot.Z+=31*C(7*L+Seed)+(J%3==0?92:23)*(1-C(A))+L*78;
    if(K){
     Stroke(Last,Spot,2.75f*S(PI*T),Air,.13f*Gain*S(PI*T));
     if(K<22)Stroke(Last-Up*12,Spot-Up*12,1.4,Air,.068f*Gain*S(PI*K/22));
    }
    Last=Spot;
   }
  }
 }
 // Delicate pairs of drifting lights on the distant end of a marked trail.
 if(Sites.IsValidIndex(Destination)){
  V Landmark=Sites[Destination].At;
  float Distance=V::Dist(Anchor,Landmark);
  if(Distance<32000){
   Stroke(Landmark,Landmark+Up*4600,70,Ink("ffcb72"),.27f);
   for(int J=0;J<4;++J){
    const float Rise=FMath::Frac(Time*.4f+J*.25f);
    Star(Landmark+Up*(60+900*Rise)+Dir(Time*75+J*90)*61,21,Ink("ffe9a0"),S(PI*Rise));
   }
  }
 }
}
