// The boat is chartered. It never replaces a player's hull, awards sailing
// experience or grants travel rights to other map markers.
int FRoadGame::HuntIsland(bool Ash)const{
 return Sites.IndexOfByPredicate([Ash](const Site& S){return S.Kind==7&&S.Tier==(Ash?5:6);});
}
bool FRoadGame::HuntVisible(bool Ash)const{
 // Only temporary characters can preview the two leads before discovery.
 if(Trial)return true;
 return Ash?((Sheet.Marks&Hero::AshAccepted)!=0||NearAshMaster()):(Sheet.Marks&(4<<6))!=0;
}
void FRoadGame::VisitHuntGiver(bool Ash){
 if(!Trial||JournalHunt!=int(Ash)||(!Ash&&!(Sheet.Marks&(4<<6)))||Units.IsEmpty()||Units[0].Dead())return;
 const auto& Person=Ash?AshMaster:ReefMaster;
 const int Anchor=Sites.IndexOfByPredicate([Ash](const Site& S){return S.Tier==(Ash?5:6)&&S.Kind==(Ash?5:0);});
 if(!Person.Body||Anchor<0)return;
 SetPage(Play);Travel(Anchor);
 const V Place=Ash?AshApproach():LastMasterApproach();
 auto& P=Units[0];
 P.Body->GetCharacterMovement()->StopMovementImmediately();
 P.Body->SetActorLocation(Place+Up*(P.Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);
 P.Yaw=Yaw=(Person.Home-Place).Rotation().Yaw;Pitch=-10;Snap=true;LastMasterTick(0);
}
void FRoadGame::PinHunt(bool Ash){
 if(!(Sheet.Marks&(Ash?Hero::AshAccepted:4<<6)))return;
 if(TrackReef()&&AshTracked()==Ash){Sheet.Marks&=~Hero::ReefPinned;return;}
 Story::Unpin(*this);Sheet.Ledger[QTrack]=0;
 Sheet.Marks=(Sheet.Marks&~Hero::AshPin)|Hero::ReefPinned|(Ash?Hero::AshPin:0);
}
static int DragonSite(const FRoadGame& G){
 if(G.AtSea||G.Flying||G.CampActive()||G.Units.IsEmpty()||G.Units[0].Dead())return -1;
 for(bool Ash:{false,true}){
  if(!FHiddenHunt(G.Sheet,Ash).Taken)continue;
  const int I=G.HuntIsland(Ash);
  if(I>=0&&V::DistSquared(G.Sites[I].At,G.Units[0].Feet())<=800.*800.)return I;
 }
 return -1;
}
FString FRoadGame::ReefGoal()const{
 const bool Ash=AshTracked();
 const FHiddenHunt Hunt(Sheet,Ash);
 if(Hunt.Closed)return Ash?TEXT("Complete    /    Assbringer"):TEXT("Complete    /    Sloppy Toppy");
 if(!Hunt.Taken)return TEXT("Find Hester at the Cinder Throne");
 if(Passage)return TEXT("Sail to ")+Sites[Passage-1].Name;
 const int I=HuntIsland(Ash);
 if(I>=0&&V::DistSquared(Sites[I].At,Units[0].Feet())<2100.*2100.){
  if(Hunt.Given)return Ash?TEXT("Take the boat back to Garran"):TEXT("Take the boat back to Hester");
  if(Hunt.Won)return TEXT("Free a slot and collect the weapon");
  return Ash?TEXT("Ring the bell and slay Silex"):TEXT("Strike the glass and slay Vesperax");
 }
 if(Hunt.Given)return Ash?TEXT("Return to Garran in Ringing Hollow"):TEXT("Return to Hester at the waystone");
 return Ash?TEXT("Ask Garran for passage to Mirror Atoll"):TEXT("Ask Hester for passage to Furnace Reef");
}
V FRoadGame::HuntDestination()const{
 const bool Ash=AshTracked();
 const int I=HuntIsland(Ash);
 if(I>=0&&(Passage==I+1||V::DistSquared(Sites[I].At,Units[0].Feet())<2100.*2100.))return Sites[I].At;
 return Ash?AshApproach():LastMasterApproach();
}
void FRoadGame::AcceptHunt(bool Ash){
 if(!(Ash?NearAshMaster():NearLastMaster())||FHiddenHunt(Sheet,Ash).Taken)return;
 Sheet.Marks|=Ash?Hero::AshAccepted:Hero::ReefChart;
 if(!TrackReef()||AshTracked()!=Ash)PinHunt(Ash);
 Sound(TEXT("bell"));Save(false);
 Notice(Ash?TEXT("Accepted    /    Heart of Adamant"):TEXT("Accepted    /    One Last Hunt"),
        KeyText(10)+TEXT("    Speak again to take passage"),5);
}
void FRoadGame::CloseHunt(bool Ash){
 const FHiddenHunt Hunt(Sheet,Ash);
 if(!(Ash?NearAshMaster():NearLastMaster())||!Hunt.Given||Hunt.Closed)return;
 Sheet.Marks|=Ash?Hero::AshClosed:Hero::ReefClosed;
 if(TrackReef()&&AshTracked()==Ash)Sheet.Marks&=~Hero::ReefPinned;
 Save(false);Sound(TEXT("bell"));
 Notice(Ash?TEXT("Heart of Adamant"):TEXT("One Last Hunt"),TEXT("Quest complete"),4);
}
void FRoadGame::BoardHunt(bool Ash){
 const int Index=HuntIsland(Ash);
 if(Index<0||Passage||!(Ash?NearAshMaster():NearLastMaster())||!FHiddenHunt(Sheet,Ash).Taken)return;
 if(!TrackReef()||AshTracked()!=Ash)PinHunt(Ash);
 const V Land=Sites[Index].At;
 // Probe outward from shore for an uninterrupted approach lane.
 for(int Arc=0;Arc<16;++Arc){
  const V Out=Dir(Land.Rotation().Yaw+22.5f*Arc);
  int Water=0;
  for(int Dist=700;Dist<=21600;Dist+=500){
   const V Start=Flat(Land+Out*Dist);
   if(Start.GetAbsMax()>259700)break;
   Water=Ground(Start).Z< -900?Water+1:0;
   if(Water<19)continue;
   Passage=Index+1;PassageTime=0;Snap=true;
   Shots.Reset();Warnings.Reset();Storms.Reset();TravelAim={};
   Unit& P=Units[0];P.Yaw=Yaw=(-Out).Rotation().Yaw;Pitch=-12;
   P.Body->SetActorLocation(Start-Up*808,false,nullptr,ETeleportType::TeleportPhysics);
   Sail(0,0,0,false);
   Notice(Sites[Index].Name,TEXT("Passage booked"),2);return;
  }
 }
 Travel(Index,true);
}
void FRoadGame::PassageTick(float Dt){
 if(!Passage)return;
 PassageTime+=Dt;
 if(PassageTime<5.f){
  Yaw=SeaYaw;Sail(Dt,1,0,true);
  Hint=KeyText(10)+TEXT("    Skip passage    /    ")+Sites[Passage-1].Name;
  if(AtSea)return;
 }
 const int Index=Passage-1;Passage=0;
 Travel(Index,true);
}
