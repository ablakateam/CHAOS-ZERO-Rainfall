#include "Footage12.h"
#include "Zero.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Footage12
{
const TCHAR* const Names[]={TEXT("1_Goal"),TEXT("2_Controls"),TEXT("3_Weapons"),TEXT("4_Debris"),TEXT("5_Echo")};
void Dress(FSlateBrush (&Set)[5],UObject* Picture,FVector2f Size)
{
 for(int32 I=0;I<5;++I){
  auto& B=Set[I];
  B=FSlateBrush();
  B.DrawAs=ESlateBrushDrawType::Image;
  B.ImageSize=Size;
  B.SetResourceObject(Picture);
  if(I){const FVector2f At(.5f*((I-1)%2),.5f*((I-1)/2));B.SetUVRegion(FBox2f(At,At+FVector2f(.5f,.5f)));}
 }
}
}

void FFootage12::Load(AZeroRunner& G)
{
 if(Reel.Num())return;
 Reel.SetNum(Films);
 const FString Folder12=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Help12"));
 TArray<FString> Rows12;
 FFileHelper::LoadFileToStringArray(Rows12,*(Folder12/TEXT("Help12.txt")));
 for(const FString& Line:Rows12){
  TArray<FString> Words;
  Line.ParseIntoArrayWS(Words);
  if(Words.Num()<3)continue;
  for(int32 I=0;I<Films;++I)if(Words[0]==Footage12::Names[I]){
   Reel[I].Cuts.Reset();
   for(int32 K=1;K<Words.Num();++K)Reel[I].Cuts.Add(FCString::Atod(*Words[K]));
  }
 }
 for(int32 I=0;I<Films;++I){
  const FString Path=Folder12/Footage12::Names[I];
  if(!FPaths::FileExists(Path+TEXT(".mp4")))continue;
  auto* Source=NewObject<UFileMediaSource>(&G);
  Source->PrecacheFile=false;
  Source->SetFilePath(Path+TEXT(".mp4"));
  Reel[I].Source=TStrongObjectPtr<UFileMediaSource>(Source);
 }
 auto* Machine=NewObject<UMediaPlayer>(&G);
 Machine->PlayOnOpen=true;
 Machine->NativeAudioOut=false;
 Machine->SetLooping(true);
 Machine->SetDesiredPlayerName(TEXT("WmfMedia"));
 Player=TStrongObjectPtr<UMediaPlayer>(Machine);
 auto* Picture=NewObject<UMediaTexture>(&G);
 Picture->NewStyleOutput=true;
 Picture->EnableGenMips=false;
 Picture->AutoClear=false;
 Picture->SetMediaPlayer(Machine);
 Picture->UpdateResource();
 Surface=TStrongObjectPtr<UMediaTexture>(Picture);
 Footage12::Dress(Moving,Picture,FVector2f(1536.f,1024.f));
}

void FFootage12::Close()
{
 if(Open!=INDEX_NONE&&Player.IsValid())Player->Close();
 Open=INDEX_NONE;Live=Failed=false;Now=0.;Step=0;Part=0.f;Waited=0.f;
}

void FFootage12::Tick(AZeroRunner& G,int32 Wanted,float D)
{
 if(Wanted<0||Wanted>=Films){Close();return;}
 Load(G);
 if(Reel[Wanted].Cuts.Num()<2){Close();return;}
 if(Open!=Wanted){
  Close();
  Open=Wanted;
  auto& F=Reel[Open];
  if(!F.First.IsValid()){
   const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Help12")/Footage12::Names[Open])+TEXT(".jpg");
   if(FPaths::FileExists(Path))F.First=TStrongObjectPtr<UTexture2D>(FImageUtils::ImportFileAsTexture2D(Path));
  }
  Footage12::Dress(Still,F.First.Get(),FVector2f(1536.f,1024.f));
  Failed=!F.Source.IsValid()||!Player->OpenSource(F.Source.Get());
 }
 const auto& Cuts=Reel[Open].Cuts;
 const double Long=FMath::Max(.1,Cuts.Last());
 Waited+=D;
 if(!Failed){
  if(Player->HasError()||(!Live&&Waited>5.f)){
   Failed=true;Live=false;
   Player->Close();
   UE_LOG(LogTemp,Warning,TEXT("Footage12 film %d cannot be played, its first frame stands in"),Open+1);
  }else if(Player->IsReady()){
   if(!Player->IsPlaying())Player->Play();
   const double T=Player->GetTime().GetTotalSeconds();
   if(!Live&&T>.02&&Surface->GetWidth()>64){
    Live=true;
    UE_LOG(LogTemp,Display,TEXT("Footage12 film %d plays after %.2f s, %d x %d, %d steps"),Open+1,Waited,Surface->GetWidth(),Surface->GetHeight(),Cuts.Num()-1);
   }
   if(Live)Now=T;
  }
 }
 if(Failed)Now+=D;
 Now=FMath::Fmod(Now,Long);
 Step=0;
 while(Step+2<Cuts.Num()&&Now>=Cuts[Step+1])++Step;
 Part=float(FMath::Clamp((Now-Cuts[Step])/FMath::Max(.05,Cuts[Step+1]-Cuts[Step]),0.,1.));
}
