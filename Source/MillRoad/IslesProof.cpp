#include "Road.h"
#include "UnrealClient.h"
using namespace Road;

void FRoadGame::IslesProof(){
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD isles failed %d %s"),Frame,Why);
 };
 auto Shot=[&](int T,int N){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Isles-%d-%d.png"),T,N)),false,false);
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("IslesBench"))){
  // Cross from one region to the next through the normal travel and stream
  // paths. Report settled play separately from the cost of fast travel.
  static double Last=0;
  static TArray<double> Costs;
  static int Near=0,Miss=0;
  if(Frame<4)return;
  const int T=1+(Frame-4)/195,BeatFrame=(Frame-4)%195;
  if(T>6){ROAD_LOG(Display,TEXT("ROAD isles benchmark complete"));FPlatformMisc::RequestExit(false);return;}
  if(!BeatFrame){
   if(T==1){TrialBuild(6,1);Sandbox.Immortal=true;}
   Travel(PostStart(T)+2);
   const auto& GateSite=Sites[PostStart(T)+2];
   auto Dirt=Ground(GateSite.At+Roadside[PostStart(T)+2-CopperFirst].Axis()*1660);
   Units[0].Body->SetActorLocation(Dirt+Up*96,false,nullptr,ETeleportType::TeleportPhysics);
   Pitch=-13;Zoom=480;ToastTime=0;
   Near=Miss=0;Costs.Reset();
  }
  const double Now=FPlatformTime::Seconds();
  if(BeatFrame>=45){
   Costs.Add((Now-Last)*1000.);
   for(int K=1;K<Units.Num();K++){
    auto& U=Units[K];
    if(U.Dead()||U.Body->IsHidden()||V::DistSquared(U.Feet(),Units[0].Feet())>1800.*1800.)continue;
    Near++;Miss+=int(U.LastPosedFrame!=Frame-1);
   }
  }
  Last=Now;
  if(BeatFrame==194){
   Costs.Sort();
   ROAD_LOG(Display,TEXT("ROAD isles bench %s samples %d median %.2f ms p95 %.2f ms near %d misses %d"),Regions[T],Costs.Num(),Costs[75],Costs[142],Near,Miss);
   Check(Miss==0&&Near>0,TEXT("nearby animation at full rate"));
  }
  return;
 }
 if(Frame==4){
  TrialBuild(6,1);Sandbox.Freeze=true;Sandbox.Immortal=true;
  Check(CopperFirst==128&&Roadside.Num()>=252&&Sites.Num()==CopperFirst+Roadside.Num(),TEXT("append after atlas"));
  Check(!Discover(CopperFirst+FirstWanderer)&&!Discover(Sites.Num()-1),TEXT("transient discovery"));
  if(FParse::Param(FCommandLine::Get(),TEXT("RouteEditProof"))){
   Check(Roadside.Num()==254&&Roadside[48].Level==35&&!Roadside[49].Enabled&&Roadside[50].Level!=66,TEXT("edits and fallbacks"));
   Travel(CopperFirst+252);Survey(.01f);
   int Count=0;
   for(auto& E:Units)if(E.SiteId==CopperFirst+252){Check(E.Level==35,TEXT("additional level"));++Count;}
   Check(Count==3&&!Roadside[253].Enabled,TEXT("new group and water rejection"));
   ROAD_LOG(Display,TEXT("ROAD isles editor complete"));FPlatformMisc::RequestExit(false);return;
  }
  int Live=0,Peak=0;
  for(int N=24;N<Roadside.Num();N++){
   const int Id=CopperFirst+N;
   const auto& R=Roadside[N];const auto& Spot=Sites[Id];
   Travel(Id);SurveyIn=0;Survey(.02f);
   int Count=0;
   for(auto& E:Units)if(E.SiteId==Id){
    ++Count;Check(E.Level>=Floors[R.Tier]&&E.Level<Floors[R.Tier+1]&&E.Hunt<0,TEXT("level and no quest promotion"));
    double Prior=0;
    for(int Point=0;Point<=20;++Point){
     const double Sign=(Point-10)*.1;
     const auto At=Ground(E.Home+(R.Post<0?(R.To-R.From)*(.5*Sign):V::ZeroVector));
     if(At.Z<-625||FMath::Abs(At.Z-E.Home.Z)>409||Region!=R.Tier||(Point&&FMath::Abs(At.Z-Prior)>100)){
      ROAD_LOG(Error,TEXT("ROAD isles terrain row %d zone %d home %s at %s"),N,Region,*E.Home.ToString(),*At.ToString());
      break;
     }
     Prior=At.Z;
    }
   }
   Check(Count==R.Roles.Len(),TEXT("formation"));Live+=Count;Peak=FMath::Max(Peak,Units.Num());
   Check((Spot.Lid!=nullptr)==(R.Post>=0),TEXT("chest ownership"));
   if(R.Post>=0)Check(V::Dist2D(Units[0].Feet(),Spot.At)>2300&&(Dir(Yaw)|R.Axis())<-.98,TEXT("gate arrival"));
  }
  ROAD_LOG(Display,TEXT("ROAD isles %d companies %d enemies peak %d"),Roadside.Num()-24,Live,Peak);
  Check(Peak<95,TEXT("active budget"));
 }
 if(Frame==5&&FParse::Param(FCommandLine::Get(),TEXT("RouteSurvey"))){FPlatformMisc::RequestExit(false);return;}
 if(Frame>=6&&Frame<6+6*140){
  int T=1+(Frame-6)/140,K=(Frame-6)%140,J=K/30,F=K%30;
  if(J<4){
   int Id=PostStart(T)+J;auto& Spot=Sites[Id];
   if(F==0){
    Travel(Id);const V Face=Roadside[Id-CopperFirst].Axis();
    Units[0].Body->SetActorLocation(Ground(Spot.At+Face*1640)+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
    Units[0].Yaw=Yaw=(-Face).Rotation().Yaw;Pitch=-15;Zoom=505;Snap=true;ToastTime=0;
   }
   if(F==22){Check(Region==T,TEXT("correct region"));Shot(T,J);}
   if(F==25&&J==0){
    Units[0].Body->SetActorLocation(Spot.At+Up*101,false,nullptr,ETeleportType::TeleportPhysics);
    WorkTarget=-1;NearSite=Id;Use();Check(!Discovered(Id),TEXT("sealed"));
    for(int I=1;I<Units.Num();I++)if(Units[I].SiteId==Id)Hit(I,99999,Front,0);
    Loot.RemoveAll([](const Drop& L){L.Orb->DestroyComponent();return true;});
    NearSite=Id;Use();
    Check(Discovered(Id)&&Loot.FilterByPredicate([](const Drop& L){return !L.Material();}).Num()==2&&Loot.Last().Item.Tier==T,TEXT("tier cache"));
    NearSite=-1;
   }
  }else if(K==120)SetPage(Chart);
  else if(K==131)Shot(T,4);
  else if(K==139)SetPage(Play);
 }
 if(Frame==850){
  Travel(0);SurveyIn=0;Survey(.02f);
  for(auto& U:Units)Check(U.SiteId<CopperFirst+24,TEXT("retirement"));
  ROAD_LOG(Display,TEXT("ROAD isles complete"));FPlatformMisc::RequestExit(false);
 }
}
