#include "Zero.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Contact41.inl"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "VoiceBudget5.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundNodeModulator.h"
#include "Sound/SoundNodeRandom.h"
#include "Sound/SoundNodeWavePlayer.h"

namespace Contact41
{
static void Audio(AZeroRunner& G,const TCHAR* Stage,const TCHAR* Name,int Group,const FVector& P,double Wait,double Rest)
{
 if(!Record(G))return;
 FString CsvRow=Stamp(G)+FString::Printf(TEXT(",%s,%s,%d,%.8f,%.8f"),Stage,Name,Group,Wait,Rest)+XYZ(P)+TEXT("\n");
 Append(G,TEXT("audio41.csv"),TEXT("frame,engine,clock_s,stage,clip,group,wait_s,cooldown_s,x,y,z\n"),CsvRow);
}
}

namespace Acoustics44
{
// Keep the cooked range assets immutable. Their attenuation settings can
// be shared between emitters on opposite sides of the same wall.
static void Spatial(UAudioComponent& Voice,float Metres,bool WindowBreak)
{
 if(!Voice.AttenuationSettings)return;
 auto Range=Voice.AttenuationSettings->Attenuation;
 const float Radius=float(Range.AttenuationShapeExtents.X);
 // Preserve the close slope and add a quiet tail across the street.
 // The old emitter/impact envelopes ended abruptly at 18 and 44 m.
 if(WindowBreak&&Radius<1400.f){
  // The glass attack carries across the street. Keep the narrow high
  // frequency tail directional, unobtrusive up close and occluded by walls.
  Range.FalloffDistance=7800.f-Radius;
  Range.DistanceAlgorithm=EAttenuationDistanceModel::Custom;
  auto* Curve=Range.CustomAttenuationCurve.GetRichCurve();
  Curve->Reset();
  auto Key=[Curve,Radius](float D,float Y){
   Curve->SetKeyInterpMode(Curve->AddKey((D-Radius)/(7800.f-Radius),Y),RCIM_Linear);
  };
  Key(Radius,1.f);Key(2000.f,.71f);Key(4300.f,.36f);Key(6200.f,.11f);Key(7800.f,0.f);
 }else if(Range.DistanceAlgorithm==EAttenuationDistanceModel::Linear&&Range.FalloffDistance>0.f&&
    Radius+Range.FalloffDistance<7800.f){
  const float OldSpan=Range.FalloffDistance;
  Range.FalloffDistance=7800.f-Radius;
  Range.DistanceAlgorithm=EAttenuationDistanceModel::Custom;
  auto* Curve=Range.CustomAttenuationCurve.GetRichCurve();
  Curve->Reset();
  auto Key=[Curve](float X,float Y){Curve->SetKeyInterpMode(Curve->AddKey(X,Y),RCIM_Linear);};
  Key(0.f,1.f);
  Key(.85f*OldSpan/Range.FalloffDistance,.15f);
  Key(OldSpan/Range.FalloffDistance,.065f);
  Key(1.f,0.f);
 }
 Range.bAttenuateWithLPF=true;
 Range.LPFRadiusMin=Radius;
 Range.LPFRadiusMax=Radius+Range.FalloffDistance;
 Range.LPFFrequencyAtMin=20000.f;
 Range.LPFFrequencyAtMax=3600.f;
 // Avoid occluding our own footsteps and close gear at the camera.
 Range.bEnableOcclusion=Metres>4.f;
 Range.OcclusionTraceChannel=ECC_Visibility;
 Range.OcclusionLowPassFilterFrequency=2650.f;
 Range.OcclusionVolumeAttenuation=.55f;
 Range.OcclusionInterpolationTime=.08f;
 Range.bEnableReverbSend=true;
 Range.ReverbSendMethod=EReverbSendMethod::Linear;
 Range.ReverbWetLevelMin=.10f;
 Range.ReverbWetLevelMax=.39f;
 Range.ReverbDistanceMin=Radius;
 Range.ReverbDistanceMax=Range.LPFRadiusMax;
 Voice.AdjustAttenuation(Range);
}

#if !UE_BUILD_SHIPPING
static bool Solo(const AZeroRunner& G)
{
 static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("ZeroSolo44"));
 return Requested&&G.Capture&&G.Reel42=="Probe";
}

