#include "Road.h"
using namespace Road;

// CSV coordinates match Placement Studio (east, north in metres). Keep the
// shipped table intact until a complete, compatible override has been read.
bool FRoadGame::LoadRoutes(const FString& File,bool Edits){
 TArray<FString> Lines;
 FString Report;
 auto Warn=[&](const FString& Reason){
  ROAD_LOG(Warning,TEXT("ROAD patrol %s"),*Reason);
  Report+=Reason+LINE_TERMINATOR;
 };
 auto Finish=[&](bool OK){
  if(Edits){
   Report+=OK?TEXT("Applied to this solo session. Reopen the game after edits."):TEXT("Draft rejected. Using the original layout.");
   FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("PatrolReview.txt")));
  }
  return OK;
 };
 if(!FFileHelper::LoadFileToStringArray(Lines,*File)||Lines.Num()<FirstWanderer+1||Lines.Num()>513||
    Lines[0]!=TEXT("id,tier,post,name,east,north,to_east,to_north,level,roles,enabled")||(Edits&&Lines.Num()<=Roadside.Num())){
  Warn(TEXT("Expected the Placement Studio header and complete route list (up to 512 rows)."));return Finish(false);
 }
 TArray<Company> Proposed;
 for(int Id=0;Id<Lines.Num()-1;Id++){
  TArray<FString> Cells;
  Lines[Id+1].ParseIntoArray(Cells,TEXT(","),false);
  Company R{};
  auto Parse=[&](){
   if(Cells.Num()!=11)return false;
   for(int K:{0,1,2,4,5,6,7,8,10}){
    if(!Cells[K].IsNumeric()||Cells[K].Len()>12)return false;
    if((K<3||K>7)&&Cells[K].Contains(TEXT(".")))return false;
   }
   R.Tier=FCString::Atoi(*Cells[1]);R.Post=FCString::Atoi(*Cells[2]);
   R.Name=Cells[3].TrimStartAndEnd();R.Level=FCString::Atoi(*Cells[8]);R.Roles=Cells[9];
   R.Enabled=Cells[10]==TEXT("1");
   if(!R.Enabled&&Cells[10]!=TEXT("0"))return false;
   if(Cells[0]!=FString::FromInt(Id)||R.Tier<0||R.Tier>6||R.Level<1||R.Level>99)return false;
   if(R.Name.IsEmpty()||R.Name.Len()>38||R.Name.Contains(TEXT("\""))||R.Roles.Len()<1||R.Roles.Len()>7)return false;
   for(TCHAR Letter:R.Roles)if(!FCString::Strchr(TEXT("SGMWBX"),Letter))return false;
   const int Expected=(Id<4|| (Id>=24&&Id<FirstWanderer))?Id%4:-1;
   if(R.Post!=Expected||(Expected>=0&&(!R.Enabled||R.Tier!=(Id<4?0:1+(Id-24)/4))))return false;
   auto XY=[&](int Start){return V(FCString::Atod(*Cells[Start+1])*100.,FCString::Atod(*Cells[Start])*100.,0);};
   R.From=XY(4);R.To=XY(6);
   const double Span=(R.From-R.To).Size();
   return R.From.GetAbsMax()<=259900&&R.To.GetAbsMax()<=259900&&Span<=4000.01&&(R.Post<0||Span>=99.99);
  };
  if(!Parse()){Warn(FString::Printf(TEXT("Invalid data at line %d."),Id+2));return Finish(false);}
  const bool Shipped=Roadside.IsValidIndex(Id);
  if(Edits&&R.Enabled&&(!Shipped||Roadside[Id].From!=R.From||Roadside[Id].To!=R.To||Roadside[Id].Roles!=R.Roles)){
   // Check the full travel line and lateral clearance against the live walk mesh.
   const V Axis=R.Axis(),Across=Up^Axis;
   const V A=R.Post<0?R.From:R.From-Axis*320;
   const V B=R.Post<0?R.To:R.From+Axis*2420;
   const int StepsOnRoute=FMath::Max(1,FMath::CeilToInt((B-A).Size()/140.));
   bool Safe=true;
   for(int Lane:{-1,0,1}){
    double Prev=0;
    const double Width=R.Post<0?(R.Roles.Len()-1)*107.:295.;
    for(int K=0;K<=StepsOnRoute;K++){
     const V Here=Ground(FMath::Lerp(A,B,double(K)/StepsOnRoute)+Across*(Width*Lane));
     if(Here.Z< -650||(K&&FMath::Abs(Here.Z-Prev)>105))Safe=false;
     Prev=Here.Z;
    }
   }
   if(!Safe){
    Warn(FString::Printf(TEXT("Group %d (%s) crosses water or a steep step. %s"),Id,*R.Name,
      Shipped?TEXT("Restored shipped row."):TEXT("Skipped added row.")));
    if(Shipped)R=Roadside[Id];else R.Enabled=false;
   }
  }
  Proposed.Add(MoveTemp(R));
 }
 Roadside=MoveTemp(Proposed);
 return Finish(true);
}

