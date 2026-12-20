// -RoadProof -DashProof -benchmark -fps=60 -nosound
// Run the actual capsule, beat clock and skill casts on the GuideProof lane.
if(FParse::Param(FCommandLine::Get(),TEXT("DashProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Good,const TCHAR* Name){
  if(!Good){++Errors;ROAD_LOG(Error,TEXT("ROAD dash frame %d failed %s"),Frame,Name);}
 };
 if(Units.Num()<3){
  Check(false,TEXT("need hero and two targets"));FPlatformMisc::RequestExit(false);return;
 }
 auto Place=[&](int I,V Spot){
  auto& U=Units[I];
  U.Body->GetCharacterMovement()->DisableMovement();
  U.Body->SetActorHiddenInGame(false);
  U.Body->SetActorLocation(Spot+Up*U.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),false,nullptr,ETeleportType::TeleportPhysics);
  U.Start(Idle,1);U.Max=U.HP=50000;U.Yaw=-45;U.Push=V::ZeroVector;
 };
 if(Frame==5){
  Trial=true;TrialBuild(0,0);
  auto& Foe=Units[1];
  const V Start(4300,1100,9000),Forward=Dir(37),Side=Dir(127);
  const double R=Units[0].Body->GetCapsuleComponent()->GetScaledCapsuleRadius()+Foe.Body->GetCapsuleComponent()->GetScaledCapsuleRadius();
  Place(1,Start+Forward*740+Side*(R-1));Place(2,Start+Forward*1130);
  V Step=Forward*1350;
  Check(ClipDash(Start,Step)==Foe.Body&&Step.Size()<740&&Step.Size()>650&&FMath::Abs(Step|Side)<.01,TEXT("first diagonal graze without steering"));
  Place(1,Start+Forward*740+Side*(R+1));
  Step=Forward*980;
  Check(!ClipDash(Start,Step)&&Step.Equals(Forward*980,.001),TEXT("near miss"));
  Place(1,Start+Forward*630+Up*420);
  Check(!ClipDash(Start,Step),TEXT("separate floor"));
  Place(1,Start+Forward*200);
  const int Model=Foe.ModelId;Foe.ModelId=64;Foe.Aggro=false;
  Check(!ClipDash(Start,Step),TEXT("peaceful animal"));
  Foe.ModelId=Model;Foe.Start(Fall,1);
  Check(!ClipDash(Start,Step),TEXT("fallen enemy"));
  Place(1,Start-Forward*14);
  Check(!ClipDash(Start,Step),TEXT("can move away while touching"));
  if(!Rooms.IsEmpty()){
   const auto& Rm=Rooms[0];
   Place(1,Rm.Floor-Rm.Out*(Rm.Frontage+190));
   Step=-Rm.Out*(Rm.Frontage+300);
   Check(!ClipDash(Rm.Floor,Step),TEXT("enemy behind rear wall"));
  }
 }
 // Family, weapon-local action, obstacle distance, expected direct hits.
 // Bow skills still fire along the aim ray and never award a free melee hit.
 static constexpr int Cases[][4]={
  {0,0,1270,1},{0,2,810,1},{0,4,420,1},{0,5,710,1},
  {1,0,780,1},{1,4,620,1},{1,5,246,1},{1,7,325,2},
  {2,8,210,1},{2,9,680,1},{3,0,735,1},{3,4,232,1},
  {3,6,658,1},{3,7,186,3},{4,2,430,1},{4,7,385,1},
  {5,4,982,1},{5,9,638,1},{6,6,870,1},{1,16,648,1},
  {1,18,805,1},{3,16,375,1}
 };
 constexpr int Span=71,Count=UE_ARRAY_COUNT(Cases);
 static V Start;
 static float Furthest=0;
 const int N=(Frame-5)/Span,T=(Frame-5)%Span;
 if(N>=Count){
  ROAD_LOG(Display,TEXT("ROAD dash complete skills=%d failures=%d"),Count,Errors);
  FPlatformMisc::RequestExit(false);return;
 }
 const int Family=Cases[N][0],Art=Cases[N][1],Range=Cases[N][2],Expected=Cases[N][3];
 const V Axis=Dir(135);
 if(T==0){
  TrialBuild(0,Family);Sandbox.Freeze=Sandbox.Immortal=true;
  Sheet.Nodes[Family]=0;Sheet.Order[Family][9]=Art;
  for(auto& Item:Sheet.Kit){Item.Sigil=0;Item.Affix=3;Item.Quality=2;}
  Move(0,1,135);Start=Units[0].Feet();Furthest=0;
  Place(1,Ground(Start+Axis*Range+(N==3?Dir(225)*55:V::ZeroVector)));
  TestHits=0;
 }
 // Freeze dummies, including knockback and poison, to count only the
 // deliberately authored contact beats for this stationary target.
 Units[1].Push=V::ZeroVector;Units[1].Poison=0;
 if(T==3){
  if(N==0){
   Locked=1;
  }else{
   TravelAim.Family=Family;TravelAim.Art=Art;TravelAim.Slot=9;
   TravelAim.Queued=true;TravelAim.Ray=Start+Axis*1650;
   const auto Mark=GuidePoint();
   Check(Mark.Clear&&Mark.Short,TEXT("guided endpoint clipped"));
  }
  Attack(9);
  Check(BranchArt==Art&&Beats==0,TEXT("cast started"));
  const float Haste=FMath::Clamp(1.f+Sheet.Mod(3)+Sheet.WeaponTempo()+(Frenzy>0?.35f:0.f),1.f,2.1f);
  const float Extra=Haste-1.f;
  const float Base=(Family==3?.39f*1.14f:.50f*1.07f)/(1.f+Extra/(1.f+.27f*Extra));
  // Reference times before movement retiming. Keep the original range
  // and actual displacement checks below independent of the clock.
  constexpr float TravelSeconds[]={.52f,.61f,.47f,.51f,.63f,.48f,.42f,.51f,.47f,.50f,
                                   .31f,.33f,.43f,.48f,.45f,.50f,.54f,.43f,.45f};
  const float Old=Art>=10?Base:TravelSeconds[N]/FMath::Sqrt(Haste);
  Check(FMath::IsNearlyEqual(Units[0].Duration*.85f,Old,.0001f),TEXT("physical skill playback rate"));
  ROAD_LOG(Display,TEXT("ROAD travel family=%d art=%d seconds=%.4f base=%.4f"),Family,Art,Units[0].Duration,Old);
 }
 if(T>=4)Furthest=FMath::Max(Furthest,float((Units[0].Feet()-Start)|Axis));
 if(T==Span-1){
  ROAD_LOG(Display,TEXT("ROAD dash family=%d art=%d range=%d peak=%.1f hits=%d"),Family,Art,Range,Furthest,TestHits);
  Check(Furthest>24&&Furthest<Range-22,TEXT("stopped on approach side"));
  Check(Units[0].Mode==Idle&&BranchStepTime<=0,TEXT("animation completed"));
  Check(TestHits==Expected&&Units[1].HP<Units[1].Max,TEXT("expected contact count"));
 }
 return;
}
