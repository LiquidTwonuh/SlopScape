#include "Road.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace Road;

namespace {
// The same depth-faded brushes as SpellFX. Translucency also writes the
// inverse-opacity channel used to composite the live inventory portrait.
enum class ERelicBrush {Glow=0,Glint=1,Mist=2,Fire=4,Glass=6};
struct FRelicPaint {
 V Eye;
 float Clock;
 TArray<V> Vertices;
 TArray<FVector2D> UV,Stamp;
 TArray<FColor> Dye;

 FRelicPaint(V Viewer,float Seconds):Eye(Viewer),Clock(Seconds){
  Vertices.Reserve(320);UV.Reserve(320);Stamp.Reserve(320);Dye.Reserve(320);
 }
 void Quad(V A,V B,V D,V E,FLinearColor Hue,float Opacity,ERelicBrush Kind,float Seed,float Y=1.f){
  Vertices.Append({A,B,D,E});
  UV.Append({{-1,-Y},{1,-Y},{1,Y},{-1,Y}});
  Hue.A=Sat(Opacity);
  const FColor Paint=Hue.ToFColor(false);
  for(int N=0;N<4;++N){
   Dye.Add(Paint);
   Stamp.Emplace(double(Kind),Seed);
  }
 }
 void Mark(ERelicBrush Kind,V Point,V Along,float HalfWidth,float HalfLength,FLinearColor Hue,float Alpha,float Seed=0.f){
  const V View=(Eye-Point).GetSafeNormal();
  V Side=(Along^View).GetSafeNormal();
  if(Side.IsNearlyZero())Side=(Right^View).GetSafeNormal();
  const V X=Side*HalfWidth,Y=(View^Side)*HalfLength;
  Quad(Point-X-Y,Point+X-Y,Point+X+Y,Point-X+Y,Hue,Alpha,Kind,Clock*3.3f+Seed);
 }
 // Ribbons sample just the center stripe of Glow. The shader feathers the
 // long edges. Adjacent segments share vertices to avoid cracks in curves.
 template<typename Path>
 void Ribbon(int Steps,float Width,FLinearColor Hue,float Alpha,Path At,float Taper=.1f){
  V Last=At(0.f),Side=V::ZeroVector;
  for(int N=1;N<=Steps;++N){
   const float T=float(N)/Steps;
   const V Here=At(T);
   const V Across=((Here-Last)^(Eye-Here)).GetSafeNormal();
   if(N==1)Side=Across*Width;
   const V EndSide=Across*(Width*(1-Taper*T));
   Quad(Last-Side,Last+Side,Here+EndSide,Here-EndSide,Hue,Alpha,ERelicBrush::Glow,0.f,.04f);
   Last=Here;Side=EndSide;
  }
 }
 void Upload(UProceduralMeshComponent* Layer)const{
  // Every primitive is one quad. Keep the index buffer between frames
  // when the weapon and detail level have the same number of vertices.
  const FProcMeshSection* Old=Layer->GetProcMeshSection(0);
  if(Old&&Old->ProcVertexBuffer.Num()==Vertices.Num()){
   Layer->UpdateMeshSection(0,Vertices,{},UV,Stamp,{},{},Dye,{});
   return;
  }
  TArray<int32> Indices;
  Indices.Reserve(Vertices.Num()*3/2);
  for(int N=0;N<Vertices.Num();N+=4)Indices.Append({N,N+1,N+2,N,N+2,N+3});
  Layer->CreateMeshSection(0,Vertices,Indices,{},UV,Stamp,{},{},Dye,{},false);
 }
};
}

