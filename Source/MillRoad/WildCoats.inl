// Included by Valley.cpp while the original rig triangles are resident.
// Keep the same pivot points and animation rig. Cache six alternate coats
// per species at load so travel only swaps a handful of shared mesh pointers.
if(Key/32>=64&&Key/32<=67){
 const int Species=Key/32-64,Joint=Key%32;
 struct FCoat{uint32 Low,Middle,High,Tip;};
 constexpr FCoat Coats[][4]={
  // Stag, bear, songbird and crab. Eye masks and pale belly marks survive.
  {{0x572337,0xa33423,0xd65b29,0xf69b46},{0x462233,0x7a3a2d,0xb7562d,0xe69845},{0x432337,0xef6327,0xffc66b,0xfef09b},{0x773047,0xad3539,0xe66e42,0xffb552}},
  {{0x885233,0xc59559,0xeac27b,0xffdfa4},{0x602e37,0x96593b,0xc6884d,0xefbc74},{0x3e346b,0x5c6cba,0x9dbffa,0xffbf22},{0xaf6029,0xea9932,0xfbd056,0xffeb97}},
  {{0x53617e,0x8fa4bb,0xd6e0eb,0xf6ffff},{0x50688a,0x9fb3cf,0xe6edf6,0xfcf3d7},{0x232f5b,0x338dc3,0xf8ffff,0xf9942f},{0x36417b,0x4984ba,0x9fdcff,0xd8faff}},
  {{0x4f3128,0x895630,0xb88e41,0xd1ca58},{0x392e32,0x594636,0x73673e,0xe6b565},{0x263445,0x13a984,0x75ffe5,0xfd517d},{0x143956,0x267869,0x86c547,0xe9ec71}},
  {{0x322242,0x5d517d,0x9384ac,0xb3c6ff},{0x1b182a,0x302b47,0x4b4567,0xa088a4},{0x422865,0xb5a5dc,0xfaf5ff,0x6eede5},{0x323062,0x7051a3,0xcd83d8,0x95fff4}},
  {{0x31222d,0x54454a,0x85584c,0xe9883b},{0x211f27,0x393038,0x554346,0xbf6436},{0x242436,0x4b4146,0xe34a28,0xffba24},{0x2e2538,0x52424a,0xd93e24,0xff9a21}}
 };
 for(int CoatIndex=0;CoatIndex<6;++CoatIndex){
  const auto& Tone=Coats[CoatIndex][Species];
  TArray<FPaintTriangle> Skin=FacesIn;
  for(auto& Tri:Skin){
   uint32 Tint=(uint32(Tri.R)<<16)|(uint32(Tri.G)<<8)|Tri.B;
   switch(Tint){
    case 0x643431:case 0x422431:case 0x233969:case 0x8c3137: Tint=Tone.Low;break;
    case 0xbc6338:case 0x974632:case 0x5f312b:case 0x278e9b:case 0xd64526: Tint=Tone.Middle;break;
    case 0xd78641:case 0x824633:case 0x955236:case 0x56ccde:case 0xf67928: Tint=Tone.High;break;
    case 0xf4b669:case 0xc47c46:case 0xb46f49:case 0xffaa43:case 0xff994b: Tint=Tone.Tip;break;
   }
   Tri.R=uint8(Tint>>16);Tri.G=uint8(Tint>>8);Tri.B=uint8(Tint);
   // Serialized field vertices use lateral, forward, up in metres.
   constexpr float Spread[]={1.12f,.72f,1.39f,.87f,1.21f,1.04f};
   constexpr float Height[]={1.09f,1.27f,1.12f,.88f,1.33f,1.18f};
   for(int Corner=0;Corner<3;++Corner){
    float* P=Tri.V+3*Corner;
    if(Species==0&&Joint==2&&P[2]>1.58f){
     const float Branch=P[2]-1.58f;
     P[0]*=1+(Spread[CoatIndex]-1)*Branch*3;
     P[2]+=Branch*(Height[CoatIndex]-1);
    }else if(Species==1&&Joint==1&&P[2]>1.05f){
     P[2]+=(P[2]-1.05f)*(Spread[CoatIndex]-1);
    }else if(Species==2&&Joint==4&&P[1]<-.10f){
     P[1]+=(P[1]+.10f)*(Height[CoatIndex]-1)*1.7f;
    }else if(Species==3&&Joint==0&&FMath::Abs(P[0])>.26f){
     P[2]+=FMath::Max(0.f,P[2]-.23f)*(Height[CoatIndex]-1)*2;
    }
   }
  }
  Parts.Add((110+CoatIndex*4+Species)*32+Joint,Stamp(Skin,Enamel,true));
 }
}
