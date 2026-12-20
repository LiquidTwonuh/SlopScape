// Authored for the flanged head, 68 cm up the shaft. The weapon angles
// describe its arc in player space. The hands follow the turning chest.
// All three curves cross the target at .43, retimed below to the combat clock.
static const StrokeKey MaceCross[]={
 {0,    {44,49,6},   {31,37,-43}, {0,1,-3},    {9,1,1},    {31,-39,-42}, {4,0,-70}},
 {.12,  {86,68,18},  {25,46,-15}, {-5,6,-9},   {34,-1,-5}, {42,-36,-24}, {37,0,-38}},
 {.235, {127,42,28}, {19,50,12},  {-6,7,-12},  {52,-7,-10},{45,-37,-13}, {53,7,-32}},
 {.30,  {119,35,15}, {30,53,15},  {-3,5,-10},  {43,-4,-9}, {36,-42,-13}, {45,6,-42}},
 {.37,  {77,19,-3},  {53,35,8},   {3,1,-11},   {15,5,-4},  {22,-46,-17}, {32,0,-60}},
 {.43,  {10,-10,-19},{61,10,-7},  {7,-2,-13},  {-15,12,1}, {14,-48,-21}, {15,0,-80}},
 {.49,  {-48,-22,-27},{52,4,-17}, {9,-6,-18},  {-43,17,7}, {9,-46,-26},  {-3,-6,-102}},
 {.58,  {-86,-27,-30},{42,3,-22}, {6,-7,-20},  {-56,16,9}, {9,-42,-28},  {-12,-7,-116}},
 {.69,  {-63,-21,-20},{41,5,-24}, {2,-5,-14},  {-35,12,6}, {14,-44,-29}, {-8,0,-96}},
 {.82,  {-3,17,-7},  {38,18,-33}, {0,-2,-8},   {-3,5,2},   {24,-42,-35}, {0,0,-77}},
 {1,    {44,49,6},   {31,37,-43}, {0,1,-3},    {9,1,1},    {31,-39,-42}, {4,0,-70}}
};
// Stay coiled on the shield side. Lead the return with the hips while
// the head drops behind the hand, then lift through the ribs.
static const StrokeKey MaceReturn[]={
 {0,    {-86,-27,-30},{42,3,-22}, {6,-7,-20},  {-56,16,9}, {9,-42,-28},  {-12,-7,-116}},
 {.145, {-99,-37,-29},{38,1,-21}, {-1,-6,-21}, {-54,17,11},{11,-43,-29}, {-21,-5,-112}},
 {.24,  {-104,-40,-16},{42,1,-19},{-3,-5,-21}, {-47,16,9}, {13,-45,-26}, {-26,-4,-106}},
 {.335, {-87,-32,3}, {50,9,-17},  {3,-4,-19},  {-29,13,8}, {14,-46,-19}, {-36,0,-90}},
 {.43,  {-30,5,14},  {58,31,-9},  {9,-1,-16},  {2,9,3},    {20,-46,-15}, {-48,0,-63}},
 {.50,  {28,27,25},  {53,40,4},   {8,4,-11},   {28,3,-3},  {34,-44,-14}, {-12,2,-46}},
 {.595, {83,49,29},  {32,49,14},  {3,6,-6},    {46,-6,-9}, {42,-41,-11}, {32,4,-34}},
 {.68,  {108,58,22}, {23,43,8},   {-2,4,-6},   {37,-4,-8}, {41,-38,-16}, {36,3,-36}},
 {.83,  {72,59,12},  {28,40,-23}, {-2,2,-4},   {20,1,-3},  {36,-38,-30}, {16,0,-53}},
 {1,    {44,49,6},   {31,37,-43}, {0,1,-3},    {9,1,1},    {31,-39,-42}, {4,0,-70}}
};
// Load over the shoulder and drive down. Pitch passes through vertical
// without a yaw flip. The grip stays high while the head passes the face.
static const StrokeKey MaceCrown[]={
 {0,    {83,49,29},  {32,49,14},  {3,6,-6},    {46,-6,-9}, {42,-41,-11}, {32,4,-34}},
 {.115, {41,99,22},  {20,40,37},  {-4,5,-9},   {35,-9,-7}, {44,-38,-16}, {44,10,-33}},
 {.225, {3,146,16},  {12,27,54},  {-8,3,-4},   {22,-17,-3},{41,-40,-12}, {40,10,-39}},
 {.29,  {-5,137,9},  {20,23,55},  {-4,2,-3},   {15,-15,-2},{36,-41,-12}, {34,6,-45}},
 {.34,  {-6,103,2},  {36,21,49},  {2,0,-5},    {7,-9,-1},  {30,-42,-12}, {18,4,-55}},
 {.385, {-7,48,-5},  {52,20,36},  {7,-1,-9},   {0,3,0},    {24,-44,-13}, {3,0,-65}},
 {.43,  {-7,-21,-12},{57,19,16},  {12,-2,-17}, {-8,16,2},  {20,-46,-15}, {-10,0,-73}},
 {.49,  {-9,-49,-15},{53,14,2},   {13,-3,-24}, {-14,24,4}, {16,-48,-16}, {-14,-3,-81}},
 {.57,  {-11,-52,-14},{49,13,-1}, {10,-3,-23}, {-16,23,5}, {16,-48,-16}, {-13,-3,-82}},
 {.66,  {-5,-37,-8}, {44,17,-6},  {4,-2,-17},  {-8,17,3},  {23,-43,-22}, {-7,0,-75}},
 {.82,  {23,18,2},   {37,32,-27}, {0,0,-7},    {6,6,1},    {29,-41,-33}, {4,0,-70}},
 {1,    {44,49,6},   {31,37,-43}, {0,1,-3},    {9,1,1},    {31,-39,-42}, {4,0,-70}}
};

StrokeKey SampleMace(int Index,float Phase){
 const auto& BeatData=Road::MaceCombo[Index];
 const float Contact=BeatData.Contact/BeatData.Length;
 // The impact can fall between rendered frames. Ease the first few
 // centimetres of follow-through so hit stop catches the head on target.
 // Return to the authored curve before a new attack can take over.
 const float Past=Phase-Contact;
 if(Past>0&&Past<.105f)Phase=Contact+Past*Ease(Past/.105f);
 if(Index==0)return Stroke(MaceCross,.43,Phase,Contact);
 if(Index==1)return Stroke(MaceReturn,.43,Phase,Contact);
 return Stroke(MaceCrown,.43,Phase,Contact);
}

// Release the planted stance more gradually, including the legs. At the
// .59 combo gate it is still loaded and by .79 it is ready for guard.
float MaceRecovery(float Phase){return 1-Ease((Phase-.58f)/.25f);}

// A queued return picks up the outgoing pose, including the position of
// the shield. A late tap after recovery blends in from the live idle pose.
float MaceMotion(const Road::Unit& U,float Phase,StrokeKey& Key){
 Key=SampleMace(U.Variant,Phase);
 const float Gather=Ease(Phase/.19f);
 const float Carry=MaceRecovery(U.SwingCarry)*(1-Gather);
 if(Carry>0){
  const StrokeKey Old=SampleMace((U.Variant+2)%3,U.SwingCarry);
  const float Share=Carry/(Gather+Carry);
  for(auto Field:{&StrokeKey::Ang,&StrokeKey::Grip,&StrokeKey::Shift,&StrokeKey::Spine,&StrokeKey::GuardHand,&StrokeKey::Flares})
   Key.*Field=Mix(Key.*Field,Old.*Field,Share);
 }
 return (Gather+Carry)*MaceRecovery(Phase);
}
