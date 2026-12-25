#include "Zero.h"
#include "City37.h"
#include "Echo11.h"
#include "NiagaraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundWave.h"

void AZeroRunner::BuildAtmosphere()
{
 UWorld* W=GetWorld();
 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-54,24,0));
 auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
 Key->SetMobility(EComponentMobility::Movable);
 Key->SetIntensity(3.46f);
 Key->SetLightColor({.61f,.77f,1.f});
 Key->SetLightSourceAngle(4.8f);
 Key->ContactShadowLength=.029f;
 Key->SetShadowBias(.41f);
 Key->SetVolumetricScatteringIntensity(.79f);

 // A homogeneous upper haze and a faster-falling stratum just above the road.
 // Keep the nearest metre clear so the runner and close-ups retain their contrast.
 auto* Fog=W->SpawnActor<AExponentialHeightFog>(FVector(0,0,80),FRotator::ZeroRotator)->GetComponent();
 Haze=Fog;
 Fog->SetMobility(EComponentMobility::Movable);
 Fog->SetFogDensity(SceneOptics5?.032f:.035f);
 Fog->SetFogHeightFalloff(.125f);
 Fog->SetSecondFogDensity(SceneOptics5?.024f:.020f);
 Fog->SetSecondFogHeightOffset(-14.f);
 Fog->SetSecondFogHeightFalloff(1.95f);
 Fog->SetFogInscatteringColor(SceneOptics5?FLinearColor(.135f,.177f,.200f):FLinearColor(.124f,.182f,.251f));
 Fog->SetFogMaxOpacity(.955f);
 Fog->SetStartDistance(195.f);
 Fog->SetVolumetricFog(Quality>=2);
 Fog->SetVolumetricFogStartDistance(110.f);
 Fog->SetVolumetricFogNearFadeInDistance(180.f);
 Fog->SetVolumetricFogDistance(7850.f);
 Fog->SetVolumetricFogExtinctionScale(SceneOptics5?1.31f:1.22f);
 Fog->SetVolumetricFogScatteringDistribution(SceneOptics5?.28f:.23f);
 Fog->SetVolumetricFogAlbedo(FColor(223,235,239));
 Fog->SetVolumetricFogEmissive(SceneOptics5?FLinearColor(.00041f,.00054f,.00059f):FLinearColor(.00032f,.00058f,.00074f));

 // Low banks drift a short distance from the drains and rail line.
 // Local fog can use the lower-cost non-volumetric path on Medium.
 auto Bank=[&](FVector Position,double Radius,float Density,bool Platform5=false){
  auto* C=NewObject<ULocalFogVolumeComponent>(Block);
  C->SetupAttachment(Block->GetRootComponent());
  C->SetMobility(EComponentMobility::Movable);
  Life37->Origins.Add(Position);
  C->SetRelativeLocation(Position);
  C->SetRelativeScale3D(FVector(Radius/ULocalFogVolumeComponent::GetBaseVolumeSize()));
  C->SetRadialFogExtinction(Platform5?.158f:Density*(SceneOptics5?.42f:.38f));
  C->SetHeightFogExtinction(Density);
  C->SetHeightFogFalloff(Platform5?122.f:590.f);
  C->SetFogAlbedo(Platform5?FLinearColor(.47f,.58f,.64f):FLinearColor(.68f,.79f,.84f));
  C->SetFogPhaseG(.18f);
  C->SetFogStartDistance(Platform5?710.f:230.f);
  C->SetVisibility(Quality>0);
  C->RegisterComponent();
  MistBanks.Add(C);
 };
 for(int Side:{-1,1}){
  // Reuse two of the six wind-driven banks for mist below the terminal
  // walkways. Keep the close silhouette clear in both travel directions.
  if(SceneOptics5)Bank({Side*3830.,Side*123.,258.},1110.,.275f,true);
  else Bank({Side*2720.,Side*482.,35},625.,.078f);
  Bank({Side*1040.,-Side*537.,26},540.,.054f);
  Bank({-Side*488.,Side*2540.,31},710.,.094f);
 }
 AtmosphereQuality=Quality;
 auto* Sky=W->SpawnActor<ASkyLight>()->GetLightComponent();
 Sky->SetMobility(EComponentMobility::Movable);
 Sky->SetIntensity(2.83f);
 Sky->SetCastShadows(false);
 Sky->RecaptureSky();
 if(Systems.IsValidIndex(5)&&Systems[5]){
  constexpr double DrainX[]={-4200.,-2700.,-1200.,1200.,2700.,4200.};
  for(int i=0;i<6;i++){
   // Ground steam belongs to the grates and stays when a facade collapses.
   const FVector Vent(DrainX[i],(i%2?1.:-1.)*529.,2.);
   Life37->Vents.Add(UNiagaraFunctionLibrary::SpawnSystemAtLocation(W,Systems[5],Vent,FRotator::ZeroRotator,
     FVector(.27+.052*(i%3))*(SceneOptics5?FVector(1.08,1.08,1.22):FVector::OneVector)));
  }
 }
 Life37->Start(*this);
}

