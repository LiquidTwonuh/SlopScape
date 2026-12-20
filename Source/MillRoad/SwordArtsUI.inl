// A weapon can cover three positions. The underlying loadout always
// belongs to the weapon family, even when the player changes its order.
const bool Frost=SwordPanel==2;
const bool InHand=Frost?Sheet.FrostBlade():Sheet.AshBlade();
const auto Metal=SwordHue(Frost);
Gear Blade;
Blade.Slot=5;Blade.Quality=3;Blade.Relic=Frost?LegendId::Frostborn:LegendId::Assbringer;
ItemArt(Blade,A0+53,BookY+157,39,Metal);
Label(InHand?TEXT("LEGENDARY ARTS    /    EQUIPPED"):TEXT("LEGENDARY ARTS    /    PREVIEW"),
      A0+112,BookY+128,14,Metal,0,true);
Label(Frost?TEXT("Frostborn"):TEXT("Assbringer"),A0+111,BookY+158,30,Ivory,0,true);
Label(InHand?TEXT("Turn off an art to restore the skill beneath it."):TEXT("Equip this sword to change its arts."),
      A0+112,BookY+190,16,Dim);
Label(TEXT("GREATSWORD LOADOUT"),A0+1036,BookY+133,13,Gold,2,true);
Label(TEXT("Your regular skills stay saved beneath these arts."),A0+1036,BookY+163,15,Dim,2,false,391);
Line(A0,BookY+213,A0+1052,BookY+213,Rule);
for(int I=0;I<3;++I){
 const int Slot=SwordSlot(I);
 const auto& Art=SwordArt(Frost,I);
 const bool On=Sheet.SwordEnabled(Frost,I);
 const float B=BookY+228+I*138;
 const Col Hue=On?Metal:Dim;
 Box(A0,B,1052,124,Fade(Deep,.82f));
 Box(A0,B,1052,124,Fade(Metal,On?.061f:.012f));
 Box(A0,B,3,124,On?Metal:Rule);
 SwordTile(Frost,I,A0+24,B+17,86);
 Box(A0+18,B+85,98,28,Deep);
 Line(A0+18,B+85,A0+116,B+85,Hue);
 Label(KeyText(Slot),A0+67,B+99,16,Hue,1,true,91);
 Label(Art.Name,A0+140,B+26,23,Ivory,0,true,382);
 Label(FString::Printf(TEXT("%d MP    /    %.1f s %scooldown"),Art.Cost,InHand?SwordCooldown(Art):Art.Delay,
       InHand?TEXT(""):TEXT("base ")),A0+792,B+26,15,Hue,2,true,244);
 Label(Art.Effect,A0+140,B+61,16,Ivory,0,false,652);
 const int Ordinary=View.Action(Slot);
 Tile(0,Ordinary,A0+140,B+82,25);
 Label(FString(On?TEXT("Replaces   "):TEXT("Regular skill   "))+ArtName(0,Ordinary),A0+176,B+94,15,Dim,0,false,599);
 Line(A0+815,B+15,A0+815,B+109,Rule);
 Label(On?TEXT("LEGENDARY"):TEXT("REGULAR"),A0+934,B+33,14,Hue,1,true);
 if(InHand)Btn(9833+I,On?TEXT("Use regular skill"):TEXT("Use legendary art"),A0+838,B+56,192,44,false,16);
 else Label(TEXT("Equip to change"),A0+934,B+76,15,Dim,1);
}
Line(A0,BookY+650,A0+1052,BookY+650,Rule);
Label(KeyFeedback.IsEmpty()?TEXT("These arts use your current key bindings."):KeyFeedback,
      A0+13,BookY+687,16,KeyFeedback.IsEmpty()?Dim:Leaf,0,false,783);
Btn(531,TEXT("Key bindings"),A0+838,BookY+665,192,43,false,16);
