// Save slots 2, 7, 10 and 11 are retired. Fold legacy training into related disciplines.
 int Patron=0, Faith=60, TrackedTrade=0, Garden[7]={}, Harvest[7]={};
 uint64 Picked[4]={};
 bool GuildArchive(FArchive& R,int Version){
  if(Version>=5){
   R<<Patron<<Faith<<TrackedTrade;
   R.Serialize(Picked,sizeof Picked);R.Serialize(Garden,sizeof Garden);R.Serialize(Harvest,sizeof Harvest);
   if(Patron<0||Patron>3||Faith<0||Faith>100||TrackedTrade<0||TrackedTrade>=18)return false;
   for(int I=0;I<7;++I)if(Garden[I]<0||Garden[I]>3600||Harvest[I]<0||Harvest[I]>99)return false;
  }else if(R.IsLoading()){
   Trades[3]+=Trades[2];Trades[6]+=Trades[7]+Trades[10];Trades[17]+=Trades[11];
   Trades[2]=Trades[7]=Trades[10]=Trades[11]=0;
  }
  return true;
 }
