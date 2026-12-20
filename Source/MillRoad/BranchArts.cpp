#include "Road.h"
#include "TravelTempo.h"
using namespace Road;

namespace {
enum : uint32 {
 Open=1,Chill=2,Stagger=4,Pull=8,Venom=16,Fatal=32,Finish=64,
 Consume=128,Siphon=256,Reap=512,Judge=1024,AlwaysCrit=2048
};

// All arts use normal Hit for aggro, equipment, XP, stagger and death rewards.
struct FBranchCast {
 FRoadGame& G;
 Unit& P;
 int Code;
 V Forward;
 FLinearColor Hue;
 FBranchCast(FRoadGame& Game,int Id):G(Game),P(G.Units[0]),Code(Id),Forward(Dir(P.Yaw)){
  static const char* const SchoolColors[]={"ff5938","78d7ff","f9c15e","86d2ff","ffba62","f4e2aa","89ffae","fc52ac","85efcd","ffa52e","ffda66","a8fcff","84ffb6","b489ff"};
  Hue=Ink(Code<10&&G.Sheet.FrostBlade()?"8cddff":SchoolColors[Code/5]);
 }
 void Stamp(int Id,V A,V B,float Life=.57f){
  G.ArtEchoes.Add({Id,A,B,G.Time,Life,P.Yaw});
 }
 void Ray(V From,V To,int Kind,float Life=.20f){
  G.Shots.Add({From,To,0,Life,0,0,Kind,false});
 }
 void Ring(V At,float R,int Count=28,bool Inward=false){
  for(int J=0;J<Count;J++){
   V Axis=Dir(P.Yaw+360.f*J/Count);
   V Seed=At+Up*25+Axis*(Inward?R:26.f);
   G.Sparks.Add({Seed,Axis*(Inward?-2.4f:2.4f)*R+Up*(155+64*S(J*5.3)),Hue,.42f,3.2f,{}});
  }
 }
 void Heal(float Life){
  P.HP=FMath::Min(P.Max,P.HP+Life);
 }
 void Power(float MP){
  G.Mana=FMath::Min(100.f,G.Mana+MP);
 }
 void Recover(float Energy){
  G.Stamina=FMath::Min(G.Sheet.Stamina(),G.Stamina+Energy);
 }
 void Haste(float Seconds){G.Frenzy=FMath::Max(G.Frenzy,Seconds);}
 void Ward(float Fraction,float Seconds,int GuardArt=-1){
  P.Barrier=FMath::Max(P.Barrier,P.Max*Fraction);
  P.Ward=FMath::Max(P.Ward,Seconds);
  if(GuardArt>=0){G.BranchCounter=GuardArt;G.BranchCounterTime=Seconds;}
  G.Burst(P.Feet()+Up*100,Hue,26,251);
  G.Sound(TEXT("shield"),.56f);
 }
 void Shock(float Weight){
  G.Punch=FMath::Max(G.Punch,Weight*.54f);
  G.Shake=FMath::Max(G.Shake,Weight);
  G.Sound(TEXT("club"),.47f);
 }
 void Field(V A,float Radius,float Delay,float Period,int Count,float Scale){
  // Only one copy per persistent art, even in an unlimited cooldown trial.
  G.BranchWaves.RemoveAll([&](const FRoadGame::BranchWave& W){return W.Code==Code;});
  G.BranchWaves.Add({A,Radius,Delay,Period,Scale,Code,Count});
 }
 void Step(V Delta){
  if(G.GuidedBranch)Delta=Flat(G.GuidedBranchEnd-P.Feet()).GetClampedToMaxSize(Delta.Size());
  G.ClipDash(P.Feet(),Delta);
  if(Code==18)G.TrailFoes.Reset();
  G.BranchStride=Delta/BranchStepDuration;G.BranchStepTime=BranchStepDuration;
  P.Stun=FMath::Max(P.Stun,.13f);
  G.Sound(TEXT("rush"),.58f);
 }
 void Wound(int I,float Scale,V Delta,float Force,uint32 Flags){
  Unit& E=G.Units[I];
  const bool Mark=E.Exposed>0;
  const int Stacks=E.Venom;
  const float Before=E.HP;
  bool Crit=(Flags&AlwaysCrit)||((Flags&Fatal)&&Mark);
  if((Flags&Finish)&&E.HP<=E.Max*.33f){
   Crit=true;
   Scale*=E.Boss()?1.54f:2.6f;
  }
  if(Flags&Consume)Scale+=Stacks*.46f;
  TGuardValue<bool> SetCrit(G.BranchCrit,Crit);
  G.Hit(I,G.Sheet.Damage()*Scale,(Flags&Pull)?-Delta:Delta,Force);
  if(Flags&Siphon){
   Heal(FMath::Min(P.Max*.11f,(Before-FMath::Max(0.f,E.HP))*.34f));
   Ray(E.Feet()+Up*82,P.Feet()+Up*115,Code==23?5:7);
  }
  if(Flags&Consume){Power(Stacks*6);E.Poison=0;E.Venom=0;}
  if((Flags&Judge)&&Mark)Heal(P.Max*.09f);
  if(E.Dead()){
   if(Flags&Reap)Heal(P.Max*.13f);
   return;
  }
  if(Flags&Open)E.Exposed=FMath::Max(E.Exposed,Code==46?5.f:3.f);
  if(Flags&Chill)E.Slow=FMath::Max(E.Slow,2.7f);
  if(Flags&Venom){E.Poison=4;E.Venom=FMath::Min(5,E.Venom+(Code==33?3:1));}
  if((Flags&Stagger)&&!E.Boss())E.Start(Reel,Code==26?1.5f:.82f);
 }
 int Sweep(V Center,float Radius,float Scale,uint32 Flags=0,float Force=224,float Limit=-1.f){
  int Count=0;
  for(int I=1;I<G.Units.Num();I++){
   Unit& E=G.Units[I];if(E.Dead())continue;
   if((Code==16||Code==18||Code==36)&&((E.Wild()&&!E.Aggro)||E.Body->IsHidden()))continue;
   const V Feet=E.Feet(),Delta=Feet-Center;
   if(Flat(Delta).Size()>Radius+36*E.Size()||FMath::Abs(Delta.Z)>179*E.Size())continue;
   if(Limit> -1&&(Flat(Delta).GetSafeNormal()|Forward)<Limit)continue;
   if(!G.Visible(Center+Up*87,Feet+Up*72))continue;
   // All six Trailblaze stamps belong to one passing flame. Contact
   // shouldn't turn the last stamp into six hits on one enemy.
   if(Code==18){
    const TWeakObjectPtr<AMillWalker> Victim(E.Body);
    if(G.TrailFoes.Contains(Victim))continue;
    G.TrailFoes.Add(Victim);
   }
   Wound(I,Scale,Delta,Force,Flags);Count++;
  }
  return Count;
 }
 // An aimed beam is clipped to the first wall and checks the body capsule,
 // avoiding a best-target lookup or vertical magnetism at long range.
 void Beam(V From,V To,float Width,float Scale,uint32 Flags,int Kind,float Force=290){
  FHitResult Cover;
  if(G.W->LineTraceSingleByChannel(Cover,From,To,ECC_Visibility))To=Cover.ImpactPoint;
  Ray(From,To,Kind,.15f);
  for(int I=1;I<G.Units.Num();I++){
   Unit& E=G.Units[I];if(E.Dead())continue;
   const V Feet=E.Feet();V OnRay,OnBody;
   FMath::SegmentDistToSegmentSafe(From,To,Feet+Up*(E.Wild()?10:27),Feet+Up*(E.Wild()?1.5*E.AimHeight():E.Wolf()?88.:149.*E.Size()),OnRay,OnBody);
   if(V::Distance(OnRay,OnBody)>Width+34*E.Size()||!G.Visible(From,OnBody))continue;
   G.Burst(OnRay,Hue,14,380);
   Wound(I,Scale,To-From,Force,Flags);
  }
 }
 void Arrows(int Count,float Spread,float Scale,int Kind){
  const V From=P.Feet()+Up*137+Forward*41;
  V AimDir=(G.Target-From).GetSafeNormal();
  if(AimDir.IsNearlyZero())AimDir=Forward;
  for(int J=-Count/2;J<=Count/2;J++){
   V To=From+AimDir.RotateAngleAxis(J*Spread,Up)*4000;
   FHitResult Blocker;
   if(G.W->LineTraceSingleByChannel(Blocker,From,To,ECC_Visibility))To=Blocker.ImpactPoint;
   const float Span=Kind==2?.085f:FMath::Clamp(float(V::Dist(From,To)/(Kind==7?3370:5550)),.04f,1.3f);
   G.Shots.Add({From,To,0,Span,G.Sheet.Damage()*Scale,62,Kind,false,Kind==7?0:4});
   if(Kind==7){G.Shots.Last().HasTip=true;G.Shots.Last().Tip=From;}
  }
 }
};
}

