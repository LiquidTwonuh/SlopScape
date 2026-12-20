#include "Road.h"
#include "GuildBook.h"
#include "ProceduralMeshComponent.h"
using namespace Road;
void FRoadGame::BeginSandbox(){
 if(Trial)return;
 XPRows.Reset();SupplyRows.Reset();
 auto& P=Units[0];
 Save(false);Original=Sheet;Sandbox.PreviewSkills=false;Trial=true;FMemory::Memcpy(TrialLooks,Looks,sizeof Looks);
 Sandbox.Origin=P.Body->GetActorLocation();Sandbox.Life=P.HP;
 Sandbox.Mana=Mana;Sandbox.Stamina=Stamina;Sandbox.Yaw=Yaw;Sandbox.Pitch=Pitch;
}
void FRoadGame::ClearPractice(){
 Locked=-1;SweepHits.Reset();
 for(int I=Units.Num()-1;I>0;I--)if(Units[I].Group>=9000){
  Units[I].Body->Destroy();Units.RemoveAtSwap(I,1,EAllowShrinking::No);
 }
}
void FRoadGame::LeaveTrial(){
 Passage=0;
 if(!Trial)return;
 ClearPractice();CastOff();Sheet=Original;Trial=false;FMemory::Memcpy(Looks,TrialLooks,sizeof Looks);
 Sync();Restore();Sheet=Original;
 auto& P=Units[0];
 P.Body->SetActorLocation(Sandbox.Origin,false,nullptr,ETeleportType::TeleportPhysics);
 P.HP=Sandbox.Life>0?Sandbox.Life:Sheet.HP();Mana=Sandbox.Mana;Stamina=Sandbox.Stamina;
 P.Yaw=Yaw=Sandbox.Yaw;Pitch=Sandbox.Pitch;
 Sandbox=Workshop();SetPage(Play);Notice(TEXT("Character restored"),TEXT("Normal saving resumed"));
}
void FRoadGame::ToggleFlight(){
 BeginSandbox();CancelTrade();
 auto& P=Units[0];
 if(P.Dead())Restore();
 if(AtSea){CastOff();AtSea=false;if(Boat)Boat->SetVisibility(false);}
 SetPage(Play);Flying=!Flying;
 P.Body->SetActorHiddenInGame(Flying);P.Body->SetActorEnableCollision(!Flying);
 auto* M=P.Body->GetCharacterMovement();M->StopMovementImmediately();M->SetMovementMode(Flying?MOVE_None:MOVE_Falling);
 P.Start(Idle,1);P.Skill=-1;P.Push=V::ZeroVector;P.Aim=V::ZeroVector;
 P.Posed=false;Buffer=Scope=0;Prime=Next=Locked=-1;Snap=true;
 if(Flying)P.Body->AddActorWorldOffset(Up*245);
 else{
  V At=Ground(P.Feet());At.Z=FMath::Max(At.Z,-925.);
  P.Body->SetActorLocation(At+Up*98,false,nullptr,ETeleportType::TeleportPhysics);
  P.Stun=2;Notice(TEXT("Landed"),KeyText(40)+TEXT("   Creative mode   /   Restore character"));
 }
}
void FRoadGame::LaunchShip(int Grade){
 BeginSandbox();ClearPractice();CastOff();Travel(0);
 Sheet.Skiff=Grade;
 V Start(-215000,-215000,-907);float Heading=44;
 if(Sandbox.Harbor>0){
  int Index=0;
  for(auto& Port:Sites)if(Port.Kind==7&&++Index==Sandbox.Harbor){
   V Shore=Flat(Port.At),Out=Shore.GetSafeNormal();
   Start=Shore+Out*16000-Up*907;Heading=(-Out).Rotation().Yaw;Port.RaidReturn=0;break;
  }
 }
 auto& P=Units[0];
 P.Body->SetActorLocation(Start+Up*93,false,nullptr,ETeleportType::TeleportPhysics);
 P.Yaw=Yaw=Heading;Pitch=-12;P.Stun=3;P.HP=P.Max;
 Sail(0,0,0,false);
 Notice(Grade?FString(Hulls[Grade]):FString(TEXT("Swimming")),Grade?KeyText(15)+KeyText(17)+KeyText(16)+KeyText(18)+TEXT("   Sail     /     ")+FullKey(19)+TEXT("   Boost     /     ")+KeyText(22)+TEXT("   Cannon"):KeyText(40)+TEXT("   Choose a vessel"));
}
void FRoadGame::SandboxButton(int Id){
 if(Id>=1500&&Id<1506){Sandbox.Page=Id-1500;LabNote.Empty();return;}
 if(Id>=1750&&Id<1764){
  const int Set=Id-1750;
  TrialTier=Set%7;TrialStyle=Set<7?2:4;
  TrialBuild(TrialTier,TrialStyle);
  LookPage=Set/7;
  // The trial now equips real family pieces. A cosmetic override would
  // hide any subsequent swap in this slot.
  DirtyPortrait=true;
  return;
 }
 auto& LabState=Sandbox;
 if(Id==1510){ToggleFlight();return;}
 if(Id==1511){BeginSandbox();SetPage(Chart);return;}
 if(Id==1512){BeginSandbox();ClearPractice();CastOff();Travel(0);return;}
 if(Id==1513){BeginSandbox();SetPage(Play);return;}
 if(Id==1514){BeginSandbox();SetPage(Stats);return;}
 if(Id==1515){BeginSandbox();SetPage(Tree);return;}
 if(Id==1740){BeginSandbox();Button(860);return;}
 if(Id>=1791&&Id<=1796){
  const bool WeaponTrial=Id>=1794;
  const bool Black=Id==1792,Adamant=Id==1793;
  const int Arena=WeaponTrial?0:(Black||Adamant)?HuntIsland(Adamant):
   Sites.IndexOfByPredicate([](const Site& S){return S.Tier==6&&S.Kind==4;});
  if(Arena<0)return;
  const int Family=WeaponTrial?0:Sheet.Style();
  TrialBuild(6,Family);
  Sheet.Level=99;Sheet.Points+=8;Sheet.StatPoints=0;
  Sheet.Attributes[0]=Sheet.Mage()?70:120;
  Sheet.Attributes[1]=120;Sheet.Attributes[3]=Sheet.Mage()?80:30;Sheet.Attributes[4]=24;
  Sheet.Training[Family]=Hero::PracticeAt(99);
  if(Sheet.Shields())Sheet.ShieldTraining=Hero::PracticeAt(99);
  if(Black)Sheet.Marks|=Hero::Wardens|Hero::ReefChart;
  if(Adamant)Sheet.Marks|=Hero::AshAccepted;
  if(WeaponTrial){
   // Build the exact drop on the temporary character. No copied weapon
   // stats, hunt victory or quest flags need to enter the campaign save.
   const bool Sword=Id==1795;
   const int Prior=Sheet.Items.Num();
   Sheet.Marks=Sword?Hero::AshAccepted:Hero::ReefChart;
   if(Id==1796)Sheet.Items.Add(FrostSword());
   else DragonWin(Sword?3:2);
   if(Sheet.Items.Num()!=Prior+1||!Sheet.Items.Last().Bound()){
    Notice(TEXT("Trial weapon unavailable"));return;
   }
   Sheet.Kit[5]=Sheet.Items.Pop(EAllowShrinking::No);
   Sheet.Marks=Id==1796?0:Sword?Hero::AshGiven:Hero::StaffGiven;
   if(Id==1794){Sheet.Training[0]=0;Sheet.MonkTraining=Hero::PracticeAt(99);}
   DirtyPortrait=true;
  }
  Sync();Units[0].HP=Units[0].Max;Stamina=Sheet.Stamina();
  Travel(Arena);ShareUpdate();
  if(Black)Notice(TEXT("Furnace Reef"),KeyText(10)+TEXT("    Strike the black glass    /    Saving off"),4);
  if(Adamant)Notice(TEXT("Mirror Atoll"),KeyText(10)+TEXT("    Ring the drowned bell    /    Saving off"),4);
  if(WeaponTrial){
   Pose(Units[0],0);
   Notice(Id==1796?TEXT("Frostborn    /    Level 99"):Id==1794?TEXT("Monk staff    /    Level 99"):TEXT("Assbringer    /    Level 99"),
          KeyText(36)+TEXT("    Talents        ")+KeyText(40)+TEXT("    Restore character    /    Saving off"),4);
  }
  return;
 }
 if(Id==1527&&LabState.Page==1){LabState.EditMonkRank=Sheet.MonkKnown();return;}
 if(Id>=1520&&Id<1534){LabState.EditMonkRank=false;TrialStyle=(Id-1520)%7;return;}
 if(Id>=1540&&Id<1547){TrialTier=Id-1540;return;}
 if(Id>=1550&&Id<1556){LabState.Slot=Id-1550;return;}
 if(Id>=1780&&Id<1783){LabState.Family=Id-1780;return;}
 if(Id>=1560&&Id<1564){LabState.Rarity=Id-1560;return;}
 if(Id>=1570&&Id<1575){LabState.Affix=Id-1570;return;}
 if(Id>=1590&&Id<1594){LabState.Amount=Id==1590?1:Id==1591?10:Id==1592?100:1000;return;}
 if(Id>=1640&&Id<1654){LabState.Foe=Id-1640;return;}
 if(Id>=1660&&Id<1666){LabState.Count=Id-1659;return;}
 if(Id>=1670&&Id<1676){constexpr int Step[]={-10,-1,1,10,-99,99};LabState.Level=FMath::Clamp(LabState.Level+Step[Id-1670],1,99);return;}
 if(Id>=1700&&Id<1710){LabState.Harbor=Id-1700;return;}
 BeginSandbox();
 auto& P=Units[0];
 auto Fill=[&](){
  P.HP=P.Max=Sheet.HP();Mana=100;Stamina=Sheet.Stamina();Sheet.Flasks=Sheet.ManaPots=5;
  for(auto& C:Cool)C=0;
  Blink={};
  Sheet.HearthCD=0;
  BoltLock=GuardCD=Refill=CannonDelay=0;
  if(AtSea)HullHealth=80+40*Sheet.Skiff;
 };
 if(Id==1741){
  LabState.PreviewSkills=!LabState.PreviewSkills;
  LabNote=LabState.PreviewSkills?TEXT("All skills available for this trial only"):TEXT("Weapon ranks required again");
  return;
 }
 if(Id==1600)LabState.Immortal=!LabState.Immortal;
 if(Id==1601)LabState.Endless=!LabState.Endless;
 if(Id==1602)LabState.Instant=!LabState.Instant;
 if(Id==1603)LabState.Freeze=!LabState.Freeze;
 if(Id==1604){Fill();LabNote=TEXT("Health, energy, flasks and cooldowns restored");}
 if(Id==1605){Sheet.Points+=10;Sheet.StatPoints+=30;}
 if(Id==1606){for(int& N:Sheet.Nodes)N=63;LabNote=TEXT("All weapon talents learned");}
 if(Id==1607){for(int& N:Sheet.Nodes)N=0;for(auto& TreeRanks:Sheet.Perks)for(int& Rank:TreeRanks)Rank=0;Sheet.Points=Sheet.Level;LabNote=TEXT("Talents reset");}
 if(Id==1608){for(auto& N:Sheet.Attributes)N=0;Sheet.StatPoints=Sheet.Level*3;Fill();}
 if(Id==1609){for(int I:Disciplines)Sheet.Trades[I]=TradeGate(99);Sheet.Faith=100;LabNote=TEXT("All trades at 99");}
 if(Id>=1610&&Id<1616){
  constexpr int Step[]={-10,-1,1,10,-99,99};
  int Old=Sheet.Level;Sheet.Level=FMath::Clamp(Old+Step[Id-1610],1,99);Sheet.XP=0;
  Sheet.Points=FMath::Max(0,Sheet.Points+Sheet.Level-Old);
  Sheet.StatPoints=FMath::Max(0,Sheet.StatPoints+3*(Sheet.Level-Old));Fill();
 }
 if((Id>=1620&&Id<1626)||(Id>=1730&&Id<1736)){
  constexpr int Step[]={-5,-1,1,5,-99,99};
  int Family=Id>=1730?7:LabState.EditMonkRank&&Sheet.MonkKnown()?Hero::MonkFamily:TrialStyle;
  if(Family!=7)LabState.PreviewSkills=false;
  auto& XP=Sheet.PracticeXP(Family);
  int Rank=FMath::Clamp(Sheet.RankOf(Family)+Step[Id-(Family==7?1730:1620)],1,99);
  XP=Hero::PracticeAt(Rank);
 }
 if(Id>=1630&&Id<=1633){
  int Count=Id==1632?6:1;
  if(Id==1630&&Sheet.PackUsed()>=Hero::PackSize){LabNote=TEXT("Backpack full. Equip directly or clear the test pack.");return;}
  if(Id==1633){
   Sheet.Items.Reset();
   for(int I=0;I<Hero::MaterialTypes;++I)Sheet.Stock(I)=0;
   Selected=PackPage=0;GuildItem=-1;LabNote=TEXT("Trial backpack emptied");return;
  }
  for(int J=0;J<Count;J++){
   const Gear G=LabState.MakeGear(Count==6?J:LabState.Slot,TrialTier,TrialStyle);
   if(Id==1630){Selected=Sheet.Items.Add(G);PackPage=Selected/50;}else Sheet.Kit[G.Slot]=G;
   if(Count==1)LabNote=G.Title()+(Id==1630?TEXT(" added to backpack"):TEXT(" equipped"));
  }
  if(Count==6)LabNote=FString::Printf(TEXT("Equipped %s armor and %s"),Sheet.Kit[0].FamilyName(),*Sheet.Kit[5].Title());
  if(Id!=1630){Sync();Fill();}
 }
 if(Id==1654)LabState.Passive=!LabState.Passive;
 if(Id==1655){ClearPractice();LabNote=TEXT("Practice enemies cleared");}
 if(Id==1656){
  if(AtSea||Flying||P.Dead()){LabNote=TEXT("Land on foot first");return;}
  if(Units.Num()>160){LabNote=TEXT("Clear practice enemies before adding more");return;}
  V Origin=P.Feet();int Foe=LabState.Foe;
  const int Model[]={9,7,7,7,26,27,30,8,33,34,28,29,35,31};
  const int Count=LabState.Count;
  int Made=0;
  for(int I=0;I<Count;I++){
   V Spot=Ground(Origin+Dir(Yaw+(I-(Count-1)*.5f)*16)*(Count>3?890:680));
   if(FMath::Abs(Spot.Z-Origin.Z)>290||!Visible(Origin+Up*105,Spot+Up*100))continue;
   Spawn(Foe>=7?3:(Foe==0||Foe==4||Foe==5)?1:2,Foe==2?1:Foe==3?2:0,LabState.Level,9000+Foe,Spot.Y*.01,Spot.X*.01);
   auto& E=Units.Last();E.ModelId=Model[Foe];E.Yaw=Yaw+180;
   if(Foe>=7)E.Epithet=Lords[Foe-7];
   if(Foe==4)E.Epithet=TEXT("Bristleback");
   if(Foe==5)E.Epithet=TEXT("Ironstinger");
   if(Foe==6)E.Epithet=TEXT("Wraith");
   Dress(E);if(Foe==13)DragonStart(E,1);
   Made++;
  }
  if(!Made){LabNote=TEXT("Face an open stretch of ground");return;}
  SetPage(Play);Notice(FString::Printf(TEXT("%d practice enemies"),Made));return;
 }
 if(Id>=1680&&Id<=1694){
  if(Id==1694){
   for(auto& Mark:Stations)Mark.Ready=0;
   LabNote=TEXT("Gathering sites replenished");return;
  }
  const int N=FMath::Clamp(LabState.Amount,1,1000);
  int Added=0;
  if(Id<1690||Id==1693){
   const int First=Id==1693?0:Id-1680,Last=Id==1693?Hero::MaterialTypes:First+1;
   // One stack of each material per pass. A large grant should still
   // include feathers and bones even when all 14,000 units won't fit.
   for(int Left=N;Left>0;Left-=Hero::StackSize)for(int I=First;I<Last;++I){
    const int Take=FMath::Min(Sheet.CanCarry(I),FMath::Min(Left,Hero::StackSize));
    Sheet.Stock(I)+=Take;Added+=Take;
   }
   LabNote=FString::Printf(TEXT("+%d materials    /    %d of %d slots used"),Added,Sheet.PackUsed(),Hero::PackSize);
  }else{
   int& Total=Id==1690?Sheet.Coins:Id==1691?Sheet.Flasks:Sheet.ManaPots;
   Added=FMath::Clamp(1000000-Total,0,N);
   Total+=Added;
   LabNote=Added?FString::Printf(TEXT("+%d    /    %d total"),Added,Total):FString(TEXT("Already at capacity"));
  }
 }
 if(Id>=1710&&Id<1714){LaunchShip(Id-1710);return;}
 if(Id==1720){LabState.PreviewSkills=false;Sheet.ShieldTraining=Hero::PracticeAt(99);if(Sheet.MonkKnown())Sheet.MonkTraining=Hero::PracticeAt(99);for(int& N:Sheet.Training)N=Hero::PracticeAt(99);LabNote=TEXT("All weapons and shields at rank 99");}
 if(Id==1721){LabState.PreviewSkills=false;Sheet.ShieldTraining=Sheet.MonkTraining=0;for(int& N:Sheet.Training)N=0;LabNote=TEXT("All weapons and shields at rank 1");}
}