// R4_Run05 submissions, including the randomized gain and pitch. Exercise
// the normal distance delay, attenuation and mixer in disjoint windows.
// The near control checks that a missing distant cue is not bad PCM.
static void Replay(AZeroRunner& G)
{
 const int N=G.Frame-1;
 // Four disputed submissions from H403 Run, in non-overlapping windows.
 // Gain is the logged post-presence value. The synthetic sync labels bypass
 // the original presence boost, so the mixer receives that value only once.
 static const bool Run=FParse::Param(FCommandLine::Get(),TEXT("ZeroSoloRun44"));
 if(Run){
  static const bool Near=FParse::Param(FCommandLine::Get(),TEXT("ZeroSoloNear44"));
  FAcoustic42 ReplayCue;
  double Distance=0.;
  switch(N){
   case 18: ReplayCue.Name="Wood_Hit";ReplayCue.Sync="solo44_568";
    ReplayCue.Gain=.370636f;ReplayCue.Pitch=.998220f;Distance=58.5936;break;
   case 72: ReplayCue.Name="Sign";ReplayCue.Sync="solo44_570";
    ReplayCue.Gain=.533531f;ReplayCue.Pitch=1.014053f;Distance=63.9538;break;
   case 132: ReplayCue.Name="Slabs";ReplayCue.Sync="solo44_477";
    ReplayCue.Gain=.285690f;ReplayCue.Pitch=1.017800f;Distance=26.2910;break;
   case 248: ReplayCue.Name="Slabs";ReplayCue.Sync="solo44_665";
    ReplayCue.Gain=.556136f;ReplayCue.Pitch=.972265f;Distance=59.2939;break;
   default:return;
  }
  if(ReplayCue.Name=="Slabs"){
   // Structural category selects the original 128 m attenuation profile.
   ReplayCue.Group=int(EBreakCue::Slab);ReplayCue.Mass=100.f;
  }
  ReplayCue.P=G.Eye+FVector(Near?250.:Distance*100.,0.,0.);
  G.Audio42(ReplayCue);
  return;
 }
 if(N!=18&&N!=72&&N!=169)return;
 FAcoustic42 R;
 const bool Slab=N==169;
 R.Name=Slab?"Slabs":"Wood_Hit";
 R.Sync=Slab?"solo44_469":N==18?"solo44_576":"solo44_576_near";
 R.P=G.Eye+FVector(Slab?2176.14:N==18?6410.42:250.,0.,0.);
 R.Gain=Slab?.392889f:.406620f;
 R.Pitch=Slab?.972819f:.973436f;
 if(Slab){R.Group=int(EBreakCue::Slab);R.Mass=2190.76f;}
 G.Audio42(R);
}
#endif
}

