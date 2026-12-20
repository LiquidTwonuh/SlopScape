#include "Road.h"
#include "GroundPile.h"
#include "SkillPaint.h"
#include "Trades.h"
#include "Slayer.h"
#include "Story.h"
#include "FieldDrops.h"
#include "GuildBook.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/CompositeFont.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "TextureResource.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
using namespace Road;
namespace {
using Col=FLinearColor;
const Col Ivory=Ink("fff7dd"),Gold=Ink("fbd687"),Dim=Ink("cec1a7"),Bronze=Ink("96633f"),Coal=Ink("221f1d"),Deep=Ink("0e1014"),Ruby=Ink("eb4941"),Leaf=Ink("74edc1");
Col Fade(Col C0,float Alpha){C0.A=Alpha;return C0;}
const TCHAR* const QualityNames[]={TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic")};
FString N(int Value){return FString::FromInt(Value);}
constexpr float VesselOffset(int I){return I?393.f:-393.f;}
#include "VitalsGlass.inl"
#include "FrostWeaponIcon.inl"
}
void FRoadGame::Display(AMillHUD* H){
 int X,Y;PC->GetViewportSize(X,Y);
 if(X<1||Y<1||Units.IsEmpty())return;
 const float K=FMath::Min(X/1600.f,Y/900.f);
 float SX=X/K,SY=Y/K,M=SX*.5f,VCenter=SY*.5f;
 Buttons.Reset();
 float MX,MY;if(!Proof&&Menu!=Play&&PC->GetMousePosition(MX,MY))Cursor={MX,MY};
 auto Box=[&](float A,float B,float Width,float Height,Col Tint){H->DrawRect(Tint,K*A,K*B,K*Width,K*Height);};
 auto Line=[&](float A,float B,float End,float Last,Col Tint,float Weight=1.f){H->DrawLine(K*A,K*B,K*End,K*Last,Tint,FMath::Max(1.f,Weight*K));};
 auto Gem=[&](float A,float B,float R,Col Tint,float Weight=1.f){
  Line(A-R,B,A,B-R,Tint,Weight);Line(A,B-R,A+R,B,Tint,Weight);Line(A+R,B,A,B+R,Tint,Weight);Line(A,B+R,A-R,B,Tint,Weight);
 };
 auto Typeface=[&](float Size,bool Bold){
  auto Font=FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),FMath::Max(8.f,Size*K*.762f));
  if(Size>=19){
   static const auto Face=[]()->TSharedPtr<const FCompositeFont>{
    FString File=FPlatformMisc::GetEnvironmentVariable(TEXT("WINDIR"))/TEXT("Fonts/georgiab.ttf");
    if(!FPaths::FileExists(File))return {};
    return MakeShared<FCompositeFont>(FName(TEXT("Regular")),File,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
   }();
   if(Face)Font=FSlateFontInfo(Face,Size*K*.70f);
  }
  return Font;
 };
 const auto TextMetrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Label=[&](const FString& Str,float A,float B,float Size,Col Tint=Ivory,int Align=0,bool Bold=false,float MaxWidth=0.f){
  auto Font=Typeface(Size,Bold);
  auto Measured=TextMetrics->Measure(Str,Font);
  // Choose a smaller raster size first, keeping the same font face. Apply
  // a final scale only when a narrow panel hits the small-screen minimum.
  float Fit=1.f;
  if(MaxWidth>0.f&&Measured.X>MaxWidth*K){
   const int Smaller=FMath::Max(8,FMath::FloorToInt(Font.Size*MaxWidth*K/Measured.X));
   if(Smaller<Font.Size){Font.Size=Smaller;Measured=TextMetrics->Measure(Str,Font);}
   Fit=FMath::Min(1.f,float(MaxWidth*K/FMath::Max(1.f,float(Measured.X))));
  }
  FVector2D At(FMath::RoundToFloat(A*K-Align*Measured.X*Fit*.5),FMath::RoundToFloat(B*K-Measured.Y*Fit*.5));
  FCanvasTextItem Item(At,FText::FromString(Str),Font,Tint);Item.Font=GEngine->GetLargeFont();Item.EnableShadow(Col(0,0,0,.84),FVector2D(1,1));
  Item.Scale=FVector2D(Fit,Fit);
  H->Surface()->DrawItem(Item);
 };
 // Keep the effect phrase intact on line two rather than truncating
 // the identifying word on long drops and side-by-side comparison cards.
 auto GearTitle=[&](const Gear& G,float A,float B,float Width,float Size,float Gap,Col Tone){
  const FString Name=G.Title();
  const auto Font=Typeface(Size,true);
  if(TextMetrics->Measure(Name,Font).X>Width*K){
   const int Split=Name.Find(TEXT(" of "),ESearchCase::CaseSensitive);
   if(Split>0){
    Label(Name.Left(Split),A,B-Gap*.5f,Size,Tone,0,true,Width);
    Label(Name.Mid(Split+1),A,B+Gap*.5f,Size,Tone,0,true,Width);
    return;
   }
  }
  Label(Name,A,B,Size,Tone,0,true,Width);
 };
 // Legendary powers keep their own row(s), independent of the rolled
 // bonuses. Split long descriptions close to the middle at a word break.
 auto LegendText=[&](const FString& Text,float A,float B,float Width,float Size,int Align=0){
  if(TextMetrics->Measure(Text,Typeface(Size,false)).X>Width*K){
   int Split=0;
   for(int I=1;I<Text.Len();++I)
    if(Text[I]==' '&&FMath::Abs(2*I-Text.Len())<FMath::Abs(2*Split-Text.Len()))Split=I;
   if(Split){
    Label(Text.Left(Split),A,B-8,Size,Gold,Align,false,Width);
    Label(Text.Mid(Split+1),A,B+8,Size,Gold,Align,false,Width);
    return;
   }
  }
  Label(Text,A,B,Size,Gold,Align,false,Width);
 };
 auto Panel=[&](float A,float B,float Wd,float Ht,bool DetailFrame=false){
  Box(A+4,B+7,Wd,Ht,Fade(Deep,.6));Box(A,B,Wd,Ht,Coal);
  if(!Host->FrameArt)return;
  const float R=FMath::Min(DetailFrame?91.f:42.f,FMath::Min(Wd,Ht)*.41f);
  const float U[]={0,.15f,.85f,1},V0[]={0,.225f,.775f,1};
  float Ax[]={A,A+R,A+Wd-R,A+Wd},By[]={B,B+R,B+Ht-R,B+Ht};
  for(int I=0;I<3;I++)for(int J=0;J<3;J++)
   H->DrawTexture(Host->FrameArt,Ax[I]*K,By[J]*K,(Ax[I+1]-Ax[I])*K,(By[J+1]-By[J])*K,U[I],V0[J],U[I+1]-U[I],V0[J+1]-V0[J]);
 };
 auto Hot=[&](int Id,float A,float B,float Width,float Height){
  auto& Clicked=Buttons.AddDefaulted_GetRef();Clicked.Code=Id;
  Clicked.Bounds=FBox2D(FVector2D(A*K,B*K),FVector2D((A+Width)*K,(B+Height)*K));return Clicked.Bounds.IsInside(Cursor);
 };
 auto Btn=[&](int Id,FString Str,float A,float B,float Width,float Height,bool Active=false,float Size=17){
  bool Hover=Hot(Id,A,B,Width,Height);
  Box(A,B,Width,Height,Hover||Active?Gold:Bronze);
  Box(A+1.3,B+1.3,Width-2.6,Height-2.6,Hover?Ink("774428"):(Active?Ink("773120"):Ink("2b2522")));
  if(Active)Line(A+4,B+4,A+4,B+Height-4,Gold,2);
  Label(Str,A+Width*.5,B+Height*.5,Size,Active||Hover?Ivory:Dim,1,true);
 };
 auto Meter=[&](float A,float B,float Width,float Height,float Value,Col Tint){
  Box(A,B,Width,Height,Deep);float Fill=(Width-4)*Sat(Value);
  Box(A+2,B+2,Fill,Height-4,Tint);Box(A+2,B+2,Fill,2,Fade(Ivory,.34));
 };
 // Match the same three sockets in the play HUD and the skill book. Cyan
 // means castable. Only the next empty socket fills in amber as it recovers.
 auto BlinkMeter=[&](float Center,float Top){
  const float Progress=1.f-Sat(Blink.Remaining/FMath::Max(.001f,Blink.Interval));
  Box(Center-27,Top,54,11,Fade(Deep,.94f));
  for(int I=0;I<Blink.Max;++I){
   const float A=Center+17.f*(I-(Blink.Max-1)*.5f)-7;
   const bool Full=I<Blink.Count;
   Box(A,Top+2,14,7,Ink("3e4b5c"));
   Box(A+1,Top+3,12,5,Ink("17202d"));
   const float Fill=Full?14.f:I==Blink.Count?14.f*Progress:0.f;
   if(Fill<1.f)continue;
   Box(A,Top+2,Fill,7,Full?Ink("279abe"):Bronze);
   Box(A,Top+2,Fill,4,Full?Ink("79f5ff"):Gold);
   Box(A,Top+2,Fill,1,Ivory);
  }
 };
 auto TradeIcon=[&](int Cell,float XPos,float YPos,float Side,Col Edge){
  Box(XPos-1,YPos-1,Side+2,Side+2,Edge);
  if(Host->TradeArt)H->DrawTexture(Host->TradeArt,XPos*K,YPos*K,Side*K,Side*K,
    (Cell%4+.025f)/4,(Cell/4+.025f)/4,.2375f,.2375f);
 };
#include "SupplyArt.inl"
 auto Tile=[&](int RowIndex,int Column,float A,float B,float Width){
  if(Host->SkillBooks.IsValidIndex(RowIndex)&&Host->SkillBooks[RowIndex]){
   const int Across=5,Down=RowIndex==7?2:4;
   H->DrawTexture(Host->SkillBooks[RowIndex],A*K,B*K,Width*K,Width*K,
    (Column%Across+.024f)/Across,(Column/Across+.024f)/Down,.952f/Across,.952f/Down);
   return;
  }
  if(RowIndex==7)RowIndex=0;
  const auto UV=SkillPaint::Frame(RowIndex,Column);
  auto* PageArt=Column>=10?Host->BranchArtbook.Get():Host->Art.Get();
  if(PageArt)H->DrawTexture(PageArt,A*K,B*K,Width*K,Width*K,UV.Min.X,UV.Min.Y,UV.GetSize().X,UV.GetSize().Y);
 };
 // Use the same emblem and edge color on the sword page, action bar and HUD.
 auto SwordHue=[](bool Frost){return Ink(Frost?"8edbff":"ffab65");};
 auto SwordCooldown=[&](const StaffArt& Move){
  return Move.Delay*FMath::Max(.35f,1-Sheet.Mod(2)-.05f*Sheet.Perk(1));
 };
 auto SwordTile=[&](bool Frost,int Index,float A,float B,float Width){
  constexpr int Frames[2][3][2]={
   {{2,5},{0,12},{0,9}},   // burning ground, bell, execution sweep
   {{2,1},{2,16},{2,15}}   // ice lance, ice prison, fractured glass
  };
  const auto& Cell=Frames[int(Frost)][Index];
  Tile(Cell[0],Cell[1],A,B,Width);
  const Col BladeTint=SwordHue(Frost);
  Box(A,B,Width,Width,Fade(BladeTint,.08f));
  for(float Side:{0.f,1.f}){
   const float Corner=A+Width*Side;
   Line(Corner,B,Corner+(1-2*Side)*Width*.27f,B,BladeTint,2);
   Line(Corner,B,Corner,B+Width*.27f,BladeTint,2);
  }
  Line(A,B+Width,A+Width,B+Width,BladeTint,2);
 };
 auto LookTile=[&](int RowId,int Index,float A,float B,float Radius){
   if(Host->LookArt)H->DrawTexture(Host->LookArt,(A-Radius)*K,(B-Radius)*K,
    Radius*2*K,Radius*2*K,Index/5.f,RowId/14.f,.2f,1.f/14);
  };
 auto ItemArt=[&](const Gear& G,float A,float B,float R,Col Tint){
  int Column=G.Slot==5?5+G.Style:G.Slot;
  Box(A-R-1,B-R-1,R*2+2,R*2+2,Fade(Tint,.70));
  Box(A-R,B-R,2*R,2*R,Ink("121419"));
  const auto* Identity=G.Legend();
  const auto Glaze=Identity?Ink(Identity->Tint):Tint;
  Box(A-R,B-R,2*R,2*R,Fade(Glaze,Identity?.16f:.075f));
  Line(A-R,B+R,A+R,B+R,Tint,2);
  auto* RelicIcon=G.Relic==LegendId::SloppyToppy?Host->StaffIcon.Get():G.Relic==LegendId::Assbringer?Host->AshIcon.Get():nullptr;
  if(G.Relic==LegendId::Frostborn)DrawFrostIcon(H,A,B,R,K);
  else if(RelicIcon)H->DrawTexture(RelicIcon,(A-R)*K,(B-R)*K,2*R*K,2*R*K,0,0,1,1);
  else if(G.Look()&&Host->LookArt)LookTile(G.Look()-1,G.Slot,A,B,R);
  else if(Host->ArmorArt)H->DrawTexture(Host->ArmorArt,(A-R)*K,(B-R)*K,R*2*K,R*2*K,Column/12.f,G.Tier/7.f,1.f/12,1.f/7);
  if(Identity){
   // Keep the silhouette readable at hotbar size. The setting and stone
   // use the same color as the power's combat signal.
   const float X0=A+R-5,Y0=B-R+6;
   Gem(X0,Y0,6,Deep,5);
   Gem(X0,Y0,6,Gold,1.5f);
   Gem(X0,Y0,3,Glaze,3);
   Box(X0-1.5f,Y0-2,2,2,Ivory);
   Line(A-R+2,B+R-1,A+R-2,B+R-1,Gold,1.4f);
  }
 };
 auto Icon=[&](int Id,float A,float B,float R,Col Tint){
  Gear G=Sheet.Kit[5];G.Style=Id;
  if(Id==Hero::MonkFamily){G.Style=0;G.Relic=LegendId::SloppyToppy;G.Quality=3;G.Tier=6;}
  else if(G.Bound()&&(Id!=0||G.Relic==LegendId::SloppyToppy)){G.Relic=LegendId::None;G.Quality=0;}
  ItemArt(G,A,B,R,Tint);
 };
#include "BindingsView.inl"
#include "LastMasterUI.inl"
#include "TalkView.inl"
#include "FrontDoorView.inl"
 if(Menu!=Play)Box(0,0,SX,SY,Fade(Deep,.65));
 if(FrameMeter.Enabled){
  FrameMeter.Sample(FPlatformTime::Seconds());
  // Fit above the fixed level and stamina card, including on a 720p window.
  Box(27,3,94,22,Fade(Deep,.88f));
  Box(27,3,3,22,Gold);
  Label(FrameMeter.Caption,75,14,16,Ivory,1,true,85);
 }
 auto& P=Units[0];int Style=Sheet.Style();
 auto Project=[&](V At,FVector2D& Pt){if(!PC->ProjectWorldLocationToScreen(At,Pt))return false;Pt/=K;return true;};
 auto Ring=[&](V Center,float Radius,Col Tint){
  FVector2D A,B;
  for(int I=0;I<48;I++)if(Project(Center+Dir(I*7.5)*Radius,A)&&Project(Center+Dir((I+1)*7.5)*Radius,B))Line(A.X,A.Y,B.X,B.Y,Tint,2.6);
 };
#include "TrainingMeter.inl"
 if(Menu==Training){
#include "TrainingUI.inl"
  return;
 }
 if(Menu==Play&&!Flying){
  auto FitKey=[&](FString Str,float Width,float Size){
   const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),FMath::Max(8.f,Size*K*.762f));
   const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
   if(Measure->Measure(Str,Font).X<=Width*K)return Str;
   // Preserve both the modifier prefix and the button at the end on narrow caps.
   const int Prefix=FMath::Max(0,Str.Find(TEXT("+"),ESearchCase::CaseSensitive,ESearchDir::FromEnd)+1);
   for(int Tail=FMath::Max(0,Str.Len()-Prefix-1);Tail>0;--Tail){
    const FString Small=Str.Left(Prefix)+TEXT("…")+Str.Right(Tail);
    if(Measure->Measure(Small,Font).X<=Width*K)return Small;
   }
   return Str.Left(1)+TEXT("…")+Str.Right(1);
  };
  TArray<FVector2D,TInlineAllocator<12>> Captions;
  FVector2D Crown=FVector2D::ZeroVector,Sole=FVector2D::ZeroVector;
  const bool InView=Project(P.Feet()+Up*226,Crown)&&Project(P.Feet(),Sole);
  if(Video.ExploreHints&&!CampActive()&&!Flying&&Menu==Play)for(auto& Rm:Rooms){
   V Door=Rm.Floor+Rm.Out*(Rm.Frontage+205)+Up*313;
   V Local=P.Feet()-Door;
   if(!Rm.Role||Local.SizeSquared()>(Video.ExploreHints==1?850.*850.:1950.*1950.)||(Local|Rm.Out)<-140)continue;
   FVector2D Pin;
   if(!Project(Door,Pin)||Pin.Y>SY-192||!Visible(Host->Eye->GetActorLocation(),Door))continue;
   Pin.Y=FMath::Max(118.,Pin.Y);
   Box(Pin.X-88,Pin.Y-16,176,32,Fade(Deep,.86));
   Gem(Pin.X-77,Pin.Y,4,Gold,1);Gem(Pin.X+77,Pin.Y,4,Gold,1);
   Label(StoreNames[Rm.Role],Pin.X,Pin.Y,16,Ivory,1,true);
  }
  bool TargetBanner=false;
  for(int I=1;I<Units.Num();I++){
   auto& E=Units[I];if(E.Dead())continue;
   const bool PracticeTarget=E.Dummy>=0;
   if(!PracticeTarget&&E.Wild()&&!E.Aggro&&Locked!=I&&E.HP>=E.Max)continue;
   const float Gap=V::Dist(E.Feet(),P.Feet());
   if(Gap>(PracticeTarget&&(ShowPractice||Locked==I)?3600.f:1850.f))continue;
   FVector2D Pt;
   V Head=E.Feet()+Up*(PracticeTarget?222:E.Wild()?E.AimHeight()*2+52:E.Wolf()?161:217*E.Size());
   if(!Project(Head,Pt)||!Visible(Host->Eye->GetActorLocation(),Head))continue;
   const bool NamedBoss=!PracticeTarget&&(E.Boss()||E.Hunt>=0);
   if(!NamedBoss){
    bool Rare=!PracticeTarget&&E.SiteId>=0&&Sites[E.SiteId].Kind==10;
    if(!PracticeTarget&&Gap>950&&Locked!=I&&!E.Aggro&&E.HP>=E.Max&&!Rare){
     Gem(Pt.X,Pt.Y,4,Fade(Ruby,.74),2);continue;
    }
    // Keep a nearby enemy's label off the helm when it ducks behind the player.
    if(InView&&FMath::Abs(Crown.X-Pt.X)<145&&Pt.Y>Crown.Y-19&&Pt.Y<Sole.Y+12)Pt.Y=Crown.Y-20;
    if(PracticeTarget){
     if(Pt.X<0||Pt.X>SX||Pt.Y<0||Pt.Y>SY-118)continue;
     Pt.X=FMath::Clamp(Pt.X,96.,double(SX)-96.);
    }
    for(int Pass=0;Pass<6;Pass++){
     bool Conflict=false;
     for(auto Other:Captions)if(FMath::Abs(Other.X-Pt.X)<192&&FMath::Abs(Other.Y-Pt.Y)<47){Conflict=true;break;}
     if(!Conflict)break;
     Pt.Y-=48;
    }
    Captions.Add(Pt);
   }
   if(PracticeTarget){
    const float A=Pt.X-91,B=Pt.Y-27;
    Box(A,B,182,44,Fade(Deep,.84f));
    Label(E.Name()+TEXT("   /   Lv ")+N(E.Level),Pt.X,B+11,14,Locked==I?Gold:Ivory,1,true,170);
    Box(A+4,B+22,174,18,Ink("351d1c"));
    Box(A+4,B+22,174*Sat(E.HP/FMath::Max(1.f,E.Max)),18,Ink("9b3631"));
    Label(N(FMath::CeilToInt(E.HP))+TEXT(" / ")+N(FMath::CeilToInt(E.Max)),Pt.X,B+31,14,Ivory,1,true,166);
    if(Locked==I){Line(A,B,A+182,B,Gold,2);Gem(Pt.X,Pt.Y+30,7,Gold,2);}
    continue;
   }
   if(E.Mode==Strike&&!E.Hit){
    Ring(E.Feet()+Dir(E.Yaw)*(E.Boss()?220:86),E.Boss()?212:93,Fade(Ink("ff673e"),.8));
    Meter(Pt.X-60,Pt.Y+12,120,7,E.Clock/E.Impact,Gold);
   }
   if(NamedBoss){TargetBanner=true;Pt=FVector2D(M,78);Panel(M-291,30,582,70);}
   float R=NamedBoss?261:76;
   Meter(Pt.X-R,Pt.Y,R*2,10,E.HP/E.Max,Ruby);
   Label(E.Name()+TEXT("   ")+N(E.Level),Pt.X,Pt.Y-15,NamedBoss?22:16,Locked==I?Gold:Ivory,1,true);
   if(Locked==I)Gem(Pt.X,Pt.Y+54,10,Gold,2.6);
  }
  if(Locked>0&&Units.IsValidIndex(Locked)&&!Units[Locked].Boss()&&Units[Locked].Hunt<0&&
     !(ShowPractice&&Units[Locked].Dummy>=0)){
   TargetBanner=true;
   const auto& Foe=Units[Locked];
   Box(M-175,30,350,58,Fade(Deep,.8));
   Label(Foe.Name()+TEXT("     /     ")+N(FMath::RoundToInt(V::Dist(P.Feet(),Foe.Feet())*.01))+TEXT(" m"),M,50,18,Gold,1,true);
   Meter(M-154,69,308,8,Foe.HP/Foe.Max,Ruby);
  }
  for(auto& U:Servants){
   FVector2D Q;
   if(U.Wolf()){
    if(!AtSea&&!Flying&&Project(U.Feet()+Up*118,Q)){
     Gem(Q.X,Q.Y,6,Leaf,2);Label(U.Epithet,Q.X,Q.Y-18,13,Leaf,1,true);
    }
    continue;
   }
   if(Project(U.Feet()+Up*210,Q)){Gem(Q.X,Q.Y,9,Leaf,2);Meter(Q.X-27,Q.Y+15,54,6,U.Ward/22,Leaf);}
  }
  for(auto& A:Sparks){
   FVector2D Pt;
   if(!Video.DamageText&&A.Label.IsNumeric())continue;
   if(!A.Label.IsEmpty()&&Project(A.P,Pt))Label(A.Label,Pt.X,Pt.Y,A.Radius,Fade(A.Tint,Sat(A.Life*5)),1,true);
  }
