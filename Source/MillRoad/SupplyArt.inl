// The cargo order is shared by drops and pack cells. Build the small
// cut-paper illustrations once, independent of screen scale and rarity.
auto SupplyArt=[&](int Id,float Xcenter,float Ycenter,float HalfWidth,Col Accent){
 if(Id<0||Id>Road::Harvest::Silver)return;
 struct Sketchbook{TArray<FCanvasUVTri> Cells[Road::Harvest::Silver+1];};
 static const Sketchbook Art=[]{
  Sketchbook Book;
  int PageId=0;
  // Local coordinates cover 32x32. Each facet catches light from the
  // upper left so an item remains legible without a texture or tiny text.
  auto Paint=[&](uint32 RGB,std::initializer_list<FIntPoint> Outline){
   const Col Hue=Col::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
   auto Shade=[&](FIntPoint Pos){
    const float V0=1.16f-.009f*Pos.X-.011f*Pos.Y;
    return Col(Hue.R*V0,Hue.G*V0,Hue.B*V0,1);
   };
   const auto* Vert=Outline.begin();
   for(int J=2;J<int(Outline.size());++J){
    auto& Tri=Book.Cells[PageId].AddDefaulted_GetRef();
    Tri.V0_Pos=FVector2D(Vert[0]);Tri.V1_Pos=FVector2D(Vert[J-1]);Tri.V2_Pos=FVector2D(Vert[J]);
    Tri.V0_Color=Shade(Vert[0]);Tri.V1_Color=Shade(Vert[J-1]);Tri.V2_Color=Shade(Vert[J]);
   }
  };
  auto Oval=[&](uint32 RGB,int A,int B,int U,int D){
   const int J=(U*2+1)/3,L=(D*2+1)/3;
   Paint(RGB,{{A-U,B},{A-J,B-L},{A,B-D},{A+J,B-L},{A+U,B},{A+J,B+L},{A,B+D},{A-J,B+L}});
  };
  auto Spark=[&](int A,int B){
   Paint(0xfff9c6,{{A,B-4},{A+1,B},{A,B+4},{A-1,B}});
   Paint(0xffffff,{{A-3,B},{A,B-1},{A+3,B},{A,B+1}});
  };
  PageId=Road::Harvest::Logs;
  for(int J:{0,4}){
   const int U=J*2,D=J*3/2;
   Paint(0xb56937,{{3+U,15+D},{15+U,5+D},{20+U,6+D},{22+U,12+D},{10+U,23+D}});
   Paint(0xfbb453,{{4+U,15+D},{15+U,5+D},{19+U,6+D},{8+U,16+D}});
   Paint(0x703929,{{8+U,20+D},{22+U,9+D},{22+U,13+D},{10+U,23+D}});
   Oval(0x623320,8+U,18+D,6,6);Oval(0xffce80,8+U,18+D,5,5);
   Oval(0xaa6234,8+U,18+D,3,3);Oval(0xffce80,8+U,18+D,1,2);
  }
  PageId=Road::Harvest::Ore;
  Paint(0x737692,{{2,21},{7,12},{15,8},{26,12},{30,23},{22,27},{9,27}});
  Paint(0xb9b7ca,{{2,21},{7,12},{15,8},{17,19}});
  Paint(0x45445d,{{11,27},{17,19},{30,23},{22,27}});
  Paint(0xed772b,{{7,14},{11,4},{16,5},{17,13},{11,20}});
  Paint(0xffde7d,{{7,14},{11,4},{13,9},{11,20}});
  Paint(0xf69834,{{14,16},{20,6},{25,8},{22,20},{15,23}});
  Paint(0xffed96,{{14,16},{20,6},{21,12},{15,23}});
  Paint(0xf9bc56,{{20,22},{26,15},{29,19},{25,23}});Spark(24,7);
  PageId=Road::Harvest::Fish;
  Paint(0x4ad3d4,{{2,17},{11,20},{13,29},{5,26}});
  Paint(0x347bba,{{2,17},{7,23},{13,29},{4,27}});
  Paint(0x357cad,{{9,17},{7,9},{18,9},{21,14}});
  Paint(0x66d5ed,{{7,22},{10,14},{18,7},{28,5},{28,13},{21,21},{13,23}});
  Paint(0xfbeccb,{{8,23},{18,16},{28,10},{28,13},{21,21},{13,23}});
  Paint(0xea8557,{{12,20},{18,14},{23,15},{17,18}});
  Paint(0x1675a6,{{17,8},{27,5},{20,11},{10,15}});
  Oval(0xfff7d7,24,10,3,3);Oval(0x112139,24,10,2,2);
  PageId=Road::Harvest::Herbs;
  Paint(0xe2cc70,{{6,28},{22,9},{24,10},{9,29}});
  Paint(0x73c84b,{{12,23},{5,17},{4,6},{13,11},{15,18}});
  Paint(0xc8f873,{{4,6},{13,11},{15,18},{12,21}});
  Paint(0x41bb69,{{14,18},{16,8},{27,3},{26,11},{20,17}});
  Paint(0xcafb65,{{14,18},{16,8},{27,3}});
  Paint(0x64bb42,{{11,25},{18,19},{29,19},{24,25},{16,27}});
  Paint(0xd6ee61,{{11,25},{18,19},{29,19}});
  Paint(0xf89955,{{6,24},{8,21},{15,26},{12,28}});
  PageId=Road::Harvest::Hides;
  Paint(0xc57840,{{8,10},{15,6},{24,10},{23,24},{16,28},{8,22}});
  Paint(0xe9a65a,{{9,14},{3,8},{9,4},{16,8}});
  Paint(0xf2b969,{{15,8},{23,4},{29,8},{22,15}});
  Paint(0xbc6431,{{9,17},{16,24},{8,28},{3,24}});
  Paint(0xb66236,{{22,16},{29,24},{24,28},{16,24}});
  Paint(0x8e462b,{{10,12},{15,9},{22,12},{20,22},{15,25},{11,20}});
  Paint(0xcb7842,{{12,13},{16,11},{20,13},{18,20},{15,22}});
  Paint(0xf7c585,{{6,10},{9,6},{15,8},{9,8}});
  PageId=Road::Harvest::Coal;
  for(int J=0;J<3;++J){
   const int U=J==0?10:J==1?3:15,D=J==0?4:14;
   Paint(0x40455e,{{U,D+7},{U+4,D},{U+11,D+1},{U+15,D+9},{U+9,D+14},{U+2,D+12}});
   Paint(0xa0a8bf,{{U,D+7},{U+4,D},{U+11,D+1},{U+7,D+5}});
   Paint(0x222139,{{U+7,D+5},{U+11,D+1},{U+15,D+9},{U+9,D+14}});
   Paint(0x76839f,{{U,D+7},{U+3,D+8},{U+2,D+12}});
  }
  PageId=Road::Harvest::Meals;
  Paint(0xc0693d,{{3,16},{29,16},{25,24},{20,27},{12,27},{7,24}});
  Paint(0xffb76a,{{3,16},{29,16},{27,21},{6,21}});
  Oval(0xfaf0c8,16,15,14,6);Oval(0xf68c34,16,15,11,4);
  Oval(0xffcf6c,11,14,4,3);Oval(0xb84925,20,15,4,3);
  Paint(0x9adc49,{{14,15},{13,10},{19,12},{17,15}});
  for(int J:{11,19}){
   Paint(0xf3f6df,{{J+1,10},{J-2,7},{J,4},{J+2,2},{J,7}});
  }
  PageId=Road::Harvest::Relics;
  Paint(0xe9a438,{{4,12},{16,3},{28,12},{16,30}});
  Paint(0xffe59a,{{4,12},{16,3},{16,13}});
  Paint(0xa15927,{{16,13},{28,12},{16,30}});
  Paint(0x894ee8,{{8,13},{16,7},{24,13},{16,24}});
  Paint(0xf1ceff,{{8,13},{16,7},{16,14}});
  Paint(0xca7df6,{{8,13},{16,14},{16,24}});
  Spark(24,9);
  PageId=Road::Harvest::Ingots;
  for(int J:{0,7}){
   Paint(0xb87834,{{3+J,15+J},{5+J,10+J},{19+J,5+J},{22+J,11+J},{10+J,19+J}});
   Paint(0xffcc5e,{{3+J,15+J},{5+J,10+J},{10+J,12+J},{10+J,19+J}});
   Paint(0xffec9c,{{5+J,10+J},{15+J,4+J},{20+J,6+J},{10+J,12+J}});
   Paint(0xffb842,{{10+J,12+J},{20+J,6+J},{21+J,8+J},{10+J,14+J}});
  }
  Spark(24,12);
  PageId=Road::Harvest::Cord;
  Oval(0x86421d,16,24,11,5);Oval(0xffcf80,16,22,11,5);
  Paint(0x8b2a24,{{8,8},{24,8},{24,23},{16,26},{8,24}});
  for(int J:{0,5,10}){
   Paint(0xe57039,{{7,11+J},{24,7+J},{25,11+J},{8,15+J}});
   Paint(0xffb456,{{7,11+J},{24,7+J},{18,10+J},{8,13+J}});
  }
  Oval(0x8b4720,16,9,11,5);Oval(0xffdc94,16,7,11,5);Oval(0x7e3c21,16,7,4,2);
  Paint(0xff9f41,{{23,16},{29,20},{30,25},{27,26},{26,21}});
  Paint(0xffbe55,{{30,24},{27,29},{20,30},{21,28},{27,24}});
  PageId=Road::Harvest::GameMeat;
  Paint(0xe9ad79,{{3,17},{10,8},{24,6},{29,11},{27,21},{14,27},{6,25}});
  Paint(0xffedbc,{{3,16},{10,7},{24,5},{29,10},{24,19},{13,24},{5,22}});
  Paint(0xf2564b,{{5,16},{11,9},{23,7},{26,11},{23,17},{12,22},{6,20}});
  Paint(0xbc2f3c,{{10,20},{22,12},{23,17},{12,22}});
  Oval(0xffedbc,20,12,4,3);Oval(0xd48671,20,12,2,1);
  Paint(0xffac7e,{{10,15},{12,11},{17,9},{14,12}});
  PageId=Road::Harvest::CrabMeat;
  Paint(0xffefc9,{{4,25},{11,19},{17,24},{9,29}});
  Paint(0xff9152,{{4,25},{17,23},{9,29}});
  Paint(0xd93e2e,{{8,18},{11,11},{19,12},{25,17},{21,24},{13,25}});
  Paint(0xff7746,{{8,18},{11,11},{19,12},{17,20},{12,22}});
  Paint(0xff6e36,{{11,13},{13,7},{21,3},{28,4},{19,9},{18,15}});
  Paint(0xffcca1,{{12,11},{13,7},{21,3},{28,4},{18,6}});
  Paint(0xed5230,{{19,16},{26,10},{29,8},{27,16},{24,21}});
  Paint(0xffcda0,{{10,18},{13,14},{16,14},{13,16}});
  PageId=Road::Harvest::Feathers;
  Paint(0x78afcb,{{7,24},{12,10},{20,4},{28,3},{25,12},{19,19}});
  Paint(0xfdf9e7,{{7,24},{10,13},{16,7},{28,3}});
  Paint(0xddefff,{{8,25},{14,17},{21,19},{16,23}});
  Paint(0xfde490,{{4,28},{18,12},{26,5},{6,29}});
  Paint(0x405675,{{13,19},{23,14},{24,16}});
  PageId=Road::Harvest::Bones;
  Paint(0xced3d2,{{5,22},{21,5},{27,11},{11,27}});
  Paint(0xfff4d6,{{5,22},{21,5},{24,7},{8,25}});
  for(auto Joint:{FIntPoint(7,21),FIntPoint(12,25),FIntPoint(20,7),FIntPoint(25,11)}){
   Oval(0xd0b38d,Joint.X,Joint.Y,5,5);Oval(0xfff3cf,Joint.X,Joint.Y-1,5,4);
   Oval(0xffffff,Joint.X-1,Joint.Y-2,2,1);
  }
  PageId=Road::Harvest::Silver;
  for(int J:{0,6,12}){
   Oval(0x8192ac,16,24-J,12,5);Oval(0xe1ebf7,16,21-J,12,5);Oval(0xacbdd1,16,21-J,9,3);
  }
  Spark(22,7);
  return Book;
 }();
 const float Scale=HalfWidth*K/16.f;
 const FVector2D Anchor((Xcenter-HalfWidth)*K,(Ycenter-HalfWidth)*K);
 Box(Xcenter-HalfWidth,Ycenter-HalfWidth,HalfWidth*2,HalfWidth*2,Accent);
 Box(Xcenter-HalfWidth+1,Ycenter-HalfWidth+1,HalfWidth*2-2,HalfWidth*2-2,FMath::Lerp(Deep,Accent,.045f));
 FCanvasTriangleItem IconMesh(Art.Cells[Id],GWhiteTexture);
 IconMesh.BlendMode=SE_BLEND_Translucent;
 for(auto& Tri:IconMesh.TriangleList){
  Tri.V0_Pos=Anchor+Tri.V0_Pos*Scale;
  Tri.V1_Pos=Anchor+Tri.V1_Pos*Scale;
  Tri.V2_Pos=Anchor+Tri.V2_Pos*Scale;
 }
 H->Surface()->DrawItem(IconMesh);
};
