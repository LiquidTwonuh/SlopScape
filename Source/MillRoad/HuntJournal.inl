// Discovery is separate from tracking. Only the giver can start or close a hunt.
const bool Cave=JournalHunt==1;
const int Marks=Sheet.Marks;
const bool Available=Cave||(Marks&(4<<6))!=0;
const bool Taken=(Marks&(Cave?Hero::AshAccepted:Hero::ReefChart))!=0;
const bool Slain=Taken&&(Marks&(Cave?Hero::AshWon:Hero::ReefWon))!=0;
const bool Claimed=Taken&&(Marks&(Cave?Hero::AshGiven:Hero::StaffGiven))!=0;
const bool Finished=(Marks&(Cave?Hero::AshClosed:Hero::ReefClosed))!=0;
const bool Tracked=TrackReef()&&AshTracked()==Cave;
const bool Beside=Cave?NearAshMaster():NearLastMaster();
const int IslandId=HuntIsland(Cave);
const bool OnIsland=Sites.IsValidIndex(IslandId)&&V::DistSquared(Sites[IslandId].At,Units[0].Feet())<2100.*2100.;
const Col StatusInk=Claimed?Leaf:Taken?CurrentInk:Gold;
const TCHAR* StatusName=Finished?TEXT("COMPLETE"):Claimed?TEXT("READY TO TURN IN"):Slain?TEXT("REWARD WAITING"):
 Taken?TEXT("ACTIVE"):Available?TEXT("NOT STARTED"):TEXT("LOCKED");
Box(Spine,T+184,RightEdge-Spine,100,Ink("302720"));
Label(FString(StatusName)+TEXT("    /    SECRET HUNT"),Inset,T+206,15,StatusInk,0,true);
Label(Cave?TEXT("Heart of Adamant"):TEXT("One Last Hunt"),Inset,T+236,28,Ivory,0,true);
Label(Cave?TEXT("Garran    /    Ringing Hollow    /    Nightglass"):TEXT("Hester    /    The Cinder Throne waystone"),Inset,T+264,16,Dim,0,true,Width-84);
Gear PrizeBadge;
PrizeBadge.Slot=5;PrizeBadge.Quality=3;PrizeBadge.Tier=Cave?5:6;
PrizeBadge.Relic=Cave?LegendId::Assbringer:LegendId::SloppyToppy;
ItemArt(PrizeBadge,Far-36,T+234,34,Gold);
Line(Spine,T+284,RightEdge,T+284,Bronze);
TwoLines(Cave?TEXT("Sail to Mirror Atoll and ring the drowned bell to draw out Silex, the level 89 adamantite dragon."):
 TEXT("Take Hester's boat to Furnace Reef and strike the black glass to face Vesperax, the level 99 obsidian dragon."),T+323,17,Ivory);
Line(Inset,T+361,Far,T+361,Rule);
const TCHAR* NextStep=Finished?TEXT("The dragon is dead and the weapon is yours."):
 !Available?TEXT("Defeat the Ashen Sovereign to reveal Hester at the waystone."):
 !Taken?(Cave?TEXT("Find Garran inside Ringing Hollow, the cave beside The Orbits."):TEXT("Speak to Hester by the waystone at The Cinder Throne.")):
 Claimed?(OnIsland?TEXT("Take the boat back and speak to the giver to finish the hunt."):
 Cave?TEXT("Return to Garran in Ringing Hollow beside The Orbits."):TEXT("Return to Hester at The Cinder Throne waystone.")):
 Slain?(OnIsland?(Cave?TEXT("Free a pack slot and ring the bell again to recover the sword."):TEXT("Free a pack slot and strike the glass again to claim the staff.")):
 Cave?TEXT("Free a pack slot and ask Garran to take you back to the bell."):TEXT("Free a pack slot and ask Hester to take you back to the glass.")):
 OnIsland?(Cave?TEXT("Ring the bell on the atoll and defeat Silex."):TEXT("Strike the glass on the reef and defeat Vesperax.")):
 Cave?TEXT("Ask Garran in Ringing Hollow for passage to Mirror Atoll."):TEXT("Ask Hester at The Cinder Throne for passage to Furnace Reef.");
Label(Finished?TEXT("HUNT COMPLETE"):!Taken?TEXT("HOW TO BEGIN"):TEXT("NEXT STEP"),Inset,T+385,14,StatusInk,0,true);
TwoLines(NextStep,T+421,17,Ivory);
Label(Cave?TEXT("Start    /    Ringing Hollow beside The Orbits"):TEXT("Start    /    The Cinder Throne waystone"),Inset,T+465,15,Dim,0,true,Width);
Line(Inset,T+490,Far,T+490,Rule);
Label(Claimed?TEXT("COLLECTED"):TEXT("REWARD"),Inset,T+515,14,Gold,0,true);
Label(Cave?TEXT("Assbringer    /    Two-handed greatsword"):TEXT("Sloppy Toppy    /    Battle staff and 3 talent points"),Far,T+515,16,Claimed?Leaf:Ivory,2,true,Width-116);
if(Trial&&Available&&!Beside&&!Finished&&!OnIsland)Btn(9674+JournalHunt,TEXT("Travel to giver"),Inset,T+543,209,43,false,16);
else if(Beside&&!Finished)Label(TEXT("Close journal    /    ")+KeyText(10)+TEXT(" to talk"),Inset,T+565,16,Leaf,0,true,Width-230);
if(Available&&!Finished&&(!Cave||Taken))Btn(9670+JournalHunt,Tracked?TEXT("Untrack"):TEXT("Track hunt"),Far-212,T+543,212,43,!Tracked,16);
else Btn(9672+JournalHunt,TEXT("Back to quests"),Far-212,T+543,212,43,false,16);
