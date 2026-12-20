#include "Road.h"
#include "Brook.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
using namespace Road;

void FRoadGame::Effects(){
 if(!Strokes){
  Strokes=NewObject<UProceduralMeshComponent>(Host);
  Strokes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Strokes->SetCanEverAffectNavigation(false);Strokes->SetCastShadow(false);Strokes->SetTranslucentSortPriority(1);
  Strokes->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Trail.M_Trail")));
  Host->AddInstanceComponent(Strokes);Strokes->RegisterComponent();
  Flare=NewObject<UPointLightComponent>(Host);
  Flare->SetMobility(EComponentMobility::Movable);Flare->SetCastShadows(false);
  Flare->SetAttenuationRadius(295);Flare->SetIntensity(0);
  Host->AddInstanceComponent(Flare);Flare->RegisterComponent();
  SpellLight=NewObject<UPointLightComponent>(Host);
  SpellLight->SetMobility(EComponentMobility::Movable);SpellLight->SetCastShadows(false);
  SpellLight->SetAttenuationRadius(525);SpellLight->SetIntensity(0);
  Host->AddInstanceComponent(SpellLight);SpellLight->RegisterComponent();
 }
 Flare->SetWorldLocation(ImpactPointWS+Up*22);
 Flare->SetLightColor(LightColor);
 Flare->SetIntensity(Beat<.18?FMath::Square(1-Beat/.18f)*Impulse*870:0);
 auto& P=Units[0];
 TArray<V> Verts;TArray<FColor> Tint;TArray<int32> Indices;
 const V Eye=Host->Eye->GetActorLocation();
 auto Quad=[&](V A,V B,V D,V E,FLinearColor Hue,float Opacity,float Border=1.f){
  int I=Verts.Num();
  Verts.Add(A);Verts.Add(B);Verts.Add(D);Verts.Add(E);
  Hue.A=Sat(Opacity);auto H=Hue.ToFColor(false);H.A=uint8(255*Hue.A);
  Tint.Add(H);Tint.Add(H);H.A=uint8(H.A*Border);Tint.Add(H);Tint.Add(H);
  Indices.Append({I,I+1,I+2,I+2,I+3,I});
 };
 auto Stroke=[&](V A,V B,float Width,FLinearColor Color,float Alpha){
  V R=((B-A)^(Eye-A)).GetSafeNormal()*Width;
  Quad(A,B,B+R,A+R,Color,Alpha,0);
  Quad(B,A,A-R,B-R,Color,Alpha,0);
 };
 auto Arc=[&](V At,float R,float Start,float Span,FLinearColor Hue,float Alpha,float Thick){
  V Prev=At+Dir(Start)*R;
  for(int I=1;I<=28;I++){
   V Next=At+Dir(Start+Span*I/28.f)*R;
   Quad(Prev,Next,Next+(At-Next)*(Thick/R),Prev+(At-Prev)*(Thick/R),Hue,Alpha,0);
   Prev=Next;
  }
 };
 static const char* const Tones[]={"ff681f","79dcff","b6aaff","67cfff","fff4af","ffd570","36ff9f","87ffce","97fb5e","ffca85","ffa537","fc2557","59bc97"};
 static const char* const BladeColors[]={"ff9333","ffcc80","69baff","b575ff","abefc6","ffc74d","49ffc4"};
 auto Hue=Ink(Sheet.FrostBlade()?"81e6ff":BladeColors[Sheet.Style()]);
 // One local bounce light, shared by all visible spells.
 float Brightness=0;
 V LampPos=P.Feet();FLinearColor LampColor=Hue;
 auto Bounce=[&](V Center,FLinearColor Color,float Power){
  if(Video.Effects<1||Power<=Brightness||V::DistSquared(Center,Eye)>FMath::Square(3800.))return;
  Brightness=Power;LampPos=Center;LampColor=Color;
 };
 auto Star=[&](V At,float Size,FLinearColor Color,float Alpha){
  V Across=((Eye-At)^Up).GetSafeNormal();
  for(V Axis:{Up,Across}){
   Stroke(At-Axis*Size,At+Axis*Size,Size*.18f,Color,Alpha);
   Stroke(At-Axis*Size*.43,At+Axis*Size*.43,Size*.08f,FLinearColor::White,Alpha);
  }
 };
 // Tapered fire ribbons, each with a shorter hot core. A stable seed
 // makes the flame grow and peel away instead of flickering every tick.
 auto Flame=[&](V Origin,V Ray,float Seed,float Age,float Strength){
  float Phase=Time*5+Seed;
  float Size=49+121*(.5+.5*C(Seed*9));
  float Life=S(PI*Age)*Strength;
  V Across=((Eye-Origin)^Up).GetSafeNormal();
  for(int Band=0;Band<2;Band++){
   V Last=Origin;float Half=0;
   for(int I=0;I<=6;I++){
    float T=I/6.f;
    float H=T*(Band?.62f:1.f);
    V At=Origin+Up*Size*H*(.66+Age*.52)+Ray*(23*H*H)+Across*H*(11*S(Phase-6*H)+19*C(Seed));
    float Width=(Band?8:19)*(1-T*T)*(.75f+.25f*S(Phase-T*5))*Life;
    if(I)Quad(Last-Across*Half,Last+Across*Half,At+Across*Width,At-Across*Width,
      Ink(Band?"ffdf64":I<4?"ff7216":"ff3613"),Life*(Band?.86:.65),I==6?0:1);
    Half=Width;Last=At;
   }
  }
  V Coal=Origin+Up*(42+Age*245)+Ray*Age*53;
  Stroke(Coal,Coal+Up*9+Ray*4,2,Ink("ffc247"),Life);
 };
#include "SpellFX.inl"
#include "AuraFX.inl"
#include "GuildFX.inl"
#include "SwordIce.inl"
 for(int I=1;I<Edge.Num();I++){
  auto& A=Edge[I-1];auto& B=Edge[I];
  if((B.Outer-A.Outer).Size()>178)continue;
  float T=Sat(A.Life/.136f);
  const bool Basic=P.Mode==Strike&&P.Skill<0;
  Quad(A.Outer,B.Outer,B.Inner,A.Inner,Hue,T*T*(Basic?.29f:.56f),0);
  Stroke(A.Outer,B.Outer,Basic?5:7,Hue,T*(Basic?.56f:.7f));Stroke(A.Outer,B.Outer,1.7,FLinearColor::White,T);
 }
 if(Sheet.Style()!=2&&P.Mode==Lunge&&P.Alpha()<.75){
  V F=Dir(P.Yaw);V R=Dir(P.Yaw+90);
  for(int I:{-1,1})for(int J=0;J<3;J++){
   V Base=P.Feet()+Up*(18+J*30)+R*(34+J*10)*I;
   Stroke(Base,Base-F*(104+J*51)+Up*12,7-J,Hue,S(P.Alpha()*PI)*.45);
  }
 }
 if(P.Ward>0||Parry>0){
  V At=P.Feet()+Up*8;
  for(int I=0;I<4;I++)Arc(At,79+4*C(Time*7),I*90+Time*120,68,Ink("ffca65"),.8,9);
 }
#include "PursuitFX.inl"
 DragonWarnings(Stroke,Arc);
 // Flintjaw shows moving chevrons while tracking. The two red rails
 // and arrowhead appear only when he has committed to a straight line.
 for(const auto& Ogre:Units){
  const auto& Chase=Ogre.HuntRun;
  if(Chase.Phase==FlintPhase::Walk||Chase.Phase==FlintPhase::Skid)continue;
  const V At=Ogre.Feet(),Forward=Dir(Ogre.Yaw),Side=Dir(Ogre.Yaw+90);
  const bool LockedIn=Chase.Phase==FlintPhase::Rush;
  if(Chase.Phase==FlintPhase::Brace){
   float T=Sat(Chase.Age/.68f);
   for(float Hand:{-1.f,1.f}){
    Arc(At+Up*12,202-83*T,Ogre.Yaw+Hand*74-48,96,Ink("ffba53"),.85f,12);
   }
  }
  const float Span=LockedIn?FMath::Max(145.f,(.49f-Chase.Age)*1400.f*(Ogre.Slow>0?.43f:1.f)+145):395.f;
  const FLinearColor Alert=LockedIn?Ink("f21b17"):Ink("ffbb4d");
  V Last=At+Up*9;
  for(int J=1;J<=6;J++){
   // Probe from road height. A sky ray lands on the gatehouse roof.
   const V Probe=Last+Forward*(Span/6);
   FHitResult Surface;
   if(!W->LineTraceSingleByChannel(Surface,Probe+Up*75,Probe-Up*102,ECC_Visibility)||Surface.ImpactNormal.Z<.6f)break;
   const V LanePoint=Surface.ImpactPoint+Up*12;
   if(LockedIn){
    for(float Hand:{-1.f,1.f}){
     V Rim=Side*(Hand*113);
     Stroke(Last+Rim,LanePoint+Rim,6,Alert,.9f);
     Quad(Last+Rim,LanePoint+Rim,LanePoint,Last,Alert,.33f,0);
    }
   }
   if(J==6||(!LockedIn&&J==4)){
    for(float Hand:{-1.f,1.f})Stroke(LanePoint-Forward*48+Side*Hand*(LockedIn?110:70),LanePoint,7,Alert,.95f);
   }
   Last=LanePoint;
  }
 }
 for(const auto& Z:Warnings){
  Arc(Z.P+Up*12,Z.Range,Time*44,360,Ink("f75a39"),.91,39);
  float Inner=Z.Range*Sat(1-Z.Remaining);
  if(Inner>0)Arc(Z.P+Up*14,Inner,Time*180,360,Ink("ffbd6a"),.96,FMath::Min(Inner,33.f));
 }
 for(auto& R:Ripples)Arc(R.Spot+Up*8,R.Radius,Time*100,360,Ink(Tones[R.Kind]),.7,19);
 for(auto& Field:Storms){
  if(Field.Style==2||Field.Seal)continue;
  auto H=Ink(Tones[FMath::Clamp(Field.Kind,0,12)]);
  float A=Sat(Field.Life*2);
  V O=Field.Center+Up*10;
  for(int I=0;I<6;I++){
   Arc(O,443,Time*53+I*60,51,H,.73*A,12);
   Arc(O,406,-Time*33+I*60,45,H,.35*A,45);
  }
  Bounce(O+Up*131,H,A*(Field.Kind==0?12500:7250)*(1+.15*S(Time*14)));
  if(Field.Kind==3||Field.Kind==6){
   for(int J=0;J<4;J++){
    V Last=O;
    for(int I=0;I<25;I++){
     float T=I/24.f;
     V At=O+Dir(90*J+Time*132-166*T)*(317+89*T)+Up*(37+310*T+45*S(Time*3+J));
     if(I)Stroke(Last,At,9*S(T*PI),H,.43*A);
     Last=At;
    }
   }
  }
  bool Down=Field.Kind>=2&&Field.Kind<=4;
  int Limit=Video.Effects<2?34:82;
  for(int J=0;J<Limit;J++){
   float Life=FMath::Frac(Time*(1.25f+.42f*C(J))+J*.37f);
   V Ray=Dir(J*137+Time*(Field.Kind==3?115:19));
   V Point=O+Ray*(41+384*FMath::Sqrt(FMath::Frac(J*.75488f)));
   if(Field.Kind==0){
    Flame(Point,Ray,J*7.7f,Life,A);
    continue;
   }
   V Speed=Down?V(-110,132,-565):Up*(120+215*FMath::Frac(J*.33f))+Ray*60;
   V Spot=Point+Up*(Down?572:0)+Speed*Life;
   if(Field.Kind==3){
    V Across=(Speed^(Eye-Spot)).GetSafeNormal()*5;
    Quad(Spot-Speed*.035,Spot+Across,Spot+Speed*.07,Spot-Across,H,A*S(PI*Life));
    if(J%4==0)Star(Spot,13,H,S(PI*Life)*A);
   }
   Stroke(Spot,Spot+Speed*(Down?.12:.18),Down?4:13,H,S(PI*Life)*A*.88);
   if(Field.Kind==2&&J%23==0&&Life<.27){
    V Last=Point;
    for(int I=1;I<=12;I++){
     V End=Point+Up*I*62+Dir(I*147+J*87)*C(I+J)*48;
     if(I%4==2){
      V Fork=Last+Dir(123*I+J)*66-Up*23;
      Stroke(Last,Fork,4,H,A);Stroke(Fork,Fork+Ray*32-Up*74,2,H,.76*A);
     }
     Stroke(Last,End,13,H,.55*A);Stroke(Last,End,3,FLinearColor::White,A);Last=End;
    }
   }
  }
 }
 for(auto& B:Shots){
  if(B.Elemental())continue;
  auto H=Ink(Tones[FMath::Clamp(B.Kind,0,12)]);
  float T=Sat(B.Age/FMath::Max(B.Life,.001f));
  V Tail=B.P,Ray=B.End-B.P;
  if(B.Kind==2){
   for(int I=1;I<=17;I++){
    V End=B.P+Ray*(I/17.)+(I==17?V::ZeroVector:Dir(I*175+Time*190)*44+Up*31*C(I*3+Time*51));
    Stroke(Tail,End,16,H,.45);Stroke(Tail,End,3,FLinearColor::White,.88);Tail=End;
   }
  }else{
   V Head=B.VisualAt(T);
   Tail=B.VisualAt(FMath::Max(0.f,T-152.f/FMath::Max(1.f,float(Ray.Size()))));
   Stroke(Tail,Head,14,H,.38);Stroke(Tail,Head,3,H,.96);
   Stroke(Head-Up*8,Head+Up*8,14,H,.86);
   if(B.Kind<=1){
    Bounce(Head,H,3300);
    Star(Head,20,H,1);
    V Axis=Ray.GetSafeNormal(),Side=(Axis^Up).GetSafeNormal(),High=Axis^Side;
    for(int J=0;J<3;J++){
     V Last=Head;
     for(int I=1;I<=14;I++){
      float Phase=Time*19+J*2*PI/3-I*.48f;
      V At=Head+(Side*S(Phase)+High*C(Phase))*16*S(I*.22f)+(Tail-Head)*I/14.;
      Stroke(Last,At,7-I*.42f,H,.8f);Last=At;
     }
    }
   }
  }
 }
 const int LootFocus=Flying||AtSea?-1:PickupIndex();
 if(LootFocus>=0){
  const V Point=Loot[LootFocus].At+Up*5;
  const auto Glow=Ink("ffdf89");
  Arc(Point,39+2*S(Time*4),Time*42,307,Glow,.76,4);
  Arc(Point,44,Time*42+320,25,Glow,.8,4);
 }
 for(auto& Drop:Loot){
  if(Drop.Item.Quality<1||V::DistSquared(P.Feet(),Drop.At)>7000.*7000)continue;
  V At=Drop.At+Up*6;auto H=Ink(Palette[Drop.Item.Quality]);
  Stroke(At,At+Up*(93+Drop.Item.Quality*42),9,H,.26);
  Arc(At,33+4*S(Time*4),Time*81,300,H,.54,5);
 }
 WeaponGlow(P,Eye,Time);
 #include "GreatswordFX.inl"
 if(Brightness>0){SpellLight->SetWorldLocation(LampPos);SpellLight->SetLightColor(LampColor);}
 SpellLight->SetIntensity(Brightness);
 #include "WaterWake.inl"
 #include "Seasons.inl"
 #include "HearthFX.inl"
 if(Verts.IsEmpty()){if(Strokes->GetNumSections())Strokes->ClearAllMeshSections();return;}
 Strokes->CreateMeshSection(0,Verts,Indices,{}, {},Tint,{},false);
}
