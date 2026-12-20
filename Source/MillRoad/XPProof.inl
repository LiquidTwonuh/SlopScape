if(FParse::Param(FCommandLine::Get(),TEXT("XPProof"))){
 auto Verify=[](bool OK,const TCHAR* Case){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD xp failed %s"),Case);
 };
 if(Frame==5){
  TrialBuild(6,5);Sandbox.Passive=true;ToastTime=0;Video.XPDrops=1;
  Sheet.Trades[5]=TradeGate(99)-3;Sheet.ShieldTraining=Hero::PracticeAt(99)-2;
  Verify(XPRows.IsEmpty(),TEXT("no loadout gains"));
  TrainWeapon(7,10);TrainWeapon(7,10);GuildGain(5,80);GuildGain(5,80);
  Verify(XPRows.Num()==2&&XPRows[0].Amount==2&&XPRows[1].Amount==3,TEXT("only actual capped gains"));
  Video.XPDrops=0;AgeXP(0);GuildGain(0,40);TrainWeapon(5,40);Gain(30);
  Verify(XPRows.IsEmpty()&&Sheet.Trades[0]==40,TEXT("disabled without changing progress"));
  Video.XPDrops=1;TrialBuild(1,5);ToastTime=0;
  Sheet.XP=Sheet.Need()-1;
  Gain(63);Gain(17);TrainWeapon(5,9);TrainWeapon(5,5);GuildGain(15,25);GuildGain(16,5);
  Verify(Sheet.XP==79&&XPRows.Num()==4&&XPRows[0].Amount==80&&XPRows[1].Amount==14,TEXT("level rollover and bursts"));
  ToastTime=0;
 }
 if(Frame==60||Frame==139||Frame==214){
  TrainWeapon(5,7);
  Verify(XPRows.Num()>=1&&XPRows.ContainsByPredicate([](const FXPDrop& Drop){
   return Drop.Kind==XPKind::Weapon&&Drop.Lane==1&&Drop.Age==0&&Drop.Visible>.8f;
  }),TEXT("repeated grants pinned in their own lane"));
 }
 if(Frame==219)Verify(XPRows.Num()==1&&XPRows[0].Amount==35&&XPRows[0].Lane==1,TEXT("only the active total remains"));
 if(Frame==83||Frame==105||Frame==219||Frame==328)
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("XP-%03d.png"),Frame)),false,false);
 if(Frame==362){
  Verify(XPRows.IsEmpty(),TEXT("expiry"));
  SetPage(Guild);GuildGain(3,6);AgeXP(3.f);
  Verify(XPRows.Num()==1&&XPRows[0].Age==0,TEXT("craft credit waits until play"));
  LeaveTrial();Verify(XPRows.IsEmpty(),TEXT("no trial leakage"));
  ROAD_LOG(Display,TEXT("ROAD xp complete"));FPlatformMisc::RequestExit(false);
 }
 return;
}
