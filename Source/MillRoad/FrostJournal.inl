const int Phase=Sheet.FrostJob;
const bool Beside=AtFrost(),Ringing=Phase==FrostBells&&AtFrost(true);
const bool Paid=Phase==FrostDone,Awaiting=Phase==FrostReturn;
const Col Ice=Ink("9bdbee");
Box(Spine,T+184,RightEdge-Spine,100,Ink("172934"));
Label(FString(Paid?TEXT("COMPLETE"):Awaiting?TEXT("READY TO TURN IN"):Phase<FrostBells?TEXT("NOT STARTED"):TEXT("ACTIVE"))+
 TEXT("    /    SECRET QUEST"),Inset,T+206,15,Awaiting?Leaf:Ice,0,true);
Label(TEXT("The Last Casting"),Inset,T+236,28,Ivory,0,true);
Label(TEXT("Edda    /    Bells of Winter    /    Rimewatch"),Inset,T+264,16,Dim,0,true,Width-84);
ItemArt(FrostSword(),Far-36,T+234,34,Ice);
Line(Spine,T+284,RightEdge,T+284,Bronze);
const TCHAR* Words=Paid?TEXT("The blade hums when you turn north. This time there is no answer from the keep."):
 Awaiting?TEXT("The dent is still there. My boy struck it with a nail the day I cast it. Give it here. I'll make you a blade."):
 Phase==FrostHunt?TEXT("A fourth note comes down the pass. The Jarl of Splinters wears the stolen clapper round his neck."):
 Phase==FrostBells?TEXT("Lowest for the dead. Highest for the child. The note between them calls the wanderer home."):
 TEXT("They took the clapper from my son's bell. Play the funeral call and listen for an answer. I'll forge the iron into Frostborn.");
TwoLines(Words,T+323,17,Ivory);
Line(Inset,T+361,Far,T+361,Rule);
if(Ringing){
 Label(TEXT("RING THE FUNERAL CALL"),Inset,T+385,14,Ice,0,true);
 for(int J=0;J<3;++J){
  const float Cell=(Width-18)/3;
  Btn(9874+J,J==0?TEXT("High"):J==1?TEXT("Middle"):TEXT("Low"),Inset+J*(Cell+9),T+401,Cell,40,false,16);
 }
 Label(JournalNote.IsEmpty()?FString(TEXT("Notes sounded    "))+N(FrostNotes)+TEXT(" / 3"):JournalNote,Inset,T+465,16,Ice,0,true,Width);
}else{
 Label(Paid?TEXT("AFTERMATH"):Phase<FrostBells?TEXT("HOW TO BEGIN"):TEXT("NEXT STEP"),Inset,T+385,14,Ice,0,true);
 TwoLines(FrostGoal(),T+421,17,Ivory);
 const TCHAR* Detail=Phase==FrostBells?TEXT("Use the rack of bronze bells beside the landmark."):
  Phase==FrostHunt?TEXT("Bring the iron clapper back to Edda."):
  Awaiting&&!Sheet.Fits({},1)?TEXT("Make one free space in your pack to collect Frostborn."):
  Paid?TEXT("The Last Casting is complete."):TEXT("Look for the bellfounder near the three bronze bells.");
 Label(JournalNote.IsEmpty()?FString(Detail):JournalNote,Inset,T+465,15,Dim,0,true,Width);
}
Line(Inset,T+490,Far,T+490,Rule);
Label(Paid?TEXT("COLLECTED"):TEXT("REWARD"),Inset,T+515,14,Gold,0,true);
Label(TEXT("Frostborn    /    Legendary greatsword"),Far,T+515,16,Paid?Leaf:Ivory,2,true,Width-116);
if(Trial&&!Paid&&!Ringing&&!(Beside&&(Awaiting||Phase<FrostBells)))
 Btn(9877,Phase==FrostHunt?TEXT("Travel to keep"):Phase==FrostBells?TEXT("Travel to bells"):TEXT("Travel to Edda"),Inset,T+543,212,43,false,16);
if(Beside&&Phase==FrostLead)Btn(9872,TEXT("Accept quest"),Far-212,T+543,212,43,true,16);
else if(Beside&&Awaiting)Btn(9873,TEXT("Give clapper"),Far-212,T+543,212,43,true,16);
else if(Phase&& !Paid)Btn(9871,FrostTracked()?TEXT("Untrack"):TEXT("Track quest"),Far-212,T+543,212,43,FrostTracked(),16);
else Btn(9870,TEXT("Back to quests"),Far-212,T+543,212,43,false,16);
