// Retain common timber and lashing material. Regional companies use a
// local quarry stone, dyed sailcloth, striped awnings and their own flags.
if(Key/32==69||Key/32==70){
 struct FFortDye{uint32 Cloth,Shadow,Trim,Canvas,Roof,Tile,Stone;float Pitch;};
 constexpr FFortDye GuildColors[]={
  {0xc33e23,0x8b2633,0xf69737,0xffdf9e,0x3e5550,0x618556,0x9e6552,.93f},
  {0x227c8c,0x204967,0xffc449,0xffedbf,0xab5033,0xda7041,0xd99862,.77f},
  {0x3f71c9,0x213861,0x9fe4fa,0xf1faff,0x486180,0x94bedb,0x788ba5,1.53f},
  {0x1c8863,0x164e51,0xffc750,0xf4e497,0x27726d,0x50945a,0x687c65,1.19f},
  {0x8940bf,0x482369,0x94eced,0xe3dafa,0x32235d,0x574784,0x5e5882,1.71f},
  {0xea461e,0x852330,0xffc85e,0xc68153,0x372e42,0x614450,0x493e4a,1.09f}
 };
 for(int District=0;District<int(UE_ARRAY_COUNT(GuildColors));++District){
  const auto& Dye=GuildColors[District];
  TArray<FPaintTriangle> CampFaces=FacesIn;
  for(auto& Tri:CampFaces){
   uint32 Tint=(uint32(Tri.R)<<16)|(uint32(Tri.G)<<8)|Tri.B;
   int Shade=100;
   switch(Tint){
    case 0xa55035:case 0xbb3831:Tint=Dye.Cloth;break;
    case 0x902438:Tint=Dye.Shadow;break;
    case 0xdaa057:case 0xda8547:Tint=Dye.Trim;break;
    case 0xf9d98c:Tint=Key==69*32+3?Dye.Canvas:Dye.Trim;break;
    case 0x285067:Tint=Dye.Roof;break;
    case 0x336781:Tint=Dye.Tile;break;
    case 0x736876:Tint=Dye.Stone;break;
    case 0x665b69:Tint=Dye.Stone;Shade=88;break;
    case 0x887a7a:Tint=Dye.Stone;Shade=113;break;
    case 0x615565:Tint=Dye.Stone;Shade=80;break;
   }
   Tri.R=uint8((Tint>>16)*Shade/100);Tri.G=uint8(((Tint>>8)&255)*Shade/100);Tri.B=uint8((Tint&255)*Shade/100);
   // Roof courses and the flagstaff share the same ridge transform.
   if(Key==69*32)for(int K=2;K<9;K+=3){
    float& Z=Tri.V[K];
    if(Z>5.7f)Z+=FMath::Min(1.6f,Z-5.7f)*(Dye.Pitch-1);
   }
  }
  Parts.Add((150+District*2+(Key/32-69))*32+Key%32,Stamp(CampFaces,Enamel,true));
 }
}
