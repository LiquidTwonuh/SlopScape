// -RoadProof -SunbreakProof -nosound. Capture the actual gameplay camera
// and HUD. The scene pairs share framing and an idle sample. Only the grade
// changes. Follow the Copperhill and Emberwood pairs with a trip across
// every other biome, an island landing and the sailing encounter off shore.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("SunbreakProof"))){
 if(Frame<5)return;
 static int Errors=0,ShotsTaken=0;
 static uint32 Drawn[2][7]={};
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD sunbreak failed %d %s"),Frame,Why);}
 };
 auto CheckPaint=[&](float Expected){
  Check(FMath::IsNearlyEqual(Host->CopperLevel,Expected,.01f),TEXT("world grade"));
  for(const auto& Surface:Host->CopperSurfaces){
   Check(Surface&&FMath::IsNearlyEqual(Surface->K2_GetScalarParameterValue(TEXT("CopperBands")),Expected,.01f),
         TEXT("paint instance grade"));
  }
 };
 auto Capture=[&](){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Sunbreak-%03d.png"),Frame)),false,false);
  ++ShotsTaken;
 };
 if(Frame==5){
  TrialBuild(6,1);Sandbox.Freeze=true;LoadKeys(false);
  Video.ExploreHints=Video.Objectives=Video.TradePanel=Video.LootNames=Video.DamageText=Video.XPDrops=0;
  Check(Host->Art&&Host->BranchArtbook,TEXT("both skill atlases loaded"));
  Check(Host->CopperSurfaces.Num()>=4,TEXT("terrain, trees, meadow and enamel material instances"));
  CheckPaint(FParse::Param(FCommandLine::Get(),TEXT("AnvilLight"))?0.f:1.f);
  Check(PC->GetHUD()!=nullptr,TEXT("game HUD available"));
  if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
 }
 ToastTime=0;XPRows.Reset();SupplyRows.Reset();Locked=-1;
 constexpr int Voyage=441,SettleFrames=36,Stops=7;
 if(Frame<245){
  const int Scene=(Frame-5)/60,BeatFrame=(Frame-5)%60;
  SunbreakOff=BeatFrame<40;
  if(BeatFrame==0||BeatFrame==40)Host->SetCopperLight(SunbreakOff?0.f:1.f);
  if(!BeatFrame){
   if(Scene==0){
    Move(0,2,0);Units[0].Yaw=146;Pitch=-7;Zoom=344;Video.FOV=69;
   }else if(Scene==1){
    Move(-10,4,-34);Pitch=-12;Zoom=545;Video.FOV=82;
   }else if(Scene==2){
    // Flight uses a first-person camera, so place the lens above the
    // general store and look across the bridge towards the inn and mill.
    ToggleFlight();
    Units[0].Body->SetActorLocation(V(1120,1430,1980),false,nullptr,ETeleportType::TeleportPhysics);
    Yaw=-23;Pitch=-23;Video.FOV=73;
   }else{
    Travel(2);Zoom=465;Pitch=-12;Video.FOV=78;
   }
   SurveyIn=0;Snap=true;ToastTime=0;
  }
  auto& P=Units[0];
  static FHeroMotion Still;
  static float Moment=0;
  static FTransform Reference;
  static V Head=V::ZeroVector;
  if(BeatFrame==30){Still=LiveMotion;Moment=Time;}
  if(BeatFrame>=30){
   LiveMotion=Still;Time=Moment;Snap=true;
  }
  if(BeatFrame==38||BeatFrame==58){
   const auto Lens=Host->Eye->GetActorTransform();
   const V Skull=P.Body->GetMesh()->GetBoneLocation(TEXT("head"));
   Check(Region==(Scene==3?1:0)&&!AtSea,TEXT("capture region"));
   CheckPaint(SunbreakOff?0.f:1.f);
   Check(!Lens.ContainsNaN()&&P.Body->IsHidden()==(Scene==2),TEXT("camera and hero visibility"));
   if(SunbreakOff){Reference=Lens;Head=Skull;}
   else{
    Check(Lens.GetLocation().Equals(Reference.GetLocation(),.5)&&
          Lens.GetRotation().Equals(Reference.GetRotation(),.0001),TEXT("paired framing changed"));
    if(Scene!=2)Check(Skull.Equals(Head,2.),TEXT("paired hero pose drift"));
   }
   ROAD_LOG(Display,TEXT("ROAD sunbreak scene %d frame %d region %d grade %.2f camera %s"),
          Scene,Frame,Region,Host->CopperLevel,*Lens.GetLocation().ToString());
   Capture();
  }
 }else if(Frame<Voyage){
  // Two ten-slot pages per weapon. Photograph every page with both a
  // full and partially depleted health orb, keeping every action usable.
  const int PageIndex=(Frame-245)/14,StyleIndex=PageIndex/2,Half=PageIndex%2,Tick=(Frame-245)%14;
  if(!Tick){
   if(!PageIndex){
    SunbreakOff=false;Travel(0);Video.FOV=80;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=true;
   }
   if(!Half){
    TrialBuild(6,StyleIndex);Sandbox.Freeze=true;
    Sheet.Training[StyleIndex]=Hero::PracticeAt(99);
    Move(0,-5.8f,0);Pitch=-11;Zoom=472;
   }
   for(int I=0;I<10;++I)Sheet.Order[StyleIndex][I]=10*Half+I;
   ToastTime=0;
  }
  const int Low=Tick>=10?1:0;
  auto& P=Units[0];
  P.HP=P.Max*(Low?.37f:1.f);Mana=Low?56.f:100.f;
  Stamina=Sheet.Stamina()*(Low?.61f:1.f);
  if(Tick==8||Tick==12){
   Check(PC->GetHUD()&&PC->GetHUD()->bShowHUD&&Menu==Play&&Sheet.Style()==StyleIndex,TEXT("visible gameplay loadout"));
   Check(Region==0&&Host->CopperLevel>.99f,TEXT("return to Copperhill"));
   Check(!P.Body->IsHidden()&&!P.Dead()&&!AtSea&&!Flying,TEXT("hero on foot"));
   for(int I=0;I<10;++I){
    const int Id=Sheet.Action(I);
    Check(Id==10*Half+I&&SkillReady(StyleIndex,Id)&&Cool[I]<=0&&Mana>=Sheet.Cost(Id),TEXT("unobscured skill slot"));
    if(Id>=0&&Id<20)Drawn[Low][StyleIndex]|=1u<<Id;
   }
   Capture();
  }
 }else if(Frame<Voyage+SettleFrames*Stops){
  const int Leg=(Frame-Voyage)/SettleFrames,Tick=(Frame-Voyage)%SettleFrames;
  const bool Island=Leg==5,Sailing=Leg==6;
  const int Tier=Leg<5?Leg+2:1;
  if(!Tick){
   if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
   if(Sailing){
    Sandbox.Harbor=1;LaunchShip(3);Zoom=680;
   }else{
    const int SiteIndex=Sites.IndexOfByPredicate([&](const Site& Land){
     return Land.Tier==Tier&&Land.Kind==(Island?7:0);
    });
    Check(SiteIndex>=0,TEXT("world stop missing"));
    Travel(SiteIndex);Zoom=488;
   }
   Pitch=-12;Video.FOV=78;Snap=true;ToastTime=0;
  }
  CheckPaint(1.f);
  if(Tick==SettleFrames-1){
   Check(Region==Tier&&AtSea==Sailing,TEXT("world stop"));
   if(Sailing){
    Check(Boat&&Boat->GetMaterial(0)==Host->CopperSurfaces[0].Get(),TEXT("hull paint"));
    Check(RaidSite>=0&&Raider&&Raider->GetMaterial(0)==Host->CopperSurfaces[0].Get(),TEXT("raider paint"));
   }
   ROAD_LOG(Display,TEXT("ROAD sunbreak voyage %d frame %d region %d sailing %d grade %.2f"),
          Leg,Frame,Region,int(AtSea),Host->CopperLevel);
   Capture();
  }
 }else{
  for(const auto& Set:Drawn)for(uint32 Mask:Set)Check(Mask==0xfffffu,TEXT("missing skill capture"));
  Check(ShotsTaken==36+Stops,TEXT("capture count"));
  ROAD_LOG(Display,TEXT("ROAD sunbreak complete shots=%d failures=%d"),ShotsTaken,Errors);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
