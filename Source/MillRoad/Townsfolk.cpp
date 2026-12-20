#include "Road.h"
using namespace Road;

// Voiced, wordless responses. Formant drift rounds the vowel, a breathy
// onset leads into a pitched glottal pulse, then a short closed-mouth tail.
void FRoadGame::Chatter(int Voice,bool Long){
 if(Time-LastChatter<.34f)return;
 LastChatter=Time;
 const int Speaker=FMath::Clamp(Voice,0,6);
 const int Take=FMath::RandRange(0,2);
 const FString Id=FString::Printf(TEXT("merchant_%d_%d_%d"),Speaker,int(Long),Take);
 if(!Samples.Contains(Id)){
  auto& Wave=Samples.Add(Id);
  Wave.Channels=1;
  FRandomStream Random(178+31*Speaker+Take);
  const float BasePitch[]={113,139,201,168,225,124,185};
  constexpr int Rate=44100;
  const int Notes=Long?4:Take==2?1:2;
  double Noise=0;
  for(int I=0;I<Notes;++I){
   float PitchHz=BasePitch[Speaker]*(1.f+.048f*Take)*Random.FRandRange(.96f,1.06f);
   if(I==Notes-1)PitchHz*=Long?.92f:1.12f;
   int Length=Rate*(Random.FRandRange(.096f,.15f)+(I==Notes-1?.079f:0));
   const float Mouth=Random.FRandRange(.08f,1.f);
   double Phase=0;
   for(int N=0;N<Length;++N){
    float T=float(N)/Length;
    float Open=Mouth*S(PI*T);
    float Hz=PitchHz*(.91f+.21f*S(PI*T)+.013f*S(T*23)-.09f*T);
    Phase+=Hz*UE_TWO_PI/Rate;
    float Tone=0;
    for(int K=1;K<=19;++K){
     float Freq=Hz*K;
     float Vowel=FMath::Exp(-FMath::Square((Freq-335-440*Open)/191))+
       .56f*FMath::Exp(-FMath::Square((Freq-1950+710*Open)/253));
     Tone+=S(Phase*K+.18f*K*K)*(.35f/K+Vowel*.68f/FMath::Sqrt(float(K)));
    }
    Noise=Noise*.68+Random.FRandRange(-.32f,.32f);
    float Env=Ease(T*11)*Ease((1-T)*4.7f);
    int16 PCM=FMath::RoundToInt(15100*Env*tanhf(float(Tone+Noise*(.12+.42*FMath::Exp(-14*T)))));
    Wave.Bytes.Append(reinterpret_cast<uint8*>(&PCM),2);
   }
   Wave.Bytes.AddZeroed(2*int(Rate*Random.FRandRange(.019f,.052f)));
  }
 }
 Sound(*Id,.45f);
}
