// A side-by-side review uses the live skinned hero, its weapon attachments
// and its cloth. Only the camera and wardrobe selection are staged.
if(Proof&&FParse::Param(FCommandLine::Get(),TEXT("FitFilm"))){
 if(Frame<5)return;
 const int Take=(Frame-5)/154,N=(Frame-5)%154;
 if(Take>=4){ROAD_LOG(Display,TEXT("ROAD fitting film complete"));FPlatformMisc::RequestExit(false);return;}
 const float Facing=Take==0?194.f:Take==1?200.f:Take==2?213.f:181.f;
 if(N==0){
  TrialBuild(6,Take==0?0:Take==1?2:Take==2?4:5);
  Sandbox.Passive=Sandbox.Immortal=true;
  Move(0,Take==1?-3.f:Take==2?1.5f:-1.4f,Facing);
  if(Take==1||Take==2){
   SetPage(Bag);Button(7000);Button(7000+Take);Button(7016);SetPage(Play);
  }
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
  Units[0].Posed=false;
  ToastTime=0;Done=true;
 }
 auto& P=Units[0];P.Yaw=Facing;
 Time+=LastDt;Pose(P,LastDt);
 const float A=Ease((N-8)/144.f);
 const float Arc=Take==0?69.f-84.f*A:Take==1?40.f-62.f*A:Take==2?-36.f+69.f*A:-49.f+94.f*A;
 const float Far=Take==0?306+208*A:Take==1?565-68*A:Take==2?530-100*A:495-209*A;
 const V At=P.Feet()+Up*(Take==0?145.-43.*A:Take==1?117.+9.*A:Take==2?105.+14.*A:100.+41.*A);
 const V From=At+Dir(Facing+Arc)*Far+Up*(Take==3?42.-45.*A:24.-35.*A);
 Host->Eye->SetActorLocationAndRotation(From,(At-From).Rotation());
 Host->Eye->GetCameraComponent()->SetFieldOfView(45.5f);
 if(N>=10 && !(N%2))FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Fitting/F%04d.png"),Take*72+(N-10)/2)),false,false);
 return;
}
// -RoadProof -FitProof -nosound -RenderOffscreen -benchmark -fps=60
// Optional -FitShort for the three Dragon sets and the swap/portrait checks.
// Test.cpp supplies the normal controller input and teleport helpers.
if(Proof && FParse::Param(FCommandLine::Get(),TEXT("FitProof"))){
 if(Frame<5)return;
 static int Failures=0;
 if(Frame==5)Failures=0;
 auto Check=[&](bool OK,const TCHAR* Why){
  if(!OK){
   ++Failures;
   ROAD_LOG(Error,TEXT("ROAD fit failed %s frame %d"),Why,Frame);
  }
 };
 auto Shot=[](const FString& Label){
  const FString File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Fit-%s.png"),*Label);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(File),false,false);
 };
 auto CheckRig=[&](){
  auto& P=Units[0];
  auto* Skin=P.Body->GetMesh();
  if(!Skin || !Skin->GetSkeletalMeshAsset()){
   Check(false,TEXT("no skeletal mesh"));
   return;
  }
  Check(Skin->IsVisible()&&Cast<UMillMotion>(Skin->GetAnimInstance()),TEXT("animated skin"));
  for(const TCHAR* Name:{TEXT("root"),TEXT("pelvis"),TEXT("spine_05"),TEXT("head"),
     TEXT("hand_r"),TEXT("hand_l"),TEXT("index_02_r"),TEXT("index_02_l"),
     TEXT("calf_r"),TEXT("calf_l"),TEXT("foot_r"),TEXT("foot_l")}){
   Check(Skin->GetBoneIndex(FName(Name))!=INDEX_NONE,Name);
  }
  for(int I=0;I<Skin->GetNumBones();++I){
   const FTransform T=Skin->GetBoneTransform(I);
   if(T.ContainsNaN()||!T.GetRotation().IsNormalized()||V::DistSquared(T.GetLocation(),P.Feet())>340.*340.){
    Check(false,*Skin->GetBoneName(I).ToString());
    break;
   }
  }
  Check(!Skin->Bounds.Origin.ContainsNaN()&&Skin->Bounds.SphereRadius>0,TEXT("bounds"));
  for(int I=0;I<18;++I){
   const int Slot=I==3?0:(I==4||I==7||I==8||I==11?1:(I>=12?4:(I>=5?3:2)));
   const int Model=ArmorLook(Slot)?49+ArmorLook(Slot):Sheet.Kit[Slot].Tier;
   const auto* Expected=Host->Parts.FindRef(Model*32+I).Get();
   Check(Expected&&P.Mesh[I]&&P.Mesh[I]->GetStaticMesh()==Expected&&!P.Mesh[I]->IsVisible(),TEXT("armor source"));
  }
  const int Key=(10+Sheet.Style())*32+Sheet.Kit[5].Tier;
  Check(P.Weapon&&P.Weapon->GetStaticMesh()&&P.Weapon->GetStaticMesh()==Host->Parts.FindRef(Key).Get(),TEXT("weapon"));
  if(P.Weapon){
   const FName Grip(Sheet.Style()==4?TEXT("hand_l"):TEXT("hand_r"));
   Check(V::Dist(P.Weapon->GetComponentLocation(),Skin->GetBoneLocation(Grip))<25.,TEXT("weapon to wrist"));
  }
 };
 const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("FitShort"));
 constexpr int Span=15;
 const int Index=(Frame-5)/Span,T=(Frame-5)%Span;
 const int Total=Quick?3:21;
 const bool Mixed=Index==Total;
 if(Index<=Total){
  const int Family=Mixed?0:Quick?Index:Index/7;
  const int Tier=(Quick||Mixed)?6:Index%7;
  const float Heading=Family==2?201.f:233.f;
  if(T==0){
   TrialBuild(Tier,Mixed?5:Family*2);
   Sandbox.Passive=Sandbox.Immortal=true;
   Move(0,1.5f,Heading);
   if(Family||Mixed){
    SetPage(Bag);Button(7000);
    if(Mixed){
     Button(7002);Button(7100+5*6);        // Dragon ranger hood
     Button(7001);Button(7100+5*5+2);      // Voidweaver robe
     Button(7002);Button(7100+5*3+3);      // Mithril ranger gloves
     Check(Looks[0]==14&&!Looks[1]&&Looks[2]==6&&Looks[3]==11&&!Looks[4],TEXT("individual slots"));
    }else{
     Button(7000+Family);Button(7010+Tier);
    }
    SetPage(Play);
   }
   if(!Mixed)for(int L:Looks)Check(L==(Family?1+7*(Family-1)+Tier:0),TEXT("set selection"));
   Units[0].Posed=false;ToastTime=0;
   if(auto* Hud=PC->GetHUD())Hud->bShowHUD=false;
   Done=true;
  }
  // As in OutfitProof, hold the scene clock and compose the actual player
  // on the mill road. Keep stepping idle, cloth, IK and skinning every frame.
  auto& P=Units[0];
  const bool Rear=Tier==6&&!Mixed&&T>=9;
  P.Yaw=Heading+(Rear?180:0);
  if(Rear&&T==9)P.Posed=false;
  Pose(P,LastDt);
  const V Aim=P.Feet()+Up*(Family==1?113:Family==2?101:108);
  const V Eye=Aim+Dir(214)*500+Up*34;
  Host->Eye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
  Host->Eye->GetCameraComponent()->SetFieldOfView(Family==2?46.f:51.f);
  if((Tier==6||Tier==0)&&T>=1&&T<=4){
   const FName WristFocus=Family==2?TEXT("hand_l"):TEXT("hand_r");
   const V Center=P.Body->GetMesh()->GetBoneLocation(WristFocus);
   const V Near=Center+Dir(Heading+(Family==2?-69:69))*160.+Up*35;
   Host->Eye->SetActorLocationAndRotation(Near,(Center-Near).Rotation());
   Host->Eye->GetCameraComponent()->SetFieldOfView(32.f);
   if(T==4)Shot(FString::Printf(TEXT("Grip-%d-%d"),Index,Tier));
  }
  if(T==8||(Rear&&T==14)){
   CheckRig();
   const TCHAR* Prefix=Family==0?TEXT("P"):Family==1?TEXT("W"):TEXT("R");
   const FString Tag=Mixed?FString(TEXT("Mixed")):FString::Printf(TEXT("%s%d%s"),Prefix,Tier+1,Rear?TEXT("-Back"):TEXT(""));
   Shot(Tag);
  }
  return;
 }
 const int BagFrame=5+(Total+1)*Span;
 const int Age=Frame-BagFrame;
 if(Age==0){
  Done=false;
  if(auto* Hud=PC->GetHUD())Hud->bShowHUD=true;
 }
 Tap(EKeys::B,BagFrame);
 if(Age==10){
  Check(Menu==Bag&&Mannequin.Body==Units[0].Body&&Host->Reflection,TEXT("live bag preview"));
  CheckRig();Shot(TEXT("Inventory"));
 }
 if(Age==12){
  Button(7000);Button(7003);Button(7000);
  for(int L:Looks)Check(L==0,TEXT("restore equipped armor"));
 }
 if(Age==21){
  Check(Menu==Bag&&Mannequin.Body==Units[0].Body&&!DirtyPortrait,TEXT("refreshed bag preview"));
  CheckRig();Shot(TEXT("Inventory-Restore"));
 }
 Tap(EKeys::B,BagFrame+24);
 if(Age==24){Snap=true;Yaw=21;Pitch=-9;Zoom=438;ToastTime=0;}
 if(Age==36){
  Check(Menu==Play&&Mannequin.Body==nullptr,TEXT("exit equipment"));
  CheckRig();Shot(TEXT("Restore"));
 }
 if(Age==40){
  ROAD_LOG(Display,TEXT("ROAD fit complete sets=%d failures=%d"),Total,Failures);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
