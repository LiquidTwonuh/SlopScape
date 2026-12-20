// Axis is local +Z. The two striking ends share a single shaft and move
// as one through both hands, even when the forward hand slides back.
constexpr double HalfBo=106.;
#include "HeroRelics.inl"

// The two ends pass through the target at .29 and .56 seconds. Match
// angular velocities at the contacts, then decelerate to the original yaw.
float BoTurn(float F){
 const float Seconds=.79f*F;
 if(Seconds<.29f)return FMath::CubicInterp(0.f,22.f,90.f,174.f,Seconds/.29f);
 if(Seconds<.56f)return FMath::CubicInterp(90.f,162.f,270.f,162.f,(Seconds-.29f)/.27f);
 return FMath::CubicInterp(270.f,138.f,360.f,0.f,Sat((Seconds-.56f)/.23f));
}

// A single pose sample drives the weapon, both shoulders and the planted foot.
// Targets are in centimetres relative to the shoulder midpoint, before root
// turns. The right palm defines the shaft and the left palm slides along it.
struct FBoForm {
 V Belt=V::ZeroVector,Chest=V::ZeroVector;
 V Handle=V(43,20,-16),Free=V(22,-35,-27);
 double Heading=76,Elevation=19,Lead=85,Span=42;
 float Weight=0,Waist=0,Turn=0,Flip=0,Lift=0,Fold=0,Post=0,Release=0;
 float Reach=0,Advance=0,Heel=0,Kick=0,Chamber=0,Palm=0,Prayer=0,Revolve=0;
 bool Sky=false,Round=false;
 #include "StaffForms.inl"
 // Holding the trigger starts the next basic during follow-through.
 // Retain the outgoing shoulder, grip and footing until the new move
 // has gathered. Interpolate targets before solving either elbow.
 void ChainFrom(float Outgoing,int Beat,float T){
  if(Outgoing>=1.f||Outgoing<=0.f||T>=.27f)return;
  static constexpr float Contacts[]={.4f,.41f,.49f,.39f,.58f};
  const int Prior=(Beat+4)%5;
  FBoForm From;
  From.Sample(Outgoing,Contacts[Prior],-1,Prior,false);
  const float Take=Ease(T/.27f);
  const float Incoming=Weight*Take;
  Weight=From.Weight*(1-Take)+Incoming;
  const float Share=Incoming/FMath::Max(Weight,.0001f);
  Belt=Mix(From.Belt,Belt,Share);
  Chest=Mix(From.Chest,Chest,Share);
  Handle=Mix(From.Handle,Handle,Share);
  Heading=FMath::Lerp(From.Heading,Heading,double(Share));
  Elevation=FMath::Lerp(From.Elevation,Elevation,double(Share));
  Lead=FMath::Lerp(From.Lead,Lead,double(Share));
  Span=FMath::Lerp(From.Span,Span,double(Share));
  Waist=FMath::Lerp(From.Waist,Waist,Share);
  Reach=FMath::Lerp(From.Reach,Reach,Share);
  Advance=FMath::Lerp(From.Advance,Advance,Share);
  Heel=FMath::Lerp(From.Heel,Heel,Share);
  if(Trained){
   for(int J=0;J<2;J++)Boot[J].Approach(From.Boot[J],1-Share);
   Turn+=FMath::UnwindDegrees(From.Turn)*(1-Take);
   Spot=FMath::Lerp(From.Spot,Spot,Share);
   Shoulders=Mix(From.Shoulders,Shoulders,Share);
   Release=FMath::Lerp(From.Release,Release,Share);
   Free=Mix(From.Free,Free,Share);
  }
  if(From.Round)Turn+=FMath::FindDeltaAngleDegrees(0.f,From.Turn)*(1-Take);
 }
 void Sample(float T,float Contact,int Skill,int Beat,bool Counter){
  if(!ClassicMonk()){StaffForm(T,Contact,Skill,Beat,Counter);return;}
  auto Ramp=[T](float A,float B){return Ease((T-A)/(B-A));};
  auto Curve=[&](float A,float B,float End){return Ramp(A,B)*(1-Ramp(B,End));};
  const float Wind=Curve(0,Contact*.43f,Contact);
  const float Blow=Curve(Contact*.43f,Contact,Contact+(1-Contact)*.74f);
  const float ReleaseAt=Contact+.07f;
  const float Sweep=Ramp(Contact-.22f,Contact+.22f);
  const float Follow=Ramp(Contact,Contact+.21f);
  const float Load=Ramp(.025f,Contact*.89f)*(1-Ramp(ReleaseAt,.94f));
  Weight=Ramp(0,FMath::Min(.16f,Contact*.42f))*(1-Ramp(FMath::Max(.72f,ReleaseAt),1));
  Reach=Blow;Advance=Load;Heel=Blow;
  if(Skill<0){
   switch(Beat){
    case 0: // Slide the forward hand out for a quick jab to the sternum.
     Belt=V(12*Blow-5*Wind,-3*Blow,-6-5*Wind);
     Chest=V(13*Blow,22*Wind-38*Blow,-6*Blow);Waist=12*Wind-26*Blow;
     Handle=V(34-10*Wind+29*Blow,21+7*Wind-37*Blow,-19+11*Blow);
     Heading=57+24*Wind-52*Blow;Elevation=14-18*Blow;Lead=97+52*Blow;Span=41-9*Blow;
     break;
    case 1: // Bring the opposite ferrule around from the left hip.
     Belt=V(12*Blow-5*Wind,6*Sweep-4,-9);
     Chest=V(8*Blow,74*Sweep-24,8*Blow);Waist=49*Ramp(Contact-.26f,Contact+.14f)-19;
     // Lead with the left palm, keeping the short end outside the right ribs.
     Handle=V(31-6*Sweep,17+16*Sweep,-24+17*Sweep);
     Heading=137+62*Sweep;Elevation=17-9*Blow+22*Follow;Lead=84-40*Blow;Span=36-15*Follow;
     break;
    case 2: // Shoulder-high windup into a diagonal descending stroke.
     Belt=V(-7+21*Load,6-12*Sweep,-7-9*Blow);
     Chest=V(4+17*Blow,41-97*Sweep,9-27*Sweep);Waist=23-65*Ramp(Contact-.29f,Contact+.13f);
     Handle=V(35+22*Blow,29-63*Sweep-13*Blow,16-54*Sweep);
     Heading=60-112*Sweep;Elevation=41-66*Sweep-15*Blow;Lead=94+62*Blow;Span=38-14*Follow;
     break;
    case 3: // Roll under the return and drive the butt up under the chin.
     Belt=V(14*Blow-5*Wind,3*Blow,-11-8*Wind+8*Blow);
     Chest=V(12*Blow-5*Wind,35*Blow-14*Wind,8*Wind-4*Blow);Waist=24*Blow-8*Wind;
     Handle=V(24+3*Blow,19+4*Blow,-37+13*Blow);
     Heading=126+48*Blow;Elevation=31-49*Blow;Span=36;Lead=73-26*Blow;
     break;
    default:{ // Pivot on the left sole. The right heel leads the turn.
     Round=true;
     const float Arc=Sat((T-.035f)/(Contact-.035f));
     Turn=T<Contact?FMath::CubicInterp(0.f,0.f,280.f,310.f,Arc):
       FMath::CubicInterp(280.f,145.f,360.f,0.f,Sat((T-Contact)/.33f));
     Weight=Ramp(0,.15f)*(1-Ramp(.84f,1));
     Kick=Curve(.32f,Contact,.78f);Chamber=Ramp(.12f,.36f)*(1-Ramp(.73f,.9f));
     Belt=V(-7*Kick,-7*Chamber,-9*Wind-12*Follow);
     Chest=V(12*Wind-4*Kick,-27*Chamber,-28*Kick);Waist=-12*Wind+19*Chamber;
     Handle=V(33,18,15+14*Chamber);Elevation=21-35*Kick;
     Heading=70-29*Chamber;Span=38;Advance=Heel=0;
     break;
    }
   }
   return;
  }
  switch(Skill){
   case 0: case 8:{ // Vault tucks the shaft across the chest. Heaven winds it overhead.
    const bool Wheel=Skill==8;
    const float Air=Sat((T-.065f)/(Contact-.065f));
    Fold=4*Air*(1-Air);
    Flip=Ease(Air);Lift=(Wheel?158.f:130.f)*Fold;
    const float Land=Curve(Contact-.15f,Contact,Contact+.22f);
    const float Swing=Ramp(Contact-.205f,Contact);
    const float Windup=Curve(0,.08f,.27f);
    Belt=V(15*Land,0,-13*Windup-17*Land);
    Chest=V(32*Fold+19*Land,16*Fold-31*Land,6*Fold);Waist=9*Fold-21*Land;
    Handle=Mix(Wheel?V(26,20,41):V(36,18,-38),V(57,-16,Wheel?-33:-25),Swing);
    Heading=89-88*Swing;Elevation=Wheel?8-42*Swing:4-45*Swing;
    Lead=85+54*Swing;Span=40-11*Swing;
    Weight=Ramp(0,.095f)*(1-Ramp(Contact+.04f,1));Advance=Heel=Land;
    break;
   }
   case 1: case 9:{
    const bool Suns=Skill==9;
    // Alternate ends on the exact damage beats. Keep angular velocity
    // continuous as the forward grip slides through the palms.
    const float Spin=Suns?(T<.32f?FMath::CubicInterp(0.f,0.f,90.f,158.f,T/.32f):
     T<.66f?90+180*(T-.32f)/.34f:
     FMath::CubicInterp(270.f,180.f,360.f,0.f,(T-.66f)/.34f)):BoTurn(T);
    Turn=Suns?Spin:-Spin;
    const float Angle=FMath::DegreesToRadians(Spin),Flow=S(Angle),Wave=C(Angle);
    Weight=Ramp(0,.16f)*(1-Ramp(.82f,1));Revolve=Weight;
    Lift=Suns?21.f*Curve(.28f,.49f,.68f):0;
    Belt=V(2,4*Wave,Suns?-7*Wave*Wave:-12+3*Flow);
    Chest=V(8+4*Wave,Suns?29:-26,16*Flow);Waist=Suns?17:-15;
    Heading=90+13*Wave;Elevation=(Suns?31:14)*Wave;
    Handle=V(37+6*Wave,20,Suns?9+26*Wave:-28+14*Flow);
    Lead=86+(Suns?-48:43)*Flow;Span=40;Advance=Heel=0;
    break;
   }
   case 2:{ // Still Water only breaks its guard on an actual catch.
    const float Push=Counter?Curve(Contact-.17f,Contact,Contact+.25f):0.f;
    Belt=V(-6+20*Push,-4,-13+6*Push);
    Chest=V(4+13*Push,16-54*Push,5-8*Push);Waist=9-32*Push;
    Handle=V(43+19*Push,24-40*Push,1-14*Push);
    Heading=93-89*Push;Elevation=14-19*Push;Lead=82+64*Push;Span=48-16*Push;
    Advance=Reach=Heel=Push;
    break;
   }
   case 3:{ // Three Needles. Reset the rear elbow between each thrust.
    const float First=Curve(.105f,.24f,.36f),Second=Curve(.36f,.48f,.6f),Third=Curve(.6f,.72f,.88f);
    const float Jab=First+Second+Third;
    Weight=Ramp(0,.11f)*(1-Ramp(.81f,1));Reach=Heel=Jab;Advance=Ramp(0,.24f)*(1-Ramp(.76f,1));
    Belt=V(-6+17*Jab+5*Third,-3*Jab,-11+6*First-6*Second);
    Chest=V(5+12*Jab,6-43*Jab,-9*First+7*Second);Waist=4-29*Jab;
    Handle=V(27+33*Jab+4*Third,-9-8*Jab,-16+11*First-13*Second+3*Third);
    Heading=24-18*Jab-4*Second;Elevation=7-5*First-15*Second-11*Third;
    Lead=99+49*Jab;Span=35-9*Jab;
    break;
   }
   case 4:{ // Plant the pole to the right and kick past the free hand.
    Sky=true;Kick=Curve(.31f,Contact,.76f);Chamber=Ramp(.15f,.36f)*(1-Ramp(.7f,.87f));
    Post=Ramp(.1f,.37f)*(1-Ramp(.69f,.9f));Release=Ramp(.04f,.23f)*(1-Ramp(.69f,.9f));Lift=19*Chamber;
    Belt=V(9*Kick,9*Post,-12*Wind-10*Follow);
    Chest=V(-28*Kick+10*Wind,26*Kick,13*Post);Waist=16*Kick;
    Handle=V(33,39,-22);Heading=60;Elevation=82;Lead=100;
    Free=V(-12-15*Kick,-48,6-26*Kick);Advance=Heel=0;
    break;
   }
   case 5:{ // Inner Fire. Settle through both knees and close the palms.
    Prayer=Ramp(.03f,.37f)*(1-Ramp(.64f,.92f));
    Belt=V(-5,0,-21*Prayer);Chest=V(-3-4*Prayer,-8,0);Waist=-7;
    Handle=V(31,0,-6+7*Blow);Heading=90;Elevation=89;Span=11;Lead=96;
    Advance=Heel=0;
    break;
   }
   case 6:{ // Crook. The lead end catches low and draws back to the belt.
    const float Draw=Ramp(Contact,Contact+.24f);
    Belt=V(-7+25*Load-17*Draw,-7*Blow,-13-11*Blow);
    Chest=V(22*Blow-9*Draw,26-70*Sweep+38*Draw,12-24*Sweep);Waist=14-44*Sweep+30*Draw;
    Handle=V(31+29*Blow-16*Draw,18-50*Sweep-11*Blow+13*Draw,-26-13*Blow);
    Heading=53-96*Sweep+53*Draw;Elevation=6-32*Blow-14*Draw;
    Span=34;Lead=98+41*Blow-17*Draw;
    break;
   }
   case 7: // Thunder Palm. Keep the shaft outside the driving shoulder.
    Palm=Blow;Release=Ramp(.02f,.19f)*(1-Ramp(.68f,.91f));
    Belt=V(-8*Wind+17*Blow,-6*Blow,-9-6*Wind);
    Chest=V(17*Blow,37*Blow-26*Wind,-6*Blow);Waist=27*Blow-14*Wind;
    Handle=V(15-29*Blow,42,-23-17*Blow);Heading=164;Elevation=55;Lead=116;
    Free=V(24+49*Blow,-21+15*Blow,-20+21*Blow);
    break;
  }
 }
};