void AZeroRunner::InitDebrisAudio()
{
 auto Add=[this](const TCHAR* Family,const TCHAR* File){
  Families42.FindOrAdd(Family).Add(File);
  auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Zero/Audio/Owner/Waves/%s.%s"),File,File));
  Clips.Add(File,Wave);
  if(!Wave)++Failures42;
 };
 #include "OwnerWaves.inl"
 for(auto& Pair:Families42){
  const FString Path=TEXT("/Game/Zero/Audio/Owner/Cues/Cue_")+Pair.Key+TEXT(".Cue_")+Pair.Key;
  auto* Cue=LoadObject<USoundCue>(nullptr,*Path);
  if(!Cue){++Failures42;continue;}
  Cues42.Add(Pair.Key,Cue);
  USoundNode* Root42=Cue->FirstNode;
  if(auto* Mod=Cast<USoundNodeModulator>(Root42))Root42=Mod->ChildNodes.Num()?Mod->ChildNodes[0].Get():nullptr;
  auto* Selector=Cast<USoundNodeRandom>(Root42);
  if(!Selector||!Selector->bRandomizeWithoutReplacement||Selector->ChildNodes.Num()!=Pair.Value.Num()){
   ++Failures42;
   UE_LOG(LogTemp,Error,TEXT("Invalid owner sound cue %s"),*Path);
   continue;
  }
  TArray<FString> Variants;
  for(auto& Child:Selector->ChildNodes)if(auto* Leaf=Cast<USoundNodeWavePlayer>(Child)){
   if(auto* Source42=Leaf->GetSoundWave())Variants.Add(Source42->GetName());
  }
  // During asynchronous asset loading soft references may not be published
  // yet. The generated manifest has the same authored ordering.
  if(Variants.Num()==Pair.Value.Num())Pair.Value=MoveTemp(Variants);
 }
 const FString Dir=TEXT("/Game/Zero/Audio/Owner/Mix/");
 // Apply the same settings to projects with existing owner assets.
 // This runs once before playback. No mixer-thread writes or asset saves.
 for(const auto& Item:RainfallAudio5::Counts){
  const FString Name=FString(TEXT("CC_"))+Item.Name;
  auto* Limit=LoadObject<USoundConcurrency>(nullptr,*(Dir+Name+"."+Name));
  if(!Limit||!Limit->Concurrency.SetMaxCount(Item.Count))++Failures42;
 }
 if(auto* Mixer=GetWorld()->GetAudioDeviceRaw())
  UE_LOG(LogTemp,Display,TEXT("Rainfall mixer voice budget %d"),Mixer->GetMaxChannels());
 for(FString N:{"SC_Master","SC_Music","SC_SFX","SC_Ambience","SC_UI"})
  if(!Classes42.Add_GetRef(LoadObject<USoundClass>(nullptr,*(Dir+N+"."+N))))++Failures42;
 for(FString N:{"SM_Settings","SM_Pause","SM_Duck","SM_Time"})
  if(!Mixes42.Add_GetRef(LoadObject<USoundMix>(nullptr,*(Dir+N+"."+N))))++Failures42;
 // A snapping span carries across the road. The electrical bed stays local.
 if(USoundWave* Cable=Clips.FindRef(TEXT("CZ2_Cable_Snap"))){
  auto* Range=LoadObject<USoundAttenuation>(nullptr,*(Dir+"ATT_Impact.ATT_Impact"));
  if(Range)Cable->AttenuationSettings=Range;else ++Failures42;
 }
 if(Mixes42[0])UGameplayStatics::PushSoundMixModifier(this,Mixes42[0]);
 if(NativeBody)NativeBody->RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this,[this](){Feet42();}));
 Thunder42=AudioRand.FRandRange(45,120);
 SoundLog=TEXT("time_s,cue,variant,x_cm,y_cm,z_cm,distance_cm,energy,mass_kg,pitch,gain,group_voices,total_voices\n");
}

void AZeroRunner::ClearDebrisAudio()
{
 for(const auto& Shot:Voices)if(Shot.Bus==2)if(auto* A=Shot.Source.Get())A->Stop();
 AudioBodies.Reset();Pending42.Reset();Clusters42.Reset();Settling42.Reset();
 Danger42=Focus42=Collect42=false;
 RainHold43=0.f;
 Charge42=Ready42=Air42=false;
 ArmValid42=false;LastJacket42=0;
 Sole42[0]=Sole42[1]=true;
 Fall42=Sprint42=0;Velocity42=FVector::ZeroVector;
 DuckMix42(false);
}

void AZeroRunner::DuckMix42(bool Active)
{
 if(Active)Duck42=.44f;
 if(Active==Ducked42||!Mixes42.IsValidIndex(2)||!Mixes42[2])return;
 Ducked42=Active;
 if(Active)UGameplayStatics::PushSoundMixModifier(this,Mixes42[2]);
 else UGameplayStatics::PopSoundMixModifier(this,Mixes42[2]);
}

