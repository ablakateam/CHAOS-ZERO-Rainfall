#include "BlackBox13.h"
#include "Zero.h"
#include "Echo11.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/Event.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#include <atomic>

namespace ZeroDisplay {void VideoUse13(int64& Use,int64& Room);} // DisplayRuntime.cpp

namespace BlackBox13
{
namespace
{
constexpr int32 KeptFiles=12;
constexpr int64 MostBytes=8*1024*1024; // About ten hours. The last line is written all the same.
const TCHAR* Columns=TEXT("time,event,page,mode,fps,worst_ms,game_ms,render_ms,gpu_ms,vram_mb,vram_room_mb,memory_mb,out_w,out_h,window,scale_pct,quality,pieces,x,y,z,note\n");

FString Line(const TCHAR* Event,const FString& Middle,const FString& What)
{
 FString Clean=What.Replace(TEXT("\r"),TEXT(" ")).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT(","),TEXT(";"));
 return FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S.%s"))+TEXT(",")+Event+TEXT(",")+
        (Middle.IsEmpty()?FString(TEXT(",,,,,,,,,,,,,,,,,,")):Middle)+TEXT(",")+Clean+TEXT("\n");
}

struct FRecorder final : FRunnable
{
 TUniquePtr<IFileHandle> File;
 FString Path,Lost;
 bool Told=false;
 FCriticalSection Gate;
 TArray<FString> Rows;
 FEvent* Wake=nullptr;
 FRunnableThread* Hand=nullptr;
 std::atomic<bool> Stop{false};
 std::atomic<double> Beat{0.};
 int64 Written=0;
 // The game thread only.
 double Last=0.,Due=0.;
 int32 Frames=0,Page=-1;
 double Worst=0.;

 void Put(const FString& Row)
 {
  {FScopeLock Hold(&Gate);if(Rows.Num()<512)Rows.Add(Row);}
  if(Wake)Wake->Trigger();
 }
 void Save(const TArray<FString>& Now,bool Always)
 {
  if(!File||!Now.Num()||(!Always&&Written>MostBytes))return;
  const FString All=FString::Join(Now,TEXT(""));
  const FTCHARToUTF8 Bytes(*All);
  File->Write(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length());
  File->Flush(true); // To the disk itself, not only to Windows.
  Written+=Bytes.Length();
 }
 TArray<FString> Take()
 {
  FScopeLock Hold(&Gate);
  TArray<FString> Now=MoveTemp(Rows);
  Rows.Reset();
  return Now;
 }
 virtual uint32 Run() override
 {
  double Told2=0.;
  int32 Waits=0;
  while(!Stop){
   Wake->Wait(1000);
   auto Now=Take();
   const double At=FPlatformTime::Seconds(),Still=At-Beat;
   // The recorder runs on while the game does not: this tells a frozen game from a frozen computer.
   if(Still<2.5)Waits=0;
   else if(At-Told2>=1.&&Waits<900){Told2=At;++Waits;Now.Add(Line(TEXT("standstill"),FString(),FString::Printf(TEXT("no frame for %.0f s"),Still)));}
   Save(Now,false);
  }
  Save(Take(),true);
  return 0;
 }
};
FRecorder* Box=nullptr;

FString Folder(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BlackBox"));}

// A session that ended by itself has said so in its last line.
bool Ended(const FString& File)
{
 TUniquePtr<IFileHandle> R(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*File,true));
 if(!R)return true; // Unreadable is not a reason to alarm anybody.
 const int64 Size=R->Size(),Part=FMath::Min<int64>(Size,1024);
 TArray<uint8> Raw;
 Raw.SetNumZeroed(int32(Part)+1);
 if(!Part||!R->Seek(Size-Part)||!R->Read(Raw.GetData(),Part))return true;
 return FCStringAnsi::Strstr(reinterpret_cast<const ANSICHAR*>(Raw.GetData()),",end,")!=nullptr;
}

void Close()
{
 if(!Box)return;
 Box->Put(Line(TEXT("end"),FString(),TEXT("closed by itself")));
 Box->Stop=true;
 Box->Wake->Trigger();
 if(Box->Hand){Box->Hand->WaitForCompletion();delete Box->Hand;Box->Hand=nullptr;}
 Box->File.Reset();
}

void Crash()
{
 if(!Box||Box->Stop)return;
 Box->Put(Line(TEXT("crash"),FString(),FString(GErrorHist).Left(1800)));
 FPlatformProcess::Sleep(.25f); // The other thread writes it down.
}

const TCHAR* PageName(EScreen S)
{
 switch(S){
  case EScreen::Title:return TEXT("title");
  case EScreen::Run:return TEXT("run");
  case EScreen::Pause:return TEXT("pause");
  case EScreen::Options:return TEXT("settings");
  case EScreen::Results:return TEXT("results");
  case EScreen::Map:return TEXT("map");
  default:return TEXT("help");
 }
}
}

