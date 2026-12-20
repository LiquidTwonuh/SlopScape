// Reserve a lane to the right of the hero, clear of the reticle, the
// objective tracker and the combat bar. Times are seconds of visible play.
if(Video.XPDrops&&!XPRows.IsEmpty()){
 const float Left=FMath::Clamp(InView?float(Sole.X)+186.f:M+132.f,M+96.f,M+196.f);
 for(const auto& Drop:XPRows){
  if(Drop.Lane<0)continue;
  const float Fall=Ease((Drop.Age-FXPDrop::Hold)/(FXPDrop::Life-FXPDrop::Hold));
  const float Opacity=Ease(Drop.Visible/.12f)*(1-Fall);
  const float A=Left,B=VCenter+4+Drop.Lane*36+Fall*17;
  const bool Trade=Drop.Kind==XPKind::Trade,Weapon=Drop.Kind==XPKind::Weapon;
  const TCHAR* Name=Trade?Tasks[Drop.Id].Name:Weapon?Families[Drop.Id]:TEXT("Character");
  const auto Tone=Trade?Ink(FieldGuide[Drop.Id].Color):Weapon?(Drop.Id==Hero::MonkFamily?Ink("8fdcbe"):Drop.Id==7?Gold:Ink(Auras[Drop.Id].Hue)):Ink("daa9ff");
  const auto Bright=FLinearColor::LerpUsingHSV(Tone,Ivory,.34f+.42f*Drop.Flash);
  Gem(A+10,B,4+Drop.Flash,Fade(Bright,Opacity),1.8f);
  Label(Name,A+23,B,16,Fade(Ivory,Opacity),0,true);
  Label(TEXT("+")+N(Drop.Amount)+TEXT(" XP"),A+211,B,17,Fade(Bright,Opacity),2,true);
 }
}
