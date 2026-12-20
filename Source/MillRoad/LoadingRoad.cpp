#include "LoadingRoad.h"
#include "RoadLog.h"
#include "MoviePlayer.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

namespace {
// The movie player's paint pass runs on the Slate loading thread while the
// game thread is busy. No world, actors, textures or game font objects here.
class SCopperhillSeal final : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SCopperhillSeal) {}
 SLATE_END_ARGS()

 void Construct(const FArguments&){
  Started=FPlatformTime::Seconds();
  ForceVolatile(true);
  const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
  FSlateFontInfo Display=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),48);
#if PLATFORM_WINDOWS
  const FString Path=FPlatformMisc::GetEnvironmentVariable(TEXT("WINDIR"))/TEXT("Fonts/georgiab.ttf");
  if(IFileManager::Get().FileExists(*Path)){
   const TSharedPtr<const FCompositeFont> Face=MakeShared<FCompositeFont>(
    FName(TEXT("Regular")),Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
   Display=FSlateFontInfo(Face,46);
  }
#endif
  auto Legend=[&](const TCHAR* Word,const FSlateFontInfo& Font,float Y,FLinearColor Ink){
   const auto Size=Measure->Measure(FString(Word),Font);
   Lettering.Add(FInscription{Word,Font,FVector2f(Size),Y,Ink});
  };
  Legend(TEXT("T H E    R O A D    T O"),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12),463,Gold);
  Legend(TEXT("Copperhill"),Display,521,FLinearColor(1,.877f,.636f));
  Legend(TEXT("Meet Rook near the waystone for your first Slayer contract."),
   FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),17),632,FLinearColor(.73f,.77f,.70f));
  Legend(TEXT("L O A D I N G"),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12),762,Gold);
 }

