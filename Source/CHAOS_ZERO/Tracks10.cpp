#include "Tracks10.h"
#include "Zero.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace Music10
{
#include "Tracks10.inl"
TConstArrayView<FTrack10> All(){return MakeArrayView(Tracks);}
const FTrack10* Find(const FString& Family)
{
 for(const auto& T:Tracks)if(Family==T.Family)return &T;
 return nullptr;
}
}

// 0 plays all eight in turn, 1 to 8 stay on one track.
void AZeroRunner::ReadTrack10()
{
 const int32 Count=Music10::All().Num();
 const bool Proof10=Test||Demo||Capture||KeyTest||PerfTitle||ScaleProbe7;
 if(!Proof10){
  GConfig->GetInt(TEXT("Zero"),TEXT("MusicTrack"),MusicPick10,GGameUserSettingsIni);
  MusicNow10=FMath::RandHelper(Count);
 }
 FParse::Value(FCommandLine::Get(),TEXT("ZeroTrack="),MusicPick10);
 MusicPick10=FMath::Clamp(MusicPick10,0,Count);
 if(MusicPick10>0)MusicNow10=MusicPick10-1;
}

FString AZeroRunner::TrackTitle10() const {return Music10::All()[MusicNow10].Title;}

void AZeroRunner::PickTrack10(int32 Dir,bool Any)
{
 const int32 Count=Music10::All().Num();
 if(Any)MusicPick10=(MusicPick10+Count+1+Dir)%(Count+1);
 else if(MusicPick10>0)MusicPick10=(MusicPick10-1+Count+Dir)%Count+1;
 else MusicNow10=(MusicNow10+Count+Dir)%Count;
 if(MusicPick10>0)MusicNow10=MusicPick10-1;
 MusicAge10=0.f;MusicFade10=.8f;
 if(Test||Demo||Capture||KeyTest||PerfTitle||ScaleProbe7)return;
 GConfig->SetInt(TEXT("Zero"),TEXT("MusicTrack"),MusicPick10,GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);
}

// Which source belongs to this moment. A loop always runs a whole number of
// times before the next one takes over, for at least a minute and a half.
FString AZeroRunner::WantTrack10()
{
 if(Opening36()||Reel42=="Echo")return Music10::Opening;
 const auto List=Music10::All();
 MusicAge10+=float(FApp::GetDeltaTime());
 if(MusicPick10==0&&!Reel42.StartsWith("Pulse")){
  const double Loop=List[MusicNow10].Seconds;
  if(MusicAge10>=Loop*FMath::CeilToDouble(90./Loop)-2.){
   MusicNow10=(MusicNow10+1)%List.Num();MusicAge10=0.f;MusicFade10=2.f;
  }
 }
 return List[MusicNow10].Family;
}
