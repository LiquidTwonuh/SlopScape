ArtEchoes.RemoveAll([&](const ArtEcho& Stamp){return Time-Stamp.Birth>=Stamp.Life||Time<Stamp.Birth;});
if(ArtEchoes.Num()>32)ArtEchoes.RemoveAt(0,ArtEchoes.Num()-32,EAllowShrinking::No);
// One translucent draw for elemental art. The blade and lightning filaments
// remain in the additive trail pass. Positions are world space in centimetres.
{
 enum Brush { Glow, Glint, Mist, Magma, Fire, Surge, Glass };
 static const auto Coal=Ink("57243b"),Ash=Ink("48354c"),Ember=Ink("ff4910"),
   Gold=Ink("ffae30"),Rime=Ink("39beff"),Snow=Ink("b6fff9"),Volt=Ink("9470ff"),
   StormBlue=Ink("363592"),Plum=Ink("8044ff");
 const bool Rich=Video.Effects>=2;
 const int Limit=Rich?1440:Video.Effects==1?930:580;
 TArray<V> Points;
 TArray<FVector2D> Paper,Params;
 TArray<FColor> Pigment;
 TArray<int32> Faces;
 auto Dab=[&](Brush Shape,V At,V X,V Y,FLinearColor Paint,float Strength,float ClockS){
  if(Strength<.008f||Points.Num()>=4*Limit||V::DistSquared(At,Eye)>5800.*5800)return;
  // Suppress the camera filling up when the hero dashes through a plume.
  Strength*=Sat((V::Distance(At,Eye)-36.)/(24.+.85*FMath::Max(X.Size(),Y.Size())));
  if(Strength<.008f)return;
  const int Base=Points.Num();
  Points.Append({At-X-Y,At+X-Y,At+X+Y,At-X+Y});
  Paper.Append({{-1,-1},{1,-1},{1,1},{-1,1}});
  Paint.A=Sat(Strength);
  const FColor Dye=Paint.ToFColor(false);
  for(int J=0;J<4;++J){Pigment.Add(Dye);Params.Emplace(double(Shape),ClockS);}
  Faces.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
 };
 auto BrushAt=[&](Brush Shape,V At,V Axis,float Width,float Height,FLinearColor Paint,float Strength,float ClockS=0.f){
  V Look=(Eye-At).GetSafeNormal();
  V X=(Axis^Look).GetSafeNormal();
  if(X.IsNearlyZero())X=(Right^Look).GetSafeNormal();
  Dab(Shape,At,X*Width,(Look^X)*Height,Paint,Strength,ClockS);
 };
 auto DotAt=[&](Brush Shape,V At,float R,FLinearColor Paint,float Strength,float ClockS=0.f){
  BrushAt(Shape,At,Up,R,R,Paint,Strength,ClockS);
 };
 auto Pool=[&](V At,float R,FLinearColor Paint,float Strength,float ClockS){
  Dab(Surge,At+Up*19,V(R,0,0),V(0,R,0),Paint,Strength,ClockS);
 };
 // A coherent channel between two points with branching leaders. Only
 // the fine discharge changes during the initial strike and afterimage.
 auto Fork=[&](V From,V To,float Seed,float Strength){
  V D=To-From,Axis=D.GetSafeNormal(),Cross=(Axis^Up).GetSafeNormal();
  if(Cross.IsNearlyZero())Cross=Right;
  V Y=Axis^Cross;
  float Amp=FMath::Min(float(D.Size())*.093f,74.f);
  V Prev=From;
  for(int J=1;J<=26;++J){
   float U=J/26.f,A=Seed+J*2.32f;
   V Path=From+D*U+Amp*S(U*PI)*(Cross*(.48*S(A)+C(Seed+U*14))+Y*(.55*C(2*A)+S(Seed-U*17)));
   Stroke(Prev,Path,19,Volt,Strength*.29f);
   Stroke(Prev,Path,3.7,Snow,Strength);
   if(J%5==2){
    V Leaf=Path,Ray=Cross*S(A)+Y*C(A)+Axis*.4;
    for(int M=1;M<=6;++M){
     V Next=Leaf+Amp*(.28*Ray+.19*Cross*C(A+M*4)+Y*.2*S(M*4));
     Stroke(Leaf,Next,3-.35*M,Volt,Strength*(1-.11f*M));Leaf=Next;
    }
    DotAt(Glow,Path,61,Volt,Strength*.56);
   }
   Prev=Path;
  }
 };
 // The charge follows the animated weapon including while priming a
 // ground spell. The projectile simulation retains its original aim ray.
 if(P.Weapon&&Sheet.Mage()&&(Prime>=0||P.Mode==Channel||P.Mode==Lunge)){
  const bool SoulCast=Sheet.Style()==6;
  const int Spell=Prime>=0?ArtBase(Sheet.Style(),Sheet.Action(Prime)):P.Skill;
  const int SpellId=Prime>=0?Sheet.Action(Prime):BranchArt;
  const bool Holy=!SoulCast&&SpellId>=10&&SpellId<15;
  const bool Cold=Spell==1||Spell==3||Spell==8;
  const bool Shock=Spell==2||Spell==4||Spell==7;
  const auto Light=SoulCast?Hue:Holy?Gold:Cold?Rime:Shock?Volt:Ember;
  V Tip=P.Weapon->GetComponentTransform().TransformPosition(Up*88);
  float T=P.Clock/FMath::Max(P.Impact,.03f);
  float Power=Prime>=0?.49f+.06f*S(Time*8):(.22f+.78f*Ease(T))*(1-Ease((T-1)/.78f));
  float Radius=Power*(Spell>=3&&Spell<=6?65:41);
  // A short transfer of light from the free palm makes the second
  // hand readable during the gather. It dissipates as the cast breaks.
  if(P.Mode==Channel&&Prime<0&&P.Mesh[10]&&T<1.08f){
   const V Palm=P.Mesh[10]->GetComponentTransform().TransformPosition(V(12.1,-40.9,82.7));
   const float PalmLight=Ease(T/.45f)*(1-Ease((T-.68f)/.4f));
   DotAt(Glow,Palm,27,Light,PalmLight*.71f);
   DotAt(Glint,Palm,18,Light,PalmLight);
   if(Rich)for(int J=0;J<9;J++){
    const float ToTip=Sat((T-.32f-.025f*J)/.53f);
    const V Across=Dir(P.Yaw-90);
    const V Bend=(Up*31+Across*(22.+J*2)+Dir(P.Yaw)*45)*S(ToTip*PI);
    const V Mote=Palm+(Tip-Palm)*ToTip+Bend;
    DotAt(Glint,Mote,11-J*.55f,Light,PalmLight*S(ToTip*PI));
   }
  }
  DotAt(Glow,Tip,Radius*2.05,Light,Power*.67f);
  for(int J=0;J<(Rich?16:8);++J){
   float U=FMath::Frac(Time*1.93f+J*.618f);
   V Spot=Tip+(Dir(J*137+U*212)+Up*S(6*U+J))*Radius*2*(1-U);
   DotAt(Glint,Spot,4+10*U,Light,Power*S(PI*U));
  }
  DotAt(Cold?Glass:Fire,Tip,Radius,Light,Power,Time*3);
  DotAt(Glint,Tip,Radius*1.9,Cold?Snow:Shock||SoulCast?Light:Gold,Power);
  Bounce(Tip,Light,Power*2800);
 }
 for(const Bolt& B:Shots){
  if(!B.Elemental())continue;
  const float T=Sat(B.Age/B.Life);
  const bool Big=B.Radius>=400,Cold=B.Kind==1;
  const V Tip=B.HasTip?B.Tip:B.P;
  if(B.Kind==2){
   Fork(Tip,B.End,3+int(B.Age*24)*.63f,1-.37*T);
   DotAt(Glint,B.End,111,Volt,1);
   Bounce(B.End,Volt,5600);
   continue;
  }
  const V D=B.End-B.P,Axis=D.GetSafeNormal(),Cross=(Axis^Up).GetSafeNormal(),High=Cross^Axis;
  auto TraceAt=[&](float U){
   return B.VisualAt(U);
  };
  V Head=TraceAt(T);
  float R=Big?203:Cold?39:51;
  const auto Light=Cold?Rime:Ember;
  float Wake=FMath::Min(T,float(R*(Big?6.9:8.4)/FMath::Max(1.,D.Size())));
  if(Big)Pool(B.End,518,Ember,.48+.46*T,B.Age*4);
  DotAt(Glow,Head,R*2.8,Light,.56);
  int Bands=Big?27:13;
  for(int J=Bands;J>0;--J){
   float U=float(J)/Bands,A=B.Age*13-U*9;
   V Ray=Cross*C(A)+High*S(A);
   V Tail=TraceAt(T-Wake*U)+Ray*U*R*.53;
   float Width=R*(1-.8f*U);
   if(!Cold&&J%2)DotAt(Mist,Tail+Up*R*U,Width*2.6,Ash,.81*(1-U),A*.49);
   BrushAt(Cold?Glass:Fire,Tail,-Axis,Width,Width*2.15,Light,(1-U)*.81,A);
   if(J%2==0)DotAt(Glint,Tail+Ray*R*.94,R*.31,Cold?Snow:Gold,1-U);
  }
  if(Big){
   for(int J=0;J<15;++J){
    float A=J*2.4+B.Age*3;
    V Q=Head+(Cross*S(A)+High*C(A))*R*.64;
    BrushAt(Fire,Q-Axis*R*.35,-Axis,R*.32,R*(.71+.31*S(J+B.Age*14)),Ember,.91,J+B.Age*6);
   }
   DotAt(Magma,Head,R,Ember,1,Time*2);
  }else{
   BrushAt(Cold?Glass:Fire,Head,-Axis,R,Cold?R*2.3:R*1.32,Light,1,Time*5);
   DotAt(Glint,Head,R*1.41,Cold?Snow:Gold,.93);
  }
  Bounce(Head,Light,Big?18400:4700);
 }
 // Delayed contacts survive a weapon change. Keep the bloom short so
 // the centre of a pack reappears before the caster can fire again.
 for(const ArtEcho& Stamp:ArtEchoes){
  int Id=Stamp.Id;
  float Age=Time-Stamp.Birth,U=Sat(Age/Stamp.Life);
  V At=Stamp.A;
  if(Id==120||Id==121||Id==122||Id==126){
   bool Big=Id==126,Cold=Id==121,Shock=Id==122;
   auto Light=Cold?Rime:Shock?Volt:Ember;
   float R=Big?430:Cold?119:Shock?158:350;
   float Wave=1-FMath::Square(1-Sat(U*1.7f)),Pop=1-Ease(U*(Big?7.5f:4.9f));
   float Fade=1-Ease((U-.14f)/.86f);
   V Heart=At+Up*(R*.21);
   if(Shock&&U<.34f)Fork(Stamp.B,At,3.63f,Pop*.68);
   DotAt(Glow,Heart,R*1.42,Light,.82*Pop);
   Pool(At,R*1.19*Wave,Light,Fade,Age*3);
   Bounce(Heart,Light,(Big?23800:9100)*Fade);
   for(int J=0;J<(Big?21:12);++J){
    V Ray=Dir(J*137.51+Stamp.Yaw);
    V Drift=At+Ray*R*Wave*(.35+.51*FMath::Frac(J*.618f))+Up*R*(.08+U*(.14+.52*FMath::Frac(J*.37f)));
    if(!Cold&&!Shock){
     DotAt(Mist,Drift,R*(.36+.27*U),Big?Ash:Coal,Fade*.85,J+Age*1.8f);
     BrushAt(Fire,Drift,Ray*.66+Up,R*.26,R*(.45+.26*S(J)),J%3?Ember:Gold,Fade*(1-U),J+Age*6);
    }else if(Cold){
     BrushAt(Glass,Drift,Ray+Up*.47,14*Fade,69*Fade,Rime,Fade,Age*3+J);
    }else if(J<6)Fork(Heart,Drift+Ray*52,J,Pop*.76f);
   }
   if(!Shock&&!Cold)DotAt(Fire,Heart,R*(.53+.52*Wave),Ember,Pop,Age*9);
   DotAt(Glint,Heart,R*.76,Cold?Snow:Shock?Volt:Gold,Pop*.72);
   // Incandescent fragments separate from the flash and arc into
   // the smoke. Their paths are seeded by fragment, independent of FPS.
   if(Big){
    for(int J=0;J<(Rich?18:9);++J){
     float FlightFrac=Sat(U*(1.14f+.46f*FMath::Frac(.381f*J)));
     V Ray=Dir(137.51*J);
     float ArcH=R*(.29+.79*FMath::Frac(J*.754f));
     auto DebrisAt=[&](float T0){return At+Ray*R*T0*(.61+.49*S(J*7))+Up*(ArcH*4*T0*(1-T0)+22);};
     V Rock=DebrisAt(FlightFrac);
     float Size=(17+24*FMath::Frac(J*.277f))*(1-Ease((FlightFrac-.56f)/.44f));
     if(Size<1)continue;
     V Smear=DebrisAt(Sat(FlightFrac-.065f));
     BrushAt(Fire,(Rock+Smear)*.5,Smear-Rock,Size*.6,Size+V::Dist(Rock,Smear)*.71,Ember,.74,J+Age*8);
     DotAt(Magma,Rock,Size,Ember,1,J+Age*3);
    }
   }
   for(int J=0;J<(Rich?54:23);++J){
    V Ray=Dir(137.51*J);
    float K=FMath::Frac(J*.382f);
    V Speed=Ray*(.26+K*.71)+Up*(.4+.88*C(J*34));
    V Spot=Heart+R*U*(Speed-Up*U*.79);
    BrushAt(Glint,Spot,Speed-Up*U*1.58,6+K*8,14+K*43,Cold?Snow:Shock?Volt:Gold,Fade);
   }
  }else if(Id>=27&&Id<=29){
   float Wave=1-FMath::Square(1-U),Fade=1-Ease(U);
   if(Id==27)Pool(At,395*Wave,Plum,Fade,Age);
   for(int J=0;J<21;++J){
    V Ray=Dir(Stamp.Yaw+(Id==28?(J-10)*5.2f:J*137.51f));
    V Spot=At+Ray*((Id==28?550:284)*Wave)+Up*(47+37*C(J)+73*U);
    if(Id==28)BrushAt(Glass,Spot,Ray+Up*.44,18*Fade,(69+37*S(J*17))*Fade,Rime,Fade,Age*6+J);
    else{
     DotAt(Mist,Spot,89,Id==27?StormBlue:Coal,Fade*.79,J+Age);
     BrushAt(Glint,Spot,Ray,9,65,Id==27?Volt:Gold,Fade);
    }
   }
  }
 }
 // Lay wakes along the distance actually travelled, even if a wall
 // interrupts the dash. Each sample fades independently.
 SpellWake.RemoveAll([&](const ArtEcho& A){return Time-A.Birth>A.Life||Time<A.Birth;});
 if(Sheet.Style()==2&&P.Mode==Lunge&&P.Skill>=7){
  V Here=P.Feet()+Up*74;
  if(SpellWake.IsEmpty()||V::DistSquared(SpellWake.Last().A,Here)>36*36)
   SpellWake.Add({P.Skill,Here,Dir(P.Yaw+90),Time,.38f,P.Yaw});
 }
 V PrevSpot[2]{};
 for(const auto& Mark:SpellWake){
  float U=Sat((Time-Mark.Birth)/Mark.Life);
  const auto Light=Mark.Id==7?Plum:Mark.Id==8?Rime:Ember;
  V At=Mark.A+Up*(71*U);
  DotAt(Mist,At,116,Light,.61*(1-U),Time*2);
  for(int Sign:{-1,1}){
   V Ray=Mark.B*Sign;
   V Spot=At+Ray*(33+U*34)+Up*(Sign*29*C(Mark.Birth*24));
   V& Prev=PrevSpot[Sign>0?1:0];
   if(!Prev.IsZero()&&V::DistSquared(Prev,Spot)<330.*330){
    V Along=Prev-Spot;
    BrushAt(Mark.Id==8?Glass:Fire,(Spot+Prev)*.5,Along,28*(1-U),Along.Size()*1.15+25,Light,.69*(1-U),Time*4);
    Stroke(Prev,Spot,4*(1-U),Light,.72*(1-U));
   }
   Prev=Spot;
   DotAt(Glint,Spot+Ray*17+Up*23,18,Light,1-U);
  }
 }
 for(const auto& Field:Storms){
  if(Field.Style!=2)continue;
  const bool Cold=Field.Kind==3,Shock=Field.Kind==2;
  const auto Light=Cold?Rime:Shock?Volt:Ember;
  float Age=(Cold?3.5f:Shock?3.1f:3.7f)-Field.Life;
  float Rise=Ease(Age/.24f),Fade=Sat(Field.Life*2.7f);
  V O=Field.Center;
  Pool(O,546*(.63+.37*Rise),Light,Fade*(.65+.2*C(Age*13)),Age*2);
  Bounce(O+Up*98,Light,Fade*(Cold||Shock?8100:11700)*(1+.18*S(Age*14)));
  if(Shock){
   for(int J=0;J<15;++J){
    V Ray=Dir(J*137+Age*45);
    DotAt(Mist,O+Ray*298+Up*(583+64*C(J+Age*3)),327,StormBlue,.76*Fade*Rise,J+Age);
   }
   float Strike=Age*4.35f;
   int Ord=int(Strike);
   V Contact=O+Dir(Ord*137.51)*FMath::Sqrt(FMath::Frac(Ord*.75488f))*390;
   float Pulse=Fade*(1-Ease(FMath::Frac(Strike)));
   Fork(Contact+Up*680+Dir(Ord*209)*141,Contact,Ord*3.41f,Pulse);
   DotAt(Glow,Contact+Up*55,231,Volt,Pulse*.92);
   DotAt(Glint,Contact+Up*41,145,Snow,Pulse);
   Pool(Contact,170,Volt,Pulse,Age);
  }
  if(Cold){
   // Discontinuous wind bands with independently tapered tips.
   for(int J=0;J<(Rich?6:3);++J){
    V Last=O;
    for(int M=0;M<=29;++M){
     float U=M/29.f;
     V At=O+Dir(Age*182+J*137+U*143)*(288+106*U+44*S(J*3))+Up*(253+91*S(J*7+Age*3)-U*183);
     if(M)Stroke(Last,At,(3+5*S(U*PI)),Rime,Fade*Rise*S(PI*U)*.52);
     Last=At;
    }
   }
  }
  for(int J=0;J<(Rich?39:23);++J){
   float U=FMath::Frac(Age*(Cold?.72f:1.14f)+J*.618f),Life=Fade*Rise*S(U*PI);
   float R=FMath::Sqrt(FMath::Frac(J*.7531f))*427;
   V Ray=Dir(J*137.51+Age*(Cold?121:Shock?46:26));
   V Spot=O+Ray*R;
   if(Cold){
    V IceFlow=(Up^Ray)*1.8-Up;
    DotAt(Mist,Spot+Up*(35+131*U),176,Snow,Life*.43,J+Age);
    BrushAt(Glass,Spot+Up*(526*(1-U)),IceFlow,11,84,Rime,Life,Age*2+J);
   }else if(!Shock){
    V Plume=Spot+Up*(37+U*133);
    DotAt(Mist,Plume+Up*94,133,Ash,.63*Life,Age+J);
    BrushAt(Fire,Plume,Up+Ray*.4,63,172+74*S(J*14),Ember,Life*.79,Age*4+J);
    BrushAt(Fire,Spot+Up*53,Up+Ray*.2,49,92,Gold,Life*.81,Age*5+J);
   }
   for(int M=0;M<(Rich?3:1);++M){
    float Wisp=FMath::Frac(U+M*.3819f);
    V Dust=Spot+Up*(Cold||Shock?511*(1-Wisp):56+Wisp*271)+Dir(M*137+Age*120)*61;
    DotAt(Glint,Dust,Cold?15:9,Cold?Snow:Shock?Volt:Gold,Fade*Rise*S(PI*Wisp));
   }
  }
 }
 // The exterior hearth uses the lodge's local frame, so it follows
 // the building when moved in Placement Studio.
 for(const auto& Room:Rooms)if(Room.Role==1&&V::DistSquared(Room.Floor,Eye)<2400.*2400){
  V CoalBed=Room.Floor+Room.Out*(Room.Frontage+125)+(Room.Out^Up)*277+Up*103;
  float Fade=1-Ease((V::Dist(Eye,CoalBed)-1320)/660);
  DotAt(Glow,CoalBed+Up*12,121,Ember,.48*Fade);
  for(int J=0;J<9;++J){
   V Base=CoalBed+(Room.Out^Up)*(J-4)*12;
   float U=FMath::Frac(Time*1.26f+J*.618f);
   BrushAt(Fire,Base+Up*(21+10*C(J+Time*5)),Up+Room.Out*.12,22,51+24*S(Time*7+J),J%3?Ember:Gold,Fade*.69,J+Time*4);
   DotAt(Glint,Base+Up*(U*95)+Room.Out*(34*U),6,Gold,S(U*PI)*Fade);
  }
 }
 #include "ArtFX.inl"
 // Draw small glancing embers in world space instead of HUD lines
 // through enemies, scenery and walls. Damage numbers stay in the HUD.
 for(const auto& Spark:Sparks)if(Spark.Label.IsEmpty()){
  BrushAt(Glint,Spark.P,Spark.Velocity,Spark.Radius*2.9,Spark.Radius*4+Spark.Velocity.Size()*.042,Spark.Tint,Sat(Spark.Life*9));
 }
 if(!Points.IsEmpty()){
  if(!PaintLayer){
   PaintLayer=NewObject<UProceduralMeshComponent>(Host);
   PaintLayer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   PaintLayer->SetCanEverAffectNavigation(false);
   PaintLayer->SetCastShadow(false);
   PaintLayer->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mill/M_Spell.M_Spell")));
   Host->AddInstanceComponent(PaintLayer);PaintLayer->RegisterComponent();
  }
  PaintLayer->CreateMeshSection(0,Points,Faces,{},Paper,Params,{},{},Pigment,{},false);
 }else if(PaintLayer&&PaintLayer->GetNumSections())PaintLayer->ClearAllMeshSections();
}
