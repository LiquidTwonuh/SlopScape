#include "Road.h"
#include "Engine/Texture2D.h"
#include "RHI.h"

namespace {
using RGB=FVector3f; // display-space channels, 0..255
constexpr int Side=128,Stride=Side*2;
constexpr float Radius=57.4f;
float UnitRange(float Value){return FMath::Clamp(Value,0.f,1.f);}
float Ramp(float A,float B,float Value){
 const float T=UnitRange((Value-A)/(B-A));
 return T*T*(3-2*T);
}
float Square(float X){return X*X;}
float Coord(int N){return (N+.5f)*(2.f/Side)-1.f;}

// Fixed curved glass. Cache the two softbox reflections, glancing rim,
// contact shadow and refraction once for the pair, independent of fill.
struct GlassSample {
 float X,Y,R,Shade,Caption,Foot,Glint,Alpha;
};
struct GlassTable {
 GlassSample Lens[Side*Side];
 GlassTable(){
  for(int V=0;V<Side;V++)for(int U=0;U<Side;U++){
   const float X=Coord(U),Y=Coord(V);
   GlassSample& L=Lens[V*Side+U];
   const float R=FMath::Sqrt(X*X+Y*Y);
   L.Alpha=UnitRange((1.f-R)*Side*.5f+.5f);
   if(!L.Alpha)continue;
   const float Bend=1+.13f*R*R*R*R;
   L.X=X*Bend;L.Y=Y*Bend;L.R=R;
   L.Shade=(.84f+.16f*Y)*(1.f-.67f*Ramp(.79f,1.f,R));
   L.Caption=1-.52f*Ramp(.75f,.20f,Square(X)+2.4f*Square(Y-.05f));
   const float SideLight=.77f*X+.64f*Y,Across=.77f*Y-.64f*X;
   const float Bow=R+.05f*Across;
   auto Line=[](float D,float Spread){return 1.f/(1.f+Square(D/Spread));};
   const float Key=Ramp(-.54f,-.83f,SideLight);
   const float Lower=Ramp(.35f,.93f,SideLight);
   L.Foot=Line(R-.835f,.072f)*(.28f+.72f*Ramp(-.3f,.8f,Y))+.38f*Lower*Line(R-.91f,.038f);
   const float Reflection=Key*Ramp(.47f,.30f,FMath::Abs(Across+.13f));
   const float Window=Ramp(.675f,.76f,Bow)*Ramp(.864f,.827f,Bow);
   const float Glaze=Ramp(-.20f,-.99f,Y)*Ramp(1.f,.89f,R);
   L.Glint=.18f*Glaze+(.20f+.48f*Ramp(-.38f,.28f,Across))*Reflection*Window+
     .76f*Key*Line(Bow-.853f,.014f)+.70f*Line(R-.949f,.010f)*(.05f+.83f*Key+.69f*Lower)+
     .50f*Lower*Line(R-.894f,.016f)+.85f/(1.f+Square((X+.42f)/.042f)+Square((Y+.62f)/.04f));
  }
 }
};

// A smooth union lets globules stretch away from the pool, briefly join
// each other, and sink on the cooler sides. The gradient lights the wax.
struct Globule {
 float X,Y,Stretch,Radius2,HalfInv;
 Globule(float InX,float InY,float Size,float Tall):X(InX),Y(InY),Stretch(1.f/(Tall*Tall)),Radius2(Size*Size),HalfInv(.5f/Size){}
};
void DrawLiquid(FColor* Out,float T,float Fill,float Drink,bool Blue){
 const float Phase=T*(Blue?.79f:.91f)+(Blue?3.3f:0.f);
 const float Dir=Blue?-1.f:1.f;
 const float Root=1.f-2.f*Fill;
 const float Swell=UnitRange(14.f*FMath::Min(Fill,1-Fill));
 const float Pulse=FMath::Max(Drink,UnitRange((.29f-Fill)*9.f)*(.53f+.37f*FMath::Sin(T*5.5f)));
 const RGB Deep=Blue?RGB(2,12,66):RGB(72,3,19);
 const RGB Mid=Blue?RGB(7,66,200):RGB(188,8,28);
 const RGB Hot=Blue?RGB(34,168,255):RGB(255,65,19);
 const RGB Fire=Blue?RGB(133,235,255):RGB(255,172,62);
 const RGB Pearl(247,250,255);
 const Globule Blobs[]={
  {-.19f*Dir+.14f*FMath::Sin(Phase*.68f),.99f+.08f*FMath::Cos(Phase),.66f,.62f},
  {(.54f+.16f*FMath::Cos(Phase*.68f))*Dir,.78f*FMath::Sin(Phase+.5f),.247f,1.18f+.26f*FMath::Cos(Phase*2.f)},
  {-.58f*Dir+.12f*FMath::Cos(Phase),.85f*FMath::Cos(Phase*.84f+2.05f),.19f,1.23f},
  {(.11f+.26f*FMath::Sin(Phase*.61f))*Dir,-.34f+.59f*FMath::Cos(Phase*.79f+1.f),.225f,1.1f+.15f*FMath::Sin(Phase*2.f)},
  {-.42f*Dir+.16f*FMath::Sin(Phase*.74f),.76f*FMath::Sin(Phase*1.23f-1.f),.12f,1.12f},
  {.68f*Dir+.11f*FMath::Sin(Phase),.70f*FMath::Sin(Phase*1.38f+3.8f),.10f,1.22f},
  {-.18f*Dir+.12f*FMath::Cos(Phase*1.1f),.65f+.35f*FMath::Sin(Phase*1.16f),.20f,1.31f}
 };
 float Level[Side];
 for(int U=0;U<Side;U++){
  const float X=Coord(U);
  Level[U]=Root+Swell*((.026f+.042f*Drink)*FMath::Sin(X*4.f-Phase*1.7f)+
             .014f*FMath::Cos(X*6.f+Phase)-.053f*Square(X*X));
 }
 static const GlassTable Table;
 for(int V=0;V<Side;V++)for(int U=0;U<Side;U++){
  const GlassSample& L=Table.Lens[V*Side+U];
  FColor& Pixel=Out[V*Stride+U];
  if(L.Alpha<=0){Pixel=FColor::Transparent;continue;}
  const float Depth=Coord(V)-Level[U],X=L.X,Y=L.Y;
  const float Wet=Fill<=0?0.f:Fill>=1?1.f:Ramp(-.009f,.009f,Depth);
  RGB Light=RGB(9,10,17)+RGB(15,18,23)*(1.f-L.R);
  if(Wet>0){
   float Distance=5.f,NX=0,NY=0;
   for(const auto& B:Blobs){
    const float DX=X-B.X,DY=Y-B.Y;
    const float D=(DX*DX+DY*DY*B.Stretch-B.Radius2)*B.HalfInv;
    const float H=UnitRange(.5f+(Distance-D)*3.35f);
    Distance+=(D-Distance)*H-.14925f*H*(1.f-H);
    NX+=(2*DX*B.HalfInv-NX)*H;
    NY+=(2*DY*B.Stretch*B.HalfInv-NY)*H;
   }
   const float Wax=Ramp(.022f,-.026f,Distance);
   const float Halo=1.f/(1.f+Square(Distance*5.f));
   const float Edge=1.f/(1.f+Square((Distance+.018f)*39.f));
   const float Normal=UnitRange(.5f-.34f*NX-.32f*NY);
   RGB Fluid=Deep+(Mid-Deep)*UnitRange(.54f+.25f*Y+.54f*Halo);
   Fluid+=(Hot-Fluid)*(.12f*Halo+Wax*(.45f+.4f*Normal));
   Fluid+=(Fire-Fluid)*(Edge*(.26f+.58f*Normal)+.15f*Wax*Normal);
   Fluid+=Hot*(.76f*L.Foot+.19f*Pulse);
   // Narrow reflective meniscus follows the true resource level.
   const float Lip=Swell/(1.f+Square((Depth-.012f)*78.f));
   Fluid+=(Fire-Fluid)*(.86f*Lip);
   Light+=(Fluid-Light)*Wet;
  }
  Light*=L.Shade*L.Caption;
  Light+=Hot*(L.Foot*(.09f+.26f*Pulse)*Wet);
  Light+=(Pearl-Light)*UnitRange(L.Glint);
  auto Byte=[](float A){return uint8(FMath::Clamp(A+.5f,0.f,255.f));};
  Pixel=FColor(Byte(Light.X),Byte(Light.Y),Byte(Light.Z),Byte(255.f*L.Alpha));
 }
}
}

