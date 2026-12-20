#include "Road.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace {
using namespace Road;
constexpr int PursuitRate=44100;
constexpr const TCHAR* PursuitIds[]={
 TEXT("hound_breath"),TEXT("hound_snap"),TEXT("bone_draw"),
 TEXT("bone_lunge"),TEXT("shield_tuck"),TEXT("shield_drive")
};

// Short mono gestures with separate warning and launch tails. The launch
// is only sounded if the windup completes, so an interrupt never fakes a hit.
void BakePursuitCue(Road::Sound& Clip,int Cue){
 const int Family=Cue/2;
 const bool Launch=Cue%2!=0;
 const float Length=Launch?.247f:Family==0?.421f:Family==1?.427f:.513f;
 const int Frames=FMath::RoundToInt(Length*PursuitRate);
 Clip.Channels=1;
 Clip.Bytes.Reset(Frames*2);
 FRandomStream Grain(8861+131*Cue);
 float Deep=0,Body=0,Air=0,Drift=0,Phase=0,Bias=0;
 for(int I=0;I<Frames;++I){
  const float T=float(I)/PursuitRate,U=T/Length;
  const float Noise=Grain.FRandRange(-1.f,1.f);
  Deep+=.022f*(Noise-Deep);
  Body+=.094f*(Noise-Body);
  Air+=.457f*(Noise-Air);
  Drift+=.0012f*(Noise-Drift);
  const float Rustle=Body-Deep,Edge=Air-Body;
  auto Tap=[&](float At,float Hz,float Decay){
   const float Age=T-At;
   if(Age<=0)return 0.f;
   const float Angle=UE_TWO_PI*Hz*Age;
   const float Harmonic=S(Angle)+.47f*S(2.374f*Angle)+.23f*S(3.89f*Angle);
   return (Harmonic+.87f*Edge)*Ease(Age/.0017f)*FMath::Exp(-Age*Decay);
  };
  float Sample=0;
  if(Family==0){
   // A closing throat with a short breathy rasp, then a sharper expelled bark.
   const float Open=Ease(U*(Launch?11.f:3.4f))*Ease((1-U)*2.1f);
   const float Pitch=(Launch?193.f-94.f*U:84.f+29.f*U)+5*S(77*T)+169*Drift;
   Phase+=UE_TWO_PI*Pitch/PursuitRate;
   const float Fold=S(Phase+.46f*S(Phase*.51f)+.14f*Rustle);
   const float Pulse=tanhf(4.5f*(Fold-.29f))+.19f;
   const float Rasp=(2.5f*Rustle+.29f*Edge)*(.57f+.4f*Fold+.19f*S(Phase*.48f));
   Sample=(.38f*Pulse+.2f*S(Phase*.51f)+Rasp+Deep)*Open;
   if(Launch)Sample+=.5f*Tap(.016f,112,29)+.21f*Tap(.075f,409,58);
  }else if(!Launch&&Family==1){
   // Three uneven bone clicks over a blade scraping out of guard.
   const float Drag=Ease((T-.038f)/.16f)*Ease((.38f-T)/.24f);
   Sample=.47f*Tap(.009f,486,47)+.39f*Tap(.067f,773,65)+.49f*Tap(.212f,319,41);
   Sample+=Drag*(.48f*Edge+Rustle)*(.71f+.2f*S(146*T)+.13f*S(449*T))+.117f*Tap(.173f,1592,12);
  }else if(!Launch){
   // A leather strap draws up, followed by the low dish and brighter rim.
   Sample=(.4f*Edge+.98f*Rustle)*Ease(T/.052f)*Ease((.194f-T)/.113f);
   Sample+=.65f*Tap(.11f,138,19)+.26f*Tap(.118f,515,11)+.17f*Tap(.122f,1271,17);
   Sample+=.47f*Tap(.263f,174,24)+.11f*Tap(.268f,738,16);
  }else{
   const bool Iron=Family==2;
   const float Sweep=Ease(U*(Iron?9.f:4.f))*Ease((1-U)*1.74f);
   Sample=(Deep*2.4f+Rustle*(Iron?1.77f:2.2f)+Edge*(Iron?.29f:.88f))*Sweep;
   Sample+=Iron?.68f*Tap(.012f,98,24)+.24f*Tap(.084f,328,28):.14f*Tap(.022f,957,18);
  }
  Bias+=.003f*(Sample-Bias);
  const int16 PCM=FMath::RoundToInt(27400.f*tanhf(Sample-Bias)*Ease(T/.004f)*Ease((Length-T)/.021f));
  Clip.Bytes.Append(reinterpret_cast<const uint8*>(&PCM),sizeof(PCM));
 }
}
}

void FRoadGame::PreparePursuitSounds(){
 for(int I=0;I<int(UE_ARRAY_COUNT(PursuitIds));I++)BakePursuitCue(Samples.Add(PursuitIds[I]),I);
}
void FRoadGame::PursuitSound(const Road::Unit& E,int Stage){
 if(Proof||Video.Volume<=0||Voices.Num()>=24||(Stage!=2&&Stage!=3)||E.Dead()||!IsValid(E.Body))return;
 const int Family=E.Wolf()?0:E.Role==1?2:1;
 const bool Launch=Stage==3;
 const auto* Sample=Samples.Find(PursuitIds[2*Family+int(Launch)]);
 if(!Sample||Sample->Bytes.IsEmpty())return;
 const FVector Source=E.Feet()+Road::Up*(Family?110:58);
 if(FVector::DistSquared(Source,Host->Eye->GetActorLocation())>2200.*2200.)return;
 const float Seconds=float(Sample->Bytes.Num())/(2*PursuitRate);
 const float PitchScale=1.f+.051f*Road::S(Time*13.68f+float(E.Body->GetUniqueID()%231));
 const float Loudness=(Launch?.43f:.54f)*(Voices.Num()>14?.73f:1.f);
 auto* Wave=NewObject<USoundWaveProcedural>(Host);
 Wave->NumChannels=1;Wave->SetSampleRate(PursuitRate);Wave->Duration=Seconds;Wave->bLooping=false;
 Wave->QueueAudio(Sample->Bytes.GetData(),Sample->Bytes.Num());
 auto* Settings=NewObject<USoundAttenuation>(Host);
 auto& Range=Settings->Attenuation;
 Range.bSpatialize=true;Range.bAttenuate=true;
 Range.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
 Range.AttenuationShape=EAttenuationShape::Sphere;
 Range.AttenuationShapeExtents=FVector(535,0,0);Range.FalloffDistance=1665.f;
 if(auto* AC=UGameplayStatics::SpawnSoundAtLocation(Host,Wave,Source,FRotator::ZeroRotator,Loudness*Video.Volume*.01f,PitchScale,0,Settings))
  Voices.Add({AC,Seconds/PitchScale+.14f,Loudness,false});
}
