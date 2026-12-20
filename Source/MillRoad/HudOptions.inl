// Included by the settings page. Each visible choice is directly clickable.
int Unapplied=0;
for(int J=0;J<int(UE_ARRAY_COUNT(HudSettings));J++){
 const auto& Setting=HudSettings[J];
 const int Value=Edit.*Setting.Value;
 const bool Changed=Value!=Video.*Setting.Value;
 const bool SelectedRow=First+J==Row;
 const float B=T+146+67*J;
 Box(L+372,B,724,62,SelectedRow?Ink("403227"):Ink("201e1d"));
 if(SelectedRow)Box(L+372,B,3,62,Gold);
 if(Changed){Unapplied++;Gem(L+386,B+19,4,Leaf,1.5f);}
 Label(Setting.Title,L+399,B+19,18,SelectedRow?Gold:Ivory,0,true);
 Label(Setting.Detail,L+399,B+43,14,Dim);
 const int Count=Setting.Context?3:2;
 for(int C0=0;C0<Count;C0++){
  const float Left=L+1080-(Count-C0)*90;
  const bool Active=C0==Value;
  const bool Hover=Hot(940+J*3+C0,Left,B+13,88,36);
  const Col EdgeColor=Active?(C0?Gold:Dim):Hover?Ivory:Bronze;
  Box(Left,B+13,88,36,Fade(EdgeColor,Active||Hover?1.f:.44f));
  Box(Left+1,B+14,86,34,Active?(C0?Ink("734329"):Ink("494239")):Hover?Ink("3f3228"):Deep);
  if(Active)Line(Left+6,B+46,Left+82,B+46,EdgeColor,1.4f);
  const TCHAR* Caption=!C0?TEXT("Off"):C0==2?TEXT("All"):Setting.Context?Setting.Context:TEXT("On");
  Label(Caption,Left+44,B+30,15,Active||Hover?Ivory:Dim,1,true);
 }
}
Label(TEXT("IN GAME"),L+46,T+442,14,Gold,0,true);
Label(Unapplied?TEXT("Changes pending"):TEXT("Current layout"),L+46,T+475,22,Unapplied?Leaf:Ivory,0,true);
Label(TEXT("Applies to every character"),L+46,T+507,16,Dim);
Label(TEXT("on this device."),L+46,T+530,16,Dim);
Label(TEXT("Health, mana, aiming and attack warnings always stay visible."),L+376,T+568,15,Gold);