void FRoadGame::BranchReset(){
 BranchMove=false;TrailFoes.Reset();
 BranchWaves.Reset();BranchCounter=-1;BranchCounterTime=BranchStepTime=0;
 BranchCrit=false;BranchArt=-1;
}
void FRoadGame::BranchGuard(int Index,float Damage){
 if(BranchCounterTime<=0||Damage<=0)return;
 Unit& P=Units[0];
 if(P.Barrier<=0||P.Ward<=0)return;
 float Absorbed=FMath::Min(Damage,P.Barrier);
 if(BranchCounter==27){
  Mana=FMath::Min(100.f,Mana+FMath::Min(18.f,Absorbed*125.f/P.Max));
  Burst(P.Feet()+Up*115,Ink("89dcff"),14,201);
 }else if(BranchCounter==11&&Index>0&&Units.IsValidIndex(Index)&&!Units[Index].Dead()){
  V Point=Units[Index].Feet()+Up*80;
  Shots.Add({P.Feet()+Up*112,Point,0,.11f,0,0,2,false});
  TGuardValue<bool> Periodic(TickDamage,true);
  Hit(Index,Absorbed*1.5f+.55f*Sheet.Damage(),Point-P.Feet(),630);
 }
}

void FRoadGame::BranchTick(float D){
 auto& P=Units[0];
 if(P.Dead()||Flying||AtSea||CampActive()){BranchReset();return;}
 if(BranchCounterTime>0){
  BranchCounterTime-=D;
  if(P.Ward<=0||P.Barrier<=0||BranchCounterTime<=0){BranchCounter=-1;BranchCounterTime=0;}
 }
 if(P.Mode==Roll&&BranchStepTime>0){
  BranchStepTime=0;
  BranchWaves.RemoveAll([](const BranchWave& Wave){return Wave.Code==16||Wave.Code==18||Wave.Code==36;});
 }
 if(BranchStepTime>0){
  // Ease a short, swept step across the floor. Never teleport through walls.
  float A=BranchStepTime/BranchStepDuration;BranchStepTime=FMath::Max(0.f,BranchStepTime-D);
  float B=BranchStepTime/BranchStepDuration;
  V Step=BranchStride*(BranchStepDuration*(Ease(A)-Ease(B)));
  if(ClipDash(P.Feet(),Step))BranchStepTime=0;
  const auto& Floor=P.Body->GetCharacterMovement()->CurrentFloor;
  if(Floor.IsWalkableFloor()&&Floor.HitResult.ImpactNormal.Z>.5){
   const V Normal=Floor.HitResult.ImpactNormal;
   Step.Z=-(Step|Normal)/Normal.Z;
  }
  FHitResult Block;
  P.Body->AddActorWorldOffset(Step,true,&Block);
  if(Block.bBlockingHit)BranchStepTime=0;
 }
 // Twin spirals stay attached to the actual swept missile, ending at first contact.
 for(const Bolt& B:Shots)if(B.HasTip&&B.Kind==7&&B.Power>0&&!B.Enemy){
  const V Travel=B.End-B.P;
  const V Heading=Travel.GetSafeNormal();
  V Side=(Up^Heading).GetSafeNormal();
  if(Side.IsNearlyZero())Side=Right;
  const V High=Heading^Side;
  const V Point=B.VisualAt(Sat(B.Age/B.Life));
  const float Cycle=B.Age*34;
  const V Rim=Side*S(Cycle)+High*C(Cycle);
  for(int J:{-1,1}){
   const V Offset=Rim*J;
   Sparks.Add({Point+Offset*29,Offset*51+Up*61,Ink(J>0?"cd8aff":"63ffdb"),.145f,5.5f,{}});
  }
  Sparks.Add({Point,Up*33,Ink("f7f4ff"),.08f,8.5f,{}});
 }
 for(int I=BranchWaves.Num()-1;I>=0;I--){
  BranchWave& Wave=BranchWaves[I];
  if((Wave.Delay-=D)>0)continue;
  const BranchWave BeatInfo=Wave;
  if(--Wave.Left==0)BranchWaves.RemoveAtSwap(I);
  else Wave.Delay+=Wave.Period;
  const int K=BeatInfo.Code;
  const V Center=K==5||K==16||K==18||K==29||K==36||K==38?P.Feet():BeatInfo.Point;
  const float R=BeatInfo.Radius,Q=BeatInfo.Scale;
  FBranchCast A(*this,K);
  TGuardValue<bool> IsPulse(TickDamage,K!=38&&K!=45&&K!=16&&K!=36);
  switch(K){
   case 5:case 49:{
    A.Ring(Center,R,16,true);
    int Zaps=0;
    for(int J=1;J<Units.Num();J++){
     Unit& Victim=Units[J];
     if(Victim.Dead()||V::Dist(Victim.Feet(),Center)>R||!Visible(Center+Up*88,Victim.Feet()+Up*69))continue;
     V At=Victim.Feet()+Up*84;
     if(Zaps++<6)A.Ray(At+Up*724+Dir(J*61+Time*175)*177,At,2,.139f);
     A.Wound(J,Q,Victim.Feet()-Center,74,Chill);
    }
    if(Zaps==0)A.Ray(Center+Up*773,Center+Dir(BeatInfo.Left*137)*214,2,.115f);
    Sound(TEXT("thunder"),.22f);
    break;
   }
   case 9:case 66:
    A.Stamp(103,Center+Dir(BeatInfo.Left*137)*155,Center,.38f);
    A.Sweep(Center,R,Q,K==9?Chill:0u,59);
    Burst(Center+Up*31,A.Hue,19,332);break;
   case 16:
    A.Stamp(15,Center,Center);A.Sweep(Center,R,Q,0,412);break;
   case 18:
    A.Stamp(103,Center,Center,.39f);A.Sweep(Center,R,Q,0,63);
    Burst(Center+Up*19,Ink("ff7647"),13,362);break;
   case 28:{
    const V Side=Up^Dir(BeatInfo.Scale);
    for(int J=-3;J<=3;J++){
     const V Foot=Ground(Center+Side*(J*111));
     A.Ray(Foot+Up*14,Foot+Up*(282+46*S(Time*6+J)),J%2?3:5,.34f);
    }
    for(int J=1;J<Units.Num();J++){
     Unit& E=Units[J];if(E.Dead())continue;
     V Near=FMath::ClosestPointOnSegment(E.Feet(),Center-Side*334,Center+Side*334);
     if(V::Dist(Near,E.Feet())>R||!Visible(Center+Up*95,E.Feet()+Up*94))continue;
     A.Wound(J,.33f,E.Feet()-Near,171,Chill|Open);
    }
    break;
   }
   case 29:
    A.Heal(.041f*P.Max);A.Ring(Center,155,15,true);
    A.Stamp(56,Center,Center,.57f);break;
   case 34:
    A.Ring(Center,R,18);A.Sweep(Center,R,Q,Venom|Chill,18);
    Burst(Center+Up*47,Ink("84ee62"),19,293);break;
   case 36:
    A.Stamp(34,Center,Center,.34f);A.Sweep(Center,R,Q,0,1080);
    Burst(Center+Up*83,A.Hue,17,319);break;
   case 38:
    A.Stamp(38,Center,Center,.33f);A.Sweep(Center,R,Q,0,444);
    Sound(TEXT("cut"),.56);break;
   case 45:
    A.Stamp(145,Center,Center);A.Stamp(120,Center,Center);
    A.Sweep(Center,R,Q,Stagger,911);A.Shock(6*Sat(1-V::Dist(P.Feet(),Center)/4120));
    Burst(Center+Up*20,Ink("ff8947"),48,758);Sound(TEXT("crack"),.73);break;
   case 48:
    A.Sweep(Center,R,Q,Chill,39);A.Ring(Center,R,15,true);
    for(int J=0;J<5;J++){
     V Point=Center+Dir(72*J+Time*132)*R*.71f;
     A.Ray(Point+Up*487+Right*114,Point,3,.24f);
    }
    break;
   case 69:
    A.Sweep(Center,R,Q,Chill|Open,90);A.Ring(Center,R,19,true);
    for(int J=0;J<6;J++)A.Ray(Center+Dir(60*J+Time*151)*R,Center+Up*213,7,.31f);
    break;
   default:break;
  }
 }
}

