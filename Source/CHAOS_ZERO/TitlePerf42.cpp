#include "Zero.h"
#include "Rigid13.h"
#include "NovaStyle5.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "GroomComponent.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "AudioThread.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "UnrealClient.h"
#if UE_BUILD_SHIPPING||UE_BUILD_DEVELOPMENT // Development: only to look into a jerk, never for the numbers.
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMemory.h"
#include "UObject/UObjectArray.h"
#include "Duel8.h"
#include "Rival8.h"
#endif
#include <atomic>

// Offscreen Shipping only. A frame sample reads the last completed mixer
// callback. Percentiles for sound use each callback once, independent of FPS.
struct FPerfTitle42
{
 struct FBuffer {double Milliseconds=0;int32 Active=0,Frames=0;};
 TArray<FBuffer> Audio;
 TArray<double> Frames,Game,Render,GPU;
 std::atomic<int32> Count{0},ActiveSources{0};
 FDelegateHandle Pre,Post;
 double Start=0,BufferStart=0;
 bool Complete=false,Stress=false,ImpactOK=false;
#if UE_BUILD_SHIPPING||UE_BUILD_DEVELOPMENT // Development: only to look into a jerk, never for the numbers.
 bool Game5=false,Stayed5=true,Jumped5=false;
 int32 Step5=0;
 double Distance5=0.;
 FVector Prev5=FVector::ZeroVector;
 TArray<FKey> Held5;
 // R8 duel probe.
 bool Duel8=false,Over8=false;
 double Span8=90.,Sample8=0.;
 float Rest8=0.f;
 int32 Rounds8=0,Won8[2]={0,0},Throws8=0,Objects8=0,Memory8=0;
#endif
 // Registration and animation are measured independently of the old
 // contact driver. The cinema overlay can still occlude a rendered mesh.
 static bool Active6(const AZeroRunner& G)
 {
  const auto* Body=G.NovaBody6.Get();
  const auto* Face=G.NovaHead6.Get();
  return IsValid(G.NovaActor6.Get())&&!G.NovaActor6->IsHidden()&&
         IsValid(Body)&&Body->IsRegistered()&&Body->IsVisible()&&!Body->bHiddenInGame&&Body->GetAnimInstance()&&
         IsValid(Face)&&Face->IsRegistered()&&Face->IsVisible()&&!Face->bHiddenInGame&&Face->GetAnimInstance()&&
         Face->GetPostProcessInstance()&&!Face->GetDisablePostProcessBlueprint();
 }
 // Report actual assets after the final timed sample. A valid run can still
 // load an older mesh, animation graph, VFX set, or cards-only portrait.
 static FString Visual5(AZeroRunner& G)
 {
  const auto* Body5=G.NativeBody.Get();
  auto* Surface5=Body5?Body5->GetMaterial(0):nullptr;
  const auto* Anim5=Body5?Body5->GetAnimInstance():nullptr;
  const auto* Hair5=FindObjectFast<UActorComponent>(&G,FName(TEXT("NovaPortraitGroom5")));
  float Scale5=0.f,Normalized5=0.f,Minimum5=0.f,Maximum5=0.f;
  GEngine->GetGameUserSettings()->GetResolutionScaleInformationEx(Normalized5,Scale5,Minimum5,Maximum5);
  FString Receipt=FString::Printf(TEXT("Visual5 end mesh=%s graph=%s visible=%d source=%d groom_registered=%d layers_ready=%d scene=%d lut=%s quality=%d scale_pct=%.2f engine_cap=%.2f audio_device=%d music_handle=%d automatic=%d material=%s\n"),
   *GetPathNameSafe(Body5?Body5->GetSkeletalMeshAsset():nullptr),
   *GetPathNameSafe(Anim5?Anim5->GetClass():nullptr),
   int(Body5&&Body5->IsVisible()),int(IsValid(G.Source5.Get())),int(Hair5&&Hair5->IsRegistered()),
   int(G.Layers5.Ready()),int(G.SceneOptics5),*GetPathNameSafe(G.LookLUT5.Get()),G.Quality,
   Scale5,GEngine->GetMaxFPS(),int(G.GetWorld()&&G.GetWorld()->GetAudioDeviceRaw()!=nullptr),int(G.Music42.IsValid()),
   int(NovaStyle5::Automatic()),*GetPathNameSafe(Surface5?Surface5->GetMaterial():nullptr));
  const auto* Body=G.NovaBody6.Get();
  const auto* Face=G.NovaHead6.Get();
  const auto* Outfit=G.NovaOutfit6.Get();
  int32 HairCount=0;
  if(IsValid(G.NovaActor6.Get())){
   TInlineComponentArray<UGroomComponent*> Grooms(G.NovaActor6.Get());
   for(const auto* Hair:Grooms)
    if(IsValid(Hair)&&Hair->GroomAsset&&Hair->IsRegistered()&&Hair->IsVisible()&&!Hair->bHiddenInGame)++HairCount;
  }
  auto Mesh=[](const USkeletalMeshComponent* Part){
   return GetPathNameSafe(IsValid(Part)?Part->GetSkeletalMeshAsset():nullptr);
  };
  auto Graph=[](const UAnimInstance* Anim){return GetPathNameSafe(IsValid(Anim)?Anim->GetClass():nullptr);};
  Receipt+=FString::Printf(TEXT("Visual6 end body=%s face=%s outfit=%s visible=%d graph=%s face_graph=%s post=%s native_hidden=%d outfit_bound=%d groom_registered=%d\n"),
   *Mesh(Body),*Mesh(Face),*Mesh(Outfit),int(Active6(G)),*Graph(IsValid(Body)?Body->GetAnimInstance():nullptr),
   *Graph(IsValid(Face)?Face->GetAnimInstance():nullptr),*Graph(IsValid(Face)?Face->GetPostProcessInstance():nullptr),
   int(Body5&&!Body5->IsVisible()),int(IsValid(Body)&&IsValid(Outfit)&&Outfit->IsRegistered()&&Outfit->IsVisible()&&
       !Outfit->bHiddenInGame&&Outfit->LeaderPoseComponent.Get()==Body),HairCount);
  return Receipt;
 }
 static double Percentile(TArray<double>& V,double Q)
 {
  if(!V.Num())return -1;
  V.Sort();
  return V[FMath::Clamp(FMath::CeilToInt(Q*V.Num())-1,0,V.Num()-1)];
 }
};