void FRoadGame::WeaponGlow(const Road::Unit& Holder,FVector Viewer,float Seconds){
 const LegendInfo* Relic=Sheet.Kit[5].Legend();
 const bool Portrait=&Holder==&Mannequin;
 // Special weapons hide the original socket mesh. Use the visible child,
 // including its moving grip offset, in gameplay and in the live portrait.
 const USceneComponent* Source=Sheet.MonkStaff()?static_cast<const USceneComponent*>(Holder.MonkMesh):
  Sheet.AshBlade()?static_cast<const USceneComponent*>(Holder.AshMesh):
  Sheet.FrostBlade()?static_cast<const USceneComponent*>(Holder.FrostMesh):static_cast<const USceneComponent*>(Holder.Weapon);
 if(!Relic||!Source||!Source->IsVisible()||Holder.Dead()||
   (!Portrait&&(Flying||AtSea||Holder.Body->IsHidden()))){
  if(RelicLayer&&RelicLayer->GetNumSections())RelicLayer->ClearAllMeshSections();
  return;
 }
 const bool NewLayer=!RelicLayer;
 if(NewLayer){
  RelicLayer=NewObject<UProceduralMeshComponent>(Host);
  RelicLayer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  RelicLayer->SetCanEverAffectNavigation(false);
  RelicLayer->SetCastShadow(false);
  RelicLayer->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Spell.M_Spell")));
  Host->AddInstanceComponent(RelicLayer);
  RelicLayer->RegisterComponent();
 }
 // Fitting clears its ShowOnly list whenever equipment changes. The same
 // animated hands are borrowed while paused, then returned to gameplay.
 if(Portrait&&Host->MirrorCamera&&(DirtyPortrait||NewLayer))Host->MirrorCamera->ShowOnlyComponent(RelicLayer);
 FRelicPaint Paint(Viewer,Seconds);
 const bool Rich=Video.Effects>=2;
 const float T=Seconds,Pulse=.84f+.16f*S(3.4f*T);
 const FTransform World=Source->GetComponentTransform();
 const V X=World.GetUnitAxis(EAxis::X),Y=World.GetUnitAxis(EAxis::Y),Z=World.GetUnitAxis(EAxis::Z);
 auto Local=[&](double Across,double Depth,double Length){
  return World.TransformPosition(V(Depth,Across,Length));
 };
 // Keep the nearest effects from obscuring the view while zoomed.
 const float Opacity=Sat((V::Dist(Viewer,World.GetLocation())-58.)/120.);
 const float Power=Opacity*(Holder.Mode==Strike||Holder.Mode==Channel?.96f:.80f);
 const auto Ice=Ink("24bfff"),Moon=Ink("b2fdff"),Ember=Ink("ff4007"),Sun=Ink("ffbd32");
 const auto Glint=ERelicBrush::Glint,Glow=ERelicBrush::Glow;
 switch(Relic->Id){
#include "HeroRelicFX.inl"
 case LegendId::Landslide:{
  // Thin fissures along both cutting edges. The embers always rise in
  // world space, even with the blade resting over the shoulder.
  for(int Side:{-1,1}){
   Paint.Ribbon(13,4.f,Ember,Power,[&](float U){
    return Local(Side*(8.-U*4.+S(20*U)*.75),1.7*S(U*18+T*2),37+U*103);
   },.54f);
  }
  const int Count=Rich?13:7;
  for(int N=0;N<Count;++N){
   const float U=(N+.35f)/Count,Seed=N*2.4f;
   const V At=Local((N%2?1:-1)*(7.-U*4.),2*C(Seed),38+U*100);
   const V Plume=Up+Y*(.25*S(T*6+Seed))+Z*.32;
   Paint.Mark(ERelicBrush::Fire,At+Plume*6,Plume,7.2f,15+6*S(Seed+T*5),Ember,.77f*Power,Seed);
   const float Age=FMath::Frac(T*.95f+N*.618f);
   Paint.Mark(Glint,At+Plume*(13+Age*26)+X*S(Age*4+Seed)*5,Up,4,7,Sun,Power*S(PI*Age));
  }
  break;
 }
 case LegendId::Breakwater:{
  // A pair of shifting lightning leaders cross the steel and return to
  // the two guard tips. Matching wave crests wrap the shield's brow.
  for(int Side:{-1,1}){
   auto Leader=[&](float U){
    const float Twist=Side*(1-U)*17;
    return Local(Twist+Side*S(PI*U)*(3*S(U*55+T*11)+5*C(19*U-T*6)),
      5*C(10*U+T*5)*S(PI*U),18+U*79);
   };
   const int Count=Rich?22:13;
   Paint.Ribbon(Count,5.4f,Ice,.48f*Power,Leader,.62f);
   Paint.Ribbon(Count,1.9f,Moon,Power,Leader,.62f);
   Paint.Mark(Glint,Leader(0),Z,11,17,Moon,Power*Pulse);
   if(Holder.Off&&Holder.Off->IsVisible()){
    const FTransform Shield=Holder.Off->GetComponentTransform();
    Paint.Ribbon(11,3.2f,Ice,Power*Pulse,[&](float U){
     return Shield.TransformPosition(V(32-12*U,Side*36*U,1+35*U-12*S(PI*U)+1.6*C(U*13-T*5)));
    },.72f);
   }
  }
  break;
 }
 case LegendId::Fuse:{
  // The crystal sits in the open fork. Twin comets on opposite sides
  // of an inclined orbit carry the two elements of the detonation.
  const V Center=Local(0,0,87);
  Paint.Mark(Glow,Center,Z,25,33,Ice,.55f*Power);
  for(int Side:{-1,1}){
   const FLinearColor Hue=Side>0?Ice:Ember;
   auto Orbit=[&](float U){
    const float A=T*2.15f-U*2.53f;
    return Center+Side*(Y*C(A)*29.+X*S(A)*22.+Z*(S(A+.5f)*17.));
   };
   Paint.Ribbon(Rich?17:10,5.1f,Hue,Power,Orbit,.98f);
   const V OrbCenter=Orbit(0);
   Paint.Mark(Side>0?ERelicBrush::Glass:ERelicBrush::Fire,OrbCenter,Z,9,13,Hue,Power);
   Paint.Mark(Glint,OrbCenter,Z,13,21,Side>0?Moon:Sun,Power);
  }
  Paint.Mark(Glint,Local(0,0,109),Z,15*Pulse,23*Pulse,Moon,Power);
  break;
 }
 case LegendId::Knife:{
  // Mirror blades hover just beyond both curved edges. The gap widens
  // and closes with a slow breath rather than shaking with each pose.
  for(int Hand:{0,1}){
   const auto* Blade=Hand?Holder.Off:Holder.Weapon;
   if(!Blade||!Blade->IsVisible())continue;
   const FTransform HandFrame=Blade->GetComponentTransform();
   const auto Violet=Ink("9233ff");
   for(int N=0;N<2;++N){
    auto Crescent=[&](float U){
     const double Offset=5+(7+N*6+2*S(T*3.4f+Hand))*S(U*PI);
     return HandFrame.TransformPosition(V(N?2:-2,-Offset,14+U*(45+N*4)));
    };
    Paint.Ribbon(12,N?2.6f:4.5f,N?Ink("f086ff"):Violet,(N?.55f:1.f)*Power,Crescent,.93f);
    Paint.Mark(Glint,Crescent(FMath::Frac(.68f*T+N*.5f)),Up,8,11,Violet,.85f*Power);
   }
  }
  break;
 }
 case LegendId::Stormstring:{
  const auto Storm=Ink("9770ff");
  const float DrawPower=Sat(Holder.Charge);
  for(int Side:{-1,1}){
   // Follow the recurve from the grip to the same nock as Pose.cpp.
   auto Limb=[&](float U){
    const float Arc=U*U*(3-2*U);
    return Local(S(54*U-T*11)*3.7*S(PI*U),6-25*Arc+S(PI*U)*(10+4*C(U*33+T*7)),Side*(14+69*U));
   };
   Paint.Ribbon(Rich?19:12,3.6f+DrawPower,Storm,Power,Limb);
   Paint.Mark(Glint,Limb(1),Z,12,19,Moon,Power*Pulse);
   if(DrawPower>.05f&&Holder.Arrow&&Holder.Arrow->IsVisible()){
    const V Tip=Holder.Arrow->GetComponentTransform().TransformPosition(Up*83);
    auto ChargeArc=[&](float U){
     return FMath::Lerp(Limb(1),Tip,double(U))+Y*(S(PI*U)*5*C(U*52+T*17));
    };
    Paint.Ribbon(15,2.4f,Ice,Power*DrawPower,ChargeArc);
   }
  }
  break;
 }
 case LegendId::Bell:{
  // Broken brass halo and four traveling rays on the striking head.
  const V Center=Local(0,0,69);
  for(int N=0;N<4;++N){
   auto Ring=[&](float U){
    const float A=T*1.33f+N*PI*.5f+U*1.23f;
    return Center+(X*C(A)+Y*S(A))*25.+Z*(S(A+T*1.6f)*6);
   };
   Paint.Ribbon(Rich?9:5,3.1f,Sun,Power,Ring,.76f);
   Paint.Mark(Glint,Ring(0),Z,8,15,Sun,Power);
  }
  Paint.Mark(Glow,Local(0,0,91),Z,22,25,Sun,.64f*Power);
  Paint.Mark(Glint,Local(0,0,92),Z,16,27*Pulse,Sun,Power);
  break;
 }
 case LegendId::Ferryman:{
  const auto Soul=Ink("39ffa7"),Mist=Ink("058a80");
  Paint.Mark(Glow,Local(0,0,91),Z,25,36,Soul,.61f*Power);
  // Ghost lights rise out of the socket, divide and fade around the
  // crook. Offset clocks keep at least one wisp alive at all times.
  const int Count=Rich?5:3;
  for(int N=0;N<Count;++N){
   const float Age=FMath::Frac(T*.52f+float(N)/Count);
   const float A=T*2.4f+N*2.41f;
   const V Ray=X*C(A)+Y*S(A);
   const float Life=S(Age*PI)*Power;
   const V Spot=Local(0,0,82+26*Age)+Ray*(15+11*S(Age*PI))+Up*Age*18;
   Paint.Mark(ERelicBrush::Mist,Spot,Up,13,23,Mist,.64f*Life,N);
   Paint.Mark(Glow,Spot,Up,7,12,Soul,Life);
   Paint.Mark(Glint,Spot,Up,8,14,Moon,Life);
  }
  break;
 }
 default:break;
 }
 if(Paint.Vertices.IsEmpty())RelicLayer->ClearAllMeshSections();
 else Paint.Upload(RelicLayer);
}
