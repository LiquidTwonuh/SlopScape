// The long swell deforms the sea mesh itself. Foam and reflected sun
// ride that same surface in the existing depth-tested ribbon batch.
{
 const double WaterClock=W->GetTimeSeconds();
 const V Anchor=P.Feet();
 const bool Inland=FMath::Max(FMath::Abs(Anchor.X),FMath::Abs(Anchor.Y))<12900.;
 const bool TideVisible=!Inland&&(AtSea||Flying||Anchor.Z<5100.);
 const FLinearColor Surf=Ink("adf6ee"),Spume=Ink("e6fff8"),Jade=Ink("48ccbd"),Gleam=Ink("ffe6b6");
 if(TideVisible){
  Brook::WindSea(Cast<UProceduralMeshComponent>(Host->Tide.Get()),Time);
 }
 auto FloatOn=[&](V Point,bool Salt){
  Point.Z=Salt?Brook::Ocean(Point,Time,WaterClock)+3.:Brook::Surface(Point.Y)+Brook::Lift(Point,WaterClock)+2.;
  return Point;
 };
 // A narrow lip, a broader aquamarine smear and a soft transparent edge.
 auto Lace=[&](V A,V B,V Side,float Width,float Strength){
  if(Strength<.004f)return;
  V Curl=Side*Width;
  Quad(A,B,B-Curl,A-Curl,Surf,Strength,0);
  Quad(B,A,A+Curl*.19,B+Curl*.19,Spume,Strength*1.23f,0);
 };
 for(const auto& Ring:Waves){
  if(V::DistSquared(Eye,Ring.At)>12000.*12000.)continue;
  const float T=Ring.Age/1.14f;
  const bool Salt=Ring.At.Z< -600;
  float Strength=Ring.Power*(1-T)*(1-T);
  for(int J=0;J<3;J++){
   const float Start=Time*23+J*120;
   const float Radius=19+T*(Salt?156:119);
   V Last=FloatOn(Ring.At+Dir(Start)*Radius,Salt);
   for(int K=1;K<=9;K++){
    V Out=Dir(Start+K*11);
    V Here=FloatOn(Ring.At+Out*(Radius+2*S(K+Time*11)),Salt);
    Lace(Last,Here,Out,9+T*5,.31f*Strength*S(PI*(K-.5)/9));
    Last=Here;
   }
   if(!Salt)Arc(FloatOn(Ring.At,false),12+T*76,Time*36+J*120,76,Jade,.28f*Strength,5);
  }
 }
 if(TideVisible&&Eye.Z<9600.){
  // Sweep each breaker along a true primary crest in world space.
  // The intersecting wave packets break the line into short spurs.
  const auto& Primary=Brook::Sea[0];
  const V Along=V(Primary.Kx,Primary.Ky,0).GetSafeNormal();
  const V Across=Up^Along;
  const double K0=FMath::Sqrt(Primary.Kx*Primary.Kx+Primary.Ky*Primary.Ky);
  const double Traveling=(Time*Primary.Speed+.5*PI)/K0;
  const double Period=2*PI/K0;
  const int First=FMath::RoundToInt(((Along|Anchor)-Traveling)/Period);
  const int Lane=FMath::RoundToInt((Across|Anchor)/623.);
  const int Extent=Video.Sea+1;
  const V View=Host->Eye->GetActorForwardVector();
  for(int I=First-Extent;I<=First+Extent;I++){
   for(int J=Lane-4*Extent;J<=Lane+4*Extent;J++){
    const float Seed=I*6.413f+J*7.67f;
    const V Crest=Along*(I*Period+Traveling)+Across*(J*623.+118*C(Seed));
    const float Dist=V::Dist2D(Crest,Anchor);
    if(Dist>Extent*2380||((Crest-Eye)|View)<-460)continue;
    const float Fade=Ease((Extent*2380-Dist)/1200.f);
    const float Swash=Ease((Brook::Swell(Crest,Time)-62.)/76.);
    if(Swash*Fade<.018)continue;
    const float Length=130+229*Swash+97*C(Seed*2.37);
    V Last=V::ZeroVector;
    for(int K=0;K<=12;K++){
     const float U=K/12.f,Shape=S(U*PI);
     const float Phase=Seed+U*12+Time*2;
     const float Width=15+46*Shape+11*C(Phase*2);
     V FrontPoint=Crest+Across*((U-.5)*Length)+Along*(30*Shape+11*S(Phase)+6*C(Phase*1.8));
     const V Now=FloatOn(FrontPoint,true);
     if(K){
      const float Gap=Ease(.65f+.42f*C(Phase*.62f)+.22f*S(Phase*1.68));
      Lace(Last,Now,Along,Width,.225f*Gap*Fade*Swash*Shape);
      if(K%2==0){
       V Fleck=FloatOn(FrontPoint-Along*(Width+11+8*C(Phase)),true);
       Stroke(Fleck,Fleck+Across*13,4,Spume,.27f*Fade*Gap*Swash);
      }
      if(K==5||K==8)Stroke(Last,Now,4,Gleam,.26f*Fade*Gap*Swash);
     }
     Last=Now;
    }
   }
  }
 }
 if(AtSea&&Sheet.Skiff>0){
  const float Speed=P.Aim.Size2D(),Power=Ease(Speed/1080);
  const V Forward=Dir(SeaYaw),Side=Up^Forward;
  const float Scale=1+.14f*(Sheet.Skiff-1);
  for(float Sign:{-1.f,1.f}){
   V Last=V::ZeroVector;
   // Width follows the curved bow before splitting away in a V.
   for(int K=0;K<=42;K++){
    const float U=K/42.f;
    const float Back=U*(577+Speed*.43);
    const float Swirl=U*27-Time*8;
    const float Radius=(21+78*Ease(Back/250)+FMath::Max(0.f,Back-306)*.26+S(Swirl)*(5+U*19))*Scale;
    V Point=FloatOn(Anchor+Forward*(223*Scale-Back)+Side*(Sign*Radius),true);
    if(K){
     const float Weight=Power*Ease(U*11)*Ease((1-U)*1.91);
     Lace(Last,Point,Side*Sign,25+U*93,.36f*Weight*(.81f+.19f*C(Swirl*1.62)));
     if(K%4==0){
      const V Spot=FloatOn(Point+Side*(Sign*(23+15*C(Swirl))),true);
      Stroke(Spot,Spot-Forward*18,6,Spume,.32f*Weight);
     }
    }
    Last=Point;
   }
   if(Power>.03f)for(int J=0;J<16;J++){
    float Life=FMath::Frac(Time*2.4f+J*.683f);
    V Spot=FloatOn(Anchor+Forward*(139*Scale-305*Life)+Side*Sign*(64+Life*(83+16*S(J)))*Scale,true);
    Spot+=Up*(Power*(29+16*S(J*2.78))*S(Life*PI));
    Stroke(Spot,Spot+V(0,0,7-13*Life)-Forward*7,2.2f+Life*1.6f,Spume,.59f*Power*S(PI*Life));
   }
  }
 }
 if(FMath::Abs(Eye.Y)<16700&&FMath::Abs(Eye.X-Brook::Center(Eye.Y))<5200&&Eye.Z<4800){
  // Two independently flowing contours follow the exact asymmetrical
  // millpond bank, including its confluence with the river.
  auto BankWidth=[](double East,double Sign){
   const double U=(East+1250.)/900.;
   return FMath::Max(450.,Sign*100.+780.*FMath::Sqrt(FMath::Max(0.,1.-U*U)));
  };
  int ReachIndex=FMath::RoundToInt(Eye.Y/281.);
  for(double Sign:{-1.,1.}){
   for(int J=ReachIndex-14;J<=ReachIndex+14;J++){
    double East=J*281.;
    if(FMath::Abs(East)>12900.)continue;
    float Fade=Ease((3900.-FMath::Abs(Eye.Y-East))/940.);
    V Last=V::ZeroVector;
    for(int K=0;K<=14;K++){
     const double Y=East+19.*K;
     const float Flowing=Y*.023-Time*1.52;
     const double Margin=28+12*S(Flowing)+8*C(Y*.05-Time*.82);
     V Now=FloatOn(V(Brook::Center(Y)+Sign*(BankWidth(Y,Sign)-Margin),Y,0),false);
     if(K)Lace(Last,Now,Front*Sign,12+9*S(Flowing),.22f*Fade*Ease(.54f+.39f*S(Flowing*.6)+.22f*C(Flowing)));
     Last=Now;
    }
   }
  }
  // Thread brighter broken reflections downstream through the dark water.
  const int Stream=FMath::RoundToInt((Eye.Y-Time*71)/194.);
  for(int J=Stream-18;J<=Stream+18;J++)for(int K=0;K<7;K++){
   const float Seed=J*13.13f+K*23.62f;
   const float Y=J*194.+Time*71+59*C(Seed);
   if(FMath::Abs(Y)>12900.)continue;
   const float Pulse=Ease(.068f+.87f*S(Time*2.3+Seed))*Ease((3500.-FMath::Abs(Eye.Y-Y))/720.);
   if(Pulse<.02)continue;
   const float LaneOffset=(K-3)*115+48*C(Time*.87+Seed);
   V Spot=FloatOn(V(Brook::Center(Y)+LaneOffset,Y,0),false);
   const V Ray=V(10+12*Pulse,4*S(Seed),0);
   Stroke(Spot-Ray,Spot+Ray,1.8f+Pulse,Gleam,Pulse*.54f);
   if(Pulse>.84&&K==3)Star(Spot,6,Spume,.47f*Pulse);
  }
 }
 if(V::DistSquared(Eye,V(2770,1020,40))<FMath::Square(4000.)){
  for(int I=0;I<36;I++){
   float Age=FMath::Frac(Time*1.55f+I*.713f);
   V A(2710+34*S(I*6.92),1050+144*Age,40+Age*(125-116*Age)+18*S(Age*PI)*S(I));
   Stroke(A,A+V(0,10,8-14*Age),3,Spume,S(Age*PI)*.6);
   if(I%3==0)Arc(FloatOn(V(A.X,1080+Age*236,0),false),14+Age*46,82+I*21,91,Surf,(1-Age)*.34f,6);
  }
 }
}
