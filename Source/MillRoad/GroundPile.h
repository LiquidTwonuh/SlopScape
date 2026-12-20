#pragma once
#include "Road.h"

namespace Road {
// Keep drawing and pickup order in sync. One expanded row plus a small,
// bounded look ahead means a large pile never takes over the combat view.
struct GroundPile {
 TArray<int,TInlineAllocator<5>> Rows;
 int Count=0,Ordinal=0,Limit=0;
 float Width=0,MainHeight=0,RowHeight=0;
 bool Selected=false;
 explicit GroundPile(const FRoadGame& Game){
  const float Range=FMath::Min(Game.Zoom,Game.CameraRange);
  const float Room=FMath::Clamp((Range-260.f)/285.f,0.f,1.f)*(1.f-FMath::Clamp(Game.Scope,0.f,1.f));
  Limit=Room<.35f?3:Room<.85f?4:5;
  Width=270.f+54.f*Room;
  MainHeight=56.f+6.f*Room;
  RowHeight=25.f+4.f*Room;
  if(Game.Flying||Game.AtSea||Game.CampActive())return;
  const int Pick=Game.PickupIndex(&Count,&Ordinal);
  if(Pick<0)return;
  Selected=true;
  Rows.Add(Pick);
  if(!Game.Video.LootNames)return;
  for(int Step=1;Step<Game.Loot.Num()&&Rows.Num()<FMath::Min(Count,Limit);++Step){
   const int Index=(Pick+Game.Loot.Num()-Step)%Game.Loot.Num();
   if(Game.WithinReach(Game.Loot[Index]))Rows.Add(Index);
  }
 }
 bool HasFooter()const{return Count>1;}
 float Height()const{return Rows.IsEmpty()?0.f:MainHeight+(Rows.Num()-1)*RowHeight+(HasFooter()?24.f:0.f);}
};
}
