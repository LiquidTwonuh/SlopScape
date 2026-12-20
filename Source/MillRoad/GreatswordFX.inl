// Greatsword effects share the combat stroke batch. The arcs are bound to
// the animated blade, so they follow changes in haste and hit stop.
if(P.Weapon&&P.Mode==Strike&&Sheet.Style()==0&&!Sheet.MonkStaff()){
 const V Tip=P.Weapon->GetComponentTransform().TransformPosition(Up*143);
 const V GuardPoint=P.Weapon->GetComponentTransform().TransformPosition(Up*21);
 if(P.Skill==1){
  const float Strength=Ease(SpinTime/.18f)*(SpinExit<0?1.f:1-Ease((SpinTime-SpinExit)/.21f));
  V Center=P.Feet();
  float Phase=(Tip-Center).Rotation().Yaw;
  const float R=FMath::Max(150.f,float(Flat(Tip-Center).Size()));
  // Two overlapping crescents start near the edge, break into wind and
  // descend towards the feet. Leave the center readable.
  for(int J=0;J<2;J++){
   V Last=Tip;
   for(int I=0;I<=28;I++){
    float T=I/28.f;
    V Ray=Dir(Phase+J*173+T*219);
    V At=Center+Ray*(R+T*81+J*15)+Up*((Tip.Z-Center.Z)*(1-T)+T*36+23*S(T*6+J+SpinTime*9));
    float Width=Strength*(1-T)*(.75f+.25f*C(T*13+J));
    if(I>0){
     Stroke(Last,At,29*Width,Ink(Rime?"3aa2ff":"ff5e13"),.43f*Width);
     Stroke(Last,At,7*Width,Ink(Rime?"89edff":"ffcd64"),Width);
     Stroke(Last,At,1.8f,Ink(Rime?"f2fcff":"fff5de"),Width);
    }
    Last=At;
   }
  }
  for(int J=0;J<9;J++){
   float Fly=FMath::Frac(SpinTime*1.9f+J*.731f);
   V Ray=Dir(-SpinTime*445+J*137);
   V At=Center+Ray*(145+Fly*170)+Up*(13+Fly*(50+42*S(J)));
   Stroke(At,At+(Up^Ray)*27+Up*4,3,Ink(Rime?"a4eaff":"ffd572"),Strength*S(Fly*PI));
  }
  Star(Tip,17,Ink(Rime?"dbffff":"ffbc42"),Strength);
  Bounce(Tip,Ink(Rime?"53b5ff":"ff9438"),Strength*2300);
 }else if(P.Skill==7&&!P.Hit){
  float Glow=Ease((P.Alpha()-.08f)/.28f);
  Stroke(GuardPoint,Tip,15,Ink(Rime?"32a0ff":"ff6130"),Glow*.72f);
  Stroke(GuardPoint,Tip,3,Ink(Rime?"d0feff":"fff6a2"),Glow);
  Star(Tip,32,Ink(Rime?"a5f4ff":"ffbc4b"),Glow);
 }
}
if(QuakeAge<1.16f&&QuakeVeins.Num()==110){
 if(!StoneBurst){
  StoneBurst=NewObject<UProceduralMeshComponent>(Host);
  StoneBurst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  StoneBurst->SetCanEverAffectNavigation(false);
  StoneBurst->SetCastShadow(false);
  StoneBurst->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Summer.M_Summer")));
  Host->AddInstanceComponent(StoneBurst);
  StoneBurst->RegisterComponent();
 }
 const float Age=QuakeAge;
 const float Flash=1-Ease(Age/.28f);
 Star(QuakePoint+Up*50,120*Flash,Ink(Rime?"9dfaff":"ffbf37"),Flash);
 Bounce(QuakePoint+Up*85,Ink(Rime?"4abbff":"ff7821"),Flash*26200);
 for(int I=0;I<11;I++){
  V Prev=QuakePoint;
  V Ray=Dir(QuakeYaw+I*(360.f/11));
  for(int J=1;J<10;J++){
   V NextPoint=QuakeVeins[I*10+J];
   float T=Age-J*.024f;
   if(T<-.024f||NextPoint.Equals(Prev,.1))break;
   V At=Prev+(NextPoint-Prev)*Sat(1+T/.024f);
   float Burn=(1-Ease((T-.18f)/.74f))*(1.08f-.064f*J);
   Stroke(Prev,At,Burn*22,Ink(Rime?"1477e4":"ff4813"),Burn*.74f);
   Stroke(Prev,At,Burn*6,Ink(Rime?"baffff":"ffcc49"),Burn);
   if(J%3==0){
    V Fork=At+Ray*38+(Up^Ray)*(J==6?-45:45);
    Stroke(At,Fork,4,Ink(Rime?"73e2ff":"ff963a"),Burn);
   }
   if(T<.09f){
    V Spark=At+Up*(18+72*S(Sat(T/.09f)*PI));
    Stroke(At,Spark,9,Ink(Rime?"5ccfff":"ff7828"),Burn*.43f);
   }
   Prev=At;
  }
 }
 // Chunks are flat-shaded, tumbling, ballistic, and reuse a single
 // opaque mesh section. Scale out on descent rather than popping away.
 TArray<V> RockPoints,RockNormals;
 TArray<FColor> RockTints;
 TArray<int32> RockIds;
 auto Facet=[&](V A,V B,V C0){
  V Normal=((C0-A)^(B-A)).GetSafeNormal();
  FColor Stone=Ink(Rime?(Normal.Z>.33?"b7faff":"297abd"):(Normal.Z>.33?"b78257":"71423c")).ToFColor(false);
  for(V Point:{A,B,C0}){
   RockIds.Add(RockPoints.Num());RockPoints.Add(Point);
   RockNormals.Add(Normal);RockTints.Add(Stone);
  }
 };
 const int Count=Video.Effects>=2?44:22;
 for(int J=0;J<Count;J++){
  const int Branch=J%11,Step=1+(J*5)%8;
  float T=Age-.024f*Step;
  float Life=.49f+.38f*FMath::Frac(J*.618f);
  if(T<=0||T>=Life)continue;
  V Ray=Dir(QuakeYaw+Branch*(360.f/11)+C(J)*12);
  V Hub=QuakeVeins[Branch*10+Step]+Ray*T*104+Up*(T*(Life-T)*793-9);
  float Width=(8+12*FMath::Frac(J*.317f))*(1-Ease((T/Life-.69f)/.31f));
  FQuat Q=FRotator(T*455+J*86,J*137+T*205,T*340).Quaternion();
  V X=Q.GetAxisX()*Width,Y=Q.GetAxisY()*Width*.67,Z=Q.GetAxisZ()*Width*(Rime?2.27:1.44);
  const V Ridge[]={Hub+X,Hub+Y,Hub-X*.86,Hub-Y*.81};
  for(int I=0;I<4;I++){
   Facet(Hub+Z,Ridge[(I+1)%4],Ridge[I]);
   Facet(Hub-Z*.72,Ridge[I],Ridge[(I+1)%4]);
  }
  Stroke(Hub-Z*.46,Hub+Z*.43,4,Ink(Rime?"b8ffff":"ff5c1c"),.6f);
 }
 if(RockPoints.Num())StoneBurst->CreateMeshSection(0,RockPoints,RockIds,RockNormals,{},RockTints,{},false);
 else if(StoneBurst->GetNumSections())StoneBurst->ClearAllMeshSections();
}else if(StoneBurst&&StoneBurst->GetNumSections())StoneBurst->ClearAllMeshSections();