void FRoadGame::CopperRoutes(){
 if(CopperFirst>=0||Sites.Num()+FirstWanderer>256)return;
 if(!LoadRoutes(FPaths::ProjectContentDir()/TEXT("FieldArt/Patrols.csv"),false)){
  ROAD_LOG(Error,TEXT("ROAD missing patrol data"));return;
 }
 const FString Draft=FPaths::ProjectSavedDir()/TEXT("Patrols.csv");
 if(FPaths::FileExists(Draft))LoadRoutes(Draft,true);
 CopperFirst=Sites.Num();
 for(int N=0;N<Roadside.Num();N++){
  const auto& R=Roadside[N];
  Site& Spot=Sites.AddDefaulted_GetRef();
  Spot.Tier=R.Tier;Spot.At=Ground(R.Center());Spot.Name=R.Name;
  Spot.Kind=R.Post>=0?3:N<FirstWanderer?8:RoamingSite;
  if(R.Post<0)continue;
  OutpostArt(R.Post,Spot.At,R.To,R.Tier);
  auto* Crate=Part(Host,19*32);Crate->SetWorldLocation(Spot.At);
  Spot.Lid=Part(Host,21*32);Spot.Lid->SetWorldLocation(Spot.At+Up*42);
  Crate->SetCullDistance(10600);Spot.Lid->SetCullDistance(10600);
 }
 ROAD_LOG(Display,TEXT("ROAD routes %d companies from site %d"),Roadside.Num(),CopperFirst);
}

void FRoadGame::CopperSpawn(int Index){
 const int N=Index-CopperFirst;
 const auto& R=Roadside[N];const Site& Spot=Sites[Index];
 const V Axis=R.Axis(),Across=Up^Axis;
 const bool Post=R.Post>=0;
 const int Count=R.Roles.Len();
 static const TCHAR* Clans[]={TEXT("Briar"),TEXT("Orchard"),TEXT("Gilt"),TEXT("Rime"),TEXT("Thorn"),TEXT("Vesper"),TEXT("Cinder")};
 for(int J=0;J<Count;J++){
  const TCHAR Role=R.Roles[J];bool Beast=Role=='W'||Role=='B'||Role=='X';
  const double Lane=J%2==0?-1.:1.;
  V Mark=Spot.At;
  if(Post){
   // A picket on the road, paired flankers and a protected rear rank.
   const double Out[]={1200,755,706,240,195,-237,-281};
   Mark+=Axis*Out[J]+Across*Lane*(J==0?83:220+27*(J%3));
  }else if(Count>1||N<FirstWanderer)Mark+=Across*(J-(Count-1)*.5)*213+Axis*Lane*128;
  Spawn(Beast?1:2,Role=='M'?2:Role=='G'?1:0,R.Level,Index+100,Mark.Y*.01f,Mark.X*.01f);
  Unit& U=Units.Last();U.SiteId=Index;U.Yaw=Axis.Rotation().Yaw;U.Phase=N*.61f+J*1.3f;
  if(R.Tier==0&&Role!='X')U.Epithet=Role=='W'?TEXT("Briar wolf"):Role=='B'?TEXT("Tusk boar"):Role=='M'?TEXT("Bell hexer"):Role=='G'?TEXT("Shield warden"):TEXT("Road reaver");
  else U.Epithet=FString(Clans[R.Tier])+(Role=='W'?TEXT(" wolf"):Role=='B'?TEXT(" boar"):Role=='X'?TEXT(" ironstinger"):Role=='M'?TEXT(" seer"):Role=='G'?TEXT(" guard"):TEXT(" outrider"));
  if(Beast){U.ModelId=Role=='B'?26:Role=='X'?27:9;Dress(U);}
  else if(R.Tier>=5&&Role!='M'){U.ModelId=30;Dress(U);}
  if(Post&&J==Count-1){U.Max*=1.34f;U.HP=U.Max;U.Epithet=Spot.Name+TEXT(" keeper");}
 }
}

V FRoadGame::CopperPatrol(const Unit& U)const{
 const int N=U.SiteId-CopperFirst;
 const auto& R=Roadside[N];
 if(R.Post>=0)return U.Home+(Up^R.Axis())*S(Time*.39f+U.Phase)*95;
 // Group members share the route, with a small stagger at turns.
 return U.Home+(R.To-R.From)*(.5*S(Time*.097f+N*2.4f+.036f*U.Phase));
}

