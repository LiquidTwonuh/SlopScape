// Epic's SKM_Manny_Simple is imported by MannyExport. The original bind pose,
// hierarchy, normals, topology and up to eight influences stay in UE coordinates.
// Additional attachment bones take the wardrobe from its fitting pose to the rig.
namespace Manny {
using namespace MillHeroRig;
using namespace Road;
struct FVertex {
 FVector3f Position,Normal;
 FVector2f UV;
 uint16 Influence[8],Weight[8];
};
static_assert(sizeof(FVertex)==64);
struct FJoint {
 FName Name;
 int32 Parent=-1;
 FTransform Rest;
 int Driver=-1;
};
struct FBody {
 TArray<FJoint> Joints;
 TArray<FVertex> Vertices;
 TArray<uint32> Triangles;
 int Link[20]{};
 FQuat Align[20];
 int Total()const{return Joints.Num()+CountBones;}
 int Find(FName Name)const{return Joints.IndexOfByPredicate([&](const FJoint& B){return B.Name==Name;});}
 FQuat Frame(int C)const{return Align[C]*Joints[Link[C]].Rest.GetRotation();}
 int TailParent(int C)const{
  if(C>20)return Joints.Num()+Bones[C].Parent;
  if(C==20)return Link[2];
  return Link[C];
 }
 FName TailName(int C)const{
  if(C>=20 || C==8 || C==13)return FName(Bones[C].Name);
  return FName(*(FString(TEXT("wear_"))+Bones[C].Name));
 }
 bool Load(){
  TArray<uint8> Bytes;
  if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Manny.mny"))))return false;
  FMemoryReader R(Bytes,true);
  uint32 Magic=0;
  int32 N=0,VCount=0,ICount=0,Sections=0;
  R<<Magic<<N<<VCount<<ICount<<Sections;
  if(R.IsError()||Magic!=0x31594E4D||N!=89||VCount!=48705||ICount!=276534||Sections!=2)return false;
  for(int I=0;I<N;++I){
   auto& B=Joints.AddDefaulted_GetRef();
   int32 Size=0;R<<Size;
   ANSICHAR Text[128]={};
   if(Size<1||Size>=128||R.Tell()+Size+44>R.TotalSize())return false;
   R.Serialize(Text,Size);B.Name=FName(UTF8_TO_TCHAR(Text));
   R<<B.Parent;
   if(B.Parent>=I||B.Parent<(I?0:-1))return false;
   float A[10];R.Serialize(A,sizeof(A));
   B.Rest=FTransform(FQuat(A[3],A[4],A[5],A[6]),V(A[0],A[1],A[2]),V(A[7],A[8],A[9]));
   if(!B.Rest.IsValid())return false;
  }
  if(R.TotalSize()-R.Tell()!=int64(VCount)*sizeof(FVertex)+int64(ICount)*4+Sections*20)return false;
  Vertices.SetNumUninitialized(VCount);
  Triangles.SetNumUninitialized(ICount);
  R.Serialize(Vertices.GetData(),sizeof(FVertex)*VCount);
  R.Serialize(Triangles.GetData(),sizeof(uint32)*ICount);
  for(auto& A:Vertices){
   uint32 Sum=0;
   if(A.Position.ContainsNaN()||A.Normal.ContainsNaN())return false;
   for(int K=0;K<8;++K){
    if(A.Influence[K]>=N)return false;
    Sum+=A.Weight[K];
   }
   if(Sum!=65535)return false;
  }
  for(uint32 I:Triangles)if(I>=uint32(VCount))return false;
  const FQuat Facing=FRotator(0,-90,0).Quaternion();
  for(int C=0;C<20;++C){
   Link[C]=Find(Bones[C].Name);
   Align[C]=Facing;
  }
  // Rig control 2 drives the upper ribcage. The intermediate spine joints
  // follow the actual spine below it. Pauldrons ride the clavicles.
  Link[2]=Find(TEXT("spine_05"));
  Link[8]=Link[4];Link[13]=Link[9];
  for(int C=0;C<20;++C){
   if(Link[C]<0)return false;
   if(C!=8&&C!=13)Joints[Link[C]].Driver=C;
  }
  for(int C:{5,6,10,11,14,15,17,18}){
   const V Axis=Joints[Link[C+1]].Rest.GetLocation()-Joints[Link[C]].Rest.GetLocation();
   const V Sleeve=Bones[C+1].Pivot-Bones[C].Pivot;
   Align[C]=FQuat::FindBetweenNormals(Facing.RotateVector(Axis.GetSafeNormal()),Sleeve.GetSafeNormal())*Facing;
  }
  // Reject incompatible skeleton revisions before indexing the two
  // differently ordered digit chains in Manny's reference skeleton.
  return !R.IsError() && Link[7]==42 && Link[12]==15 &&
         Find(TEXT("index_01_r"))==56 && Find(TEXT("index_01_l"))==17 &&
         Find(TEXT("thumb_01_r"))==59 && Find(TEXT("thumb_01_l"))==24 &&
         Find(TEXT("middle_01_l"))==21 && Find(TEXT("middle_01_r"))==52 &&
         Find(TEXT("pinky_01_l"))==28 && Find(TEXT("pinky_01_r"))==44;
 }
 void AddSkeleton(FReferenceSkeletonModifier& Ref)const{
  for(auto& J:Joints){
   const FTransform Local=J.Parent<0?J.Rest:J.Rest.GetRelativeTransform(Joints[J.Parent].Rest);
   Ref.Add(FMeshBoneInfo(J.Name,J.Name.ToString(),J.Parent),Local);
  }
  for(int C=0;C<CountBones;++C){
   const int Parent=TailParent(C);
   const FTransform Anchor=Parent<Joints.Num()?Joints[Parent].Rest:FTransform(Bones[Bones[C].Parent].Pivot);
   const FName Name=TailName(C);
   Ref.Add(FMeshBoneInfo(Name,Name.ToString(),Parent),FTransform(Bones[C].Pivot).GetRelativeTransform(Anchor));
  }
 }
 bool Ready=false;
 FBody(){Ready=Load();}
};
const FBody& Body(){static FBody Data;return Data;}


// Clothing is already a complete outfit. Remove the old generic hands and
// sewn-in dummy limbs, keeping shaped garments, closures, plates and boots.
struct FKit {
 static constexpr uint32 Arms[7]={0x553125,0x553125,0x553125,0x2a3d57,0x1a2f30,0x231d2e,0x2b1c29};
 static constexpr uint32 Legs[7]={0x5c3a2d,0x3b343a,0x4c2f29,0x2a3d57,0x1a2f30,0x231d2e,0x2b1c29};
 static constexpr uint32 Tunic[7]={0xe3bc84,0x625451,0xce935f,0x2c3b58,0x425037,0x363040,0x50302a};
 static constexpr uint32 Pants[14]={0x69412f,0x342844,0x393824,0x362f49,0x392338,0x232034,0x451527,
                                   0x53362e,0x413337,0x492c21,0x35303b,0x363724,0x2b2333,0x38252a};
 static constexpr uint32 Gloves[14]={0x694633,0x4b3840,0x543325,0x4c3c51,0x452642,0x252234,0x502029,
                                    0x5e3c2c,0x4a3432,0x543724,0x3d3342,0x422d32,0x262535,0x4a2623};
 int Shoulder,Glove,Leg,Head,Chest;
 static uint32 Cloth(int Model,bool Fore){
  if(Model>=57)return Fore&&Model<60?0xce935f:Tunic[Model-57];
  if(Model>=50)return Gloves[Model-50];
  return Fore&&Model==6?0x472929:Arms[Model];
 }
 static bool Match(FColor C,uint32 Value){
  const FColor Key(Value>>16,(Value>>8)&255,Value&255);
  // Fast and cooked static mesh builders may round an sRGB channel.
  return FMath::Abs(int(Key.R)-C.R)<=1 && FMath::Abs(int(Key.G)-C.G)<=1 && FMath::Abs(int(Key.B)-C.B)<=1;
 }
 bool Remove(int Part,FColor C,FVector3f P)const{
  // The old open helms contained a shared doll head. Keep the hats, hair
  // and eye inlays and let the real head fill the opening under the coif.
  if(Part==3&&Head<=1){
   if(Match(C,0xc27a54)||Match(C,0x462a21))return true;
   if(Match(C,0x553125)&&P.X>10.f&&P.Z<165.f)return true;
  }
  if(Part==2 && Match(C,0xc27a54))return true;
  if(Part==1 && Chest==0 && Match(C,0x5c3a2d))return true;
  // The original red kit has grey spherical joint fillers. The separate
  // enamel cop and poleyn stay on the moving elbow and kneecap.
  if((Part==5||Part==9)&&Glove==6&&Match(C,0x3f3943)&&P.Z>109)return true;
  if((Part==13||Part==16)&&Leg==6&&Match(C,0x3f3943)&&P.Z>42)return true;
  if(Part==6||Part==10)return true;
  if(Part==12||Part==15)return Leg>=50||Match(C,Legs[Leg]);
  if(Part==4||Part==8||Part==5||Part==9){
   const bool Fore=Part==5||Part==9;
   const int M=Fore?Glove:Shoulder;
   if(M>=50&&M<57)return false;
   return Match(C,Cloth(M,Fore));
  }
  return false;
 }
 FColor Tint(const FVertex& P,int Driver)const{
  const bool Hand=Driver==7||Driver==12;
  const bool Lower=Driver==6||Driver==11;
  const bool Upper=Driver==5||Driver==10;
  uint32 Dye=Leg>=50?Pants[Leg-50]:Legs[Leg];
  if(Hand)Dye=Glove>=50?Gloves[Glove-50]:Glove==6?0x443442:Arms[Glove];
  else if(Upper||Lower) Dye=Cloth(Lower?Glove:Shoulder,Lower);
  const float H=P.Position.Z;
  if(H>151.f && FMath::Abs(P.Position.X)<11)return FColor(9,8,17);
  if(Hand && Glove==6){
   // The back of the glove reads as blackened steel while the palm and
   // individual articulations are lined in warmer leather.
   Dye=(P.Normal.X*P.Position.X)>12.f?0x392c38:0x2e2127;
  }
  if(!Hand&&!Lower&&!Upper && Leg<7)Dye=Leg==6?0x241e30:Legs[Leg];
  // The shoulders, waist and boot tops sit under metal or layered fabric.
  // Use a baked falloff under each seam to keep the cel material legible.
  const float Shade=Hand?(.76f+.28f*FMath::Abs(P.Normal.X)):
      Upper||Lower?(.83f+.24f*FMath::SmoothStep(96.f,125.f,H)):
      (.49f+.42f*FMath::SmoothStep(47.f,64.f,H)*(1-FMath::SmoothStep(74.f,93.f,H)));
  return FColor(uint8((Dye>>16)*Shade),uint8(((Dye>>8)&255)*Shade),uint8((Dye&255)*Shade));
 }
};
int PartFor(const FBody& M,const FVertex& P){
 int B=P.Influence[0];
 while(B>0&&M.Joints[B].Driver<0)B=M.Joints[B].Parent;
 return M.Joints[B].Driver;
}
// These seams land *inside* a cuirass, boot or helmet. In particular, never
// show the sample's mannequin face or robotic chest over a custom outfit.
bool Exposed(const FVertex& P,const FKit& Kit){
 const float Z=P.Position.Z,X=FMath::Abs(P.Position.X);
 return (Z>33.f && Z<100.f) || (X>13.f && Z>83.f && Z<150.f) ||
        (Z>144.f && (Kit.Head<2||Z<156.f) && X<10.f);
}


// Resolve the wrist and the pole of the knuckles separately. A wrist can
// point down a forearm without the knuckles being parallel to the handle.
static void Grip(const FBody& M,TArray<FTransform>& Out,const TArray<FTransform>& CS,
                 int C,FVector Shaft,bool Closed){
 const bool R=C==7;
 const int Hand=M.Link[C];
 const auto& H=CS[C];
 const V Wrist=H.GetLocation();
 const V Center=H.TransformPosition(V(12.1,R?40.9:-40.9,82.7)-Bones[C].Pivot);
 const V Along=(Center-Wrist).GetSafeNormal();
 const V Hint=V::VectorPlaneProject(H.GetRotation().RotateVector(Front),Along).GetSafeNormal();
 Shaft=V::VectorPlaneProject(Shaft,Along);
 const double Certainty=FMath::SmoothStep(.28,.82,Shaft.Size());
 if((Shaft|Hint)<0.)Shaft=-Shaft;
 const V Rail=FMath::Lerp(Hint,Shaft.GetSafeNormal(),Certainty).GetSafeNormal();
 const V Outward=(Along^Rail)*(R?-1.:1.);
 const auto& J=M.Joints;
 const int Index=R?56:17,Middle=R?52:21,Pinky=R?44:28,Thumb=R?59:24;
 auto Pos=[&](int K){return J[K].Rest.GetLocation();};
 const V Source=(Pos(Index)+Pos(Pinky)+Pos(Middle)*2.)*.25-Pos(Hand);
 const FQuat A=FRotationMatrix::MakeFromXY(Source,Pos(Index)-Pos(Pinky)).ToQuat();
 const FQuat B=FRotationMatrix::MakeFromXY(Along*9.+Outward*(Closed?3.2:.4),Rail).ToQuat();
 const FQuat Palm=B*A.Inverse();
 Out[Hand]=FTransform(Palm*J[Hand].Rest.GetRotation(),Wrist);
 // A relaxed casting hand follows the original finger spread. For a grip,
 // close each phalanx using the imported articulation and segment lengths.
 for(int K=Hand+1;K<=Hand+19;++K){
  const int Parent=J[K].Parent;
  const auto& Old=J[K].Rest;
  FTransform Next=Old.GetRelativeTransform(J[Parent].Rest)*Out[Parent];
  if(Closed){
   const int Digit=K>=Thumb&&K<Thumb+3?K-Thumb:R?(K-Hand-2)%4:K<Thumb?(K-Hand-2)%4:(K-Thumb-4)%4;
   const bool IsThumb=K>=Thumb&&K<Thumb+3;
   if(Digit>=0&&Digit<3){
    const V Base=Next.GetLocation();
    const V Finger=Digit==2?(Pos(K)-Pos(K-1)):(Pos(K+1)-Pos(K));
    const V Radial=V::VectorPlaneProject(Base-Center,Rail);
    const V GripPath=Digit==0?Along*3.55+Outward*1.85:Digit==1?Along*3.60-Outward*1.12:-Outward*3.2+Along*1.4;
    const V ThumbPath=Digit==0?-Outward*3.-Along*2.3:Digit==1?-Outward*3.8+Along*.7:-Outward*1.8+Along*3.5;
    V Target=(IsThumb?ThumbPath:GripPath)-Radial;
    if(IsThumb)Target+=Rail*(Digit==0?1.2:-1.);
    const FQuat Delta=Palm*FQuat::FindBetweenNormals(Finger.GetSafeNormal(),Palm.UnrotateVector(Target).GetSafeNormal());
    Next.SetRotation(Delta*Old.GetRotation());
   }
  }
  Out[K]=Next;
 }
}

TArray<FTransform> LocalPose(const Unit& U,int Style,const TArray<FTransform>& CS){
 const auto& M=Body();
 const auto& J=M.Joints;
 TArray<FTransform> Out;
 Out.SetNumUninitialized(M.Total());
 const FQuat Facing=FRotator(0,-90,0).Quaternion();
 auto Place=[&](int I,int C,const V& To){
  Out[I]=FTransform(CS[C].GetRotation()*M.Align[C]*J[I].Rest.GetRotation(),To);
 };
 Out[0]=FTransform(Facing);
 for(int C=0;C<20;++C){
  if(C!=8&&C!=13)Place(M.Link[C],C,CS[C].GetLocation());
 }
 // Manny's head joint sits inside the cranium. Helmets still pivot at
 // the top of the neck using wear_head, just as in the approved motion.
 Place(M.Link[3],3,CS[3].TransformPosition(V(-1.1,0,5.8)));
 // Keep Manny's intermediate spine moving beneath the chest, and allow the
 // lower neck to follow the rib cage while the head turns independently.
 for(int I=2;I<=8;++I){
  const V P=Facing.RotateVector(J[I].Rest.GetLocation());
  const V D=P-V(2.3,0,.9);
  const int A=I<7?0:2,B=I<7?2:3;
  const double W=I<7?FMath::SmoothStep(95.,117.,P.Z):FMath::SmoothStep(144.,159.,P.Z);
  FTransform Blended;
  Blended.Blend(FTransform(CS[A].GetRotation(),CS[A].TransformPosition(D-Bones[A].Pivot)),
                FTransform(CS[B].GetRotation(),CS[B].TransformPosition(D-Bones[B].Pivot)),W);
  Out[I]=FTransform(Blended.GetRotation()*Facing*J[I].Rest.GetRotation(),Blended.GetLocation());
 }
 for(int I=10;I<J.Num();++I){
  if(J[I].Driver>=0)continue;
  const int Parent=J[I].Parent;
  Out[I]=J[I].Rest.GetRelativeTransform(J[Parent].Rest)*Out[Parent];
 }
 auto Shaft=[&](const UStaticMeshComponent* Part){return Part?Part->GetRelativeTransform().GetRotation().RotateVector(Up):Front;};
 const V Axis=Shaft(U.Weapon);
 Grip(M,Out,CS,7,Style==4?CS[7].GetRotation().RotateVector(Front):Axis,Style!=4||U.Mode==Draw);
 const bool Free=Style==2||Style==6;
 Grip(M,Out,CS,12,Free?CS[12].GetRotation().RotateVector(Front):Style==0||Style==4?Axis:Shaft(U.Off),!Free);
 // Distribute roll along the twist bones without pulling the elbow or knee.
 for(int C:{5,6,10,11,14,15,17,18}){
  const int Start=M.Link[C],End=M.Link[C+1];
  const V A=J[Start].Rest.GetLocation(),Span=J[End].Rest.GetLocation()-A;
  const V X=Out[Start].GetLocation(),Y=Out[End].GetLocation();
  const FQuat SourceDelta=Out[Start].GetRotation()*J[Start].Rest.GetRotation().Inverse();
  const FQuat NextDelta=Out[End].GetRotation()*J[End].Rest.GetRotation().Inverse();
  const FQuat Corr=FQuat::FindBetweenNormals(NextDelta.RotateVector(Span.GetSafeNormal()),(Y-X).GetSafeNormal());
  for(int I=Start+1;I<J.Num();++I){
   if(J[I].Parent!=Start||I==End)continue;
   const double F=FMath::Clamp(((J[I].Rest.GetLocation()-A)|Span)/Span.SizeSquared(),0.,1.);
   const double Twist=C==6||C==11?.85:.20;
   Out[I]=FTransform(FQuat::Slerp(SourceDelta,Corr*NextDelta,F*Twist)*J[I].Rest.GetRotation(),FMath::Lerp(X,Y,F));
   // Tuck the trousers inside greaves by compressing the calf twist
   // influences. Keep ankle, knee and their bind lengths untouched.
   if(C==15||C==18){
    Out[I].SetScale3D(V(1.,.67,.67));
    Out[I].AddToTranslation(CS[C].GetRotation().RotateVector(V(1.1,0,0)));
   }
   if(C==14||C==17)Out[I].SetScale3D(V(1.,.94,.94));
  }
 }
 for(int I=80;I<J.Num();++I){
  const FName Name=J[I].Name;
  if(Name==TEXT("ik_foot_r"))Out[I]=Out[M.Link[16]];
  if(Name==TEXT("ik_foot_l"))Out[I]=Out[M.Link[19]];
  if(Name==TEXT("ik_hand_r")||Name==TEXT("ik_hand_gun"))Out[I]=Out[M.Link[7]];
  if(Name==TEXT("ik_hand_l"))Out[I]=Out[M.Link[12]];
  if(Name==TEXT("center_of_mass"))Out[I]=Out[M.Link[0]];
 }
 for(int C=0;C<CountBones;++C){
  const FTransform& Parent=C>20?CS[Bones[C].Parent]:Out[M.TailParent(C)];
  Out[J.Num()+C]=CS[C].GetRelativeTransform(Parent);
 }
 for(int I=J.Num()-1;I>0;--I)Out[I]=Out[I].GetRelativeTransform(Out[J[I].Parent]);
 return Out;
}
} // namespace Manny
