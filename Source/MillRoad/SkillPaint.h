#pragma once
#include "CoreMinimal.h"

namespace Road::SkillPaint {
// Pixel boundaries on the 1049 px tall Drakeglass paintings. These are painted rows,
// not a uniformly spaced grid. Several include an extra weapon study.
struct Strip {
 int Cuts[12];
 int Cell[10];
};
inline constexpr Strip Core[]={
 {{0,150,300,450,600,750,899,1049,1199,1350,1499},    {1,2,3,0,5,6,7,4,8,9}},
 {{0,150,300,450,600,750,899,1049,1199,1350,1499},    {1,2,0,3,4,5,6,7,8,9}},
 {{0,150,291,437,544,655,798,920,1062,1200,1349,1499},{1,2,3,4,5,6,7,8,9,10}},
 {{0,150,287,410,544,672,818,950,1085,1225,1362,1499},{1,2,3,4,5,6,7,8,9,10}},
 {{0,150,287,419,545,680,817,951,1086,1226,1362,1499},{1,2,3,4,5,6,7,8,9,10}},
 {{0,150,300,443,577,738,882,1040,1192,1341,1499},    {0,1,2,3,4,5,6,7,8,9}},
 {{0,143,269,408,534,654,790,935,1066,1207,1355,1499},{1,2,3,4,5,6,7,8,9,10}}
};
inline constexpr int CoreY[]={0,157,312,467,611,747,884,1049};
inline constexpr int PathsY[]={0,152,303,452,597,737,878,1049};
inline constexpr int PathsX[]={0,151,300,450,600,750,900,1050,1200,1349,1500};
inline constexpr bool Valid(){
 for(const Strip& Row:Core){
  uint32 Used=0;
  for(int Index:Row.Cell){
   if(Index<0||Index>=11||(Used&(1u<<Index))||Row.Cuts[Index+1]-Row.Cuts[Index]<90)return false;
   Used|=1u<<Index;
  }
 }
 return true;
}
static_assert(Valid(),"Every core skill needs its own painted cell.");
inline FBox2D Frame(int Family,int Art){
 checkSlow(Family>=0&&Family<7&&Art>=0&&Art<20);
 const bool Extra=Art>=10;
 const int* X=Extra?PathsX:Core[Family].Cuts;
 const int* Y=Extra?PathsY:CoreY;
 const double Width=Extra?PathsX[10]:Core[0].Cuts[10];
 const int Id=Extra?Art-10:Core[Family].Cell[Art];
 // Two dividers on the ice and lightning cells lean slightly. Inset
 // those edges enough that no adjacent paint enters the slot at 720p.
 const int StartPad=!Extra&&Family==2&&(Id==2||Id==3)?10:4;
 const int EndPad=!Extra&&Family==2&&(Id==1||Id==2)?10:4;
 return FBox2D(FVector2D((X[Id]+StartPad)/Width,(Y[Family]+4)/1049.),
               FVector2D((X[Id+1]-EndPad)/Width,(Y[Family+1]-4)/1049.));
}
}