private:
 struct FInscription {
  FString Text;
  FSlateFontInfo Font;
  FVector2f Extent;
  float Y;
  FLinearColor Ink;
 };
 TArray<FInscription> Lettering;
 const FLinearColor Gold{.95f,.564f,.18f};
 double Started=0;
 mutable bool Painted=false;
 FVector2D ComputeDesiredSize(float) const override {return FVector2D(1440,850);}

 int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
               FSlateWindowElementList& Out,int32 Z,const FWidgetStyle&,bool) const override {
  using Point=FVector2f;
  using Color=FLinearColor;
  using Draw=FSlateDrawElement;
  constexpr auto FX=ESlateDrawEffect::None;
  const Point Screen(Geo.GetLocalSize());
  const float Fit=FMath::Min(Screen.X/1440,Screen.Y/850);
  if(Fit<=0)return Z;
  if(!Painted){
   Painted=true;
   ROAD_LOG(Display,TEXT("ROAD loading painted %.0fx%.0f"),Screen.X,Screen.Y);
  }
  const float Time=float(FPlatformTime::Seconds()-Started);
  const float H=Screen.Y;
  const Color Brass(.39f,.195f,.062f),Mist(.089f,.224f,.23f),Light(1,.81f,.44f);
  Draw::MakeGradient(Out,Z,Geo.ToPaintGeometry(),{
   FSlateGradientStop(Point(0,0),Color(.002f,.005f,.009f)),
   FSlateGradientStop(Point(0,H*.38f),Color(.014f,.047f,.059f)),
   FSlateGradientStop(Point(0,H*.76f),Color(.004f,.013f,.020f)),
   FSlateGradientStop(Point(0,H),Color(.002f,.005f,.008f))},Orient_Horizontal);
  const Point Base=Screen*.5f-Point(0,425)*Fit;
  const auto Paper=Geo.ToPaintGeometry(Point(1440,850),FSlateLayoutTransform(Fit,Base-Point(720,0)*Fit));
  auto Stroke=[&](TArray<Point> Points,Color Ink,float Size=1.25f){
   for(auto& P:Points)P.X+=720;
   Draw::MakeLines(Out,Z+1,Paper,MoveTemp(Points),FX,Ink,true,Size);
  };
  auto Gem=[&](float X,float Y,float R,Color Ink){
   Stroke({{X-R,Y},{X,Y-R},{X+R,Y},{X,Y+R},{X-R,Y}},Ink,1.7f);
  };
  const Point Center(0,291);
  auto Axis=[](float Radians){return Point(FMath::Cos(Radians),FMath::Sin(Radians));};
  auto Arc=[&](float Radius,float From,float To,Color Ink){
   TArray<Point> Path;
   for(int I=0;I<=92;I++)Path.Add(Center+Axis(FMath::Lerp(From,To,I/92.f))*Radius);
   Stroke(MoveTemp(Path),Ink);
  };
  Arc(122,-PI,PI,Brass);
  Arc(128,-PI+.13f,-.13f,Gold);
  Arc(128,.13f,PI-.13f,Mist);
  Gem(0,153,7,Gold);
  for(int I=0;I<48;I++){
   Point D=Axis(I*(PI/24));
   Stroke({Center+D*112,Center+D*(I%4?116.f:121.f)},I%4?Mist:Gold);
  }
  // Rosette with a revolving set of four slatted mill sails.
  for(int I=0;I<4;I++){
   const Point D=Axis(I*(PI/2)-.98f+.58f*Time),Side(-D.Y,D.X);
   auto Along=[&](float L,float W=0.f){return Center+D*L+Side*W;};
   Stroke({Along(10),Along(99)},Light,3);
   Stroke({Along(31),Along(32,11),Along(90,23),Along(98,1)},Gold,2);
   for(int Slat=0;Slat<8;Slat++)
    Stroke({Along(36+7.4f*Slat,1),Along(36+7.4f*Slat,11+1.46f*Slat)},Brass,2);
  }
  Arc(10,0,2*PI,Gold);
  Gem(0,291,5,Light);
  for(int Sgn:{-1,1}){
   const float Sign=float(Sgn);
   Gem(Sign*134,291,6,Gold);
   Stroke({{Sign*144,291},{Sign*394,291}},Brass);
   Stroke({{Sign*158,284},{Sign*302,284}},Mist);
   Gem(Sign*407,291,3,Gold);
   Stroke({{Sign*13,586},{Sign*186,586}},Brass);
   for(int I=0;I<24;I++){
    const float Phase=FMath::Frac(100.f+I*.61803f+Time*(.061f+.004f*(I%7)));
    const float X=Sign*(175+((I*137)%432)+21*FMath::Sin(Phase*5+I));
    const float Y=435-Phase*263;
    Color Mote=I%3?Gold:Light;
    Mote.A=.78f*FMath::Square(FMath::Sin(Phase*PI));
    Stroke({{X-1,Y+1},{X+1,Y-1}},Mote,1+I%3);
   }
   for(int I=0;I<3;I++){
    const float Bright=.54f+.43f*FMath::Sin(Time*3.4f-I*.94f);
    Gem(Sign*(77+18*I),762,3.5f,Gold*Bright);
   }
  }
  Gem(0,586,7,Gold);
  for(const auto& Inscription:Lettering){
   const Point Pos=Base+(Point(0,Inscription.Y)-Inscription.Extent*.5f)*Fit;
   Draw::MakeText(Out,Z+2,Geo.ToPaintGeometry(Inscription.Extent,FSlateLayoutTransform(Fit,Pos)),
    Inscription.Text,Inscription.Font,FX,Inscription.Ink);
  }
  return Z+2;
 }
};
}

FLoadingRoad::FLoadingRoad(){
 if(FParse::Param(FCommandLine::Get(),TEXT("RoadProof"))||!IsMoviePlayerEnabled()||!FSlateApplication::IsInitialized())return;
 auto* Movie=GetMoviePlayer();
 if(!Movie||!Movie->IsInitialized()||Movie->IsMovieCurrentlyPlaying()||Movie->LoadingScreenIsPrepared())return;
 FLoadingScreenAttributes Show;
 Show.bMoviesAreSkippable=false;
 Show.WidgetLoadingScreen=SNew(SCopperhillSeal);
 Movie->SetupLoadingScreen(Show);
 if(Movie->PlayMovie()){
  Player=Movie;
  ROAD_LOG(Display,TEXT("ROAD loading Copperhill"));
 }
}
FLoadingRoad::~FLoadingRoad(){
 if(Player&&Player->IsMovieCurrentlyPlaying()){
  Player->WaitForMovieToFinish(false);
  ROAD_LOG(Display,TEXT("ROAD loading complete"));
 }
}
