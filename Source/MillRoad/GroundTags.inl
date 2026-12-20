  FBox2D PileExclusion(ForceInit);
  {
   GroundPile Pile(*this);
   // While approaching, preview the nearest visible cluster. Only the
   // wheel's actual candidates get the gold pickup frame and count.
   if(Video.LootNames){
    double Nearest=DBL_MAX;
    int Preview=-1;
    for(int J=Loot.Num()-1;J>=0;--J){
     const auto& D=Loot[J];
     if(!PassesFilter(D))continue;
     const double Distance=V::DistSquared(P.Feet(),D.At);
     const bool Valuable=!D.Material()&&D.Item.Quality>=2;
     const double Limit=Valuable?4100.:Video.LootNames==1?427.:975.;
     if(Distance>Limit*Limit||(Pile.Selected&&Distance<=975.*975.))continue;
     const V Anchor=D.At+Up*76;
     FVector2D Pt;
     if(!Project(Anchor,Pt)||Pt.X<0||Pt.X>SX||Pt.Y<0||Pt.Y>SY)continue;
     if(Distance>975.*975.){
      if(Visible(Host->Eye->GetActorLocation(),Anchor))Gem(Pt.X,Pt.Y,7,Ink(Palette[D.Item.Quality]),2);
     }else if(Distance<Nearest&&Visible(Host->Eye->GetActorLocation(),Anchor)){
      Nearest=Distance;Preview=J;
     }
    }
    if(Preview>=0){
     Pile.Rows.Add(Preview);
     for(int J=Loot.Num()-1;J>=0&&Pile.Rows.Num()<Pile.Limit;--J){
      const auto& D=Loot[J];
      if(J==Preview||!PassesFilter(D)||V::DistSquared(D.At,Loot[Preview].At)>240.*240.)continue;
      const double Limit=Video.LootNames==1&&(D.Material()||D.Item.Quality<2)?427.:975.;
      if(V::DistSquared(P.Feet(),D.At)<=Limit*Limit&&Visible(Host->Eye->GetActorLocation(),D.At+Up*76))Pile.Rows.Add(J);
     }
    }
   }
   if(!Pile.Rows.IsEmpty()){
    const float Wd=Pile.Width,Ht=Pile.Height();
    const float LeftEdge=M+137,RightEdge=LeftEdge+Wd;
    const float TopEdge=FMath::Min(VCenter+94,SY-193-Ht);
    const float DetailX=LeftEdge+51;
    PileExclusion=FBox2D(FVector2D(LeftEdge-83,TopEdge-13),FVector2D(RightEdge+83,TopEdge+Ht+61));
    const Col PileEdge=Pile.Selected?Gold:Bronze;
    Box(LeftEdge-3,TopEdge-3,Wd+6,Ht+6,Fade(Deep,.8f));
    Box(LeftEdge,TopEdge,Wd,Ht,Fade(Deep,.85f));
    for(int RowId=0;RowId<Pile.Rows.Num();++RowId){
     const auto& D=Loot[Pile.Rows[RowId]];const auto& Item=D.Item;
     const Col Tone=D.Material()?Ink(FieldGuide[SupplyTrade(D.Supply)].Color):Ink(Palette[Item.Quality]);
     const FString Name=D.Material()?FString(SupplyName(D.Supply,D.Quantity))+TEXT("  ×")+N(D.Quantity):Item.Title();
     if(RowId>0){
      const float CenterY=TopEdge+Pile.MainHeight+(RowId-.5f)*Pile.RowHeight;
      if(RowId>1)Line(LeftEdge+7,CenterY-Pile.RowHeight*.5f,RightEdge-7,CenterY-Pile.RowHeight*.5f,Fade(Dim,.24f));
      if(D.Material())SupplyArt(D.Supply,LeftEdge+18,CenterY,10,Tone);
      else ItemArt(Item,LeftEdge+18,CenterY,10,Tone);
      Label(Name,LeftEdge+36,CenterY,15,Tone,0,true,Wd-(D.Material()?46:90));
      if(!D.Material())Label(TEXT("Lv ")+N(Item.Level),RightEdge-9,CenterY,13,Dim,2,true,43);
      continue;
     }
     const float Mid=TopEdge+Pile.MainHeight*.5f;
     Box(LeftEdge-1,TopEdge-1,Wd+2,Pile.MainHeight+2,PileEdge);
     Box(LeftEdge+1,TopEdge+1,Wd-2,Pile.MainHeight-2,Ink(Pile.Selected?"2f231b":"191c22"));
     Line(LeftEdge+3,TopEdge+2,LeftEdge+3,TopEdge+Pile.MainHeight-2,Tone,3);
     if(D.Material())SupplyArt(D.Supply,LeftEdge+27,Mid,19,Tone);
     else ItemArt(Item,LeftEdge+27,Mid,19,Tone);
     const FString Key=Pile.Selected?FitKey(KeyText(10),54,14):FString();
     const float KeySpace=Pile.Selected?10.f+TextMetrics->Measure(Key,Typeface(14,true)).X/K:0.f;
     const float Space=Wd-62;
     FString Info;
     bool Full=false;
     float BaseY=Mid+16;
     if(D.Material()){
      Label(Name,DetailX,Mid-10,17,Tone,0,true,Space);
      Info=FString(Tasks[SupplyTrade(D.Supply)].Name)+TEXT("   /   Material");
      Full=!Sheet.CanCarry(D.Supply);BaseY=Mid+11;
     }else{
      if(const auto* Power=Item.Legend()){
       Label(Power->Name,DetailX,Mid-16,16,Tone,0,true,Space-74);
       Label(Item.TypeName(),RightEdge-9,Mid-16,13,Dim,2,false,68);
       const float MarkSpace=Item.Sigil?FMath::Min(85.f,Space*.4f):0.f;
       Label(Power->Short,DetailX,Mid,14,Ivory,0,true,Space-MarkSpace);
       if(Item.Sigil)Label(RuneNames[Item.Sigil],RightEdge-9,Mid,13,Gold,2,false,MarkSpace-6);
      }else GearTitle(Item,DetailX,Mid-8,Space,16,16,Tone);
      Info=FString(Grades[Item.Quality])+TEXT("  ·  Lv ")+N(Item.Level);
      if(Item.Affix){
       constexpr const TCHAR* Short[]={TEXT(""),TEXT("crit"),TEXT("CDR"),TEXT("speed"),TEXT("leech")};
       Info+=FString::Printf(TEXT("  ·  +%.1f%% %s"),1.4*(1+Item.Quality),Short[Item.Affix]);
      }
      Full=Sheet.PackUsed()>=Hero::PackSize;
     }
     Label(Full?FString(TEXT("Pack full")):Info,DetailX,BaseY,14,Full?Ink("ff9576"):Dim,0,false,Space-KeySpace);
     if(Pile.Selected)Label(Key,RightEdge-9,BaseY,14,Gold,2,true,54);
    }
    if(Pile.HasFooter()){
     Box(LeftEdge,TopEdge+Ht-24,Wd,24,Ink("473420"));
     Label(FString::Printf(TEXT("Wheel  %d / %d"),Pile.Ordinal+1,Pile.Count),LeftEdge+9,TopEdge+Ht-12,14,Gold,0,true,Wd*.4f);
     Label(FString(TEXT("Hold "))+KeyText(10)+TEXT("   Gather all"),RightEdge-9,TopEdge+Ht-12,14,Ivory,2,true,Wd*.6f-22);
    }
   }
  }