#include "UnrealClient.h"

// Trial only. Exercise real encounter streaming, clear a guarded cache and
// compare entry-level damage to enemy health without touching a live slot.
void FRoadGame::CopperProof(){
 constexpr int Posts=4;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD copper failed at %d / %s"),Frame,Why);
 };
 auto Shot=[&](int N){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Copper-%d.png"),N)),false,false);
 };
 if(Frame==4){
  TrialBuild(0,0);Sandbox.Freeze=true;Sandbox.Immortal=true;
  Check(CopperFirst>0&&Sites.Num()==CopperFirst+Roadside.Num(),TEXT("append-only index layout"));
  Hero Saved;
  if(SlotUsed(1))Check(SlotInfo(1,Saved),TEXT("existing character readable"));
  {
   TGuardValue<bool> NormalSave(Trial,false);
   TGuardValue<int> RoundTrip(Frame,1290);
   Sheet.Forage[0]=3;Sheet.Forage[1]=5;Sheet.Forage[2]=8;
   Save(false);
   Sheet.Forage[0]=Sheet.Forage[1]=Sheet.Forage[2]=0;
   Save(true);
   Check(Sheet.Forage[0]==3&&Sheet.Forage[1]==5&&Sheet.Forage[2]==8,TEXT("wild supplies saved"));
  }
  const Hero Base;
  ROAD_LOG(Display,TEXT("ROAD copper starter hit %d vs wolf %.1f, copper trial %d"),Base.Damage(),Units[1].Max,Sheet.Damage());
  int Total=0;
  for(int N=0;N<24;N++){
   const int Id=CopperFirst+N;
   auto& Spot=Sites[Id];
   Units[0].Body->SetActorLocation(Spot.At+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
   SurveyIn=0;Survey(.02f);
   int Count=0;
   for(const auto& E:Units)if(E.SiteId==Id){
    ++Count;
    if(E.Home.Z<-700||Region!=0||FMath::Abs(Ground(CopperPatrol(E)).Z-E.Home.Z)>495)
     ROAD_LOG(Error,TEXT("ROAD copper unsuitable %s region %d %s"),*Spot.Name,Region,*E.Home.ToString());
   }
   Check(Count==Roadside[N].Roles.Len(),TEXT("company size"));
   Check((Spot.Lid!=nullptr)==(N<Posts),TEXT("cache placement"));
   Total+=Count;
  }
  ROAD_LOG(Display,TEXT("ROAD copper %d posts, %d companies, %d enemies"),Posts,24,Total);
 }
 if(Frame>=6&&Frame<126){
  const int N=(Frame-6)/30,T=(Frame-6)%30,Id=CopperFirst+N;
  const V Toward=Roadside[N].Axis(),Center=Sites[Id].At;
  if(!T){
   Travel(Id);SurveyIn=0;
   Check(V::Dist2D(Units[0].Feet(),Center)>2300&&(Dir(Yaw)|Toward)<-.98,TEXT("safe approach"));
   Units[0].Body->SetActorLocation(Ground(Center+Toward*(N==2?1270:1700))+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
   Units[0].Yaw=Yaw=(-Toward).Rotation().Yaw;Pitch=N==2?-17:-12;Zoom=N==2?295:455;Snap=true;ToastTime=0;
  }
  if(T==24)Shot(N);
  if(T==26&&N==0){
   Units[0].Body->SetActorLocation(Center+Up*101,false,nullptr,ETeleportType::TeleportPhysics);
   WorkTarget=-1;NearSite=Id;Use();Check(!Discovered(Id),TEXT("sealed"));
   for(int J=1;J<Units.Num();J++)if(Units[J].SiteId==Id)Hit(J,99999,Front,0);
   Loot.RemoveAll([](const Drop& L){L.Orb->DestroyComponent();return true;});
   WorkTarget=-1;NearSite=Id;Use();Check(Discovered(Id)&&Loot.FilterByPredicate([](const Drop& L){return !L.Material();}).Num()==2,TEXT("cache unlock"));
  }
 }
 if(Frame==128)SetPage(Chart);
 if(Frame==137)Shot(4);
 if(Frame==142){
  SetPage(Play);Travel(2);Survey(.02f);
  for(auto& E:Units)Check(E.SiteId<CopperFirst,TEXT("retire away from region"));
  ROAD_LOG(Display,TEXT("ROAD copper complete"));FPlatformMisc::RequestExit(false);
 }
}
