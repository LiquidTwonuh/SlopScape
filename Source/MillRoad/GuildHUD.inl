{
 const int Watch=TradeExists(Sheet.TrackedTrade)?Sheet.TrackedTrade:0;
 const int Experience=Sheet.Trades[Watch];
 const auto AccentColor=Ink(FieldGuide[Watch].Color);
 float Top=AtSea||P.Dead()?114.f:143.f;
 if(!AtSea&&!P.Dead()&&Style==5)for(const auto& Seal:Storms)if(Seal.Seal)Top+=27;
 const bool ShowTrade=Video.TradePanel==2||(Video.TradePanel&&(Working>=0||GuildPin>=0||GuildFlash>0||Sheet.Patron));
 if(ShowTrade){
 Box(27,Top,252,77,Fade(Deep,.8));
 Line(27,Top,27,Top+77,AccentColor,2);
 for(int Cell=0;Cell<int(UE_ARRAY_COUNT(Disciplines));Cell++)
  if(Disciplines[Cell]==Watch)TradeIcon(Cell,39,Top+4,21,AccentColor);
 Label(KeyText(37)+TEXT("   TRADES"),68,Top+15,13,Gold,0,true);
 Label(FString(Tasks[Watch].Name)+TEXT("    ")+N(TradeLevel(Experience)),267,Top+15,15,AccentColor,2,true);
 Meter(38,Top+28,230,8,TradeProgress(Experience),GuildFlash>.96f?Ivory:AccentColor);
 const auto PrayerColor=Ink(VowColor[Sheet.Patron]);
 Label(Sheet.Patron?KeyText(11+Sheet.Patron)+TEXT("   ")+Blessings[Sheet.Patron]:FString(Blessings[0]),39,Top+51,14,Sheet.Patron?PrayerColor:Dim,0,true);
 Label(N(Sheet.Faith)+TEXT("  faith"),266,Top+51,13,PrayerColor,2);
 Meter(38,Top+63,230,7,Sheet.Faith/100.f,PrayerColor);
 }
 float OffsetY=Top+(ShowTrade?81:0);
 int DestinationId=GuildCourse>=0?GuildCourse:GuildTrack;
 if((Video.Objectives||GuildCourse>=0)&&Stations.IsValidIndex(DestinationId)){
  const auto& Work=Stations[DestinationId];
  V Delta=Work.Pos-P.Feet();
  V Bearing=Dir(Delta.Rotation().Yaw-Yaw);
  V SideBearing=Dir(Delta.Rotation().Yaw-Yaw+90);
  Box(27,OffsetY,252,34,Fade(Deep,.83));
  const auto Tone=GuildCourse>=0?Gold:AccentColor;
  Line(48-10*Bearing.Y,OffsetY+17+10*Bearing.X,48+10*Bearing.Y,OffsetY+17-10*Bearing.X,Tone,2);
  for(int J:{-1,1})Line(48+J*6*SideBearing.Y,OffsetY+17-J*6*SideBearing.X,48+10*Bearing.Y,OffsetY+17-10*Bearing.X,Tone,2);
  Label(Tasks[Work.Job].Name,68,OffsetY+17,14,Ivory,0,true);
  FString Left=GuildCourse>=0?N(FMath::CeilToInt(GuildRace))+TEXT("s  /  "):FString();
  Label(Left+N(int(Delta.Size()/100))+TEXT(" m"),266,OffsetY+17,14,Tone,2,true);
  OffsetY+=37;
 }
 if(GuildMeal>0||GuildTonic>0){
  FString Meal=GuildMeal>0?FString(TEXT("Fed   "))+N(FMath::CeilToInt(GuildMeal))+TEXT("s    "):FString();
  if(GuildTonic>0)Meal+=TEXT("Storm   ")+N(FMath::CeilToInt(GuildTonic))+TEXT("s");
  Box(27,OffsetY,252,27,Fade(Deep,.8));Label(Meal,39,OffsetY+14,14,Leaf);
 }
}