#if UE_BUILD_SHIPPING||UE_BUILD_DEVELOPMENT // Development: only to look into a jerk, never for the numbers.
#include "StressPerf43.inl"
#include "GamePerf5.inl"
#include "DuelPerf8.inl"
#endif

bool AZeroRunner::EnterTitlePerf42()
{
#if UE_BUILD_SHIPPING||UE_BUILD_DEVELOPMENT // Development: only to look into a jerk, never for the numbers.
 const TCHAR* Cmd=FCommandLine::Get();
 const bool Stress=FParse::Param(Cmd,TEXT("ZeroStressPerf"));
 const bool Game5=FParse::Param(Cmd,TEXT("ZeroGamePerf"));
 const bool Duel=FParse::Param(Cmd,TEXT("ZeroDuelPerf"));
 if(!Stress&&!Game5&&!Duel&&!FParse::Param(Cmd,TEXT("ZeroTitlePerf")))return true;
 FString Profile;
 PerfTitle=FParse::Param(Cmd,TEXT("unattended"))&&FParse::Param(Cmd,TEXT("RenderOffscreen"))&&
  FParse::Param(Cmd,TEXT("d3d11"))&&!FParse::Param(Cmd,TEXT("ZeroBoot"))&&
  FParse::Value(Cmd,TEXT("ZeroDir="),Folder)&&!Folder.IsEmpty()&&
  FParse::Value(Cmd,TEXT("UserDir="),Profile)&&!Profile.IsEmpty()&&
  FPaths::IsSamePath(Profile,Folder/TEXT("Profile"))&&IFileManager::Get().DirectoryExists(*Folder)&&
  !IFileManager::Get().FileExists(*(Folder/TEXT("checks.txt")))&&!IFileManager::Get().FileExists(*(Folder/TEXT("frames.csv")));
 if(!PerfTitle||(Stress&&!Stress43::Isolated(Cmd,Folder))||(Game5&&(Duel||!GamePerf5::Isolated(Cmd,Folder)))||
    (Duel&&!GamePerf5::Isolated(Cmd,Folder))){
  PerfTitle=false;FPlatformMisc::RequestExitWithStatus(false,2);return false;
 }
 if(Stress){
  // SafetyProbe suppresses a second crush during the district collapse
  // only for a verified test. Auto(), Demo and Movie stay compiled out.
  Test=true;
  TitlePerf42=MakeShared<FPerfTitle42,ESPMode::ThreadSafe>();
  TitlePerf42->Stress=true;
 }
 if(Game5){
  TitlePerf42=MakeShared<FPerfTitle42,ESPMode::ThreadSafe>();
  TitlePerf42->Game5=true;
 }
 if(Duel){
  TitlePerf42=MakeShared<FPerfTitle42,ESPMode::ThreadSafe>();
  TitlePerf42->Duel8=true;
 }
 GEngine->bSmoothFrameRate=false;
 GEngine->SetMaxFPS(0.f);
#endif
 return true;
}