#include "GroundTags.inl"
  if(ShowPractice&&!AtSea&&!CampActive())DrawPractice(TargetBanner?(ToastTime>0?198.f:109.f):28.f);
  if(Prime>=0){
   int Code=Style*10+ArtBase(Style,Sheet.Action(Prime));
   float Radius=Code==26?430:Code==61?372:(Code==20||Code==45)?350:(Code==64||Code==62||Code==67)?500:94;
   if((Code>=23&&Code<=25)||Code==41||Code==43||Code==53||Code==63||Code==65||Code==68)Radius=450;
   V Spot=Ground(AimPoint(4000))+Up*8;
   if(Visible(Host->Eye->GetActorLocation(),Spot)){
    Ring(Spot,Radius,Ink("94eeed"));Ring(Spot,Radius*(.91+.037*S(Time*6)),Fade(Ivory,.62));
   }
  }
  if(P.Mode==Draw){
   const bool Taut=P.Clock+UE_KINDA_SMALL_NUMBER>=DrawTime();
   const bool Full=Taut&&BoltLock<=0;
   const Col Light=Full?Leaf:Gold;
   Meter(M-38,VCenter+28,76,7,Taut?1.f:P.Clock/DrawTime(),Light);
   if(Full)for(float Side:{-1.f,1.f}){
    Line(M+44*Side,VCenter+27,M+40*Side,VCenter+31.5f,Light,2);
    Line(M+44*Side,VCenter+36,M+40*Side,VCenter+31.5f,Light,2);
   }
   Label(Full?TEXT("RELEASE"):Taut?TEXT("RECOVER"):TEXT("DRAW"),M,VCenter+47,12,Full?Leaf:Ivory,1,true);
  }
  else if(BoltLock>0&&(Sheet.Mage()||Style==4)&&Prime<0)
   Meter(M-29,VCenter+28,58,4,1.f-BoltLock/BasicPeriod,Style==4?Gold:Ink("94eeed"));
  if(Beat<.18f){
   float Opacity=Sat(1-Beat/.18f);
   for(int I=0;I<4;I++){
    float A=PI*(.25f+.5f*I),R=13+8*Opacity;
    Line(M+C(A)*R,VCenter+S(A)*R,M+C(A)*(R+10),VCenter+S(A)*(R+10),Fade(Impulse>12?Gold:Ivory,Opacity),2.6);
   }
  }
  const bool AimVault=VaultAiming();
  if(Prime>=0||Guiding()||AimVault||Style==4||Sheet.Mage()){
   for(int I=0;I<4;I++){float A=I*PI*.5;Line(M+C(A)*4,VCenter+S(A)*4,M+C(A)*12,VCenter+S(A)*12,Ivory,2);}
  }
