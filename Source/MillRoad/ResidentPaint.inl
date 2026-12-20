// These are the six articulated heads from copperwild.py. Each town has
// its own textiles and a different mix of hair colours. Dye only the named
// swatches. Skin, blush, lips and eye whites keep the artist's colours.
if(Key/32==71&&Key%32<6){
 struct FResidentDye {uint32 Cloth,Shade,Accent,Metal,Iris;int Locks[6];};
 constexpr FResidentDye TownDyes[]={
  {0x913547,0x552634,0xf09d44,0xffce77,0x548043,{2,0,4,1,5,3}}, // Apple peel and russet
  {0x157a81,0x153d51,0xf4ac44,0xffe7ad,0x936224,{0,5,1,3,2,4}}, // Verdigris and brass
  {0x425d94,0x232c50,0x96dded,0xd7f3ff,0x397599,{3,4,0,5,1,2}}, // Frosted wool
  {0x398161,0x174942,0xf7cf61,0xffed98,0x60934b,{1,2,3,4,0,5}}, // Fern and pollen
  {0x71438f,0x332348,0x56ccc3,0xb3eff2,0x6963a4,{4,3,5,0,6,1}}, // Violet glass
  {0xb23f35,0x4d2029,0xff9352,0xf6c88f,0xb75d32,{5,1,6,2,3,0}}  // Coal and red ochre
 };
 constexpr uint32 HairShades[][2]={
  {0x261e2a,0x503948}, // Black cherry
  {0x723325,0xbf5a2f}, // Auburn
  {0x6b492f,0xde9d59}, // Honey
  {0x795738,0xf0cd8b}, // Flax
  {0x717184,0xdfe4ef}, // Silver
  {0x373245,0x766372}, // Smoky plum
  {0x3c2427,0x844036}  // Chestnut
 };
 const int HeadIndex=Key%32;
 for(int Ward=0;Ward<int(UE_ARRAY_COUNT(TownDyes));++Ward){
  const auto& Dye=TownDyes[Ward];
  const auto& Hair=HairShades[Dye.Locks[HeadIndex]];
  TArray<FPaintTriangle> PortraitFaces=FacesIn;
  for(auto& Tri:PortraitFaces){
   uint32 RGBValue=(uint32(Tri.R)<<16)|(uint32(Tri.G)<<8)|Tri.B;
   switch(RGBValue){
    case 0x562c36:case 0x291d29:case 0x94452e:case 0x462033:case 0x65617d:case 0x464251:
     RGBValue=Hair[0];break;
    case 0x893932:case 0x532b2c:case 0xdb7432:case 0x7f3527:case 0xcdc4ce:case 0x9c9892:
     RGBValue=Hair[1];break;
    case 0xb5532a:RGBValue=((Hair[0]&0xfefefe)>>1)+((Hair[1]&0xfefefe)>>1);break;
    case 0x16777f:case 0x854925:case 0x4d7d42:case 0x6f412d:case 0x415c8a:case 0x566774:
     RGBValue=Dye.Iris;break;
    case 0x234963:case 0xbb3831:case 0xecb857:case 0x5a9763:
     RGBValue=Dye.Cloth;break;
    case 0x17273a:case 0x173450:case 0xa55035:
     RGBValue=Dye.Shade;break;
    case 0xa53437:case 0x29868e:case 0xc35838:case 0x8e4da6:case 0xffdfaa:
     RGBValue=Dye.Accent;break;
    case 0xffce63:case 0xa86929:case 0xffd77b:case 0xde9c42:case 0xffd46d:
     RGBValue=Dye.Metal;break;
   }
   Tri.R=uint8(RGBValue>>16);Tri.G=uint8(RGBValue>>8);Tri.B=uint8(RGBValue);
  }
  Parts.Add((170+Ward)*32+HeadIndex,Stamp(PortraitFaces,Enamel,true));
 }
}
