#pragma once
#include "CoreMinimal.h"

namespace Road {
// One display preference per running game. Entering or restoring a trial
// must never reset the meter or write to a character slot.
struct FFrameMeter {
 static constexpr int ButtonId=1506;
 bool Enabled=false;
 double Start=0;
 int Frames=0;
 FString Caption;

 void Set(bool Show){
  Enabled=Show;
  Start=0;Frames=0;
  Caption=TEXT("-- FPS");
 }

 // Count HUD frames against wall time. The game clock stops in the lab,
 // slows on hit stop and is fixed during automated playtests.
 void Sample(double Now){
  if(!Start){Start=Now;return;}
  ++Frames;
  const double Elapsed=Now-Start;
  if(Elapsed<.3)return;
  Caption=FString::Printf(TEXT("%d FPS"),FMath::RoundToInt32(Frames/Elapsed));
  Start=Now;Frames=0;
 }
};
}
