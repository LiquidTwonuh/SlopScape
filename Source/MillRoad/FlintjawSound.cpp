#include "Road.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace {
using namespace Road;
constexpr int FlintRate=44100;
constexpr const TCHAR* FlintIds[]={TEXT("flint_bellow"),TEXT("flint_left"),TEXT("flint_right"),TEXT("flint_scrape")};
constexpr int FlintCueCount=UE_ARRAY_COUNT(FlintIds);

// Two moving resonances give the bellow an opening and closing throat.
struct ThroatBand {
 float Low=0,Mid=0;
 float Filter(float In,float Hz,float Width){
  const float F=UE_TWO_PI*Hz/FlintRate;
  Low+=F*Mid;
  Mid+=F*(In-Low-Width*Mid);
  return Width*Mid;
 }
};

void MakeFlintCue(Road::Sound& Clip,int Cue){
 const bool Roar=Cue==0,Skid=Cue==3;
 const float Length=Roar?.81f:Skid?.53f:.37f;
 const int Count=FMath::RoundToInt(Length*FlintRate);
 Clip.Channels=1;
 Clip.Bytes.Reset(Count*2);
 FRandomStream Random(14327+Cue*1931);
 ThroatBand Chest,Jaw;
 float Phase=0,Undertone=0,Bass=0,Low=0,Air=0,Grains=0,Drift=0,DC=0;
 for(int I=0;I<Count;I++){
  const float T=float(I)/FlintRate;
  const float Noise=Random.FRandRange(-1.f,1.f);
  Bass+=.019f*(Noise-Bass);
  Low+=.11f*(Noise-Low);
  Air+=.44f*(Noise-Air);
  float Wave;
  if(Roar){
   // Irregular vocal pulses over a subharmonic growl. A short breath
   // precedes the crest, then the pitch falls away as he breaks into stride.
   const float Open=Ease(T/.145f)*Ease((Length-T)/.51f);
   Drift+=.003f*(Noise-Drift);
   const float Hz=49+32*Open-10*T+3.5f*S(79*T)+1.6f*S(183*T)+112*Drift;
   Phase+=UE_TWO_PI*Hz/FlintRate;
   Undertone+=UE_TWO_PI*(Hz*.53f+2*S(32*T))/FlintRate;
   const float Fold=S(Phase+.61f*S(Undertone));
   const float Pulse=tanhf(4.1f*(Fold-.62f)+1.8f*Low)+.42f;
   const float Rasp=(.67f+.25f*S(Undertone)+.24f*Fold)*(Low*2.2f+.35f*(Air-Low));
   const float Excite=Pulse+Rasp;
   const float Vowel=Chest.Filter(Excite,240+135*Open,.29f)+.87f*Jaw.Filter(Excite,570+410*Open,.34f);
   const float Voice=.46f*Fold+.36f*S(Undertone)+1.45f*Vowel+.4f*Rasp;
   Wave=Voice*Ease((T-.024f)/.065f)*(.61f+.44f*Open)+1.7f*Bass+.36f*(Air-Low);
   Wave*=Ease(T/.029f)*Ease((Length-T)/.32f);
  }else{
   // Heavy heel, a second dull impact as the sole lands, then scattered
   // grit. Skids keep driving the gravel after the initial plant.
   const float Weight=Cue==2?.92f:1.f;
   Phase+=UE_TWO_PI*Weight*(46+86*FMath::Exp(-T*37))/FlintRate;
   const float Heel=Ease(T/.004f)*FMath::Exp(-T*14);
   const float SoleTime=T-(Cue==2?.044f:.03f);
   const float Sole=Ease(SoleTime/.006f)*FMath::Exp(-SoleTime*21);
   const float Body=1.29f*S(Phase)+.55f*S(Phase*2.14f)+3.4f*Bass+1.27f*(Low-Bass);
   if(Random.FRand()<(Skid?.0045f:.0023f))Grains+=Random.FRandRange(.23f,1.2f);
   Grains*=.992f;
   const float Grit=.89f*(Air-Low)+1.43f*(Low-Bass);
   const float Slide=Skid?(.78f+.21f*S(40*T)+.17f*S(102*T))*Ease((Length-T)/.41f):0.f;
   Wave=Body*Heel+(4.8f*Bass+1.5f*Low+.29f*S(Phase*3.4f))*Sole;
   Wave+=(Grit*(.56f+Grains)+2.05f*Bass)*(Slide+.69f*FMath::Exp(-T*8));
   Wave*=Ease(T/.002f)*Ease((Length-T)/.09f);
  }
  DC+=.0025f*(Wave-DC);
  const int16 Value=FMath::RoundToInt(25900.f*tanhf(Wave-DC)*Ease((Length-T)/.018f));
  Clip.Bytes.Append(reinterpret_cast<const uint8*>(&Value),sizeof(Value));
 }
}
}

void FRoadGame::PrepareFlintSounds(){
 for(int Cue=0;Cue<FlintCueCount;Cue++)MakeFlintCue(Samples.Add(FlintIds[Cue]),Cue);
}

void FRoadGame::FlintSound(const Road::Unit& E,int Cue){
 if(Proof||Video.Volume<=0||Cue<0||Cue>=FlintCueCount||Voices.Num()>28)return;
 auto* Clip=Samples.Find(FlintIds[Cue]);
 if(!Clip||Clip->Bytes.IsEmpty())return;
 const bool Roar=Cue==0;
 const float Gain=Roar?.79f:Cue==3?.55f:.64f;
 const float Speed=1.f+.037f*Road::S(Time*14.7f+Cue*3.6f);
 const float Seconds=float(Clip->Bytes.Num())/(2*FlintRate);
 auto* Wave=NewObject<USoundWaveProcedural>(Host);
 Wave->NumChannels=1;Wave->SetSampleRate(FlintRate);Wave->Duration=Seconds;Wave->bLooping=false;
 Wave->QueueAudio(Clip->Bytes.GetData(),Clip->Bytes.Num());
 auto* Spatial=NewObject<USoundAttenuation>(Host);
 auto& Range=Spatial->Attenuation;
 Range.bSpatialize=true;Range.bAttenuate=true;
 Range.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
 Range.AttenuationShape=EAttenuationShape::Sphere;
 Range.AttenuationShapeExtents=FVector(700,0,0);Range.FalloffDistance=Roar?5800.f:4200.f;
 const FVector Origin=E.Feet()+Road::Up*(Roar?285:20)+Road::Dir(E.Yaw+90)*(Cue==1?-39:Cue==2?39:0);
 if(auto* AC=UGameplayStatics::SpawnSoundAtLocation(Host,Wave,Origin,FRotator::ZeroRotator,Gain*Video.Volume*.01f,Speed,0,Spatial)){
  Voices.Add({AC,Seconds/Speed+.14f,Gain,false});
 }
}
