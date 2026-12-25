#include "Zero.h"
#include "Tracks10.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "FileMediaSource.h"
#include "HAL/FileManager.h"
#include "MediaPlayer.h"
#include "MediaPlayerFacade.h"
#include "MediaPlaylist.h"
#include "MediaTexture.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#if UE_BUILD_DEVELOPMENT
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#endif

namespace TitleCinema6
{
 // The strongest 100 ms RMS rise in bins 2..7 of each second of the
 // two original stereo mixes. Keep cue gaps <= 1.5 s even at the seam.
 // Scripts/MeasureAttract6.py regenerates these marks from Tests/Audio42.csv.
 constexpr uint8 Echo[]={
  2,2,2,2,2,6,2,6,4,2,5,3,6,4,6,2,3,3,6,5,7,4,2,7,
  5,6,3,7,7,7,3,7,4,6,3,3,7,7,5,6,2,3,6,4,4,4,4,5,
  5,4,5,7,2,4,6,5,6,3,7,3,6,4,2,6,3,4,3,5,4,7,6,5};

 static const FTrack10* Now(const FString& Family)
 {
  static const FTrack10 Opening{Music10::Opening,TEXT(""),72.,MakeConstArrayView(Echo)};
  return Family==Music10::Opening?&Opening:Music10::Find(Family);
 }

 double NextCue(const FTrack10& Track,double Phase,double Target,bool Retry)
 {
  const auto Bins=Track.Marks;
  double Best=0.,Score=DBL_MAX;
  for(int32 I=0;I<Bins.Num();++I){
   const double Mark=I+.1*Bins[I];
   const double Ahead=FMath::Fmod(Mark-Phase+Track.Seconds,Track.Seconds);
   if(Ahead<.55)continue; // leave time for the local decoder to open
   const double Error=Retry?Ahead:FMath::Abs(Ahead-Target);
   if(Error<Score){Best=Mark;Score=Error;}
  }
  return Best;
 }
}

// Game-thread state. Only the ordinary title menu receives input. The
// background does not register a Slate filter or observe raw mouse/sensor data.
struct FAttract5 final
{
 double Live=0.,Phase=0.,LastSample=-1.,Cue=-1.,Time=0.,Late=0.,Wait=0.,Stall=0.;
 int32 Next=0,Pending=INDEX_NONE,CursorEvents=0,LastCursorEvents=0,Retries=0,Attempts=0;
 const FTrack10* Heard=nullptr;
 bool First=true,Playing=false,Hardware=false,Visible=false,Presented=false,Active=false;
#if UE_BUILD_DEVELOPMENT
 int32 Seen=0,Inputs=0,InputFrame=INDEX_NONE,PriorRow=0;
 bool KeyDown=false;
 FString Rows;
#endif

 // Independent of UE_LOG, which is compiled out of Shipping. No per-frame I/O.
 void Note(const AZeroRunner& G,const TCHAR* Event) const
 {
  const FString Dir=FPaths::ProjectSavedDir()/TEXT("Display");
  const FString Path=Dir/TEXT("Title.log");
  auto& Files=IFileManager::Get();
  Files.MakeDirectory(*Dir,true);
  const FString Line=FString::Printf(TEXT("%s game=%.3f track=%s echo=%.3f cue=%.3f clip=%d media=%.3f retry=%d %s\n"),
      *FDateTime::UtcNow().ToIso8601(),double(G.Clock),*G.Track42,Phase,Cue,Pending,Time,Retries,Event);
  const uint32 Flags=Files.FileSize(*Path)>=64*1024?0u:uint32(FILEWRITE_Append);
  FFileHelper::SaveStringToFile(Line,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&Files,Flags);
 }

 void Close(AZeroRunner& G)
 {
  if(Pending!=INDEX_NONE&&G.ClipPlayer5)G.ClipPlayer5->Close();
  G.ClipAlpha5=0.f;G.ClipVisible5=INDEX_NONE;
  Pending=INDEX_NONE;Playing=Hardware=Visible=Presented=false;Time=Wait=Stall=Live=0.;
 }

 void Retry(AZeroRunner& G,const TCHAR* Reason)
 {
  ++Retries;
  Note(G,Reason);
  // A bad asset cannot starve the other four. Try it once more on the
  // next available music mark and revisit it on the next rotation.
  if(++Attempts>=2){Next=(Pending+1)%5;Attempts=0;}
  Close(G);
 }

