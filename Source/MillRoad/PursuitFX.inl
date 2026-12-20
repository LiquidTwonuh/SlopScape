// Warning marks are depth-tested parts of the existing trail mesh. The
// dotted line shows tracking. Joined edges mean the player can sidestep.
for(int Id=1;Id<Units.Num();++Id){
 const auto& Hunter=Units[Id];
 const auto& Run=Hunter.Chase;
 if(Run.Stage<2||Hunter.Dead()||!IsValid(Hunter.Body)||Hunter.Body->IsHidden())continue;
 const V Base=Hunter.Feet();
 if(V::DistSquared(Eye,Base)>3400.*3400.)continue;
 const bool Pounce=Hunter.Wolf(),Bash=!Pounce&&Hunter.Role==1;
 const V Along=Flat(Run.Heading).GetSafeNormal(UE_SMALL_NUMBER,Dir(Hunter.Yaw));
 const V Across=Up^Along;
 const float A=Run.Alpha();
 if(Run.Stage==4){
  // Short, low grit on the brakes. No dangerous color after contact.
  if(A<.66f&&Video.Effects){
   const float U=A/.66f;
   for(int J=0;J<(Bash?8:5);J++){
    const float D=J%2?1.f:-1.f;
    const V Dirt=Run.Origin+Across*D*(14+U*(21+5*J))+Along*U*(17+7*J)+Up*(7+(10+2*J)*S(PI*U));
    Stroke(Dirt,Dirt-Along*8-Up*(5-9*U),2.7f,Ink("daa569"),.42f*(1-U));
   }
  }
  continue;
 }
 if(Run.Stage>3)continue;
 const bool Firing=Run.Stage==3;
 const bool Tracking=!Firing&&A<.30f;
 const float Heat=Firing?1.f:Ease((A-.30f)/.7f);
 const FLinearColor Signal=Ink(Tracking?"ff972f":"ff3926");
 const FLinearColor Core=Ink(Tracking?"ffcb61":"ff773d");
 const float Alpha=Tracking?.34f:.43f+.19f*Heat;
 const float Radius=Run.Width;
 const V ToEnd=Flat(Run.Goal-Base);
 const float Length=float(ToEnd|Along);
 if(Length<4.f||Radius<=0)continue;

 // Sample the lane from local foot height. Orient both edges to the
 // cross-slope at each sample so the warning doesn't tunnel into hills.
 const int Sections=FMath::Clamp(FMath::CeilToInt32(Length/79.f),2,17);
 const float Stride=Length/Sections;
 V Previous=Base+Up*9,PrevSide=Across;
 const float Crest=Firing?0.f:(.11f+.86f*Ease(A))*Length;
 for(int J=0;J<=Sections;J++){
  V Probe=Base+Along*(Stride*J);
  Probe.Z=Previous.Z;
  FHitResult HitFloor;
  if(!W->LineTraceSingleByChannel(HitFloor,Probe+Up*84,Probe-Up*115,ECC_Visibility)||HitFloor.ImpactNormal.Z<.56f)break;
  const V Normal=HitFloor.ImpactNormal;
  const V Side=Across-Up*((Normal|Across)/Normal.Z);
  const V Center=HitFloor.ImpactPoint+Up*12;
  if(J){
   const V Start=Tracking?FMath::Lerp(Previous,Center,.29):Previous;
   const V Left=Tracking?FMath::Lerp(PrevSide,Side,.29):PrevSide;
   for(int Sign:{-1,1}){
    const V RimA=Start+Left*(Radius*Sign),RimB=Center+Side*(Radius*Sign);
    Stroke(RimA,RimB,Bash?6.f:4.6f,Signal,Alpha);
    Quad(RimA,RimB,Center,Start,Signal,Tracking?.051f:.108f,0.f);
    // An amber front sweeps once toward the tip, marking release time.
    if(Crest>(J-1)*Stride&&Crest<=J*Stride){
     const float Q=Crest/Stride-(J-1);
     const V Sweep=FMath::Lerp(Previous,Center,double(Q));
     const V Span=FMath::Lerp(PrevSide,Side,double(Q));
     Stroke(Sweep,Sweep+Span*(Sign*Radius*.85f)-Along*15,4.5f,Core,.43f);
    }
    if(J==Sections){
     // Two claw points, a flat shield face or one sharp spear tip.
     const V Shoulder=Center+Side*(Radius*Sign);
     const V Recess=FMath::Lerp(Center,Previous,.52);
     if(Pounce){
      const V Claw=Center+Side*(Radius*.51f*Sign);
      Stroke(Shoulder-Along*13,Claw,5.4f,Core,Alpha);
      Stroke(Claw,Recess,5.4f,Core,Alpha);
     }else if(Bash){
      Stroke(Shoulder,Center,6.f,Core,Alpha);
      Stroke(Shoulder,Shoulder-Along*23,6.f,Core,Alpha);
     }else Stroke(Recess+Side*(Radius*Sign),Center,5.4f,Core,Alpha);
    }
   }
  }
  Previous=Center;PrevSide=Side;
 }
 if(!Video.Effects)continue;
 // Secondary tells sit at the moving body. No point lights or screen flash.
 if(Firing){
  const float Power=S(PI*A);
  for(int Sign:{-1,1}){
   const V Heel=Base+Up*(Pounce?34:19)+Across*(Sign*(Pounce?24:33));
   Stroke(Heel,Heel-Along*FMath::Min(Run.Distance,81.f)-Up*8,6.f,Ink("efa857"),.23f*Power);
  }
 }else if(!Tracking){
  if(Pounce){
   for(int Sign:{-1,1}){
    const V Paw=Base+Along*34+Across*(Sign*26)+Up*11;
    for(int Tooth=0;Tooth<2;Tooth++){
     const V Furrow=Paw+Across*(Sign*Tooth*8);
     Stroke(Furrow,Furrow-Along*(17+23*Heat),3.3f,Core,.5f*Heat);
    }
   }
  }else{
   const auto* Iron=Bash?Hunter.Off:Hunter.Weapon;
   if(IsValid(Iron)&&Iron->IsVisible()){
    const V Axis=Iron->GetUpVector();
    const V Metal=Iron->GetComponentLocation()+Axis*(Bash?36:61);
    Stroke(Metal-Axis*20,Metal+Axis*9,6.f,Core,.51f*Heat);
    Star(Metal,12+7*Heat,Ink("ffc576"),.52f*Heat);
   }
  }
 }
}
