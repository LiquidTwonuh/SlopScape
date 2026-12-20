  const auto& LabState=Sandbox;
  Btn(FFrameMeter::ButtonId,FrameMeter.Enabled?TEXT("FPS counter   ON"):TEXT("FPS counter   OFF"),L+379,T+43,168,45,FrameMeter.Enabled,16);
  const int PageIndex=LabState.Page;
  const TCHAR* Pages[]={TEXT("Loadouts"),TEXT("Character"),TEXT("Item forge"),TEXT("Encounters"),TEXT("Sailing"),TEXT("Wardrobe")};
  for(int I=0;I<6;I++)Btn(1500+I,Pages[I],L+47+I*176,T+130,168,42,PageIndex==I);
  auto Choice=[&](int Code,FString Name,float X0,float Y0,float W0,bool Enabled=false){
   Btn(Code,Name,L+X0,T+Y0,W0,36,Enabled,16);
  };
  auto Toggle=[&](int Id,FString Name,float X0,float Y0,bool On){
   Choice(Id,Name+(On?TEXT("   ON"):TEXT("   OFF")),X0,Y0,251,On);
  };
  auto Stepper=[&](int Code,FString Prefix,int Val,float X0,float Y0,int Step){
   Label(Prefix+TEXT("   ")+N(Val),X0+L,Y0+T+18,18,Gold,0,true);
   const TCHAR* Names[]={TEXT("Min"),TEXT(""),TEXT("-1"),TEXT("+1"),TEXT(""),TEXT("Max")};
   int Order[]={4,0,1,2,3,5};
   for(int J=0;J<6;J++)Choice(Code+Order[J],J==1?TEXT("-")+N(Step):J==4?TEXT("+")+N(Step):FString(Names[J]),X0+164+56*J,Y0,51);
  };
  auto StylesRow=[&](float Y0){
   for(int J=0;J<7;J++)Choice(1520+J,Styles[J],47+J*151,Y0,144,TrialStyle==J);
  };
  auto Headline=[&](FString Str,float Y0){Label(Str,L+48,T+Y0,16,Gold,0,true);};
  if(PageIndex==5){
   const int KitLevels[]={5,16,29,44,59,75,91};
   for(int School=0;School<2;School++){
    const bool Ranger=School==1;
    const auto Tone=Ranger?Ink("b8daa5"):Ink("c1bdff");
    const float A=L+47+School*534;
    Label(Ranger?TEXT("Ranger    /    Longbow"):TEXT("Mage    /    Staff"),A+7,T+201,21,Tone,0,true);
    Label(TEXT("TRIAL KIT"),A+503,T+202,13,Gold,2,true);
    for(int I=0;I<7;I++){
     const int Model=7*School+I;
     const float B=T+221+I*47;
     bool Wearing=Trial&&Sheet.Style()==(Ranger?4:2)&&Sheet.Kit[5].Tier==I;
     for(int J=0;J<5;J++)Wearing&=Sheet.Kit[J].Look()==Model+1;
     const bool Over=Hot(1750+Model,A,B,514,44);
     Box(A,B,514,44,Over?Ink("543324"):Wearing?Ink("263c37"):I%2?Ink("27231f"):Ink("18191b"));
     Line(A+1,B,A+1,B+44,Over?Gold:Wearing?Leaf:Bronze,2);
     Gear Sample;Sample.Family=School+1;Sample.Tier=I;
     Label(Sample.Series(),A+13,B+22,16,Over?Gold:Ivory,0,true,92);
     for(int J=0;J<5;J++)LookTile(Model,J,A+131+J*43,B+22,21);
     Label(TEXT("Lv ")+N(KitLevels[I]),A+376,B+22,15,Dim,2);
     Box(A+394,B+5,112,34,Wearing?Leaf:Over?Gold:Bronze);
     Box(A+395,B+6,110,32,Over?Ink("794326"):Ink("24201c"));
     Label(Wearing?TEXT("Wearing"):TEXT("Equip set"),A+450,B+22,15,Wearing?Leaf:Ivory,1,true);
    }
   }
   Label(TEXT("Full trial kits include all skills. Restore character returns your original gear and appearance."),L+47,T+569,16,Dim);
  }else if(PageIndex==0){
   for(int J=0;J<7;J++){
    float A=L+260+J*120;Icon(J,A+53,T+201,19,Gold);Label(Styles[J],A+53,T+239,14,Ivory,1,true);
   }
   int Levels[]={5,16,29,44,59,75,91};
   for(int I=0;I<7;I++){
    float B=T+261+I*42;
    Label(Tiers[I],L+48,B+17,18,I==TrialTier?Gold:Dim,0,true);
    Label(TEXT("Lv ")+N(Levels[I]),L+242,B+17,15,Dim,2);
    for(int J=0;J<7;J++)Btn(400+I*7+J,TEXT("Equip"),L+260+J*120,B,109,35,I==TrialTier&&J==TrialStyle,15);
   }
   Headline(TEXT("TRIAL WEAPONS    /    Level 99"),568);
   Choice(1794,TEXT("Monk staff"),312,550,251,Trial&&Sheet.MonkStaff());
   Choice(1795,TEXT("Assbringer"),577,550,251,Trial&&Sheet.AshBlade());
   Choice(1505,TEXT("Mage & Ranger sets"),842,550,250);
  }else if(PageIndex==1){
   Stepper(1610,TEXT("Level"),Sheet.Level,47,192,10);
   const int SelectedRank=LabState.EditMonkRank&&Sheet.MonkKnown()?Hero::MonkFamily:TrialStyle;
   Stepper(1620,TEXT("Weapon rank"),Sheet.RankOf(SelectedRank),584,192,5);
   if(Sheet.MonkKnown()){
    for(int J=0;J<7;++J)Choice(1520+J,Styles[J],47+132*J,239,125,SelectedRank==J);
    Choice(1527,Families[Hero::MonkFamily],971,239,125,SelectedRank==Hero::MonkFamily);
   }else StylesRow(239);
   Headline(FString(Families[SelectedRank])+TEXT("     /     ")+N(Sheet.Points)+TEXT(" talents     ·     ")+N(Sheet.StatPoints)+TEXT(" attributes"),301);
   Stepper(1730,TEXT("Shield rank"),Sheet.RankOf(7),584,283,5);
   Choice(1720,TEXT("Max all weapons"),47,326,250);
   Choice(1721,TEXT("Reset all ranks"),312,326,250);
   Choice(1609,TEXT("Max all trades"),577,326,250);
   Choice(1605,TEXT("+10 talents   /   +30 stats"),842,326,250);
   Choice(1606,TEXT("Learn all talents"),47,373,250);
   Choice(1607,TEXT("Reset talents"),312,373,250);
   Choice(1608,TEXT("Refund attributes"),577,373,250);
   Choice(1604,TEXT("Refill and repair"),842,373,250);
   Toggle(1600,TEXT("Invulnerable"),47,435,LabState.Immortal);
   Toggle(1601,TEXT("Infinite energy"),312,435,LabState.Endless);
   Toggle(1602,TEXT("No cooldowns"),577,435,LabState.Instant);
   Toggle(1603,TEXT("Freeze enemies"),842,435,LabState.Freeze);
   Choice(1514,TEXT("Edit attributes"),47,498,250);
   Choice(1515,TEXT("Edit talents"),312,498,250);
   Toggle(1741,TEXT("Preview all skills"),577,498,LabState.PreviewSkills);
   Choice(1513,TEXT("Test this character"),842,498,250);
  }else if(PageIndex==2){
   const TCHAR* ForgeSlots[]={TEXT("Head"),TEXT("Shoulders"),TEXT("Chest"),TEXT("Hands"),TEXT("Legs"),TEXT("Weapon")};
   const TCHAR* ArmorFamilies[]={TEXT("Plate"),TEXT("Mage"),TEXT("Ranger")};
   for(int J=0;J<6;++J)Choice(1550+J,ForgeSlots[J],47+115*J,191,109,LabState.Slot==J);
   Line(L+742,T+191,L+742,T+227,Bronze);
   for(int J=0;J<3;++J)Choice(1780+J,ArmorFamilies[J],755+115*J,191,109,LabState.Family==J);
   StylesRow(236);
   for(int J=0;J<7;J++)Choice(1540+J,LabState.MakeGear(LabState.Slot,J,TrialStyle).Series(),47+151*J,281,144,TrialTier==J);
   for(int J=0;J<4;J++)Choice(1560+J,Grades[J],47+134*J,326,127,LabState.Rarity==J);
   Stepper(1670,TEXT("Item level"),LabState.Level,584,326,10);
   for(int J=0;J<5;J++)Choice(1570+J,J?Affixes[J]:TEXT("No affix"),47+212*J,371,202,LabState.Affix==J);
   for(int J=0;J<7;J++)Choice(1580+J,J?RuneNames[J]:TEXT("No sigil"),47+151*J,416,144,LabState.Sigil==J);
   const Gear Preview=LabState.MakeGear(LabState.Slot,TrialTier,TrialStyle);
   const Col Tint=Ink(Palette[Preview.Quality]);
   Box(L+47,T+465,656,82,Fade(Deep,.8f));
   ItemArt(Preview,L+89,T+506,33,Tint);
   const FString PreviewStats=FString::Printf(TEXT("%s   ·   Lv %d   ·   %d %s"),Grades[Preview.Quality],Preview.Level,Preview.Power,Preview.Slot==5?TEXT("damage"):TEXT("armor"));
   FString Rolls=Preview.BonusText();
   if(Preview.Sigil){
    if(!Rolls.IsEmpty())Rolls+=TEXT("     /     ");
    Rolls+=FString(RuneNames[Preview.Sigil])+(Preview.Quality==3?TEXT("   +2"):TEXT("   +1"));
   }
   if(const auto* Power=Preview.Legend()){
    Label(Power->Name,L+133,T+479,19,Tint,0,true,292);
    Label(Preview.BaseTitle(),L+690,T+479,15,Dim,2,true,254);
    Label(PreviewStats,L+133,T+499,15,Ivory,0,false,237);
    if(!Rolls.IsEmpty())Label(Rolls,L+690,T+499,15,Leaf,2,false,309);
    LegendText(Power->Perk,L+133,T+526,557,15);
   }else{
    Label(Preview.Title(),L+133,T+483,20,Tint,0,true,557);
    Label(PreviewStats,L+133,T+507,15,Ivory,0,false,557);
    Label(Rolls.IsEmpty()?FString(TEXT("No bonuses")):Rolls,L+133,T+530,15,Rolls.IsEmpty()?Dim:Leaf,0,false,557);
   }
   Choice(1630,TEXT("Add to pack"),718,466,182);Choice(1631,TEXT("Equip now"),909,466,184);
   Choice(1632,TEXT("Equip full set"),718,510,182);Choice(1633,TEXT("Clear test pack"),909,510,184);
   const Gear SetArmor=LabState.MakeGear(0,TrialTier,TrialStyle);
   const Gear SetWeapon=LabState.MakeGear(5,TrialTier,TrialStyle);
   FString Summary=FString::Printf(TEXT("Backpack   %d / %d      ·      Full set    %s %s armor + %s"),Sheet.PackUsed(),Hero::PackSize,SetArmor.Series(),SetArmor.FamilyName(),*SetWeapon.BaseTitle());
   for(int Look:Looks)if(Look){Summary+=TEXT("      ·      Wardrobe overrides active");break;}
   Label(Summary,L+48,T+565,15,Dim,0,false,1046);
  }else if(PageIndex==3){
   const TCHAR* Foes[]={TEXT("Wolf"),TEXT("Skeleton"),TEXT("Guard"),TEXT("Hexer"),TEXT("Bristleback"),TEXT("Ironstinger"),TEXT("Wraith")};
   Headline(TEXT("FIELD ENEMIES"),205);
   for(int J=0;J<7;J++)Choice(1640+J,Foes[J],47+151*J,225,144,LabState.Foe==J);
   Headline(TEXT("REGIONAL BOSSES"),286);
   for(int J=0;J<7;J++)Btn(1647+J,Lords[J],L+47+151*J,T+306,144,39,LabState.Foe==7+J,14);
   Stepper(1670,TEXT("Enemy level"),LabState.Level,47,371,10);
   Label(TEXT("Count"),L+590,T+389,18,Gold);
   for(int J=0;J<6;J++)Choice(1660+J,N(J+1),679+69*J,371,63,LabState.Count==J+1);
   Toggle(1654,TEXT("Passive spawns"),47,433,LabState.Passive);
   Toggle(1603,TEXT("Freeze enemies"),312,433,LabState.Freeze);
   Choice(1655,TEXT("Clear practice enemies"),577,433,251);
   Choice(1656,TEXT("Spawn ahead"),842,433,250,true);
   Headline(TEXT("Practice spawns give loot and leave hunts open."),512);
   Choice(1740,TEXT("Browse 21 hunts"),842,494,250);
   Headline(TEXT("DRAGON TRIALS    /    Lv 99 kit"),552);
   Choice(1793,TEXT("Adamantite   ·   89"),312,533,251);
   Choice(1791,TEXT("Red dragon   ·   95"),577,533,251);
   Choice(1792,TEXT("Obsidian   ·   99"),842,533,250);
  }else{
   Headline(TEXT("CHOOSE A LAUNCH POINT    /    Island waters include hostile patrols"),198);
   Choice(1700,TEXT("Open sea"),47,216,202,LabState.Harbor==0);
   int Isle=0;
   for(const auto& Port:Sites)if(Port.Kind==7&&Isle<9){
    ++Isle;Choice(1700+Isle,Port.Name,47+212*(Isle%5),216+43*(Isle/5),202,LabState.Harbor==Isle);
   }
   for(int J=0;J<4;J++)Choice(1710+J,J?FString(TEXT("Launch "))+Hulls[J]:FString(TEXT("Swim")),47+265*J,308,251,J==Sheet.Skiff);
   Headline(TEXT("SUPPLIES    /    Select a quantity, then an item"),376);
   for(int J=0;J<4;J++){int Add=J==0?1:J==1?10:J==2?100:1000;Choice(1590+J,TEXT("+")+N(Add),680+104*J,357,96,LabState.Amount==Add);}
   for(int J=0;J<10;J++)Choice(1680+J,FString(Goods[J])+TEXT("    ")+N(Sheet.Cargo[J]),47+212*(J%5),407+44*(J/5),202);
   Choice(1690,TEXT("Silver   ")+N(Sheet.Coins),47,496,202);
   Choice(1691,TEXT("Life flasks   ")+N(Sheet.Flasks),259,496,202);
   Choice(1692,TEXT("Mana flasks   ")+N(Sheet.ManaPots),471,496,202);
   Choice(1693,TEXT("All materials"),683,496,202);
   Choice(1694,TEXT("Refresh work sites"),895,496,202);
  }
  Line(L+47,T+597,L+1098,T+597,Bronze);
  if(!LabNote.IsEmpty())Label(LabNote,L+48,T+585,15,Leaf,0,true,1046);
  Choice(1510,FString(Flying?TEXT("Land    "):TEXT("Free flight    "))+KeyText(41),47,619,201);
  Choice(1511,TEXT("Travel anywhere"),260,619,199);
  Choice(1512,TEXT("Return to mill"),471,619,196);
  if(Trial)Choice(450,TEXT("Restore character"),835,619,255,true);
  else Choice(1513,TEXT("Copy my character"),835,619,255);
  Label(Trial?(PreviewAll()?TEXT("TRIAL    /    ALL SKILLS    /    SAVING OFF"):TEXT("TRIAL    /    RANKS ON    /    SAVING OFF")):TEXT("Your save stays protected"),L+860,T+65,15,Trial?Gold:Leaf,2,true,292);
