#pragma once
#include "CoreMinimal.h"

namespace Road {
namespace PathBook {
// Weapon-local IDs remain stable across loadouts and existing saves.
// The two starters sit outside the paths. Every other ID occurs exactly once.
struct School {
 const TCHAR* Name;
 int Arts[6];
};
inline constexpr int Gates[]={2,4,7,11,16,23};
inline constexpr School Schools[][3]={
 {{TEXT("Executioner"),{10,4,6,9,11,12}}, {TEXT("Stormbrand"),{13,2,5,8,14,15}}, {TEXT("Breaker"),   {16,3,17,7,18,19}}},
 {{TEXT("Bastion"),    {10,6,9,11,2,12}}, {TEXT("Duelist"),   {13,5,3,14,8,15}}, {TEXT("Vanguard"),  {16,4,7,17,18,19}}},
 {{TEXT("Elementalist"),{2,3,4,5,9,6}},    {TEXT("Dawnkeeper"),{10,11,7,12,13,14}},{TEXT("Aegis"),    {15,8,16,17,18,19}}},
 {{TEXT("Assassin"),   {2,10,5,11,6,12}}, {TEXT("Venom"),     {3,13,7,14,8,15}}, {TEXT("Dancer"),    {4,16,9,17,18,19}}},
 {{TEXT("Marksman"),   {10,2,8,11,9,12}}, {TEXT("Trapper"),   {13,6,14,5,15,16}},{TEXT("Stormbow"),  {17,3,7,4,18,19}}},
 {{TEXT("Crusader"),   {10,4,5,11,7,12}}, {TEXT("Warden"),    {2,13,6,14,9,15}}, {TEXT("Herald"),    {16,3,17,8,18,19}}},
 {{TEXT("Summoner"),   {4,10,5,11,8,12}}, {TEXT("Warlock"),   {13,2,14,9,15,16}},{TEXT("Hexer"),     {17,6,18,7,3,19}}}
};

struct Technique {
 const TCHAR* Name;
 int Motion; // Pose reference only. Combat always resolves the original ID.
 int Mana;
 float Cooldown;
 bool Aim;
 const TCHAR* Tip;
};
inline constexpr Technique Extra[][10]={
 { // Greatsword
  {TEXT("Red Oath"),   3,14,4.f,false,TEXT("Expose foes for 3s and gain attack speed for 4s.")},
  {TEXT("Headsman"),   6,21,5.f,false,TEXT("Swing through exposed enemies for a guaranteed critical hit.")},
  {TEXT("Last Toll"),  9,30,9.f,false,TEXT("Crit foes at 33% life or less. Each kill restores 13% life.")},
  {TEXT("Storm Cut"),  3,13,3.f,false,TEXT("Send a line of lightning through enemies ahead.")},
  {TEXT("Chain Gale"), 8,22,6.f,false,TEXT("Drag foes into reach and chill them for King's End.")},
  {TEXT("Thunderhead"),8,32,10.f,false,TEXT("Call down a lightning storm around you.")},
  {TEXT("Hilt Strike"),4,10,3.f,false,TEXT("Stagger ordinary foes in front of you with the sword hilt.")},
  {TEXT("Landslide"),  3,17,5.f,false,TEXT("Tear a furrow through the ground, pushing foes back.")},
  {TEXT("Anvil Fall"), 7,24,7.f,false,TEXT("Slam the ground to pull enemies inward and expose them.")},
  {TEXT("Crater"),     7,33,11.f,false,TEXT("Split the earth. Tremors keep striking the impact zone.")}
 },{
  // Sword and shield
  {TEXT("Brace"),      9,12,5.f,false,TEXT("Shield 23% life for 5s and regain 43 stamina.")},
  {TEXT("Thorns"),     9,21,8.f,false,TEXT("Raise a barrier for 6s. Return absorbed blows to the attacker.")},
  {TEXT("Holdfast"),   2,30,12.f,false,TEXT("Restore 19% life and shield another 40% for 6s.")},
  {TEXT("Riposte"),    3,12,4.f,false,TEXT("Cut forward, then hold block to catch an incoming blow.")},
  {TEXT("Flashpoint"), 8,17,5.f,false,TEXT("Expose enemies ahead and gain attack speed.")},
  {TEXT("Final Proof"),8,25,7.f,false,TEXT("Land a heavy critical strike against exposed foes.")},
  {TEXT("Skirmish"),   7,12,3.f,false,TEXT("Dash up to 8 m and catch nearby enemies in a sweeping cut.")},
  {TEXT("Muster"),     6,19,5.f,false,TEXT("Pull enemies into sword range and recover 41 stamina.")},
  {TEXT("Trailblaze"), 4,23,7.f,false,TEXT("Charge up to 12 m, leaving a trail of fire.")},
  {TEXT("Bannerfall"), 6,31,11.f,false,TEXT("Strike all around you. Heal 19% life and gain haste for 5s.")}
 },{
  // Staff
  {TEXT("Kindling Light"),5,16,5.f,false,TEXT("Mend 32% of your life with a flash of holy light.")},
  {TEXT("Sunbeam"),       2,13,3.f,true, TEXT("Pierce a line of enemies with a ray of holy light.")},
  {TEXT("Mercy Rain"),    3,21,7.f,true, TEXT("Bless the ground. Its light heals you and burns enemies.")},
  {TEXT("Halo"),          5,24,8.f,false,TEXT("Burn nearby foes. Heal 34% of damage, up to 11% life per foe.")},
  {TEXT("Daybreak"),      6,32,11.f,true,TEXT("Call down a radiant blast and restore 18% life.")},
  {TEXT("Wardglass"),     1,15,5.f,false,TEXT("Shield 33% of your maximum life for 7s.")},
  {TEXT("Ice Ring"),      8,18,5.f,false,TEXT("Chill nearby foes and stagger ordinary enemies for 1.5s.")},
  {TEXT("Spellguard"),    4, 0,13.f,false,TEXT("Absorbed hits return up to 18 mana each while warded.")},
  {TEXT("Prism Wall"),    3,23,8.f,true, TEXT("Raise a wall of light that chills and exposes those crossing it.")},
  {TEXT("Star Mantle"),   6,34,13.f,false,TEXT("Shield 49% life for 6s and recover life in seven pulses.")}
 },{
  // Dual daggers
  {TEXT("Nightfall"),  5,13,3.f,false,TEXT("Strike ahead with a decisive critical cut.")},
  {TEXT("Black Mark"), 3,16,5.f,false,TEXT("Expose and slow foes ahead for a finishing strike.")},
  {TEXT("Deathwish"),  8,23,7.f,false,TEXT("Crit foes at 33% life or less. Each kill restores 13% life.")},
  {TEXT("Serpent Oil"),9,14,4.f,false,TEXT("Coat nearby foes in three stacks of venom for 4s.")},
  {TEXT("Miasma"),     1,20,7.f,true, TEXT("Place a toxic cloud that slows and poisons enemies.")},
  {TEXT("Antidote"),   8, 7,6.f,false,TEXT("Consume poison for extra damage and 6 mana per stack.")},
  {TEXT("Scissor Kick"),4,10,3.f,false,TEXT("Sidestep and knock enemies out of your path.")},
  {TEXT("Ribbon Blade"),8,15,5.f,false,TEXT("Pull nearby foes into a circle of blades.")},
  {TEXT("Waltz"),      5,18,5.f,false,TEXT("Cut twice in a circle and regain 27 stamina.")},
  {TEXT("Last Dance"), 8,25,9.f,false,TEXT("Slash in all directions and gain attack speed.")}
 },{
  // Longbow
  {TEXT("Split Shot"), 4,11,2.f,true, TEXT("Fire three arrows in a spread. Close in to focus the volley.")},
  {TEXT("Hunter's Eye"),9,19,5.f,true,TEXT("Fire a piercing arrow that scores critical hits.")},
  {TEXT("Barrage"),    4,26,7.f,true, TEXT("Loose seven arrows in a single volley.")},
  {TEXT("Tame Beast"), 1,15,6.f,false,TEXT("Tame a wild beast at half life within 8 m. Tab to spare it on the first hit. Recast to recall.")},
  {TEXT("Snare"),      6,16,5.f,true, TEXT("Draw foes together and slow them in the trap.")},
  {TEXT("Powder Keg"), 5,21,6.f,true, TEXT("Set a keg at the chosen spot. It explodes after 0.65s.")},
  {TEXT("Pack Hunt"),  8,25,8.f,true, TEXT("Expose foes for 5s to help you and your companion focus fire.")},
  {TEXT("Thunderbolt"),9,14,3.f,true, TEXT("Launch an arrow charged with lightning.")},
  {TEXT("Snow Squall"),3,20,6.f,true, TEXT("Chill enemies caught in a swirling ice storm.")},
  {TEXT("Tempest Bow"),1,31,10.f,true,TEXT("Call lightning down repeatedly on the chosen ground.")}
 },{
  // Mace
  {TEXT("Holy Wrath"), 0,12,3.f,false,TEXT("Expose a group of enemies ahead with a sweeping blow.")},
  {TEXT("Crossfire"),  7,18,5.f,false,TEXT("Send a line of searing light through the ranks ahead.")},
  {TEXT("Crusade"),    7,26,8.f,false,TEXT("Smash nearby foes and heal 9% life per exposed enemy hit.")},
  {TEXT("Steward"),    2,16,6.f,false,TEXT("Restore 26% life and 62 stamina together.")},
  {TEXT("Iron Faith"), 6,21,8.f,false,TEXT("Shield yourself, resist hits briefly and clear poison and slow.")},
  {TEXT("Last Stand"), 6,29,12.f,false,TEXT("Shield 34% life and recover 62% of your missing life.")},
  {TEXT("War Horn"),   2,14,6.f,false,TEXT("Restore 93 stamina and gain attack speed for 5s.")},
  {TEXT("Beacon"),     3,19,6.f,true, TEXT("Light a holy field that heals you and sears enemies.")},
  {TEXT("Bell Strike"),5,23,7.f,false,TEXT("Slow enemies around you with a ringing shockwave.")},
  {TEXT("High Noon"),  8,32,11.f,false,TEXT("Unleash holy light around you and recover 23% life.")}
 },{
  // Scepter
  {TEXT("Grave Call"), 4,15,6.f,false,TEXT("Summon a servant without needing a fresh corpse.")},
  {TEXT("Bone Wall"),  4,23,8.f,false,TEXT("Raise two servants and shield 28% life for 6s.")},
  {TEXT("Legion"),     8,35,14.f,false,TEXT("Call three servants to your side.")},
  {TEXT("Eldritch Blast"),0,10,2.f,true,TEXT("Hurl a bolt of eldritch force along your aim line.")},
  {TEXT("Blood Pact"), 7, 0,10.f,false,TEXT("Trade up to 14% life for up to 47 mana. Leaves at least 1 life.")},
  {TEXT("Void Rift"),  2,21,6.f,true, TEXT("Pull foes into a rift and drain their life.")},
  {TEXT("Soulfire"),   5,29,9.f,true, TEXT("Scorch a group of enemies with spectral fire.")},
  {TEXT("Curse"),      1,13,4.f,true, TEXT("Expose every enemy inside the curse for 3s.")},
  {TEXT("Wither"),     3,19,6.f,true, TEXT("Slow and poison the enemies in a chosen area.")},
  {TEXT("Black Sun"),  8,32,10.f,true,TEXT("Haunt an area with a chilling storm that exposes foes.")}
 }
};

inline constexpr bool ValidFamily(int Family){return Family>=0&&Family<7;}
inline constexpr bool IsNew(int Family,int Art){return ValidFamily(Family)&&Art>=10&&Art<20;}

// Verify all unlock paths at compile time, including accidental duplicates
// that would make an action unavailable while leaving every row populated.
constexpr bool Complete(){
 if(UE_ARRAY_COUNT(Schools)!=7||UE_ARRAY_COUNT(Extra)!=7)return false;
 for(int Family=0;Family<7;Family++){
  bool Seen[20]={};
  for(const School& Row:Schools[Family]){
   if(!Row.Name||!Row.Name[0])return false;
   for(int Id:Row.Arts){
    if(Id<2||Id>=20||Seen[Id])return false;
    Seen[Id]=true;
   }
  }
  for(const Technique& Info:Extra[Family]){
   if(!Info.Name||!Info.Name[0]||!Info.Tip||!Info.Tip[0])return false;
   if(Info.Motion<0||Info.Motion>=10||Info.Cooldown<=0||Info.Mana<0||Info.Mana>100)return false;
  }
 }
 return true;
}
static_assert(Complete(),"Every path must contain six distinct unlocks with valid spell data.");
}

inline constexpr const TCHAR* PathTitle(int Family,int PathIndex){
 return PathBook::ValidFamily(Family)&&PathIndex>=0&&PathIndex<3?PathBook::Schools[Family][PathIndex].Name:TEXT("");
}
inline constexpr int PathArt(int Family,int PathIndex,int Index){
 return PathBook::ValidFamily(Family)&&PathIndex>=0&&PathIndex<3&&Index>=0&&Index<6
  ?PathBook::Schools[Family][PathIndex].Arts[Index]:-1;
}
inline constexpr int ArtPath(int Family,int Art){
 if(PathBook::ValidFamily(Family)&&Art>=2&&Art<20)
  for(int P=0;P<3;P++)for(int Id:PathBook::Schools[Family][P].Arts)if(Id==Art)return P;
 return -1;
}
inline constexpr int ArtRank(int Family,int Art){
 if(!PathBook::ValidFamily(Family)||Art<0||Art>=20)return 100;
 if(Art<2)return 1;
 for(const auto& Row:PathBook::Schools[Family])
  for(int J=0;J<6;J++)if(Row.Arts[J]==Art)return PathBook::Gates[J];
 return 100;
}
inline constexpr const TCHAR* NewArtName(int Family,int Art){
 return PathBook::IsNew(Family,Art)?PathBook::Extra[Family][Art-10].Name:TEXT("");
}
inline constexpr const TCHAR* NewArtTip(int Family,int Art){
 return PathBook::IsNew(Family,Art)?PathBook::Extra[Family][Art-10].Tip:TEXT("");
}
inline constexpr int NewArtBase(int Family,int Art){
 return PathBook::IsNew(Family,Art)?PathBook::Extra[Family][Art-10].Motion:Art;
}
inline constexpr int NewArtCost(int Family,int Art){
 return PathBook::IsNew(Family,Art)?PathBook::Extra[Family][Art-10].Mana:0;
}
inline constexpr float NewArtDelay(int Family,int Art){
 return PathBook::IsNew(Family,Art)?PathBook::Extra[Family][Art-10].Cooldown:0.f;
}
inline constexpr bool NewArtAimed(int Family,int Art){
 return PathBook::IsNew(Family,Art)&&PathBook::Extra[Family][Art-10].Aim;
}

static_assert(ArtRank(4,13)==2&&ArtPath(4,13)==1,"The beast must be available on entering Trapper.");
static_assert(ArtRank(6,13)==2&&ArtPath(6,13)==1,"Eldritch Blast opens the Warlock path.");
}