UAudioComponent* AZeroRunner::Sound(FString Name,FVector P,float Gain,int Channel,float Pitch,int Group)
{
 return Cue42(Name,Channel==4?"ui":"hit",P,Gain,Channel);
}

UAudioComponent* AZeroRunner::Cue42(FString Name,FString Sync,FVector Point,float Gain,int Bus,float FadeSeconds)
{
 FAcoustic42 R;
 R.Name=Name;R.Sync=Sync;R.P=Point;R.Gain=Gain;R.Bus=Bus;
 return Audio42(R,FadeSeconds);
}

UAudioComponent* AZeroRunner::Audio42(FAcoustic42 R,float FadeSeconds)
{
#if !UE_BUILD_SHIPPING
 const bool Solo44=Acoustics44::Solo(*this);
 if(Solo44&&!R.Sync.StartsWith("solo44_"))return nullptr;
#endif
 if(Capture&&!Marker39&&FParse::Param(FCommandLine::Get(),TEXT("ZeroStem39")))return nullptr;
 if(R.P.ContainsNaN()||!FMath::IsFinite(R.Gain))return nullptr;
 if(!R.ID){
  R.ID=++Event42;R.Time=Clock;R.Engine=GFrameCounter;R.Frame=Frame-1;
  R.Distance=R.P.IsZero()?0.f:float(FVector::Dist(R.P,ReviewImpact&&(Demo||Capture)?ReviewEye:Eye)*.01);
  if(R.Distance>40.f&&!R.Name.EndsWith("_Loop")){
   R.Delay=FMath::Min(.25f,R.Distance/343.f);
   Pending42.Add(R);return nullptr;
  }
 }
 const auto* Pool=Families42.Find(R.Name);
 if(!Pool||!Pool->Num()){++Failures42;UE_LOG(LogTemp,Error,TEXT("Unknown audio family %s"),*R.Name);return nullptr;}
 // Resolve the family before scheduling. The trace must identify the exact
 // source, including V1 variants. A random cue alone hides its audio-thread pick.
 const int32* LastVariant=Previous42.Find(R.Name);
 const int32 N=Pool->Num();
 int32 V=LastVariant&&N>1?(*LastVariant+AudioRand.RandRange(1,N-1))%N:AudioRand.RandRange(0,N-1);
#if !UE_BUILD_SHIPPING
 if(Solo44){
  const TCHAR* Variant=R.Name=="Slabs"?TEXT("CZ2_Slabs_02"):
      R.Sync=="solo44_568"?TEXT("CZ2_Wood_Hit_03"):
      R.Sync=="solo44_570"?TEXT("CZ2_Sign_01"):TEXT("CZ2_Wood_Hit_01");
  V=Pool->IndexOfByKey(Variant);
  if(V==INDEX_NONE){++Failures42;return nullptr;}
 }
#endif
 const FString& File=(*Pool)[V];
 USoundWave* Wave=Clips.FindRef(File);
 if(!Wave)return nullptr;
 auto* Cue=Cues42.FindRef(R.Name).Get();
 auto* Mod=Cue?Cast<USoundNodeModulator>(Cue->FirstNode.Get()):nullptr;
 if(Mod&&!Marker39
#if !UE_BUILD_SHIPPING
    &&!Solo44
#endif
 ){
  R.Pitch=AudioRand.FRandRange(Mod->PitchMin,Mod->PitchMax);
  R.Gain*=AudioRand.FRandRange(Mod->VolumeMin,Mod->VolumeMax);
 }
 if(R.Sync=="rain_grate")R.Pitch*=1.19f;
 else if(R.Sync=="rain_cover")R.Pitch*=.89f;
 else if(R.Sync=="rain_ring")R.Pitch*=1.06f;
 else if(R.Sync=="rebar_scrape")R.Pitch*=.76f;
 else if(R.Sync.StartsWith("rival_foot"))R.Pitch*=.87f; // Heavier boots than Nova's.
 // A single unmodulated source can use the graph directly. Resolve larger
 // pools to a leaf before play so the logged file and heard variant agree.
 USoundBase* Source42=Wave;
 if(Cue&&!Mod&&N==1)Source42=Cue;
 // Preserve distant perspective. Windblown paper and awnings use the
 // Impacts family too, but must never drive the rain envelope.
 const bool Step43=R.Sync.StartsWith("foot_plant")||R.Sync=="landing"||R.Name=="Skid";
 const bool Hit=R.Sync=="hit"||R.Sync=="impact"||R.Sync=="prop_break"||R.Sync=="sign_break"||
  R.Sync=="hydrant_break"||R.Sync=="snap"||R.Sync=="contact";
 const float PresenceDb=Step43?4.f:Hit?3.8f*(1.f-FMath::SmoothStep(12.f,28.f,R.Distance)):0.f;
 if(PresenceDb>0.f)R.Gain*=FMath::Pow(10.f,PresenceDb/20.f);
 auto* A=UGameplayStatics::CreateSound2D(this,Source42,R.Gain,R.Pitch,0.f,nullptr,false,true);
 if(!A)return nullptr;
 A->bStopWhenOwnerDestroyed=true;
 if(Cinema5&&R.Sync=="soundtrack")
  A->OnAudioPlaybackPercentNative.AddUObject(this,&AZeroRunner::EchoCursor5);
 // Tame the bright transient families without filtering the whole SFX bus.
 const float Cutoff44=R.Sync=="rain_cover"?3200.f:R.Sync=="rain_ring"?6100.f:
  R.Name=="Glass_Hit"||R.Name=="Glassfront"?7900.f:
  R.Name=="Spark"||R.Name=="Lamp"||R.Name=="Contact"?9600.f:0.f;
 if(Cutoff44>0.f){A->SetLowPassFilterFrequency(Cutoff44);A->SetLowPassFilterEnabled(true);}
 if(!R.P.IsZero()&&Wave->NumChannels==1){
  A->bAllowSpatialization=true;
  A->SetUISound(false);
  A->AttenuationSettings=Wave->AttenuationSettings;
  // A shower of small chips stays local. Structural members and slabs
  // carry across the street, using the same range as the fracture.
  if(R.Group>=0&&R.Mass>=100.f&&(R.Name=="Slabs"||R.Name=="Metal_Hit")){
   if(USoundWave* Structural=Clips.FindRef(TEXT("CZ2_Frame_Fracture")))A->AttenuationSettings=Structural->AttenuationSettings;
  }
  if(R.Name=="Splash"||R.Name=="Hydrant_Burst"){
   if(USoundWave* Impact=Clips.FindRef(TEXT("CZ2_Cable_Snap")))A->AttenuationSettings=Impact->AttenuationSettings;
  }
  Acoustics44::Spatial(*A,R.Distance,R.Name=="Glass_Hit"&&R.Group>=0&&!R.GroundFX5&&R.Mass>0.f);
  A->SetWorldLocation(R.P);
 }
#if !UE_BUILD_SHIPPING
 if(Capture&&!Folder.IsEmpty()&&Phase!=91&&A->bOverrideAttenuation){
  const auto& Att=A->AttenuationOverrides;
  FString Details=FString::Printf(TEXT("%d,%s,%.4f,%.4f,%.3f,%.3f,%.3f,%d,%d\n"),
   R.ID,*R.Sync,R.Distance,Clock,(double(Att.AttenuationShapeExtents.X)+Att.FalloffDistance)*.01,
   Att.LPFFrequencyAtMax,Cutoff44,int(Att.bEnableOcclusion),ReverbZone44);
  Contact41::Append(*this,TEXT("spatial44.csv"),TEXT("event_id,sync,distance_m,trigger_s,range_m,far_lpf_hz,source_lpf_hz,occlusion_enabled,zone\n"),Details);
 }
#endif
#if !UE_BUILD_SHIPPING
 // Bind before Play or FadeIn so the leading silence and first real samples are measured.
 AttachVoiceProof5(*A,R,File,Wave->NumChannels);
#endif
 if(FadeSeconds>0)A->FadeIn(FadeSeconds,1.f,0.f);
 else A->Play(R.From10);
 if(!IsValid(A)||!A->IsPlaying())return nullptr;
 if(!Muted&&Vol[2]>0&&Screen==EScreen::Run&&(PresenceDb>=1.f||R.Sync=="release"||R.Sync=="catch"||R.Sync=="take_off"))
  RainHold43=.16f;
 if(LastVariant&&N>1&&*LastVariant==V)++Repeat42;
 Previous42.Add(R.Name,V);
 if(R.Name.StartsWith("Blast_")||R.Name=="Tower_Collapse")DuckMix42(true);
 Voices.RemoveAll([](const FAudioShot& S){return !S.Source.IsValid()||!S.Source->IsPlaying();});
 auto& Shot=Voices.AddDefaulted_GetRef();
 Shot.Source=A;Shot.Gain=R.Gain;Shot.Bus=R.Bus;Shot.Group=R.Group;
 if(R.Sync=="pass"){
  for(const auto& Moving:Shots)if(Moving.Model.IsValid()&&Moving.P.Equals(R.P,.1)){
   Shot.Passing=Moving.Model;Shot.DryPitch=R.Pitch;break;
  }
 }
 PeakSounds=FMath::Max(PeakSounds,Voices.Num());
 if(R.Group>=0)++Playback[R.Group];
 // Stress drives the existing Test route. It needs production sound,
 // not a synchronous open, append and close per submitted voice.
 // Keep counters and playback identical, with a summary at the end.
 if(PerfTitle||!(Test||Demo||Capture||KeyTest)||(!Reel42.IsEmpty()&&Phase==91))return A;
 Contact41::Audio(*this,TEXT("submitted"),*File,R.Group,R.P,R.Delay,0.);
 if(!Folder.IsEmpty()){
  FString CsvRow=FString::Printf(TEXT("%d,%s,%.7f,%d,%llu,%s,%s,%s.wav,%.7f,%.4f,%.6f,%d,%.6f,%.6f,%.3f,%.6f\n"),
   R.ID,*R.Name,R.Time,R.Frame,(unsigned long long)R.Engine,*R.Sync,*R.Name,*File,Clock,R.Distance,R.Delay,Voices.Num(),R.Gain,R.Pitch,PresenceDb,RainLevel43);
  Contact41::Append(*this,TEXT("audio42.csv"),TEXT("event_id,event,game_time_s,frame,engine,visual_sync,family,file,trigger_s,distance_m,delay_s,voices,volume,pitch,presence_db,rain_envelope\n"),CsvRow);
 }
 if(R.Group>=0){
  int Playing=0;
  for(auto& S:Voices)if(S.Group==R.Group)++Playing;
  SoundLog+=FString::Printf(TEXT("%.4f,%s,%d,%.1f,%.1f,%.1f,%.1f,%.4f,%.2f,%.4f,%.4f,%d,%d\n"),
   Clock,*R.Name,V,R.P.X,R.P.Y,R.P.Z,R.Distance*100,R.Gain,R.Mass,R.Pitch,R.Gain,Playing,Voices.Num());
 }
 if(!R.P.IsZero()||Marker39){
  bool Blocked=false;
  if(Quiet38&&!Marker39)Blocked=GetWorld()->LineTraceTestByChannel(ReviewEye,R.P,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
  Onsets38+=FString::Printf(TEXT("%d,%.5f,%s,%.5f,%.5f,%.1f,%.1f,%.1f,%d\n"),Frame-1,Clock,*File,R.Pitch,R.Gain,R.P.X,R.P.Y,R.P.Z,Quiet38?int(Blocked):-1);
 }
 return A;
}

void AZeroRunner::BreakCue(EBreakCue Surface,FVector P,float Strength,float Mass,float Impulse42,bool GroundFX5)
{
 static const TCHAR* Names[]={TEXT("Frame_Fracture"),TEXT("Frame_Warning"),TEXT("Slabs"),TEXT("Metal_Hit"),TEXT("Rocks"),TEXT("Glass_Hit"),TEXT("Tower_Collapse")};
 const int Group=int(Surface);
 if(Screen!=EScreen::Run||Group>=int(EBreakCue::Count)||P.ContainsNaN()||!FMath::IsFinite(Strength)||Strength<.045f)return;
 FAcoustic42 R;
 R.Name=Names[Group];R.P=P;R.Group=Group;R.Sync="hit";R.Mass=Mass;
 R.GroundFX5=GroundFX5;
 R.Gain=FMath::Clamp(Strength,.18f,1.f);
 if(Surface==EBreakCue::Rend||Surface==EBreakCue::Bedrock||Surface==EBreakCue::Torsion){
  R.Sync="fracture";
  Audio42(R);return;
 }
 // All physics callbacks for the same tick compete by impulse. Keep the
 // winning origin in the suppression window after publication.
 R.Time=Clock;R.Engine=GFrameCounter;R.Impulse=Impulse42>0?Impulse42:Strength*FMath::Max(Mass,1.f);
 R.Frame=Frame-1;R.ID=++Event42;R.Distance=float(FVector::Dist(P,ReviewImpact&&(Demo||Capture)?ReviewEye:Eye)*.01);
 for(auto& C:Clusters42)if(Clock-C.Time<=.15f&&FVector::DistSquared(C.P,P)<=250000.){
  if(C.Impulse>0.f&&C.Impulse<R.Impulse)C=R;
  return;
 }
 Clusters42.Add(R);
}

void AZeroRunner::DebrisAudio(float Dt)
{
#if !UE_BUILD_SHIPPING
 // The world post-actor callback also drains this queue with Dt == 0.
 // Submit solo controls once, on the advancing audio tick.
 if(Dt>0.f&&Acoustics44::Solo(*this))Acoustics44::Replay(*this);
#endif
 if(!Shots.IsEmpty())for(const auto& Voice:Voices)if(Voice.Passing.IsValid()&&Voice.Source.IsValid()){
  for(const auto& Moving:Shots)if(Moving.Model==Voice.Passing){
   // Relative radial velocity in cm/s. Start at closest approach and
   // follow the source through recession, preserving variant detuning.
   const double Speed=FVector::DotProduct(Moving.V-GetVelocity(),(Eye-Moving.P).GetSafeNormal());
   const double Ratio=34300./(34300.-FMath::Clamp(Speed,-5500.,5500.));
   Voice.Source->SetWorldLocation(Moving.P);
   Voice.Source->SetPitchMultiplier(Voice.DryPitch*float(Ratio));
   break;
  }
 }
 for(int j=Clusters42.Num()-1;j>=0;--j){
  auto& C=Clusters42[j];
  if(C.Impulse>0){
   // Only the winning physical contact emits a dust crown. Draw on
   // contact and leave the distant voice on its original propagation clock.
   if(C.GroundFX5)Layers5.Landing(*this,C.P,C.Mass,C.Gain,C.Name);
   if(C.Distance>40){C.Delay=FMath::Min(.25f,C.Distance/343.f);Pending42.Add(C);}
   else Audio42(C);
   C.Impulse=0;
  }
  if(Clock-C.Time>.15f)Clusters42.RemoveAtSwap(j);
 }
 for(int j=Pending42.Num()-1;j>=0;--j)if(Clock>=Pending42[j].Time+Pending42[j].Delay){
  Audio42(Pending42[j]);Pending42.RemoveAtSwap(j);
 }
 if(Ducked42&&(Duck42-=Dt)<=0)DuckMix42(false);
}
