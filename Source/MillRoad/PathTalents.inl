const TCHAR* PerkText[]={TEXT("Mastery     +5.5% damage"),TEXT("Momentum     -5% cooldown"),TEXT("Timing     +12 ms parry")};
for(int I=0;I<3;I++){
 float A=A0+I*355,B=BookY+118;
 Label(PerkText[I],A+12,B+11,16,Dim,0,true);
 for(int J=0;J<5;J++)Gem(A+19+J*23,B+37,6,J<View.Perk(I)?Accent:Bronze,2);
 Btn(300+I,View.Perk(I)==5?TEXT("Full"):TEXT("+ 1"),A+267,B+4,69,38,Sheet.Points>0&&View.Perk(I)<5,15);
}
#include "LedgerTalents.inl"
const float NX[]={0,267,267,534,534,801},NY[]={273,228,318,228,318,273};
for(auto E:{FIntPoint(0,1),FIntPoint(0,2),FIntPoint(1,3),FIntPoint(2,4),FIntPoint(3,5),FIntPoint(4,5)}){
 float A=A0+NX[E.X]+251,B=BookY+NY[E.X],Y2=BookY+NY[E.Y];
 Col Color=View.Has(E.X)?Accent:Rule;
 Line(A,B,A+8,B,Color,2);Line(A+8,B,A+8,Y2,Color,2);Line(A+8,Y2,A+16,Y2,Color,2);
}
for(int I=0;I<6;I++){
 float A=A0+NX[I],B=BookY+NY[I];
 bool Owned=View.Has(I),Open=View.Available(I),Over=Hot(520+I,A,B-37,251,74);
 auto Mark=Owned?Accent:Open?Gold:Dim;
 Box(A,B-37,251,74,Over?Ivory:Owned||Open?Mark:Rule);
 Box(A+1.5,B-35.5,248,71,Deep);
 Box(A+1.5,B-35.5,248,71,Fade(Mark,Owned?.16f:Over?.12f:.043f));
 Gem(A+20,B-12,8,Mark,2);
 if(Owned)Gem(A+20,B-12,3,Accent,3);
 Label(UTF8_TO_TCHAR(Names[School][I]),A+39,B-12,17,Mark,0,true);
 if(!Owned)Label(Open?TEXT("+"):TEXT("·"),A+232,B-12,19,Mark,1,true);
 Label(I?FString(UTF8_TO_TCHAR(Info[School][I])):FString(TEXT("+18% weapon damage")),A+12,B+14,14,Owned||Open?Ivory:Dim);
}
Line(A0,BookY+375,A0+1052,BookY+375,Rule);
Label(TEXT("One point per rank or talent. Follow either connected route to the final talent."),A0,BookY+399,16,Ivory);
Label(TEXT("Refunding restores points spent on this weapon and keeps your trained skills."),A0,BookY+430,15,Dim);
Btn(530,TEXT("Refund weapon"),A0+852,BookY+390,192,49,false,16);
