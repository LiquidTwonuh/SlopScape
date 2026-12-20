#pragma once
namespace Road {
inline bool ClassicMonk(){
 static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicMonk"));
 return Legacy;
}

struct StaffArt {
 const TCHAR* Name;
 const TCHAR* Effect;
 int Cost;
 float Delay,Duration,Contact;
};
inline constexpr StaffArt MonkArts[]={
 {TEXT("Vault"),TEXT("Pole up. Aim and press again to slam up to 15 m."),14,3,1.20f,.75f},
 {TEXT("Whirlwind"),TEXT("Sweep high, then low. Both ends hit the circle."),8,4.6f,.79f,.29f/.79f},
 {TEXT("Still Water"),TEXT("Catch the next blow and strike back at its source."),22,6.2f,.80f,.56f/.8f},
 {TEXT("Three Needles"),TEXT("Thread three quick thrusts down a narrow line."),12,3.6f,.71f,.24f},
 {TEXT("Sky Kick"),TEXT("Plant the staff and kick forward with both feet."),15,4,.66f,.54f},
 {TEXT("Inner Fire"),TEXT("Take a breath. Restore 32 mana and 25 stamina."),0,12,.75f,.50f},
 {TEXT("Crook"),TEXT("Hook a foe's legs and draw them close."),13,5,.50f,.48f},
 {TEXT("Thunder Palm"),TEXT("Drive a wave of force through a forward cone."),19,6,.44f,.42f},
 {TEXT("Wheel of Heaven"),TEXT("Flip into a crushing overhead blow."),22,7,.91f,.67f},
 {TEXT("Twin Suns"),TEXT("Ignite both tips. Strike twice and leave a burn."),28,10,.77f,.32f}
};
inline const StaffArt& StaffMove(int Slot){
 static constexpr StaffArt Legacy={TEXT("Vault"),TEXT("Clear a foe and smash the ground behind them."),14,3,.68f,.49f/.68f};
 return Slot==0&&ClassicMonk()?Legacy:MonkArts[Slot];
}
inline float StaffSeconds(int Beat){
 constexpr float Original[]={.39f,.41f,.46f,.39f,.54f};
 constexpr float Measured[]={.60f,.64f,.70f,.62f,.84f};
 return ClassicMonk()?Original[Beat]:Measured[Beat];
}
inline float StaffTempo(float Haste){
 return ClassicMonk()?1.f+Haste/(1.f+.27f*Haste):1.f+.25f*Haste;
}
}
