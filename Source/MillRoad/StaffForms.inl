// FBoForm's staff-only targets. Boot coordinates are relative to the actor's
// floor before whole-body rotation. Hands stay relative to the collar, so
// a low bow stance actually lowers the point and the caster's line of sight.
struct FStaffFoot {
 V Ankle,Knee;
 float Toe,Yaw;
 void Approach(const FStaffFoot& Goal,float Amount){
  Ankle=Mix(Ankle,Goal.Ankle,Amount);
  Knee=Mix(Knee,Goal.Knee,Amount);
  Toe+=Amount*(Goal.Toe-Toe);
  Yaw+=Amount*(Goal.Yaw-Yaw);
 }
};
bool Trained=false;
FStaffFoot Boot[2]={
 {V(-18,18,10.2),V(1,.27,0),0,21},
 {V(23,-16,10.2),V(1,-.16,0),0,-9}
};
V Shoulders=V::ZeroVector; // right and left scapular reach, right shoulder rise
float Cartwheel=0,Spot=0,Brace=0;
// A perch transfers support from hands to boot and back. Keep the pole
// independent of the wrists only for that interval, including the toe flick.
static constexpr float CapHeight=2.f*HalfBo+2.f;
float Stake=0,PressDown=0,FlickUp=0;
V Cap() const {return V(30,20,CapHeight-Lift);}

