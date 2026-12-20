// Local to one globe. The glass is already drawn, so leave the center open.
{
 const Col PitchBlack=Ink("040509"),Recess=Ink("0a0b10"),Scale=Ink("10131b");
 const Col Gunmetal=Ink("222935"),OilBlue=Ink("394252"),Hone=Ink("657288");
 const Col Oxide=Ink("34231e"),OldBrass=Ink("765139"),Wear=Ink("c49258");
 const Col Reflection=FMath::Lerp(Wine,Glow,.035f+Drink*.16f);
 // A stepped lip holds the glass. Give the two opposed bevels different
 // light directions so the dark rolled edge stays visible against terrain.
 constexpr int Steps=64;
 for(int J=0;J<Steps;++J){
  const float A=2*PI*J/Steps,B=2*PI*(J+1)/Steps,T=(A+B)*.5f;
  const float Light=Sat(-.5f*C(T)-.86f*S(T));
  const float Glance=Sat(.77f*C(T)+.64f*S(T));
  const float Cut=.83f+.12f*C(17*T)+.05f*S(23*T);
  const float Shine=FMath::Square(FMath::Square(Light*Light))*Cut;
  const Col Rim=FMath::Lerp(Gunmetal,Hone,Shine*.82f);
  const Col Shoulder=FMath::Lerp(Scale,OilBlue,Light*Cut*.77f);
  const Col Lip=FMath::Lerp(Oxide,Wear,Glance*Glance*Cut*.57f+Shine*.25f);
  auto Band=[&](float Ri,float Ro,Col Low,Col High){
   Quad(Polar(A,Ri,Low),Polar(B,Ri,Low),Polar(B,Ro,High),Polar(A,Ro,High));
  };
  Band(57.15f,58.5f,Recess,PitchBlack);
  Band(58.5f,59.8f,FMath::Lerp(Scale,Reflection,.26f),Lip);
  Band(59.8f,61.2f,Recess,PitchBlack);
  Band(61.2f,64.4f,Scale,Shoulder);
  Band(64.4f,66.f,Recess,Scale);
  Band(66.f,67.5f,Rim,FMath::Lerp(Scale,OilBlue,Glance*.76f));
  Band(67.5f,69.f,Scale,PitchBlack);
  // Scarf joints between the forged sections, with one worn edge.
  if(J%8==3){
   Quad(Polar(A,61,PitchBlack),Polar(A+.028f,61,PitchBlack),
        Polar(A+.064f,66,PitchBlack),Polar(A+.036f,66,PitchBlack));
   Face(Polar(A+.028f,61,Shoulder),Polar(A+.064f,66,Rim),Polar(A+.088f,66,Scale));
  }
 }
 for(float Side:{-1.f,1.f}){
  const bool Outside=(Side>0)==(I==1);
  auto At=[&](float X,float Y,Col Tint){return Pt(Side*X,Y,Tint);};
  // The flask keys sit on a recessed black plate with clipped corners.
  const Col Catch=FMath::Lerp(OldBrass,Gleam,Drink*.6f);
  Quad(At(0,65,Recess),At(56,65,Recess),At(69,78,PitchBlack),At(0,78,PitchBlack));
  Quad(At(0,78,PitchBlack),At(69,78,PitchBlack),At(56,91,PitchBlack),At(0,91,PitchBlack));
  Quad(At(0,66,Oxide),At(55,66,Catch),At(67.5f,78,OldBrass),At(0,78,Recess));
  Quad(At(0,78,Recess),At(67.5f,78,OldBrass),At(55,90,Oxide),At(0,90,Oxide));
  Quad(At(0,67.5f,Gunmetal),At(54.5f,67.5f,Scale),At(65,78,Recess),At(0,78,Recess));
  Quad(At(0,78,Recess),At(65,78,Recess),At(54.5f,88.5f,Scale),At(0,88.5f,Scale));

  // Follow each blade from the point to the heel. Two shallow grinds
  // meet a raised spine. The narrow fuller stays black even in raking light.
  struct Grind {float X0,Y0,X1,Y1,Light;};
  auto Blade=[&](const Grind* Rows,int Count){
   OrbPoint Previous[9]{};
   for(int N=0;N<Count;++N){
    const auto& R=Rows[N];
    auto Across=[&](float F,Col Tone){
     return At(FMath::Lerp(R.X0,R.X1,F),FMath::Lerp(R.Y0,R.Y1,F),Tone);
    };
    const Col Ridge=FMath::Lerp(Gunmetal,Hone,R.Light*(Side<0?.81f:.58f));
    const Col FlatTint=FMath::Lerp(Scale,OilBlue,R.Light*.7f);
    const Col Edge=FMath::Lerp(Scale,OldBrass,R.Light*(Side<0?.49f:.27f));
    const OrbPoint Row[]={
     Across(0,PitchBlack),Across(.11f,Edge),Across(.18f,Scale),
     Across(.4f,Recess),Across(.46f,Ridge),Across(.56f,PitchBlack),
     Across(.76f,FlatTint),Across(.9f,Ridge),Across(1,PitchBlack)
    };
    if(N)for(int L=0;L<8;++L)Quad(Previous[L],Previous[L+1],Row[L+1],Row[L]);
    for(int L=0;L<9;++L)Previous[L]=Row[L];
   }
  };
  // Leave a short return beside the action bar. Only the free end has
  // room for the second blade and the longer, upswept point.
  if(Outside){
   constexpr Grind Rear[]={
    {90,-5,90,-5,.8f},{76,6,86,10,.48f},{65,18,79,26,.14f},
    {56,32,68,42,.74f},{43,43,50,56,.18f}
   };
   constexpr Grind Fore[]={
    {81,-34,81,-34,1},{66,-18,78,-15,.7f},{60,-3,75,0,.22f},
    {59,10,73,14,.14f},{55,24,68,31,.72f},{48,36,60,45,.28f},
    {37,46,48,57,.15f},{23,55,29,65,.45f}
   };
   Blade(Rear,UE_ARRAY_COUNT(Rear));
   Blade(Fore,UE_ARRAY_COUNT(Fore));
  }else{
   constexpr Grind Return[]={
    {75,-11,75,-11,.84f},{61,3,73,8,.35f},{57,17,70,23,.17f},
    {51,31,63,40,.62f},{39,45,49,56,.24f},{23,55,29,65,.35f}
   };
   Blade(Return,UE_ARRAY_COUNT(Return));
  }
  constexpr Grind Heel[]={
   {58,33,58,33,.77f},{44,40,53,53,.29f},{31,51,37,63,.07f},
   {16,57,19,67,.65f},{0,59,0,68,.14f}
  };
  Blade(Heel,UE_ARRAY_COUNT(Heel));
  // A punched socket and peened bronze pin through the overlapping steel.
  Quad(At(48,40,PitchBlack),At(53,45,PitchBlack),At(48,50,Recess),At(43,45,Scale));
  Quad(At(48,41,Catch),At(52,45,Oxide),At(48,49,Scale),At(44,45,Oxide));
  Quad(At(48,42,Scale),At(51,45,PitchBlack),At(48,48,PitchBlack),At(45,45,Recess));
  Quad(At(48,43,Wear),At(50,45,OldBrass),At(48,47,Oxide),At(46,45,Catch));
 }
 // Only the point of the keystone laps the glass.
 Quad(Pt(0,53,PitchBlack),Pt(8,61,PitchBlack),Pt(0,69,PitchBlack),Pt(-8,61,PitchBlack));
 Quad(Pt(0,54,OldBrass),Pt(6.5f,61,Oxide),Pt(0,68,OldBrass),Pt(-6.5f,61,Wear));
 Quad(Pt(0,55.5f,Scale),Pt(5,61,Recess),Pt(0,66.5f,PitchBlack),Pt(-5,61,Scale));
 Face(Pt(0,57,Glow),Pt(-3.5f,61,Base),Pt(0,65,Wine));
 Face(Pt(0,57,Base),Pt(3.5f,61,Wine),Pt(0,65,PitchBlack));
 // Draw the barrier last so armor cannot obscure the active segments.
 constexpr int Facets=48;
 const float WardFill=Sat(P.Barrier/FMath::Max(P.Max,1.f));
 if(!I&&P.Barrier>0&&P.Ward>0)for(int J=0;J<16;++J){
  const float A=2*PI*(28+J)/Facets,B=A+2*PI/Facets-.012f;
  const Col Shield=J<WardFill*16?Ivory:Deep;
  Quad(Polar(A,63,Shield),Polar(B,63,Shield),Polar(B,68,Shield),Polar(A,68,Shield));
 }
}
