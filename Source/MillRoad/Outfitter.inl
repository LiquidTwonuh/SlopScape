if(Menu==Market&&Sites.IsValidIndex(TradeSite)){
  auto& Place=Sites[TradeSite];
  Panel(L,T,1144,706,true);
  if(Shop>0){
   Label(Place.Name,L+60,T+45,16,Gold,0,true);
   Label(StoreNames[Shop],L+60,T+90,35,Ivory,0,true);
   Label(N(Sheet.Coins)+TEXT(" silver"),L+1080,T+83,22,Gold,2,true);
   Line(L+60,T+127,L+1084,T+127,Bronze);
   int OfferY=163;
   auto Offer=[&](int Code,const FString& Title,const FString& Cost){
    Box(L+62,T+OfferY,714,67,Fade(Deep,.78));Label(Title,L+85,T+OfferY+34,18,Ivory,0,true);
    Btn(1300+Code,Cost,L+456,T+OfferY+8,301,51);OfferY+=78;
   };
   if(Shop==1){
    Offer(5,TEXT("Smelt an ingot"),TEXT("2 ore"));
    Offer(33,TEXT("Temper equipped weapon"),TEXT("1 ingot + 2 coal"));
    Offer(32,TEXT("Rare weapon for your style"),N(42*(1+Place.Tier))+TEXT(" silver"));
    Offer(52,TEXT("Coal   ×2"),TEXT("5 silver"));
    Btn(9699,TEXT("Forge equipment    /    Weapons and armor"),L+62,T+OfferY,714,58,true,18);
   }else if(Shop==2){
    Offer(50,TEXT("Timber   ×3"),TEXT("6 silver"));Offer(51,TEXT("Ore   ×2"),TEXT("9 silver"));
    Offer(52,TEXT("Coal   ×2"),TEXT("5 silver"));Offer(53,TEXT("Herbs   ×2"),TEXT("4 silver"));Offer(54,TEXT("Trail meal"),TEXT("6 silver"));
   }else if(Shop==3){
    Offer(30,TEXT("Rest and replenish"),TEXT("Rest for free"));Offer(3,TEXT("Cook two meals"),TEXT("1 fish"));Offer(54,TEXT("Trail meal"),TEXT("6 silver"));
   }else if(Shop==4){
    Offer(55,TEXT("Life flask"),TEXT("8 silver"));Offer(56,TEXT("Mana vial"),TEXT("8 silver"));Offer(9,TEXT("Brew mana vial"),TEXT("2 herbs"));Offer(16,TEXT("Restore life flask"),TEXT("1 relic"));
   }else{
    int Stage=Sheet.Skiff;
    if(Stage<3)Offer(31,FString(TEXT("Build "))+Hulls[Stage+1],N(6+Stage*3)+TEXT(" logs + ")+N(2*Stage)+TEXT(" ingots + ")+N(Stage)+TEXT(" cord"));
    Label(Stage<3?N(25*(Stage+1))+TEXT(" silver required with supplies"):FString(TEXT("Corsair ready")),L+77,T+OfferY+35,18,Gold);
   }
   Line(L+803,T+153,L+803,T+571,Bronze);
   Label(TEXT("Supplies"),L+838,T+182,22,Gold,0,true);
   for(int J=0;J<10;J++){Label(Goods[J],L+838,T+229+J*32,17,Dim);Label(N(Sheet.Cargo[J]),L+1076,T+229+J*32,17,Ivory,2,true);}
   Line(L+60,T+572,L+1084,T+572,Bronze);
   Label(Invoice,L+65,T+632,17,Leaf,0,true,540);
   Btn(1345,TEXT("Town exchange"),L+619,T+603,227,55);
   Btn(1,TEXT("Leave    Esc"),L+875,T+603,207,55);
   return;
  }
  Label(TEXT("F I E L D    /    E X C H A N G E"),L+60,T+45,14,Gold,0,true);
  Label(Place.Name,L+60,T+87,34,Ivory,0,true);
  Label(N(Sheet.Coins)+TEXT(" silver    ·    ")+Tiers[Place.Tier],L+1082,T+78,20,Gold,2,true);
  const TCHAR* Sections[]={TEXT("Provisioner"),TEXT("Workshop"),TEXT("Field journals"),TEXT("Outfitter")};
  for(int I=0;I<4;++I)Btn(1340+I,Sections[I],L+57+I*258,T+133,248,44,MerchPage==I);
  const int Order[][5]={{1,4,0,8,3},{5,6,9,12,16},{13,14,15,17,-1}};
  if(MerchPage<3){
   for(int J=0;J<5;++J){
    int Id=Order[MerchPage][J];if(Id<0)continue;
    const auto& Job=Tasks[Id];
    float B=T+199+J*60;
    const bool Passive=Job.Input<0&&Job.Output<0;
    Box(L+58,B,715,55,Fade(Deep,.74));
    Label(Job.Name,L+75,B+18,18,Ivory,0,true);
    Label(TEXT("Lv ")+N(TradeLevel(Sheet.Trades[Id]))+TEXT("     /     ")+N(Sheet.Trades[Id])+TEXT(" XP"),L+76,B+39,13,Gold);
    const bool Supply=Job.Input<0&&Job.Output>=0;
    Label(Supply?FString::Printf(TEXT("%s   × %d"),Goods[Job.Output],Job.Amount):FString(Job.Result),L+295,B+27,16,Dim);
    FString Cost=Job.Input<0?N(Id==1?6:Id==4?9:Id==0?7:4)+TEXT(" silver"):N(Job.Cost)+TEXT(" ")+MaterialName(Job.Input,Job.Cost);
    if(Passive)Label(TEXT("In world"),L+689,B+27,15,Leaf,1);
    else Btn(1300+Id,Cost,L+602,B+7,159,40,false,15);
   }
   if(MerchPage==1){
    Btn(9699,TEXT("Forge equipment"),L+58,T+505,346,51,true,17);
    Btn(861,KeyText(37)+TEXT("    /    All trades"),L+416,T+505,356,51,false,16);
   }else Btn(861,KeyText(37)+TEXT("     /     View all trades, recipes and prayers"),L+58,T+505,714,51,false,16);
  }else{
   Label(TEXT("Shipyard"),L+70,T+238,25,Gold,0,true);
   int Hull=Sheet.Skiff;
   Label(FString(TEXT("Current hull    /    "))+Hulls[Hull],L+70,T+277,17,Ivory);
   if(Hull<3){
    Label(FString::Printf(TEXT("%d logs   ·   %d ingots   ·   %d cord   ·   %d silver"),6+3*Hull,2*Hull,Hull,25*(Hull+1)),L+70,T+316,17,Dim);
    Btn(1331,FString(TEXT("Build "))+Hulls[Hull+1],L+536,T+267,219,54,true);
   }
   Line(L+65,T+348,L+759,T+348,Bronze);
   Btn(1332,TEXT("Rare weapon    /    ")+N((1+Place.Tier)*42)+TEXT(" silver"),L+67,T+381,332,57);
   Btn(1333,TEXT("Temper     /     1 ingot + 2 coal"),L+416,T+381,339,57);
   if(Place.Kind!=5)Btn(1330,TEXT("Rest and replenish flasks"),L+67,T+462,332,56);
   Label(TEXT("Walk into the sea to launch your boat."),L+418,T+490,15,Dim);
  }
  Line(L+798,T+200,L+798,T+556,Bronze);
  Label(TEXT("Supplies"),L+831,T+218,23,Gold,0,true);
  for(int I=0;I<10;++I){
   Label(Goods[I],L+832,T+261+I*31,17,Dim);
   Label(N(Sheet.Cargo[I]),L+1071,T+261+I*31,17,Ivory,2,true);
  }
  Line(L+60,T+584,L+1082,T+584,Bronze);
  if(Invoice.IsEmpty()){
   Label(Contracts[Place.Tier],L+61,T+617,20,Ivory,0,true);
   const bool Paid=Sheet.Marks&(512<<Place.Tier),Cleared=Sheet.Marks&(4<<Place.Tier);
   Label(Paid?FString(TEXT("Reward collected")):FString(Cleared?TEXT("Claim your legendary weapon and talent point"):TEXT("Hunt    /    "))+(!Cleared?Lords[Place.Tier]:TEXT("")),L+61,T+651,16,Leaf);
   if(!Paid)Btn(1334,Cleared?TEXT("Claim reward"):TEXT("Track hunt"),L+647,T+611,203,52,true);
  }else Label(Invoice,L+61,T+636,18,Leaf,0,true,812);
  Btn(1,TEXT("Leave    Esc"),L+891,T+611,190,52);
  return;
 }
