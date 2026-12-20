#pragma once
#include "Mill.h"
#include "RoadLog.h"
#include <initializer_list>
#include "Paths.h"
#include "HeroMotion.h"
#include "FrameMeter.h"
#include "MonkArts.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/BufferArchive.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

class UProceduralMeshComponent;
namespace Road {
using V=FVector;
inline const TCHAR* const StoreNames[]={TEXT("Home"),TEXT("Blacksmith"),TEXT("General Goods"),TEXT("Wayfarer Inn"),TEXT("Apothecary"),TEXT("Shipwright")};
inline const V Up(0,0,1),Right(0,1,0),Front(1,0,0);
inline float Sat(float X){return FMath::Clamp(X,0.f,1.f);}
inline float Ease(float X){X=Sat(X);return X*X*(3-2*X);}
inline float S(float X){return FMath::Sin(X);}
inline float C(float X){return FMath::Cos(X);}
inline V Flat(V P){P.Z=0;return P;}
inline V Dir(float Degrees){return FRotator(0,Degrees,0).Vector();}
inline FLinearColor Ink(const char* Code){return FLinearColor::FromSRGBColor(FColor::FromHex(ANSI_TO_TCHAR(Code)));}
inline const TCHAR* const Styles[]={TEXT("Greatsword"),TEXT("Sword & shield"),TEXT("Staff"),TEXT("Dual daggers"),TEXT("Longbow"),TEXT("Mace"),TEXT("Scepter")};
inline constexpr float StealthReach=400.f,SneakReach=120.f;
struct AuraInfo {const TCHAR* Name;const TCHAR* Bonus;const char* Hue;};
inline const AuraInfo Auras[]={
 {TEXT("Executioner"),TEXT("+25% direct damage to foes below half life"),"ff793f"},
 {TEXT("Ironmantle"),TEXT("Take 15% less damage"),"ffe095"},
 {TEXT("Winterveil"),TEXT("Chill nearby enemies every second"),"70dbff"},
 {TEXT("Stealth"),TEXT("Detection   4 m in front, 1.2 m behind"),"b89bfa"},
 {TEXT("Tailwind"),TEXT("Draw your bow in 75% of the usual time"),"abf673"},
 {TEXT("Holy Hammers"),TEXT("Three hammers orbit you and strike nearby foes"),"ffcf51"},
 {TEXT("Soulthread"),TEXT("Leech 5% of direct damage as life"),"57ffd1"}
};
inline const TCHAR* const Skills[][10]={
 {TEXT("Bull Rush"),TEXT("Iron Cyclone"),TEXT("Starfall"),TEXT("Rift Cleaver"),TEXT("Parting Cut"),TEXT("Iron Wake"),TEXT("King's End"),TEXT("Quake"),TEXT("Tempest"),TEXT("Blood Harvest")},
 {TEXT("Shield Leap"),TEXT("Bash"),TEXT("Vanguard"),TEXT("Retribution"),TEXT("Shield Ram"),TEXT("Sidestep"),TEXT("Sovereign Bell"),TEXT("Hound's Chase"),TEXT("Oathbreaker"),TEXT("Aegis")},
 {TEXT("Fireball"),TEXT("Frostbolt"),TEXT("Lightning"),TEXT("Blizzard"),TEXT("Thunderstorm"),TEXT("Inferno"),TEXT("Comet"),TEXT("Blink"),TEXT("Frost Recoil"),TEXT("Emberstride")},
 {TEXT("Flicker"),TEXT("Blade Rain"),TEXT("Shadowstep"),TEXT("Rupture"),TEXT("Ghost Slip"),TEXT("Crosscut"),TEXT("Skyfang"),TEXT("Viper Chain"),TEXT("Black Petal"),TEXT("Knife Fan")},
 {TEXT("Piercing Shot"),TEXT("Volley"),TEXT("Retreat"),TEXT("Hailstorm"),TEXT("Briar Salvo"),TEXT("Cinder Arrow"),TEXT("Barbed Line"),TEXT("Gale Rider"),TEXT("Pinning Shot"),TEXT("Windpiercer")},
 {TEXT("Smite"),TEXT("Consecrate"),TEXT("Renew"),TEXT("Sunfall"),TEXT("Pilgrim's Charge"),TEXT("Judgment"),TEXT("Sanctuary"),TEXT("Reckoning"),TEXT("Radiance"),TEXT("Dawnstep")},
 {TEXT("Soul Lance"),TEXT("Grave Bloom"),TEXT("Siphon"),TEXT("Death Storm"),TEXT("Raise Dead"),TEXT("Corpse Burst"),TEXT("Wraith Step"),TEXT("Soul Drain"),TEXT("Graveyard"),TEXT("Bone Spear")}};
inline const TCHAR* ArtName(int Family,int Id){return Id<10?Skills[Family][Id]:NewArtName(Family,Id);}
inline int ArtBase(int Family,int Id){return Id<10?Id:NewArtBase(Family,Id);}
inline constexpr bool IsBlink(int Family,int Id){return Family==2&&Id==7;}
inline constexpr bool IsShadowstep(int Family,int Id){return Family==3&&Id==2;}
inline constexpr float ShadowReach=2200.f;
// Charges follow the spell through remaps and equipment changes, never a key.
struct FBlinkCharges {
 static constexpr int Max=3;
 int Count=Max;
 float Remaining=0,Interval=0;
 void Spend(float Delay){
  if(Count==Max)Remaining=Interval=Delay;
  --Count;
 }
 void Refund(){
  if(Count<Max&&++Count==Max)Remaining=Interval=0;
 }
 void Tick(float Seconds){
  if(Count==Max)return;
  Remaining-=Seconds;
  while(Count<Max&&Remaining<=0){
   Refund();
   if(Count<Max)Remaining+=Interval;
  }
 }
};
inline const TCHAR* const Regions[]={TEXT("Copperhill"),TEXT("Emberwood"),TEXT("Sunscar Mesa"),TEXT("Rimewatch"),TEXT("Verdant Deep"),TEXT("Nightglass"),TEXT("The Cinder Throne")};
inline const TCHAR* const Lords[]={TEXT("Flintjaw"),TEXT("Briarback"),TEXT("Scourge of Salt"),TEXT("Hailbringer"),TEXT("The Walking Grove"),TEXT("The Hollow Crown"),TEXT("Ashen Sovereign")};
inline constexpr int Floors[]={1,12,26,40,56,72,87,100};
inline int RegionAt(int Level){int I=0;while(I<6&&Level>=Floors[I+1])++I;return I;}
inline const TCHAR* const Tiers[]={TEXT("Copper"),TEXT("Iron"),TEXT("Bronze"),TEXT("Mithril"),TEXT("Adamantite"),TEXT("Obsidian"),TEXT("Dragon")};
inline const TCHAR* const Slots[]={TEXT("Helm"),TEXT("Pauldrons"),TEXT("Cuirass"),TEXT("Gauntlets"),TEXT("Greaves"),TEXT("Weapon")};
inline const TCHAR* const Grades[]={TEXT("Common"),TEXT("Magic"),TEXT("Rare"),TEXT("Legendary")};
inline const char* const Palette[]={"e1dbc9","7dcaff","ffd070","ff9254"};
enum Page { Play, Pause, Options, Bag, Tree, Lab, Confirm, Stats, Chart, Market, Journal, Guild, TitleScreen, Bindings, Conversation, Smithy, Training };
enum Act { Idle, Strike, Roll, Channel, Lunge, Reel, Fall, Draw };
struct Ripple{V Spot;float Radius,Power,Left;int Kind;};
inline const TCHAR* const Affixes[]={TEXT(""),TEXT("Critical chance"),TEXT("Cooldown reduction"),TEXT("Attack & cast speed"),TEXT("Life steal")};
// Values are persistent save keys. New entries go at the end of the catalogue.
enum class LegendId : uint16 {
 None=0, Landslide=1, Breakwater=2, Fuse=3, Knife=4, Stormstring=5, Bell=6, Ferryman=7,
 Vigil=8, Crowflight=9, Hearth=10, Hours=11, Saltwind=12, SloppyToppy=13, Assbringer=14, Frostborn=15
};
struct LegendInfo {
 LegendId Id;
 int Slot,Style;
 const TCHAR *Name,*Short,*Perk;
 const char* Tint;
};
TConstArrayView<LegendInfo> Legends();
struct Gear {
 // Armor style used to be an unused random weapon ID. Keep it independent
 // from the family to avoid changing anyone's equipped appearance on load.
 int Slot=0,Tier=6,Style=0,Level=1,Quality=0,Power=0,Affix=0,Family=0;
 LegendId Relic=LegendId::None;
 bool Smithed=false;
 static int SmithPower(int Tier,int Slot);
 bool CanImprove(int Rank)const;
 bool Bound()const{return Relic==LegendId::SloppyToppy||Relic==LegendId::Assbringer||Relic==LegendId::Frostborn;}
 const LegendInfo* Legend()const;
 void AssignLegend(FRandomStream* Dice=nullptr);
 int Look()const{return Slot==5||!Family?0:1+Tier+7*(Family-1);}
 const TCHAR* FamilyName()const{return Slot==5?TEXT("Weapon"):Family==1?TEXT("Mage"):Family==2?TEXT("Ranger"):TEXT("Plate");}
 const TCHAR* TypeName()const;
 const TCHAR* Series()const;
 FString BaseTitle()const;
 FString Title()const;
 FString BonusText()const;
 static int PreferredArmor(int WeaponStyle);
 static Gear Roll(int Level,bool Rare,int Hunt,int WeaponStyle,FRandomStream& Dice,bool Boss=false);
};
Gear FrostSword();
inline constexpr int SwordSlot(int Index){return Index+1;}
inline const StaffArt& SwordArt(bool Frost,int Index){
 static constexpr StaffArt Powers[2][3]={
  {{TEXT("Cinder Wake"),TEXT("Fan embers 8 m ahead. Burn for 3 s."),14,3.5f,.71f,.43f},
   {TEXT("Bellbreaker"),TEXT("Ring the blade. Expose nearby foes for 4 s."),18,6,.83f,.50f},
   {TEXT("Last Rites"),TEXT("Heal 8% per foe struck below 40% life."),22,7.5f,.92f,.56f}},
  {{TEXT("Winter Teeth"),TEXT("Send out three icy spears. Chill for 4 s."),14,3.5f,.72f,.44f},
   {TEXT("Rime Prison"),TEXT("Root nearby foes in ice for 2 s."),18,6,.84f,.49f},
   {TEXT("Shatter"),TEXT("Consume chill for double cleave damage."),22,7.5f,.92f,.56f}}
 };
 return Powers[int(Frost)][Index];
}
inline constexpr int ForgeRanks[]={1,3,5,7,9,12,15};
struct ForgeQuote {
 Gear Pieces[6];
 int Need[14]={},XP=0,Gate=0,Count=0,BossPower[6]={};
 FString Block;
};
inline const TCHAR* const Families[]={TEXT("Two-handed"),TEXT("Swords"),TEXT("Staves"),TEXT("Daggers"),TEXT("Bows"),TEXT("Maces"),TEXT("Scepters"),TEXT("Shields"),TEXT("Battle staff")};
// One table drives the combat clock, the shaft curves and the damage budget.
// Times are seconds before weapon haste. Recovery may chain at 59 percent.
inline constexpr int GreatswordCount=5;
struct MaceBeat {float Length,Contact,Power;};
inline constexpr MaceBeat MaceCombo[]={
 {.63f,.27f,1.27f}, {.59f,.25f,1.21f}, {.81f,.36f,1.52f}
};
struct Hero {
 int Ledger[32]={},Forage[3]={}; // game, crab, feather
 int Bones=0;
 static constexpr int PackSize=100, StackSize=99, MaterialTypes=14;
 int& Stock(int Id){check(Id>=0&&Id<MaterialTypes);return Id<10?Cargo[Id]:Id<13?Forage[Id-10]:Bones;}
 int Stock(int Id)const{check(Id>=0&&Id<MaterialTypes);return Id<10?Cargo[Id]:Id<13?Forage[Id-10]:Bones;}
 static int Stacks(int Count){return (Count+StackSize-1)/StackSize;}
 int PackUsed()const{
  int N=Items.Num();
  for(int I=0;I<MaterialTypes;I++)N+=Stacks(Stock(I));
  return N;
 }
 bool Fits(std::initializer_list<TPair<int,int>> Changes,int GearDelta=0)const;
 int CanCarry(int Id)const{
  const int N=Stock(Id);
  return FMath::Min(1000000-N,StackSize*(FMath::Max(0,PackSize-PackUsed())+Stacks(N))-N);
 }
 static constexpr int MonkFamily=8;
 int ShieldTraining=0,MonkTraining=0;
#include "GuildHero.inl"
 int Level=1,XP=0,Points=1,StatPoints=3,Kills=0,Coins=0,Marks=0,Flasks=3,ManaPots=2;
 int Roads=1, Refuge=0,Skiff=0;
 int Trades[18]={},Cargo[10]={};
 uint64 Finds[4]={};
 int Order[7][10]={},Nodes[7]={};
 bool Has(int I)const{return !MonkStaff()&&(Nodes[Style()]&(1<<I))!=0;}
 bool CanLearn(int Family,int I)const{
  auto Knows=[&](int Node){return (Nodes[Family]&(1<<Node))!=0;};
  return !Knows(I)&&(!I||Knows(I<3?0:(I==5?3:I-2))||(I==5&&Knows(4)));
 }
 bool Available(int I)const{return CanLearn(Style(),I);}
 // Bits 0..15 store chests, Warden victories and exchange payouts.
 static constexpr int Wardens=127<<2,ReefChart=1<<16,ReefWon=1<<17,StaffGiven=1<<18;
 static constexpr int ReefPinned=1<<25,ReefClosed=1<<26,AshAccepted=1<<27,AshWon=1<<28,AshGiven=1<<29,AshClosed=1<<30,AshPin=MIN_int32;
 int32 FrostJob=0;
 uint8 SwordDisabled[2]={};
 bool FrostBlade()const{return Kit[5].Relic==LegendId::Frostborn&&Kit[5].Quality==3;}
 bool OwnsSword(bool Frost)const{
  const auto Id=Frost?LegendId::Frostborn:LegendId::Assbringer;
  return Kit[5].Relic==Id||Items.ContainsByPredicate([Id](const Gear& G){return G.Relic==Id;});
 }
 bool SwordEnabled(bool Frost,int Index)const{return Index>=0&&Index<3&&!(SwordDisabled[int(Frost)]&(1<<Index));}
 int SwordIndex(int Slot)const{
  const int Index=Slot-SwordSlot(0);
  return (FrostBlade()||AshBlade())&&SwordEnabled(FrostBlade(),Index)?Index:-1;
 }
 bool AshBlade()const{return Kit[5].Relic==LegendId::Assbringer&&Kit[5].Quality==3;}
 bool MonkStaff()const{return Kit[5].Relic==LegendId::SloppyToppy&&Kit[5].Quality==3;}
 bool MonkKnown()const{return (Marks&StaffGiven)!=0;}
 int MonkRank(int I)const{return (Marks>>(19+2*I))&3;}
 bool TrainMonk(int I){
  if(!MonkKnown()||I<0||I>2||Points<=0||MonkRank(I)>=3)return false;
  Marks+=1<<(19+2*I);--Points;return true;
 }
 int Action(int Slot)const{return Slot<0||Slot>=10?-1:MonkStaff()?Slot:Order[Style()][Slot];}
 bool Unlocked(int Family,int Id)const{return Id>=0&&Id<20&&RankOf(Family)>=ArtRank(Family,Id);}
 int BeastKind=0,Bonds=0;
 bool Bonded(int Kind)const{return Kind>=1&&Kind<=3&&(Bonds&(1<<(Kind-1)))!=0;}
 bool Aimed(int Id)const{if(Id>=10)return NewArtAimed(Style(),Id);return (Style()==2&&Id<=6)||Style()==4||(Style()==6&&Id!=6)||(Style()==5&&Id==3);}
 int Cost(int Id)const{if(MonkStaff()&&Id>=0&&Id<10)return MonkArts[Id].Cost;if(Id>=10)return NewArtCost(Style(),Id);if(Style()==0&&Id==1)return 8;constexpr int Costs[]={14,18,22,26,16,21,27,17,23,30};return Costs[Id];}
 float Delay(int Id)const{if(MonkStaff()&&Id>=0&&Id<10)return MonkArts[Id].Delay;if(Id>=10)return NewArtDelay(Style(),Id);constexpr float Times[]={3,4.6f,6.2f,7.8f,4,5.5f,8,5,6.5f,9};return Times[Id];}
 int Training[7]={},Perks[7][3]={},Attributes[5]={};
 float HearthCD=0;
 bool Wears(LegendId Id)const;
 Gear Kit[6]; TArray<Gear> Items;
 void WearTravelClothes(){
  // Use real equipment slots so each first drop replaces its matching piece.
  for(int I=0;I<5;++I){Kit[I].Family=2;Kit[I].Tier=0;}
 }
 Hero(){
  for(auto& Bar:Order)for(int I=0;I<10;I++)Bar[I]=I;
  for(int I=0;I<6;I++)Kit[I].Slot=I;
  WearTravelClothes();
  Kit[5].Tier=0;
  for(int I=1;I<7;I++){Gear G=Kit[5];G.Style=I;Items.Add(G);}
 }
 int Style()const{return Kit[5].Style;}
 int Need()const{return 70+Level*37+Level*Level*2;}
 // Style selects a rig and one of the original loadouts. A bound battle
 // staff uses the two-handed rig but has its own proficiency and talents.
 int EquippedFamily()const{return MonkStaff()?MonkFamily:Style();}
 int& PracticeXP(int Family){
  check(Family>=0&&Family<=MonkFamily);
  return Family==MonkFamily?MonkTraining:Family==7?ShieldTraining:Training[Family];
 }
 static constexpr int PracticeAt(int RankValue){return 70*(RankValue-1)*(RankValue-1);}
 int Practice(int Family)const{
  if(Family<0||Family>MonkFamily)return 0;
  return FMath::Clamp(Family==MonkFamily?MonkTraining:Family==7?ShieldTraining:Training[Family],0,PracticeAt(99));
 }
 int RankOf(int Family)const{int XPValue=Practice(Family);int R=1+int(FMath::Sqrt(double(XPValue)/70.));if(R<99&&XPValue>=PracticeAt(R+1))R++;return FMath::Clamp(R,1,99);}
 int Rank()const{return RankOf(EquippedFamily());}
 bool Shields()const{return Style()==1||Style()==5;}
 float WeaponTempo()const{return .012f*FMath::Min(Rank(),20)+.002f*FMath::Max(Rank()-20,0);}
 float MasteryPower()const{return .025f*FMath::Min(19,Rank()-1)+.005f*FMath::Max(Rank()-20,0);}
 int ShieldArmor()const{return Shields()?RankOf(7)-1:0;}
 int Perk(int I)const{return MonkStaff()?0:Perks[Style()][I];}
 int HP()const{return 100+12*(Level-1)+12*Attributes[1];}
 float Stamina()const{return 100+5*Attributes[4];}
 int Armor()const{int N=Attributes[0]+ShieldArmor()+(Style()==1&&Has(2)?20:0);for(int I=0;I<5;I++)N+=Kit[I].Power;return N;}
 bool Mage()const{return Style()==2||Style()==6;}
 // The original attribute slots stay intact across existing saves.
 // Proficiency still comes from using a weapon, never from stat points.
 int PowerTrait()const{return Mage()?3:Style()==0||Shields()?0:-1;}
 int Damage()const{
  const int Trait=PowerTrait();
  const int Power=24+Kit[5].Power+(Level-1)*3+(Trait>=0?3*Attributes[Trait]:0);
  return FMath::RoundToInt(.8f*Power*(1+.055f*Perk(0)+MasteryPower()+(Has(0)?.18f:0.f)));
 }
 float Mod(int Id)const{float N=Id==2?.001f*Attributes[3]:0;for(auto& G:Kit)if(G.Affix==Id)N+=.014f*(1+G.Quality);return N;}
};
enum class FlintPhase : uint8 { Walk, Brace, Run, Rush, Skid };
struct FlintPursuit {
 FlintPhase Phase=FlintPhase::Walk;
 float Age=0,Stride=0,Recovery=0,Retreat=0,Pressure=0,Reload=0,Leash=0,Stalled=0;
 bool Connected=false,DoubleHit=false;
 V LastFoot=V::ZeroVector;
};
// Only ordinary melee opponents can enter this response to kiting.
// Stage 1 closes, 2 warns, 3 commits, 4 recovers. Stage 0 is standard AI.
struct FPursuit {
 int Stage=0;
 float Clock=0,Duration=0,Distance=0,Width=0;
 float Window=0,Retreat=0,Cooldown=0,Leash=0,Stall=0;
 bool DoubleHit=false,Connected=false;
 V Heading=Front,Origin=V::ZeroVector,Goal=V::ZeroVector,Last=V::ZeroVector;
 float Alpha()const{return Sat(Clock/FMath::Max(Duration,.001f));}
};
struct Unit {
 int Dummy=-1;
 UProceduralMeshComponent* DummyMesh=nullptr;
 FlintPursuit HuntRun;
 FPursuit Chase;
 int Hunt=-1;
 float WildScale=1,WildPoseBlend=0,Decision=0,Alarm=0,PathTime=0;
 V WildGoal=V::ZeroVector;
 bool Wild()const{return ModelId>=64&&ModelId<=67;}
 class UProceduralMeshComponent* DragonMesh=nullptr;
 class UProceduralMeshComponent* MonkMesh=nullptr;
 class UProceduralMeshComponent* AshMesh=nullptr;
 class UProceduralMeshComponent* FrostMesh=nullptr;
 float IceRoot=0;
 float MonkGrip=0;
 int DragonKind=0,DragonMove=0,DragonBeat=0;
 float DragonPhase=0,DragonAge=0,DragonAim=0,DragonLength=0;
 V DragonMouth=V::ZeroVector,DragonTarget=V::ZeroVector,DragonStart=V::ZeroVector;
 float AimHeight()const{return ModelId==64?84:ModelId==65?93:ModelId==66?17:24;}
 UStaticMeshComponent* Quiver=nullptr;
 UStaticMeshComponent* BowString[2]={};
 UStaticMeshComponent* Arrow=nullptr;
 float AirBlend=0,Landing=0,PrevPoseYaw=0,TurnBank=0,AimBlend=0;
 V TravelDir=Front;
 // Display-only body inertia. Never feed this back into the movement capsule.
 V PreviousVelocity=V::ZeroVector,WeightShift=V::ZeroVector,WeightRate=V::ZeroVector;
 float CatchLoad=0,CatchRate=0;
 float Vigil=0;
 float SunBurn=0,SunPower=0,Exposed=0,Poison=0,Barrier=0,Ward=0,Charge=0;
 int Venom=0;
 bool Spent=false;
 AMillWalker* Body=nullptr;
 UStaticMeshComponent* Mesh[18]={}; UStaticMeshComponent* Base[18]={};
 UStaticMeshComponent* Weapon=nullptr;UStaticMeshComponent* Off=nullptr;
 V Home=V::ZeroVector,Aim=V::ZeroVector,Push=V::ZeroVector;
 float SwingCarry=1,SwingImpact=.4f; // Outgoing phase when a buffered basic strike takes over.
 float Yaw=0,HP=100,Max=100,Phase=0,Move=0,Clock=0,Duration=.1,Impact=0,CD=0,Stun=0,Slow=0,Flash=0,React=0,Block=0,Back=0,LastSwing=-10;
 int Type=0,Role=0,Level=1,Group=0,Variant=0,Mode=Idle,Skill=-1;
 FString Epithet;
 int ModelId=-1,SiteId=-1;
 int LastPosedFrame=0;
 float PoseDebt=0;
 bool Hit=false,Aggro=false,Floor=true,Posed=false;
 V Feet()const{return Body->GetActorLocation()-Up*Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();}
 bool Dead()const{return Mode==Fall;}
 bool Wolf()const{return Type==1;}
 bool Boss()const{return Type==3;}
 bool Pursuer()const{
  return Dummy<0&&Hunt<0&&!Wild()&&((Wolf()&&(ModelId==-1||ModelId==9))||(Type==2&&(Role==0||Role==1)));
 }
 bool Flintjaw()const{return Boss()&&(Hunt==2||Group==9007);}
 float Size()const{return Boss()?1.97f:1.f;}
 FString Name()const{if(!Epithet.IsEmpty())return Epithet;return Boss()?TEXT("Flintjaw"):(Wolf()?TEXT("Greyfang"):(Role==2?TEXT("Barrow Hexer"):(Role==1?TEXT("Barrow Guard"):TEXT("Barrow Skeleton"))));}
 void Start(int Action,float Len,float When=0){Mode=Action;Duration=Len;Clock=0;Impact=When;Hit=false;}
 float Alpha()const{return Sat(Clock/Duration);}
};
struct Drop{
 V At;Gear Item;UStaticMeshComponent* Orb;
 int Supply=-1,Quantity=1;
 bool Material()const{return Supply>=0;}
};
struct Chest{V At;UStaticMeshComponent* Lid;float Open=0;};
struct Spark{V P,Velocity;FLinearColor Tint;float Life;float Radius;FString Label;};
struct Bolt{V P,End;float Age,Life,Power,Radius;int Kind;bool Enemy;int Action=-1;float Charge=0;
 V Tip=V::ZeroVector;
 bool HasTip=false;
 // The camera ray and swept collisions continue to start at P. All rendered
 // layers of a hand-launched missile leave the animated socket together.
 V VisualAt(float T)const{
  return P+(End-P)*T+(HasTip?(Tip-P)*(1-Ease(T/.36f)):V::ZeroVector);
 }
 bool Elemental()const{return !Enemy&&(Kind==1||Kind==2||(Kind==0&&(Action<=0||Radius>=400)));}
};
struct Wake{V Inner,Outer;float Life;};
struct Weather{
 V Center;float Damage,Life,Pulse;int Style;int Kind=0;
 int Seal=0;
 TArray<float> Heights;
 bool Fuse=false;
};
struct ShadowCut {
 TWeakObjectPtr<AMillWalker> Victim;
 V Origin;float Power,Delay;
};
struct Sound{TArray<uint8> Bytes;int Channels;};
struct Voice{TWeakObjectPtr<UAudioComponent> Channel;float Left,Volume;bool Music;};
struct OptionSet{
 FIntPoint Size=FIntPoint(1920,1080);
 int Range=3,Grass=3,Sea=3,Mist=3,Breeze=1,Texture=3;
 int Mode=1,Scale=100,Quality=3,Shadows=3,AA=3,Effects=3,FPS=120,Sync=0,FOV=85,Volume=75,Music=50,Sensitivity=100,Invert=0;
 // 0 hides, 1 uses the contextual presentation, 2 shows full detail.
 int LootFloor=0,ShowMaterials=1;
 int XPDrops=1,Objectives=1,ExploreHints=1,TradePanel=1,DamageText=1,LootNames=1;
};
struct HudChoice {
 const TCHAR* Key;
 int OptionSet::*Value;
 const TCHAR* Title;
 const TCHAR* Detail;
 const TCHAR* Context;
};
inline constexpr HudChoice HudSettings[]={
 {TEXT("HudXP"),&OptionSet::XPDrops,TEXT("XP drops"),TEXT("Floating experience gains beside your hero."),nullptr},
 {TEXT("HudObjectives"),&OptionSet::Objectives,TEXT("Objectives"),TEXT("Focus on your pin or contract before regional hunts."),TEXT("Focused")},
 {TEXT("HudHints"),&OptionSet::ExploreHints,TEXT("Help prompts"),TEXT("Show close landmarks and actions within reach."),TEXT("Nearby")},
 {TEXT("HudTrades"),&OptionSet::TradePanel,TEXT("Trades & prayer"),TEXT("Show progress while working and active blessings."),TEXT("Active")},
 {TEXT("HudDamage"),&OptionSet::DamageText,TEXT("Damage numbers"),TEXT("Floating damage at the point of impact."),nullptr},
 {TEXT("HudLoot"),&OptionSet::LootNames,TEXT("Loot labels"),TEXT("Show supplies, nearby gear and distant rare finds."),TEXT("Nearby")}
};
inline constexpr int HudTab=4,OptionTabs=HudTab+1;
inline constexpr int OptionRows[]={0,6,10,14,20,20+int(UE_ARRAY_COUNT(HudSettings))};
inline constexpr int OptionsEnd=100+OptionRows[OptionTabs]*2;
struct Click{FBox2D Bounds;int Code;};
}
struct FRoadGame {
#include "TrainingState.inl"
 void Chatter(int Voice,bool Long=false);
 float LastChatter=-1;
 void WeaveHero(Road::Unit& U);
 void DriveHero(Road::Unit& U);
 void StopFall(Road::Unit& U);
 // Appearance is independent of equipment and never enters the gear archive.
 int ArmorShape=-1,Looks[5]={},TrialLooks[5]={},LookPage=0;
 int ArmorLook(int Slot)const{
  if(CampActive())return Sheet.Kit[Slot].Look();
  return Looks[Slot]?Looks[Slot]:Sheet.Kit[Slot].Look();
 }
 bool Wardrobe=false;
 void LoadLooks(bool NewHero);
 void WearLook(int Id);
 void OutfitProof();
 bool ChaosFall=false;
 void SkinProof();
 int BrowseStyle=-1,InspectSkill=0;
 void LedgerProof();
 // Transient award events never enter the saved hero or the trial snapshot.
 enum class XPKind : uint8 { Character, Weapon, Trade };
 struct FXPDrop {
  XPKind Kind;
  int Id,Amount;
  float Age=0,Flash=1,Visible=0;
  int Lane=-1;
  static constexpr int Lanes=6;
  static constexpr float Hold=1.55f,Life=2.2f;
 };
 TArray<FXPDrop> XPRows;
 void CreditXP(XPKind Kind,int Id,int Amount);
 void AgeXP(float D);
 struct FSupplyRow { int Id,Amount; int Lane=-1; float Age=0,Visible=0,Flash=1; };
 TArray<FSupplyRow> SupplyRows;
 void ShowSupply(int Id,int Amount,FVector At);
 void AgeSupplies(float D);
 int QuarryPage=0;
 FRandomStream FieldRolls;
 void SeaLoot(bool Monster,int Tier,FVector At);
 void TrainWeapon(int Family,int Amount);
// Story, hunt and bellfounder state share this game's lifetime.
#include "QuestApi.inl"
#include "GuildState.inl"
#include "TalkState.inl"
#include "ShoalState.inl"
#include "WildState.inl"
 // Patrol IDs double as offsets after the original 128 sites. Only the first
 // 48 need permanent discovery bits (Copperhill and the six sets of gates).
 struct Company {
  FVector From,To;
  int Tier,Post,Level;
  FString Name,Roles;
  bool Enabled;
  FVector Axis()const{return (To-From).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);}
  FVector Center()const{return Post>=0?From:(From+To)*.5;}
 };
 TArray<Company> Roadside;
 static constexpr int FirstWanderer=48;
 static constexpr int RoamingSite=11;
 int PostStart(int T)const{return CopperFirst+(T?24+(T-1)*4:0);}
 bool IsPost(int Id)const{return CopperFirst>=0&&Roadside.IsValidIndex(Id-CopperFirst)&&Roadside[Id-CopperFirst].Post>=0;}
 bool LoadRoutes(const FString& File,bool Edits);
 void IslesProof();
