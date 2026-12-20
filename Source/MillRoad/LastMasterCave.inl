#include "Components/BoxComponent.h"

// Ringing Hollow. Local +X leads into the rock, -X opens to The Orbits.
// Build a dry passage clear of the vista's story radius, even at its lip.
void FRoadGame::SpawnAshHollow(){
 const int SiteNo=Sites.IndexOfByPredicate([](const Site& Spot){return Spot.Tier==5&&Spot.Kind==5;});
 if(SiteNo<0||AshMaster.Body)return;
 const V Vista=Sites[SiteNo].At;
 auto CheckPath=[&](V Axis,double Distance){
  const V Home=Ground(Vista+Axis*Distance);
  if(Home.Z< -650||FMath::Abs(Home.Z-Vista.Z)>450)return false;
  const V Side=Up^Axis;
  for(const auto& Spot:Sites)if(V::DistSquared2D(Home,Spot.At)<1600.*1600.)return false;
  V Previous=Home;
  for(double N=0;N<Distance-380;N+=100){
   const V Pt=Ground(Home-N*Axis);
   if(Pt.Z< -650||FMath::Abs(Pt.Z-Previous.Z)>55||
      W->OverlapBlockingTestByChannel(Pt+Up*108,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(50,92)))return false;
   if(N<570&&FMath::Abs(Pt.Z-Home.Z)>75)return false;
   Previous=Pt;
  }
  for(double Sign:{-1.,1.})if(FMath::Abs(Ground(Home+Side*Sign*300.).Z-Home.Z)>140)return false;
  AshMaster.Home=Home;AshMaster.Aim=Ground(Home-Axis*232);
  return Visible(Home+Up*138,AshMaster.Aim+Up*138);
 };
 bool Found=false;
 for(double Distance:{2450.,2050.,2850.,1750.})for(int I=0;I<32&&!Found;++I)
  Found=CheckPath(Dir(90+11.25f*I),Distance);
 if(!Found){
  ROAD_LOG(Warning,TEXT("ROAD Ringing Hollow using eastern fallback"));
  AshMaster.Home=Ground(Vista+Right*2050);AshMaster.Aim=Ground(AshMaster.Home-Right*232);
 }
 const V Base=AshMaster.Home;
 const FRotator Orient=Flat(Base-AshMaster.Aim).Rotation();
 AshMaster.Type=4;AshMaster.ModelId=Host->Parts.Contains(41*32+3)?41:32;
 AshMaster.Group=618;AshMaster.Epithet=TEXT("Garran");AshMaster.Yaw=Orient.Yaw+180;
 FActorSpawnParameters Params;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 AshMaster.Body=W->SpawnActor<AMillWalker>(AMillWalker::StaticClass(),Base+Up*94,FRotator::ZeroRotator,Params);
 if(!AshMaster.Body)return;
 AshMaster.Body->SetActorHiddenInGame(true);AshMaster.Body->SetActorEnableCollision(false);
 AshMaster.Body->GetCharacterMovement()->SetComponentTickEnabled(false);
 Dress(AshMaster);
 if(AshMaster.Mesh[3])if(UStaticMesh* HeadMesh=Host->Parts.FindRef(173*32+1))AshMaster.Mesh[3]->SetStaticMesh(HeadMesh);
 Pose(AshMaster,0);

 // Broad, broken slabs enclose a chamber. Keep a clear centre aisle for
 // the movement capsule and a high arch for the third-person camera.
 TArray<V> Points,Normals;
 TArray<FColor> Colors;
 TArray<int32> Indices;
 auto Triangle=[&](V A,V B,V D,FColor Paint){
  const V Normal=((D-A)^(B-A)).GetSafeNormal();
  for(const V& Corner:{A,B,D}){
   Indices.Add(Points.Num());Points.Add(Corner);Normals.Add(Normal);Colors.Add(Paint);
  }
 };
 auto Dye=[](const char* Code){return Ink(Code).ToFColor(false);};
 const FColor Slate[]={Dye("353045"),Dye("49435e"),Dye("554965"),Dye("423952"),Dye("635577")};
 const FColor Brass=Dye("ebac51"),GoldLip=Dye("ffdc87"),Patina=Dye("3e9084"),Iron=Dye("302534");
 // Tapered eight-sided sections make both the stone courses and the bells.
 auto Section=[&](V A,V B,V SizeA,V SizeB,FColor Paint,float Spin=0){
  auto Corner=[&](V Mid,V Extent,int I){const float R=Spin+UE_TWO_PI*I/8;return Mid+V(Extent.X*C(R),Extent.Y*S(R),0);};
  for(int I=0;I<8;++I){
   const V P=Corner(A,SizeA,I),Q=Corner(A,SizeA,I+1),R=Corner(B,SizeB,I+1),T=Corner(B,SizeB,I);
   Triangle(P,T,R,Paint);Triangle(P,R,Q,Paint);
   Triangle(A,P,Q,Paint);Triangle(B,R,T,Paint);
  }
 };
 FRandomStream Dice(5545);
 auto Slab=[&](V Mid,V Extent,int Tone){
  const V Offset=V(Dice.FRandRange(-.18f,.18f)*Extent.X,Dice.FRandRange(-.19f,.19f)*Extent.Y,0);
  const float Spin=Dice.FRandRange(0,.61f);
  Section(Mid-Up*Extent.Z,Mid,Extent*.76,Extent,Slate[Tone%5],Spin);
  Section(Mid,Mid+Up*Extent.Z+Offset,Extent,Extent*.74,Slate[(Tone+1)%5],Spin);
 };
 for(int Side:{-1,1}){
  for(int I=0;I<5;++I){
   const int X=-420+I*160;
   Slab(V(X,Side*405,66),V(211,208,285),I);
   Slab(V(X-25,Side*361,290),V(184,196,174),I+1);
   Slab(V(X,Side*426,447),V(198,224,165),I+2);
   if(I<3)Slab(V(X-215,Side*(440+I*36),28),V(151,104,135),I+2);
  }
  for(int I=0;I<4;++I)Slab(V(-566-I*64,Side*(273+38*I),-19),V(92,76,84-I*9),I);
 }
 for(int I=-2;I<=2;++I){
  Slab(V(309,I*161,118),V(220,178,347),I+3);
  Slab(V(313,I*163,385),V(223,169,184),I+4);
 }
 for(int I=0;I<5;++I)Slab(V(-395+I*166,0,511+I*11),V(218,483,152),I);
 Slab(V(-41,23,653),V(421,426,123),2);

 // Three bronze bells. The broken tuning fork and missing clapper are
 // visible from the entrance, and Garran will let the player sound them.
 auto Rod=[&](V A,V B,double R,FColor Paint){
  Section(A,B,V(R,R,0),V(R,R,0),Paint);
 };
 for(int I=0;I<3;++I){
  const V Foot=V(-374+I*184,I==1?-139:132,204-I*22);
  const double Radius=32+I*5;
  const V Crown=Foot+Up*(Radius*1.36);
  Rod(Crown,Foot+Up*225,3,Iron);
  Section(Foot,Crown,V(Radius,Radius,0),V(.52*Radius,.52*Radius,0),I==1?Patina:Brass);
  Rod(Foot-Up*4,Foot+Up*3,Radius*1.14,GoldLip);
  Rod(Crown-Up*7,Crown+Up*6,Radius*.64,Brass);
  if(I!=2){Rod(Foot-Up*19,Foot,3,Iron);Rod(Foot-Up*24,Foot-Up*15,8,Brass);}
 }
 const V Fork=V(-39,99,81);
 Slab(V(-39,99,4),V(59,53,62),1);
 Rod(Fork-Up*43,Fork,5,Brass);Rod(Fork,Fork+Up*10,17,Patina);
 for(int Sign:{-1,1})Rod(Fork+Right*Sign*11,Fork+Right*Sign*11+Up*(Sign<0?61:45),5,GoldLip);
 auto* Scene=NewObject<UProceduralMeshComponent>(Host);
 Scene->SetCollisionEnabled(ECollisionEnabled::NoCollision);Scene->SetCanEverAffectNavigation(false);
 Scene->SetMaterial(0,SummerPaint(Host));Scene->SetCastShadow(true);
 Scene->SetWorldLocationAndRotation(Base,Orient);
 Host->AddInstanceComponent(Scene);Scene->RegisterComponent();
 Scene->CreateMeshSection(0,Points,Indices,Normals,{},Colors,{},false);
 Scene->SetCullDistance(20600.f);
 // Ground() traces visibility vertically. Only the side walls and back
 // should occlude NPCs. The roof must never steal the floor hit.
 auto Wall=[&](V Mid,V Half,bool Roof){
  auto* Solid=NewObject<UBoxComponent>(Host);
  Solid->InitBoxExtent(Half);Solid->SetCanEverAffectNavigation(false);
  Solid->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Solid->SetCollisionObjectType(ECC_WorldStatic);
  Solid->SetCollisionResponseToAllChannels(ECR_Ignore);
  for(ECollisionChannel Channel:{ECC_Pawn,ECC_Camera,ECC_Visibility})
   if(Channel!=ECC_Visibility||!Roof)Solid->SetCollisionResponseToChannel(Channel,ECR_Block);
  Solid->SetWorldLocationAndRotation(Base+Orient.RotateVector(Mid),Orient);
  Host->AddInstanceComponent(Solid);Solid->RegisterComponent();
 };
 for(int Side:{-1,1})Wall(V(-76,Side*361,165),V(427,173,302),false);
 Wall(V(300,0,165),V(173,339,302),false);
 Wall(V(-80,0,480),V(412,362,98),true);
}