void AZeroRunner::SetSignLevel(const FNeonCircuit& Circuit,float Level)
{
 static const FName Voltage(TEXT("Voltage"));
 if(auto* Face=Circuit.Face.Get())Face->SetScalarParameterValue(Voltage,Circuit.Rated*Level*(SceneOptics5?1.085f:1.f));
 // Other sources on the shop circuit still light the pavement during a brownout.
 if(auto* Spill=Circuit.Spill.Get())Spill->SetIntensity(Circuit.SpillWatts*(.47f+.53f*Level));
}

void AZeroRunner::UpdateAtmosphere(float D)
{
 if(AtmosphereQuality!=Quality){
  if(Haze.IsValid())Haze->SetVolumetricFog(Quality>=2);
  for(auto& Bank:MistBanks)if(Bank.IsValid())Bank->SetVisibility(Quality>0);
  AtmosphereQuality=Quality;
 }
 if(Halted11())return;
 StreetClock+=Echo11&&Echo11->On?Echo11->Street(D):double(D); // In ECHO the rain can run back.
 Life37->Tick(*this,D);
 // Only one local event at a time, with a separate random stream from scoring and physics.
 if(Circuits.IsValidIndex(FailingSign)){
  const auto& Circuit=Circuits[FailingSign];
  FaultAge+=D;
  const float T=FaultAge/StrikeDuration;
  if(T>=1.f||Felled10(Circuit.Section)){
   SetSignLevel(Circuit,1.f);
   FailingSign=INDEX_NONE;
  }else{
   // Delayed restrike, short sag, then a soft rise as the tube recovers.
   const float Rise=FMath::SmoothStep(.16f,.30f,T);
   const float Sag=FMath::SmoothStep(.33f,.50f,T);
   const float Ramp=FMath::SmoothStep(.52f,1.f,T);
   SetSignLevel(Circuit,.16f+.57f*Rise-.24f*Sag+.51f*Ramp);
  }
  return;
 }
 if(StreetClock<NextFault||Circuits.IsEmpty())return;
 NextFault=StreetClock+1.75f;
 const FVector Forward=PC&&PC->PlayerCameraManager?
  PC->PlayerCameraManager->GetCameraRotation().Vector():Look.Vector();
 float Best=0.f;
 int32 Chosen=INDEX_NONE;
 for(int32 I=0;I<Circuits.Num();++I){
  const auto& C=Circuits[I];
  if(Felled10(C.Section)||C.ReadyAfter>StreetClock||!C.Face.IsValid())continue;
  const FVector Offset=C.Centre-Eye;
  const double Range=Offset.Size();
  if(Range<120.||Range>2680.)continue;
  const FVector ToSign=Offset/Range;
  const float View=float(FVector::DotProduct(Forward,ToSign));
  const float Front=float(FVector::DotProduct(-ToSign,C.Normal));
  const float Facing=C.bDoubleSided?FMath::Abs(Front):Front;
  if(View<.25f||Facing<.11f)continue;
  const float Weight=(.16f+View*View)*(.57f+.43f*Facing)/(1.f+float(Range)*.00075f);
  const float Rank=GridNoise.FRandRange(.46f,1.f)*Weight;
  if(Rank>Best){Best=Rank;Chosen=I;}
 }
 if(Chosen==INDEX_NONE)return;
 auto& C=Circuits[Chosen];
 if(GetWorld()->LineTraceTestByChannel(Eye,C.Centre,ECC_Camera,FCollisionQueryParams(NAME_None,false,this))){
  C.ReadyAfter=StreetClock+3.f;
  NextFault=StreetClock+.55f;
  return;
 }
 FailingSign=Chosen;
 SignFaults++;
 C.ReadyAfter=StreetClock+13.f;
 NextFault=StreetClock+GridNoise.FRandRange(2.7f,5.15f);
 FaultAge=0.f;
 SetSignLevel(C,.16f);
 const int32 Type=GridNoise.RandRange(1,3);
 // Match the second dip to the transient cluster in each authored recording.
 constexpr float Durations[]={.27f,.47f,.37f};
 StrikeDuration=Durations[Type-1];
 if(Quality>0&&Type==3&&FVector::DistSquared(Eye,C.Socket)<FMath::Square(1750.))
  FX(3,C.Socket,.28f);
}
