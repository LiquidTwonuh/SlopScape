// Traveller's auras. Time here follows the combat clock, including hit stop.
if(Aura!=5||P.Dead()||AtSea||Flying)
 for(auto* ArmMesh:HammerMeshes)if(ArmMesh&&ArmMesh->IsVisible())ArmMesh->SetVisibility(false);
if(Aura==3&&!P.Dead()&&!AtSea&&!Flying){
 // Keep detection distances fixed as the player moves. Short downward
 // traces follow the walking surface without wrapping over roofs or cliffs.
 const auto Veil=Ink(Auras[3].Hue);
 const V Base=P.Feet();
 const float FadeIn=Ease(AuraAge*5.f);
 const FCollisionQueryParams Query(SCENE_QUERY_STAT(StealthRing),false,P.Body);
 auto TraceRing=[&](float Reach,int Segments,bool Inner){
  V Prev=Base,First=Base;
  bool PrevOK=false,FirstOK=false;
  for(int I=0;I<=Segments;++I){
   const V Ray=Dir(360.f*I/Segments);
   const V Probe=Base+Ray*Reach;
   V At=First;
   bool OK=FirstOK;
   if(I<Segments){
    FHitResult Floor;
    OK=W->LineTraceSingleByChannel(Floor,Probe+Up*140,Probe-Up*330,ECC_Visibility,Query)&&
       Floor.ImpactNormal.Z>.62;
    if(OK)At=Floor.ImpactPoint+Up*5;
    if(!I){First=At;FirstOK=OK;}
   }
   if(PrevOK&&OK&&FMath::Abs(At.Z-Prev.Z)<54){
    const V End=Inner?FMath::Lerp(Prev,At,.72):At;
    Stroke(Prev,End,Inner?2.f:2.7f,Veil,FadeIn*(Inner?.41f:.69f));
    if(!Inner){
     const V Inset=Flat(Base-Prev).GetSafeNormal()*16;
     Quad(Prev,At,At-Ray*16,Prev+Inset,Veil,FadeIn*.12f,0);
    }
   }
   Prev=At;PrevOK=OK;
  }
 };
 TraceRing(StealthReach,36,false);
 TraceRing(SneakReach,20,true);
}else if(Aura>=0&&!P.Dead()&&!AtSea&&!Flying){
 const auto SoulColor=Ink(Auras[Aura].Hue);
 const V Base=P.Feet();
 const float Rise=Ease(AuraAge*4);
 for(int J=0;J<3;J++){
  float Spin=J*120+AuraAge*57;
  Arc(Base+Up*14,84,Spin,74,SoulColor,.76f*Rise,8);
  V Pin=Base+Up*15+Dir(Spin)*81;
  Star(Pin,7,SoulColor,Rise*.82);
 }
 if(Aura==5){
  const auto Core=Ink("fff8bd"),Amber=Ink("ff8b16");
  for(int J=0;J<3;J++){
   auto* ArmMesh=HammerMeshes[J];if(!ArmMesh)continue;
   const V At=HammerHead(J);
   const float HitLight=Sat(1.f-(AuraAge-HammerHit[J])/.18f);
   // Rotate the head about its seal while the whole hammer orbits the hero.
   // Offset each rotation to keep the three silhouettes distinct in a crowd.
   const V Tangent=Dir(120*J+AuraAge*209+90);
   const FQuat Orbit=FRotationMatrix::MakeFromXZ(Tangent,Up).ToQuat();
   const FQuat Spin=Orbit*FQuat(Front,.23)*FQuat(Right,FMath::Fmod(AuraAge*4.25+J*2.094,2.*PI));
   const float Near=Ease((float(V::Dist(Eye,At))-76.f)/176.f);
   const float Size=Ease(AuraAge*7.f)*(.36f+.64f*Near)*(1.f+.08f*HitLight);
   ArmMesh->SetWorldTransform(FTransform(Spin,At,V(Size)));
   if(!ArmMesh->IsVisible())ArmMesh->SetVisibility(true);
   // Inlaid, light-catching seals and a spark on the end of the grip.
   for(int Face:{-1,1}){
    const V Seal=At+Spin.RotateVector(Right)*(17.6*Face*Size);
    Star(Seal,Size*(10+21*HitLight),Core,.69f*Rise);
   }
   Star(At-Spin.RotateVector(Up)*(72*Size),7*Size,SoulColor,.85*Rise);
   // Draw both edges of a tapered ribbon along the same arc used for hits.
   // Do not leave a streak across the map after a teleport.
   V Prev=At;
   float Half=Size*9;
   const int Segments=Video.Effects>0?14:7;
   const float TrailAge=FMath::Min(.31f,AuraAge);
   for(int K=1;K<=Segments;++K){
    const float T=float(K)/Segments;
    const V RibbonEnd=HammerHead(J,TrailAge*T);
    const float Narrow=Size*(1-T)*9;
    const float Light=Rise*(1-T)*(.36f+.64f*Near);
    Quad(Prev+Up*Half,RibbonEnd+Up*Narrow,RibbonEnd-Up*Narrow,Prev-Up*Half,Amber,Light*.16f);
    Stroke(Prev+Up*Half,RibbonEnd+Up*Narrow,2.4,Core,Light*.66f);
    Stroke(Prev-Up*Half,RibbonEnd-Up*Narrow,1.7,SoulColor,Light*.46f);
    Prev=RibbonEnd;Half=Narrow;
   }
   if(HitLight>0){
    Bounce(At,SoulColor,HitLight*6400);
    for(int K=0;K<8;++K){
     const float Ray=K*PI*.25f;
     V Spoke=Tangent*C(Ray)+Up*S(Ray);
     Stroke(At+Spoke*(35+23*(1-HitLight)),At+Spoke*(71-12*HitLight),3,Core,HitLight);
    }
   }
  }
 }else{
  for(int J=0;J<10;++J){
   const float Phase=FMath::Frac(AuraAge*.61f+J*.427f);
   V At=Base+Dir(AuraAge*89+J*137)*(75-Phase*28)+Up*(13+Phase*158);
   Stroke(At,At+Up*11,2.5,SoulColor,S(Phase*PI)*.75);
  }
  if(Aura==2)Arc(Base+Up*19,32+328*(1-AuraPulse),AuraAge*66,360,SoulColor,.58*AuraPulse,22);
 }
}
for(const auto& F:Storms)if(F.Seal){
 const bool Shelter=F.Seal==56,FlareSeal=F.Seal==53;
 const auto Rim=Ink(Shelter?"40ceff":FlareSeal?"ff7224":"ffb226"),Fire=Ink(Shelter?"7dd5ff":"ffce63");
 const float Age=(Shelter?5.f:FlareSeal?2.6f:4.f)-F.Life;
 const float Fade=.33f*Sat(F.Life*3)*Ease(Age*6);
 const float Pulse=.5+.5*C(Age*13.659);
 auto GroundMark=[&](int Spoke,float R){
  int Index=Spoke%48;
  float Q=R/112.5f;
  int Ring=FMath::Clamp(int(Q),0,3);
  float Z=FMath::Lerp(Ring?F.Heights[Index*4+Ring-1]:0.f,F.Heights[Index*4+Ring],Q-Ring);
  return F.Center+Dir(Index*7.5f)*R+Up*(Z+12);
 };
 for(int J=0;J<48;J++){
  V A=GroundMark(J,450),B=GroundMark(J+1,450);
  Quad(A,B,GroundMark(J+1,387),GroundMark(J,387),Rim,Fade*(.38+.21*Pulse),0);
  Stroke(A,B,5,Fire,Fade*.88);
  Stroke(GroundMark(J,372),GroundMark(J+1,372),3,Rim,Fade*.78);
  float R=124+236*FMath::Frac(Age*1.1f);
  Quad(GroundMark(J,R),GroundMark(J+1,R),GroundMark(J+1,R-80),GroundMark(J,R-80),Rim,Fade*.17,0);
  if(J%4==0){
   const float Inner=J%8?313:Shelter?269:209;
   V Tip=GroundMark(J+2,Inner);
   V L=GroundMark(J+1,347),R0=GroundMark(J+3,347);
   Quad(GroundMark(J+2,419),L,Tip,R0,Rim,.19*Fade);
   Stroke(L,Tip,4,Fire,Fade*.91);Stroke(R0,Tip,4,Fire,Fade*.91);
   V Mount=GroundMark(J+2,411);
   Star(Mount,18+Pulse*8,Fire,Fade);
   float H=Shelter?128:FlareSeal?226:65;
   Quad(Mount-Dir(90+J*7.5)*9,Mount+Dir(90+J*7.5)*9,Mount+Up*H+Dir(90+J*7.5)*4,Mount+Up*H-Dir(90+J*7.5)*4,Rim,.46*Fade,0);
  }
  if(Shelter)Quad(A,B,B+Up*77,A+Up*77,Rim,.19*Fade,0);
  float T=FMath::Frac(Age*.92f+J*.835f);
  V Spark=GroundMark(J,96+332*FMath::Frac(J*.372f))+Up*(23+T*121);
  Stroke(Spark,Spark+Up*11,3,Fire,Fade*S(T*PI));
 }
 Bounce(F.Center+Up*118,Rim,Fade*(6100+Pulse*3200));
}
