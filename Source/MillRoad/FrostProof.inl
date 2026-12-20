if(FParse::Param(FCommandLine::Get(),TEXT("FrostProof"))){
 static int Errors=0,Captures=0;
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD frost failed frame %d / %s"),Frame,What);}
 };
 auto Shot=[&](const TCHAR* Name){
  ++Captures;
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Frost-%s.png"),Name)),false,false);
 };
 auto Visit=[&](){
  ShowContracts=false;SetPage(Journal);Button(9870);
  Check(JournalHunt==2,TEXT("open the bellfounder's page"));
  Button(9877);ToastTime=0;
 };
 if(Frame==5){
  TrialBuild(3,0);Sandbox.Freeze=Sandbox.Immortal=true;
  Sheet.Ledger[QSlain]|=1<<10;
  for(auto& S:Sites)if(S.Tier==3&&S.Kind==3)S.Refresh=Time+750;
  ShowContracts=false;SetPage(Journal);Button(9870);Button(9872);
  Check(!Sheet.FrostJob,TEXT("cannot accept by reading the journal"));
  Button(9877);ToastTime=0;
 }
 if(Frame==11){Check(AtFrost(),TEXT("reach Edda"));Shot(TEXT("Edda"));}
 if(Frame==13){
  Use();Check(Menu==Journal&&JournalHunt==2&&Sheet.FrostJob==FrostLead&&!FrostTracked(),TEXT("in-person offer"));
 }
 if(Frame==15)Shot(TEXT("Offer"));
 if(Frame==17){
  Button(9872);Check(Menu==Play&&Sheet.FrostJob==FrostBells&&FrostTracked(),TEXT("accept and track"));
  Visit();
 }
 if(Frame==23){Check(AtFrost(true),TEXT("reach the bells"));Shot(TEXT("Rack"));}
 if(Frame==24){
  Use();Button(9871);Check(!FrostTracked(),TEXT("unpin"));Button(9871);
  Button(9876);Button(9875);
  Check(!FrostNotes&&Sheet.FrostJob==FrostBells,TEXT("wrong note resets the sequence"));
  Button(9876);Check(FrostNotes==1,TEXT("low bell"));
 }
 if(Frame==26)Shot(TEXT("Bells"));
 if(Frame==28){
  Button(9874);Button(9875);
  Check(Sheet.FrostJob==FrostHunt&&FrostTracked(),TEXT("solve the bells"));
  Button(9877);ToastTime=0;
 }
 if(Frame==40){
  Unit Other;Other.Hunt=9;FrostKill(Other);Check(Sheet.FrostJob==FrostHunt,TEXT("wrong boss"));
  const int Mob=Units.IndexOfByPredicate([](const Unit& U){return U.Hunt==10&&!U.Dead();});
  Check(Mob>0,TEXT("Jarl recalled even on cooldown"));
  if(Mob>0)Hit(Mob,1000000,Front,0);
  Check(Sheet.FrostJob==FrostReturn&&FrostTracked(),TEXT("recover clapper"));
 }
 if(Frame==43){
  ShowContracts=false;SetPage(Journal);Button(9870);Button(9873);
  Check(Sheet.FrostJob==FrostReturn&&!Sheet.OwnsSword(true),TEXT("no remote reward"));
  SetPage(Play);Visit();
 }
 if(Frame==51){
  Use();while(Sheet.PackUsed()<Hero::PackSize)Sheet.Items.Add(Gear());
  Button(9873);Check(Sheet.FrostJob==FrostReturn&&!Sheet.OwnsSword(true)&&!JournalNote.IsEmpty(),TEXT("preserve full pack turn-in"));
 }
 if(Frame==53)Shot(TEXT("Pending"));
 if(Frame==55){
  if(!Sheet.Items.IsEmpty())Sheet.Items.Pop();
  Button(9873);
  Check(Sheet.FrostJob==FrostDone&&!FrostTracked()&&Sheet.OwnsSword(true),TEXT("claim Frostborn"));
  const int Count=Sheet.Items.Num();Button(9873);
  Check(Sheet.Items.Num()==Count,TEXT("one reward"));ToastTime=0;
 }
 if(Frame==57)Shot(TEXT("Complete"));
 if(Frame>=62){
  LeaveTrial();ROAD_LOG(Display,TEXT("ROAD frost complete failures=%d captures=%d"),Errors,Captures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
