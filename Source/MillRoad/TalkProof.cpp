#include "Road.h"
#include "Story.h"
#include "UnrealClient.h"
using namespace Road;
void FRoadGame::TalkProof(){
 static int Failures=0;
 static TSet<uint32> Timbres;
 static TSet<int> Durations;
 static TSet<FString> Names,Replies;
 static TSet<const UStaticMesh*> LocalFaces[7],WitnessFaces;
 auto Check=[](bool Good,const TCHAR* What,int Role){
  if(!Good){++Failures;ROAD_LOG(Error,TEXT("ROAD talk failed %s speaker=%d"),What,Role);}
 };
 if(Frame==4){
  TrialBuild(0,0);Sandbox.Passive=true;Sandbox.Immortal=true;
  Failures=0;Timbres.Reset();Durations.Reset();Names.Reset();Replies.Reset();
  for(auto& Faces:LocalFaces)Faces.Reset();
  WitnessFaces.Reset();
  Check(Merchants.Num()==SpeakerCount,TEXT("every local has a voice"),-1);
  TSet<uint32> Calls;
  for(int Kind=0;Kind<6;++Kind){
   WildCall(Kind,.3f);
   auto* Sample=Samples.Find(FString::Printf(TEXT("wild%d"),Kind));
   Check(Sample&&Sample->Channels==1&&Sample->Bytes.Num()>28000&&Sample->Bytes.Num()<88200,TEXT("animal sound"),Kind);
   if(!Sample)continue;
   int Peak=0;
   for(int I=0;I<Sample->Bytes.Num()-1;I+=2){
    int16 Val;
    FMemory::Memcpy(&Val,Sample->Bytes.GetData()+I,2);
    Peak=FMath::Max(Peak,FMath::Abs(int(Val)));
   }
   Check(Peak>=3500&&Peak<=18000,TEXT("animal peak"),Kind);
   Calls.Add(FCrc::MemCrc32(Sample->Bytes.GetData(),Sample->Bytes.Num()));
  }
  Check(Calls.Num()==6,TEXT("animal variations"),-1);
  ROAD_LOG(Display,TEXT("ROAD talk wildlife sounds=%d"),Calls.Num());
 }
 if(Frame<6)return;
 const int Id=(Frame-6)/16,T=(Frame-6)%16;
 if(Id>=SpeakerCount){
  Check(Timbres.Num()==SpeakerCount&&Durations.Num()>=15,TEXT("distinct voices and cadences"),Id);
  Check(WitnessFaces.Num()==7,TEXT("distinct main quest portraits"),Id);
  Check(Names.Num()==SpeakerCount&&Replies.Num()==SpeakerCount*2,TEXT("personal names and replies"),Id);
  Check(Menu==Play,TEXT("returned to play"),Id);
  ROAD_LOG(Display,TEXT("ROAD talk complete failures=%d voices=%d cadences=%d"),Failures,Timbres.Num(),Durations.Num());
  FPlatformMisc::RequestExit(false);return;
 }
 const int Tier=Id>=ShareVoice?Id-ShareVoice:Id<6?0:1+(Id-6)/8;
 const int Role=Id>=ShareVoice?8:Id<6?Id:(Id-6)%8;
 if(T==0){
  V Feet=Hunts[Tier].Mentor-Front*184;
  if(Role==8)Feet=Story::Destination(*this,Tier*10);
  else if(!Role||Role==6){
   for(const auto& Spot:Sites)if(Spot.Kind==(Role==6?6:1)&&Spot.Tier==Tier){Feet=Spot.At;break;}
  }else if(Role!=5){
   for(const auto& R:Rooms)if(R.Role==(Role==7?5:Role)&&Sites[R.SiteIndex].Tier==Tier){Feet=R.Floor;break;}
  }
  Units[0].Body->GetCharacterMovement()->StopMovementImmediately();
  Units[0].Body->SetActorLocation(Feet+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  Snap=true;Held.Reset();SurveyIn=0;
 }
 if(T==5){
  TalkHint();Use();
  Check(Menu==Conversation&&Talk.Role==Role&&Talk.Tier==Tier&&Talk.Voice==Id&&!Talk.Line.IsEmpty()&&Hint.Contains(Talk.Name),TEXT("interact"),Id);
  if(Menu!=Conversation)return;
  Names.Add(Talk.Name);
  if(Role==5)Check(Talk.Name==Hunts[Tier].Master,TEXT("named slayer master"),Id);
  if(Role==8)Check(Talk.Name==Story::GiverName(Tier*10)&&Story::NearGiver(*this,Tier*10),TEXT("named story giver"),Id);
  const auto* Head=Merchants[Talk.Speaker].Mesh[3];
  const UStaticMesh* Face=Head?Head->GetStaticMesh():nullptr;
  bool Painted=false;
  if(!Tier&&Role!=8)Painted=Face&&Face==Host->Parts.FindRef(71*32+Role);
  else if(Face)for(int Ward=170;Ward<176;++Ward)for(int Shape=0;Shape<6;++Shape)
   if(Face==Host->Parts.FindRef(Ward*32+Shape))Painted=true;
  Check(Painted,TEXT("local portrait mesh"),Id);
  Check(!LocalFaces[Tier].Contains(Face),TEXT("distinct face in this region"),Id);
  LocalFaces[Tier].Add(Face);
  if(Role==8)WitnessFaces.Add(Face);
  const int Chars=Talk.Shown;
  TalkTick(.01f);
  Check(Talk.Beats==1&&Talk.Shown>Chars,TEXT("onset"),Id);
  for(int I=0;I<8;++I)TalkTick(.05f);
  Check(Talk.Beats>=2&&Talk.Beats<=7&&Talk.Shown<Talk.Line.Len(),TEXT("sync"),Id);
  TalkInput(EKeys::SpaceBar);
  const int BeforeSkip=Talk.Beats;
  TalkTick(.05f);
  Check(Talk.Shown==Talk.Line.Len()&&Talk.Beats==BeforeSkip,TEXT("skip"),Id);
  Button(9001);
  Check(Talk.Topic==1&&!Talk.Shown,TEXT("question"),Id);
  Replies.Add(Talk.Line);
  int Ticks=0;
  while(Talk.Shown<40&&Ticks<300){TalkTick(.01f);Ticks++;}
  Durations.Add(Ticks);
  ROAD_LOG(Display,TEXT("ROAD talk voice=%s ticks40=%d syllables=%d"),*Talk.Name,Ticks,Talk.Beats);
  TalkBeat(0);
  auto* Clip=Samples.Find(FString::Printf(TEXT("talk%dv0"),Id));
  Check(Clip&&Clip->Channels==1&&Clip->Bytes.Num()>8100&&Clip->Bytes.Num()<21200,TEXT("audio format"),Id);
  if(Clip){
   const auto& Data=Clip->Bytes;
   int Peak=0;
   for(int I=0;I<Data.Num()-1;I+=2){
    int16 Value;
    FMemory::Memcpy(&Value,Data.GetData()+I,2);
    Peak=FMath::Max(Peak,FMath::Abs(int(Value)));
   }
   Check(Peak>2000&&Peak<18000,TEXT("audio peak"),Id);
   Timbres.Add(FCrc::MemCrc32(Data.GetData(),Data.Num()));
  }
  TalkButton(9004);
 }
 if(T==9)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Talk-%d.png"),Id)),false,false);
 if(T==11&&Menu==Conversation){
  TalkInput(EKeys::Two);
  Check(Talk.Topic==2&&!Talk.Shown,TEXT("second question"),Id);
  Replies.Add(Talk.Line);
  if(Role==5){
   const int Saved=Sheet.Ledger[QFinished];
   Sheet.Ledger[QFinished]|=1<<Tier;
   TalkLine(2);
   Check(!Talk.Line.IsEmpty(),TEXT("thanks after quest"),Id);
   Sheet.Ledger[QFinished]=Saved;
  }
  TalkInput(EKeys::Escape);
  Check(Menu==Play&&Talk.Speaker<0,TEXT("farewell"),Id);
 }
 if(T==13){
  Use();
  Check(Menu==Conversation,TEXT("reopen"),Id);
  if(Role==8){
   const int Job=Tier*10;
   TalkInput(EKeys::Enter);
   Check(Menu==Conversation&&Talk.Topic==10+Job&&Talk.Line==Story::Jobs[Job].Request&&Story::State(*this,Job)==0,TEXT("hear offer in person"),Id);
   TalkInput(EKeys::BackSpace);
   Check(Menu==Conversation&&Talk.Topic==0&&!Story::State(*this,Job),TEXT("decline without accepting"),Id);
   TalkInput(EKeys::Enter);
   TalkInput(EKeys::Enter);
   Check(Menu==Conversation&&Talk.Topic==10+Job&&Story::State(*this,Job)==1&&!Talk.Line.IsEmpty()&&Talk.Line!=Story::Jobs[Job].Request,TEXT("hear first lead"),Id);
   TalkInput(EKeys::Escape);
  }else{
   if(Menu==Conversation)Button(9000);
   Check((Role==5?Menu==Journal&&ShowContracts&&JournalTier==Tier:Menu==Market&&Shop==(Role==7?5:Role==6?0:Role)&&Sites.IsValidIndex(TradeSite)&&Sites[TradeSite].Tier==Tier&&Sites[TradeSite].Kind==(Role>=6?6:1))&&Talk.Speaker<0,TEXT("service"),Id);
  }
 }
 if(T==15){
  SetPage(Play);
  if(Role==8){
   for(int Job=Tier*10;Job<Tier*10+10;++Job)if(Story::Jobs[Job].Main)Story::SetState(*this,Job,5);
   Use();
   Check(Menu==Conversation&&Talk.Voice==Id&&!Talk.Line.IsEmpty()&&Story::Offer(*this,Tier,8)<0,TEXT("epilogue"),Id);
   if(Menu==Conversation)TalkInput(EKeys::Enter);
   Check(Menu==Play&&Talk.Speaker<0,TEXT("leave epilogue"),Id);
  }
 }
}
