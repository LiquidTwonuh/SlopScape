// Enemy-only attack layers. Yaw and translation belong to the chase
// controller. Every target below is local to the travelling capsule.
struct FPounce {
 float Weight=0,Load=0,Reach=0,Fold=0,Land=0,Open=0;
 V Offset=V::ZeroVector;
 float Pitch=0,Look=0,Stream=0;

 explicit FPounce(const Unit& U){
  const auto& H=U.Chase;
  if(U.Mode!=Idle||H.Stage<2||!U.Pursuer())return;
  const float T=H.Alpha();
  Weight=1;
  if(H.Stage==2){
   // Catch on the forepaws, rock back, then open the jaw just before launch.
   Weight=Ease(T/.37f);
   Load=.33f*Ease(T/.22f)+.67f*Ease((T-.19f)/.68f);
   Open=Ease((T-.54f)/.41f);
  }else if(H.Stage==3){
   Load=1-Ease(T/.19f);
   Fold=Ease(T/.17f)*(1-Ease((T-.23f)/.34f));
   Reach=Ease((T-.09f)/.34f)*(1-Ease((T-.77f)/.23f));
   Open=1-Ease((T-.65f)/.18f);
   Land=Ease((T-.81f)/.19f);
  }else{
   // Recoil on contact even when the target intercepts the leap early.
   Weight=1-Ease((T-.24f)/.76f);
   Land=1-Ease((T-.16f)/.50f);
  }
  const float AirTime=H.Stage==3?Sat((T-.065f)/.85f):0;
  const float Height=49*4*AirTime*(1-AirTime);
  Offset=V(-12*Load+9*Reach+6*Land,0,Height-18*Load-13*Land);
  Pitch=-10*Load+14*Fold-7*Reach-9*Land;
  Look=6*Load-12*Fold-11*Reach+8*Land;
  Stream=19*Load-17*Fold+6*Reach+23*Land;
 }

 V PawTarget(int J,V Paw)const{
  const bool Fore=J<2;
  const double Side=J%2?-1.:1.;
  // Leave a little space between each pair. The rear hocks come under
  // the hips on take-off and trail behind the reaching forelegs.
  const double X=Fore?5*Load+6*Fold+37*Reach+15*Land:
                        -7*Load+17*Fold-35*Reach-12*Land;
  const double Z=Fore?32*Fold+26*Reach:25*Fold+33*Reach;
  const double Hop=FMath::Max(0.,Offset.Z+18*Load+13*Land);
  return Paw+V(X+Side*5*Reach,Side*(4*Load+5*Reach+3*Land),Hop+Z+Side*4*Fold);
 }
};