#include "CapeState.inl"
 AMillMode* Host=nullptr;
 AMillController* PC=nullptr;
 UWorld* W=nullptr;
 Road::Hero Sheet,Original;
 TArray<Road::Unit> Units;
 TArray<Road::Spark> Sparks;
 TArray<Road::Drop> Loot;
 int FocusDrop=-1,PackPage=0;
 float TakeHeld=0;
 bool PassesFilter(const Road::Drop& D)const;
 bool WithinReach(const Road::Drop& D)const;
 int PickupIndex(int* Count=nullptr,int* Position=nullptr)const;
 bool CycleLoot(int Step);
 bool Pickup(int I);
 void DropSupply(int Id,int Quantity,FVector At);
 void StoreOrDrop(int Id,int Quantity,FVector At);
 void HoldPickup(float D);
 int MaterialAt(int Index,int& Quantity)const;
 void PackButton(int Id);
 TArray<Road::Chest> Chests;
 TArray<Road::Bolt> Shots;
 TArray<Road::Weather> Storms;
 TArray<Road::Wake> Edge;
 TMap<FString,Road::Sound> Samples;
 TArray<Road::Voice> Voices;
 TSet<FKey> Held;
 Road::OptionSet Video,Edit;
 Road::FFrameMeter FrameMeter;
 TArray<FIntPoint> Sizes;
 TArray<Road::Click> Buttons;
 FVector2D Cursor=FVector2D(-1,-1);
 FVector Focus=FVector::ZeroVector,Target=FVector::ZeroVector;
 FString Message,Detail,Hint;
 int Menu=Road::Play,Row=0,Tab=0,Selected=0,TrialStyle=0,TrialTier=0,Locked=-1,Prime=-1,Frame=0,Next=-1,Combo=0,TestHits=0;
 float Time=0,Yaw=3,Pitch=-9,Zoom=486,Mana=100,Stamina=100,Parry=0,GuardCD=0,Grace=0,JumpQueue=0,Buffer=0,RollQueue=0,Shake=0,Stop=0,ToastTime=0,ConfirmTime=0,MusicLeft=0,Steps=0,Wind=0,Flight=0,LastDt=.016,CameraRange=486,Refill=0;
 float Cool[10]={};
 Road::FBlinkCharges Blink;
 void AdvanceBlink(float Seconds);
 // Never tie a held cast to the current modifier mask. Its physical key
 // owns the release, including a chord whose modifier comes up first.
 struct FTravelAim {
  FKey Raw;
  int Slot=-1,Family=-1,Art=-1;
  float Since=0;
  bool Queued=false;
  FVector Ray=FVector::ZeroVector;
  TWeakObjectPtr<AMillWalker> Mark;
 } TravelAim;
 struct FTravelPoint {
  FVector Floor=FVector::ZeroVector;
  int Foe=-1;
  bool Clear=false,Short=false;
 };
 bool CanGuide(int Family,int Art)const;
 bool Guiding()const{return TravelAim.Raw.IsValid()&&Time-TravelAim.Since>=.15f;}
 FTravelPoint GuidePoint();
 struct FPole {
  bool Waiting=false,Recast=false,Returning=false;
  float Remaining=3;
 } PoleVault;
 bool VaultAiming()const;
 float VaultRemaining()const{return PoleVault.Remaining;}
 FTravelPoint VaultPoint();
 void VaultTick(float Dt);
 void LowerVault();
 void ReleaseGuide();
 FVector GuidedBranchEnd=FVector::ZeroVector;
 bool GuidedBranch=false;
 TSet<int> SweepHits;
 int Beats=0;
 FKey CycloneKey;
 float SpinTime=0,SpinExit=-1,SpinPeriod=.5f,BoltLock=0,BasicPeriod=1.f,QueuedDraw=0,QuakeAge=10,QuakeYaw=0;
 FVector QuakePoint=FVector::ZeroVector;
 TArray<FVector> QuakeVeins;
 Road::Unit Mannequin;
 FHeroMotion LiveMotion, PreviewMotion;
 bool DirtyPortrait=false,Wet=false;
 float PortraitAngle=26,WakeTimer=0;
 struct WakeRing{ FVector At; float Age,Power; };
 TArray<WakeRing> Waves;
 float FittingTime=0;
 struct ArtEcho{int Id; FVector A,B; float Birth,Life,Yaw;};
 TArray<ArtEcho> ArtEchoes;
 TArray<ArtEcho> SpellWake;
 class UProceduralMeshComponent* PaintLayer=nullptr;
 struct Site {
  int Tier,Kind;
  FVector At;
  FString Name;
  bool Active=false;
  float Refresh=0,RaidReturn=0;
  UStaticMeshComponent* Lid=nullptr;
  float Open=0;
 };
 TArray<Site> Sites;
 struct Interior {
  FVector Floor,Out;
  float Frontage;
  int Role,SiteIndex;
 };
 TArray<Interior> Rooms;
 int Shop=0;
 int NearbyShopDesk()const;
 void ReadRooms();
 void DoorProof();
 TArray<Road::Unit> Merchants;
 UProceduralMeshComponent* Raider=nullptr;
 UProceduralMeshComponent* Salvo=nullptr;
 int RaidSite=-1;
 float RaidHealth=0,HullHealth=0,CannonDelay=0,RaidClock=0,EnemyDelay=0;
 FVector RaiderPos=FVector::ZeroVector;
 struct Cannonball{ FVector A,B;float Life,Age;bool Enemy; };
 TArray<Cannonball> Salvos;
 void Corsairs(float D);
 void CastOff();
 int MarkedSites=0;
 int Region=0,NearSite=-1,Destination=-1,TradeSite=-1,MerchPage=0;
 float SurveyIn=0;
 float SeaDistance=0,SeaYaw=0;
 int HoveredSlot=-1;
 FString Invoice;
 bool AtSea=false;
 struct WarningZone{FVector P;float Remaining,Range,Power;int Tier;};
 TArray<WarningZone> Warnings;
 struct Station { FVector Pos; int Job; float Ready; };
 TArray<Station> Stations;
 TArray<FVector> Vents;
 int Working=-1, WorkTarget=-1;
 float Labor=0;
 UStaticMeshComponent* HandTool=nullptr;
 class UPointLightComponent* HearthGlow=nullptr;
 void ReadStations();
 void FieldTick(float D);
 void StartTrade();
 void CancelTrade();
 void HearthProof();
 void ReadWorld();
 void Survey(float D);
 void StreamCamps();
 void Travel(int Index,bool ByShip=false);
 void Sail(float D,float X,float Y,bool Sprint);
 void Barter(int Code);
 void Challenge(int I);
 bool Discovered(int I)const;
 bool Discover(int I);
 void WorldProof();
 void CaptureGear();
 void Wade(Road::Unit& P,float& Speed,float Dt);
 float Strafe=1;
 TArray<Road::Unit> Servants;
 FVector Lead=FVector::ZeroVector;
 float Scope=0,ShoulderOffset=42,Flick=0,FlickTime=0,Beat=1,Punch=0,Impulse=0,ImpulseSide=0,Flow=0,Counter=0,AfterRoll=0,Brand=0;
 TArray<Road::Ripple> Ripples;
 int Chain=0;
 float ChainLeft=0,Frenzy=0,LinkWait=0;
 bool Credited=false;
 void ChainTick(float D);
 void ChainHit();
 int SwordPanel=0,SwordCast=-1;
 float SwordFlash=0,CastYaw=0;
 int SwordEcho=-1;
 FVector SwordOrigin=FVector::ZeroVector;
 bool CheckSwordSave();
 void SwordAttack(int Index);
 void SwordImpact();
 void SwordButton(int Id);
 class UProceduralMeshComponent* RelicLayer=nullptr;
 void WeaponGlow(const Road::Unit& Holder,FVector Viewer,float Seconds);
 float FlaskAt[2]={-10.f,-10.f};
