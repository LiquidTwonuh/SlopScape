#pragma once
#include "CoreMinimal.h"

// Installed-engine Shipping builds omit both Unreal's trace listener and
// UE_LOG output. Keep the existing proof reports local to automated runs.
#if UE_BUILD_SHIPPING
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace MillReport {
 inline bool Enabled(){
  static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("RoadProof"));
  return Active;
 }
 void Write(const TCHAR* Severity,const FString& Message);
}
#define ROAD_LOG(Severity,...) do { if(MillReport::Enabled()) MillReport::Write(TEXT(#Severity),FString::Printf(__VA_ARGS__)); } while(false)
#else
#define ROAD_LOG(Severity,...) UE_LOG(LogTemp,Severity,__VA_ARGS__)
#endif
