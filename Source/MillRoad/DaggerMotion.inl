// Paired-knife basics. Solve two independent grips against the advancing
// shoulders. The arts keep their own recorded and authored movement.
FSwordTake KnifeBeat(int Beat,float Phase,float Contact,float Crossing){
 FSwordTake Pose{};
 const float Before=Sat(Phase/Contact);
 const float Wind=1-Ease((Before-.27f)/.73f);
 const float After=Phase-Contact;
 const float Follow=Ease((After-Crossing*.7f)/.203f);
 const float Drive=(1-Wind)*(1-.65f*Follow);
 const bool PointBeat=Beat==0,Backhand=Beat==1;
 const float Turn=PointBeat?23*Wind-35*Drive:Backhand?-33*Wind+29*Drive+43*Follow:16*Wind-15*Drive;
 const float Pitch=PointBeat?11+18*Drive:Backhand?8+12*Drive:5+24*Drive+15*Follow;
 const float Roll=PointBeat?8*Wind-9*Drive:Backhand?-12*Wind+9*Drive:8*Drive;
 Pose.Hip=V(15*Drive-5*Wind,(Backhand?-6:5)*Drive,84-7*Drive-(Beat==2?7*Follow:0));
 Pose.Pelvis=FRotator(-6,Turn*.56f,Roll*.32f).Quaternion();
 Pose.Rib=Pose.Pelvis.RotateVector(Up*13);
 Pose.Chest=FRotator(-Pitch,Turn,Roll).Quaternion();
 Pose.Head=FRotator(-Pitch*.22f,Turn*.16f,Roll*.25f).Quaternion();
 const V Centre=Pose.Rib+Pose.Chest.RotateVector(Up*39.8);
 for(int J=0;J<2;++J){
  const double Side=J?-1.:1.;
  const bool Armed=Beat==2||J==int(Backhand);
  const double Reach=Armed?5*Drive:-4*Drive;
  Pose.Shoulder[J]=Centre+Pose.Chest.RotateVector(V(Reach,21.1*Side,0));
  Pose.Pole[J]=V(-.43,Side*(Armed?.68:.88),-.88);
  Pose.Heel[J]=J?0:29*Drive;
  if(!Armed){
   // Pull the idle knife into a guard clear of the other wrist.
   Pose.Hand[J]=Centre+V(27-17*Drive,Side*(34+12*Drive),-13-18*Drive);
   Pose.Axis[J]=V(.84,.48*Side,.1+.41*Drive).GetSafeNormal();
   continue;
  }
  // Attack one shoots straight out, two cuts back across from the left,
  // three crosses both points at different heights to keep the fists clear.
  const double Slope=Beat==2?.59:.32;
  const V Across=V(0,Side,Slope).GetSafeNormal();
  const double Height=Beat==2&&J?133.:108.;
  const double Degrees=PointBeat?18*Wind-6*Follow:
                       Backhand?84*Wind-63*Follow:57*Wind-11-49*Follow;
  const double Sweep=PointBeat?19*Wind-5*Follow:
                     Backhand?47*Wind-31*Follow:34*Wind+12-35*Follow;
  const double Angle=FMath::DegreesToRadians(Degrees);
  Pose.Axis[J]=Front*FMath::Cos(Angle)+Across*FMath::Sin(Angle);
  Pose.Flat[J]=(Across^Front)*Side;
  const V Root=Pose.Hip+Pose.Shoulder[J];
  V Palm=Up*Height+Across*Sweep;
  const double Span=67.5-(PointBeat?36.:20.)*Wind-(PointBeat?24.:6.)*Follow;
  const double AcrossSq=FMath::Square(Palm.Y-Root.Y)+FMath::Square(Palm.Z-Root.Z);
  Palm.X=Root.X+FMath::Sqrt(FMath::Max(0.,Span*Span-AcrossSq));
  Pose.Hand[J]=Palm-Pose.Hip;
 }
 return Pose;
}

bool DaggerMotion(const Unit& U,float Phase,float Contact,FSwordTake& Pose){
 const float Crossing=FMath::Min(.11f,(1.f/60.f)/FMath::Max(.05f,U.Duration));
 Pose=KnifeBeat(U.Variant,Phase,Contact,Crossing);
 const float Gather=Ease(Phase/(Contact*.59f));
 const float Carry=MaceRecovery(U.SwingCarry)*(1-Gather);
 if(Carry>0){
  const auto Last=KnifeBeat((U.Variant+2)%3,U.SwingCarry+.31f*Phase,U.SwingImpact,Crossing);
  Pose.Crossfade(Last,Carry/(Gather+Carry),false);
 }
 Pose.Weight=(Gather+Carry)*MaceRecovery(Phase);
 return true;
}
