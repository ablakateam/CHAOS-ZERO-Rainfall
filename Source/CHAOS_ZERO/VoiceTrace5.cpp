#include "Zero.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if !UE_BUILD_SHIPPING
#include "Audio.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include "Serialization/Archive.h"
#include <atomic>

// Offline Development reels only. The render callbacks never touch a runner,
// write files, wait for the game thread, adjust playback or clear the samples.
namespace VoiceProof5
{
constexpr int32 Rate=48000;
constexpr int32 BufferFrames=Rate/2;
constexpr int32 MaxVoices=1536;
constexpr int32 MaxBlocks=32768;
constexpr int32 Witness=16;

struct FVoice final: ISourceBufferListener
{
 FAudioDevice* const Device;
 const int32 Event;
 const uint64 Component;
 const int32 Channels;
 const FString Family,File,Sync;
 TArray<float> PCM;
 std::atomic<bool> Invalid{false},Closed{false};
 std::atomic_flag Writing=ATOMIC_FLAG_INIT;
 std::atomic<int32> Published{0};
 int32 Handle=INDEX_NONE;
 int64 First=-1;

 FVoice(FAudioDevice* D,const FAcoustic42& R,const FString& Leaf,uint64 ID,int32 Ch)
  :Device(D),Event(R.ID),Component(ID),Channels(Ch),Family(R.Name),File(Leaf),Sync(R.Sync)
 {
  if(Channels==1||Channels==2)PCM.SetNumUninitialized(BufferFrames*Channels);
  else Invalid=true;
 }

 virtual void OnNewBuffer(const FOnNewBufferParams& B) override
 {
  if(Closed.load()||Invalid.load())return;
  if(Writing.test_and_set()){Invalid=true;return;}
  const int32 Count=Published.load();
  if(!B.AudioData||B.SampleRate!=Rate||B.NumChannels!=Channels||
     B.NumSamples<=0||B.NumSamples%Channels!=0||B.SourceId<0)
   Invalid=true;
  else{
   const int64 At=FMath::RoundToInt64(Device->GetAudioClock()*Rate);
   if(!Count){First=At;Handle=B.SourceId;}
   if(B.SourceId!=Handle||At!=First+Count/Channels)Invalid=true;
   else{
    const int32 N=FMath::Min(B.NumSamples,PCM.Num()-Count);
    FMemory::Memcpy(PCM.GetData()+Count,B.AudioData,sizeof(float)*N);
    Published.store(Count+N);
    if(Count+N==PCM.Num())Closed.store(true);
   }
  }
  Writing.clear();
 }
 virtual void OnSourceReleased(const int32 InSourceId) override
 {
  Closed.store(true);
 }
};

struct FMasterBlock
{
 int64 Sample;
 int32 Frames,Channels;
 float Check[Witness];
};
}

// Voice data and the main output use the same mixer sample clock. The main
// output witness verifies the WAV origin only. It never supplies an onset.
class FVoiceTrace5 final: public ISubmixBufferListener
{
public:
 FAudioDevice* Device=nullptr;
 TArray<TSharedPtr<VoiceProof5::FVoice,ESPMode::ThreadSafe>> Voices;
 TArray<VoiceProof5::FMasterBlock> Clock;
 std::atomic<int32> Published{0};
 std::atomic<bool> Invalid{false},Stop{false};

