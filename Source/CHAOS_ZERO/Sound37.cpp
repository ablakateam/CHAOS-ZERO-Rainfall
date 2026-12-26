#include "Zero.h"
#include "Rigid13.h"
#include "City37.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"

namespace Rainfall44
{
// The avenue runs along X. Keep one interpolating reverb return across
// intersections. Switching at different boundaries avoids chatter there.
static const FName StreetTag(TEXT("ZeroStreet44"));
static void Room(AZeroRunner& G,FVector Listener,bool Covered)
{
 const bool Alley=Covered||FMath::Abs(Listener.Y)>(G.ReverbZone44==2?900.:1100.);
 const int Zone=Alley?2:1;
 if(G.ReverbZone44==Zone||!G.GetWorld()->GetAudioDeviceRaw())return;
 auto* Return=NewObject<UReverbEffect>(GetTransientPackage());
 Return->ReflectionsDelay=Alley?.019f:.043f;
 Return->ReflectionsGain=Alley?.31f:.13f;
 Return->LateDelay=Alley?.029f:.054f;
 Return->DecayTime=Alley?1.08f:.68f;
 Return->DecayHFRatio=.6f;
 Return->GainHF=.67f;
 Return->LateGain=.82f;
 UGameplayStatics::ActivateReverbEffect(&G,Return,StreetTag,1.f,Alley?.41f:.28f,.65f);
 G.ReverbZone44=Zone;
}

// Existing drain impacts are timed by City37. Add a sparse layer at visible
// ripple births, metal grates and the cover above the listener. Do not use
// the character's wet-footstep or breakage recordings as raindrops.
static void NearRain(AZeroRunner& G,FVector Listener,const FHitResult& Roof,float D)
{
 if(!G.Life37||(G.RainDelay37-=D)>0.f)return;
 FRandomStream Detail(4109+int32(G.StreetClock*30.f));
 const int Front=G.Life37->RainState42;
 G.RainDelay37=Detail.FRandRange(1.3f,3.2f)*(Front<0?1.55f:Front>0?.72f:1.f);
 const float Level=.23f*G.RainLevel43;
 if(Roof.bBlockingHit){
  G.Cue42("Drip","rain_cover",Roof.ImpactPoint,Level,3);
  return;
 }
 // Ask the same physical-surface query as foot plants at the nearest
 // drain centre. A buried grate or a dry patch cannot make a metal tap.
 const FVector Grate(300.*FMath::RoundToDouble(Listener.X/300.),FMath::Sign(Listener.Y)*529.,0.);
 if(FVector::DistSquared2D(Grate,Listener)<290.*290.&&Detail.FRand()<.46f&&
    !G.Life37->Dry(G,Grate)&&G.Surface42(Grate,G.PavingZ(Grate),FHitResult())==int(SurfaceType3)){
  G.Cue42("Drip","rain_grate",Grate,Level,3);
  return;
 }
 for(const auto& Ring:G.Life37->Rings){
  if(Ring.Age<0.f||Ring.Age>.08f||!Ring.Plane.IsValid())continue;
  const FVector P=Ring.Plane->GetComponentLocation();
  if(FVector::DistSquared(Listener,P)>520.*520.)continue;
  G.Cue42("Drip","rain_ring",P,Level,3);
  return;
 }
 // Wait for another actual ripple, without polling every tick.
 G.RainDelay37=.23f;
}
}

void AZeroRunner::EndPlay(const EEndPlayReason::Type Reason)
{
 if(Warden13)Warden13->Close();
 EndNova6();
 Finale5.Reset(*this);
 Layers5.Shutdown();
#if !UE_BUILD_SHIPPING
 CloseVoiceProof5(false);
#endif
 if(ReverbZone44)UGameplayStatics::DeactivateReverbEffect(this,Rainfall44::StreetTag);
 if(SourceController5&&IsValid(SourceController5))SourceController5->Destroy();
 if(Source5&&IsValid(Source5))Source5->Destroy();
 EndCinema5();
 Topples10.Reset(); // Its bodies belong to the solver of this world.
 Super::EndPlay(Reason);
}

