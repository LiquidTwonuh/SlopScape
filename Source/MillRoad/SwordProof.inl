// Exercise both rewards through the loadout menu, ledger and real key presses.
if(FParse::Param(FCommandLine::Get(),TEXT("SwordProof"))){
 if(Frame<5)return;
 static int Errors=0,Photos=0;
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){++Errors;ROAD_LOG(Error,TEXT("ROAD sword failed frame=%d %s"),Frame,What);}
 };
 auto Shot=[&](const TCHAR* Name){
  ++Photos;
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
   FPaths::ProjectSavedDir()/FString::Printf(TEXT("Sword-%s.png"),Name)),false,false);
 };
 if(Frame==5){
  LoadKeys(true);TrialBuild(2,0);SetPage(Tree);Button(9831);Button(9832);
  Check(!SwordPanel&&!Sheet.OwnsSword(false)&&!Sheet.OwnsSword(true),TEXT("unowned blades hidden"));
 }
 if(Frame==9){
  for(const auto& B:Buttons)Check(B.Code!=9831&&B.Code!=9832,TEXT("no hidden page button"));
  SetPage(Lab);Button(1794);
  Check(Trial&&Sheet.MonkStaff()&&Sheet.SwordIndex(1)<0,TEXT("staff uses its own arts"));
 }
 if(Frame<13)return;
 const int PostId=Units.IndexOfByPredicate([](const Unit& U){return U.Dummy==1;});
 if(PostId<1){Check(false,TEXT("training target missing"));FPlatformMisc::RequestExit(false);return;}
 constexpr int Period=80,Section=22+4*Period;
 const int Elapsed=Frame-13;
 if(Elapsed>=Section*2){
  LeaveTrial();
  ROAD_LOG(Display,TEXT("ROAD sword complete failures=%d captures=%d"),Errors,Photos);
  FPlatformMisc::RequestExit(false);return;
 }
 const bool Frost=Elapsed<Section;
 const int T=Elapsed%Section;
 if(T==0){
  SetPage(Lab);Button(Frost?1796:1795);
  Sandbox.Freeze=true;Sandbox.Immortal=Sandbox.Instant=Sandbox.Endless=false;ToastTime=0;
  Check(Trial&&Menu==Play&&Sheet.OwnsSword(Frost)&&(Frost?Sheet.FrostBlade():Sheet.AshBlade()),TEXT("trial weapon"));
  SetPage(Tree);Button(Frost?9831:9832);
  Check(!SwordPanel,TEXT("other blade inaccessible"));
  Button(Frost?9832:9831);
  Check(SwordPanel==(Frost?2:1),TEXT("legendary page"));
  for(int J=0;J<3;++J)Check(Sheet.SwordIndex(SwordSlot(J))==J,TEXT("arts default on"));
 }
 if(T==4){
  const int RegularArt=Sheet.Action(1);
  Button(9833);
  Check(!Sheet.SwordEnabled(Frost,0)&&Sheet.SwordEnabled(!Frost,0)&&Sheet.SwordIndex(1)<0&&
        Sheet.Action(1)==RegularArt&&Sheet.SwordIndex(2)==1,TEXT("restore ordinary skill"));
  Check(CheckSwordSave(),TEXT("blade and toggles persist"));
 }
 if(T==7)Button(9833);
 if(T==10){
  Check(Sheet.SwordIndex(1)==0,TEXT("re-enable art"));
  Shot(Frost?TEXT("Frostborn"):TEXT("Assbringer"));
 }
 if(T==12){Button(9830);Check(!SwordPanel,TEXT("back to weapon arts"));}
 if(T==16&&Frost)Shot(TEXT("Loadout"));
 if(T==18)SetPage(Play);
 if(T<22)return;
 const int Index=(T-22)/Period,BeatFrame=(T-22)%Period;
 if(Index==3){
  // Switch Winter Teeth / Cinder Wake back to Iron Cyclone and exercise
  // the original skill with the same physical weapon still equipped.
  if(BeatFrame==0){
   Sync();Mana=100;PracticeMeter={};
   SetPage(Tree);Button(Frost?9832:9831);Button(9833);SetPage(Play);
   Move(0,-13.7f,180);Locked=PostId;Pitch=-18;
   ResetPost(Units[PostId]);ToastTime=0;
  }
  const int Press=Frame-BeatFrame+6;
  Tap(BarKeys[1],Press,Press+56);
  if(BeatFrame==39){
   Check(Sheet.SwordIndex(1)<0&&SwordCast<0&&Units[0].Skill==1&&PracticeMeter.Damage>0,TEXT("restored cyclone"));
   if(Frost)Check(Units[PostId].Slow>0,TEXT("normal skill applies frost"));
   Shot(Frost?TEXT("IceSpin"):TEXT("EmberSpin"));
  }
  return;
 }
 const int Slot=SwordSlot(Index);
 auto& Post=Units[PostId];auto& PlayerUnit=Units[0];
 if(BeatFrame==0){
  Sync();ToastTime=0;Mana=100;
  for(int I=0;I<3;I++){
   Drill[I].Pool=5;Drill[I].Fixed=true;Drill[I].Start=35;
  }
  for(auto& U:Units)if(U.Dummy>=0)ResetPost(U);
  PracticeMeter={};
  Move(Post.Home.Y*.01f,(Post.Home.X+220)*.01f,180);Pitch=-11;Locked=PostId;
  if(Index==2&&Frost){Post.Slow=4;Post.IceRoot=2;}
  PlayerUnit.HP=PlayerUnit.Max*.5f;
 }
 Tap(BarKeys[Slot],Frame-BeatFrame+7);
 if(BeatFrame==11){
  const auto& Power=SwordArt(Frost,Index);
  const float Cost=100-Mana;
  const float Delay=Power.Delay*FMath::Max(.35f,1-Sheet.Mod(2)-.05f*Sheet.Perk(1));
  Check(SwordCast==Index&&Cost<=Power.Cost&&Cost>=Power.Cost-3&&
        Cool[Slot]<=Delay&&Cool[Slot]>=Delay-.2f,TEXT("cast costs and cooldown"));
  if(Frost)Check(PlayerUnit.FrostMesh&&PlayerUnit.FrostMesh->IsVisible(),TEXT("equipped frost mesh"));
 }
 if(BeatFrame==53&&Index==1){
  SetPage(Tree);
  const float Left=Cool[Slot];
  Check(Left>0&&!ChangeLayout(0,Sheet.Action(Slot),8)&&Cool[Slot]==Left,TEXT("recovery stays on sword"));
  Button(Frost?9832:9831);Button(9833+Index);
  Check(Sheet.SwordIndex(Slot)==Index&&Cool[Slot]==Left,TEXT("toggle respects recovery"));
  SetPage(Play);
 }
 if(BeatFrame==45){
  Check(PracticeMeter.Damage>0&&Post.HP<Post.Max*.35f,TEXT("damage applied"));
  if(!Index)Check(Frost?Post.Slow>0:Post.SunBurn>0,TEXT("chill or burning"));
  if(Index==1)Check(Frost?Post.IceRoot>0:Sheet.Has(5)&&Post.Exposed>3,TEXT("root or expose"));
  if(Index==2)Check(Frost?Post.Slow<=0&&Post.IceRoot<=0:PlayerUnit.HP>PlayerUnit.Max*.55f,TEXT("shatter or heal"));
  ROAD_LOG(Display,TEXT("ROAD sword ice=%d art=%d damage=%d"),int(Frost),Index,PracticeMeter.Damage);
  if(Index==1)Shot(Frost?TEXT("IceHit"):TEXT("BellHit"));
 }
 return;
}