 void Update(AZeroRunner& G,float D)
 {
  if(Visible&&!Presented&&G.ClipDrawn5){Presented=true;Note(G,TEXT("background visible"));}
  G.ClipDrawn5=false;G.ClipSeconds5=0.;G.ClipHardware5=false;
  const auto* Track=TitleCinema6::Now(G.Track42);
  const bool Title=G.Screen==EScreen::Title&&!G.Opening36()&&G.MenuIn36>.57f;
  if(!Title||!Track){
   if(Active){
    Note(G,TEXT("leave title"));
    Close(G);Active=false;First=true;Attempts=0;
   }
   return;
  }
  if(!Active){Active=true;Note(G,TEXT("title visible"));}
  // If the muted track is virtualized, extrapolate the mixer cursor.
  const double Loop=Track->Seconds;
  // Another loop keeps no time with the old one. Drop a cut that only waits.
  if(Heard!=Track){
   if(Heard&&Pending!=INDEX_NONE&&!Playing)Close(G);
   Heard=Track;Phase=0.;
  }
  if(LastCursorEvents==CursorEvents)Phase=FMath::Fmod(Phase+D,Loop);
  LastCursorEvents=CursorEvents;
  auto& Player=*G.ClipPlayer5;
  if(!Visible)Live+=D;
  if(Pending==INDEX_NONE){
   const double Target=First?3.85:6.30;
   const bool RetryNow=Attempts>0;
   if(!RetryNow&&Live<Target-2.)return;
   Cue=TitleCinema6::NextCue(*Track,Phase,Target-Live,RetryNow);
   Pending=Next;Late=0.;
   Note(G,TEXT("preload"));
   // Open one known cut only. Opening the playlist would auto-advance.
   if(!Player.OpenSource(G.ClipList5->Get(Pending)))Retry(G,TEXT("open rejected"));
   return;
  }
  Wait+=D;
  if(Visible&&!Presented&&Wait>.9){Retry(G,TEXT("menu composite unavailable"));return;}
  const double Relative=FMath::Fmod(Phase-Cue+Loop*1.5,Loop)-.5*Loop;
  if(!Playing){
   if(Player.HasError()){Retry(G,TEXT("open failed"));return;}
   if(Wait>3.5||Relative>.35){Retry(G,TEXT("pre-roll missed cue"));return;}
   if(Relative<-.012||!Player.IsReady())return;
   if(Player.GetNumTracks(EMediaPlayerTrack::Audio)!=0||Player.GetNumTracks(EMediaPlayerTrack::Video)!=1||
      Player.GetPlayerName()!=TEXT("WmfMedia")){Retry(G,TEXT("unexpected player or streams"));return;}
   if(!Player.Play()){Retry(G,TEXT("play rejected"));return;}
   Playing=true;Late=Relative;Wait=0.;
  }
  const double Previous=Time;
  Time=Player.GetTime().GetTotalSeconds();
  if(Visible&&(Time>=4.62||(Previous>=4.55&&!Player.IsPlaying()))){
   Note(G,TEXT("complete"));
   Next=(Pending+1)%5;First=false;Attempts=0;
   Close(G);return;
  }
  Stall=Time>Previous?0.:Stall+D;
  if(Wait>5.25||Stall>.6||Player.HasError()){Retry(G,TEXT("decoder stalled"));return;}
  if(!Hardware){
   const FString Info=Player.GetPlayerFacade()->GetInfo();
   Hardware=Info.Contains(TEXT("Video decoded on GPU"));
   if(Info.Contains(TEXT("Video decoded on CPU"))||(!Hardware&&Wait>.40)){
    Retry(G,TEXT("D3D11 hardware decode unavailable"));return;
   }
  }
  if(!Hardware||!Player.IsPlaying()||Time<.015||G.ClipTexture5->GetWidth()!=1920||
     G.ClipTexture5->GetHeight()!=1080){
   if(Wait>.45)Retry(G,TEXT("no decoded 1080p surface"));
   return;
  }
  Visible=true;
  // The 24 fps cuts lose their final WMF sample around 4.75 s.
  const double Fade=FMath::Min(FMath::SmoothStep(.015,.515,Time),1.-FMath::SmoothStep(4.10,4.60,Time));
  G.ClipSeconds5=Time;G.ClipHardware5=Hardware;
  G.ClipAlpha5=float(Fade);G.ClipVisible5=Fade>0.?Pending:INDEX_NONE;
 }
};

