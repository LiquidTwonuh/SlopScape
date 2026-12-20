#include "Mill.h"
#include "RoadLog.h"
#include "Brook.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshAttributes.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
template <typename T> T* Part(AActor* Host, const FVector& Pos=FVector::ZeroVector)
{
 T* C=NewObject<T>(Host);
 C->SetMobility(EComponentMobility::Movable);
 C->SetWorldLocation(Pos);
 Host->AddInstanceComponent(C);
 return C;
}
struct FPaintTriangle { float V[9]; uint8 R,G,B,A; };
static_assert(sizeof(FPaintTriangle)==40);
struct FPlacement {float X,Y,Z,Size,Angle;};
FVector Point(const float* P) {return FVector(P[1]*100.,P[0]*100.,P[2]*100.);}
FLinearColor Paint(const FPaintTriangle& T) {return FLinearColor::FromSRGBColor(FColor(T.R,T.G,T.B));}
FVector Normal(const FVector* V){
 return FVector::CrossProduct(V[2]-V[0],V[1]-V[0]).GetSafeNormal(1.e-8,FVector::UpVector);
}
UStaticMesh* Stamp(const TArray<FPaintTriangle>& Src,UMaterialInterface* Material,bool Round=false,bool Grass=false)
{
 UStaticMesh* M=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
 M->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Tint")));
 M->GetStaticMaterials()[0].UVChannelData=FMeshUVChannelInfo(1.f);
 FMeshDescription Desc;
 FStaticMeshAttributes A(Desc);
 A.Register();
 auto P=A.GetVertexPositions(); auto UV=A.GetVertexInstanceUVs(); UV.SetNumChannels(1);
 auto N=A.GetVertexInstanceNormals(); auto T=A.GetVertexInstanceTangents(); auto S=A.GetVertexInstanceBinormalSigns(); auto Color=A.GetVertexInstanceColors();
 const FPolygonGroupID Group=Desc.CreatePolygonGroup();
 A.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Tint");
 // Angle-weighted normals leave cutting edges crisp and carry one
 // continuous band of light across curved shells, including color seams.
 TMap<FVector,TArray<FVector,TInlineAllocator<6>>> Corners;
 if(Round)for(const auto& F:Src){
  FVector V[]={Point(F.V),Point(F.V+3),Point(F.V+6)};
  const FVector Face=Normal(V);
  for(int J=0;J<3;++J){
   auto L=(V[(J+1)%3]-V[J]).GetSafeNormal(),R=(V[(J+2)%3]-V[J]).GetSafeNormal();
   Corners.FindOrAdd(V[J]).Add(Face*FMath::Acos(FVector::DotProduct(L,R)));
  }
 }
 for(const auto& F:Src){
  FVector V[]={Point(F.V),Point(F.V+3),Point(F.V+6)};
  FVector Up=Normal(V);
  FVector Side,Other; Up.FindBestAxisVectors(Side,Other);
  TArray<FVertexInstanceID,TInlineAllocator<3>> Tri;
  for(int J=0;J<3;++J){
   auto Id=Desc.CreateVertex(); P[Id]=FVector3f(V[J]); auto I=Desc.CreateVertexInstance(Id);
   UV.Set(I,0,FVector2f(Grass?FMath::Clamp(float(V[J].Z)/42.f,0.f,1.f):(J==1?1.f:0.f),J==2?1:0)); FVector VertexNormal=Up;
   if(Round){
    FVector Sum=FVector::ZeroVector;
    for(const auto& Adj:Corners.FindChecked(V[J]))if(FVector::DotProduct(Adj,Up)>.57*Adj.Size())Sum+=Adj;
    VertexNormal=Sum.GetSafeNormal(1.e-8,Up);
    VertexNormal.FindBestAxisVectors(Side,Other);
   }
   N[I]=FVector3f(VertexNormal); T[I]=FVector3f(Side);
   S[I]=1.f; Color[I]=FVector4f(Paint(F)); Tri.Add(I);
  }
  Desc.CreateTriangle(Group,Tri);
 }
 UStaticMesh::FBuildMeshDescriptionsParams Opt;
 Opt.bFastBuild=true; Opt.bCommitMeshDescription=false; Opt.bMarkPackageDirty=false;
 Opt.bBuildSimpleCollision=false; Opt.bAllowCpuAccess=true;
 M->BuildFromMeshDescriptions({&Desc},Opt);
 return M;
}
}

