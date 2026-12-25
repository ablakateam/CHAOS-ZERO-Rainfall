#include "Zero.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWave.h"

void AZeroRunner::InitIdentity36()
{
 auto Art=[](FString N){return LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Zero/Art/")+N+"."+N));};
 Brand36=Art("T_Brand36");Mark36=Art("T_Mark36");Font36=Art("T_Font36");Veil36=Art("T_Veil36");
 if(Font36)Glyphs=Font36;
 Ambient37=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroAmbient37"));
 Reel36=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroReel36"));
 if((!Capture&&!Test&&!Demo)||Reel36){Intro36=0;MenuIn36=0;}
}
bool AZeroRunner::Opening36() const
{
 return Intro36<5.6f&&Screen==EScreen::Title;
}
bool AZeroRunner::SkipOpening36()
{
 for(FKey Key:{EKeys::SpaceBar,EKeys::Enter,EKeys::Escape,EKeys::LeftMouseButton,EKeys::Gamepad_FaceButton_Bottom}){
  if(!PC->WasInputKeyJustPressed(Key))continue;
  Intro36=6.f;MenuSeconds=0.;MenuIn36=.48f;
  if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  break;
 }
 return true;
}
void AZeroRunner::TickIdentity36(float D)
{
 if(Opening36()){
  if(Reel36&&!Frame)return;
  Intro36+=D;
  if(!Opening36()){
   MenuSeconds=0.;
   if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  }
 }else MenuIn36=FMath::Min(1.f,MenuIn36+D*.94f);
 Entry36=FMath::Min(1.f,Entry36+D*2.8f);
 RowAge36=LastRow36!=Row?0.f:FMath::Min(RowAge36+D,1.f);
 LastRow36=Row;
}
void AZeroRunner::DirectTitle36(float Dt,FMinimalViewInfo& V)
{
 if(!InShowcase()||ReviewImpact)return;
 auto& P=V.PostProcessSettings;
 if(Opening36()){
  const double U=Intro36/5.6;
  V.Location=Home+FVector(182.+835.*U,194.-134.*U,-71.+152.*U*U);
  V.Rotation=FRotator(-4.+23.*FMath::SmoothStep(.0,.65,U),-7.+11.*U,-1.6*(1.-U));
  V.FOV=78.-16.*U;
  P.bOverride_DepthOfFieldFocalDistance=false;P.bOverride_DepthOfFieldFstop=false;
  P.bOverride_DepthOfFieldSensorWidth=false;P.bOverride_ScreenSpaceReflectionIntensity=false;
  P.BloomIntensity=.45f;P.VignetteIntensity=.53f;
  return;
 }
 // Orbit the lens around its off-axis subject without moving the menu anchor.
 const double Cycle=MenuSeconds*2.*UE_PI/28.;
 const auto Delta=FRotator(.22*sin(Cycle),2.45*sin(Cycle),0).Quaternion();
 const FVector Anchor=GetActorLocation()+FVector(0,0,54);
 V.Location+=(V.Location-Anchor)*(.078+.078*cos(Cycle));
 V.Location=GetActorLocation()+Delta.RotateVector(V.Location-GetActorLocation());
 V.Rotation=(Delta*V.Rotation.Quaternion()).Rotator();
 P.VignetteIntensity=.34f;
}