 explicit FVoiceTrace5(FAudioDevice* D):Device(D)
 {
  Clock.SetNumUninitialized(VoiceProof5::MaxBlocks);
 }
 virtual bool IsRenderingAudio() const override {return !Stop.load();}
 virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 N,int32 Ch,
                                const int32 InRate,double Time) override
 {
  using namespace VoiceProof5;
  if(Stop.load())return;
  const int32 I=Published.load();
  if(InRate!=VoiceProof5::Rate||Ch<1||Ch>2||N%Ch!=0||N<Ch*Witness||
     !Data||I>=MaxBlocks||!FMath::IsFinite(Time)){Invalid=true;return;}
  FMasterBlock& B=Clock[I];
  B.Sample=FMath::RoundToInt64(Time*InRate);
  B.Frames=N/Ch;B.Channels=Ch;
  for(int32 K=0;K<Witness;++K)B.Check[K]=Data[(K*B.Frames/Witness)*Ch+K%Ch];
  Published.store(I+1);
 }

 bool Save(const FString& Folder)
 {
  using namespace VoiceProof5;
  const int32 Blocks=Published.load();
  FString Marks=TEXT("first_sample,frames,channels");
  for(int32 K=0;K<Witness;++K)Marks+=FString::Printf(TEXT(",q%d"),K);
  Marks+=TEXT("\n");
  for(int32 I=0;I<Blocks;++I){
   const auto& B=Clock[I];
   Marks+=FString::Printf(TEXT("%lld,%d,%d"),(long long)B.Sample,B.Frames,B.Channels);
   for(float V:B.Check)Marks+=FString::Printf(TEXT(",%.9g"),double(V));
   Marks+=TEXT("\n");
  }
  const auto UTF8=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
  if(!FFileHelper::SaveStringToFile(Marks,*(Folder/TEXT("masterclock5.csv")),UTF8))return false;
  TUniquePtr<FArchive> Bytes(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("voice5.f32"))));
  if(!Bytes)return false;
  FString Index=TEXT("event_id,component_id,source_id,visual_sync,family,file,channels,rate,first_sample,frames,byte_offset,invalid\n");
  for(auto& V:Voices){
   V->Closed.store(true);
   const int32 Count=V->Published.load();
   Index+=FString::Printf(TEXT("%d,%llu,%d,%s,%s,%s.wav,%d,%d,%lld,%d,%lld,%d\n"),
    V->Event,(unsigned long long)V->Component,Count?V->Handle:INDEX_NONE,*V->Sync,*V->Family,
    *V->File,V->Channels,Rate,(long long)(Count?V->First:-1),
    Count?Count/V->Channels:0,(long long)Bytes->Tell(),int(V->Invalid.load()));
   if(Count)Bytes->Serialize(V->PCM.GetData(),Count*sizeof(float));
  }
  const bool Written=Bytes->Close()&&!Bytes->IsError();
  return FFileHelper::SaveStringToFile(Index,*(Folder/TEXT("voice5.csv")),UTF8)&&
    Written&&!Invalid.load()&&Blocks>0&&!Voices.IsEmpty();
 }
};

void AZeroRunner::OpenVoiceProof5()
{
 if(!Capture||Folder.IsEmpty()||!FParse::Param(FCommandLine::Get(),TEXT("ZeroVoice5")))return;
 auto* Device=GetWorld()->GetAudioDeviceRaw();
 if(!Device||VoiceProof5State){++Failures42;return;}
 VoiceProof5State=MakeShared<FVoiceTrace5,ESPMode::ThreadSafe>(Device);
 Device->RegisterSubmixBufferListener(VoiceProof5State.ToSharedRef(),Device->GetMainSubmixObject());
}

void AZeroRunner::AttachVoiceProof5(UAudioComponent& A,const FAcoustic42& R,const FString& File,int32 Channels)
{
 if(!VoiceProof5State||Phase==91)return;
 auto& State=*VoiceProof5State;
 if(State.Voices.Num()>=VoiceProof5::MaxVoices||A.GetSourceBufferListener().IsValid()){
  State.Invalid=true;return;
 }
 auto Tap=MakeShared<VoiceProof5::FVoice,ESPMode::ThreadSafe>(State.Device,R,File,A.GetAudioComponentID(),Channels);
 State.Voices.Add(Tap);
 const FSharedISourceBufferListenerPtr Listener=Tap;
 A.SetSourceBufferListener(Listener,false);
}

void AZeroRunner::CloseVoiceProof5(bool Write)
{
 if(!VoiceProof5State)return;
 auto State=MoveTemp(VoiceProof5State);
 State->Stop.store(true);
 for(auto& Tap:State->Voices)Tap->Closed.store(true);
 auto* Device=GetWorld()?GetWorld()->GetAudioDeviceRaw():nullptr;
 if(Device&&Device==State->Device)
  Device->UnregisterSubmixBufferListener(State.ToSharedRef(),Device->GetMainSubmixObject());
 else State->Invalid=true;
 if(Write&&!State->Save(Folder)){
  UE_LOG(LogTemp,Error,TEXT("WO5-8 incomplete source tap or mixer clock"));
  ++Failures42;++Failures;
 }
}
#endif