void AZeroRunner::Foley37(FString Key,FVector Point,float Gain)
{
 const float Speed=FMath::Clamp(float(Wind37.Size2D())*.005f,0.f,1.f);
 const FString Family=Key=="Cable"?"Cable_Snap":Key=="Lantern"?"Cloth":Key;
 auto* Source=Cue42(Family,Key=="Cable"?"snap":"motion",Point,Gain,Key=="Drip"?3:2);
 if(!PerfTitle&&(Test||Capture||Demo))Events37+=FString::Printf(TEXT("%d,%.3f,%d,%s,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%d\n"),
  Frame-1,Clock,int(FirstPerson),*Key,Point.X,Point.Y,Point.Z,Speed,Gain,Source?Source->PitchMultiplier:1.f,int(Source!=nullptr));
}

// Follow the emitting object. Exchange the old and new sources by fading
// across their world positions, never teleport a playing near-field loop.
void AZeroRunner::Atmos42(FString Key,FString Name,FVector P,float Gain,float FadeSeconds,int Bus,USceneComponent* Component)
{
 auto& E=Emitters42.FindOrAdd(Key);
 // Do not start a fading loop at the vanishing edge of its envelope.
 // A lower stop threshold avoids rapid starts at a wire boundary.
 if(Gain<(E.Source.IsValid()?.004f:.016f))Gain=0.f;
 if(auto* A=E.Source.Get();A&&(E.Name!=Name||Gain<=0||FVector::DistSquared(E.Point,P)>250000.)){
  A->FadeOut(FadeSeconds,0.f);E.Source.Reset();
 }
 if(Gain<=0)return;
 if(!E.Source.IsValid()||!E.Source->IsPlaying()){
  auto* A=Cue42(Name,"emitter",P,Gain,Bus,FadeSeconds);
  if(!A)return;
  if(Key=="Rain"){
   // The UE one-pole source filter at 48 kHz trims about 5 dB at 7 kHz.
   // Wind, music, UI and the positional drops retain independent spectra.
   A->SetLowPassFilterFrequency(4400.f);
   A->SetLowPassFilterEnabled(true);
  }
  E.Source=A;E.Name=Name;E.Gain=Gain;
  if(Component)A->AttachToComponent(Component,FAttachmentTransformRules::KeepWorldTransform);
 }
 if(FMath::Abs(E.Gain-Gain)>.008f){
  E.Source->SetVolumeMultiplier(Gain);E.Gain=Gain;
 }
 if(!P.IsZero()&&!E.Point.Equals(P,.15))E.Source->SetWorldLocation(P);
 E.Point=P;
}

