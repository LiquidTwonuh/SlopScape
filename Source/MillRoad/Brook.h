#pragma once
#include "CoreMinimal.h"
// Match the baker. Positions and return values are in Unreal centimetres.
class UProceduralMeshComponent;
namespace Brook {
void WindSea(UProceduralMeshComponent* Sheet,double Seconds);
struct Mode{double Kx,Ky,Speed,Height;};
// Long crests travel east of north. Quartering wind raises a second
// wave train. The second harmonic sharpens the leading swell's peaks.
inline constexpr Mode Sea[]={{.00138,.00083,1.25,82.},{-.000843,.00186,1.421,39.},{.00329,-.00043,1.78,21.},{.00038,-.000709,.886,39.},{-.00218,-.00314,1.96,11.}};
inline constexpr int Count=UE_ARRAY_COUNT(Sea);
void ReadDepth();
double Exposure(const FVector& At);
inline double WaveHeight(int Index,double Rise){
 return Sea[Index].Height*Rise+(Index?0.:14.*(2.*Rise*Rise-1.));
}
inline double Swell(const FVector& At,double T){
 double Wave=0.;
 for(int I=0;I<Count;I++){
  const auto& M=Sea[I];
  Wave+=WaveHeight(I,FMath::Sin(M.Kx*At.X+M.Ky*At.Y-T*M.Speed));
 }
 return Wave*Exposure(At);
}
inline double Ocean(const FVector& At,double T,double){
 return -800.+Swell(At,T);
}
inline double Center(double East){
 double X=East*.01;
 double U=FMath::Clamp((X-80.)/20.,0.,1.);
 return 2200+280*FMath::Sin(.1*X)+115*FMath::Sin(.173*X)+1900*U*U*(3.-2.*U);
}
inline double Surface(double East){return 42.-.005*East;}
inline double Span(double East){
 double K=(East+1250.)/900.;
 return FMath::Max(545.,185.+780.*FMath::Sqrt(FMath::Max(0.,1.-K*K)));
}
inline double Lift(const FVector& At,double T){
 return 2.25*FMath::Sin(.0112*At.X+.025*At.Y-2.2*T)+1.25*FMath::Sin(-.0283*At.X+.043*At.Y-3.8*T);
}
}
