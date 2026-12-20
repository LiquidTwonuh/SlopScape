// Drive the packaged game through the normal bow, movement and defense
// paths at fixed 60 Hz. -FlintFilmProof also captures the live chase.
if(FParse::Param(FCommandLine::Get(),TEXT("FlintProof"))||FParse::Param(FCommandLine::Get(),TEXT("FlintFilmProof"))){
 const bool Film=FParse::Param(FCommandLine::Get(),TEXT("FlintFilmProof"));
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK)ROAD_LOG(Error,TEXT("ROAD flint failed frame %d %s"),Frame,Why);
 };
 auto Shot=[&](const FString& Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Name+TEXT(".png"))),false,false);
 };
 if(Frame==5){
  LoadKeys(true);TrialBuild(0,2);SetPage(Stats);
  for(int Style=0;Style<7;Style++){
   Hero Build;Build.Kit[5].Style=Style;
   const int Initial=Build.Damage();
   Build.Attributes[0]=4;
   Check((Build.Damage()>Initial)==(Style==0||Style==1||Style==5),TEXT("Strength damage"));
   Build.Attributes[0]=0;Build.Attributes[3]=4;
   Check((Build.Damage()>Initial)==(Style==2||Style==6),TEXT("Intelligence damage"));
  }
  const int Before=Sheet.StatPoints,RankBefore=Sheet.Rank(),PowerBefore=Sheet.Damage(),ArmorBefore=Sheet.Armor();
  const float CoolBefore=Sheet.Mod(2);
  Button(320);Button(323);
  Check(Sheet.Rank()==RankBefore&&Sheet.StatPoints==Before-2&&Sheet.Attributes[0]==1&&Sheet.Attributes[3]==1,TEXT("allocate independently"));
  Check(Sheet.Damage()>PowerBefore&&Sheet.Armor()==ArmorBefore+1&&Sheet.Mod(2)>CoolBefore,TEXT("attribute bonuses"));
  Unit Other;Other.Type=3;Other.Hunt=5;
  Check(!Other.Flintjaw(),TEXT("other lord"));
  Other.Hunt=-1;Other.Group=9007;
  Check(Other.Flintjaw(),TEXT("practice ogre"));
  Check(Samples.Contains(TEXT("flint_bellow"))&&Samples.Contains(TEXT("flint_left"))&&Samples.Contains(TEXT("flint_right"))&&Samples.Contains(TEXT("flint_scrape")),TEXT("sound bank"));
 }
 if(Frame==17)Shot(TEXT("Attributes"));
 if(Frame<28)return;
 constexpr int Period=340;
 const int Pass=(Frame-28)/Period,T=(Frame-28)%Period;
 if(!T){
  Held.Reset();SetPage(Play);TrialBuild(0,Pass==2||Pass==3?1:4);SetQuestPin(17);
  ToastTime=0;TestHits=0;Sandbox.Immortal=false;
 }
 const int Id=Units.IndexOfByPredicate([](const Unit& U){return U.Flintjaw()&&U.Group==11;});
 if(Id<1){Check(false,TEXT("natural boss"));FPlatformMisc::RequestExit(false);return;}
 // The backpedal route passes through a skeleton patrol. Isolate the
 // boss during this test so incoming hits and blocked paths are attributable.
 for(int Other=1;Other<Units.Num();Other++){
  auto& Add=Units[Other];if(Other==Id||Add.Wild()||Add.Dead())continue;
  Add.Start(Fall,.68f);Add.CD=60;Add.Aggro=false;
  Add.Body->SetActorEnableCollision(false);Add.Body->SetActorHiddenInGame(true);
 }
 auto& O=Units[Id];auto& P=Units[0];auto& F=O.HuntRun;
 static int Stamped,Running,Fixed,Braked,Swings;
 static float Fastest,Heading,Life;
 static FlintPhase Prior;
 static bool Landed,Parried;
 if(!T){
  Stamped=Running=Fixed=Braked=-1;Swings=0;Landed=Parried=false;Fastest=0;Prior=FlintPhase::Walk;
  Check(O.Level==11&&F.Phase==FlintPhase::Walk&&V::Dist2D(P.Feet(),O.Home)<800,TEXT("trial travel"));
  // This point on the road is below the stone arch. A downward ray
  // from the sky would start the archer on top of the gatehouse.
  const V Spot=O.Home-Front*(Pass==2?245.:Pass>=3?1570.:1200.);
  P.Body->SetActorLocation(Spot+Up*97,false,nullptr,ETeleportType::TeleportPhysics);
  O.Yaw=180;P.Yaw=Yaw=0;Pitch=-4;Snap=true;Zoom=469;Life=P.HP;
  if(Pass==2)Sandbox.Immortal=true;
  ROAD_LOG(Display,TEXT("ROAD flint pass %d height %.1f sight %d"),Pass,Spot.Z-O.Home.Z,Visible(Spot+Up*130,O.Home+Up*142));
 }
 if(F.Phase!=Prior){
  ROAD_LOG(Display,TEXT("ROAD flint pass %d frame %d phase %d gap %.1f hp %.1f hits %d"),Pass,T,int(F.Phase),V::Dist2D(P.Feet(),O.Feet()),P.HP,TestHits);
  if(F.Phase==FlintPhase::Brace)Stamped=T;
  if(F.Phase==FlintPhase::Run)Running=T;
  if(F.Phase==FlintPhase::Rush){Fixed=T;Heading=O.Yaw;}
  if(F.Phase==FlintPhase::Skid){
   Braked=T;Landed=F.Connected;
   if(Pass==0)Check(Landed&&P.HP<Life,TEXT("charge deals damage"));
  }
  // A normal melee attack may land later. Evaluate the charge and its
  // recovery before the next attack, then keep the simulation running.
  if(Pass==1&&Prior==FlintPhase::Skid)Check(P.HP==Life,TEXT("side dodge avoided charge"));
  Prior=F.Phase;
 }
 if(F.Phase==FlintPhase::Rush)Check(FMath::Abs(O.Yaw-Heading)<.01f,TEXT("steering after lock"));
 if(F.Phase==FlintPhase::Run)Fastest=FMath::Max(Fastest,float(O.Body->GetVelocity().Size2D()));
 if(Pass<=1||Pass==4){
  // Test two deliberate Quickdraw releases, without a sigil volley
  // counting as the second hit or a full-draw slow negating the chase.
  if(!T){
   Aura=4;Sheet.Nodes[4]=3;
   // At the cliff, also verify the slow on a live full-draw hit.
   if(Pass==4)Sheet.Nodes[4]|=(1<<2)|(1<<4);
   Sheet.Kit[0].Sigil=Sheet.Kit[1].Sigil=0;
  }
  if(T<80){
   const V Delta=O.Feet()+Up*174-P.Feet()-Up*150;
   Yaw=Delta.Rotation().Yaw-FMath::RadiansToDegrees(FMath::Atan2(64.,Delta.Size2D()));
   Pitch=Delta.Rotation().Pitch;
  }else if(Fixed<0)Pitch=FMath::FInterpTo(Pitch,-3.f,LastDt,4.f);
  Tap(EKeys::RightMouseButton,Frame-T+2,Frame-T+(Pass==4?148:174));
  Tap(EKeys::LeftMouseButton,Frame-T+6,Frame-T+32);
  Tap(EKeys::LeftMouseButton,Frame-T+49,Frame-T+78);
  if(Pass==1&&F.Phase==FlintPhase::Skid)Check(P.HP==Life,TEXT("no hit during slide"));
  if(T==125)Check(TestHits>=2&&(O.Slow>0)==(Pass==4),TEXT("two arrows and equipped slow"));
  if(T==35&&(Pass==0||Pass==4))Held.Add(EKeys::S);
  if(T==84&&Pass==1)Held.Add(EKeys::S);
  if(Fixed>=0&&Pass==1&&T==Fixed+4){
   Held.Reset();Held.Add(EKeys::D);RollQueue=.2f;
  }
  if(T==Braked+8&&Braked>0)Held.Reset();
  if(!Film&&(T==101||T==149||T==169||T==189||T==212))Shot(FString::Printf(TEXT("Ash-%d-%03d"),Pass,T));
  if(Film&&T>=5&&T<=261)Shot(FString::Printf(TEXT("Chase-%d-%03d"),Pass,T));
 }else if(Pass==2){
  Check(F.Phase==FlintPhase::Walk,TEXT("melee activation"));
  if(T==6||T==30)Hit(Id,1,Front,100);
  if(O.Mode==Strike&&O.Clock<.018f){
   ++Swings;
   Check(FMath::IsNearlyEqual(O.Impact,.69f+O.Variant*.12f),TEXT("melee windup"));
  }
 }else{
  if(T==5){
   Hit(Id,1,Front,10);Hit(Id,1,Front,10);
   TGuardValue<bool> Pulse(TickDamage,true);Hit(Id,1,Front,10);
   Check(!F.DoubleHit,TEXT("single volley"));
  }
  if(T==24){Check(F.Phase==FlintPhase::Walk,TEXT("first hit"));Hit(Id,1,Front,10);}
  if(Fixed>=0&&T==Fixed+13){P.Yaw=Yaw=0;Held.Add(EKeys::RightMouseButton);Parry=.184f;}
  if(O.Mode==Reel&&O.Exposed>0&&!Parried){Check(P.HP==Life,TEXT("parry health"));Parried=true;}
 }
 if(T==Period-1){
  ROAD_LOG(Display,TEXT("ROAD flint result %d speed %.1f connected %d hp %.1f parry %d swings %d"),Pass,Fastest,Landed,P.HP,Parried,Swings);
  if(Pass==4){
   Check(Running>0&&Braked>Running&&!Landed&&Fixed<0,TEXT("brakes before the drop"));
  }else if(Pass!=2){
   Check(Stamped>=0&&Running-Stamped>=40&&Fixed>Running&&Fastest>850,TEXT("brace and run"));
   if(Pass==0)Check(Landed&&P.HP<Life&&TestHits>0,TEXT("backpedal punished"));
   if(Pass==1)Check(Braked>Fixed&&!Landed&&TestHits>=2,TEXT("double arrow and evade"));
   if(Pass==3)Check(Parried&&!Landed,TEXT("charge parry"));
  }else Check(Swings>0,TEXT("regular swings"));
  if(Pass==(Film?1:4)){
   ROAD_LOG(Display,TEXT("ROAD flint complete"));FPlatformMisc::RequestExit(false);
  }
 }
 return;
}
