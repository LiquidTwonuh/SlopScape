#include "Brook.h"
#include "Road.h"
#include "ProceduralMeshComponent.h"
using namespace Road;

namespace Brook {
static TArray<uint8> Depth;
void ReadDepth(){
 if(!FFileHelper::LoadFileToArray(Depth,*(FPaths::ProjectContentDir()/TEXT("Field/Seas.field")))||Depth.Num()!=801*801){
  Depth.Reset(); ROAD_LOG(Error,TEXT("ROAD missing depth grid"));
 }
}
double Exposure(const FVector& At){
 if(Depth.IsEmpty())return .22;
 const double X=FMath::Clamp(400.+At.Y/685.,0.,799.999),Y=FMath::Clamp(400.+At.X/685.,0.,799.999);
 const int I=int(X)+801*int(Y);
 const double A=X-int(X),B=Y-int(Y);
 return .14+.86/255.*((Depth[I]*(1.-A)+Depth[I+1]*A)*(1.-B)+(Depth[I+801]*(1.-A)+Depth[I+802]*A)*B);
}
}
// Interpolate wave slopes in the material so grid diagonals never catch the sun.
void Brook::WindSea(UProceduralMeshComponent* Sheet,double Seconds){
 if(!Sheet)return;
 FProcMeshSection* OceanMesh=Sheet->GetProcMeshSection(0);
 if(!OceanMesh)return;
 const auto& Points=OceanMesh->ProcVertexBuffer;
 const int N=FMath::RoundToInt(FMath::Sqrt(float(Points.Num())));
 if(N*N!=Points.Num()||N>256||N<2)return;
 const FVector Origin=Sheet->GetComponentLocation();
 // Each wave already fades completely at twice its rolloff radius.
 // Skip depth sampling and wave math only where every weight is zero.
 constexpr double Longest=42000.;
 constexpr double Rolloff[]={22100.,22100.,9800.,Longest,9800.};
 static_assert(UE_ARRAY_COUNT(Rolloff)==Count);
 struct Phase{double Xs[Count],Xc[Count],Ys[Count],Yc[Count];};
 Phase Bank[256];
 for(int I=0;I<N;++I){
  const double X=Origin.X+Points[I].Position.X;
  const double Y=Origin.Y+Points[I*N].Position.Y;
  for(int K=0;K<Count;++K){
   FMath::SinCos(&Bank[I].Xs[K],&Bank[I].Xc[K],Sea[K].Kx*X-Sea[K].Speed*Seconds);
   FMath::SinCos(&Bank[I].Ys[K],&Bank[I].Yc[K],Sea[K].Ky*Y);
  }
 }
 TArray<FVector> Animated;
 Animated.SetNumUninitialized(Points.Num());
 TArray<FColor> Gradient;
 Gradient.SetNumUninitialized(Points.Num());
 for(int J=0;J<N;++J)for(int I=0;I<N;++I){
  FVector Point=Points[J*N+I].Position;
  if(Point.SizeSquared2D()>=4.*Longest*Longest){
   Point.Z=-800.;
   Animated[J*N+I]=Point;
   Gradient[J*N+I]=FColor(128,128,255,255);
   continue;
  }
  const double R=Point.Size2D();
  const double Shoal=Exposure(Origin+Point);
  double H=0,Sx=0,Sy=0;
  for(int K=0;K<Count;++K){
   const auto& M=Sea[K];
   const double A=FMath::Clamp(2.-R/Rolloff[K],0.,1.);
   if(A<=0)continue;
   const double Weight=A*A*(3.-2.*A)*Shoal;
   double Wave=Bank[I].Xs[K]*Bank[J].Yc[K]+Bank[I].Xc[K]*Bank[J].Ys[K];
   double Grad=Bank[I].Xc[K]*Bank[J].Yc[K]-Bank[I].Xs[K]*Bank[J].Ys[K];
   H+=Weight*WaveHeight(K,Wave);
   Grad*=Weight*(M.Height+(K==0?56.*Wave:0.));
   Sx-=M.Kx*Grad;Sy-=M.Ky*Grad;
  }
  Point.Z=-800.+H;
  Animated[J*N+I]=Point;
  Gradient[J*N+I]=FColor(uint8(128.5+Sx*159.),uint8(128.5+Sy*159.),255,255);
 }
 Sheet->UpdateMeshSection(0,Animated,{},{},Gradient,{});
}

void FRoadGame::Wade(Unit& P,float& Speed,float Dt){
 const V Foot=P.Feet();
 const double East=Foot.Y;
 const bool Salt=Foot.Z< -800;
 const float Height=Salt?Brook::Ocean(Foot,Time,W->GetTimeSeconds()):Brook::Surface(East)+Brook::Lift(Foot,W->GetTimeSeconds());
 const float Step=Height-Foot.Z;
 const bool Inside=(Salt||(FMath::Abs(East)<13125&&FMath::Abs(Brook::Center(East)-Foot.X)<Brook::Span(East)))&&Step>2&&Step<125;
 WakeTimer-=Dt;
 for(int I=Waves.Num()-1;I>=0;--I){
  auto& Wave=Waves[I];Wave.Age+=Dt;
  if(Wave.At.Z> -600)Wave.At.Y+=36*Dt;
  if(Wave.Age>1.14f)Waves.RemoveAtSwap(I);
 }
 if(Inside){
  float Depth=Ease(Step/81.f);
  if(P.Mode==Idle){
   Speed*=1-.48f*Depth;
   if(!Salt)P.Body->AddActorWorldOffset(V(Brook::Center(East+1)-Brook::Center(East),1,0)*Depth*Dt*48,true);
   Steps=FMath::Max(Steps,.1f);
  }
  float Motion=Sat(P.Body->GetVelocity().Size2D()/370.);
  if(!Wet||WakeTimer<=0){
   float Force=Wet?.32f+.55f*Motion:1.f;
   V Here(Foot.X,Foot.Y,Height+4.);
   Waves.Add({Here,0,Force});
   if(!Wet||Motion>.23){
    Sound(TEXT("water"),!Wet?.33f:.13f);
    for(int I=0;I<11;I++){
     V Ray=Dir(137*I+Time*75);
     Sparks.Add({Here+Ray*18,(Ray*(95+60*C(I))+Up*(175+95*S(I*5)))*Force,Ink("bcfaff"),.37f,2.9f,{}});
    }
   }
   WakeTimer=.67f-.48f*Motion;
  }
 }
 Wet=Inside;
}
