#include "Road.h"

namespace Road {
// One entry per identity. The first match remains the migration default for
// that slot/style. Armor follows the slot across all three wardrobes.
static constexpr LegendInfo Catalogue[]={
 {LegendId::Landslide,5,0,TEXT("The Last Landslide"),TEXT("Fault line"),
  TEXT("Land the third swing to send three eruptions downrange for 55% damage each."),"ff9146"},
 {LegendId::Breakwater,5,1,TEXT("Oath of the Breakwater"),TEXT("Parry wave"),
  TEXT("Perfect parries push foes back within 5 m and expose them for 3s."),"5ee7ff"},
 {LegendId::Fuse,5,2,TEXT("Winter's Fuse"),TEXT("Blink frost trap"),
  TEXT("Blink leaves frost for 3.5s. Fireball detonates it for 120% weapon damage."),"92eaff"},
 {LegendId::Knife,5,3,TEXT("The Second Knife"),TEXT("Shadow echo"),
  TEXT("A strike from behind leaves a shadow that cuts again for 55% after 0.35s."),"db98ff"},
 {LegendId::Stormstring,5,4,TEXT("Stormstring"),TEXT("Chain lightning"),
  TEXT("Full draws chain lightning to two other foes for 50% then 35% damage."),"93cfff"},
 {LegendId::Bell,5,5,TEXT("Pilgrim's Bell"),TEXT("Healing fire"),
  TEXT("Land the third swing to create a circle that heals you and burns foes for 3s."),"ffdc70"},
 {LegendId::Ferryman,5,6,TEXT("The Unpaid Ferryman"),TEXT("Raise the fallen"),
  TEXT("Direct kills raise a skeleton for 12s. Up to three servants at a time."),"68ffd1"},
 {LegendId::Vigil,0,-1,TEXT("The Vigil"),TEXT("First strike mark"),
  TEXT("Mark a full-health foe with a direct hit. Hit again within 5s to slow for 2.5s."),"bddbff"},
 {LegendId::Crowflight,1,-1,TEXT("Crowflight"),TEXT("Roll vortex"),
  TEXT("Roll to leave a vortex. After 0.35s it pulls in non-boss foes within 4.5 m."),"c7a4ff"},
 {LegendId::Hearth,2,-1,TEXT("Last Hearth"),TEXT("Death ward"),
  TEXT("Survive a lethal hit at 1 HP with a 35% max HP barrier for 4s. 90s recharge."),"ffb960"},
 {LegendId::Hours,3,-1,TEXT("Thief of Hours"),TEXT("Steal time"),
  TEXT("Every third direct crit cuts 1.5s from your longest active skill cooldown."),"ffe88c"},
 {LegendId::Saltwind,4,-1,TEXT("Saltwind"),TEXT("Double jump"),
  TEXT("Jump once more in midair. Landing restores your extra jump."),"8affec"}
};
TConstArrayView<LegendInfo> Legends(){return MakeArrayView(Catalogue);}
static bool Matches(const LegendInfo& Entry,const Gear& G){
 return Entry.Slot==G.Slot&&(Entry.Style<0||Entry.Style==G.Style);
}
const LegendInfo* Gear::Legend()const{
 if(Quality!=3)return nullptr;
 // Unique quest relics do not enter the random loot or crafting catalogue.
 static constexpr LegendInfo Staff={LegendId::SloppyToppy,5,0,TEXT("Sloppy Toppy"),TEXT("Monk"),
  TEXT("Two-handed battle staff. Ten monk arts. Open Talents for the monk path."),"dcb796"};
 static constexpr LegendInfo Sword={LegendId::Assbringer,5,0,TEXT("Assbringer"),TEXT("Heart of Adamant"),
  TEXT("Three fire arts. The steel still rings with the last note of Garran's bell."),"ffb464"};
 static constexpr LegendInfo Winter={LegendId::Frostborn,5,0,TEXT("Frostborn"),TEXT("Winter steel"),
  TEXT("Chilling greatsword. Three ice arts awaken in Talents."),"77dffb"};
 if(Relic==Winter.Id)return Matches(Winter,*this)?&Winter:nullptr;
 if(Relic==Sword.Id)return Matches(Sword,*this)?&Sword:nullptr;
 if(Relic==Staff.Id)return Matches(Staff,*this)?&Staff:nullptr;
 for(const auto& Entry:Catalogue)
  if((Relic==LegendId::None||Relic==Entry.Id)&&Matches(Entry,*this))return &Entry;
 return nullptr;
}
void Gear::AssignLegend(FRandomStream* Dice){
 Relic=LegendId::None;
 if(Quality!=3)return;
 // Reservoir selection lets future additions share a slot. With a single
 // candidate the field's existing random sequence is completely unchanged.
 int Candidates=0;
 for(const auto& Entry:Catalogue)if(Matches(Entry,*this)){
  ++Candidates;
  if(Candidates==1||(Dice&&Dice->RandRange(1,Candidates)==1))Relic=Entry.Id;
  if(!Dice)break;
 }
}
Gear FrostSword(){
 Gear Blade;
 Blade.Slot=5;Blade.Style=0;Blade.Tier=3;Blade.Level=55;Blade.Quality=3;
 Blade.Power=86;Blade.Affix=2;Blade.Relic=LegendId::Frostborn;
 return Blade;
}
bool Hero::Wears(LegendId Id)const{
 if(Id==LegendId::Frostborn)return FrostBlade();
 if(Id==LegendId::Assbringer)return AshBlade();
 if(Id==LegendId::SloppyToppy)return MonkStaff();
 for(const auto& Entry:Catalogue)if(Entry.Id==Id)return Kit[Entry.Slot].Legend()==&Entry;
 return false;
}
}

void FRoadGame::LegendCue(Road::LegendId Id,FVector At){
 using namespace Road;
 for(const auto& Entry:Legends())if(Entry.Id==Id){
  const auto Hue=Ink(Entry.Tint);
  Burst(At+Up*29,Hue,13,207);
  if(Video.DamageText&&Sparks.Num()<200)
   Sparks.Add({At+Up*155,Up*75,Hue,.87f,15.f,FString(Entry.Name)});
  Sound(Id==LegendId::Crowflight||Id==LegendId::Saltwind?TEXT("roll"):TEXT("point"),.16f);
  break;
 }
}
