{
 const int CompassTarget=GuildCourse>=0?GuildCourse:GuildTrack;
 if(Stations.IsValidIndex(CompassTarget)){
  const auto Origin=Stations[CompassTarget].Pos;
  if(V::Dist(Origin,P.Feet())<5800){
   Arc(Origin+Up*14,109,Time*52,360,Ink("ffdc80"),.31,13);
   for(int J=0;J<3;J++){
    V Peak=Origin+Up*(261+26*S(Time*3)-J*24);
    V SideAim=((Eye-Origin)^Up).GetSafeNormal();
    for(float DirSign:{-1.f,1.f})Stroke(Peak,Peak+Up*22+SideAim*30*DirSign,3,Ink("ffda80"),.49);
   }
  }
 }
 // A planted regional crop appears as swaying sprigs. Ripe flowers catch the light.
 if(Video.Effects>0&&!AtSea&&!Flying){
  const int BedIndex=GuildStation(8);
  if(Stations.IsValidIndex(BedIndex)&&V::DistSquared(Stations[BedIndex].Pos,Eye)<1800.*1800.){
   const int District=GuildDistrict();
   if(Sheet.Harvest[District]){
    const auto Mint=Ink("66e68b"),Honey=Ink("ffd46a");
    const bool Ripe=!Sheet.Garden[District];
    const float Growth=1.f-.74f*Sat(Sheet.Garden[District]/90.f);
    for(int I=0;I<7;I++){
     V RootPos=Stations[BedIndex].Pos+Dir(I*137)*(19+I*6)+Up*24;
     V Crown=RootPos+Up*((44+10*S(I*7))*Growth)+Front*(4*S(Time*2+I));
     Stroke(RootPos,Crown,3,Mint,.38);
     for(int Side:{-1,1}){
      V LeafEnd=Dir(I*45)*(Side*14*Growth);
      Stroke(Crown-Up*11,Crown+LeafEnd,6*Growth,Mint,.38);
     }
     if(Ripe)Star(Crown+Up*4,8+2*S(Time*3+I),Honey,.68);
    }
   }
  }
 }
 if(Sheet.Patron&&!AtSea&&!Flying&&!P.Dead()){
  constexpr const char* PrayerLight[]={"","ffac51","4ed4ff","82ffba"};
  const auto Vow=Ink(PrayerLight[Sheet.Patron]);
  for(int J=0;J<7;J++){
   float Phase=FMath::Frac(Time*.4f+J*.328f);
   V Glint=P.Feet()+Up*(18+Phase*143)+Dir(-Time*48+J*137)*(58+13*S(Phase*PI));
   Star(Glint,7,Vow,.39*S(PI*Phase));
  }
 }
}
