#include "Road.h"

using namespace Road;
namespace {
FString AppearanceKey(int Slot){return FString::Printf(TEXT("Look%d"),Slot);}
int EncodeLook(const int (&Values)[5]){
 int Packed=0;
 for(int I=4;I>=0;--I)Packed=Packed*15+Values[I];
 return Packed;
}
}

// A local presentation preference per solo character. Unreadable or absent
// preferences fall back to the actual equipped items. Keep v6 saves unchanged.
void FRoadGame::LoadLooks(bool NewHero){
 FMemory::Memzero(Looks);LookPage=0;
 if(Proof)return;
 const FString Key=AppearanceKey(CurrentSlot);
 if(NewHero){
  GConfig->RemoveKey(TEXT("MillRoad.Wardrobe"),*Key,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);return;
 }
 int Packed=0;
 if(!GConfig->GetInt(TEXT("MillRoad.Wardrobe"),*Key,Packed,GGameUserSettingsIni)||Packed<1||Packed>=759375)return;
 for(int& Look:Looks){Look=Packed%15;Packed/=15;}
 LookPage=Looks[0]>7?1:0;
}

void FRoadGame::WearLook(int Id){
 if(Menu!=Bag||CampActive()||Units.IsEmpty())return;
 Buttons.Reset();HoveredSlot=-1;
 if(Id==7000){
  Wardrobe=!Wardrobe;
  if(Wardrobe&&EncodeLook(Looks)==0)LookPage=Sheet.Style()==4?1:0;
  return;
 }
 if(!Wardrobe||Units[0].Dead()||ChaosFall)return;
 if(Id==7001||Id==7002){LookPage=Id-7001;return;}
 const int Before=EncodeLook(Looks);
 if(Id==7003)FMemory::Memzero(Looks);
 else if(Id>=7010&&Id<7017){
  for(int& Look:Looks)Look=1+7*LookPage+Id-7010;
 }else if(Id>=7100&&Id<7135){
  int& SelectedLook=Looks[(Id-7100)%5];
  int Chosen=1+7*LookPage+(Id-7100)/5;
  SelectedLook=SelectedLook==Chosen?0:Chosen;
 }else if(Id>=7020&&Id<7025)Looks[Id-7020]=0;
 else return;
 int Packed=EncodeLook(Looks);
 if(Packed==Before)return;
 // Do not Sync() here. It would cancel the move in progress and clear cooldowns.
 Dress(Units[0]);DirtyPortrait=true;
 Sound(TEXT("point"),.21f);
 if(!Proof&&SoloOpen&&!Trial){
  const FString Key=AppearanceKey(CurrentSlot);
  GConfig->SetInt(TEXT("MillRoad.Wardrobe"),*Key,Packed,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
}
