#include "Zero.h"
#include "NovaFace7.h"
#include "Components/PointLightComponent.h"
#include "Misc/CommandLine.h"

// Short throw, unshadowed sources just around the head. The broad bounce
// reaches under the brow. A separate small emitter puts a highlight in the
// eyes even when the camera is looking back along the street. Both follow
// body yaw, including the reversed title pose, independent of the QA lens.
void AZeroRunner::PortraitLights6(bool Show)
{
 auto Source=[this,Show](TWeakObjectPtr<UPointLightComponent>& Slot,bool Broad){
  auto* Lamp=Slot.Get();
  if(!Show){
   if(Lamp&&Lamp->IsVisible())Lamp->SetVisibility(false);
   return;
  }
  if(!Lamp){
   Lamp=NewObject<UPointLightComponent>(this);
   Lamp->SetupAttachment(GetRootComponent());
   Lamp->SetMobility(EComponentMobility::Movable);
   Lamp->SetIntensityUnits(ELightUnits::Candelas);
   Lamp->SetLightColor(FLinearColor(.91f,.96f,1.f));
   Lamp->SetCastShadows(false);
   Lamp->SetVolumetricScatteringIntensity(0.f);
   Lamp->SetRelativeLocation(Broad?FVector(64.,-37.,62.):FVector(57.,13.,76.));
   Lamp->SetSourceRadius(Broad?18.f:3.2f);
   Lamp->SetAttenuationRadius(Broad?108.f:87.f);
   Lamp->SetIntensity(Broad?1.2f:.24f);
   Lamp->SetSpecularScale(Broad?.28f:1.f);
   Lamp->SetDiffuseScale(Broad?1.f:.25f);
   Lamp->RegisterComponent();
   Slot=Lamp;
  }
  NovaFace7::Glint(Lamp,Broad,InShowcase());
  if(!Lamp->IsVisible())Lamp->SetVisibility(true);
 };
 Source(Bounce6,true);
 Source(Glint6,false);
}

// Reuse the two existing movable point lights. The design frame is the
// menu's +X sightline. Rotate it with gameplay yaw, never with a QA lens.
void AZeroRunner::ApplyNovaRig5(double Yaw,bool Neutral)
{
 bool Portrait6=!Neutral&&Quality>=2;
#if UE_BUILD_DEVELOPMENT
 // Keep the dedicated comparison rig and historical control isolated.
 if(Capture&&(FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousLight6"))||
              FParse::Param(FCommandLine::Get(),TEXT("ZeroLook45"))))Portrait6=false;
#endif
 PortraitLights6(Portrait6);
 const FRotator Frame5(0.,Yaw,0.);
 const FVector Origin5=GetActorLocation();
 if(auto* Edge5=Rim.Get()){
  Edge5->SetVisibility(!Neutral);
  // In the B1 frame +X points forward. This is the front, cheek-side
  // emitter. A broad neutral source leaves the reverse fill cool. UE's
  // point light capsule spans local Z, rolled across the shoulders here.
  Edge5->SetLightColor(FLinearColor(1.f,.885f,.775f));
  Edge5->SetIntensity(NovaHead6?(InShowcase()?1200.f:1980.f):3750.f);
  Edge5->SetSpecularScale(NovaHead6?.25f:.73f);
  Edge5->SetSourceRadius(34.f);
  Edge5->SetSourceLength(132.f);
  Edge5->SetWorldLocationAndRotation(Origin5+Frame5.RotateVector(FVector(73.,93.,71.)),
                                    FRotator(0.,Yaw,90.));
 }
 if(auto* Soft5=Fill.Get()){
  Soft5->SetVisibility(true);
  Soft5->SetWorldLocation(Origin5+Frame5.RotateVector(FVector(-105.,-85.,74.)));
  const FLinearColor Cool=Portrait6&&InShowcase()?FLinearColor(.79f,.88f,1.f):FLinearColor(.52f,.76f,1.f);
  Soft5->SetLightColor(Neutral?FLinearColor::White:Cool);
  Soft5->SetIntensity(Neutral?2760.f:NovaHead6?(InShowcase()?1450.f:1900.f):3470.f);
  Soft5->SetSpecularScale(NovaHead6?.35f:1.f);
 }
}

// The rig belongs to the character. On the shared channel its two sources
// also burned white discs into every slab and wall within arm's reach.
void AZeroRunner::CharacterChannels8()
{
 if(!NovaBody6||!NovaHead6)return;
 const bool Own=!InShowcase();
 const auto Isolate=[Own](ULightComponent* L){if(L&&L->LightingChannels.bChannel0==Own)L->SetLightingChannels(!Own,true,false);};
 Isolate(Rim.Get());Isolate(Fill.Get());Isolate(Bounce6.Get());Isolate(Glint6.Get());
 // Parts of the assembly register over the first frames of a level.
 if(Channels8>=4||(GFrameCounter%90)!=0)return;
 ++Channels8;
 TArray<AActor*> All;
 GetAttachedActors(All,true,true);
 All.AddUnique(this);
 if(NovaActor6)All.AddUnique(NovaActor6.Get());
 if(Source5)All.AddUnique(Source5.Get());
 for(auto& Piece:Wear)if(AActor* A=Piece.Get())All.AddUnique(A);
 for(AActor* A:All){
  TInlineComponentArray<UPrimitiveComponent*> Parts(A);
  for(auto* C:Parts)if(!C->LightingChannels.bChannel1)C->SetLightingChannels(C->LightingChannels.bChannel0,true,C->LightingChannels.bChannel2);
 }
}

void AZeroRunner::ApplyGameLights5(bool Immersive)
{
 CharacterChannels8();
 const bool Neutral41=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroNeutral41"));
 bool UseRig5=!Immersive&&!Neutral41&&!Crushed;
#if UE_BUILD_DEVELOPMENT
 if(Capture&&Reel42=="Look5"&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousRig5")))UseRig5=false;
#endif
 if(UseRig5){
  ApplyNovaRig5(Look.Yaw+(Inspect?Turn:0.),false);
  return;
 }
 // Preserve the independent first-person and neutral review lights.
 PortraitLights6(false);
 if(Rim.IsValid())Rim->SetVisibility(false);
 if(Fill.IsValid()){
  Fill->SetVisibility(true);
  Fill->SetRelativeLocation(Immersive?FVector(28,-48,130):Inspect?FVector(102,43,138):FVector(-68,68,84));
  Fill->SetLightColor(Immersive?FLinearColor(1.f,.776f,.60f):FLinearColor(.86f,.91f,1.f));
  Fill->SetIntensity(Immersive?490:Inspect?2090:2060);
  if(Neutral41){
   Fill->SetLightColor(FLinearColor::White);Fill->SetIntensity(3700.);
   Fill->SetWorldLocation(GetActorLocation()+GetActorRotation().RotateVector({77.,85.,70.}));
  }
 }
}