#include "Meadow.inl"
#include "FieldModels.inl"

// Individual components are registered during the bake read. Adjust only
// draw policy here. Never reload a tile or rebuild a collision body on Apply.
void AMillMode::TuneWorld(int Range,int Grass,int Sea,int Mist,int Shadow){
 constexpr float Terrain[]={70000,110000,165000,260000};
 constexpr float Village[]={33000,58000,92000,145000};
 constexpr int Grove[]={19500,34500,54000,82000},Meadow[]={3400,6100,9200,13600};
 if(MeadowLayer)MeadowLayer->SetRange(Meadow[Grass]);
 for(int I=0;I<LandscapeParts.Num();++I){
  auto* Piece=LandscapeParts[I].Get();
  const int Group=LandscapeGroups[I];
  if(auto* Cluster=Cast<UInstancedStaticMeshComponent>(Piece)){
   const int End=Group==2?Meadow[Grass]:Grove[Range];
   Cluster->SetCullDistances(End*3/4,End);
  }else Piece->SetCullDistance(Group==9?Terrain[Range]:Village[Range]);
 }
 if(WavePaint)WavePaint->SetScalarParameterValue(TEXT("SurfaceDetail"),Sea*.333333f);
 if(Daylight){
  constexpr float Reach[]={4800,8200,13200,18800};
  Daylight->SetDynamicShadowDistanceMovableLight(Reach[Shadow]);
  Daylight->SetDynamicShadowCascades(Shadow+1);
 }
 if(MistLayer){
  MistLayer->SetVolumetricFog(Mist>0);
  MistLayer->SetVolumetricFogDistance(6500+Mist*3050);
 }
 ROAD_LOG(Display,TEXT("ROAD scenery %d terrain %.0f houses %.0f trees %d meadow %d sea %d mist %d"),
        LandscapeParts.Num(),Terrain[Range],Village[Range],Grove[Range],Meadow[Grass],Sea,Mist);
}

void AMillMode::SetCopperLight(float Amount){
 const float NewLevel=FMath::Clamp(Amount,0.f,1.f);
 if(CopperLevel==NewLevel)return;
 CopperLevel=NewLevel;
 static const FName Parameter(TEXT("CopperBands"));
 for(auto& Paint:CopperSurfaces)Paint->SetScalarParameterValue(Parameter,CopperLevel);
}