void FRoadGame::BranchImpact(int ArtId){
 const int St=Sheet.Style();
 if(ArtId<10||ArtId>=20||St<0||St>=7||CampActive()||Units[0].Dead())return;
 const int K=St*10+ArtId-10;
 Unit& P=Units[0];FBranchCast A(*this,K);
 const V Pos=P.Feet(),Fwd=Dir(P.Yaw),Hand=Pos+Up*137+Fwd*39;
 const V End=Ground(Target);
 OnImpact();
 auto Cue=[&](int Id,float Life=.5f){A.Stamp(Id,Pos,End,Life);};
 auto Mark=[&](int Id,float Life=.5f){A.Stamp(Id,End,End,Life);};
 auto Flash=[&](V Point){Burst(Point+Up*85,A.Hue,22,363);};
 auto Chime=[&](){Sound(TEXT("rank"),.48f);Flash(Pos);};
 auto Wave=[&](float R,float Q,uint32 Flags=0,float Force=291){
  A.Ring(Pos,R,27,(Flags&Pull)!=0);A.Sweep(Pos,R,Q,Flags,Force);
 };
 auto Slash=[&](int Id,float R,float Q,uint32 Flags=0,float Force=384){
  Cue(Id);A.Sweep(Pos,R,Q,Flags,Force,.06f);
  Burst(Pos+Up*85+Fwd*128,A.Hue,17,319);
 };
 auto Lance=[&](int Id,float Range,float Width,float Scale,int Kind,float Force){
  Cue(Id);V To=Pos+Fwd*Range+Up*98;
  A.Beam(Pos+Up*101,To,Width,Scale,0,Kind,Force);
  for(int I=1;I<=5;I++){
   V Point=Ground(Pos+Fwd*(I*Range/5));
   if(!Visible(Pos+Up*104,Point+Up*49))break;
   A.Stamp(Id==3?103:160,Point,Point,.21f+I*.07f);
  }
 };
 switch(K){
  // Greatsword. Open a target before committing to the execution beat.
  case 0:Slash(9,358,1.31f,Open);A.Haste(4);break;
  case 1:Slash(6,334,2.49f,Fatal,734);A.Shock(4);break;
  case 2:Cue(9);Wave(425,1.89f,Finish|Reap,665);A.Shock(6);break;
  case 3:Lance(5,1130,94,2.f,2,410);Sound(TEXT("thunder"),.58);break;
  case 4:Cue(8);Wave(580,1.22f,Pull|Chill,1780);Sound(TEXT("ice"));break;
  case 5:Cue(12);A.Field(Pos,522,0,.48f,7,.52f);break;
  case 6:Slash(11,270,1.18f,Stagger,672);Sound(TEXT("club"));break;
  case 7:Lance(3,894,142,2.14f,9,1610);A.Shock(5);break;
  case 8:Cue(2);Wave(550,1.97f,Pull|Open,1910);A.Shock(7);break;
  case 9:
   Cue(145);A.Shock(10);Wave(455,2.23f,Stagger,637);
   A.Field(Pos,467,.33f,.37f,7,.38f);
   for(int I=0;I<7;I++)A.Stamp(103,Ground(Pos+Dir(I*360.f/7)*312),Pos,.51f);
   break;
  // Shield. Reflections consume the same limited barrier as normal blocks.
  case 10:Cue(11);A.Ward(.23f,5);A.Recover(43);break;
  case 11:Cue(16);A.Ward(.34f,6,11);A.Ring(Pos,272);break;
  case 12:Cue(19);A.Ward(.40f,6);A.Heal(.19f*P.Max);Chime();break;
  case 13:Slash(13,292,1.81f);Parry=1.15f;GuardCD=0;break;
  case 14:Slash(15,303,1.34f,Open);A.Haste(3.8f);break;
  case 15:Slash(18,350,2.72f,Fatal,749);A.Shock(5);break;
  case 16:Cue(14);A.Step(Fwd*800);A.Field(Pos,295,.166f/MovePlayback,.1f,1,1.78f);break;
  case 17:Cue(16);Wave(553,1.11f,Pull,1660);A.Recover(41);break;
  case 18:
   Cue(0);A.Step(Fwd*1200);A.Field(Pos,226,0,.043f/MovePlayback,6,.58f);Sound(TEXT("ember"));break;
  case 19:Cue(19);Wave(459,1.88f,0,514);A.Heal(.19f*P.Max);A.Haste(5);Chime();break;
  // Dawnkeeper and Aegis. Healing and protection are useful in solo combat.
  case 20:Cue(58);A.Heal(.32f*P.Max);Chime();break;
  case 21:
   Cue(50);A.Beam(Hand,Target,68,2.27f,0,5);
   for(int J:{-1,1})A.Ray(Hand+Right*18*J,Target,5,.23f);
   Flash(Target);Sound(TEXT("crack"),.43);break;
  case 22:
   Mark(53,.63f);HolyGround(End,53,Sheet.Damage()*.42f,4.1f);
   for(int J=0;J<12;J++){
    V Spot=End+Dir(J*137)*(125+J*22);
    A.Ray(Spot+Up*799,Spot,5,.23f+J*.063f);
   }
   break;
  case 23:Cue(57);Wave(457,1.98f,Siphon,333);Chime();break;
  case 24:
   Mark(58);A.Ray(End+Up*1410,End,5,.14f);A.Sweep(End,479,3.04f,0,692);
   A.Heal(.18f*P.Max);Flash(End);A.Shock(5);break;
  case 25:Cue(12);A.Ward(.33f,7);break;
  case 26:Cue(28);A.Stamp(43,Pos,Pos,.87f);Wave(465,1.49f,Chill|Stagger,400);Sound(TEXT("ice"));break;
  case 27:Cue(56);A.Ward(.38f,7,27);break;
  case 28:Mark(121);A.Field(End,161,0,.35f,12,P.Yaw);Sound(TEXT("ice"));break;
  case 29:Cue(58);A.Ward(.49f,6);A.Field(Pos,255,0,.70f,7,0);Chime();break;
  // Daggers. Poison stacks are consumed after the strike, including on kills.
  case 30:Slash(30,251,1.45f,AlwaysCrit);break;
  case 31:Slash(32,280,1.06f,Open|Chill);break;
  case 32:Slash(35,301,2.13f,Finish|Reap,551);break;
  case 33:Cue(37);Wave(284,.94f,Venom,96);break;
  case 34:Mark(63,2.73f);A.Field(End,419,0,.46f,6,.28f);Flash(End);break;
  case 35:Cue(33);Wave(341,1.16f,Consume);break;
  case 36:Cue(34);A.Step(Dir(P.Yaw+90)*Strafe*433);A.Field(Pos,366,.166f/MovePlayback,.1f,1,1.45f);break;
  case 37:Cue(36);Wave(493,1.32f,Pull,1430);break;
  case 38:Cue(38,.32f);Wave(315,1.11f,0,65);A.Field(Pos,355,.172f,.2f,1,1.39f);A.Recover(27);break;
  case 39:Cue(8);Wave(375,1.66f);A.Haste(5.3f);break;
  // Ranger. The fan and the storm arrow use the ordinary swept missile pass.
  case 40:Cue(44);A.Arrows(3,6.1f,.95f,4);break;
  case 41:Cue(49);A.Beam(Hand,Target,25,1.83f,AlwaysCrit,4,589);break;
  case 42:Cue(44);A.Arrows(7,5.25f,.84f,4);break;
  case 43:Cue(48);TameBeast();break;
  case 44:Mark(61);A.Ring(End,445,29,true);A.Sweep(End,445,1.4f,Chill|Pull,1580);break;
  case 45:Mark(43,.69f);A.Ray(Hand,End,4,.23f);A.Field(End,431,.65f,.1f,1,3.45f);break;
  case 46:Mark(64);A.Sweep(End,475,.95f,Open,81);A.Ring(End,471);break;
  case 47:Cue(40);A.Arrows(1,0,2.25f,2);Sound(TEXT("thunder"),.45);break;
  case 48:Mark(43,3.65f);A.Field(End,405,0,.45f,8,.49f);Sound(TEXT("ice"));break;
  case 49:Mark(41,3.2f);A.Field(End,480,0,.45f,7,.68f);break;
  // Mace. Light fields and war chants do not cancel the weapon aura.
  case 50:Slash(50,331,1.65f,Open);break;
  case 51:
   Lance(59,1050,78,2.19f,5,473);
   for(int J:{-1,1})A.Ray(Pos+Up*114+(Up^Fwd)*J*43,Pos+Up*98+Fwd*857,5,.145f);
   break;
  case 52:Cue(57);Wave(451,1.92f,Judge);Chime();break;
  case 53:Cue(58);A.Heal(.26f*P.Max);A.Recover(62);Chime();break;
  case 54:Cue(56);A.Ward(.33f,6);P.Slow=P.Poison=0;P.Venom=0;P.Stun=.47f;break;
  case 55:Cue(19);A.Ward(.34f,7);A.Heal((P.Max-P.HP)*.62f);Chime();break;
  case 56:Cue(16);A.Recover(93);A.Haste(5);A.Ring(Pos,466);Sound(TEXT("club"));break;
  case 57:Mark(53);HolyGround(End,53,Sheet.Damage()*.53f,3.68f);Chime();break;
  case 58:Cue(57);Wave(501,1.91f,Chill,883);A.Shock(6);break;
  case 59:Cue(58);Wave(511,3.34f,0,864);A.Heal(P.Max*.23f);A.Shock(8);Chime();break;
  // Scepter. The minion cap and despawn rules are shared with Raise Dead.
  case 60:case 61:case 62:{
   const int Count=K-59;
   for(int J=0;J<Count;J++){
    const V Spot=Ground(Pos+Dir(P.Yaw+360.f*J/Count)*161);
    if(Visible(Pos+Up*95,Spot+Up*95)){BranchSummon(Spot);A.Stamp(64,Spot,Spot,.73f);}
   }
   if(K==61)A.Ward(.28f,6);
   if(K==62){Cue(66);A.Ring(Pos,431,36,true);}
   Sound(TEXT("crack"),.54f);break;
  }
  case 63:
   Cue(69);A.Arrows(1,0,2.92f,7);Sound(TEXT("thunder"),.54f);
   A.Ring(Hand-Up*36,113,15,true);
   break;
  case 64:{
   float Cost=FMath::Min(P.HP-1.f,P.Max*.14f);
   if(Cost>0){P.HP-=Cost;A.Power(47*Cost/(P.Max*.14f));}
   Cue(9);A.Ring(Pos,286,31,true);Sound(TEXT("hurt"),.41f);break;
  }
  case 65:Mark(61);A.Sweep(End,509,1.74f,Pull|Siphon,1630);A.Ring(End,506,30,true);break;
  case 66:Mark(120);A.Sweep(End,399,1.67f,0,376);A.Field(End,411,.41f,.4f,5,.34f);Sound(TEXT("ember"));break;
  case 67:Mark(64);A.Sweep(End,460,1.24f,Open);Flash(End);break;
  case 68:Mark(63,.83f);A.Sweep(End,441,1.69f,Chill|Venom);A.Ring(End,423);break;
  case 69:Mark(68,3.83f);A.Field(End,445,0,.47f,8,.53f);Sound(TEXT("thunder"),.63f);break;
 }
}
