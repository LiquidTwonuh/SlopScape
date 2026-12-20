// Included by the rig reader. Stamp six pairs of small meshes once from the
// trout's painted facets. The shared eye and tail pivots stay in place.
if(Key/32==68){
 struct FFishPaint {
  uint32 Back,Side,Flash,Belly,Tip;
  float Depth,Sail,Fork,Length;
 };
 constexpr FFishPaint Coast[]={
  {0x812a38,0xe9593e,0xffcb52,0xffebbd,0xff9d37, 1.15f,1.15f,1.13f,1.f},  // Emberwood • apple char
  {0x52406a,0xf4a83f,0x573359,0xffedab,0xf86617, 1.29f,1.8f,.8f,.88f},   // Sunscar • sun sail
  {0x1e3c74,0x64beff,0xf9fffe,0xc8ecff,0x83f9ff,.83f,.65f,1.65f,1.22f}, // Rimewatch • blue lancet
  {0x105b50,0x34d99c,0xffdd47,0xeaffc6,0xf6af42,1.3f,1.3f,1.f,.92f},   // Verdant • lily bream
  {0x3f266e,0xb789ff,0x83fff1,0xffcafa,0xf391ed,.96f,1.22f,1.75f,1.26f},// Nightglass • ribbonfin
  {0x241f31,0xbe3328,0xff9a16,0xffdb82,0xff5321,1.18f,1.62f,1.48f,1.24f}// Cinder • furnace jack
 };
 for(int Water=0;Water<int(UE_ARRAY_COUNT(Coast));++Water){
  const auto& Dye=Coast[Water];
  TArray<FPaintTriangle> Painted=FacesIn;
  for(auto& Face:Painted){
   const uint32 Tone=(uint32(Face.R)<<16)|(uint32(Face.G)<<8)|Face.B;
   uint32 Hue=Tone;
   switch(Tone){
    case 0x166582: Hue=Dye.Back;break;
    case 0x54bdca:case 0x45cdd9: Hue=Dye.Side;break;
    case 0xffc151: Hue=Dye.Flash;break;
    case 0xc5f8ef: Hue=Dye.Belly;break;
    case 0x2289af:case 0xec812d:case 0xf68a35:case 0xff952e: Hue=Dye.Tip;break;
   }
   Face.R=uint8(Hue>>16);Face.G=uint8(Hue>>8);Face.B=uint8(Hue);
   // In the field file coordinates are lateral, forward and up in metres.
   // Grow the dorsal sail from its base, and fork the tail beyond the joint.
   for(int Vertex=0;Vertex<9;Vertex+=3){
    float& Fwd=Face.V[Vertex+1];
    float& Z=Face.V[Vertex+2];
    if(Tone==0xff952e){
     Fwd=-.21f+(Fwd+.21f)*Dye.Length;
     Z*=Dye.Fork;
    }else if(Key%32==0){
     if(Tone==0x2289af)Z=.09f+(Z-.09f)*Dye.Sail;
     Z*=Dye.Depth;
    }
   }
  }
  Parts.Add((140+Water)*32+Key%32,Stamp(Painted,Enamel,true));
 }
}