#include "XPFeed.inl"
#include "SalvageFeed.inl"
  // Two quiet corner captions keep the middle of the frame open.
  auto Wash=[&](float A,float B,float Wd,float Ht,bool Reverse){
   for(int J=0;J<32;++J){
    float U=J/32.f;
    Box(A+U*Wd,B,Wd/32+.1,Ht,Fade(Deep,.77*Ease(Reverse?U:1-U)));
   }
  };
  if(CampActive())Wash(SX-348,28,348,72,true);
  Box(27,27,252,84,Fade(Deep,.81f));
  Line(27,27,279,27,Bronze,1.6);
  Gem(59,58,24,Gold,1.6);Gem(59,58,20,Fade(Bronze,.8));
  Label(N(Sheet.Level),59,58,18,Ivory,1,true);
  Label(Sheet.MonkStaff()?Families[Hero::MonkFamily]:Styles[Style],94,46,18,Ivory,0,true);
  Label(Sheet.Rank()==99?FString(TEXT("Mastered")):
    TEXT("Rank ")+N(Sheet.Rank())+TEXT("    /    ")+N(Hero::PracticeAt(Sheet.Rank()+1)-Sheet.Practice(Sheet.EquippedFamily()))+TEXT(" XP left"),94,69,14,Gold,0,true,175);
  Label(TEXT("STAMINA"),37,95,12,Ink("ffdf54"),0,true,60);
  Meter(104,89,165,12,Stamina/Sheet.Stamina(),Ink("ffd536"));
  if(!CampActive()&&!Flying&&!AtSea&&!P.Dead()){
   const auto& Spirit=Auras[Style];
   const bool Lit=Aura==Style;
   const auto Hue=Lit||Style==5?Ink(Spirit.Hue):Dim;
   Box(27,112,252,29,Fade(Deep,Lit?.92f:.78f));
   const FString AuraKey=KeyText(11);
   const float Cap=FMath::Clamp(10.f+AuraKey.Len()*7.f,31.f,85.f);
   Box(33,115,Cap,23,Lit?Hue:Bronze);Box(34,116,Cap-2,21,Coal);
   Label(AuraKey,33+Cap*.5f,126,AuraKey.Len()>6?11:13,Ivory,1,true,Cap-4);
   Label(Spirit.Name,41+Cap,126,Cap>60?13:15,Hue,0,true,151-Cap);
   const FString Status=Lit&&Style==3?
    FString::Printf(TEXT("%.0f m / %.1f m"),StealthReach*.01f,SneakReach*.01f):
    FString(Lit?TEXT("ACTIVE"):Mana<10?TEXT("10 MP"):Style==5?TEXT("SUMMON"):TEXT("UNIQUE"));
   Label(Status,272,126,11,Lit?Leaf:Mana<10?Ruby:Hue,2,true,76);
   if(Lit)Line(28,140,278,140,Fade(Hue,.75f+.2f*S(AuraAge*4)),2);
   if(Style==5){
    int RowY=156;
    for(const auto& Field:Storms)if(Field.Seal){
     const bool Within=InSeal(Field.Seal);
     Box(27,RowY-13,252,26,Fade(Deep,.75));
     // Seal 60 is created by the mace, outside the ten skill slots.
     const int Rite=Field.Seal-50;
     const TCHAR* SealName=Rite>=0&&Rite<static_cast<int>(UE_ARRAY_COUNT(Skills[5]))?Skills[5][Rite]:
      Field.Seal==60?TEXT("Pilgrim's Bell"):TEXT("Holy ground");
     Label(SealName,38,RowY,14,Within?Gold:Dim,0,true,146);
     Label(FString::Printf(TEXT("%s  %.1fs"),Within?(Field.Seal==56?TEXT("Guard"):TEXT("Heal")):TEXT("Away"),Field.Life),268,RowY,13,Within?Leaf:Dim,2,true);
     RowY+=27;
    }
   }
  }
  if(CampActive()){
   Label(TEXT("C O P P E R H I L L     /     CO-OP"),SX-35,49,15,Gold,2,true);
   Label(CampHosting()?TEXT("Your world"):TEXT("Visiting"),SX-35,78,20,Ivory,2,true);
   const float A=SX-335;
   Box(A,105,315,83,Fade(Deep,.86f));
   Line(A,105,A,188,Leaf,2);
   if(CampOnline()){
    Label(CampHosting()?TEXT("Guest"):TEXT("Host"),A+18,126,19,Ivory,0,true);
    Label(N(FMath::RoundToInt(FriendRange()))+TEXT(" m"),A+296,126,16,Dim,2,true);
    Meter(A+17,143,280,10,FriendHealth(),Leaf);
    Label(FriendHealth()>0?TEXT("On the hunt"):TEXT("Recovering"),A+18,169,14,Gold,0,true);
    Label(N(FMath::RoundToInt(100*FriendHealth()))+TEXT("%"),A+296,169,15,Leaf,2,true);
   }else{
    Label(CampStatus(),A+18,126,16,Ivory,0,true);
    Label(TEXT("JOIN ADDRESS"),A+18,161,13,Gold,0,true);
    Label(CampAddress(),A+296,161,18,Leaf,2,true);
   }
  }else{
  if(Trial){
   const FString State=PreviewAll()?TEXT("ALL SKILLS"):TEXT("RANKS ON");
   Box(SX-344,28,317,34,Fade(Deep,.85));
   Label(FitKey(KeyText(40),50,14)+TEXT("   TRIAL   /   ")+State+TEXT("   /   SAVING OFF"),SX-185,45,14,Gold,1,true,295);
  }else if(Video.Objectives){Box(SX-344,28,317,34,Fade(Deep,.79));Label(KeyText(39)+TEXT("    /    ")+Regions[Region],SX-44,45,16,Gold,2,true);}
  const bool HasPin=Sheet.Ledger[QTrack]>0||TaskId()>=0||(Story::Tracker(*this)&&(TrackReef()||Story::Pinned(*this)>=0));
  if(Video.Objectives==2||(Video.Objectives==1&&(Destination>=0||(!HasPin&&(Region||Sheet.Ledger[QTurnIns]))))){
  Box(SX-344,63,317,34,Fade(Deep,.79));
  int GoalIndex=Destination;
  if(GoalIndex<0&&Region)GoalIndex=Sites.IndexOfByPredicate([&](const Site& S0){return S0.Kind==4&&S0.Tier==Region;});
  V Goal=(Sites.IsValidIndex(GoalIndex)?Sites[GoalIndex].At:V(6600,-6400,800))-P.Feet();
  FString GoalName=Destination>=0?Sites[Destination].Name:FString(Lords[Region]);
  if(Destination<0&&(Sheet.Marks&(4<<Region)))Label(TEXT("Regional hunt complete"),SX-44,79,18,Leaf,2,true);
  else{
   Label(GoalName+TEXT("    /    ")+N(Goal.Size()/100)+TEXT(" m"),SX-70,79,17,Ivory,2,true);
   V Heading=Dir(Goal.Rotation().Yaw-Yaw);
   Line(SX-48,79,SX-48+11*Heading.Y,79-11*Heading.X,Gold,3);
   Gem(SX-48+11*Heading.Y,79-11*Heading.X,4,Gold,2);
  }
  }
  }
  if(AtSea&&Sheet.Skiff>0&&HullHealth>0&&!Passage){
   Box(M-221,24,442,85,Fade(Deep,.88));
   Label(FString(Hulls[Sheet.Skiff])+TEXT("   /   Hull ")+N(HullHealth),M-198,46,16,Gold,0,true);
   Meter(M-196,62,392,10,HullHealth/(80+40*Sheet.Skiff),Leaf);
   if(RaidSite>=0){
    Label(Sites[RaidSite].Tier%2?TEXT("Reef corsair"):TEXT("Leviathan"),M+197,46,17,Ivory,2,true);
    Meter(M-196,78,392,10,RaidHealth/(100+20*Sites[RaidSite].Tier),Ruby);
    Hint=CannonDelay>0?TEXT("Reloading    /    Hold ")+KeyText(22):TEXT("Aim the camera    /    ")+KeyText(22)+TEXT("   Cannon");
   }
  }
  float Bottom=SY-100;
  if(CampActive()){
   Panel(M-358,Bottom-20,716,102);
   Label(CampOnline()?TEXT("Greyfang   /   Copperhill hunt"):TEXT("Waiting for a companion"),M,Bottom+11,22,Gold,1,true);
   Label(KeyText(22)+TEXT("  Attack      ")+KeyText(23)+TEXT("  Block or parry      ")+KeyText(21)+TEXT("  Dodge      ")+KeyText(19)+TEXT("  Sprint      ")+KeyText(26)+TEXT("  Ping      ")+KeyText(45)+TEXT("  Lock"),M,Bottom+49,16,Ivory,1,true,680);
  }else{
  // A four-pixel reveal on all sides of the ten icon sockets. Input
  // labels have their own baseline and never cover the painted square.
  constexpr float PitchX=62,TileSide=58,Reveal=4;
  constexpr float BarWidth=9*PitchX+TileSide+2*Reveal;
  const float BarLeft=M-BarWidth*.5f,BarY=Bottom-2;
  Box(BarLeft,BarY,BarWidth,TileSide+2*Reveal,Fade(Ink("07070a"),.95f));
  for(float Sign:{-1.f,1.f}){
   const float End=M+Sign*BarWidth*.5f;
   Line(End,BarY,End,BarY+TileSide+2*Reveal,Bronze);
  }
  Line(BarLeft,BarY,BarLeft+BarWidth,BarY,Bronze);
  Line(BarLeft,BarY+TileSide+2*Reveal,BarLeft+BarWidth,BarY+TileSide+2*Reveal,Bronze);
  const float ProgressXP=Sheet.Level==99?1.f:Sat(float(Sheet.XP)/Sheet.Need());
  Box(M-300,Bottom-21,600,14,Fade(Ink("1b1424"),.85f));
  Box(M-300,Bottom-20,600*ProgressXP,12,Ink("8952c1"));
  Line(M-300,Bottom-21,M+300,Bottom-21,Bronze);
  Line(M-300,Bottom-7,M+300,Bottom-7,Bronze);
  for(float Side:{-1.f,1.f}){
   const float End=M+Side*300;
   Line(End,Bottom-20,End,Bottom-8,Deep,5);
   Gem(End,Bottom-14,7,Bronze,2);
   Gem(End,Bottom-14,4,Gold,1.4f);
  }
  Label(Sheet.Level==99?FString(TEXT("MAX LEVEL")):N(Sheet.XP)+TEXT("  /  ")+N(Sheet.Need())+TEXT(" XP"),M,Bottom-14,12,Ivory,1,true);
  for(int I=0;I<10;I++){
   int Key=Sheet.Action(I);
   const int BladeMove=Sheet.SwordIndex(I);
   const StaffArt* BladeArt=BladeMove<0?nullptr:&SwordArt(Sheet.FrostBlade(),BladeMove);
   bool Whirl=!BladeArt&&Style==0&&Key==1&&!Sheet.MonkStaff();
   bool Channeling=Whirl&&P.Mode==Strike&&P.Skill==1&&SpinExit<0;
   float Wait=Style==2&&Key<=2?FMath::Max(Cool[I],BoltLock):Cool[I];
   const bool Recast=AimVault&&I==0;
   bool Ready=Recast||Channeling||(Mana>=(BladeArt?BladeArt->Cost:Sheet.Cost(Key))&&Wait<=0);
   bool Live=Recast||Prime==I||Channeling||(Guiding()&&TravelAim.Slot==I);
   const float A=BarLeft+Reveal+I*PitchX,B=BarY+Reveal;
   const bool Learned=BladeArt||SkillReady(Sheet.EquippedFamily(),Key);
   const FString KeyCap=KeyText(I);
   const float CapSize=KeyCap.Len()>4?11.f:15.f;
   const float CapY=B+TileSide+7;
   // Identical brackets for a single digit, chord, mouse key or locked
   // art. Telegraph the held slot in place, without shifting the row.
   Box(A,CapY,TileSide,19,Fade(Deep,Live?.95f:.74f));
   const Col CapTint=Live?Leaf:BladeArt?SwordHue(Sheet.FrostBlade()):Learned?Ivory:Dim;
   Box(A,CapY,TileSide,Live||BladeArt?2.f:1.f,Live||BladeArt?CapTint:Bronze);
   Label(FitKey(KeyCap,TileSide-4,CapSize),A+TileSide*.5f,CapY+10,CapSize,CapTint,1,true,TileSide-4);
   // Cut brass on the lit edge, recessed gunmetal on the lower lip.
   // Keep primed and channeled abilities bright around the whole frame.
   const Col Rim=Live||BladeArt?CapTint:Ready?Ink("e4b776"):Bronze;
   Box(A-1,B-1,60,60,Live?Ivory:Deep);
   Box(A,B,58,58,Live?Leaf:Ready?Ink("966b45"):Ink("483835"));
   Box(A,B,58,1.6f,Rim);
   Box(A,B+1,1.5f,54,Rim);
   if(BladeArt)SwordTile(Sheet.FrostBlade(),BladeMove,A+2,B+2,54);
   else Tile(Sheet.MonkStaff()?7:Style,Key,A+2,B+2,54);
   if(Live){
    const float Pulse=.5f+.5f*S(Time*8);
    Line(A+9,B+58,A+49,B+58,Fade(Ivory,.56f+.44f*Pulse),2.f);
   }
   if(!Learned){
    Box(A+2,B+2,54,54,Fade(Deep,.79));
    Label(TEXT("RANK"),A+29,B+19,11,Dim,1,true);
    Label(N(ArtRank(Style,Key)),A+29,B+36,18,Gold,1,true);
    continue;
   }
   if(!Ready){
    Box(A+2,B+2,54,54,Fade(Deep,.46));
    if(Wait>0){
     const float Span=BladeArt?SwordCooldown(*BladeArt):IsBlink(Style,Key)?Blink.Interval:Sheet.Delay(Key);
     float Fill=Sat(Wait/FMath::Max(.001f,Span));
     Box(A+2,B+2,54,54*Fill,Fade(Deep,.74));
     Line(A+2,B+2+54*Fill,A+56,B+2+54*Fill,Gold);
     Label(FString::Printf(TEXT("%.1f"),Wait),A+29,B+28,17,Ivory,1,true);
    }
   }
   if(Whirl){Box(A+2,B+2,54,14,Fade(Deep,.88));Label(Channeling?TEXT("-16/s"):TEXT("HOLD"),A+29,B+9,11,Channeling?Leaf:Gold,1,true);}
   if(IsBlink(Style,Key))BlinkMeter(A+29,B+2);
  }
  }