void AMillHUD::DrawVesselLight(const FRoadGame& Game,float Scale,float Center,float Height,float Offset){
 const auto& HeroUnit=Game.Units[0];
 const float Health=Road::Sat(HeroUnit.HP/FMath::Max(1.f,HeroUnit.Max));
 const float Energy=Road::Sat(Game.Mana*.01f);
 const float Now=Game.Time;
 // Limit idle motion uploads. A resource change always gets a new frame.
 if(!VesselAtlas||Now<LastVesselTime||Now-LastVesselTime>=.032f||Health!=LastHealth||Energy!=LastMana){
  constexpr int Bytes=Stride*Side*sizeof(FColor);
  auto* Pixels=static_cast<FColor*>(FMemory::Malloc(Bytes));
  for(int I=0;I<2;++I){
   const float Drink=Road::Sat(1.f-(Now-Game.FlaskAt[I])*1.65f);
   DrawLiquid(Pixels+Side*I,Now,I?Energy:Health,Drink,I==1);
  }
  if(!VesselAtlas){
   VesselAtlas=UTexture2D::CreateTransient(Stride,Side,PF_B8G8R8A8,NAME_None,
     TConstArrayView64<uint8>(reinterpret_cast<uint8*>(Pixels),Bytes));
   FMemory::Free(Pixels);
   VesselAtlas->Filter=TF_Bilinear;VesselAtlas->NeverStream=true;
   VesselAtlas->SRGB=true;VesselAtlas->UpdateResource();
  }else{
   static const FUpdateTextureRegion2D Region(0,0,0,0,Stride,Side);
   VesselAtlas->UpdateTextureRegions(0,1,&Region,Stride*sizeof(FColor),sizeof(FColor),reinterpret_cast<uint8*>(Pixels),
    [](uint8* Buffer,const FUpdateTextureRegion2D*){FMemory::Free(Buffer);});
  }
  LastVesselTime=Now;LastHealth=Health;LastMana=Energy;
 }
 for(int I=0;I<2;++I)DrawTexture(VesselAtlas,(Center+(I?Offset:-Offset)-Radius)*Scale,(Height-Radius)*Scale,
   2*Radius*Scale,2*Radius*Scale,I*.5f,0,.5f,1);
}
