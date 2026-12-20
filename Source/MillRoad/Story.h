#pragma once
#include "Road.h"
namespace Road::Story {
enum class Action : uint8 {None,Inspect,KeepWatch,Talk,Deliver,Hunt,Signal,Recover,Sneak,Choose};
struct FStep {Action Kind;int Region,Target,Count;const TCHAR* Text;};
struct FQuest {
 const TCHAR *Title,*Request,*Reply;
 int Giver;
 bool Main;
 int Prereq;
 FStep Steps[3];
};
extern const FQuest Jobs[70];
int State(const FRoadGame&,int);
void SetState(FRoadGame&,int,int);
int Count(int);
int Selected(const FRoadGame&);
bool Unlocked(const FRoadGame&,int);
int Pinned(const FRoadGame&);
bool Tracker(const FRoadGame&);
FString Objective(const FRoadGame&,int,int);
FString Instruction(const FRoadGame&,int);
int Next(const FRoadGame&,int);
FString Reward(int);
FString GiverName(int);
const TCHAR* Summary(int Id);
FString WaystoneName(const FRoadGame& Game,int Area);
FString GiverDirections(const FRoadGame& Game,int Id,bool Returning=false);
bool NearGiver(const FRoadGame&,int);
bool AtSite(const FRoadGame&,int);
FString Location(const FRoadGame&,int);
V Destination(const FRoadGame&,int);
void Advance(FRoadGame&,int);
bool Use(FRoadGame&);
void Tick(FRoadGame&,float);
void OnKill(FRoadGame&,const Unit&);
int Speak(FRoadGame&,int,int);
bool Accept(FRoadGame&,int);
bool TurnIn(FRoadGame&,int);
int Offer(const FRoadGame&,int,int);
bool WantsSpeaker(const FRoadGame&,int,int);
void Unpin(FRoadGame&);
bool Button(FRoadGame&,int);
FString Resident(int,int);
}