bool AZeroRunner::MeasureTitle42(float Delta5)
{
#if UE_BUILD_SHIPPING||UE_BUILD_DEVELOPMENT // Development: only to look into a jerk, never for the numbers.
 if(TitlePerf42&&TitlePerf42->Game5)return GamePerf5::Tick(*this,*TitlePerf42,Delta5);
 if(TitlePerf42&&TitlePerf42->Duel8)return DuelPerf8::Tick(*this,*TitlePerf42,Delta5);
 if(TitlePerf42&&TitlePerf42->Stress)return Stress43::Tick(*this,*TitlePerf42);
#endif
 if(Opening36()||MenuSeconds<3.25)return false;
 const double Now=FPlatformTime::Seconds();
 auto* Device=GetWorld()->GetAudioDeviceRaw();
 if(!TitlePerf42){
  TitlePerf42=MakeShared<FPerfTitle42,ESPMode::ThreadSafe>();
  const auto State=TitlePerf42;
  PerfLast=State->Start=Now;
  State->Audio.SetNum(32768);
  State->Frames.Reserve(8192);State->Game.Reserve(8192);
  State->Render.Reserve(8192);State->GPU.Reserve(8192);
  Trace=TEXT("time,stage,frame_ms,game_ms,render_ms,gpu_ms,draws,fragments,shots,score,voices,particles,step_ms,audio_ms,buffer_frames,audio_buffer,clip5,drawn5,alpha5,clip_seconds5,clip_hw5,nova6_active\n");
  Trace.Reserve(1048576);
  if(Device){
   State->Pre=Device->AddPreRenderDelegate(FOnAudioDevicePreRender::FDelegate::CreateLambda(
    [State](const FAudioDeviceRenderInfo&){State->BufferStart=FPlatformTime::Seconds();}));
   State->Post=Device->AddPostRenderDelegate(FOnAudioDevicePostRender::FDelegate::CreateLambda(
    [State](const FAudioDeviceRenderInfo& Info){
     const double End=FPlatformTime::Seconds();
     const int32 Index=State->Count.load(std::memory_order_relaxed);
     if(State->BufferStart<=0||Index>=State->Audio.Num())return;
     State->Audio[Index]={(End-State->BufferStart)*1000.,State->ActiveSources.load(std::memory_order_relaxed),Info.NumFrames};
     State->Count.store(Index+1,std::memory_order_release);
    }));
  }
  return false;
 }
 auto& S=*TitlePerf42;
 if(S.Complete)return true;
 // Mixer source IDs are acquired and released on the audio control thread.
 // Publish snapshots to the mixer instead of reading its manager concurrently.
 if(Device)FAudioThread::RunCommandOnAudioThread([State=TitlePerf42,Handle=GetWorld()->GetAudioDevice()](){
  if(Handle.IsValid())State->ActiveSources.store(Handle->GetNumActiveSources(),std::memory_order_relaxed);
 });
 const double Elapsed=Now-S.Start;
 const int32 Buffers=S.Count.load(std::memory_order_acquire);
 const auto B=Buffers?S.Audio[Buffers-1]:FPerfTitle42::FBuffer{};
 S.Frames.Add((Now-PerfLast)*1000.);
 S.Game.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
 S.Render.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
 S.GPU.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
 PerfLast=Now;
 Trace+=FString::Printf(TEXT("%.6f,0,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%.4f,%.6f,%d,%d,%d,%d,%.6f,%.6f,%d,%d\n"),
  Elapsed,S.Frames.Last(),S.Game.Last(),S.Render.Last(),S.GPU.Last(),int(GNumDrawCallsRHI[0]),
  Bits.Num()+Masonry.Num(),Shots.Num(),Score,B.Active,Plumes.Num(),StepGate,B.Milliseconds,B.Frames,Buffers,ClipVisible5,int(ClipDrawn5),double(ClipAlpha5),ClipSeconds5,int(ClipHardware5),int(FPerfTitle42::Active6(*this)));
 if(Elapsed<(FParse::Param(FCommandLine::Get(),TEXT("ZeroAttractPerf5"))?72.:20.))return false;
 S.Complete=true;
 if(Device){
  Device->RemovePreRenderDelegate(S.Pre);
  Device->RemovePostRenderDelegate(S.Post);
 }
 TArray<double> Mixer,Active;
 for(int32 j=0;j<Buffers;++j){Mixer.Add(S.Audio[j].Milliseconds);Active.Add(S.Audio[j].Active);}
 const auto Size=GEngine->GameViewport->Viewport->GetSizeXY();
 auto* Settings=GEngine->GetGameUserSettings();
 const bool Valid=Screen==EScreen::Title&&!Settings->IsVSyncEnabled()&&Settings->GetFrameRateLimit()==0&&
  Music42.IsValid()&&Failures42==0&&Repeat42==0&&Buffers>0&&Buffers<S.Audio.Num()&&Active.ContainsByPredicate([](double V){return V>0;});
 FString Verdict=FString::Printf(TEXT("%s Shipping title %dx%d after opening and 3.25 s warmup, %.3f s, %d frames, cap %.2f, vsync %d\n"),
  Valid?TEXT("PASS"):TEXT("FAIL"),Size.X,Size.Y,Elapsed,S.Frames.Num(),Settings->GetFrameRateLimit(),int(Settings->IsVSyncEnabled()));
 Verdict+=FString::Printf(TEXT("p95 ms frame %.4f game %.4f render %.4f gpu %.4f\n"),
  S.Percentile(S.Frames,.95),S.Percentile(S.Game,.95),S.Percentile(S.Render,.95),S.Percentile(S.GPU,.95));
 const double Active50=S.Percentile(Active,.5),Active99=S.Percentile(Active,.99);
 const double Mix50=S.Percentile(Mixer,.5),Mix99=S.Percentile(Mixer,.99);
 Verdict+=FString::Printf(TEXT("%d mixer buffers, active sources p50 %.0f p99 %.0f, audio render callback ms p50 %.5f p99 %.5f, asset errors %d, immediate repeats %d\n"),
  Buffers,Active50,Active99,Mix50,Mix99,Failures42,Repeat42);
 Verdict+=FPerfTitle42::Visual5(*this);
 const bool Saved=FFileHelper::SaveStringToFile(Trace,*(Folder/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
  FFileHelper::SaveStringToFile(Verdict,*(Folder/TEXT("checks.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FPlatformMisc::RequestExitWithStatus(false,Saved&&Valid?0:1);
 return true;
}