void AZeroRunner::BeginCinema5()
{
 if(Test||Demo||BootProof||KeyTest||(Capture&&Reel42!="Attract5")||
    (PerfTitle&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroAttractPerf5"))))return;
 Cinema5=MakeShared<FAttract5>();
 const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Attract5"));
 constexpr const TCHAR* Files[]={TEXT("01_Run.mp4"),TEXT("02_Blast.mp4"),TEXT("03_Debris.mp4"),
                                 TEXT("04_Impact.mp4"),TEXT("05_Rebar.mp4")};
 ClipList5=NewObject<UMediaPlaylist>(this);
 for(const TCHAR* Name:Files){
  auto* Clip=NewObject<UFileMediaSource>(this);
  Clip->PrecacheFile=false;
  Clip->SetFilePath(Directory/Name);
  if(!ClipList5->Add(Clip)){
   Cinema5->Note(*this,TEXT("cannot allocate playlist entry"));
   EndCinema5();return;
  }
 }
 ClipPlayer5=NewObject<UMediaPlayer>(this);
 ClipPlayer5->PlayOnOpen=false;
 ClipPlayer5->NativeAudioOut=false;
 ClipPlayer5->SetLooping(false);
 ClipPlayer5->SetDesiredPlayerName(TEXT("WmfMedia"));
 ClipTexture5=NewObject<UMediaTexture>(this);
 ClipTexture5->NewStyleOutput=true;
 ClipTexture5->EnableGenMips=false;
 ClipTexture5->AutoClear=false;
 ClipTexture5->SetMediaPlayer(ClipPlayer5.Get());
 ClipTexture5->UpdateResource();
 Cinema5->Note(*this,TEXT("init"));
}

void AZeroRunner::EndCinema5()
{
 if(Cinema5){
  Cinema5->Close(*this);
  Cinema5.Reset();
 }
 if(ClipTexture5)ClipTexture5->SetMediaPlayer(nullptr);
 ClipTexture5=nullptr;ClipPlayer5=nullptr;ClipList5=nullptr;
}

void AZeroRunner::EchoCursor5(const UAudioComponent* Source,const USoundWave*,float Fraction)
{
 if(!Cinema5||Source!=Music42.Get()||!FMath::IsFinite(Fraction)||Fraction<0.f)return;
 auto& S=*Cinema5;
 const auto* Track10=TitleCinema6::Now(Track42);
 if(!Track10)return;
 const double Duration=Track10->Seconds;
 const double Sample=FMath::Fmod(double(Fraction),1.)*Duration;
 if(S.LastSample==Sample)return; // duplicate callbacks must not freeze a muted title
 S.Phase=S.LastSample=Sample;
 ++S.CursorEvents;
}

void AZeroRunner::AdvanceCinema5(float D)
{
 if(Cinema5)Cinema5->Update(*this,D);
}

bool AZeroRunner::ProofCinema5(bool Finish)
{
#if UE_BUILD_DEVELOPMENT
 if(!Cinema5||!Capture||Reel42!="Attract5"||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))return false;
 auto& S=*Cinema5;
 if(Finish)return FFileHelper::SaveStringToFile(S.Rows,*(Folder/TEXT("attract6.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
      &&S.Seen==31&&S.Inputs==2&&S.CursorEvents>0;
 // The offscreen movie normally bypasses Controls. Use the same input
 // injection route as InputProof, one press per tick, never writing Row.
 if(S.Inputs>=2)return true;
 const FKey Key=S.Inputs==0?EKeys::Down:EKeys::Up;
 auto Inject=[&](bool Press){
  PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
     Key,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 if(S.KeyDown){
  Controls(1.f/30.f);
  Inject(false);
  const int32 Expected=(S.PriorRow+(S.Inputs==0?1:Rows()-1))%Rows();
  if(Screen==EScreen::Title&&Row==Expected&&ClipVisible5==0&&ClipAlpha5>.95f)++S.Inputs;
  S.KeyDown=false;
 }else if(ClipVisible5==0&&ClipAlpha5>.95f&&S.Time>(S.Inputs==0?1.1:2.7)){
  S.PriorRow=Row;S.InputFrame=Frame-1;S.KeyDown=true;
  Inject(true);
 }
 return true;
#else
 return false;
#endif
}

void AZeroRunner::SampleCinema5()
{
#if UE_BUILD_DEVELOPMENT
 if(!Cinema5||Reel42!="Attract5")return;
 auto& S=*Cinema5;
 if(ClipDrawn5&&ClipVisible5>=0&&ClipAlpha5>.95f)S.Seen|=1<<ClipVisible5;
 if(S.Rows.IsEmpty())S.Rows=TEXT("frame,game_s,engine,track,cursor_events,echo_s,cue_s,start_late_s,live_s,clip,media_s,alpha,gpu,drawn,inputs,last_input,retries,title,row,tl_x,tl_y,tr_x,tr_y,br_x,br_y,bl_x,bl_y\n");
 S.Rows+=FString::Printf(TEXT("%d,%.6f,%llu,%s,%d,%.6f,%.6f,%.6f,%.5f,%d,%.6f,%.6f,%d,%d,%d,%d,%d,%d,%d"),
   int(Frame)-1,double(Clock),(unsigned long long)GFrameCounter,*Track42,S.CursorEvents,S.Phase,S.Cue,S.Late,S.Live,
   ClipVisible5,S.Time,double(ClipAlpha5),int(S.Hardware),int(ClipDrawn5),S.Inputs,S.InputFrame,S.Retries,
   int(Screen==EScreen::Title&&!Opening36()&&MenuIn36>.57f),Row);
 for(const auto UV:{FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)}){
  FVector2D XY(-1.,-1.);
  if(TitlePanel&&TitlePanel->IsVisible()){
   const FVector2D Offset=(TitlePanel->GetPivot()-UV)*TitlePanel->GetCurrentDrawSize();
   PC->ProjectWorldLocationToScreen(TitlePanel->GetComponentTransform().TransformPosition({0.,Offset.X,Offset.Y}),XY);
  }
  S.Rows+=FString::Printf(TEXT(",%.3f,%.3f"),XY.X,XY.Y);
 }
 S.Rows+=TEXT("\n");
#endif
}
