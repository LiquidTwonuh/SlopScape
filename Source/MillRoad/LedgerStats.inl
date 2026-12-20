// Passive loadout totals. Temporary combat procs and auras do not change this comparison.
const TCHAR* BonusNames[]={TEXT("Crit chance"),TEXT("Cooldown cut"),TEXT("Action speed"),TEXT("Life steal")};
const float BonusRates[]={
 FMath::Min(1.f,.07f+Sheet.Mod(1)+Sheet.Attributes[2]*.003f),
 FMath::Min(.65f,Sheet.Mod(2)+.05f*Sheet.Perk(1)),
 FMath::Min(1.1f,Sheet.Mod(3)+Sheet.WeaponTempo()),Sheet.Mod(4)
};
for(int I=0;I<4;I++){
 float A=L+414+225*(I%2),B=T+47+35*(I/2);
 Label(BonusNames[I],A,B,15,Dim);
 Label(FString::Printf(TEXT("%.1f%%"),BonusRates[I]*100.f),A+185,B,16,Leaf,2,true);
}
const TCHAR* Traits[]={TEXT("Strength"),TEXT("Vitality"),TEXT("Dexterity"),TEXT("Intelligence"),TEXT("Stamina")};
const TCHAR* Gains[]={TEXT("+3 heavy power, +1 armor"),TEXT("+12 life"),TEXT("+0.3% critical chance"),TEXT("+3 spell power, -0.1% CD"),TEXT("+5 stamina")};
const float Sidebar=L+570;
Line(L+550,T+146,L+550,T+652,Bronze);
Label(TEXT("Level ")+N(Sheet.Level),L+53,T+163,25,Ivory,0,true);
Label(Sheet.Level==99?FString(TEXT("MAX LEVEL")):N(Sheet.XP)+TEXT(" / ")+N(Sheet.Need())+TEXT(" XP"),L+518,T+164,17,Gold,2,true);
Meter(L+53,T+191,465,10,Sheet.Level==99?1.f:float(Sheet.XP)/Sheet.Need(),Ink("9e63dd"));
Label(TEXT("Attributes"),L+53,T+234,21,Ivory,0,true);
Label(N(Sheet.StatPoints)+TEXT(" points available"),L+518,T+234,16,Gold,2,true);
for(int I=0;I<5;I++){
 float B=T+264+I*52;
 Box(L+53,B,465,44,I%2?Ink("25201d"):Ink("302922"));
 Label(Traits[I],L+67,B+22,17,Sheet.PowerTrait()==I?Leaf:Ivory,0,true);
 Label(N(Sheet.Attributes[I]),L+214,B+22,17,Gold,2,true);
 Label(Gains[I],L+235,B+22,15,Dim);
 Btn(320+I,TEXT("+ 1"),L+446,B+3,68,38,Sheet.StatPoints>0,15);
}
const int PowerSource=Sheet.PowerTrait();
Label(PowerSource<0?FString(TEXT("E Q U I P P E D")):FString(TEXT("Damage scales with "))+Traits[PowerSource],L+53,T+552,14,Gold,0,true);
Label(Sheet.MonkKnown()&&Sheet.MonkStaff()?TEXT("Sloppy Toppy"):Styles[Style],L+518,T+552,16,Leaf,2,true);
Line(L+53,T+571,L+518,T+571,Bronze);
const TCHAR* Readouts[]={TEXT("Damage"),TEXT("Armor"),TEXT("Life"),TEXT("Stamina")};
int Totals[]={Sheet.Damage(),Sheet.Armor(),Sheet.HP(),int(Sheet.Stamina())};
for(int I=0;I<4;I++){
 float A=L+110+I*115;
 Label(N(Totals[I]),A,T+602,25,Ivory,1,true);
 Label(Readouts[I],A,T+634,16,Dim,1);
}
Label(TEXT("Proficiencies"),Sidebar,T+163,24,Ivory,0,true);
Label(TEXT("Rank"),Sidebar+222,T+164,15,Dim,2);
Label(TEXT("Click a weapon to see its arts"),L+1088,T+164,15,Gold,2);
// Count exactly the visible rows so an undiscovered staff adds no rank.
const int ProficiencyCount=Hero::MonkFamily+int(Sheet.MonkKnown());
const float RowPitch=Sheet.MonkKnown()?45.f:50.f,RowHeight=RowPitch-3.f;
int CombatTotal=0,TradeTotal=0;
for(int I=0;I<ProficiencyCount;I++){
 const float B=T+193+I*RowPitch,Mid=B+RowHeight*.5f;
 const bool Staff=I==Hero::MonkFamily;
 const bool Over=I!=7&&Hot(550+I,Sidebar,B,518,RowHeight);
 const bool Live=Sheet.EquippedFamily()==I||(I==7&&Sheet.Shields());
 const auto Mark=Staff?Ink("8fdcbe"):I<7?Ink(Auras[I].Hue):Gold;
 Box(Sidebar,B,518,RowHeight,Over?Fade(Mark,.23f):Live?Fade(Mark,.135f):Ink("231f1e"));
 if(Live)Line(Sidebar,B,Sidebar,B+RowHeight,Mark,3);
 if(I==7)Tile(1,9,Sidebar+13,Mid-18,36);
 else if(Staff&&!Host->StaffIcon)Tile(7,0,Sidebar+13,Mid-18,36);
 else Icon(I,Sidebar+31,Mid,17,Mark);
 const int Rank=Sheet.RankOf(I);
 CombatTotal+=Rank;
 Label(Families[I],Sidebar+60,Mid,17,Live||Over?Ivory:Dim,0,true,132);
 Label(N(Rank),Sidebar+222,Mid,18,Mark,2,true);
 Meter(Sidebar+246,Mid-11,250,7,PracticeBar(I),Mark);
 Label(PracticeLeft(I),Sidebar+246,Mid+8,14,Dim,0,false,250);
}
for(int Job:Disciplines)TradeTotal+=TradeLevel(Sheet.Trades[Job]);
const float BandY=T+602;
Box(Sidebar,BandY,518,54,Ink("302820"));
Line(Sidebar,BandY,Sidebar+518,BandY,Bronze);
Gem(Sidebar+23,BandY+27,10,Gold,1.6f);
Gem(Sidebar+23,BandY+27,4,Leaf,1.6f);
Label(TEXT("Total level"),Sidebar+44,BandY+26,21,Ivory,0,true);
Label(N(CombatTotal+TradeTotal),Sidebar+232,BandY+26,26,Gold,2,true);
Line(Sidebar+251,BandY+11,Sidebar+251,BandY+43,Bronze);
Label(TEXT("Combat"),Sidebar+269,BandY+27,15,Dim);
Label(N(CombatTotal),Sidebar+376,BandY+27,17,Leaf,2,true);
Label(TEXT("Trades"),Sidebar+396,BandY+27,15,Dim);
Label(N(TradeTotal),Sidebar+505,BandY+27,17,Leaf,2,true);