#include "VitalsUI.inl"
  if(Chain>=2||Frenzy>0||Brand>0||Counter>0){
   FString Buff=Frenzy>0?TEXT("Haste"):Brand>0?TEXT("Spellblade"):Counter>0?TEXT("Counter"):TEXT("Chain");
   Box(M-624,Bottom-104,225,33,Fade(Deep,.82));
   Label(Buff,M-609,Bottom-88,16,Gold,0,true);
   if(Chain>=2)Label(TEXT("x ")+N(Chain),M-416,Bottom-88,19,Ivory,2,true);
  }
  if(AimVault||Guiding()){
#include "TravelAimUI.inl"
  }else if((!Hint.IsEmpty()&&(Video.ExploreHints||Working>=0||AtSea||CampActive()))||Prime>=0){
   Box(M-302,Bottom-75,604,41,Fade(Deep,.91));
   if(Working>=0)Meter(M-105,Bottom-32,210,5,Labor,Gold);
   if(Hint.StartsWith(TEXT("E    ")))Hint=FullKey(10)+Hint.Mid(1);
   Label(Prime>=0?FString(ArtName(Style,Sheet.Action(Prime)))+TEXT("    /    ")+KeyText(22)+TEXT(" cast   ")+KeyText(23)+TEXT(" cancel"):Hint,M,Bottom-55,17,Gold,1,true,580);
  }
