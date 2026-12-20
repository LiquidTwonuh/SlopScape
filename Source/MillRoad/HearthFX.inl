// Flecks, chimney wisps and fishing line share the existing translucent batch.
for(const V& Top:Vents){
 if(V::DistSquared(Eye,Top)>6400.*6400.)continue;
 for(int J=0;J<8;J++){
  float T=FMath::Frac(1000+Time*.29f+J*.125f+Top.X*.001f);
  V Plume=Top+Up*(T*280)+Right*(119*T*T+14*T*S(Time*2+T*12))+Front*T*18;
  V Span=((Eye-Plume)^Up).GetSafeNormal()*(12+49*T);
  for(int H=0;H<10;H++){
   auto Rim=[&](int J){return Plume+Span*C(J*.628319f)+Up*Span.Size()*.86*S(J*.628319f);};
   Quad(Plume,Plume,Rim(H),Rim(H+1),Ink("ffebdd"),.107*(1-T),0);
  }
 }
}
for(int I=0;I<Stations.Num();I++){
 const auto& Mark=Stations[I];
 if(V::DistSquared(Eye,Mark.Pos)>3100.*3100.)continue;
 if(Mark.Job==3){
  for(int J=0;J<11;J++){
   float T=FMath::Frac(Time*(1.1f+.03f*J)+I*.6f+J*.29f);
   V Ember=Mark.Pos+Dir(J*137)*(12+15*T)+Up*(16+T*T*103);
   Stroke(Ember,Ember+Up*(T<.5?22:7),T<.5?10:2,Ink("ff8125"),.81*(1-T));
  }
 }
 if(Mark.Ready<=Time&&Working!=I&&V::DistSquared(P.Feet(),Mark.Pos)<1100.*1100.){
  float Glow=.5+.5*S(3*Time+I);
  Star(Mark.Pos+Up*((Mark.Job==3?172:Mark.Job==4?159:Mark.Job==0?33:98)+Glow*9),7+Glow*6,Ink("ffdd79"),.5+.46*Glow);
 }
 if(!Mark.Job&&Working==I&&HandTool){
  V Tip=HandTool->GetComponentTransform().TransformPosition(Up*222);
  V FloatAt=Mark.Pos+Dir(P.Yaw)*320;
  FloatAt.Z=Mark.Pos.Z>0?Brook::Surface(FloatAt.Y)+4+Brook::Lift(FloatAt,Time):-795+S(Time*2)*5;
  float Out=Ease((Labor-.13f)/.16f)*(1-Ease((Labor-.8f)/.15f));
  V Bobber=FMath::Lerp(Tip-Up*45,FloatAt+Up*(S(Time*8)*3-14*Ease((Labor-.55f)/.05f)),double(Out));
  V Mid=.5*(Tip+Bobber)-Up*13;
  Stroke(Tip,Mid,.84,Ink("e7e9de"),.66);Stroke(Mid,Bobber,.84,Ink("e7e9de"),.66);
  Star(Bobber,7,Ink("ff772a"),1);
  if(Out>.98f)for(int J=0;J<2;J++){
   float T=FMath::Frac(Labor*3+J*.5);
   Arc(FloatAt,12+T*74,0,360,Ink("dbffff"),.54*(1-T),5);
  }
 }
}