void Open(AZeroRunner& G)
{
 if(Box||GIsEditor||(G.Capture&&G.Reel42!=TEXT("Settings13")))return;
 auto& Disk=IFileManager::Get();
 const FString Dir=Folder();
 Disk.MakeDirectory(*Dir,true);
 TArray<FString> Old;
 Disk.FindFiles(Old,*(Dir/TEXT("flight_*.csv")),true,false);
 Old.Sort();
 FString Before(TEXT("none"));
 Box=new FRecorder;
 if(Old.Num()){
  const FString Prior=Dir/Old.Last();
  // Written to a moment ago: another copy of the game is running, nothing has happened to it.
  const bool Busy=(FDateTime::UtcNow()-Disk.GetTimeStamp(*Prior)).GetTotalSeconds()<3.;
  const bool Good=Busy||Ended(Prior);
  Before=(Good?TEXT("closed by itself "):TEXT("BROKE OFF "))+Old.Last();
  if(!Good)Box->Lost=Prior;
 }
 while(Old.Num()>=KeptFiles){Disk.Delete(*(Dir/Old[0]),false,true,true);Old.RemoveAt(0);}
 Box->Path=Dir/(TEXT("flight_")+FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H-%M-%S"))+TEXT(".csv"));
 Box->File.Reset(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*Box->Path,false,true));
 if(!Box->File)return; // A full or read-only disk: play without.
 TArray<FString> Head;
 Head.Add(FString::Printf(TEXT("# CHAOS ZERO black box, Rainfall %s, Beta 1. It stays on this computer until you send it.\n"),ANSI_TO_TCHAR(UE_STRINGIZE(RAIN_VERSION))));
 Head.Add(FString::Printf(TEXT("# last session: %s\n"),*Before));
 Head.Add(FString::Printf(TEXT("# windows %s | processor %s, %d threads | memory %d GB\n"),*FPlatformMisc::GetOSVersion(),*FPlatformMisc::GetCPUBrand().TrimStartAndEnd(),
   FPlatformMisc::NumberOfCoresIncludingHyperthreads(),int32(FPlatformMemory::GetConstants().TotalPhysicalGB)));
 Head.Add(FString::Printf(TEXT("# graphics %s | driver %s | %s\n"),*GRHIAdapterName,GRHIAdapterUserDriverVersion.IsEmpty()?*GRHIAdapterInternalDriverVersion:*GRHIAdapterUserDriverVersion,
   GDynamicRHI?GDynamicRHI->GetName():TEXT("-")));
 Head.Add(Columns);
 Box->Save(Head,true);
 Box->Beat=FPlatformTime::Seconds();
 Box->Wake=FPlatformProcess::GetSynchEventFromPool(false);
 Box->Hand=FRunnableThread::Create(Box,TEXT("BlackBox13"),0,TPri_BelowNormal);
 FCoreDelegates::OnEnginePreExit.AddStatic(&Close);
 FCoreDelegates::OnHandleSystemError.AddStatic(&Crash);
}

void Tick(AZeroRunner& G)
{
 if(!Box||!Box->Hand)return;
 const double Now=FPlatformTime::Seconds();
 Box->Beat=Now;
 if(Box->Last>0.){++Box->Frames;Box->Worst=FMath::Max(Box->Worst,Now-Box->Last);}
 Box->Last=Now;
 if(Box->Page!=int32(G.Screen)){
  Box->Page=int32(G.Screen);
  if(G.Screen==EScreen::Run)Box->Told=true;
  Note(TEXT("page"),PageName(G.Screen));
 }
 if(Now<Box->Due)return;
 const double Span=Box->Due>0.?Now-Box->Due+1.:1.;
 Box->Due=Now+1.;
 int64 Use=-1,Room=-1;
 ZeroDisplay::VideoUse13(Use,Room);
 FIntPoint Out(0,0);
 int32 Window=-1;
 if(GEngine&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){
  Out=GEngine->GameViewport->Viewport->GetSizeXY();
  Window=int32(GEngine->GameViewport->Viewport->GetWindowMode());
 }
 static const auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
 const FVector P=G.GetActorLocation();
 const TCHAR* Mode=!G.Versus8?TEXT("solo"):G.Echo11&&G.Echo11->On?TEXT("echo"):TEXT("duel");
 const auto Mb=[](int64 Bytes){return Bytes<0?-1:int32(Bytes>>20);};
 Box->Put(Line(TEXT("second"),FString::Printf(TEXT("%s,%s,%.0f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%d,%.1f,%d,%d,%.0f,%.0f,%.0f"),
   PageName(G.Screen),Mode,Box->Frames/Span,Box->Worst*1000.,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
   FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),Mb(Use),Mb(Room),Mb(int64(FPlatformMemory::GetStats().UsedPhysical)),Out.X,Out.Y,Window,
   Scale?Scale->GetFloat():0.f,int32(G.Quality),G.Masonry.Num()+G.Runout.Num(),P.X,P.Y,P.Z),FString()));
 Box->Frames=0;
 Box->Worst=0.;
}

void Note(const TCHAR* Event,const FString& What)
{
 if(Box&&Box->Hand&&!Box->Stop)Box->Put(Line(Event,FString(),What));
}
bool Broken(){return Box&&!Box->Told&&!Box->Lost.IsEmpty();}
void Show()
{
 if(!Box)return;
 Note(TEXT("shown"));
 FPlatformProcess::ExploreFolder(*(Box->Lost.IsEmpty()?Box->Path:Box->Lost));
 Box->Told=true;
}
void Hide(){if(Box)Box->Told=true;}
#if !UE_BUILD_SHIPPING
void Pretend(){if(Box){Box->Lost=Box->Path;Box->Told=false;}}
#endif
}
