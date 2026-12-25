#pragma once
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"

namespace Contact41
{
inline bool Record(const AZeroRunner& G)
{
 static const bool Want=FParse::Param(FCommandLine::Get(),TEXT("ZeroContact41"));
 return Want&&(G.Capture||G.Test||G.Demo)&&!G.Folder.IsEmpty()&&G.Phase<90;
}
inline bool Respond(const AZeroRunner& G)
{
 static const bool Baseline=FParse::Param(FCommandLine::Get(),TEXT("ZeroBaselineContact41"));
 return !(Baseline&&Record(G));
}
inline void Append(AZeroRunner& G,const TCHAR* File,const TCHAR* Header,FString& Rows)
{
 if(Rows.IsEmpty())return;
 const FString Path=G.Folder/File;
 // Permit concurrent readers of the trace. A sharing violation at open
 // time can be retried safely. Never re-append after a partial write.
 TUniquePtr<FArchive> Writer;
 int32 Attempts=0;
 for(;Attempts<4&&!Writer; ++Attempts){
  if(Attempts)FPlatformProcess::SleepNoStats(.002f);
  Writer.Reset(IFileManager::Get().CreateFileWriter(*Path,FILEWRITE_Append|FILEWRITE_AllowRead));
 }
 bool Saved=false;
 if(Writer){
  if(Writer->Tell()==0)Rows=FString(Header)+Rows;
  const auto Bytes=StringCast<UTF8CHAR>(*Rows,Rows.Len());
  Writer->Serialize(const_cast<UTF8CHAR*>(Bytes.Get()),Bytes.Length()*sizeof(UTF8CHAR));
  Saved=Writer->Close()&&!Writer->IsError();
 }
 if(!Saved){
  ++G.Checks;++G.Failures;
  G.Report+=FString::Printf(TEXT("FAIL contact trace write %s (opened=%d attempts=%d)\n"),File,int(Writer.IsValid()),Attempts);
 }
 Rows.Reset();
}
inline FString Stamp(const AZeroRunner& G)
{
 return FString::Printf(TEXT("%d,%llu,%.7f"),G.Frame-1,(unsigned long long)GFrameCounter,double(G.Clock));
}
inline FString XYZ(const FVector& V){return FString::Printf(TEXT(",%.7f,%.7f,%.7f"),V.X,V.Y,V.Z);}
inline FString Transform(const FTransform& T)
{
 const FQuat Q=T.GetRotation();
 return XYZ(T.GetLocation())+FString::Printf(TEXT(",%.10f,%.10f,%.10f,%.10f"),Q.X,Q.Y,Q.Z,Q.W)+XYZ(T.GetScale3D());
}
// Defined once in ImpactPose.cpp. The forecast affects visible posture only.
void Before(AZeroRunner& G,double Dt);
void Touch(AZeroRunner& G,UStaticMeshComponent* Body,const FTransform& Prev,const FTransform& End,
           double Alpha,double Dt,const FVector& Point,const FVector& Velocity,bool Tail);
}
