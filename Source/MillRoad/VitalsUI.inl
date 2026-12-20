{
 const float CenterY=Bottom+1;
 DrawOrbGlass(H,*this,K,M,CenterY);
 for(int I=0;I<2;++I){
  const float A=M+VesselOffset(I),B=CenterY+78;
  if(!I&&Sheet.Wears(LegendId::Hearth)){
   Box(A-60,CenterY-94,120,24,Fade(Deep,.85f));
   const bool Ready=Sheet.HearthCD<=0;
   Label(Ready?FString(TEXT("Hearth ready")):FString::Printf(TEXT("Hearth   %ds"),FMath::CeilToInt(Sheet.HearthCD)),
     A,CenterY-82,14,Ready?Gold:Dim,1,true,113);
  }
  const int Count=I?Sheet.ManaPots:Sheet.Flasks;
  const Col Tonic=Count?(I?Ink("5ebaff"):Ink("ff6b4b")):Dim;
  Label(N(FMath::CeilToInt(I?Mana:P.HP)),A,CenterY-3,26,Ivory,1,true,92);
  Label(TEXT("/ ")+N(I?100:P.Max),A,CenterY+18,15,Ivory,1,true,76);
  Gem(A-45,B+2,6,Tonic,2.5f);
  Box(A-47,B-6,4,4,Dim);Box(A-48,B-8,6,2,Gold);
  Label(N(Count),A-24,B,16,Count?Ivory:Ruby,1,true,28);
  Line(A-5,B-8,A-5,B+8,Bronze);
  FString Shortcut=KeyText(29+I);
  const FString Alternate=KeyText(31+I);
  const FString Pair=Shortcut+TEXT(" / ")+Alternate;
  if(!BarKeys[29+I].IsValid())Shortcut=Alternate;
  else if(BarKeys[31+I].IsValid()&&TextMetrics->Measure(Pair,Typeface(14,true)).X<=57*K)Shortcut=Pair;
  Label(FitKey(Shortcut,57,14),A+28,B,14,Gold,1,true,57);
 }
}
