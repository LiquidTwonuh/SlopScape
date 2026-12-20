#include "RoadLog.h"
#if UE_BUILD_SHIPPING
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "HAL/FileManager.h"

void MillReport::Write(const TCHAR* Severity,const FString& Message){
 static FCriticalSection Lock;
 FScopeLock Guard(&Lock);
 static const FString Path=[](){
  FString Requested;
  if(FParse::Value(FCommandLine::Get(),TEXT("abslog="),Requested)){
   FPaths::NormalizeFilename(Requested);
   if(!FPaths::IsRelative(Requested)&&Requested.EndsWith(TEXT(".log"))&&!Requested.StartsWith(TEXT("//")))
    return Requested;
  }
  return FPaths::ProjectLogDir()/TEXT("RoadProof.log");
 }();
 static bool Started=false;
 const FString Line=FString::Printf(TEXT("LogTemp: %s: %s") LINE_TERMINATOR,Severity,*Message);
 if(FFileHelper::SaveStringToFile(Line,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
    &IFileManager::Get(),FILEWRITE_AllowRead|(Started?FILEWRITE_Append:0)))Started=true;
}
#endif