void AZeroRunner::StreetSound37(float D)
{
 const FVector Lens=ReviewImpact&&(Demo||Capture)?ReviewEye:Eye;
 FHitResult Roof;
 const bool Covered=GetWorld()->LineTraceSingleByChannel(Roof,Lens,Lens+FVector(0,0,600),ECC_Visibility,
   FCollisionQueryParams(SCENE_QUERY_STAT(Awning42),false,this));
 Rainfall44::Room(*this,Lens,Covered);
 const int Rain42=Life37?Life37->RainState42:0;
 // A short attack and slow return keep successive footfalls from pumping.
 // A -5.5 dB target affects rain alone. Keep the separate collapse mix.
 const bool ClearSpace=RainHold43>0.f&&!Muted&&Vol[2]>0;
 RainHold43=FMath::Max(0.f,RainHold43-D);
 RainLevel43=FMath::FInterpTo(RainLevel43,ClearSpace?.53f:1.f,D,ClearSpace?28.f:3.f);
 // The strongest visible front is street rain. Reserve the louder
 // Downpour_Loop for a storm with a matching on-screen density.
 const float Bed=Covered?.43f:Rain42>0?.39f:Rain42<0?.42f:.52f;
 Atmos42("Rain",Covered?"Under_Awning_Loop":Rain42>0?"Rain_Street_Loop":"Drizzle_Loop",{},Bed*RainLevel43,.72f);
 Rainfall44::NearRain(*this,Lens,Roof,D);
 Atmos42("Market","Empty_Market_Loop",{},InShowcase()?.55f:InDanger()?0.f:.26f);
 const float WindSpeed=FMath::Clamp((float(Wind37.Size2D())-65.f)/154.f,0.f,1.f);
 Atmos42("Wind","Wind_Alley_Loop",{},.16f+.52f*WindSpeed);
 if(!Gust42&&WindSpeed>.91f){
  Cue42("Gust","wind_peak",Lens-Wind37*2,.42f,3);Gust42=true;
 }
 if(WindSpeed<.75f)Gust42=false;
 if((Thunder42-=D)<=0){
  Cue42("Thunder","weather",{},.48f,3);
  Thunder42=AudioRand.FRandRange(45,120);
 }
 const FNeonCircuit* Neon=nullptr;
 const FFireSite* Fire=nullptr;
 float Near=2400.f;
 for(auto& C:Circuits)if(C.ReadyAfter<1.e8f&&City.IsValidIndex(C.Section)&&!City[C.Section].Down){
  const float R=float(FVector::Dist(C.Socket,Lens));
  if(R<Near){Near=R;Neon=&C;}
 }
 Atmos42("Neon","Neon_Loop",Neon?Neon->Socket:Lens,Neon?.43f:0.f,.25f,2,Neon?Neon->Spill.Get():nullptr);
 Near=2400.f;
 for(auto& F:Fires){
  const float R=float(FVector::Dist(F.P,Lens));
  if(R<Near){Near=R;Fire=&F;}
 }
 Atmos42("Fire","Embers_Loop",Fire?Fire->P:Lens,Fire?.54f:0.f,.45f,3,Fire&&Fire->Glow.IsValid()?Fire->Glow->GetRootComponent():nullptr);
 if(!Life37)return;
 const FCityLife37::FLine* Wire=nullptr;
 FVector WireP=Lens;
 Near=2600.f;
 for(auto& L:Life37->Lines)if(L.Age<0&&L.Cord.IsValid()){
  FVector WireStart42=L.At(3,-6,-1,Wind37);
  for(int j=-5;j<=6;++j){
   const FVector WireEnd42=L.At(3,j,j<0?-1:1,Wind37);
   const FVector P=FMath::ClosestPointOnSegment(Lens,WireStart42,WireEnd42);
   const float R=float(FVector::Dist(P,Lens));
   if(R<Near){Near=R;Wire=&L;WireP=P;}
   WireStart42=WireEnd42;
  }
 }
 const float Arc=1.f-FMath::SmoothStep(300.f,600.f,Near);
 Atmos42("Hum","Wire_Hum_Loop",WireP,Wire?.55f*(1.f-Arc):0.f,1.5f,2,Wire?Wire->Cord.Get():nullptr);
 Atmos42("Arc","Wire_Arc_Loop",WireP,Wire?.65f*Arc:0.f,.27f,2,Wire?Wire->Cord.Get():nullptr);
 const FCityLife37::FDrip* Drain=nullptr;
 Near=1600.f;
 for(auto& Tap:Life37->Drips)if(City.IsValidIndex(Tap.Section)&&!City[Tap.Section].Down){
  const float R=float(FVector::Dist(Tap.Mouth,Lens));
  if(R<Near){Near=R;Drain=&Tap;}
 }
 Atmos42("Gutter","Gutter_Loop",Drain?Drain->Mouth:Lens,Drain?.39f:0.f,.38f,2,Block?Block->GetRootComponent():nullptr);
}