#include "DashState.inl"
 int SmithTier=0,SmithFamily=0,SmithStyle=0,SmithMask=0,SmithFocus=5,SmithAffix=1;
 int SmithReturn=Road::Guild,SmithShop=0;
 FString SmithNote;
 Road::ForgeQuote SmithQuote()const;
 void SmithButton(int Id);
 bool TickDamage=false;
 TArray<Road::ShadowCut> ShadowCuts;
 float CrowDelay=0;
 FVector CrowAt=FVector::ZeroVector;
 int HourCrits=0;
 bool SaltSpent=false;
 void LegendaryFinisher();
 void LegendaryCut(int I,float Power);
 void LegendaryBlink(FVector Origin);
 void LegendaryMissile(const Road::Bolt& B,int HitId);
 void LegendaryParry();
 void LegendaryKill(int I);
 void LegendaryWeaponTick(float D);
 void ArmorHit(int I,int Amount,bool Crit);
 bool ArmorSave(float Damage);
 void ArmorTick(float D);
 void ArmorRoll();
 bool ArmorAirJump();
 void LegendCue(Road::LegendId Id,FVector At);
 bool ArmorProof();
 bool WeaponProof();
 int BindSlot=-1;
 static constexpr int BindingCount=46;
 FKey BarKeys[BindingCount];
 uint8 KeyMods[BindingCount]={};
 int KeyTab=0,KeyReturn=0,CaptureKey=-1,ConflictKey=-1;
 FKey PendingKey,PendingModifier;
 TSet<FKey> DeferredModifiers;
 uint8 PendingMods=0;
 bool ResetKeys=false;
 TSet<FKey> Modifiers;
 TMap<FKey,FKey> PressedActions;
 int ResolveKey(FKey Raw)const;
 uint8 ModifierBits()const;
 bool IsDefault(int Id)const;
 FString BindingName(int Id)const;
 FString FullKey(int Id)const;
 FString DefaultKey(int Id)const;
 FString PendingKeyText()const;
 void ClearInput();
 void FinishCapture();
 void ApplyKey();
 void SaveKeys();
 void ParseKeys(const FString& Config,bool Legacy);
 bool KeyButton(int Id);
 bool KeyInput(FKey Raw,EInputEvent E);
 void DispatchKey(FKey K,int ActionId);
 void ActionInput(FKey Raw,int Action);
 void KeysProof();
 int Aura=-1;
 float AuraAge=0,AuraPulse=0;
 TMap<int,float> HammerReady;
 class UProceduralMeshComponent* HammerMeshes[3]={};
 float HammerHit[3]={};
 void ForgeHammers();
 void ToggleAura();
 void AuraTick(float D);
 float AlertReach(const Road::Unit& Foe,float Normal)const;
 void RevealDagger(bool Spotted=false);
 FVector HammerHead(int Arm,float Ago=0.f)const;
 void HolyGround(FVector Center,int Code,float Damage,float Life);
 bool InSeal(int Code)const;
 float DrawTime()const{return (Sheet.Has(1)?.52f:.8f)*(Aura==4?.75f:1.f);}
 FString KeyFeedback,LabNote;
 void LoadKeys(bool Defaults=false);
 void BindKey(int Index,FKey Key,uint8 Mods=0);
 FString KeyText(int Index)const;
 void Acquire(bool Reverse);
 bool SoftTarget()const{return Sheet.Mage()||Sheet.Style()==4||Prime>=0||Guiding()||TravelAim.Queued;}
 FVector SwimStart=FVector::ZeroVector;
 float HiddenFor=0;
 struct Workshop{
  int Page=0,Slot=5,Rarity=2,Affix=1,Foe=0,Count=1,Level=1,Amount=10,Harbor=0;
  int Family=0;
  bool EditMonkRank=false;
  Road::Gear MakeGear(int GearSlot,int Tier,int Style)const{
   Road::Gear G;
   G.Slot=GearSlot;G.Tier=Tier;G.Style=Style;G.Family=GearSlot==5?0:Family;
   G.Level=Level;G.Quality=Rarity;G.Affix=Affix;
   G.AssignLegend();
   G.Power=(GearSlot==5?Level+6:Level/3+2)+Rarity*2;
   return G;
  }
  bool PreviewSkills=false,Immortal=false,Endless=false,Instant=false,Passive=false,Freeze=false;
  float Speed=1;
  FVector Origin=FVector::ZeroVector;
  float Yaw=0,Pitch=0,Life=0,Mana=0,Stamina=0;
 } Sandbox;
 // A temporary character alone never grants a skill. Only an explicit
 // preset or the creative preview switch may waive a weapon rank.
 bool PreviewAll()const{return Trial&&Sandbox.PreviewSkills;}
 bool SkillReady(int Family,int Art)const{
  if(Family==Road::Hero::MonkFamily)return Sheet.MonkKnown()&&Art>=0&&Art<10;
  return Family>=0&&Family<7&&Art>=0&&Art<20&&(Sheet.Unlocked(Family,Art)||PreviewAll());
 }
 void ProgressProof();
 void BeginSandbox();
 void SandboxButton(int Id);
 void ClearPractice();
 void ToggleFlight();
 void LaunchShip(int Grade);
 void LeaveTrial();
 void LabProof();
 class UProceduralMeshComponent* Strokes=nullptr;
 UProceduralMeshComponent* Boat=nullptr;
 UProceduralMeshComponent* StoneBurst=nullptr;
 class UPointLightComponent* Flare=nullptr;
 UPointLightComponent* SpellLight=nullptr;
 UPointLightComponent* Softbox=nullptr;
 FVector ImpactPointWS=FVector::ZeroVector;
 FLinearColor LightColor=FLinearColor::White;
 void Effects();
 void ModifyHit(int Index,float& Damage,bool& Crit);
 void OnKill(int Index);
 void OnParry();
 void OnImpact();
 void CycleTarget(float Direction);
 bool SunbreakOff=false;
 bool Proof=false,Trial=false,Flying=false,Guard=false,Snap=true,Done=false,HaveFocus=true;
 void Init(AMillMode* Owner);
 void Update(float D);
 void End();
 void Save(bool Read);
 void GameTick(float D);
 void EnemyTick(int Index,float D);
 bool FlintChase(int Index,float D);
 void PrepareFlintSounds();
 void PreparePursuitSounds();
 void PursuitSound(const Road::Unit& E,int Stage);
 bool Pursue(int Index,float D);
 void FlintSound(const Road::Unit& E,int Cue);
 void Camera(float D);
 void Pose(Road::Unit& U,float D);
 void Input(const FKey& K,EInputEvent E,float Amount);
 void SetPage(int P);
 void Display(AMillHUD* HUD);
 void Button(int Id);
 void SetupOptions();
 void Apply(bool Commit);
 void Change(int I,int Step);
 void Test();
 void TrialBuild(int Tier,int Style);
 void Restore();
 void Dress(Road::Unit& U);
 void Spawn(int Type,int Role,int Level,int Group,float East,float North);
 void Notice(const FString& A,const FString& B=FString(),float Seconds=2.1f);
 FVector Ground(FVector P)const;
 FVector AimPoint(float Range)const;
 bool Visible(FVector A,FVector B)const;
 UStaticMeshComponent* Part(AActor* Owner,int Key);
 void Attack(int Skill);
 void Impact();
 void Hit(int Index,float Damage,FVector Direction,float Force);
 void Hurt(float Power,FVector From,int Index=-1);
 void Burst(FVector P,FLinearColor Tint,int Count,float Force);
 void Area(FVector Center,float Radius,float Damage,int Kind);
 void Reward(int Level,FVector At,bool Rare);
 void DressDrop(Road::Drop& L);
 void DropGear(int Level,FVector At,bool Rare,int Hunt=-1,bool Boss=false);
 void Use();
 void Gain(int XP);
 void Sync();
 void Sound(const TCHAR* Id,float Gain=.5f,bool Theme=false);
 void Audio(float D);
