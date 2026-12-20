// Practice targets are session state, never character or quest progress.
struct FPostSettings {
 int Level=1,Pool=0,Start=100,Guard=0;
 bool Fixed=false;
 float Life()const{
  constexpr int Values[]={0,1000,5000,10000,50000,250000};
  return Pool?float(Values[Pool]):float(450+Level*50+Level*Level*4);
 }
} Drill[3];
struct FDrillMeter {
 int Hits=0,Crits=0,Resets=0,Damage=0;
 float Elapsed=0,Idle=0,LastHit=0;
 float DPS()const{return Damage/FMath::Max(1.f,Elapsed);}
 void Advance(float D){
  if(!Hits)return;
  Idle+=D;
  if(Idle>=4.f)Elapsed=LastHit;
  else Elapsed+=D;
 }
 void Add(int Amount,bool Crit,bool Refill){
  if(Idle>=4.f)*this={};
  LastHit=Elapsed;
  Damage+=Amount;Hits++;Crits+=int(Crit);Resets+=int(Refill);Idle=0;
 }
} PracticeMeter;
int Trainer=0;
void SpawnTraining();
void PoseDummy(Road::Unit& U,float D);
void ResetPost(Road::Unit& U);
int NearbyPost()const;
void TrainingButton(int Id);
