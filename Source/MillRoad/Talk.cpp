#include "Road.h"
#include "Story.h"
using namespace Road;
namespace {
struct FLocalSpeaker {
 const TCHAR *Name,*Job,*Service,*A,*B,*Lines[3];
 float Hz,Cps;
 int Portrait=-1;
 const TCHAR* Thanks=nullptr;
};
constexpr FLocalSpeaker Village[]={
 {TEXT("Nell"),TEXT("Mill Road exchange"),TEXT("Open exchange"),TEXT("How do I get afloat?"),TEXT("What's that noise?"),
 {TEXT("Mind the step! Last sailor dropped a week's pay between those boards.\nIf you find a coin with a hole in it, that's his."),
 TEXT("Six logs and twenty-five silver for your first skiff. Order it here, then\nhead out past the shallows. Your boat will meet you in deep water."),
 TEXT("That's the mill. When the wheel stops at night, I wake up. Can't sleep\nwithout that old thing knocking.")},211,37},
 {TEXT("Bram"),TEXT("Blacksmith"),TEXT("Visit the forge"),TEXT("Can you temper this?"),TEXT("Who made that bell?"),
 {TEXT("Set it down here. Yes, on the burn mark.\nThat's what the last fellow asked, too."),
 TEXT("One ingot. Two lumps of coal. Put the weapon in your hand before\nyou ask me to temper it. I won't guess which one you mean."),
 TEXT("My girl did. First thing she ever cast. Cracked it clean through\ntrying to wake the whole watch. Worked, though.")},98,23},
 {TEXT("Pip"),TEXT("General goods"),TEXT("Browse goods"),TEXT("Packing for the road?"),TEXT("What's in the box?"),
 {TEXT("You saw the sign, then? I painted both sides.\nFolks used to walk straight past on the way back."),
 TEXT("Trail meals first. Eat one on the road when you're hurt. If you're\nshort on silver, catch a fish and take it to the inn."),
 TEXT("Genuine sea glass. Nell says it's the bottoms of bottles.\nI say those bottles spent a good long time at sea.")},251,43},
 {TEXT("Orla"),TEXT("Wayfarer Inn"),TEXT("Rest or cook"),TEXT("What's for supper?"),TEXT("Any news from the watch?"),
 {TEXT("Come warm those hands. Leave the mud where it falls.\nIf I wanted clean floors I'd have opened a shop on the moon."),
 TEXT("Bring me a fish and we'll make two trail meals. One for the road,\none for the moment you get hungry before you even leave town."),
 TEXT("Rook needs rations for the sentries. Tell him I said to eat one\nhimself. He'll say he's eaten. Ask him when.")},167,29},
 {TEXT("Iris"),TEXT("Apothecary"),TEXT("Browse remedies"),TEXT("What's growing here?"),TEXT("Why the blue glass?"),
 {TEXT("Count to three before you uncork anything.\nThat's how long it takes me to see what you've picked up."),
 TEXT("Feverleaf. The stems stain everything they touch. Harvest it at\nthe herb beds if you want to try brewing your own remedies."),
 TEXT("Mana vials. I used to label them in ink, but nobody stops to read\na label when there's a wolf climbing up their leg.")},192,33},
 {TEXT("Rook"),TEXT("Slayer master"),TEXT("View contracts"),TEXT("How do orders work?"),TEXT("What about the watch?"),
 {TEXT("Hear that bell? One strike for the change of watch.\nTwo if there's trouble. If it keeps ringing, come find me."),
 TEXT("One order at a time. Start on patrol. When you've earned a harder\nhunt, you'll see it in the ledger. Come back to claim your pay."),
 TEXT("The east gallery fell. Check the watch, deal with the Hollow Sexton\nand bring two trail meals. Orla at the inn can help with the food.")},129,26},
#include "IslesDialogue.inl"
#include "ShareDialogue.inl"
};
#include "QuestDialogue.inl"
// Append the seven witnesses after the established residents so their
// existing portraits, dialogue and voice sample IDs stay stable.
constexpr int FirstWitness=FRoadGame::ShareVoice;
constexpr int Identity(int Tier,int Role){return Role==8?FirstWitness+Tier:Tier?6+(Tier-1)*8+Role:Role;}
constexpr int VoiceTier(int Voice){return Voice>=FirstWitness?Voice-FirstWitness:Voice<6?0:1+(Voice-6)/8;}
constexpr int VoiceRole(int Voice){return Voice>=FirstWitness?8:Voice<6?Voice:(Voice-6)%8;}
int PortraitKey(int Voice){
 const int Tier=VoiceTier(Voice);
 // Established residents wear their own dye or the one three towns
 // away. The next town's dye keeps every witness distinct at home.
 if(Voice>=FirstWitness)return (170+Tier%6)*32+Village[Voice].Portrait;
 if(!Tier)return 71*32+Voice;
 const int Shape=Village[Voice].Portrait;
 // A few towns have two residents with the same cut. The second
 // wears the dye of a trading partner across the water instead.
 int Ward=Tier-1;
 for(int Earlier=Identity(Tier,0);Earlier<Voice;++Earlier){
  if(Village[Earlier].Portrait==Shape)Ward=(Ward+3)%6;
 }
 return (170+Ward)*32+Shape;
}
}
FString Road::Story::Resident(int Area,int Role){
 return Village[Identity(Area,Role)].Name;
}
// Resolve homes independently of player region, which can lag fast travel.
void FRoadGame::DressSpeakers(){
 static_assert(UE_ARRAY_COUNT(Village)==SpeakerCount);
 for(int& Index:Residents)Index=-1;
 for(int I=0;I<Merchants.Num();++I){
  Unit& Seller=Merchants[I];
  int Voice;
  if(Seller.Group>=610&&Seller.Group<617)Voice=Identity(Seller.Group-610,8);
  else if(Seller.Group>=600&&Seller.Group<607)Voice=Identity(Seller.Group-600,5);
  else{
   if(!Sites.IsValidIndex(Seller.SiteId))continue;
   const Site& Place=Sites[Seller.SiteId];
   const int Role=Place.Kind==6?(Seller.ModelId==32?6:7):Seller.ModelId==32?0:Seller.ModelId-40;
   if(Role<0||Role>7||(!Place.Tier&&Role>=6))continue;
   Voice=Identity(Place.Tier,Role);
  }
  Residents[Voice]=I;
  if(Seller.Mesh[3])if(UStaticMesh* Head=Host->Parts.FindRef(PortraitKey(Voice)))Seller.Mesh[3]->SetStaticMesh(Head);
 }
}
int FRoadGame::TalkFind(int& Voice)const{
 if(Menu!=Play||CampActive()||Flying||AtSea||Units.IsEmpty()||Units[0].Dead()||Working>=0)return -1;
 const V Feet=Units[0].Feet();
 const int Master=NearbyMaster();
 // Both may stand along the same road. Let the player walk up to either.
 for(int T=0;T<7;++T)if(Story::NearGiver(*this,T*10)){
  const int Id=Identity(T,8),I=Residents[Id];
  if(!Merchants.IsValidIndex(I))continue;
  if(Master>=0&&V::DistSquared(Feet,Hunts[Master].Mentor)<=V::DistSquared(Feet,Merchants[I].Home))continue;
  Voice=Id;return I;
 }
 if(Master>=0){
  Voice=Identity(Master,5);
  return Residents[Voice];
 }
 const int Desk=NearbyShopDesk();
 if(Desk>=0){
  const auto& Room=Rooms[Desk];
  Voice=Identity(Sites[Room.SiteIndex].Tier,Room.Role==5?7:Room.Role);
  return Residents[Voice];
 }
 if(WorkTarget>=0)return -1;
 for(int T=0;T<7;++T)for(int Role:{0,6}){
  if(!T&&Role==6)continue;
  const int Id=Identity(T,Role),I=Residents[Id];
  if(I<0)continue;
  const Unit& Seller=Merchants[I];
  if(V::DistSquared(Feet,Seller.Home)<370.*370&&Visible(Feet+Up*135,Seller.Home+Up*135)){
   Voice=Id;return I;
  }
 }
 return -1;
}
void FRoadGame::TalkHint(){
 int Voice;
 if(TalkFind(Voice)<0)return;
 const V Feet=Units[0].Feet();
  if(PickupIndex()>=0)return;
 for(int I=0;I<Chests.Num();++I)if(!(Sheet.Marks&(1<<I))&&V::DistSquared(Feet,Chests[I].At)<310.*310)return;
 Hint=KeyText(10)+TEXT("    Talk to ")+Village[Voice].Name+TEXT("    /    ")+Village[Voice].Job;
}
bool FRoadGame::TalkUse(){
 int Voice;
 const int I=TalkFind(Voice);
 if(I<0)return false;
 Unit& Seller=Merchants[I];
 SetPage(Conversation);
 Talk.Speaker=I;Talk.Voice=Voice;Talk.Tier=VoiceTier(Voice);Talk.Role=VoiceRole(Voice);
 const auto& Person=Village[Voice];
 Talk.Name=Person.Name;Talk.Job=Person.Job;Talk.Service=Person.Service;
 Talk.TopicA=Person.A;Talk.TopicB=Person.B;
 // A witness answering a question or taking a delivery gets the first
 // word. Don't bury their answer under the usual shop greeting.
 const int Spoken=Story::Speak(*this,Talk.Tier,Talk.Role);
 TalkLine(Spoken<0?0:10+Spoken);
 // Frame the living character at the counter. Preserve prior camera collision state.
 Talk.Eye=Host->Eye->GetActorTransform();
 Talk.Fov=Host->Eye->GetCameraComponent()->FieldOfView;
 Talk.HidePlayer=!PC->HiddenActors.Contains(Units[0].Body);
 if(Talk.HidePlayer)PC->HiddenActors.AddUnique(Units[0].Body);
 Talk.OldYaw=Seller.Yaw;Talk.WasHidden=Seller.Body->IsHidden();
 Seller.Body->SetActorHiddenInGame(false);
 V Face=Flat(Units[0].Feet()-Seller.Home).GetSafeNormal();
 if(Face.IsNearlyZero())Face=Dir(Seller.Yaw);
 const V Start=Seller.Home+Up*161;
 const V GazeAt=Seller.Home+Up*143;
 V CameraSpot=Start;float Best=0;
 FCollisionQueryParams Query;
 Query.AddIgnoredActor(Units[0].Body);Query.AddIgnoredActor(Seller.Body);
 for(float Offset:{0.f,28.f,-28.f,56.f,-56.f,90.f,-90.f,180.f}){
  V Try=Start+Face.RotateAngleAxis(Offset,Up)*249;
  FHitResult Hit;
  if(W->SweepSingleByChannel(Hit,Start,Try,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),Query))Try=Hit.Location;
  const float Distance=V::Dist(Start,Try);
  if(Distance>Best){Best=Distance;CameraSpot=Try;}
  if(Best>226)break;
 }
 if(Best>80){
  Seller.Yaw=(CameraSpot-Start).Rotation().Yaw;
  Host->Eye->SetActorLocationAndRotation(CameraSpot,(GazeAt-CameraSpot).Rotation());
  Host->Eye->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2.f*FMath::Atan(118.f/Best)));
 }
 Pose(Seller,0);
 if(Seller.Mesh[3])Talk.Head=Seller.Mesh[3]->GetComponentTransform();
 return true;
}
void FRoadGame::TalkExit(){
 if(Talk.Speaker<0)return;
 Talk.Hush();
 if(Talk.HidePlayer&&Units.Num())PC->HiddenActors.Remove(Units[0].Body);
 Host->Eye->SetActorTransform(Talk.Eye);
 Host->Eye->GetCameraComponent()->SetFieldOfView(Talk.Fov);
 if(Merchants.IsValidIndex(Talk.Speaker)){
  Unit& Seller=Merchants[Talk.Speaker];
  Seller.Yaw=Talk.OldYaw;
  Seller.Body->SetActorHiddenInGame(Talk.WasHidden);
  Pose(Seller,0);
 }
 Talk=FRoadDialogue();
}
void FRoadGame::TalkLine(int Topic){
 Talk.Hush();
 Talk.Topic=Topic;Talk.Shown=Talk.Beats=0;Talk.Delay=Talk.BeatDelay=0;
 if(Topic>=10){
  const int Id=Topic-10;
  const auto& Job=Story::Jobs[Id];
  const auto& Lines=QuestVoices[Id];
  const int Stage=Story::State(*this,Id);
  if(!Stage)Talk.Line=Job.Request;
  else if(Stage==5)Talk.Line=Job.Reply;
  else if((Talk.Role!=Job.Giver||Talk.Tier!=Id/10)&&Lines.Witness)Talk.Line=Lines.Witness;
  else if(Stage==4)Talk.Line=Lines.Return;
  else Talk.Line=Lines.Step[Stage-1];
  return;
 }
 Talk.Line=Village[Talk.Voice].Lines[Topic];
 if(Talk.Role==8&&!Topic){
  const int Job=Story::Offer(*this,Talk.Tier,8);
  if(Job<0)Talk.Line=Village[Talk.Voice].Thanks;
 }
 if(Talk.Role==5){
  const int Order=TaskId();
  if(!Topic&&Order>=0&&Order/5!=Talk.Tier)
   Talk.Line=FString::Printf(TEXT("You've got a contract with %s in %s.\nReturn there to claim it. I can show you the local hunts."),*Hunts[Order/5].Master,*Hunts[Order/5].Name);
  else if(!Topic&&Order>=0)Talk.Line=FString::Printf(TEXT("%s. Aye, I've got it right here.\nYour tally stands at %d of %d. Let me see your ledger."),*TaskName(Order),Sheet.Ledger[QProgress],TaskGoal(Order));
  if(Topic==2&&(Sheet.Ledger[QFinished]&(1<<Talk.Tier)))
   Talk.Line=Talk.Tier?Village[Talk.Voice].Thanks:TEXT("My sentries had hot food last night thanks to you.\nTell Orla I ate mine, too.");
 }
}
void FRoadGame::TalkButton(int Id){
 if(Menu!=Conversation||Talk.Speaker<0)return;
 if(Id==9003){SetPage(Play);return;}
 if(Id==9004){Talk.Shown=Talk.Line.Len();Talk.Hush();return;}
 if(Talk.Topic>=10){
  const int JobId=Talk.Topic-10;
  const int Stage=Story::State(*this,JobId);
  if(Id==9007)TalkLine(0);
  else if(Id==9006){
   if((Stage==0&&Story::Accept(*this,JobId))||(Stage==4&&Story::TurnIn(*this,JobId)))TalkLine(10+JobId);
  }else if(Id==9008&&Stage==5){
   const int Follow=Story::Next(*this,JobId);
   if(Follow>=0&&Follow==Story::Offer(*this,Talk.Tier,Talk.Role))TalkLine(10+Follow);
  }
  return;
 }
 if(Id==9005||(Talk.Role==8&&Id==9000)){
  const int OfferId=Story::Offer(*this,Talk.Tier,Talk.Role);
  if(OfferId<0){
   if(Talk.Role==8)SetPage(Play);
   return;
  }
  TalkLine(10+OfferId);
 }else if(Id==9000){
  if(Talk.Role==5){if(!VisitMaster())SetPage(Play);}
  else {TradeSite=Merchants[Talk.Speaker].SiteId;Shop=Talk.Role==7?5:Talk.Role==6?0:Talk.Role;MerchPage=0;Invoice.Empty();SetPage(Market);}
 }else if(Id==9001||Id==9002)TalkLine(Id-9000);
}
void FRoadGame::TalkInput(FKey K){
 if(K==EKeys::Escape)TalkButton(9003);
 else if(K==EKeys::SpaceBar)TalkButton(9004);
 else if(Talk.Topic>=10){
  if(K==EKeys::BackSpace)TalkButton(9007);
  else if(K==EKeys::Enter||ResolveKey(K)==10){
   const int Id=Talk.Topic-10;
   const int Stage=Story::State(*this,Id);
   if(Stage==0||(Stage==4&&Talk.Tier==Id/10&&Talk.Role==Story::Jobs[Id].Giver))TalkButton(9006);
   else if(Stage==5&&Story::Next(*this,Id)>=0&&Story::Next(*this,Id)==Story::Offer(*this,Talk.Tier,Talk.Role))TalkButton(9008);
   else TalkButton(9003);
  }
 }
 else if(K==EKeys::One)TalkButton(9001);
 else if(K==EKeys::Two)TalkButton(9002);
 else if(K==EKeys::Three&&Talk.Role!=8)TalkButton(9005);
 else if(K==EKeys::Enter||ResolveKey(K)==10)TalkButton(9000);
}
void FRoadGame::TalkTick(float Dt){
 if(Menu!=Conversation||!Merchants.IsValidIndex(Talk.Speaker))return;
 Dt=FMath::Clamp(Dt,0.f,.1f);
 Talk.Elapsed+=Dt;Talk.Delay-=Dt;Talk.BeatDelay-=Dt;
 const float Cps=Village[Talk.Voice].Cps;
 while(Talk.Shown<Talk.Line.Len()&&Talk.Delay<=0){
  const TCHAR Ch=Talk.Line[Talk.Shown++];
  Talk.Delay+=1.f/Cps;
  if(Ch=='.'||Ch=='!'||Ch=='?')Talk.Delay+=.17f;
  else if(Ch==','||Ch=='\n')Talk.Delay+=.075f;
  if(FChar::IsAlnum(Ch)&&Talk.BeatDelay<=0){
   TalkBeat((int(Ch)+Talk.Beats*3+Talk.Topic)%8);
   ++Talk.Beats;Talk.BeatDelay=(3.3f+(Talk.Beats%3)*.21f)/Cps;
   Talk.Nod=1;
  }
 }
 Unit& Seller=Merchants[Talk.Speaker];
 if(auto* HeadPart=Seller.Mesh[3]){
  Talk.Nod*=FMath::Exp(-Dt*13);
  const double T=Talk.Elapsed;
  const V Neck=Seller.Home+Up*151;
  const FQuat Tilt=FRotator(1.9*S(T*3.4)-2.3*Talk.Nod,3.5*S(T*1.55),1.8*S(T*2)).Quaternion();
  const FQuat World=FRotator(0,Seller.Yaw,0).Quaternion();
  const FQuat Delta=World*Tilt*World.Inverse();
  HeadPart->SetWorldLocationAndRotation(Neck+Delta.RotateVector(Talk.Head.GetLocation()-Neck),Delta*Talk.Head.GetRotation());
 }
}
// A glottal source feeds two fixed vowel formants. Pitch curves, a short
// unvoiced attack and differing vowel lengths keep the replies conversational.
void FRoadGame::TalkBeat(int Note){
 const FString Id=FString::Printf(TEXT("talk%dv%d"),Talk.Voice,Note);
 if(!Samples.Contains(Id)){
  auto& Clip=Samples.Add(Id);Clip.Channels=1;
  const auto& Person=Village[Talk.Voice];
  FRandomStream Rand(754+Talk.Voice*41+Note);
  constexpr float Formants[][2]={{770,1220},{410,1970},{340,890},{575,1820},{480,970},{700,1710},{325,2150},{660,1180}};
  const int Count=int(44100*Rand.FRandRange(4.4f,4.95f)/Person.Cps);
  const float Root=Person.Hz*Rand.FRandRange(.89f,1.14f);
  float Partials[15];
  for(int I=1;I<=15;++I){
   const float F=Root*I;
   Partials[I-1]=.4f/I+(.7f*FMath::Exp(-FMath::Square((F-Formants[Note][0])/173.f))
    +.35f*FMath::Exp(-FMath::Square((F-Formants[Note][1])/221.f)))/FMath::Sqrt(float(I));
  }
  Clip.Bytes.Reserve(2*Count);
  float Phase=0,Air=0;
  for(int I=0;I<Count;++I){
   const float T=float(I)/Count;
   Phase+=UE_TWO_PI*Root/44100*(.92f+.14f*S(PI*T)+(Note%2?.09f:-.08f)*T);
   Air=.71f*Air+Rand.FRandRange(-.24f,.24f);
   float Tone=Air*(.08f+.69f*Ease(1-5*T));
   const float Twice=2*C(Phase);
   float Last=0,Harmonic=S(Phase);
   for(float Amp:Partials){
    Tone+=Harmonic*Amp;
    const float NextPartial=Twice*Harmonic-Last;
    Last=Harmonic;Harmonic=NextPartial;
   }
   int16 PCM=FMath::RoundToInt(16000*Ease(10*T)*Ease(3.0f*(1-T))*tanhf(Tone));
   Clip.Bytes.Append(reinterpret_cast<uint8*>(&PCM),2);
  }
 }
 const int Before=Voices.Num();
 // Overlap the decaying vowel with the next consonant. A short ring
 // keeps every live tail reachable when skipping or changing topic.
 auto& NoteChannel=Talk.Syllables[Talk.Beats%3];
 if(NoteChannel.IsValid())NoteChannel->Stop();
 Sound(*Id,.42f);
 if(Voices.Num()>Before)NoteChannel=Voices.Last().Channel;
}
