// Ledger save layout. Bitsets use one bit per region except QSlain
// (3 bosses per region). Zero means no active task / no tracking pin.
// Task id = 1 + 5 * region + local slot. Legacy tasks have no stored goal.
 enum {
  QSlain=0, QUnlocked=1, QAccepted=2, QFinished=3, QOrder=4,
  QProgress=5, QTurnIns=6, QTrack=7, QSignedTier=8, QRequired=9,
  QPaidByTier=10, // 10..14
  QSearched=15, QStories=16, // 16..29, five six-bit entries per word
  QStoryPin=30, QTrophies=31
 };
 struct HuntArea {
  FString Name,Master,Title,Story,Landmark;
  FVector Mentor=FVector::ZeroVector,Search=FVector::ZeroVector;
  FVector Boss[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
  FVector Patrol[2]={FVector::ZeroVector,FVector::ZeroVector};
  FString Chiefs[3];
  int Supplies=0,Amount=0,Target=0;
 };
 HuntArea Hunts[7];
 int JournalTier=-1,MasterDesk=-1,JournalHunt=-1; // -1 regional quests, 0 Hester, 1 Garran, 2 Edda
 bool HuntVisible(bool Ash)const;
 void VisitHuntGiver(bool Ash);
 // The Last Casting is a separate discovery from the ten regular chapters.
 enum { FrostLead=1,FrostBells,FrostHunt,FrostReturn,FrostDone,FrostPin=37 };
 Road::Unit Bellfounder;
 int FrostNotes=0;
 FVector FrostRack=FVector::ZeroVector;
 void SpawnFrost();
 bool AtFrost(bool Rack=false)const;
 bool FrostTracked()const{return Sheet.Ledger[QTrack]==FrostPin&&Sheet.FrostJob>0&&Sheet.FrostJob<FrostDone;}
 bool FrostVisible()const{return Trial||Sheet.FrostJob>0||AtFrost();}
 void FrostHint();
 bool FrostUse();
 void FrostButton(int Id);
 void FrostKill(const Road::Unit& Foe);
 FVector FrostTarget()const;
 FString FrostGoal()const;
 int PatrolTier=1,SelectedStory=-1,WatchQuest=-1;
 float WatchTime=0;
 bool ShowContracts=false;
 FString JournalNote;
 void NameWardens();
 class UProceduralMeshComponent* ShareScenes[7][2]={};
 void ShareProps(int T,FVector Base,bool Freed);
 void SpawnStoryLeads();
 void ShareUpdate();
 void DragonProof();
 bool CheckMonkSave();
 void DragonWarnings(TFunctionRef<void(FVector,FVector,float,FLinearColor,float)> DrawStroke,TFunctionRef<void(FVector,float,float,float,FLinearColor,float,float)> DrawArc);
 void DragonPose(Road::Unit& U,float D);
 void DragonTick(int I,float D);
 void DragonStart(Road::Unit& U,int Kind);
 void DragonOffer();
 bool DragonUse();
 void DragonWin(int Kind);
#include "LastMasterApi.inl"
 int Passage=0;
 float PassageTime=0;
 void PassageTick(float Dt);
 void AcceptReef(){AcceptHunt(false);}
 void AcceptAsh(){AcceptHunt(true);}
 void BoardReef(){BoardHunt(false);}
 void BoardAsh(){BoardHunt(true);}
 void CloseReef(){CloseHunt(false);}
 void CloseAsh(){CloseHunt(true);}
 void AcceptHunt(bool Ash);
 void BoardHunt(bool Ash);
 void CloseHunt(bool Ash);
 void PinHunt(bool Ash);
 int HuntIsland(bool Ash)const;
 bool TrackReef()const{return (Sheet.Marks&Road::Hero::ReefPinned)!=0;}
 bool AshTracked()const{return TrackReef()&&(Sheet.Marks&Road::Hero::AshPin);}
 FString ReefGoal()const;
 FVector HuntDestination()const;
 bool MonkPage=false;
 float MonkCounter=0;
 bool MonkGuard(int Index);
 void MonkAttack(int Slot);
 void MonkImpact();
 void QuestProof();
 void QuestButton(int Id);
 void HuntStrike(int I,float Damage);
 bool VisitMaster();
 void QuestHint();
 void QuestKill(int I);
 int NearbyMaster()const;
 int TaskId()const;
 int TaskGoal(int Task)const;
 int TaskLevel(int Task)const;
 FString TaskName(int Task)const;
 bool QuestPin(FVector& Pt,FString& Title)const;
 void SetQuestPin(int Value);
 void RecallHunt(int Task);
 int JournalIndex()const{return JournalTier>=0&&JournalTier<7?JournalTier:Region;}
