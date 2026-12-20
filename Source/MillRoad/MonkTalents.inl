// The bound weapon exposes its own bar without rewriting sword loadouts.
if(Sheet.MonkKnown()){
 if(MonkPage){
  const Col Jade=Ink("8fdcbe"),Rule=Ink("665137");
  const bool Equipped=Sheet.MonkStaff();
  Panel(L,T,1144,706,true);
  Box(L+48,T+26,78,78,Rule);
  if(Host->StaffIcon)H->DrawTexture(Host->StaffIcon,(L+49)*K,(T+27)*K,76*K,76*K,0,0,1,1);
  Label(Equipped?TEXT("MONK ARTS    /    EQUIPPED"):TEXT("MONK ARTS    /    EQUIP STAFF TO USE"),L+149,T+44,13,Equipped?Jade:Dim,0,true);
  Label(TEXT("Sloppy Toppy"),L+148,T+80,32,Ivory,0,true);
  Label(TEXT("Battle staff    /    Rank ")+N(Sheet.RankOf(Hero::MonkFamily)),L+424,T+36,16,Jade,0,true);
  Meter(L+424,T+52,262,7,PracticeBar(Hero::MonkFamily),Jade);
  Label(PracticeLeft(Hero::MonkFamily),L+424,T+80,15,Dim);
  Label(N(Sheet.Points)+(Sheet.Points==1?TEXT(" talent point"):TEXT(" talent points")),L+1090,T+665,16,Gold,2,true);
  Btn(9600,TEXT("Weapon arts"),L+734,T+44,166,44,false,16);
  Btn(1,TEXT("Close    Esc"),L+914,T+44,167,44,false,16);
  Line(L+48,T+119,L+1096,T+119,Rule);Gem(M,T+119,5,Gold,1.6f);
  for(int I=0;I<10;++I){
   const StaffArt& Move=StaffMove(I);
   const float A=L+50+535*(I/5),B=T+136+I%5*79;
   Box(A,B,60,60,Rule);Tile(7,I,A+1,B+1,58);
   Box(A-7,B+39,26,24,Deep);Label(KeyText(I),A+6,B+51,15,Gold,1,true,24);
   Label(Move.Name,A+78,B+16,20,Ivory,0,true,238);
   Label(FString::Printf(TEXT("%d mana    /    %.1f s"),Move.Cost,Move.Delay),A+496,B+17,14,Jade,2,false,155);
   Label(Move.Effect,A+78,B+45,16,Dim,0,false,422);
  }
  Line(L+48,T+533,L+1096,T+533,Rule);
  const TCHAR* Benefits[]={TEXT("Vault damage"),TEXT("Whirlwind reach"),TEXT("Still Water healing")};
  for(int I=0;I<3;++I){
   const float A=L+54+355*I;
   const int Rank=Sheet.MonkRank(I);
   Label(Benefits[I],A,T+565,17,Ivory,0,true,192);
   Label(TEXT("+")+N(Rank*(I==0?15:I==1?35:3))+(I==1?TEXT(" cm"):TEXT("%")),A+310,T+565,17,Jade,2,true);
   for(int J=0;J<3;++J)Gem(A+13+30*J,T+611,7,J<Rank?Jade:Bronze,J<Rank?5:2);
   if(Sheet.Points>0&&Rank<3)Btn(9601+I,TEXT("Train    /    1 pt"),A+124,T+589,186,43,false,16);
   else Label(Rank==3?TEXT("Mastered"):TEXT("Need 1 point"),A+310,T+611,16,Rank==3?Jade:Dim,2,true);
  }
  if(Trial)Label(TEXT("TRIAL    /    SAVING OFF"),M,T+665,14,Gold,1,true);
  DrawBindPopup();
  return;
 }
}