void StaffForm(float T,float Contact,int Skill,int Beat,bool Counter){
 Trained=true;
 auto Ramp=[T](float A,float B){return Ease((T-A)/(B-A));};
 auto Wave=[&](float Start,float Peak,float End){return Ramp(Start,Peak)*(1-Ramp(Peak,End));};
 auto Hold=[&](float Start,float Peak,float Fade,float End){return Ramp(Start,Peak)*(1-Ramp(Fade,End));};
 auto Jump=[T](float Start,float End){
  const float U=Sat((T-Start)/(End-Start));
  return 4*U*(1-U);
 };
 auto Step=[&](int J,V Ankle,float Pitch,float Yaw,V Axis,float Amount){
  Boot[J].Approach({Ankle,Axis,Pitch,Yaw},Amount);
 };
 // Roll over a fixed toe. The ankle follows its 19 cm lever rather than
 // climbing vertically; settle the other heel before transferring weight.
 auto Bow=[&](float Amount,float LongStep,float Rock,float High){
  const float Angle=FMath::DegreesToRadians(Rock);
  Step(0,V(-23+10*S(Angle)+19*(1-C(Angle)),20,10.2*C(Angle)+19*S(Angle)),
       Rock,31,V(1,.48,.05),Amount);
  Step(1,V(LongStep,-18,10.2),0,-8,V(1,-.18,.04),Amount);
  Boot[1].Ankle.Z+=High;
  Boot[1].Toe-=High*.87f;
 };
 const float Set=Wave(0,Contact*.43f,Contact);
 const float Hit=Wave(Contact*.44f,Contact,Contact+.29f);
 const float Settle=Wave(Contact-.12f,Contact+.08f,Contact+.29f);
 const float Drive=Hold(.025f,Contact*.91f,Contact+.06f,.94f);
 Weight=Ramp(0,FMath::Min(.15f,Contact*.4f))*(1-Ramp(FMath::Max(.73f,Contact+.07f),1));
 Reach=Hit;
 if(Skill<0){
  switch(Beat){
   case 0:{ // Spring from a tucked rear elbow, shooting the pole through both hands.
    const float Slide=Wave(.16f,.415f,.78f);
    Belt=V(-9*Set+19*Hit,-5*Drive,-9-7*Set-5*Settle);
    Chest=V(3+17*Hit,21*Set-43*Hit,9*Set-11*Hit);Waist=12*Set-30*Drive;
    Shoulders=V(5*Hit-3*Set,3*Set,3*Hit);
    Handle=V(25+40*Slide,9-31*Drive,-28+17*Slide);
    Heading=49-43*Drive;Elevation=12-15*Slide;Lead=100+69*Slide;Span=41-14*Slide;
    Bow(Drive,47,30*Hit,8*Wave(.04f,.19f,.36f));
    break;
   }
   case 1:{ // Reverse the grip's leverage. The short hand pulls, the butt whips past.
    const float Arc=Ramp(.15f,.67f);
    const float Pull=Wave(.13f,.49f,.81f);
    Belt=V(12*Hit,8*Arc-3,-8-6*Pull);
    Chest=V(12*Hit,-36+78*Arc,-15*Set+17*Pull);Waist=-18+39*Ramp(.11f,.53f);
    Shoulders=V(-3*Pull,5*Hit,-3*Pull);
    Handle=V(43-16*Pull,13+14*Pull,2+12*Set-30*Arc);
    Heading=105+90*Arc+23*Hit;Elevation=-23+42*Arc;
    Span=39-9*Hit;Lead=84-48*Pull;
    Step(0,V(39,22,10.2),0,14,V(1,.32,.04),Drive);
    Boot[0].Ankle.Z+=14*Wave(.025f,.21f,.39f);
    Step(1,V(-21,-23,10.2),0,-42,V(1,-.48,.06),Drive);
    Boot[1].Ankle.Z+=8*Wave(.24f,.41f,.59f);
    break;
   }
   case 2:{ // A descending diagonal, both elbows overhead then low at the left hip.
    const float Arc=Ramp(.22f,.76f);
    const float Drop=Ramp(.28f,.62f);
    Belt=V(15*Hit,-8*Drop,4*Set-23*Settle);
    Chest=V(-11*Set+27*Settle,34-80*Ramp(.17f,.66f),19-38*Arc);
    Waist=19-47*Ramp(.12f,.53f);
    Shoulders=V(4*Hit,2*Set,4-8*Drop);
    Handle=V(31+28*Hit,27-62*Ramp(.19f,.62f),41-81*Drop);
    Heading=63-95*Arc-10*Hit;Elevation=58-89*Ramp(.19f,.63f);
    Lead=106+41*Drive;Span=43-15*Hit;
    Bow(Drive,50,25*Hit,12*Wave(.05f,.23f,.43f));
    break;
   }
   case 3:{ // Scoop up from a deep horse stance with the rear end above the elbow.
    const float Arc=Ramp(.17f,.61f);
    const float Rise=Wave(.17f,.57f,.86f);
    Belt=V(13*Hit,5*Set-6*Hit,-22*Set+3*Rise-7*Settle);
    Chest=V(23*Set-11*Rise,28-69*Arc,21-39*Arc);Waist=14-41*Ramp(.11f,.5f);
    Shoulders=V(5*Hit,-2*Hit,-4+8*Rise);
    Handle=V(37+23*Hit,34-61*Ramp(.12f,.48f),-45+67*Arc);
    Heading=53-94*Arc;Elevation=-32+69*Arc;
    Lead=116+38*Drive;Span=35-9*Hit;
    Step(0,V(-12,31,10.2),0,42,V(1,.72,0),Set);
    Bow(Drive,38,38*Rise,6*Set);
    break;
   }
   case 4:{ // Spot the target over the shoulder, then unwind a high spinning heel.
    const float Pivot=Ramp(.08f,.94f);
    const float FoldLeg=Hold(.13f,.36f,.67f,.89f);
    const float Snap=Wave(.4f,Contact,.75f);
    // The right foot points along +Y at impact, so face -90 at that beat.
    Turn=T<Contact?FMath::CubicInterp(0.f,0.f,270.f,234.f,Sat((T-.055f)/(Contact-.055f))):
      FMath::CubicInterp(270.f,164.f,360.f,0.f,Sat((T-Contact)/(.95f-Contact)));
    Spot=39*FoldLeg-35*Wave(.59f,.77f,.94f);
    Belt=V(-4*Snap,-9*FoldLeg,-13*Set+3*Snap-11*Wave(.68f,.83f,.97f));
    Chest=V(9*Set-10*Snap,-31*FoldLeg,-39*Snap);Waist=-25*Set+22*Snap;
    Handle=V(32,17,9+25*FoldLeg);
    Heading=79-26*FoldLeg;Elevation=12-28*Snap;Lead=89;Span=36;
    Shoulders=V(1,3,3*FoldLeg);
    Step(1,V(1,-7,10.2),0,25,V(1,-.23,0),FoldLeg);
    Step(0,V(-19,36,61),30,52,V(.96,.32,.5),FoldLeg);
    Step(0,V(9,80,115),-54,83,V(.9,.18,.94),Snap);
    Boot[1].Yaw+=16*S(2*PI*Pivot);
    break;
   }
  }
  return;
 }
 switch(Skill){
  case 0:{ // Balance over the right sole. The clock holds at .32 until recast.
   const float Dip=Wave(0,.064f,.16f);
   const float Rise=Sat((T-.068f)/.204f);
   const float Mount=Hold(.103f,.265f,.338f,.455f);
   const float Crouch=Hold(.208f,.305f,.326f,.395f);
   const float Cock=Ramp(.425f,.583f);
   const float Strike=Ramp(.585f,Contact);
   const float Impact=Wave(.617f,Contact+.027f,.986f);
   const float Air=Sat((T-.34f)/(Contact-.34f));
   // A short hop onto the cap, then a higher, asymmetric ballistic arc
   // from the pole to the ground. The boots absorb the last part of each.
   Lift=CapHeight*Rise*(2-Rise)*(1-Air)+4*214.f*Air*(1-Air);
   const float Sail=4*Air*(1-Air);
   const float Gather=Hold(.094f,.168f,.193f,.272f);
   const float Snap=Wave(.323f,.386f,.477f);
   const float Sweep=Hold(.354f,.45f,.572f,.74f);
   Weight=Ramp(0,.056f)*(1-Ramp(.846f,1));
   Stake=Hold(.016f,.06f,.38f,.463f);
   PressDown=Hold(.008f,.06f,.133f,.18f);
   FlickUp=Ramp(.34f,.465f);
   Release=Hold(.064f,.12f,.437f,.566f);
   Palm=Hold(.16f,.258f,.35f,.423f);
   Reach=Strike;
   Belt=V(-13*Dip+22*Mount+16*Impact,17*Mount-8*Impact,
          -19*Dip-36*Crouch-27*Impact+4*Sail);
   Chest=V(17*Dip+25*Crouch-22*Sweep+33*Impact,
           -26*Mount+29*Sweep-32*Strike,12*Mount+16*Sweep-17*Strike);
   Waist=-21*Mount+19*Sweep-22*Strike;
   Spot=6*Mount-10*Sweep+6*Impact;
   Shoulders=V(4*Impact-4*Mount,5*Mount-3*Impact,4*Sweep-5*Impact);
   // Throw the right hand back for balance, scoop the airborne shaft
   // behind the shoulder, then close both hands high before striking.
   Handle=Mix(V(28,18,-12),V(-40,52,-29),Ramp(.123f,.243f));
   Handle=Mix(Handle,V(-15,43,-9),Ramp(.336f,.457f));
   Handle=Mix(Handle,V(21,17,54),Cock);
   Handle=Mix(Handle,V(53,-11,-37),Strike);
   Free=Mix(V(10,-50,28),V(55,-26,-4),Ramp(.106f,.264f));
   Free=Mix(Free,V(34,-36,29),Ramp(.338f,.488f));
   Heading=11+25*Cock-29*Strike;
   Elevation=90+82*FlickUp-47*Cock-151*Strike;
   Span=37-11*Strike;
   Lead=82+27*FlickUp+35*Strike;
   // Clear the pole on its left, land the right instep and keep the
   // opposite knee high. The heel sweeps the tip out on take-off.
   Step(0,V(-33,35,72),54,31,V(1,.83,.28),Gather);
   Step(0,V(25,20,10.2),0,15,V(1,.93,.08),Hold(.2f,.272f,.334f,.38f));
   Step(1,V(3,-23,61),43,-48,V(1,-.88,.65),Gather);
   Step(1,V(7,-12,32),22,-29,V(.89,-.76,.28),Mount);
   Step(0,V(-29,38,51),64,42,V(1,.84,.38),Snap);
   Step(0,V(-57,26,53),68,25,V(1,.42,.41),Sweep);
   Step(1,V(21,-21,65),32,-29,V(1,-.42,.83),Sweep);
   Bow(Impact,51,39*Impact,0);
   break;
  }
  case 1:{ // Whirlwind. Heel-to-ball turns, the second end sweeps at knee height.
   Turn=-BoTurn(T);
   const float Angle=FMath::DegreesToRadians(-Turn);
   const float Swing=S(Angle),Coil=C(Angle),Low=Ramp(.39f,.687f);
   const float Stride=Hold(.02f,.2f,.79f,.99f);
   const float Sink=Wave(.41f,.714f,.96f);
   Spot=-32*Coil*Stride;
   Belt=V(3,7*Coil,-7-17*Sink);
   Chest=V(8+17*Sink,-35+12*Coil,-20*Swing);Waist=-25+9*Coil;
   Handle=V(39+4*Coil,17,-4-28*Low+13*Coil);
   Heading=90+8*Coil;Elevation=4+6*Low+16*Coil;
   Lead=92+59*Swing;Span=36-9*Swing;
   Shoulders=V(3*Swing,-3*Swing,5*Swing);
   for(int J=0;J<2;J++){
    const float Side=J?-1.f:1.f;
    const float UpStep=FMath::Max(0.f,Side*Swing);
    Step(J,V(Side*13-17*Coil,Side*(10+22*UpStep),10.2+29*UpStep),
         48*UpStep,Side*24-28*UpStep,V(1,Side*.4,.12),Stride);
   }
   break;
  }
  case 2:{ // Still Water. Stay behind the cross-bar unless the guard actually caught a blow.
   const float Catch=Wave(.05f,.28f,.59f);
   const float Thrust=Counter?Wave(.526f,Contact,.913f):0.f;
   const float Press=Counter?Hold(.49f,.663f,.727f,.914f):0.f;
   Belt=V(-9*Catch+22*Thrust,5*Catch,-16-8*Catch+9*Thrust);
   Chest=V(-8*Catch+21*Thrust,23+14*Catch-68*Thrust,15*Catch-9*Thrust);
   Waist=12+9*Catch-44*Press;
   Handle=V(38+24*Thrust,19-42*Press,18+6*Catch-26*Thrust);
   Heading=89+19*Catch-84*Press;Elevation=56+21*Catch-61*Press;
   Lead=89+84*Thrust;Span=55-30*Thrust;
   Shoulders=V(5*Thrust-3*Catch,4*Catch,3*Catch);Reach=Thrust;
   Step(0,V(-16,37,10.2),0,46,V(1,.74,0),1-Press);
   Step(1,V(13,-32,10.2),0,-44,V(1,-.74,0),1-Press);
   Bow(Press,49,33*Thrust,11*Wave(.505f,.591f,.679f)*Press);
   break;
  }
  case 3:{ // Three Needles. Right, left, right. Retract the elbow before each slide.
   const float One=Wave(.092f,.24f,.36f),Two=Wave(.343f,.48f,.596f),Three=Wave(.584f,.72f,.928f);
   const float Jab=One+Two+Three;
   const float A=Ramp(.045f,.2f),B=Ramp(.31f,.44f),D=Ramp(.54f,.68f);
   const float RStep=Jump(.045f,.20f)+Jump(.54f,.68f),LStep=Jump(.31f,.44f);
   const float Switch=A-B+D;
   Weight=Ramp(0,.093f)*(1-Ramp(.815f,1));Reach=Jab;
   Belt=V(-5+17*Jab+8*Three,8*Switch-4,-13-9*One+4*Three);
   Chest=V(4+16*Jab,-4-34*Jab,-14*One+14*Two-8*Three);Waist=7-24*Switch-19*Jab;
   Handle=V(27+35*Jab+4*Three,0-21*Jab,-18+11*Three);
   Heading=36-30*Jab;Elevation=14-22*One-18*Two-16*Three;
   Lead=98+68*Jab+9*Three;Span=42-18*Jab;
   Shoulders=V(5*Jab-2,3-4*Jab,4*Three-3*One);
   Step(0,V(-18+54*Switch,19,10.2+16*RStep),17*RStep,27-18*Switch,V(1,.32,.03),1);
   Step(1,V(23-47*Switch,-16,10.2+15*LStep),17*LStep,-9-27*Switch,V(1,-.35,.04),1);
   break;
  }
  case 4:{ // Sky Kick. Pivot off a fixed cap on the right and stamp both heels through.
   const float Spring=Wave(.01f,.11f,.255f);
   const float Airborne=Jump(.108f,.796f);
   const float TuckUp=Hold(.103f,.328f,.6f,.8f);
   const float Stamp=Wave(.323f,Contact,.716f);
   const float Land=Wave(.686f,.811f,.988f);
   Brace=Hold(.022f,.134f,.359f,.528f);
   Release=Hold(.012f,.126f,.636f,.925f);
   Weight=Ramp(0,.085f)*(1-Ramp(.831f,1));
   Lift=57*Airborne;
   Belt=V(14*Stamp,10*Brace,-18*Spring-21*Land);
   Chest=V(16*Spring-47*Stamp+18*Land,27*Stamp,17*Brace);
   Waist=18*Brace-12*Stamp;
   Handle=V(8-19*Stamp,44,-35);Free=V(38-57*Stamp,-46,16-30*Stamp);
   Heading=31;Elevation=80-42*Stamp;Lead=101;Span=33;
   Shoulders=V(2*Brace,-3*Stamp,-5*Brace);
   for(int J=0;J<2;J++){
    const float Side=J?-1.f:1.f;
    Step(J,V(J?27:5,Side*22,J?75:62),26,Side*21,V(.8,Side*.16,1),TuckUp);
    Step(J,V(J?94:91,Side*14,J?99:82),-67,Side*15,V(.26,Side*.19,1),Stamp);
   }
   break;
  }
  case 5:{ // Inner Fire. A crane balance, a breath and an open palm against the upright.
   const float Rise=Hold(.104f,.418f,.618f,.875f);
   const float Breath=Wave(.21f,Contact,.797f);
   const float Sink=Wave(0,.14f,.34f)+Wave(.66f,.827f,1);
   Prayer=Rise;Release=Rise;Palm=Rise;
   Belt=V(-3,10*Rise,5*Rise-14*Sink);
   Chest=V(-7*Breath+10*Sink,-19*Rise,5*Rise);Waist=-15*Rise;
   Handle=V(33,18-15*Rise,-21+21*Breath);
   Free=V(31,-4,-16+18*Breath);
   Heading=89;Elevation=37+53*Rise;Lead=90;Span=26-14*Rise;
   Shoulders=V(2*Rise,2*Rise,3*Breath);
   Step(0,V(-3,11,10.2),0,19,V(1,.3,0),Rise);
   Step(1,V(8,-18,61),64,-44,V(1,-.77,.26),Rise);
   break;
  }
  case 6:{ // Crook. Slip the cap around the ankle, rake sideways, snap back to the ribs.
   const float Catch=Ramp(.172f,.758f);
   const float Hook=Wave(.148f,Contact,.771f),Draw=Wave(Contact,.736f,.972f);
   const float Sink=Wave(.068f,.475f,.86f);
   Belt=V(-6+27*Hook-11*Draw,-12*Sink,-11-22*Sink);
   Chest=V(2+26*Sink-12*Draw,29-78*Catch+31*Draw,21-43*Catch);Waist=11-48*Catch+24*Draw;
   Handle=V(32+28*Hook-14*Draw,23-53*Catch-18*Hook,-21-16*Sink);
   Heading=58-108*Catch-6*Hook+37*Draw;Elevation=4-28*Hook-19*Draw;
   Lead=95+60*Hook-9*Draw;Span=37-12*Hook+7*Draw;
   Shoulders=V(6*Hook-4*Draw,-2*Hook+4*Draw,-3*Sink);
   Step(0,V(-37,31,10.2),0,51,V(1,.75,.04),Sink);
   Step(1,V(56,-25,10.2),0,-26,V(1,-.58,.04),Sink);
   Boot[1].Ankle.Z+=9*Wave(.048f,.189f,.377f);
   break;
  }
  case 7:{ // Thunder Palm. Stow the shaft behind the shoulder as the left palm opens.
   const float Plant=Hold(.105f,.379f,.543f,.845f);
   const float Push=Wave(.18f,Contact,.778f);
   Palm=Push;Release=Hold(.01f,.159f,.645f,.909f);
   Belt=V(-11*Set+24*Push,-9*Plant,-14-7*Set-4*Settle);
   Chest=V(19*Push-7*Set,47*Push-39*Set,-13*Push+16*Set);
   Waist=31*Plant-27*Set;
   Handle=V(20-48*Push,44+4*Push,-23-11*Push);
   Heading=126+56*Plant;Elevation=79-45*Plant;Lead=111;
   Free=V(24+54*Push,-21+12*Push,-24+15*Push);
   Shoulders=V(-4*Push,6*Push,-3*Push);
   Bow(Plant,53,38*Push,16*Jump(.095f,.365f));
   Boot[0].Ankle.Z+=9*Jump(.22f,.445f);
   break;
  }
  case 8:{ // Wheel of Heaven. Tight forward somersault, open overhead, break into a low bow.
   const float Flight=Jump(.08f,.63f);
   const float Gather=Hold(.072f,.232f,.397f,.604f);
   const float Open=Ramp(.39f,.536f);
   const float Crush=Ramp(.487f,Contact);
   const float Dip=Wave(.006f,.085f,.231f),Impact=Wave(.533f,.692f,.954f);
   Weight=Ramp(0,.09f)*(1-Ramp(.806f,1));
   Flip=Ramp(.088f,.623f);Lift=174*Flight;
   Belt=V(13*Impact,-6*Impact,-12*Dip-25*Impact);
   Chest=V(33*Gather-21*Open+52*Crush,15*Gather-34*Crush,14*Gather-11*Crush);
   Waist=14*Gather-25*Crush;
   Handle=Mix(V(36,22,9+41*Open),V(59,-19,-37),Crush);
   Heading=92-87*Crush;Elevation=7+24*Open-81*Crush;
   Lead=86+65*Crush;Span=45-20*Crush;
   Shoulders=V(6*Crush,2*Open,4*Open-7*Crush);
   Bow(Impact,47,26*Impact,0);
   Step(0,V(-31,22,79),63,21,V(1,.33,.35),Gather);
   Step(1,V(-4,-19,69),42,-19,V(1,-.37,.57),Gather);
   break;
  }
  case 9:{ // Twin Suns. Two running bounds, opposite ends and a diagonal grip change.
   const float First=Wave(.131f,.32f,.486f),Second=Wave(.453f,.66f,.85f);
   const float One=Jump(.05f,.298f),Two=Jump(.40f,.64f);
   const float Airborne=One+Two;
   const float Switch=Ramp(.32f,.66f);
   const float Pass=Wave(.294f,.492f,.681f);
   Turn=T<.32f?FMath::CubicInterp(0.f,20.f,90.f,143.f,T/.32f):
      T<.66f?FMath::CubicInterp(90.f,152.f,270.f,163.f,(T-.32f)/.34f):
      FMath::CubicInterp(270.f,163.f,360.f,0.f,(T-.66f)/.34f);
   Weight=Ramp(0,.106f)*(1-Ramp(.812f,1));
   Lift=28*One+54*Two;
   Spot=29*One-31*Two;
   Belt=V(4*Airborne,-6*First+8*Second,-14*First-21*Second);
   Chest=V(6+18*Second-15*Pass,22+18*First-36*Second,25*One-23*Two);
   Waist=17+9*First-30*Second;
   Handle=V(39+8*Airborne,19,1+36*Pass-37*Switch);
   Heading=90+18*(One-Two);Elevation=5+49*Pass-16*Second;
   Lead=89-57*First+68*Second;Span=41-15*Second;
   Shoulders=V(4*Second,4*First,4*Airborne-5*Switch);
   Step(0,V(8,13,10.2),0,30,V(1,.31,.02),First);
   Step(1,V(-12,-16,10.2),0,-24,V(1,-.42,.09),Second);
   Step(0,V(26,24,65),-18,32,V(1,.37,.81),One);
   Step(1,V(-48,-19,51),58,-27,V(1,-.37,.1),One);
   Step(0,V(-52,18,64),58,31,V(1,.34,.2),Two);
   Step(1,V(31,-26,71),-24,-44,V(1,-.4,.89),Two);
   break;
  }
 }
}
