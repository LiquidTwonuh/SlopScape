// World-space landing preview. Use the cast resolver so cover and the
// occupied space behind a selected foe affect the marker as well as the cast.
const auto AimMark=AimVault?VaultPoint():GuidePoint();
const bool Shadow=!AimVault&&IsShadowstep(Style,TravelAim.Art);
const Col Tint=!AimMark.Clear?Ruby:AimMark.Short?Gold:Shadow?Ink("ceacff"):Leaf;
const V Foot=P.Feet(),Landing=AimMark.Floor+Up*8;
const double Metres=V::Dist2D(Foot,AimMark.Floor)*.01;
if(AimMark.Clear){
 const float Pulse=Ease(.5f+.5f*S(Time*6));
 Ring(Landing,58.f,Fade(Deep,.75f));
 Ring(Landing,56.f,Tint);
 Ring(Landing,41.f+10.f*Pulse,Fade(Ivory,.8f-.4f*Pulse));
 const V Along=Flat(Landing-Foot).GetSafeNormal(),Across=Up^Along;
 const int Count=FMath::Clamp(FMath::FloorToInt32(Metres*.54),2,9);
 for(int J=0;J<Count;++J){
  const float Frac=(J+FMath::Frac(Time*2.4f))/Count;
  if(Frac*Metres<1.2||(1-Frac)*Metres<.85)continue;
  const V Tip=FMath::Lerp(Foot,Landing,double(Frac))+Up*(16+S(PI*Frac)*34);
  FVector2D End;
  if(Project(Tip,End)){
   if(InView&&FMath::Abs(Crown.X-End.X)<83&&End.Y>Crown.Y&&End.Y<Sole.Y)continue;
   for(int Sign:{-1,1}){
    FVector2D Start;
    if(Project(Tip-Along*23+Across*(Sign*23),Start)){
     Line(Start.X,Start.Y,End.X,End.Y,Fade(Deep,.58f),4.6f);
     Line(Start.X,Start.Y,End.X,End.Y,Fade(Tint,.85f),2.2f);
    }
   }
  }
 }
 if(AimMark.Foe>0){
  const auto& Foe=Units[AimMark.Foe];
  FVector2D Seal;
  if(Project(Foe.Feet()+Up*(Foe.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*2+22),Seal)){
   Gem(Seal.X,Seal.Y,14,Deep,4);Gem(Seal.X,Seal.Y,14,Tint,2);Gem(Seal.X,Seal.Y,6,Gold,2);
  }
 }
}else{
 for(int J:{-1,1})Line(M-9,VCenter+J*9,M+9,VCenter-J*9,Ruby,2.7f);
}
if(AimVault){
 const float SecondsLeft=VaultRemaining();
 const Col ClockTint=SecondsLeft<=1.f?Gold:Leaf;
 const FString RecastKey=FitKey(KeyText(0),100,16);
 const FString Distance=AimMark.Clear?FString::Printf(TEXT("%.1f m"),Metres):FString(TEXT("Blocked"));
 Box(M-300,Bottom-81,600,48,Fade(Deep,.92f));
 Box(M-300,Bottom-81,600,3,Bronze);
 Box(M-300,Bottom-81,600*Sat(SecondsLeft/3.f),3,ClockTint);
 Label(FString::Printf(TEXT("Vault   %.1f s"),SecondsLeft),M-282,Bottom-56,16,ClockTint,0,true,103);
 Label(Distance,M-163,Bottom-56,15,Tint,0,true,70);
 Label(TEXT("Press ")+RecastKey+TEXT(" again to slam"),M+30,Bottom-56,16,Ivory,1,true,226);
 Label(TEXT("Esc   Drop in place"),M+282,Bottom-56,15,Gold,2,true,130);
}else{
 FString State=!AimMark.Clear?(Shadow&&AimMark.Foe<0?TEXT("Find an enemy"):TEXT("Blocked")):
               FString::Printf(TEXT("%.1f m%s"),Metres,AimMark.Short?TEXT("  •  Shortened"):TEXT(""));
 Box(M-265,Bottom-80,530,46,Fade(Deep,.89f));
 Line(M-265,Bottom-80,M+265,Bottom-80,Fade(Tint,.66f),1.4f);
 Gem(M-246,Bottom-57,7,Tint,2);
 Label(ArtName(Style,TravelAim.Art),M-230,Bottom-57,17,Ivory,0,true);
 Label(State,M-73,Bottom-57,15,Tint,0,true);
 const FString ReleaseKey=FitKey(KeyText(TravelAim.Slot),84,15);
 Label(TEXT("Release ")+ReleaseKey+TEXT("   /   Esc cancel"),M+245,Bottom-57,15,Gold,2,true);
}
