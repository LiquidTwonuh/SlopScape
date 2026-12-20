#include "Road.h"
using namespace Road;

// Patrol camps. Layout units are centimetres. The +X approach
// faces the trail. Leave the central six metres and both exits traversable.
// The road shoulders were surveyed against the baked Walk.field colliders.
void FRoadGame::OutpostArt(int Post,FVector Center,FVector Face,int Tier)
{
 const V Along=Flat(Face-Center).GetSafeNormal();
 if(Along.IsNearlyZero())return;
 const V Across=V::CrossProduct(Up,Along);
 const double Facing=Along.Rotation().Yaw;
 enum Fixture {
  Watch=69*32, Palisade, Standard, SailTent, Stores,
  BoneGate=70*32, Rubble, Keep
 };
 auto SetProp=[&](Fixture Prop,double X,double Y,double Turn=0.,double Factor=1.){
  const int Key=Tier?int(Prop)+(150-69+(Tier-1)*2)*32:int(Prop);
  if(!Host->Parts.Contains(Key))return;
  const V BasePoint=Ground(Center+Along*X+Across*Y);
  auto* Piece=Part(Host,Key);
  Piece->SetWorldTransform(FTransform(FRotator(0,Facing+Turn,0),BasePoint,V(Factor)));
  Piece->SetCullDistance(Prop==Watch||Prop==Keep?31500.f:Prop==Stores?13200.f:22300.f);
 };
 if(Tier>0){
  // Road lies to +X. The 6 m central aisle and the approach to the chest
  // stay open. Each footprint is authored in local space and draped onto
  // the terrain, with a fixed budget of eight non-colliding props.
  struct FPlacementRule{Fixture Item;int X,Y,Turn,Percent;};
  static constexpr FPlacementRule Plans[6][4][8]={
   { // Emberwood. Foxglove Toll, Cider Press, Redleaf Pens, The Old Kiln.
    {{Watch,193,-512,14,103},{SailTent,-302,489,-72,87},{Standard,395,-312,16,105},
     {Palisade,380,450,-18,97},{Palisade,106,594,-91,84},{Stores,-275,-438,66,96},{Standard,-492,237,9,76}},
    {{SailTent,-182,-504,90,98},{SailTent,191,-519,94,83},{Watch,-375,379,-27,86},
     {Stores,-73,395,-70,97},{Stores,164,410,-113,81},{Standard,379,392,-13,94},{Palisade,-469,-163,-8,83}},
    {{BoneGate,447,0,0,104},{Palisade,178,535,81,97},{Palisade,-110,533,94,94},
     {Palisade,-401,457,115,91},{SailTent,-339,-392,49,88},{Stores,38,-482,67,85},{Standard,255,-453,34,92}},
    {{Keep,-418,-463,19,102},{Rubble,-490,58,-5,98},{Rubble,-307,465,-38,99},
     {Rubble,42,545,92,99},{Rubble,412,417,-31,83},{Stores,119,-462,88,92},{Standard,407,-354,4,109}}
   },
   { // Sunscar Mesa. Sunspoke Gate, Spice Caravan, Scorpion Pit, Salt Treasury.
    {{Keep,271,486,-38,94},{Watch,277,-518,48,95},{Standard,469,-212,8,93},
     {Standard,469,212,-8,93},{SailTent,-325,-437,47,91},{Stores,-351,347,-35,78},{Rubble,-261,583,90,94}},
    {{SailTent,-396,-362,34,83},{SailTent,-83,-508,89,84},{SailTent,252,-465,112,74},
     {SailTent,161,479,-83,100},{Stores,-236,438,-49,95},{Standard,-472,217,17,94},{Standard,441,-298,16,86}},
    {{BoneGate,-450,0,0,101},{Rubble,-225,-514,96,86},{Rubble,104,-482,70,95},
     {Rubble,415,438,-15,98},{Rubble,161,553,-90,78},{Standard,419,-281,13,98},{Stores,-145,432,-73,92}},
    {{Keep,-280,532,-28,105},{Keep,-452,-429,36,79},{Rubble,96,501,-71,92},
     {Rubble,375,-493,24,103},{Stores,-19,-464,69,92},{Stores,-478,19,-6,81},{Standard,391,347,-17,119}}
   },
   { // Rimewatch. Icewind Signal, Sled Camp, Whitefang Den, The Split Cairn.
    {{Watch,-195,-434,17,111},{Palisade,291,-479,36,105},{Palisade,-439,254,-34,90},
     {SailTent,54,537,-94,101},{Standard,427,343,-21,106},{Stores,-429,-116,9,77}},
    {{SailTent,-305,-449,63,91},{SailTent,-308,457,-62,89},{Palisade,101,597,87,91},
     {Palisade,370,468,32,98},{Stores,33,-438,93,83},{Stores,285,-437,96,81},{Standard,417,-287,12,93}},
    {{BoneGate,412,0,0,104},{Rubble,240,-488,52,103},{Rubble,-88,-530,90,97},
     {Rubble,-389,-383,130,91},{Keep,-384,506,-56,84},{Palisade,71,498,-86,99},{Standard,335,392,-22,87}},
    {{Keep,-41,-487,42,118},{Keep,121,496,-46,94},{Rubble,-482,-384,-46,94},
     {Rubble,-439,447,42,90},{Standard,439,-350,17,102},{Standard,453,305,-16,78}}
   },
   { // Verdant Deep. Firefly Watch, Silk Market, Thorn Nursery, Rain Shrine.
    {{Watch,-378,337,-21,91},{Watch,233,-519,51,84},{Palisade,33,537,-100,91},
     {SailTent,-273,-468,77,80},{Standard,375,355,-37,92},{Standard,103,418,-36,75},{Stores,-455,9,5,89}},
    {{SailTent,-230,484,-69,94},{SailTent,161,532,-108,89},{SailTent,-65,-509,90,105},
     {Standard,441,311,-19,94},{Standard,420,-323,16,92},{Stores,-458,99,1,81},{Stores,242,-402,72,72}},
    {{BoneGate,458,0,0,98},{SailTent,24,-504,84,85},{Palisade,-337,-414,139,98},
     {Palisade,-504,-126,9,94},{Palisade,-500,179,-2,99},{Palisade,-328,453,-51,99},{Stores,122,431,-74,104}},
    {{Keep,-516,340,-26,91},{Rubble,-398,-341,41,91},{Rubble,-86,-499,86,86},
     {Rubble,236,-426,118,95},{Standard,448,347,0,113},{Standard,191,459,-20,89},{Standard,-49,529,-43,67}}
   },
   { // Nightglass. Prism Spires, Mirror Court, Wolf Lantern, Lost Observatory.
    {{Watch,-84,-480,35,104},{Watch,-84,480,-35,104},{Standard,360,-363,30,121},
     {Standard,360,363,-30,121},{Rubble,-479,-266,-20,96},{Rubble,-479,266,20,96}},
    {{SailTent,98,-500,78,97},{SailTent,98,500,-78,97},{Keep,-409,-366,31,87},
     {Keep,-409,366,-31,87},{Stores,-453,0,5,73},{Standard,426,-348,15,96},{Standard,426,348,-15,96}},
    {{BoneGate,430,0,0,101},{Watch,-355,-391,28,88},{Rubble,-128,526,95,106},
     {Rubble,191,510,77,103},{Standard,-435,282,-6,121},{Palisade,71,-507,80,97},{Stores,-450,-27,-5,85}},
    {{Keep,-435,31,-18,112},{Keep,178,-525,56,84},{Keep,350,447,-79,78},
     {Rubble,-236,-468,58,89},{Rubble,-222,510,-61,96},{Standard,487,-223,25,84},{Standard,496,179,-22,84}}
   },
   { // Cinder Throne. Slag Rampart, Coal Train, Ash Vents, The Black Anvil.
    {{Keep,272,-503,19,96},{Rubble,-35,-532,86,91},{Rubble,-362,-428,112,94},
     {Watch,-241,447,-42,102},{Palisade,257,484,-58,114},{Standard,414,306,-7,91},{Standard,-478,-114,16,89}},
    {{Watch,201,471,-89,87},{SailTent,-316,403,-43,92},{Palisade,-413,-345,142,82},
     {Stores,-181,-475,88,96},{Stores,50,-472,101,93},{Stores,275,-458,86,104},{Standard,427,-276,18,97}},
    {{BoneGate,439,0,0,103},{BoneGate,-438,0,180,88},{Rubble,-102,-512,87,115},
     {Rubble,213,-466,61,84},{Rubble,-103,504,-97,101},{Rubble,192,466,-76,81},{Standard,415,403,-7,91}},
    {{Keep,-270,-511,36,119},{Keep,-270,548,-36,105},{Rubble,120,-515,78,93},
     {Rubble,120,515,-78,93},{Standard,377,-376,19,123},{Standard,377,376,-19,123},{Stores,-458,0,2,85}}
   }
  };
  if(Tier<=6&&Post>=0&&Post<4)for(const auto& Prop:Plans[Tier-1][Post]){
   if(Prop.Percent)SetProp(Prop.Item,Prop.X,Prop.Y,Prop.Turn,Prop.Percent*.01);
  }
  return;
 }
 switch(Post){
 case 0: // Twin signal towers guard the sea road.
  SetProp(Watch,376,-456,12);
  SetProp(Watch,401,465,-8,.82);
  SetProp(Palisade,93,-582,83);
  SetProp(Palisade,-178,-556,105);
  SetProp(Palisade,92,584,88);
  SetProp(SailTent,-431,270,-26);
  SetProp(Standard,462,241,-6);
  SetProp(Stores,-438,-156,34);
  SetProp(Stores,183,-459,68,.76);
  break;
 case 1: // A sailcloth bivouac beneath a single tall lookout.
  SetProp(Watch,-488,17,5,1.08);
  SetProp(SailTent,30,-540,79,1.04);
  SetProp(SailTent,37,517,-98,.87);
  SetProp(Stores,-316,-345,56);
  SetProp(Palisade,392,-460,24);
  SetProp(Palisade,424,429,-19,.85);
  SetProp(Standard,448,-274,18,1.1);
  SetProp(Standard,-355,307,5,.8);
  break;
 case 2: // Bone collectors use the mammoth arch as a trophy rack.
  SetProp(BoneGate,407,0);
  SetProp(Rubble,306,-406,46);
  SetProp(Rubble,253,423,-68);
  SetProp(Palisade,-32,542,-93);
  SetProp(Rubble,-194,-502,105);
  SetProp(SailTent,-474,6,7);
  SetProp(Stores,-283,331,-65,.9);
  SetProp(Standard,-65,-462,62);
  break;
 case 3: // Roofless hill fort. The fallen wall is a second approach.
  SetProp(Keep,-383,-355,21);
  SetProp(Rubble,-426,53,-3);
  SetProp(Rubble,1,-524,81);
  SetProp(Rubble,372,-375,28);
  SetProp(Standard,413,-226,9);
  SetProp(Rubble,431,399,-12);
  SetProp(Rubble,211,593,-74);
  SetProp(Rubble,-106,591,-99,.8);
  SetProp(Stores,-316,395,-74);
  SetProp(Standard,-306,194,-6,.8);
  break;
 }
}