void AMillMode::RaiseValley()
{
 const double StampTime=FPlatformTime::Seconds();
 TArray<uint8> Packed;
 if(!FFileHelper::LoadFileToArray(Packed,*(FPaths::ProjectContentDir()/TEXT("Field/Mill.field")))){ Error=TEXT("Mill Road scenery is missing.");return; }
 FMemoryReader R(Packed);
 uint32 Signature;R<<Signature;
 if(Signature!=0x34444c43){Error=TEXT("Wrong scenery version.");return;}
 UMaterialInterface* Mats[6];
 const TCHAR* Names[]={TEXT("M_Summer"),TEXT("M_Copse"),TEXT("M_Glass"),TEXT("M_Sky"),TEXT("M_Meadow"),TEXT("M_Rill")};
 for(int I=0;I<6;I++){
  Mats[I]=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Mill/%s.%s"),Names[I],Names[I]));
  if(!Mats[I]){Error=TEXT("Copperhill shaders missing.");return;}
 }
 auto DayPaint=[this](UMaterialInterface* SurfaceMaterial)->UMaterialInterface*{
  auto* Paint=UMaterialInstanceDynamic::Create(SurfaceMaterial,this);
  CopperSurfaces.Add(Paint);
  return Paint;
 };
 for(int I:{0,1,4})Mats[I]=DayPaint(Mats[I]);
 WavePaint=UMaterialInstanceDynamic::Create(Mats[5],this);
 Mats[5]=WavePaint;
 AActor* Base=GetWorld()->SpawnActor<AActor>();
 MeadowLayer=MakeShared<FMeadow>(Base);
 int64 Faces=0;
 for(;;){
  int32 Count=0,Instances=0,Kind=0,Flag=0;R<<Count;if(!Count)break;R<<Instances<<Kind<<Flag;
  if(R.IsError()||Count<0||Count>600000||Instances<1||Instances>50000||Kind<0||Kind>=5){ Error=TEXT("Bad scenery data.");return;}
  TArray<FPaintTriangle> Tris;Tris.SetNumUninitialized(Count);R.Serialize(Tris.GetData(),Count*sizeof(FPaintTriangle));
  TArray<FPlacement> Places;Places.SetNumUninitialized(Instances);R.Serialize(Places.GetData(),Instances*sizeof(FPlacement));
  if(R.IsError()){Error=TEXT("Incomplete terrain.");return;}
  if(Flag>=100){
   if(Flag!=100+MeadowLayer->Models.Num()){Error=TEXT("Bad meadow kit.");return;}
   MeadowLayer->Models.Emplace(Stamp(Tris,Mats[Kind],Kind==1,Kind==4));
   continue;
  }
  Faces+=int64(Count)*Instances;
  if(Instances>1){
   UInstancedStaticMeshComponent* ISM=Part<UInstancedStaticMeshComponent>(Base);
   ISM->SetStaticMesh(Stamp(Tris,Mats[Kind],Kind==1,Kind==4)); ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   ISM->SetCanEverAffectNavigation(false);ISM->SetCastShadow(Kind!=4&&(Flag!=2||Count>40));
   if(Flag<3||Flag>5){LandscapeParts.Add(ISM);LandscapeGroups.Add(Flag);}
   if(Flag>=3&&Flag<=5){ISM->SetCastShadow(false);ISM->SetCullDistances(1300,2300);Glints.Add(ISM);}
   TArray<FTransform> Trans;
   for(auto& I:Places) Trans.Emplace(FRotator(0,-FMath::RadiansToDegrees(I.Angle),0),FVector(I.Y,I.X,I.Z)*100.,FVector(I.Size));
   ISM->AddInstances(Trans,false,false,false);ISM->RegisterComponent();continue;
  }
  const FPlacement& Where=Places[0];
  const FVector O=Flag==1?FVector(-255,0,540):Flag==8?FVector(2770,1020,239):FVector::ZeroVector;
  auto* Mesh=Part<UProceduralMeshComponent>(Base,FVector(Where.Y,Where.X,Where.Z)*100.+O*Where.Size);
  Mesh->SetWorldScale3D(FVector(Where.Size));Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false); Mesh->SetCastShadow(Flag!=2&&Kind!=3);
  if(Flag==1)Sails=Mesh;
  if(Flag==8)Wheel=Mesh;
  TArray<FVector> V,N; TArray<FColor> C;TArray<int32> Ind;
  V.Reserve(Count*3); N.Reserve(Count*3);C.Reserve(Count*3);Ind.Reserve(Count*3);
  for(const auto& F:Tris){
   FVector Tri[]={Point(F.V),Point(F.V+3),Point(F.V+6)};const FVector Up=Normal(Tri);
   for(auto Pt:Tri){
    Ind.Add(V.Num());V.Add(Pt-O);N.Add(Up);
    FLinearColor Dye=Paint(F);
    // Keep the cut road verge, interpolate the pigments within each
    // side instead of picking a random ochre for every triangle.
    if(Flag==6||Flag==9){
     // Both resolutions sample one continuous wash at the handoff.
     const float X=Pt.X*.01f,Y=Pt.Y*.01f;
     const float Rim=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
     const float Broad=FMath::PerlinNoise2D(FVector2D(X*.037,Y*.037));
     const float Brush=FMath::PerlinNoise2D(FVector2D(X*.156,Y*.156));
     const float Wash=FMath::Clamp(.48f+.59f*Broad+.33f*Brush*(1-FMath::SmoothStep(87.f,124.f,Rim)),.03f,.97f);
     const bool Green=F.G>F.R;
     const auto ValleyDye=Green?FMath::Lerp(FLinearColor(.069,.30,.056),FLinearColor(.369,.597,.08),Wash)
                               :FMath::Lerp(FLinearColor(.51,.268,.126),FLinearColor(.81,.55,.294),Wash);
     Dye=FMath::Lerp(ValleyDye,Dye*(1+.13f*Broad),FMath::SmoothStep(143.f,211.f,Rim));
     if(FMath::Abs(Y-103)<10&&X>-21&&X<26){
      float Under=FMath::Clamp((X+21.f)/8.f,0.f,1.f)*FMath::Clamp((10.f-FMath::Abs(Y-103))/2.5f,0.f,1.f);
      FLinearColor Rock=Green?FLinearColor(.071,.088,.115):FLinearColor(.216,.164,.137);
      Dye=FMath::Lerp(Dye,Rock*(.8f+.46f*Wash),Under);
     }
     N.Last()=(Up+FVector::UpVector*(1.45-.96*FMath::SmoothStep(140.f,204.f,Rim))).GetSafeNormal();
    }
    if(Flag==7)Dye=FMath::Lerp(Dye,FLinearColor(.26,.445,.63),.43f);
    C.Add(Dye.ToFColor(false));
   }
  }
  Mesh->CreateMeshSection(0,V,Ind,N,{},C,{},false);
  if(Flag==9||Flag==10){LandscapeParts.Add(Mesh);LandscapeGroups.Add(Flag);}
  Mesh->SetMaterial(0,Mats[Kind]); Mesh->RegisterComponent();
 }
 // Curved channel and millpond share one sheet, without seams at the inlet.
 {
  auto* Water=Part<UProceduralMeshComponent>(Base);
  Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Water->SetCanEverAffectNavigation(false);Water->SetCastShadow(false);
  constexpr int Rows=42;
  TArray<FVector> Bed,Normals;
  TArray<int32> Index;
  for(int J=-525;J<=525;J++){
   const double East=25.*J;
   for(int I=0;I<=Rows;I++){
    const double Across=2.*I/Rows-1;
    int B=Bed.Add(FVector(Brook::Center(East)+Across*Brook::Span(East),East,Brook::Surface(East)));
    Normals.Add(FVector::UpVector);
    if(I>0&&J>-525){int A=B-Rows-1;Index.Append({A-1,B,A,A-1,B-1,B});}
   }
  }
  Water->CreateMeshSection(0,Bed,Index,Normals,{},{},{},false);
  Water->SetMaterial(0,Mats[5]);Water->RegisterComponent();
 }
 // Dense wave crests near the camera, logarithmic spacing toward the horizon.
 {
  auto* Ocean=Part<UProceduralMeshComponent>(Base);Tide=Ocean;
  Ocean->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Ocean->SetCastShadow(false);Ocean->SetCanEverAffectNavigation(false);
  TArray<FVector> Grid,N;TArray<int32> FacesOut;
  Brook::ReadDepth();
  constexpr int Half=91;
  auto Distance=[](double I){double T=FMath::Max(0.,FMath::Abs(I)-26.);return I*76.+FMath::Sign(I)*.00066*T*T*T*T*T;};
  for(int J=-Half;J<=Half;++J)for(int I=-Half;I<=Half;++I){
   int B=Grid.Add(FVector(Distance(I),Distance(J),-800));
   N.Add(FVector::UpVector);
   if(I>-Half&&J>-Half){int A=B-2*Half-1;FacesOut.Append({A-1,B,A,A-1,B-1,B});}
  }
  Ocean->CreateMeshSection(0,Grid,FacesOut,N,{},{},{},false);
  Ocean->SetMaterial(0,Mats[5]);Ocean->RegisterComponent();
 }
 int32 Lamps=0;R<<Lamps;
 for(int32 I=0;I<Lamps&&I<60;I++){
  float A[3];R.Serialize(A,sizeof(A));
  auto* Lamp=Part<UPointLightComponent>(Base,Point(A));
  Lamp->SetLightColor(FLinearColor(1,.5,.18));Lamp->SetIntensity(4400);
  Lamp->SetAttenuationRadius(550);Lamp->SetCastShadows(false);Lamp->RegisterComponent();
 }
 if(!MeadowLayer->Read(R)){Error=TEXT("Incomplete meadow data.");return;}
 // A graded hand-painted sky dome beyond the volumetric layers. The
 // atmosphere still drives the sky capture and directional scattering.
 auto* Dome=Part<UProceduralMeshComponent>(Base);
 Horizon=Dome;Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Dome->SetCastShadow(false);
 TArray<FVector> DV,DN;TArray<int32> DI;TArray<FColor> DC;
 constexpr int Bands=95, Slices=280;
 for(int J=0;J<=Bands;J++){
  const float H=1.95f*J/Bands-.38f;
  for(int K=0;K<Slices;K++){
   float A=K*2*PI/Slices;
   const FVector D(FMath::Cos(H)*FMath::Cos(A),FMath::Cos(H)*FMath::Sin(A),FMath::Sin(H));
   const float U=FMath::Clamp(H*2.29f,0.f,1.f);
   FLinearColor Color=FMath::Lerp(FLinearColor(.63,.78,.91),FLinearColor(.01,.31,.81),FMath::Sqrt(U));
   if(H>.56)Color=FMath::Lerp(Color,FLinearColor(.012,.075,.32),H-.56f);
   const float Halo=FMath::Pow(FMath::Max(0.f,float(D|FRotator(28,-113,0).Vector())),13.f);
   Color=FMath::Lerp(Color,FLinearColor(1,.74,.39),Halo);
   // High, sunlit cumulus fringes over the graded sky.
   float Crest=FMath::Sin(11*D.Y+7*D.X)+.57f*FMath::Cos(D.Y*24-D.Z*18)+.32f*FMath::Sin(37*D.X+17*D.Z);
   const float Cloud=FMath::Clamp((Crest-2.6f*FMath::Abs(H-.24f)-.065f)*1.75f,0.f,1.f);
   Color=FMath::Lerp(Color,FLinearColor(.99,.95,.845),Cloud*.76f);
   float Disc=FMath::Max(0.f,float(D|FRotator(26,-112,0).Vector()));
   Color=FMath::Lerp(Color,FLinearColor(1,.89,.59),FMath::Pow(Disc,310.f)*.85f);
   Color=FMath::Lerp(Color,FLinearColor(1,1,.92),FMath::Clamp((Disc-.99936f)*3900.f,0.f,1.f));
   DC.Add(Color.ToFColor(false));DV.Add(D*355000.);DN.Add(-D);
   int A0=J*Slices+K,B0=J*Slices+(K+1)%Slices;
   if(J>0)DI.Append({A0-Slices,B0-Slices,A0,B0-Slices,B0,A0});
  }
 }
 Dome->CreateMeshSection(0,DV,DI,DN,{},DC,{},false);Dome->SetMaterial(0,Mats[3]);Dome->RegisterComponent();
 auto* Sun=Part<UDirectionalLightComponent>(Base);
 Daylight=Sun;Sun->SetWorldRotation(FRotator(-26,68,0));Sun->SetLightColor(FLinearColor(1,.823,.61));
 Sun->SetIntensity(4.6f); Sun->SetAtmosphereSunLight(true);
 Sun->SetDynamicShadowDistanceMovableLight(14500); Sun->SetDynamicShadowCascades(4);
 Sun->SetLightSourceAngle(1.38);
 Sun->SetEnableLightShaftOcclusion(true);Sun->SetOcclusionMaskDarkness(.53f);
 Sun->SetEnableLightShaftBloom(true);Sun->SetBloomScale(.32f);Sun->SetBloomThreshold(.65f);
 Sun->SetBloomTint(FColor(255,211,151));Sun->SetBloomMaxBrightness(3.f);
 Sun->SetVolumetricScatteringIntensity(3.45f);Sun->RegisterComponent();
 auto* Air=Part<USkyAtmosphereComponent>(Base);Air->RegisterComponent();
 auto* Sky=Part<USkyLightComponent>(Base,FVector(0,0,2000));
 Sky->SetIntensity(.91);Sky->SetLowerHemisphereColor(FLinearColor(.082,.105,.14));
 Sky->SetRealTimeCaptureEnabled(true);Sky->RegisterComponent();
 auto* Mist=Part<UExponentialHeightFogComponent>(Base,FVector(0,0,60));
 MistLayer=Mist;Mist->SetFogDensity(.039);Mist->SetFogHeightFalloff(.18);
 Mist->SetFogInscatteringColor(FLinearColor(.39,.53,.73));Mist->SetStartDistance(780);
 Mist->SetDirectionalInscatteringColor(FLinearColor(1,.74,.4));Mist->SetDirectionalInscatteringExponent(12);
 Mist->SetVolumetricFog(true); Mist->SetVolumetricFogDistance(12600);Mist->SetVolumetricFogScatteringDistribution(.65f);Mist->SetVolumetricFogExtinctionScale(1.23f);
 Mist->RegisterComponent();
 // Separate collision triangles share the same bake as the painted terrain.
 TArray<uint8> Surface;
 auto Fetch=[&](const TCHAR* Name){
  return FFileHelper::LoadFileToArray(Surface,*(FPaths::ProjectContentDir()/TEXT("Field")/Name));
 };
 if(!Fetch(TEXT("Walk.field"))){Error=TEXT("Missing terrain collision");return;}
 {
  FMemoryReader Walk(Surface); TArray<FVector> Vert;TArray<int32> Id;
  while(!Walk.AtEnd()){
   uint32 N=0,A=0,B=0;Walk<<N;if(!N)break;Walk<<A<<B;
   if(N>1800000||Walk.Tell()+12LL*N>Walk.TotalSize()){Error=TEXT("Invalid collision");return;}
   for(uint32 I=0;I<N;I++){
    float V[3];Walk.Serialize(V,12);
    Id.Add(Vert.Num());Vert.Add(FVector(-V[2],V[0],V[1])*100.);
   }
  }
  auto* Hull=Part<UProceduralMeshComponent>(Base);
  Hull->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
  Hull->SetCollisionObjectType(ECC_WorldStatic);
  Hull->SetCollisionResponseToAllChannels(ECR_Block);
  Hull->bUseComplexAsSimpleCollision=true;
  Hull->SetHiddenInGame(true);Hull->SetCastShadow(false);Hull->SetCanEverAffectNavigation(false);
  Hull->RegisterComponent();Hull->CreateMeshSection(0,Vert,Id,{},{},{},{},true);
 }
 if(!Fetch(TEXT("Rig.field"))){Error=TEXT("Missing actor library");return;}
 auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Enamel.M_Enamel"));
 if(!Enamel){Error=TEXT("Missing enamel material.");return;}
 Enamel=DayPaint(Enamel);
 TArray<uint8> Implements;
 if(!FFileHelper::LoadFileToArray(Implements,*(FPaths::ProjectContentDir()/TEXT("Field/Implements.field")))){Error=TEXT("Missing workshop");return;}
 Surface.Append(Implements);
 TArray<uint8> OutfitData;
 if(!FFileHelper::LoadFileToArray(OutfitData,*(FPaths::ProjectContentDir()/TEXT("FieldArt/Wardrobe.field")))){
  Error=TEXT("Missing wardrobe library");return;
 }
 Surface.Append(OutfitData);
 OutfitData.Empty();
 if(!FFileHelper::LoadFileToArray(OutfitData,*(FPaths::ProjectContentDir()/TEXT("FieldArt/Copperwild.field")))){
  Error=TEXT("Missing Copperhill wildlife library");return;
 }
 Surface.Append(OutfitData);
 OutfitData.Empty();
 FMemoryReader Data(Surface);
 while(!Data.AtEnd()){
  int32 Key=0,Count=0;Data<<Key<<Count;
  if(Count<1||Count>90000||Data.Tell()+40LL*Count>Data.TotalSize()){Error=TEXT("Invalid rig library");return;}
  TArray<FPaintTriangle> FacesIn;FacesIn.SetNumUninitialized(Count);
  Data.Serialize(FacesIn.GetData(),40LL*Count);
  Parts.Add(Key,Stamp(FacesIn,Key/32==20?Mats[2]:Enamel,true));
#include "WildCoats.inl"
#include "PostPaint.inl"
#include "ResidentPaint.inl"
#include "ShoalPaint.inl"
  if(Key/32==32){
   // Dye the cloth of each guild while retaining the original joint geometry.
   const FColor Cloth[]={FColor(104,56,40),FColor(31,120,98),FColor(156,54,39),FColor(91,62,147),FColor(30,74,119)};
   for(int Job=0;Job<5;Job++){
    TArray<FPaintTriangle> Garb=FacesIn;
    for(auto& Tri:Garb){
     if(Tri.B>Tri.R+22&&Tri.G>Tri.R+14){
      float Shade=FMath::Clamp(Tri.G/92.f,.42f,1.45f);
      Tri.R=uint8(Cloth[Job].R*Shade);Tri.G=uint8(Cloth[Job].G*Shade);Tri.B=uint8(Cloth[Job].B*Shade);
     }
    }
    Parts.Add((41+Job)*32+Key%32,Stamp(Garb,Enamel,true));
   }
  }
 }
 ROAD_LOG(Display,TEXT("MILL scene %lld triangles in %.2fs"),Faces,FPlatformTime::Seconds()-StampTime);
}