#include "PingHUD.inl"
  if(!CampActive()){
#include "GuildHUD.inl"
  auto DrawQuestTracker=[&](){
#include "QuestHUD.inl"
  };
  DrawQuestTracker();
  }
  if(ToastTime>0){Box(M-272,117,544,72,Fade(Deep,.79));Line(M-271,117,M+271,117,Bronze);Label(Message,M,140,28,Gold,1,true,520);Label(Detail,M,170,18,Ivory,1,false,520);}
  return;
 }
 if(Menu==Play){
  Box(M-465,SY-65,930,46,Fade(Deep,.86));
  Label(FString::Printf(TEXT("%s   Land    /    %s   Fly    /    %s   Boost    /    %s   Rise    /    %s   Descend    /    %s  %s   %.2fx"),*KeyText(41),*(KeyText(15)+KeyText(17)+KeyText(16)+KeyText(18)),*FullKey(19),*FullKey(20),*FullKey(21),*KeyText(42),*KeyText(43),Sandbox.Speed),M,SY-42,16,Ivory,1,true);return;
 }

 const float L=M-572,T=VCenter-353;
 // Shared book tabs stay at the top even for the full map and backpack.
 if(Menu!=Confirm&&Menu!=Options&&Menu!=Pause){
  const int Pages[]={Bag,Stats,Tree,Guild,Journal,Chart};
  const int Codes[]={3,8,4,861,860,9};
  const TCHAR* Entries[]={TEXT("Equipment"),TEXT("Character"),TEXT("Talents"),TEXT("Trades"),TEXT("Journal"),TEXT("World map")};
  const float NavTop=Menu==Chart?6:SY*.5f-437;
  Box(L,NavTop,1144,36,Fade(Deep,.95));Line(L,NavTop+36,L+1144,NavTop+36,Bronze);
  for(int I=0;I<6;I++){
   const float TabX=L+8+188*I;
   bool Chosen=Menu==Pages[I],Over=Hot(Codes[I],TabX,NavTop,188,36);
   if(Chosen||Over){
    Box(TabX,NavTop,188,36,Ink(Chosen?"53321c":"35302a"));
    Line(TabX,NavTop+36,TabX+188,NavTop+36,Gold,2);
   }
   Gem(TabX+28,NavTop+18,13,Chosen||Over?Gold:Bronze,1.5);
   Label(KeyText(34+I),TabX+28,NavTop+18,KeyText(34+I).Len()>2?10:14,Gold,1,true);
   Label(Entries[I],TabX+51,NavTop+17,16,Chosen||Over?Ivory:Dim,0,true);
  }
 }
