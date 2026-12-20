// Use the same light bands on every skill, baked once during the atlas upload.
// Keep a little of the original shading inside each band for small metal details.
{
 auto LoadRelic=[](const TCHAR* Path)->UTexture2D*{
  FImage ArtFile,Thumb;
  if(!FImageUtils::LoadImage(*(FPaths::ProjectContentDir()/Path),ArtFile))return nullptr;
  ArtFile.ResizeTo(Thumb,256,256,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
  return FImageUtils::CreateTexture2DFromImage(Thumb);
 };
 Host->StaffIcon=LoadRelic(TEXT("FieldArt/EmberStaff.png"));
 Host->AshIcon=LoadRelic(TEXT("FieldArt/AshBlade.png"));
}
if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicIcons"))){
 Host->SkillBooks.SetNum(8);
 const bool Painted=FParse::Param(FCommandLine::Get(),TEXT("PaintedIcons"));
 int LoadedBooks=0;
 for(int Book=0;Book<8;++Book){
  FImage SourceBook,Cells;
  const FString File=FString::Printf(TEXT("FieldArt/%s%d.png"),Painted&&Book!=7?TEXT("Skills"):TEXT("Ink"),Book);
  if(!FImageUtils::LoadImage(*(FPaths::ProjectContentDir()/File),SourceBook))continue;
  SourceBook.ResizeTo(Cells,800,Book==7?320:640,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
  auto Pixels=Cells.AsBGRA8();
  const int Width=Cells.SizeX;
  TArray<uint8> Luma;
  Luma.SetNumUninitialized(Width*Cells.SizeY);
  for(int I=0;I<Luma.Num();++I){
   const FColor& P=Pixels[I];
   Luma[I]=(54*P.R+183*P.G+19*P.B)>>8;
  }
  for(int Y=1;Y<Cells.SizeY-1;++Y)for(int X=1;X<Width-1;++X){
   const int I=Y*Width+X,Light=Luma[I];
   const int Nearby=(Luma[I-1]+Luma[I+1]+Luma[I-Width]+Luma[I+Width])/4;
   const int Smooth=(Light*2+Nearby)/3;
   const int Band=Smooth<33?12:Smooth<66?39:Smooth<105?72:Smooth<148?110:Smooth<188?160:Smooth<226?207:246;
   const int Lift=(Band-Light)*2/3+FMath::Clamp((Light-Nearby)/2,-18,9);
   auto Shade=[&](int Channel){return uint8(FMath::Clamp(Channel+(Light-Channel)/9+Lift,0,255));};
   FColor& P=Pixels[I];
   P=FColor(Shade(P.R),Shade(P.G),Shade(P.B),P.A);
  }
  Host->SkillBooks[Book]=FImageUtils::CreateTexture2DFromImage(Cells);
  if(Host->SkillBooks[Book])++LoadedBooks;
 }
 ROAD_LOG(Display,TEXT("ROAD skill books %d/8"),LoadedBooks);
}
