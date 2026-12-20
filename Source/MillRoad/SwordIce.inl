// Frostborn coats the whole greatsword repertoire, including branch arts.
const bool Rime=Sheet.FrostBlade();
const bool EmberSword=Sheet.AshBlade();
if(Rime&&(P.Mode==Lunge||P.Mode==Strike)){
 const float Charge=Sat(P.Alpha()/.22f)*(1-Ease((P.Alpha()-.74f)/.26f));
 const V Base=P.Feet()+Up*7;
 Arc(Base,93+P.Alpha()*66,P.Yaw+Time*153,302,Hue,Charge*.60f,4);
 for(int J=0;J<11;J++){
  const float Phase=FMath::Frac(Time*1.47f+J*.318f);
  const V Axis=Dir(J*137+Time*44);
  const V A=Base+Axis*(84+Phase*86)+Up*(7+Phase*142);
  Stroke(A,A+(Up+Axis*.45)*13,1.8f,Hue,S(Phase*PI)*Charge*.88f);
 }
 Bounce(Base+Up*83,Hue,Charge*780);
}
if((Rime||EmberSword)&&SwordFlash>0&&SwordEcho>=0){
 const float Age=Sat(1-SwordFlash/.58f),FadeOut=1-Age*Age,Spread=Ease(Sat(Age*2.8f));
 const auto Soul=Ink(Rime?"57d2ff":"ff632b"),Bright=Ink(Rime?"dcfbff":"ffd077");
 const V Base=SwordOrigin+Up*20;
 if(!SwordEcho){
  for(int J=-1;J<=1;J++){
   const V Axis=Dir(CastYaw+J*24.f);
   const V Tip=Base+Axis*(110+690*Spread)+Up*72;
   const V Rear=Tip-Axis*(125+288*Age);
   Stroke(Tip,Rear,13,Soul,.8f*FadeOut);
   Stroke(Tip,Rear,3,Bright,FadeOut);
   for(float Side:{-1.f,1.f})Stroke(Tip,Tip-Axis*72+Side*(Up^Axis)*23,5,Bright,FadeOut);
  }
  if(EmberSword)Arc(Base+Up*50,800*Spread,CastYaw-42,84,Soul,.8f*FadeOut,40);
 }else if(SwordEcho==1){
  Arc(Base,435*Spread,0,360,Soul,.91f*FadeOut,13);
  Arc(Base,370*Spread,0,360,Bright,.85f*FadeOut,4);
  for(int J=0;J<22;J++){
   const V Axis=Dir(J*360.f/22);
   V A=Base+Axis*(425*Spread);
   V B=A+(Up+Axis*.23)*(80+55*C(J*27))*Spread;
   Stroke(A,B,14,Soul,.83f*FadeOut);Stroke(A+Up*19,B,3,Bright,FadeOut);
  }
 }else{
  Arc(Base+Up*55,368*Spread,CastYaw-98,196,Soul,.85f*FadeOut,22);
  for(int J=-8;J<=8;J++){
   const V Axis=Dir(CastYaw+J*12.f);
   V A=Base+Axis*(125+232*Spread)+Up*(Age*52);
   Stroke(A,A-Axis*93+Up*(67+37*C(21*J)),6,Bright,FadeOut);
  }
 }
 Bounce(Base+Up*94,Soul,FadeOut*1460);
}
for(const auto& Enemy:Units)if(Enemy.IceRoot>0&&!Enemy.Dead()&&V::DistSquared(P.Feet(),Enemy.Feet())<1800.*1800.){
 const auto Base=Enemy.Feet()+Up*6;
 for(int J=0;J<8;J++){
  const V Axis=Dir(45*J);
  Stroke(Base+Axis*49,Base+Axis*56+Up*(57+16*C(137*J)),11,Ink("7fdfff"),Sat(Enemy.IceRoot*2)*.86f);
 }
}
