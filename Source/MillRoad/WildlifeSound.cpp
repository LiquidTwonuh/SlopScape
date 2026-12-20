#include "Road.h"
using namespace Road;

// Short one-shots, built once on first use. Harmonic whistles ride on top of
// filtered breath. No imports, extra actors, streaming loops or ambient timers.
void FRoadGame::WildCall(int Kind,float Gain){
 if(Kind<0||Kind>11||Gain<=0)return;
 const FString Id=FString::Printf(TEXT("wild%d"),Kind);
 if(!Samples.Contains(Id)){
  constexpr int Rate=44100;
  auto& Clip=Samples.Add(Id);Clip.Channels=1;
  Clip.Bytes.Reserve(2*Rate);
  FRandomStream Rng(8361+Kind*317);
  auto Write=[&](float T){
   const int16 PCM=FMath::RoundToInt(17800.f*FMath::Clamp(T,-1.f,1.f));
   Clip.Bytes.Append(reinterpret_cast<const uint8*>(&PCM),2);
  };
  auto Whistle=[&](float StartHz,float EndHz,float Bend,float Length,float PauseSec,float Volume){
   float Phase=0;
   const int Frames=FMath::RoundToInt(Rate*Length);
   const bool Gull=Kind==5;
   for(int I=0;I<Frames;++I){
    const float T=float(I)/Frames;
    const float Hz=FMath::Lerp(StartHz,EndHz,Ease(T))+Bend*S(PI*T)+S(54*T)*(Gull?22.f:9.f);
    Phase+=UE_TWO_PI*Hz/Rate;
    if(Phase>UE_TWO_PI)Phase-=UE_TWO_PI;
    const float Harmonics=Gull?.51f*S(Phase)+.25f*S(2*Phase)+.14f*S(3*Phase)+.08f*S(5*Phase):
      .69f*S(Phase)+.11f*S(2*Phase)+.045f*S(3*Phase);
    const float Env=Ease(T*9.f)*Ease((1-T)*4)*(Gull?.8f+.2f*S(T*43):1.f);
    Write((Harmonics+.028f*Rng.FRandRange(-1.f,1.f))*Env*Volume);
   }
   Clip.Bytes.AddZeroed(2*int(PauseSec*Rate));
  };
  if(Kind==0){
   Whistle(1720,2420,157,.128,.041,.68);
   Whistle(2040,1370,310,.151,.081,.73);
   Whistle(1750,1920,160,.078,.021,.62);
   Whistle(1700,1620,234,.086,0,.52);
  }else if(Kind==1){
   Whistle(1180,1020,166,.25,.11,.78);
   Whistle(1520,1720,160,.106,.034,.59);
   Whistle(1680,1760,130,.096,.023,.58);
   Whistle(1640,1440,110,.095,0,.48);
  }else if(Kind==6){
   // Emberwood. A rising, double-answered whistle.
   Whistle(1580,2170,118,.19,.044,.66);
   Whistle(1740,2180,133,.096,.033,.56);
   Whistle(1820,2240,95,.091,0,.47);
  }else if(Kind==7){
   // Mesa. A long falling glide followed by a short distant answer.
   Whistle(2080,1180,170,.42,.18,.66);
   Whistle(1430,1230,87,.13,0,.45);
  }else if(Kind==8){
   // Rimewatch. Low, hollow two-note calls.
   Whistle(940,840,83,.21,.16,.74);
   Whistle(720,650,87,.33,0,.66);
  }else if(Kind==9){
   // Verdant Deep. A bright tumbling trill in the canopy.
   for(int J=0;J<5;++J)Whistle(1710-65*J,2250-125*J,124,.078,.029,.63-.054*J);
   Whistle(1520,1030,260,.21,0,.58);
  }else if(Kind==10){
   // Nightglass. A spaced, breathy hoot.
   Whistle(620,530,101,.185,.125,.81);
   Whistle(540,495,57,.346,0,.68);
  }else if(Kind==11){
   // Cinder Throne. Skirling notes over the ash fields.
   Whistle(1080,1720,366,.22,.025,.62);
   Whistle(1680,1050,132,.306,.07,.57);
   Whistle(1340,850,117,.173,0,.39);
  }else if(Kind==5){
   Whistle(710,420,350,.468,.11,.93);
   Whistle(640,523,125,.18,0,.57);
  }else{
   const bool Bear=Kind==4,Flock=Kind==3;
   const int Pulses=Bear?2:Flock?5:4;
   float Bass=0,Mid=0,High=0,Phase=0;
   for(int Pulse=0;Pulse<Pulses;Pulse++){
    const float Length=Bear?(Pulse?.49f:.16f):Flock?.118f+Pulse*.008f:Rng.FRandRange(.122f,.191f);
    const int Frames=int(Rate*Length);
    for(int I=0;I<Frames;++I){
     float U=float(I)/Frames;
     const float Noise=Rng.FRandRange(-1.f,1.f);
     Bass+=.026f*(Noise-Bass);
     Mid+=.18f*(Noise-Mid);
     High+=.63f*(Noise-High);
     Phase+=UE_TWO_PI*(Bear?98.f-44*U+3*S(35*U):138.f-85*U)/Rate;
     const float Body=.47f*S(Phase)+.25f*S(Phase*2)+.14f*S(Phase*3);
     float Timbre;
     if(Bear){
      Timbre=2.8f*Bass+.75f*(Mid-Bass)+(.55f+.29f*S(U*41))*Body;
     }else if(Flock){
      Timbre=2.97f*Bass+(Mid-Bass)+.28f*(High-Mid)+.14f*Body;
      U=U<.65f?U/.65f:(U-.65f)/.35f;
     }else{
      const float Scrape=.67f+.24f*S(U*47)+.09f*S(U*127);
      Timbre=(High-.31f*Mid)*Scrape+1.48f*Bass+Body*.66f*Ease(1-U*3);
     }
     const float Envelope=Ease(U*(Flock?5.f:14.f))*Ease((1-U)*(Bear?2.5f:1.62f));
     Write(tanhf(Timbre)*Envelope*(Bear?1.f:1.f-.14f*Pulse));
    }
   }
  }
 }
 Sound(*Id,Gain);
}
