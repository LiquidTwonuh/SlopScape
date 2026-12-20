if(FParse::Param(FCommandLine::Get(),TEXT("WeaponProof"))){
 if(Frame==8){
  const bool OK=WeaponProof();
  ROAD_LOG(Display,TEXT("ROAD legend weapon complete failures=%d"),OK?0:1);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
if(FParse::Param(FCommandLine::Get(),TEXT("LegendProof"))){
 if(Frame<5)return;
 static int Errors=0;
 auto Check=[&](bool Valid,const TCHAR* Why){
  if(!Valid){++Errors;ROAD_LOG(Error,TEXT("ROAD legend failed %d %s"),Frame,Why);}
 };
 auto Item=[&](int Style){
  Workshop Forge;Forge.Rarity=3;Forge.Level=77;Forge.Affix=Style%4+1;Forge.Sigil=1+Style%6;
  return Forge.MakeGear(5,5,Style);
 };
 if(Frame==5){
  TSet<FString> Labels;
  TSet<int> Seen;
  for(const auto& L:Legends()){
   Labels.Add(L.Name);Seen.Add(int(L.Id));
   for(int Family=0;Family<(L.Slot==5?1:3);++Family){
    Workshop Forge;
    Forge.Family=Family;Forge.Rarity=3;
    Gear G=Forge.MakeGear(L.Slot,4,L.Style<0?3:L.Style);
    Check(G.Legend()==&L&&G.Relic==L.Id&&G.Title()==L.Name&&*L.Short&&*L.Perk,TEXT("forge and display"));
    G.Sigil=5;G.Affix=3;G.Power+=27;
    Check(G.Title()==L.Name,TEXT("inscription keeps identity"));
    G.Quality=2;
    Check(!G.Legend(),TEXT("inactive below legendary"));
   }
  }
  Check(Labels.Num()==12&&Seen.Num()==12,TEXT("unique names and IDs"));
  FRandomStream Dice(582335);Seen.Reset();
  for(int I=0;I<2000;++I){
   auto G=Gear::Roll(58,true,I%15,I%7,Dice);
   if(G.Quality==3&&G.Legend())Seen.Add(int(G.Relic));
  }
  Check(Seen.Num()==12&&!Seen.Contains(0),TEXT("reachable pool"));
  {
   TGuardValue<int> RoundTripFrame(Frame,1290);
   TGuardValue<Hero> Clean(Sheet,Hero());
   Sheet.Items.Reset();Sheet.Kit[5]=Item(4);Sheet.HearthCD=48.f;
   for(int I=0;I<98;++I)Sheet.Items.Add(Item(I%7));
   Sheet.Bones=100;
   Save(false);Sheet=Hero();Save(true);
   Check(Sheet.PackUsed()==100&&Sheet.Bones==100&&Sheet.Wears(LegendId::Stormstring)&&
    Sheet.HearthCD==48.f&&Sheet.Items.Num()==98&&Sheet.Items.Last().Relic==LegendId::Ferryman,TEXT("mixed save"));
  }
  TrialBuild(4,2);Sandbox.Freeze=true;LoadKeys(true);Video.LootNames=2;
  Move(0,-5.8f,0);ToastTime=0;Zoom=425;Pitch=-16;
  Sheet.Items.Reset();Sheet.Kit[5]=Item(2);Sync();
  const V Here=Units[0].Feet()+Front*135;
  Sheet.Items.SetNum(99);
  Sheet.Cargo[1]=2;Check(Sheet.Fits({{1,-2},{8,1}}),TEXT("spent stack frees one slot"));
  Sheet.Cargo[1]=3;Check(!Sheet.Fits({{1,-2},{8,1}}),TEXT("reject overflow after partial exchange"));
  Sheet.Cargo[1]=0;Sheet.Bones=98;
  DropSupply(13,5,Here);
  Use();
  Check(Sheet.Bones==99&&Loot.Num()==1&&Loot.Last().Quantity==4,TEXT("partial stack at capacity"));
  Use();Check(Sheet.PackUsed()==100&&Loot.Num()==1&&Sheet.Bones==99,TEXT("overflow retained"));
  Sheet.Items.Pop();Use();
  Check(Sheet.Bones==103&&Loot.IsEmpty()&&Sheet.PackUsed()==100,TEXT("new stack at 99"));
  Sheet.Items.Reset();Sheet.Bones=0;
  for(int I=0;I<14;I++){
   DropSupply(I,3,Here);Check(Loot.Last().Orb&&Loot.Last().Orb->GetStaticMesh(),TEXT("material mesh"));
  }
  DropGear(65,Here,false);Loot.Last().Item=Item(4);DressDrop(Loot.Last());
  DropGear(3,Here,false);Loot.Last().Item.Quality=0;Loot.Last().Item.Relic=LegendId::None;DressDrop(Loot.Last());
  const float Was=Zoom;
  DispatchKey(EKeys::MouseScrollDown,43);
  Check(Zoom==Was&&PickupIndex()==14,TEXT("wheel selects without zoom"));
  DispatchKey(EKeys::MouseScrollUp,42);
  Check(Zoom==Was&&PickupIndex()==15,TEXT("reverse wheel"));
  PackButton(9600);PackButton(9601);
  Check(PickupIndex()==14&&Loot.Num()==16,TEXT("filter leaves meshes"));
  Use();Check(Sheet.Items.Num()==1&&Sheet.Items.Last().Relic==LegendId::Stormstring&&PickupIndex()<0,TEXT("take exact highlighted gear"));
  PackButton(9602);
  Held.Add(EKeys::E);Use();HoldPickup(.50f);Held.Reset();
  Check(Loot.IsEmpty()&&Sheet.Items.Num()==2&&Sheet.Bones==3&&Sheet.PackUsed()==16,TEXT("gather all"));
  DispatchKey(EKeys::MouseScrollDown,43);Check(Zoom>Was,TEXT("zoom restored"));
  Sheet.Items.Reset();
  for(int I=0;I<7;I++)Sheet.Items.Add(Item(I));
  for(int I=0;I<5;I++){Workshop F;F.Level=43;F.Family=1;F.Rarity=3;Sheet.Items.Add(F.MakeGear(I,3,2));}
  Sheet.Bones=197;
  DropSupply(13,4,Here+Right*75);DropSupply(2,2,Here+Right*9);DropSupply(0,3,Here-Right*64);
  DropGear(67,Here+Right*144,true);Loot.Last().Item=Item(0);DressDrop(Loot.Last());
  Units[0].HP*=.69f;Mana=67;ToastTime=0;
 }
 if(Frame==29)DispatchKey(EKeys::MouseScrollDown,43);
 if(Frame==35){
  BindKey(29,EKeys::J,1);BindKey(30,EKeys::O,1);
  Check(BarKeys[29]==EKeys::J&&BarKeys[30]==EKeys::O&&KeyMods[29]==1&&KeyMods[30]==1,TEXT("potion chords"));
  Input(EKeys::LeftShift,IE_Pressed,1);
  for(FKey K:{EKeys::J,EKeys::O}){Input(K,IE_Pressed,1);Input(K,IE_Released,0);}
  Input(EKeys::LeftShift,IE_Released,0);
  Check(Units[0].HP==Units[0].Max&&Mana==100&&FlaskAt[0]==Time&&FlaskAt[1]==Time,TEXT("potion activation feedback"));
  LoadKeys(true);
 }
 if(Frame==38){Cursor=FVector2D::ZeroVector;SetPage(Bag);Button(200);}
 if(Frame==52){Button(225);Check(Selected==25,TEXT("materials cell"));}
 if(Frame==62){
  while(Sheet.Items.Num()<53)Sheet.Items.Add(Item(1));
  Button(9604);Button(202);Button(250);
  Check(Sheet.Wears(LegendId::Breakwater)&&Selected==52,TEXT("second page equip"));
  Button(9603);Button(201);
 }
 if(Frame==72){SetPage(Lab);Button(1502);Button(1563);Button(1555);}
 if(Frame>=84&&Frame<154&&(Frame-84)%10==0){
  const int Style=(Frame-84)/10;
  Sheet.Kit[5]=Item(Style);Sync();Selected=Style;SetPage(Bag);
 }
 if(Frame==26||Frame==34||Frame==48||Frame==58||Frame==69||Frame==81||(Frame>=90&&Frame<154&&Frame%10==0)){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Legend-%03d.png"),Frame)),false,false);
 }
 if(Frame==157){
  SetPage(Play);
  const int BeforeDeath=Loot.Num();
  Units[0].Start(Fall,1);Units[0].Clock=2.5f;
  GameTick(.01f);
  Check(BeforeDeath>0&&Loot.Num()==BeforeDeath&&IsValid(Loot[0].Orb),TEXT("death leaves loot in place"));
  Check(ArmorProof(),TEXT("armor gameplay"));
  ROAD_LOG(Display,TEXT("ROAD legend complete failures=%d"),Errors);
  FPlatformMisc::RequestExit(false);
 }
 return;
}