#include "FrontDoor.inl"
#include "LedgerState.inl"
#include "BranchState.inl"
 int BranchArt=-1;
 void BranchImpact(int ArtId);
 void BranchTick(float D);
 void TameBeast();
 bool SeekingBeast(const Road::Unit& Wild)const;
 void CallBeast(int Kind);
 void BringPet();
 void PathsProof();
 TSharedPtr<struct FCoopCamp> Camp;
 float TitleTime=0;
 void TitleCamera(float D);
 int CurrentSlot=1;
 bool SoloOpen=false;
 bool SlotUsed(int Id)const;
 bool SlotInfo(int Id,Road::Hero& Out);
 bool ResetSlot(int Id);
 void ChooseSlot(int Id);
 FString SlotPath(int Id)const;
 void StartSolo();
 bool OpenCamp(bool HostGame,const FString& Address);
 void EnterCamp();
 void LeaveCamp();
 bool CampActive()const;
 bool CampOnline()const;
 bool CampHosting()const;
 bool CampJoining()const;
 FString CampStatus()const;
 FString CampAddress()const;
 float FriendHealth()const;
 float FriendRange()const;
 void CampNet(float D);
 void CampFrame(float D);
 void CampRestart();
 void CampStrike(bool Remote);
 void CampBite();
 void CampProof();
#include "PingApi.inl"
 Road::Unit& CampPrey();
};
