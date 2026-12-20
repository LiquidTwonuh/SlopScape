// The speaker is an existing vendor or master. No duplicate state in the save.
 struct FRoadDialogue {
  int Speaker=-1,Role=-1,Tier=-1,Voice=-1,Topic=0,Shown=0,Beats=0;
  float Delay=0,BeatDelay=0,Elapsed=0,Nod=0,Fov=0,OldYaw=0;
  bool WasHidden=false,HidePlayer=false;
  FString Name,Job,Service,TopicA,TopicB,Line;
  TWeakObjectPtr<UAudioComponent> Syllables[3];
  void Hush(){for(auto& Sound:Syllables)if(Sound.IsValid())Sound->Stop();}
  FTransform Eye,Head;
 } Talk;
 // 0..5 in Copperhill. Each further region also has a port and shipwright.
 static constexpr int ShareVoice=6+6*8,SpeakerCount=ShareVoice+7;
 int Residents[SpeakerCount];
 void DressSpeakers();
 int TalkFind(int& Voice)const;
 void TalkHint();
 bool TalkUse();
 void TalkTick(float Dt);
 void TalkButton(int Id);
 void TalkProof();
 void TalkExit();
 void TalkInput(FKey K);
 void TalkLine(int Topic);
 void TalkBeat(int Note);
