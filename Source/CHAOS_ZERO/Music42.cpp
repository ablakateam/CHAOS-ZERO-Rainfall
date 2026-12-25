#include "Zero.h"
#include "Tracks10.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Sound/SoundSubmix.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

// Calibrate ahead of Sub_Master and its limiter. The owner's track trims,
// class ratios, slider range, and the zero endpoint are all preserved.
static constexpr float MasterTrimDb43=6.1f;

void AZeroRunner::RecordMix43(bool Open)
{
 const bool Action=Reel42=="Title"||Reel42=="Run"||Reel42=="Probe"||Reel42=="Destruction"||
  FParse::Param(FCommandLine::Get(),TEXT("ZeroVoice5"));
 if(Open){
  // Preserve silent intervals, especially between sparse UI clicks.
  // Only these one-shot, offscreen recording processes set this cvar.
  if(Action)if(auto* CVar=IConsoleManager::Get().FindConsoleVariable(TEXT("au.NeverDisableSubmixes")))CVar->Set(1,ECVF_SetByCode);
#if !UE_BUILD_SHIPPING
  OpenVoiceProof5();
#endif
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,115);
 }
 // The Blueprint library has one shared async writer. Use independent
 // USoundSubmix writers for the stems to avoid abandoning a pending write.
 auto Tap=[this,Open](FString Bus){
  auto* Stem=LoadObject<USoundSubmix>(nullptr,*FString::Printf(TEXT("/Game/Zero/Audio/Owner/Mix/Sub_%s.Sub_%s"),*Bus,*Bus));
  auto* Device=GetWorld()->GetAudioDeviceRaw();
  if(!Stem||!Device){++Failures42;return;}
  if(Open)Stem->StartRecordingOutput(Device,115);
  else Stem->StopRecordingOutput(Device,EAudioRecordingExportType::WavFile,Bus,Folder);
 };
 if(Reel42=="Echo"||Reel42=="Pulse")Tap(TEXT("Music"));
 if(Action){
  Tap(TEXT("SFX"));Tap(TEXT("UI"));
  if(Open)Report+=FString::Printf(TEXT("WO3-8 master/music/sfx/ambience/ui %d/%d/%d/%d/%d trim_db %.2f muted %d\n"),
   Vol[0],Vol[1],Vol[2],Vol[3],Vol[4],double(MasterTrimDb43),int(Muted));
 }
 if(!Open)UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
#if !UE_BUILD_SHIPPING
 if(!Open)CloseVoiceProof5(true);
#endif
}

void AZeroRunner::Screen42(EScreen OldPage)
{
 if(!Capture||Reel42.IsEmpty()||Frame>0)Score42(0);
 if(Screen==EScreen::Pause&&OldPage==EScreen::Run)Sound("Pause",{},.85f,4);
 if(Screen==EScreen::Run&&OldPage==EScreen::Pause)Sound("Resume",{},.85f,4);
 if(Screen==EScreen::Results&&OldPage!=Screen){
  if(!Crushed)Cue42("Round_End","round_end",{},.8f,4);
  Cue42("Results","results",{},.75f,4);
 }
}

void AZeroRunner::Score42(float D)
{
 if(Mixes42.Num()<3)return;
 for(int j=0;j<5;++j){
  const int Level=Muted?0:FMath::Clamp(Vol[j],0,100);
  if(LastVolume42[j]==Level)continue;
  const float Gain=Level*.01f*(j==0?FMath::Pow(10.f,MasterTrimDb43/20.f):1.f);
  if(Mixes42[0]&&Classes42[j])UGameplayStatics::SetSoundMixClassOverride(this,Mixes42[0],Classes42[j],Gain,1.f,D>0?.05f:0.f,true);
  LastVolume42[j]=Level;
 }
 const bool Pause=Halted11();
 const bool Game=Screen==EScreen::Run||Pause;
 const FString RequestedTrack=WantTrack10();
 const bool Change=Track42!=RequestedTrack;
 if(Change){
  // The opening sound hands over slowly, a pick from the menu at once.
  const float FadeSeconds=Track42.IsEmpty()?0.f:Track42==Music10::Opening?2.6f:MusicFade10;
  if(auto* Previous=Music42.Get())Previous->FadeOut(FadeSeconds,0.f);
  Track42=RequestedTrack;
  // The import trims all loops to the level of the opening sound.
  Music42=Cue42(RequestedTrack,"soundtrack",{},1.22f,1,FadeSeconds);
  if(Music42.IsValid()&&!Game)Played36=true;
 }
 const bool PauseChange=Paused42!=Pause;
 if(PauseChange){
  Paused42=Pause;
  if(Mixes42[1]){
   if(Pause)UGameplayStatics::PushSoundMixModifier(this,Mixes42[1]);
   else UGameplayStatics::PopSoundMixModifier(this,Mixes42[1]);
  }
  for(const auto& Voice:Voices)if(Voice.Bus==2)if(auto* A=Voice.Source.Get())A->SetPaused(Pause);
 }
 if(Change||PauseChange){
  for(const auto& Voice:Voices)if(Voice.Bus==1)if(auto* A=Voice.Source.Get()){
   A->SetLowPassFilterFrequency(Pause?800.f:20000.f);A->SetLowPassFilterEnabled(Pause);
  }
 }
}

void AZeroRunner::Mix(float D)
{
 Score42(D);
 if(Screen!=EScreen::Run)UpdateAtmosphere(D);
 if(Paused42)return;
 DebrisAudio(D);
 StreetSound37(D);
 if(Screen==EScreen::Run&&!Crushed)Movement42(D);
}