// Reuse the rig's hip, boot and hand solvers. The guard presents its
// left shoulder. The swordsman passes the right shoulder through instead.
float BarrowMotion(const Unit& U,FlintFrame& Out){
 const auto& H=U.Chase;
 const bool Guarded=U.Role==1;
 const float T=H.Alpha();
 const double Lead=Guarded?-1.:1.;
 const double Pump=C(U.Phase-.4);
 const FlintFrame RunPose={
  {1,2*Pump,85-3*S(U.Phase*2)}, {-6,10*Pump,4*Pump},
  {-25,10-12*Pump,-3+4*Pump}, {-4,3*U.TurnBank,2*Pump},
  {8-18*Pump,44,-32-11*Pump}, {28+14*Pump,-39,-28+11*Pump},
  {-8+9*Pump,93+21*Pump,-39}, {12,14,0}, V::ZeroVector,V::ZeroVector,14
 };
 if(H.Stage==1){Out=RunPose;return Ease(H.Clock/.15f);}

 const FlintFrame Ready=Guarded?FlintFrame{
  {-7,5,72}, {-13,19,-7}, {-32,29,-13}, {-7,5,-5},
  {-13,46,-25},{28,-36,13},{-13,113,-11},{21,18,0},
  {-29,0,5},{24,0,0},19
 }:FlintFrame{
  {-10,5,74}, {-6,22,6}, {-12,41,7}, {-5,4,-4},
  {6,48,5},{40,-30,-17},{9,-15,-54},{49,9,0},
  {-27,0,0},{27,0,-4},16
 };
 const FlintFrame Drive=Guarded?FlintFrame{
  {6,-4,75}, {-14,18,-5}, {-40,26,-11}, {-9,3,-6},
  {-19,49,-21},{44,-36,19},{-19,122,-3},{27,9,0},
  {-40,0,42},{39,0,-5},17
 }:FlintFrame{
  {12,2,72}, {-17,-19,7}, {-39,-23,9}, {-8,-3,4},
  {61,34,25},{-22,-51,-24},{-8,1,-82},{12,24,0},
  {48,0,-7},{-39,0,42},16
 };
 if(H.Stage==2){
  // First arrest the run. Rotate the hips into the plant and let the
  // sword and shield follow with a short delay. Hold a readable contour.
  const float Brace=Ease(T/.63f),Draw=Ease((T-.13f)/.62f);
  Out=FlintBlend(RunPose,Ready,Brace);
  Out.Grip=Mix(RunPose.Grip,Ready.Grip,Draw);
  Out.Fist=Mix(RunPose.Fist,Ready.Fist,Draw);
  Out.Maul=Mix(RunPose.Maul,Ready.Maul,Draw);
  const double Breath=S(PI*Sat((T-.53f)/.47f));
  Out.Hip.Z+=3*Breath;
  Out.Chest.X+=5*Breath;
  Out.Grip.Z+=7*Breath;
  Out.RightBoot=Ready.RightBoot;Out.LeftBoot=Ready.LeftBoot;
  Out.LeftBoot.Y+=12*S(PI*Brace);
  return 1;
 }
 if(H.Stage==3){
  const float Body=Ease(T/(Guarded?.24f:.56f));
  const float Extend=Ease((T-(Guarded?.08f:.29f))/(Guarded?.33f:.35f));
  Out=FlintBlend(Ready,Drive,Body);
  Out.Grip=Mix(Ready.Grip,Drive.Grip,Extend);
  Out.Fist=Mix(Ready.Fist,Drive.Fist,Extend);
  Out.Maul=Mix(Ready.Maul,Drive.Maul,Extend);
  // Two alternating plants per stride, tied to distance rather than FPS.
  // Finish on the striking side so the weight stays behind the weapon.
  const double Stride=Guarded?272.:307.;
  const double Step=FMath::Fmod(double(H.Distance)/Stride,1.);
  const float Travel=Ease(T/.125f)*(1-Ease((T-.58f)/.32f));
  Out.RightBoot=Mix(Out.RightBoot,FlintBoot(FMath::Fmod(Step+.5,1.),Stride),Travel);
  Out.LeftBoot=Mix(Out.LeftBoot,FlintBoot(Step,Stride),Travel);
  Out.Hip.Z+=(Guarded?7.:12.)*Travel-4*Travel*C(4*PI*Step);
  Out.Hip.Y+=3*Travel*C(2*PI*Step);
  Out.Chest.Z+=5*Travel*C(2*PI*Step-.34);
  return 1;
 }
 const float Catch=Ease(T/.22f),Settle=Ease((T-.18f)/.51f);
 Out=Drive;
 Out.Hip+=V(6*Catch-15*Settle,Lead*3*Catch,-7*Catch+17*Settle);
 Out.Chest.X+=-8*Catch+26*Settle;
 Out.Chest.Y+=Lead*(-7*Catch+20*Settle);
 Out.Look.X+=-10*Catch+14*Settle;
 Out.Grip+=Guarded?V(17,0,-8)*Settle:V(-24,8,-41)*Settle;
 Out.Maul+=Guarded?V(-9,-14,-17)*Settle:V(-31,32,0)*Settle;
 Out.Fist+=Guarded?V(-14,-3,-10)*Settle:V(38,9,-13)*Settle;
 V& Rear=Guarded?Out.RightBoot:Out.LeftBoot;
 Rear=Mix(Rear,V(-19,0,0),Settle);
 Rear.Y+=12*S(PI*Settle);
 return 1-Ease((T-.52f)/.48f);
}
