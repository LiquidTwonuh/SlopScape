#pragma once

namespace Road {
// The damage period doubles as the cost and minimum hold timer. Only
// change the visual rate. Integrate the same ramp for the pose and the
// facing inherited by locomotion, including release between revolutions.
struct FCycloneMotion {
 static constexpr float BrakeTime=.22f;
 static constexpr float Speed=1.15f;
 float Brake,Turns;
 FCycloneMotion(float Time,float Exit,float Period){
  const float Drive=Exit<0?Time:Exit;
  const float Lead=Drive<.12f?Drive*Drive/.24f:Drive-.06f;
  Brake=Exit<0?0.f:FMath::Clamp((Time-Exit)/BrakeTime,0.f,1.f);
  Turns=(Lead+BrakeTime*Brake*(1-.5f*Brake))*Speed/Period;
 }
 float Yaw()const{return FMath::Fmod(-360.f*Turns,360.f);}
};
}
