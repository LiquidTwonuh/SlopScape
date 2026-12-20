#include "Road.h"
#include "Brook.h"
#include "ProceduralMeshComponent.h"
#include "WorldPaint.h"

using namespace Road;
namespace {
// Static vessel / sea serpent geometry is baked once per encounter. A
// separate small mesh holds every in-flight round and warning at sea.
struct FleetMesh{
 TArray<V> Points,Normals;
 TArray<FColor> Colors;
 TArray<int32> Triangles;
 void Face(V A,V B,V D,FColor H){
  V N=((D-A)^(B-A)).GetSafeNormal();
  for(V Corner:{A,B,D}){
   Triangles.Add(Points.Num());Points.Add(Corner);Normals.Add(N);Colors.Add(H);
  }
 }
 void Panel(V A,V B,V D,V E,FColor H,bool Back=true){
  Face(A,B,D,H);Face(A,D,E,H);
  if(Back){Face(D,B,A,H);Face(E,D,A,H);}
 }
 void Rod(V A,V B,float R,float Tip,FColor H,int N=7){
  V Axis=(B-A).GetSafeNormal();
  V Side=(Axis^(FMath::Abs(Axis.Z)<.92?Up:Right)).GetSafeNormal();
  V Prior=Side;
  for(int I=1;I<=N;I++){
   V Out=Side.RotateAngleAxis(360.*I/N,Axis);
   Face(A+Prior*R,B+Prior*Tip,A+Out*R,H);
   if(Tip>0)Face(B+Prior*Tip,B+Out*Tip,A+Out*R,H);
   Face(A,A+Prior*R,A+Out*R,H);
   if(Tip>0)Face(B,B+Out*Tip,B+Prior*Tip,H);
   Prior=Out;
  }
 }
 void Pearl(V Center,V Size,FColor H,int N=10){
  for(int J=0;J<N;J++){
   V A=Dir(J*360.f/N),B=Dir((J+1)*360.f/N);
   auto Band=[&](V Ray,int K){float Angle=PI*(K*.25f-.5f);return Center+Size*(Ray*C(Angle)+Up*S(Angle));};
   for(int K=0;K<4;K++){
    if(K>0)Face(Band(A,K),Band(A,K+1),Band(B,K),H);
    if(K<3)Face(Band(A,K+1),Band(B,K+1),Band(B,K),H);
   }
  }
 }
 void Ring(V At,float R,float Width,FColor H){
  V Prev=Front;
  for(int J=1;J<=32;J++){
   V Out=Dir(J*11.25f);
   Panel(At+Prev*R,At+Prev*(R+Width),At+Out*(R+Width),At+Out*R,H);Prev=Out;
  }
 }
 void Publish(AMillMode* Host,UProceduralMeshComponent*& Part,bool Shadows,UMaterialInterface* Paint=nullptr){
  if(Points.IsEmpty()){if(Part)Part->SetVisibility(false);return;}
  if(!Part){
   Part=NewObject<UProceduralMeshComponent>(Host);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetCanEverAffectNavigation(false);Part->SetCastShadow(Shadows);
   Part->SetMaterial(0,Paint?Paint:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Summer.M_Summer")));
   Host->AddInstanceComponent(Part);Part->RegisterComponent();
  }
  Part->SetVisibility(true);
  Part->CreateMeshSection(0,Points,Triangles,Normals,{},Colors,{},false);
 }
};

FColor FleetInk(const char* Hex){return Ink(Hex).ToFColor(false);}

void CorsairBrig(FleetMesh& M){
 const auto Dark=FleetInk("221e36"),Cedar=FleetInk("8e3d30"),Gilt=FleetInk("f6ac4f"),
  Canvas=FleetInk("fbe4bd"),Scarlet=FleetInk("bb253f"),Plum=FleetInk("4d294a");
 auto Hull=[](int I,float Sign,float D){
  float T=I/19.f;
  float Width=(1-T)*(116+T*(538-318*T));
  float Height=136+104*FMath::Pow(1-T,5.f)+78*FMath::Pow(T,7.f);
  return V(T*946-445+D*(.5-T)*142,Width*Sign*(1-.72*D*D),Height-(Height+155)*D);
 };
 for(int I=0;I<19;I++){
  M.Panel(Hull(I,1,0),Hull(I,-1,0),Hull(I+1,-1,0),Hull(I+1,1,0),I%2?Cedar:Plum);
  for(float Side:{-1.f,1.f}){
   for(int J=0;J<6;J++){
    float T=J/6.f;
    M.Panel(Hull(I,Side,T),Hull(I,Side,T+1/6.f),Hull(I+1,Side,T+1/6.f),Hull(I+1,Side,T),J==0?Cedar:J==2?Plum:Dark);
   }
   for(float T:{0.f,.39f})M.Rod(Hull(I,Side,T),Hull(I+1,Side,T),9,9,Gilt);
   if(I>=4&&I<=13&&I%2){
    V Base=Hull(I,Side,.25f);
    M.Rod(Base,Base+Right*Side*94,29,22,Dark);
    M.Rod(Base+Right*Side*73,Base+Right*Side*88,24,24,Gilt);
   }
  }
 }
 M.Panel(Hull(0,1,0),Hull(0,1,1),Hull(0,-1,1),Hull(0,-1,0),Cedar);
 M.Rod(V(374,0,145),V(665,0,312),16,8,Gilt);
 for(int I=0;I<2;I++){
  V Pole(I?202:-154,0,145);
  float H=I?550:744;
  V Peak=Pole+Up*H;
  M.Rod(Pole,Peak+Up*50,18,10,Dark);
  for(int J:{-1,1})M.Rod(Peak,Hull(I?10:2,J,0),2.1,2.1,Dark);
  for(int J=0;J<2;J++){
   V Yard=Peak-Up*(J*.42*H);
   V Cross=(Right-Front*.41)*(J?313:224);
   M.Rod(Yard-Cross,Yard+Cross,10,10,Gilt);
   auto Cloth=[&](float X,float T){
    return Yard+Cross*X*(1+.19*T)+Front*(105*S(T*PI)+39*(1-X*X))-Up*(T*H*.39+23*X*X);
   };
   for(int K=-6;K<6;K++)for(int L=0;L<6;L++){
    float X=K/6.f,T=L/6.f;
    bool Mark=(K==-1||K==0)&&(L>=1&&L<=4);
    bool Tip=(K==-2||K==1)&&L==2;
    FColor H0=K==-6||K==5||L==5?Scarlet:Mark||Tip?Canvas:J?Dark:Plum;
    M.Panel(Cloth(X,T),Cloth(X+1/6.f,T),Cloth(X+1/6.f,T+1/6.f),Cloth(X,T+1/6.f),H0);
   }
  }
  M.Panel(Peak+Up*50,Peak-Up*32,Peak-Front*117-Up*25+Right*35,Peak-Front*117+Up*50+Right*35,Scarlet);
  M.Panel(Peak-Front*117+Up*50+Right*35,Peak-Front*117-Up*25+Right*35,Peak-Front*256+Up*48,Peak-Front*256+Up*49,Scarlet);
 }
}

void LanternWyrm(FleetMesh& M){
 const auto Dark=FleetInk("192745"),Jade=FleetInk("167177"),Fin=FleetInk("24d5ae"),
  Under=FleetInk("6ae6d9"),Bone=FleetInk("ffebbc"),Eyes=FleetInk("ff8621"),Mouth=FleetInk("792044");
 // Arc-length sections along a rearing, reverse-curving neck and a
 // second breaching hump. Follow the tangent for each ring of scales.
 auto Spine=[](float T){
  return V(-854+T*1030+85*S(T*PI*2),164*S(T*PI*2),-83+156*S(3.2*PI*T)+690*Ease((T-.66f)/.34f));
 };
 auto Point=[&](int I,int J){
  float T=I/32.f;
  V Axis=(Spine(T+.004f)-Spine(T-.004f)).GetSafeNormal();
  V Out=(Axis^Right).GetSafeNormal().RotateAngleAxis(J*30,Axis);
  return Spine(T)+Out*(31+116*S(T*PI*.83f)+6*C(I*PI));
 };
 for(int I=0;I<32;I++){
  for(int J=0;J<12;J++){
   auto ScaleColor=J>=4&&J<8?Under:J>=2&&J<10?(I%3?Jade:Fin):Dark;
   M.Panel(Point(I,J),Point(I,J+1),Point(I+1,J+1),Point(I+1,J),ScaleColor);
  }
  if(I%2==0){
   V A=Point(I,0),Radial=(A-Spine(I/32.f)).GetSafeNormal();
   M.Rod(A,A+Radial*102-Front*57,32,0,Fin);
  }
 }
 V Head=Spine(1.f);
 M.Pearl(Head,V(165,137,124),Jade);
 M.Pearl(Head+Front*142,V(156,104,68),Dark);
 M.Pearl(Head+Front*135-Up*108,V(148,90,37),Under);
 M.Pearl(Head+Front*132-Up*69,V(134,79,37),Mouth);
 for(int J:{-1,1}){
  V Side=Right*J;
  M.Pearl(Head+Side*101+Front*87+Up*37,V(42,37,30),Eyes);
  M.Pearl(Head+Side*121+Front*107+Up*42,V(9,9,22),Dark);
  M.Rod(Head+Side*107+Up*63,Head+Side*247-Front*180+Up*216,35,0,Bone);
  M.Rod(Head+Side*66-Front*58,Head+Side*352-Front*107+Up*63,25,0,Fin);
  for(int K=0;K<4;K++){
   V A=Head+Front*(118+39*K)+Side*77-Up*28;
   M.Rod(A,A-Up*(44+9*K),17,0,Bone);
  }
  V Shoulder=Spine(.84f);
  for(int K=0;K<4;K++){
   V A=Shoulder+Side*86-Up*K*43;
   V Tip=A+Side*(413-K*59)-Front*(173+K*45)+Up*(122-K*36);
   M.Rod(A,Tip,22,0,Fin);
   M.Panel(A,Tip,Tip-Side*65-Up*112,A-Up*64,Jade);
  }
 }
}
}

// A beaching, world transfer, or defeat must also retire delayed rounds.
void FRoadGame::CastOff(){
 if(Raider)Raider->SetVisibility(false);
 if(Salvo)Salvo->SetVisibility(false);
 Salvos.Reset();RaidSite=-1;RaiderPos=V::ZeroVector;
 HullHealth=RaidHealth=EnemyDelay=CannonDelay=RaidClock=0;
}

void FRoadGame::Corsairs(float D){
 auto& P=Units[0];
 if(P.Dead()||!AtSea||!Sheet.Skiff){CastOff();return;}
 const int Grade=FMath::Clamp(Sheet.Skiff,1,3);
 const V Position=Flat(P.Feet())-Up*800;
 const float ShipMax=80+Grade*40;
 if(HullHealth<=0)HullHealth=ShipMax;
 CannonDelay=Trial&&Sandbox.Instant?0.f:FMath::Max(0.f,CannonDelay-D);
 static const FColor Flame=FleetInk("ff6918"),Hot=FleetInk("ffdc78"),Wake=FleetInk("abf5ff"),
  Blood=FleetInk("f32c37"),Ball=FleetInk("332840"),Surge=FleetInk("37dcd2");
 auto DeepWater=[&](V Spot){
  return FMath::Max(FMath::Abs(Spot.X),FMath::Abs(Spot.Y))<259100&&Ground(Flat(Spot)).Z< -952;
 };
 auto Clear=[&](V From,V To){
  return Visible(From+Up*36,To+Up*36);
 };
 auto Splash=[&](V At,float Force){
  Waves.Add({At+Up*8,0,Force});
  Burst(At+Up*17,Ink("c2faff"),15,350*Force);
 };
 // Search only while unengaged, and at 4 Hz. Pick a clear-water
 // approach on this side of the island, never through its center.
 if(RaidSite<0&&(RaidClock-=D)<=0){
  RaidClock=.25f;
  double Closest=22000;
  int Id=-1;
  for(int I=0;I<Sites.Num();I++){
   const auto& Place=Sites[I];
   if(Place.Kind!=7||Place.RaidReturn>Time)continue;
   double Range=V::Dist2D(Position,Place.At);
   if(Range<Closest){Closest=Range;Id=I;}
  }
  if(Id>=0){
   const auto& Place=Sites[Id];
   V Approach=Flat(Position-Place.At).GetSafeNormal();
   for(float Angle:{0.f,25.f,-25.f,51.f,-51.f,76.f,-76.f}){
    V Offset=Approach.RotateAngleAxis(Angle,Up);
    V Spot=Flat(Place.At)+Offset*11700-Up*800;
    if(V::Dist2D(Spot,Position)<3100||V::Dist2D(Spot,Position)>12700)continue;
    if(!DeepWater(Spot)||!DeepWater(Spot-Offset*760)||!Clear(Spot,Position))continue;
    RaidSite=Id;RaiderPos=Spot;RaidHealth=100+20*Place.Tier;
    RaidClock=0;EnemyDelay=1.21f;
    FleetMesh TargetMesh;
    if(Place.Tier%2)CorsairBrig(TargetMesh);else LanternWyrm(TargetMesh);
    TargetMesh.Publish(Host,Raider,true,SummerPaint(Host));
    Splash(Spot,1.76f);
    Notice(Place.Tier%2?TEXT("Reef corsair"):TEXT("Leviathan"),TEXT("Aim with the camera     /     Hold ")+KeyText(22)+TEXT(" to fire"),1.75f);
    break;
   }
  }
 }
 bool Active=Sites.IsValidIndex(RaidSite);
 const bool Monster=Active&&Sites[RaidSite].Tier%2==0;
 if(Active){
  RaidClock+=D;
  V Delta=Flat(Position-RaiderPos);
  float Range=Delta.Size();
  if(Range>16700||V::Dist2D(Position,Sites[RaidSite].At)>27100){
   Raider->SetVisibility(false);
   Salvos.Reset();RaidSite=-1;RaidClock=RaidHealth=0;Active=false;
  }else{
   V Axis=Delta.GetSafeNormal(),Cross=Up^Axis;
   const bool Alive=RaidHealth>0;
   float Sink=Alive?0:Ease(RaidClock/1.08f);
   if(Alive){
    // Close on the player, then present a broadside or circle to bite.
    float Drive=FMath::Clamp((Range-3730)*.12f,-280.f,445.f);
    V Velocity=Axis*Drive+Cross*((Monster?256:161)*C(RaidClock*.37));
    V Future=RaiderPos+Velocity*D;
    if(DeepWater(Future+Velocity.GetSafeNormal()*855))RaiderPos=Future;
    if(FMath::Fmod(RaidClock,.22f)<D)Waves.Add({RaiderPos-Velocity*.8+Up*5,0,1.96f});
    EnemyDelay-=D;
    if(EnemyDelay<=0&&Range<12700&&Clear(RaiderPos,Position)){
     EnemyDelay=Monster?3.32f:2.92f;
     int Pattern=Monster?2:1;
     for(int J=-Pattern;J<=Pattern;J++){
      V Start=RaiderPos+Up*(Monster?513:123)+Cross*J*133;
      V End=Position+(Monster?Axis*(J*701):Cross*(J*797));
      // Always leave an escape direction; even a stationary target
      // sees each landing circle for the entire time of flight.
      if(Ground(Flat(End)).Z>=-801)continue;
      Salvos.Add({Start,End,1.72f+.23f*FMath::Abs(J),0,true});
      Burst(Start,Monster?Ink("32ffc9"):Ink("ff8521"),8,291);
     }
     Sound(Monster?TEXT("thunder"):TEXT("club"),.42f);
    }
   }
   const float Heave=(Monster?64:17)*S(RaidClock*2.49f);
   V RenderPos=RaiderPos+Up*(Brook::Swell(RaiderPos,Time)+Heave-1092*Sink);
   float Heading=Axis.Rotation().Yaw+(Monster?9*S(RaidClock*1.51f):79);
   Raider->SetWorldLocationAndRotation(RenderPos,FRotator(2.5f*C(RaidClock*2)+24*Sink,Heading,4*S(RaidClock*2.61f)+83*Sink));
   if(!Alive&&Sink>=1){
    Raider->SetVisibility(false);RaidSite=-1;RaidClock=0;Active=false;
   }
  }
 }
 // Auto-range only. The line of fire is the camera bearing; target
 // movement, poor alignment or intervening terrain still causes a miss.
 if(Held.Contains(EKeys::LeftMouseButton)&&CannonDelay<=0){
  V Ray=Dir(Yaw);
  const double Projected=Active?Flat(RaiderPos-Position)|Ray:13000.;
  const double Range=Projected>0?FMath::Clamp(Projected,240.,13000.):13000.;
  V Muzzle=Position+Ray*213+Up*181;
  V End=Position+Ray*Range;
  FHitResult Barrier;
  if(W->LineTraceSingleByChannel(Barrier,Position+Up*41,End+Up*41,ECC_Visibility))
   End=Barrier.ImpactPoint;
  float Duration=FMath::Clamp(float(V::Dist2D(Muzzle,End)/10800.),.195f,1.24f);
  Salvos.Add({Muzzle,End,Duration,0,false});
  Burst(Muzzle,Ink("ffab31"),24,405);
  Sound(TEXT("club"),.53f);Sound(TEXT("crack"),.26f);
  Shake=FMath::Max(Shake,3.8f);Punch=FMath::Max(Punch,1.2f);
  CannonDelay=.97f-Grade*.09f;
 }
 FleetMesh ShotMesh;
 const float Danger=Monster?387.f:341.f;
 for(int I=Salvos.Num()-1;I>=0;I--){
  auto& Shot=Salvos[I];Shot.Age+=D;
  if(Shot.Age>=Shot.Life){
   const Cannonball Impact=Shot;
   Salvos.RemoveAtSwap(I);
   if(Impact.B.Z< -790)Splash(Impact.B,Impact.Enemy?1.48f:1.12f);
   Sound(TEXT("water"),Impact.Enemy?.26f:.14f);
   if(Impact.Enemy&&V::Dist2D(Impact.B,Position)<Danger){
    if(!Trial||!Sandbox.Immortal)HullHealth-=Monster?39:31;
    Shake=FMath::Max(Shake,8.f);Sound(TEXT("crack"),.52f);
    Burst(P.Feet()+Up*28,Ink("ff7d23"),29,342);
    if(HullHealth<=0){
     CastOff();Restore();
     Notice(TEXT("Shipwrecked"),TEXT("Rescued at your refuge. Your ship has been repaired."),3.2f);
     return;
    }
   }else if(!Impact.Enemy&&Active&&RaidHealth>0&&Impact.B.Z< -790&&V::Dist2D(Impact.B,RaiderPos)<(Monster?553:501)){
    const int Damage=24+9*Grade;
    RaidHealth=FMath::Max(0.f,RaidHealth-Damage);
    Burst(RaiderPos+Up*131,Ink("ff8124"),38,613);
    Sparks.Add({RaiderPos+Up*535,Up*193,Ink("ffdb66"),.82f,25.f,FString::FromInt(Damage)});
    Sound(TEXT("impact"),.4f);
    if(RaidHealth<=0){
     auto& Place=Sites[RaidSite];
     Place.RaidReturn=Time+120;RaidClock=0;
     const int SkillGain=104+52*Place.Tier;
     GuildGain(17,SkillGain);
     SeaLoot(Monster,Place.Tier,Place.At-Front*154);
     int OldSilver=Sheet.Coins;
     Reward(Floors[Place.Tier+1]-1,Place.At-Front*154,true);
     // Sea encounters move treasure straight into the hold. If full,
     // the rolled item stays at the island chest for collection on foot.
     FString Prize=TEXT("Bag full. Recover loot at ")+Place.Name;
     if(Sheet.PackUsed()<Hero::PackSize){
      auto& Flotsam=Loot.Last();
      Sheet.Items.Add(Flotsam.Item);Prize=Flotsam.Item.Title();
      Flotsam.Orb->DestroyComponent();Loot.RemoveAt(Loot.Num()-1);
     }
     Sound(TEXT("rank"),.55f);Splash(RaiderPos,3);
     Save(false);
     Notice(Monster?TEXT("Leviathan slain"):TEXT("Corsair sunk"),
      FString::Printf(TEXT("%s   /   +%d silver   /   +%d Sailing XP"),*Prize,Sheet.Coins-OldSilver,SkillGain),3.5f);
    }
   }
   continue;
  }
  const float T=Shot.Age/Shot.Life;
  float Lift=Shot.Enemy?807:445;
  V At=Shot.A+(Shot.B-Shot.A)*T+Up*(4*Lift*T*(1-T));
  V Axis=(Shot.B-Shot.A+Up*(4*Lift*(1-2*T))).GetSafeNormal();
  float R=Shot.Enemy?45.f:28.f;
  ShotMesh.Pearl(At,V(R),Shot.Enemy?(Monster?Surge:Flame):Ball,7);
  ShotMesh.Rod(At,At-Axis*(R*5),R*.86,0,Shot.Enemy?(Monster?Wake:Blood):Hot);
  if(Shot.Enemy){
   V Base=Shot.B+Up*19;
   ShotMesh.Ring(Base,Danger-18,23,Blood);
   ShotMesh.Ring(Base,Danger*T,18,Hot);
   for(int J=0;J<4;J++){
    V Ray=Dir(Time*87+J*90);
    ShotMesh.Rod(Base+Ray*Danger,Base+Ray*Danger+Up*(61+39*S(T*19)),17,0,Flame);
   }
  }
 }
 if(Active&&RaidHealth<=0)Salvos.Reset();
 ShotMesh.Publish(Host,Salvo,false);
}