#include "Atlas.inl"
#include "Outfitter.inl"
 if(Menu==Smithy){
#include "SmithyUI.inl"
  return;
 }
 if(Menu==Pause){
  float A=M-250,B=VCenter-360;
  Panel(A,B,500,720,true);
  Icon(Style,M,B+48,24,Gold);
  Label(FString(Regions[Region]),M,B+91,17,Gold,1,true);
  Label(CampActive()?TEXT("Co-op session"):TEXT("Game paused"),M,B+139,38,Ivory,1,true);
  Line(M-176,B+182,M+176,B+182,Bronze);
  if(CampActive()){
   Label(TEXT("The hunt continues while this menu is open."),M,B+218,17,Ivory,1);
   Label(CampStatus(),M,B+268,18,Leaf,1,true);
   if(CampHosting())Label(TEXT("Join address    ")+CampAddress(),M,B+310,21,Gold,1,true);
   Btn(1,TEXT("Resume"),A+46,B+369,408,49,true,21);
   Btn(2,TEXT("Settings"),A+46,B+430,199,46);Btn(8050,TEXT("Key bindings"),A+255,B+430,199,46);
   Btn(5820,CampHosting()?TEXT("End session and return to title"):TEXT("Leave session and return to title"),A+46,B+491,408,46);
   Btn(6,TEXT("Quit to desktop"),A+46,B+552,408,46);
   Label(TEXT("ESC     /     RESUME"),M,B+655,13,Gold,1,true);return;
  }
  Btn(1,TEXT("Resume"),A+46,B+197,408,49,true,21);
  const TCHAR* Names[]={TEXT("Equipment"),TEXT("Character"),TEXT("Talents"),TEXT("Trades"),TEXT("Journal"),TEXT("World map")};
  int IDs[]={3,8,4,861,860,9};
  for(int I=0;I<6;I++)Btn(IDs[I],KeyText(34+I)+TEXT("   ")+Names[I],A+46+(I%2)*209,B+260+(I/2)*57,199,47,false,17);
  Line(M-176,B+443,M+176,B+443,Bronze);
  Btn(2,TEXT("Settings"),A+46,B+458,199,42);Btn(8050,TEXT("Key bindings"),A+255,B+458,199,42,true);
  Btn(5,TEXT("Creative mode    ")+KeyText(40),A+46,B+509,408,42);
  Btn(5820,TEXT("Return to title"),A+46,B+560,408,42);
  Btn(6,TEXT("Quit to desktop"),A+46,B+611,408,42);
  Label(TEXT("ESC     /     RESUME"),M,B+680,13,Gold,1,true);return;
 }
 if(Menu==Confirm){
  Panel(M-345,VCenter-144,690,288,true);
  Label(TEXT("Keep these display settings?"),M,VCenter-77,28,Ivory,1,true);
  Label(TEXT("Restoring previous settings in ")+N(FMath::CeilToInt(ConfirmTime))+TEXT(" seconds"),M,VCenter-24,18,Dim,1);
  Meter(M-234,VCenter+14,468,6,ConfirmTime/15,Gold);
  Btn(902,TEXT("Revert    Esc"),M-251,VCenter+55,236,49);
  Btn(901,TEXT("Keep    Enter"),M+15,VCenter+55,236,49,true);return;
 }
 if(Menu==Bag){
  const float F=M-700,Q=F+580,Y0=VCenter-389;
  Panel(F,Y0,560,778,true); Panel(Q,Y0,820,778,true);
  Label(FString(Regions[Region])+TEXT("    /    ")+FString(Trial?TEXT("TRIAL"):TEXT("ADVENTURER")),F+280,Y0+46,13,Gold,1,true);
  Label(FString(Sheet.MonkStaff()?Families[Hero::MonkFamily]:Styles[Style])+TEXT("   ·   Lv ")+N(Sheet.Level),F+280,Y0+85,30,Ivory,1,true);
  Line(F+61,Y0+118,F+499,Y0+118,Bronze);
  if(Host->Reflection)H->DrawMaterialSimple(Host->Reflection,(F+122)*K,(Y0+125)*K,316*K,459*K);
  else if(Host->Mirror)H->DrawTexture(Host->Mirror,(F+122)*K,(Y0+125)*K,316*K,459*K,0,0,1,1,Ivory,BLEND_Additive);
  int Inspected=-1;
  for(int J=0;J<6;J++){
   const auto& G=Sheet.Kit[J];float A=F+(J<3?82:478),B=Y0+190+141*(J%3);
   bool Over=FBox2D({(A-43)*K,(B-43)*K},{(A+43)*K,(B+43)*K}).IsInside(Cursor);
   if(Over)Inspected=J;
   if(Wardrobe&&J<5&&Looks[J]){
    Hot(7020+J,A-43,B-43,86,86);
    Box(A-40,B-40,80,80,Over?Gold:Bronze);Box(A-38,B-38,76,76,Ink("161619"));
    LookTile(Looks[J]-1,J,A,B,38);
   }else ItemArt(G,A,B,39,Over?Gold:Ink(Palette[G.Quality]));
   Label(J==5?Slots[J]:G.TypeName(),A,B+58,15,Over?Gold:Ivory,1,true,137);
   if(!Wardrobe&&J<5&&Looks[J]){
    Box(A-39,B+21,78,18,Fade(Deep,.93f));
    Label(TEXT("Wardrobe"),A,B+30,12,Gold,1,true,75);
   }
  }
  Btn(252,TEXT("<"),F+202,Y0+562,46,33);Btn(253,TEXT(">"),F+312,Y0+562,46,33);
  Label(TEXT("Turn"),F+280,Y0+578,14,Dim,1);
  const auto* WornPower=!Wardrobe&&Inspected>=0?Sheet.Kit[Inspected].Legend():nullptr;
  const float Divider=Y0+(WornPower?603:610);
  Line(F+48,Divider,F+512,Divider,Bronze);
  if(Wardrobe){
   if(Inspected>=0&&Inspected<5&&Looks[Inspected]){
    Gear Costume;Costume.Slot=Inspected;Costume.Tier=(Looks[Inspected]-1)%7;Costume.Family=Looks[Inspected]>7?2:1;
    Label(Costume.BaseTitle(),F+280,Y0+637,21,Gold,1,true,452);
    Label(TEXT("Click to reveal the equipped item"),F+280,Y0+667,15,Dim,1);
   }else{
    Label(TEXT("Appearance"),F+280,Y0+637,21,Ivory,1,true);
    Label(TEXT("Your weapon and armor stay equipped"),F+280,Y0+667,15,Dim,1);
   }
  }else if(Inspected>=0){
   const auto& G=Sheet.Kit[Inspected];
   if(WornPower){
    Label(G.Title()+TEXT("  /  ")+G.BaseTitle(),F+280,Y0+615,17,Ink(Palette[G.Quality]),1,true,458);
    LegendText(WornPower->Perk,F+280,Y0+657,458,14,1);
   }else Label(G.Title(),F+280,Y0+632,20,Ink(Palette[G.Quality]),1,true,458);
   FString Summary=FString::Printf(TEXT("%s  ·  Lv %d  ·  %d %s"),Grades[G.Quality],G.Level,G.Power,G.Slot==5?TEXT("damage"):TEXT("armor"));
   if(G.Affix)Summary+=TEXT("  ·  ")+G.BonusText();
   Label(Summary,F+280,Y0+(WornPower?634:656),15,Ivory,1,false,460);
   if(Inspected<5&&Looks[Inspected])Label(TEXT("Appearance set in Wardrobe"),F+280,Y0+679,14,Dim,1);
  }else{
   Label(N(Sheet.Damage())+TEXT("  Damage        ")+N(Sheet.Armor())+TEXT("  Armor        ")+N(Sheet.HP())+TEXT("  Life"),F+280,Y0+636,19,Ivory,1,true);
   Label(TEXT("Hover worn gear to inspect it"),F+280,Y0+667,14,Gold,1,false,452);
  }
  Btn(8,TEXT("Character    C"),F+47,Y0+693,145,43,false,16);
  Btn(7000,Wardrobe?TEXT("Backpack"):TEXT("Wardrobe"),F+201,Y0+693,158,43,true,18);
  Btn(4,TEXT("Talents    T"),F+368,Y0+693,145,43,false,16);
#include "WardrobeView.inl"
  const int Used=Sheet.PackUsed();
  const int PagesInPack=FMath::Max(2,(Used+49)/50);
  PackPage=FMath::Clamp(PackPage,0,PagesInPack-1);
  Label(TEXT("Travel pack"),Q+61,Y0+42,25,Ivory,0,true,156);
  Label(N(Used)+TEXT(" / 100   ·   ")+N(Sheet.Coins)+TEXT(" silver"),Q+61,Y0+72,14,Used>=100?Gold:Dim,0,true,169);
  Label(TEXT("GROUND LOOT"),Q+243,Y0+34,12,Gold,0,true);
  Gear Favored;Favored.Family=Gear::PreferredArmor(Style);
  Label(FString(TEXT("Favored   /   "))+Sheet.Kit[5].TypeName()+TEXT("   ·   ")+Favored.FamilyName(),Q+567,Y0+34,12,Dim,2,false,222);
  const TCHAR* FloorsText[]={TEXT("All gear"),TEXT("Magic +"),TEXT("Rare +"),TEXT("Legendary")};
  Btn(9600,FloorsText[Video.LootFloor],Q+242,Y0+50,112,35,Video.LootFloor>0,15);
  Btn(9601,Video.ShowMaterials?TEXT("Materials on"):TEXT("Materials off"),Q+360,Y0+50,127,35,!Video.ShowMaterials,15);
  Btn(9602,TEXT("Reset"),Q+493,Y0+50,74,35,false,14);
  Btn(9603,TEXT("<"),Q+595,Y0+45,36,38);
  Label(N(PackPage+1)+TEXT(" / ")+N(PagesInPack),Q+674,Y0+64,17,Ivory,1,true);
  Btn(9604,TEXT(">"),Q+716,Y0+45,36,38);
  Line(Q+60,Y0+94,Q+760,Y0+94,Bronze);
  int Candidate=Selected;HoveredSlot=-1;
  for(int Cell=0;Cell<50;Cell++){
   const int I=Cell+PackPage*50;
   float A=Q+61+Cell%10*70,B=Y0+109+Cell/10*65;
   bool Over=Hot(200+Cell,A,B,65,61);
   Box(A,B,65,61,Over?Gold:I==Selected?Ivory:Ink("463c32"));Box(A+1,B+1,63,59,Fade(Deep,.97));
   if(I>=Sheet.Items.Num()&&I<Used){
    int Amount=0;
    const int Supply=MaterialAt(I,Amount);
    if(Supply<0)continue;
    if(Over)Candidate=HoveredSlot=I;
    SupplyArt(Supply,A+32,B+28,24,Ink(FieldGuide[SupplyTrade(Supply)].Color));
    Box(A+34,B+41,29,17,Fade(Deep,.93));
    Label(N(Amount),A+59,B+50,14,Gold,2,true);
    continue;
   }
   if(!Sheet.Items.IsValidIndex(I))continue;
   if(Over)Candidate=HoveredSlot=I;
   auto& G=Sheet.Items[I];auto& Old=Sheet.Kit[G.Slot];
   ItemArt(G,A+32,B+30,28,Over||I==Selected?Gold:Ink(Palette[G.Quality]));
   Box(A+36,B+41,25,17,Fade(Deep,.9));Label(N(G.Level),A+57,B+50,13,Ivory,2,true);
   if(G.Power>Old.Power){
    Box(A+2,B+2,16,17,Deep);
    Line(A+5,B+13,A+10,B+7,Leaf,2.6);Line(A+10,B+7,A+15,B+13,Leaf,2.6);
   }
  }
  if(Sheet.Items.IsValidIndex(Candidate)){
   auto& G=Sheet.Items[Candidate];auto& Old=Sheet.Kit[G.Slot];
   Hero After=Sheet;After.Kit[G.Slot]=G;
   const auto* WasPower=Old.Legend();
   const auto* NewPower=G.Legend();
   const bool ComparePowers=WasPower||NewPower;
   auto Card=[&](const Gear& GearItem,float A,bool Proposed){
    float B=Y0+446;Col Rarity=Ink(Palette[GearItem.Quality]);
    Box(A,B,341,ComparePowers?165:145,Fade(Deep,.76));Line(A,B,A+341,B,Rarity,2);
    Label(FString(Proposed?TEXT("IN PACK"):TEXT("EQUIPPED"))+TEXT("   /   ")+GearItem.FamilyName(),A+13,B+16,13,Gold,0,true,168);
    Label(FString(Grades[GearItem.Quality])+TEXT("    Lv ")+N(GearItem.Level),A+326,B+16,14,Rarity,2,true,139);
    const auto* Power=Proposed?NewPower:WasPower;
    const FString Value=N(GearItem.Power)+(G.Slot==5?TEXT(" weapon damage"):TEXT(" armor"));
    if(Power){
     Label(Power->Name,A+13,B+43,19,Rarity,0,true,314);
     Label(GearItem.BaseTitle()+TEXT("  ·  ")+Value,A+13,B+68,15,Ivory,0,true,314);
     Box(A+2,B+110,337,53,Fade(Rarity,.09f));
     LegendText(Power->Perk,A+13,B+136,314,15);
    }else{
     GearTitle(GearItem,A+13,B+54,314,19,21,Rarity);
     Label(Value,A+13,B+91,16,Ivory,0,true,314);
    }
    if(GearItem.Affix)Label(GearItem.BonusText(),A+13,B+(Power?92:117),15,Leaf,0,false,312);
   };
   Card(Old,Q+61,false);Card(G,Q+416,true);
   auto Delta=[&](float A,const TCHAR* Stat,int Was,int Now){
    int D=Now-Was;
    Label(FString(Stat)+TEXT("    ")+N(Was)+TEXT("   >   ")+N(Now)+TEXT("    (")+(D>=0?TEXT("+"):TEXT(""))+N(D)+TEXT(")"),A,Y0+(ComparePowers?630:615),17,D>0?Leaf:D<0?Ink("ff8669"):Dim,1,true,334);
   };
   Delta(Q+231,TEXT("Damage"),Sheet.Damage(),After.Damage());
   Delta(Q+587,TEXT("Armor"),Sheet.Armor(),After.Armor());
   FString Trade;
   for(int I=1;I<=4;I++){
    float Change=(After.Mod(I)-Sheet.Mod(I))*100;
    if(FMath::Abs(Change)>.01)Trade+=FString::Printf(TEXT("%+.1f%% %s   "),Change,Affixes[I]);
   }
   if(WasPower!=NewPower){
    if(WasPower)Label(FString(TEXT("Lose "))+WasPower->Name,Q+231,Y0+650,15,Ink("ffab88"),1,true,334);
    if(NewPower)Label(FString(TEXT("Gain "))+NewPower->Name,Q+587,Y0+650,15,Leaf,1,true,334);
   }else if(Trade.IsEmpty()&&After.EquippedFamily()==Sheet.EquippedFamily())Trade=TEXT("No change to bonus effects");
   if(Trade.IsEmpty()&&After.EquippedFamily()!=Sheet.EquippedFamily())Trade=TEXT("Weapon swap changes proficiency and active talents");
   if(!Trade.IsEmpty())Label(Trade,Q+410,Y0+(WasPower!=NewPower?669:ComparePowers?658:648),14,Gold,1,false,692);
  }
  int Quantity=0;
  const int Material=MaterialAt(Candidate,Quantity);
  if(Material>=0){
   const int Job=SupplyTrade(Material);
   const Col Highlight=Ink(FieldGuide[Job].Color);
   Box(Q+61,Y0+446,689,205,Fade(Deep,.76));
   Line(Q+61,Y0+446,Q+750,Y0+446,Highlight,2);
   SupplyArt(Material,Q+143,Y0+540,54,Highlight);
   Label(FString(SupplyName(Material,Quantity))+TEXT("    x")+N(Quantity),Q+231,Y0+487,26,Highlight,0,true,482);
   Label(FString(Tasks[Job].Name)+TEXT("   /   Material"),Q+231,Y0+521,17,Gold,0,true);
   Label(FieldGuide[Job].Tip,Q+231,Y0+557,16,Ivory,0,false,486);
   Label(N(Quantity)+TEXT(" / 99 per stack      ·      ")+N(Sheet.Stock(Material))+TEXT(" in your pack"),Q+231,Y0+607,16,Dim,0,false,482);
   if(Candidate==Selected){
    Btn(9605,FString(TEXT("Open "))+Tasks[Job].Name,Q+61,Y0+684,240,46,true,16);
    Btn(9606,GuildItem==Selected?TEXT("Confirm sale"):FString(TEXT("Sell stack   ·   "))+N(Quantity)+TEXT(" silver"),Q+309,Y0+684,246,46,false,16);
   }else Label(TEXT("Click a stack to select it"),Q+317,Y0+709,18,Gold,1,true);
  }else if(Candidate!=Selected||!Sheet.Items.IsValidIndex(Selected)){
   Label(TEXT("Click an item to select it"),Q+410,Y0+709,18,Gold,1,true);
  }else{
   Btn(250,BarKeys[10].IsMouseButton()?FString(TEXT("Equip")):TEXT("Equip    ")+KeyText(10),Q+61,Y0+684,151,46,true,15);
   if(Sheet.Items[Selected].Bound())Label(TEXT("Bound weapon"),Q+246,Y0+708,18,Gold);
   else{
    Btn(4850,GuildItem==Selected?TEXT("Confirm"):TEXT("Salvage"),Q+219,Y0+684,146,46,GuildItem==Selected);
    if(Sheet.Items[Selected].Power>0)Btn(251,FString(ResolveKey(EKeys::R)==10?TEXT("Sell     ·     "):TEXT("Sell    R     ·     "))+N(Sheet.Items[Selected].Power*2)+TEXT(" silver"),Q+372,Y0+684,212,46);
   }
  }
  Btn(1,TEXT("Close    Esc"),Q+595,Y0+684,150,46);
  return;
 }
 auto PracticeBar=[&](int Family){
  int Rank=Sheet.RankOf(Family);
  return Rank==99?1.f:(Sheet.Practice(Family)-Hero::PracticeAt(Rank))/float(Hero::PracticeAt(Rank+1)-Hero::PracticeAt(Rank));
 };
 auto PracticeLeft=[&](int Family){
  int Rank=Sheet.RankOf(Family);
  return Rank==99?FString(TEXT("Mastered")):N(Hero::PracticeAt(Rank+1)-Sheet.Practice(Family))+TEXT(" XP to rank ")+N(Rank+1);
 };
 if(Menu==Tree){
#include "MonkTalents.inl"
#include "LedgerUI.inl"
  DrawBindPopup();
  return;
 }
 Panel(L,T,1144,706,true);
 const TCHAR* Titles[]={TEXT(""),TEXT(""),TEXT("Settings"),TEXT("Equipment"),TEXT("Talents & skills"),TEXT("Creative mode"),TEXT(""),TEXT("Character"),TEXT("World map"),TEXT("Market"),TEXT("Quest journal"),TEXT("Trades & prayer")};
 Label(FString(TEXT("M I L L   R O A D     /     "))+Regions[Region],L+93,T+37,13,Gold,0,true);
 if(Trial&&Menu==Journal)Label(PreviewAll()?TEXT("TRIAL   /   ALL SKILLS   /   SAVING OFF"):TEXT("TRIAL   /   RANKS ON   /   SAVING OFF"),L+860,T+32,13,Gold,2,true);
 if(Menu==Journal||Menu==Guild){
  TradeIcon(Menu==Journal?14:15,L+92,T+52,49,Bronze);
  Label(Titles[Menu],L+157,T+78,32,Ivory,0,true);
 }else Label(Titles[Menu],L+93,T+81,34,Ivory,0,true);
 Btn(Menu==Options?7:1,TEXT("Back     Esc"),L+893,T+43,156,45);
 Line(L+45,T+118,L+1099,T+118,Bronze);Gem(M,T+118,6,Gold,1.6);
 if(Menu==Options){
  const TCHAR* Tabs[]={TEXT("Display"),TEXT("Graphics"),TEXT("Sound & controls"),TEXT("World detail"),TEXT("HUD")};
  const TCHAR* Names[]={TEXT("Window mode"),TEXT("Resolution"),TEXT("Render scale"),TEXT("Frame rate limit"),TEXT("Vertical sync"),TEXT("Field of view"),TEXT("Quality preset"),TEXT("Shadow quality"),TEXT("Anti-aliasing"),TEXT("Effects & processing"),TEXT("Master volume"),TEXT("Music & ambience"),TEXT("Look sensitivity"),TEXT("Invert vertical look"),TEXT("View distance"),TEXT("Grass & flowers"),TEXT("Water detail"),TEXT("Volumetric fog"),TEXT("Wind trails"),TEXT("Texture quality")};
  const TCHAR* ModeNames[]={TEXT("Fullscreen"),TEXT("Borderless"),TEXT("Windowed")};
  auto Toggle=[](int A){return A?TEXT("On"):TEXT("Off");};
  const TCHAR* RangeText[]={TEXT("700 m"),TEXT("1.1 km"),TEXT("1.65 km"),TEXT("2.6 km")};
  const TCHAR* GrassText[]={TEXT("34 m"),TEXT("61 m"),TEXT("92 m"),TEXT("136 m")};
  const bool WorldMatch=Edit.Range==Edit.Quality&&Edit.Grass==Edit.Quality&&Edit.Sea==Edit.Quality&&Edit.Mist==Edit.Quality&&Edit.Texture==Edit.Quality&&Edit.Breeze==(Edit.Quality>0);
  FString Values[]={ModeNames[Edit.Mode],N(Edit.Size.X)+TEXT(" x ")+N(Edit.Size.Y),N(Edit.Scale)+TEXT("%"),Edit.FPS?N(Edit.FPS)+TEXT(" FPS"):FString(TEXT("Unlimited")),Toggle(Edit.Sync),N(Edit.FOV)+TEXT(" degrees"),WorldMatch&&Edit.Effects==Edit.Quality&&Edit.AA==Edit.Quality&&Edit.Shadows==Edit.Quality?QualityNames[Edit.Quality]:TEXT("Custom"),QualityNames[Edit.Shadows],Edit.AA==0?TEXT("Off"):Edit.AA==1?TEXT("FXAA"):Edit.AA==2?TEXT("TAA High"):TEXT("TAA Epic"),QualityNames[Edit.Effects],N(Edit.Volume)+TEXT("%"),N(Edit.Music)+TEXT("%"),N(Edit.Sensitivity)+TEXT("%"),Toggle(Edit.Invert),RangeText[Edit.Range],GrassText[Edit.Grass],QualityNames[Edit.Sea],Edit.Mist?QualityNames[Edit.Mist]:TEXT("Off"),Toggle(Edit.Breeze),QualityNames[Edit.Texture]};
  for(int I=0;I<OptionTabs;I++)Btn(50+I,Tabs[I],L+46,T+150+I*54,268,45,I==Tab,18);
  Line(L+344,T+156,L+344,T+557,Bronze);
  const int First=OptionRows[Tab];
  if(Tab==HudTab){
#include "HudOptions.inl"
  }else{
   Label(TEXT("CURRENT OUTPUT"),L+46,T+444,14,Gold,0,true);
   Label(N(X)+TEXT(" x ")+N(Y),L+46,T+478,26,Ivory,0,true);
   Label(N(Video.Scale)+TEXT("%  render scale"),L+46,T+515,17,Dim);
   Label(TEXT("Native at 100%"),L+46,T+544,16,Leaf);
  }
  for(int J=0;Tab!=HudTab&&J<OptionRows[Tab+1]-First;J++){
   int I=J+First;float B=T+151+J*65;
   Box(L+374,B,723,56,I==Row?Ink("443027"):Ink("231f1e"));
   if(I==Row)Box(L+374,B,3,56,Gold);
   Label(Names[I],L+397,B+28,18,I==Row?Ivory:Dim);
   Btn(100+2*I,TEXT("<"),L+802,B+7,43,42);
   Btn(101+2*I,TEXT(">"),L+1045,B+7,43,42);
   Label(Values[I],L+945,B+28,18,Gold,1,true);
   if(I==2||I==10||I==11||I==12)Meter(L+808,B+50,270,5,I==2?Edit.Scale*.01:I==10?Edit.Volume*.01:I==11?Edit.Music*.01:Edit.Sensitivity/240.,Gold);
  }
  if(Tab==3){
   const TCHAR* Help[]={TEXT("Terrain range also scales buildings, trees and distant encounters."),TEXT("Shorten meadow distance first on lower-power systems."),TEXT("Controls ripples, wind texture and offshore foam."),TEXT("Reduce fog for faster rendering of light shafts."),TEXT("Fine ribbons trace passing gusts outdoors."),TEXT("Sets Unreal texture filtering and streaming quality.")};
   Label(Help[FMath::Clamp(Row-14,0,5)],L+376,T+566,16,Dim);
  }
  if(Tab==0)Label(TEXT("Borderless uses the desktop resolution. Changing resolution selects a window."),L+376,T+566,16,Dim);
  if(Tab==1){Label(TEXT("Shadows and effects change scenery lighting and atmospheric detail."),L+377,T+472,17,Dim);Label(TEXT("For sharper edges, try FXAA or turn anti-aliasing off."),L+377,T+508,17,Dim);}
  Btn(8050,TEXT("Key bindings"),L+609,T+43,256,45,false,17);
  Line(L+45,T+599,L+1099,T+599,Bronze);
  Label(TEXT("Tab   Switch section     /     Arrows   Adjust"),L+93,T+647,16,Dim);
  Btn(903,Tab==HudTab?TEXT("Reset HUD"):TEXT("Defaults"),L+605,T+624,178,47);
  Btn(900,TEXT("Apply changes    Enter"),L+797,T+624,254,47,true);
 }else if(Menu==Lab){
#include "WorkshopUI.inl"
 }else if(Menu==Stats){
#include "LedgerStats.inl"
 }else if(Menu==Journal){
  Btn(3503,TEXT("Quests"),L+413,T+54,129,40,!ShowContracts,17);
  Btn(3504,TEXT("Slayer"),L+550,T+54,126,40,ShowContracts,17);
  Btn(3505,Story::Tracker(*this)?TEXT("Tracker   On"):TEXT("Tracker   Off"),L+699,T+54,165,40,Story::Tracker(*this),16);
  auto DrawJournal=[&](){
   if(ShowContracts){
#include "QuestUI.inl"
   }else{
#include "QuestJournal.inl"
   }
  };
  DrawJournal();
 }else if(Menu==Guild){
#include "GuildUI.inl"
 }
}
