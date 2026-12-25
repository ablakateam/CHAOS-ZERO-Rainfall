#include "Zero.h"
#include "City37.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CZFlow
{
float Pressure(float S)
{
 // The vent and aeration tracks in Foley35 use the same attack and tail.
 const float Envelope=FMath::SmoothStep(0.f,.18f,S)*(1.f-FMath::SmoothStep(9.9f,12.f,S));
 return Envelope*(.916f+.057f*sin(S*11.f)+.027f*sin(S*17.f));
}
void Retire(FWater35& J)
{
 if(J.Hiss.IsValid())J.Hiss->Stop();
 if(J.Root.IsValid())J.Root->Destroy();
}
void Visual(UStaticMeshComponent* C,USceneComponent* R)
{
 C->SetupAttachment(R);
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionProfileName("NoCollision");
 C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);
 C->SetCastShadow(false);
}

// Ember dust and the existing bed share a stable, site-specific footprint.
// Only contract the original paving rectangle. Leave the anchored volume,
// smoke, heat light and their clocks untouched.
FVector2D BedScale41(FVector P)
{
 const double Profile=.5+.5*sin(.037*P.X+.061*P.Y);
 return FVector2D(.71+.27*Profile,.93-.37*Profile);
}
}

UInstancedStaticMeshComponent* AZeroRunner::MakeStreaks(AActor* Owner35,bool Hot)
{
 if(Hot&&!Fires.IsEmpty()){
  auto& Site=Fires.Last();
  if(Site.Glow.Get()==Owner35&&Site.Layers.Num()>=1){
   auto& Bed=Site.Layers[0];
   if(Bed.Quad.IsValid()&&Bed.Quad->GetStaticMesh()==MeshFor("Plane")){
    const FVector2D Shape=CZFlow::BedScale41(Site.P);
    Bed.Width*=float(Shape.X);
    Bed.Height=FMath::Min(Bed.Height,FMath::Max(24.f,Bed.Height*float(Shape.Y)));
    // AnimateFire uses these same dimensions for the material footprint.
    Bed.Quad->SetWorldScale3D({Bed.Width*.01,Bed.Height*.01,1.});
   }
  }
 }
 auto* C=NewObject<UInstancedStaticMeshComponent>(Owner35);
 CZFlow::Visual(C,Owner35->GetRootComponent());
 C->SetStaticMesh(MeshFor("Plane"));
 C->SetMaterial(0,Mat(Hot?"Cinders35":"Spray37"));
 C->SetTranslucentSortPriority(1);
 C->RegisterComponent();
 return C;
}

void AZeroRunner::FlowParticles(UInstancedStaticMeshComponent* Cloud,FVector Base,float Age,float ParcelSeed,bool Hot)
{
 // An independent clock per parcel prevents the entire plume pulsing in
 // unison. The initial vertical speed is sampled at birth, so falling
 // droplets and little secondary splashes persist after the flow stops.
 if(!Cloud)return;
 if(Age>(Hot?10.8f:14.f)){if(Cloud->IsVisible())Cloud->SetVisibility(false);return;}
 const int Num=Hot?(Quality<2?24:55):(Quality<2?174:412);
 TArray<FTransform> Draw;
 Draw.Reserve(Num);
 FRandomStream Random(1524+FMath::RoundToInt(ParcelSeed*93.f));
 const FVector Cam=ReviewImpact&&(Demo||Capture)?ReviewEye:Eye;
 const FVector2D BedScale=CZFlow::BedScale41(Base);
 // Advect each parcel with its launch gust. A later gust must not drag
 // the complete falling sheet sideways across a contact probe. Reuse
 // a 10 Hz history across all parcels, with 2.5 s covering both lives.
 FVector Flow[26];
 for(int k=0;k<26;++k)Flow[k]=Life37?Life37->WindAt(double(StreetClock)-.1*k):Wind37;
 for(int i=0;i<Num;++i){
  const double Angle=Random.FRandRange(0,2*PI);
  const double Rate=Random.FRand(),Size=Random.FRand(),Spin=Random.FRand(),Offset=Random.FRand();
  const double Life=Hot?.68+.93*Rate:2.24+.17*Size;
  const double T=FMath::Frac(Age/Life+Offset)*Life;
  const int Bin=FMath::Clamp(FMath::FloorToInt(10.*T),0,24);
  const FVector Gust=FMath::Lerp(Flow[Bin],Flow[Bin+1],10.*T-Bin);
  const float Born=float(Age-T);
  // Each refill of an instance gets a fresh azimuth. Born is invariant
  // during the flight, so changing camera speed does not curve a streak.
  const double Azimuth=Angle+2.39996*FMath::FloorToInt(Age/Life+Offset);
  const FVector Dir(cos(Azimuth),sin(Azimuth),0.);
  FVector X=Base,V=FVector::UpVector;
  double Width=0.,Length=0.;
  bool Flat=false;
  if(Hot&&i%4==0){
   // Reuse a quarter of the cinder budget as short, stationary glowing
   // fragments. Two displaced clusters interrupt the smooth ember fringe.
   const double Side=(i%8)?-1.:1.;
   const double Along=Side*(24.+43.*Rate)*BedScale.X;
   const double Across=((Spin-.5)*65.+Side*12.)*BedScale.Y;
   X+=FVector(Along,Across,1.03);
   V=FVector(1.,.54*sin(Angle+ParcelSeed)+.38*Side,0.);
   const double Heat=FMath::SmoothStep(.08,.51,double(Age)-.38*Offset)*
                     (1.-FMath::SmoothStep(6.6,10.65,double(Age)+.79*Spin));
   const double Pulse=.72+.18*sin(Angle+Age*(4.+3.*Rate))+.1*cos(Angle*.7+Age*10.);
   Width=(1.3+2.74*Size)*Heat*Pulse;
   Length=(6.+12.*Spin)*Heat*Pulse;
   Flat=true;
   const FVector Tip=V.GetSafeNormal()*(.5*Length);
   if(Width>0.&&(PavingZ(X)!=Base.Z||PavingZ(X+Tip)!=Base.Z||PavingZ(X-Tip)!=Base.Z))
    Width=Length=0.;
  }else if(Hot&&Born>=0.f&&Born<9.1f){
   const double U=T/Life;
   const double Wobble=Born*7.+i*.59;
   const double Heat=1.-FMath::SmoothStep(7.1,9.1,double(Born));
   const double Draft=14.+9.*sin(Born*2.8+ParcelSeed);
   const double Rise=(125.+85.*Size)*(.6+.4*Heat);
   X+=Gust*(.14*T*T);
   X+=Dir*(12.+28.*Spin+31.*T)+FVector(Draft*T*T+10.*sin(Wobble+5.*T),9.*cos(Wobble+T*6.),4.+Rise*T-35.*T*T);
   V=Dir*31.+Gust*(.28*T)+FVector(2.*Draft*T+50.*cos(Wobble+5.*T),-54.*sin(Wobble+6.*T),Rise-70.*T);
   Width=(1.1+1.67*Spin)*(1.-U)*FMath::Min(1.,8.*U)*Heat;
   Length=Width*(1.35+3.9*Rate);
  }else if(!Hot&&Born>=0.f&&Born<12.f){
   const double Power35=FMath::Sqrt(CZFlow::Pressure(Born));
   const double Vz=(592.+Rate*338.)*Power35;
   // Finer droplets fan out and drift farther than dense returning ropes.
   const double Mist=(1.-Size)*(1.-Size);
   const double Radius=(21.+(151.+58.*Mist)*Spin*Spin+16.*sin(13.*Born+5.*Angle))*Power35;
   const FVector Out=Dir*Radius+Gust*(.095+.17*Rate+.19*Mist);
   const double StartZ=Base.Z+9.;
   const double FlatTime=(Vz+sqrt(Vz*Vz+1960.*9.))/980.;
   const FVector Nozzle=Base+Dir*4.;
   // The pavement, kerb and roadway have different elevations. Only
   // inspect the paving footprint near touchdown, without physics bodies.
   double Level=T<FlatTime-.08?Base.Z:PavingZ(Nozzle+Out*FlatTime);
   // Probe only a sparse subset on descent. Re-evaluate moving surfaces locally
   // so a splash cannot persist in the air once a passing body is gone.
   if(i%7==0&&T>FlatTime-.47&&T<FlatTime+.32){
    ++Probe38;
    const double Descent38=FMath::Clamp(T,Vz/980.,FlatTime);
    FVector Landing=Nozzle+Out*Descent38;
    Landing.Z=Level;
    FHitResult Obstacle;
    FCollisionQueryParams Qry(SCENE_QUERY_STAT(ReturnSpray),false,this);
    if(GetWorld()->LineTraceSingleByChannel(Obstacle,Landing+FVector(0,0,196),Landing,ECC_Visibility,Qry)
        &&Obstacle.ImpactPoint.Z>Level+3.&&Obstacle.ImpactNormal.Z>.4
        &&Obstacle.ImpactPoint.Z<StartZ+Vz*Vz/1960.){
     const double Proposed=(Vz+sqrt(Vz*Vz+1960.*(StartZ-Obstacle.ImpactPoint.Z)))/980.;
     const FVector ReturnPoint37=Nozzle+Out*Proposed;
     FHitResult Surface;
     const FVector Verify(ReturnPoint37.X,ReturnPoint37.Y,Obstacle.ImpactPoint.Z);
     if(GetWorld()->LineTraceSingleByChannel(Surface,Verify+FVector(0,0,5),Verify-FVector(0,0,5),ECC_Visibility,Qry)
       &&Surface.GetComponent()==Obstacle.GetComponent()&&Surface.Item==Obstacle.Item&&Surface.ImpactNormal.Z>.4
       &&Surface.ImpactPoint.Z<StartZ+Vz*Vz/1960.){
      Level=Surface.ImpactPoint.Z;
      ++SplashHits37;
      if(Test||Demo||Capture){
       const uint64 Key38=(uint64(Cloud->GetUniqueID())<<32)|(uint64(i)<<12)|uint64(FMath::FloorToInt(Age/Life+Offset));
       const double Delta38=T-Proposed;
       if(Delta38>=0.&&Delta38<.042&&!Unique38.Contains(Key38)){
        Unique38.Add(Key38);
        const double Pred38=StartZ+Proposed*(Vz-490.*Proposed);
        if(TestSurface38.IsValid()&&Surface.GetComponent()==TestSurface38.Get()){
         // Independent axis-aligned test bench uses the rendered mesh bounds.
         const FBox Box38=TestSurface38->Bounds.GetBox();
         if(Box38.IsInsideOrOnXY(Verify)){
          ++Raised38;Depth38=FMath::Max(Depth38,FMath::Abs(Box38.Max.Z-Pred38));
         }else Depth38=1.e4;
        }
       }
      }
     }
    }
   }
   const double Incident=sqrt(FMath::Max(0.,Vz*Vz+1960.*(StartZ-Level)));
   const double TouchTime=(Vz+Incident)/980.;
   const double Bounce=T-TouchTime;
   const double Kick=FMath::Min(145.,Incident*(.043+.124*Size));
   const FVector Skid=Out*.54+FVector(-Dir.Y,Dir.X,0.)*(56.*(Spin-.5));
   if(Bounce<0.){
    X=Nozzle+Out*T;
    X.Z=StartZ+T*(Vz-490.*T);
    V=Out+FVector(0.,0.,Vz-980.*T);
    Width=(1.24+Size*2.45)*FMath::SmoothStep(0.,.062,T);
   }else if(Bounce<Kick/490.){
    // Surface drag shortens the horizontal range. The same particle
    // becomes a small redirected splash, preserving the instance cap.
    X=Nozzle+Out*TouchTime+Skid*Bounce;
    X.Z=Level+.85+Bounce*(Kick-490.*Bounce);
    V=Skid+FVector(0.,0.,Kick-980.*Bounce);
    const double U=Bounce*490./Kick;
    Width=(1.21+Size*1.64)*(1.+.65*exp(-18.*U))*(1.-U*U);
   }else if(Size>.48&&Bounce<Kick/490.+.21){
    // A landed droplet spreads along its surviving horizontal momentum.
    // Do not leave suspended spray decals on the moving bench or a kerb.
    const double U=(Bounce-Kick/490.)/.21;
    X=Nozzle+Out*TouchTime+Skid*(Kick/490.+.058*U*(2.-U));
    X.Z=Level+.92;
    V=Skid.GetSafeNormal2D();
    if(!V.IsNearlyZero()&&PavingZ(X)==Level&&PavingZ(X+V*6.)==Level&&PavingZ(X-V*6.)==Level){
     Flat=true;
     Width=(2.4+4.2*Size)*FMath::SmoothStep(0.,.16,U)*(1.-U*U);
     Length=Width*(1.17+.55*Rate);
    }
   }
   if(Width>0.&&!Flat){
    const double Blur=FMath::Min(14.,.017*V.Size())*FMath::Min(1.,Width);
    const double Breakup=FMath::SmoothStep(.0,.32,T-Vz/980.);
    Length=Width+Blur*(1.-.51*Breakup*(1.-Size));
   }
  }
  const FQuat Q=Width<=0.?FQuat::Identity:
                Flat?FRotationMatrix::MakeFromZY(FVector::UpVector,V).ToQuat():
                     FRotationMatrix::MakeFromYZ(V,(Cam-X).GetSafeNormal()).ToQuat();
  Draw.Emplace(Q,X,FVector(FMath::Max(.001,Width),FMath::Max(.001,Length),1.)*.01);
 }
 if(Cloud->GetInstanceCount()!=Num){
  Cloud->ClearInstances();
  Cloud->AddInstances(Draw,false,true,false);
 }else Cloud->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
}

void AZeroRunner::HydrantJet(FVector Ground)
{
 if(!Mat("Jet37")||!Mat("Runoff37"))return;
 if(Jets.Num()>=3){CZFlow::Retire(Jets[0]);Jets.RemoveAt(0);}
 Ground.Z=PavingZ(Ground);
 auto* A=GetWorld()->SpawnActor<AActor>(Ground,FRotator::ZeroRotator);
 auto* R=NewObject<USceneComponent>(A);
 A->SetRootComponent(R);R->SetWorldLocation(Ground);R->RegisterComponent();
 auto& J=Jets.AddDefaulted_GetRef();
 J.Foot=Ground;J.Root=A;
 auto Part35=[&](FString Shape,FString Finish,FVector Size,double Above){
  auto* C=NewObject<UStaticMeshComponent>(A);
  CZFlow::Visual(C,R);Paint(C,Shape,Finish);
  C->SetRelativeLocation({0.,0.,Above});C->SetRelativeScale3D(Size*.01);
  C->RegisterComponent();
  return C;
 };
 Part35("Cylinder","Rust",{39.,39.,4.},2.);
 Part35("Cylinder","Trim",{26.,26.,7.},6.);
 Part35("Cylinder","Ink",{17.,17.,.8},9.6);
 auto* Bolts=NewObject<UInstancedStaticMeshComponent>(A);
 CZFlow::Visual(Bolts,R);Paint(Bolts,"Cylinder","Trim");Bolts->RegisterComponent();
 for(int k=0;k<6;k++)
  Bolts->AddInstance(FTransform(FQuat::Identity,{16.*cos(k*PI/3.),16.*sin(k*PI/3.),4.5},{.026,.026,.023}));
 auto* Core=Part35("Cube","Jet37",{180.,180.,435.},226.5);
 if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroAlternate37")))Core->SetVisibility(false);
 J.Jet=Core->CreateDynamicMaterialInstance(0);
 J.Jet->SetVectorParameterValue("Frame34",FLinearColor(180,180,435,1));
 J.Jet->SetVectorParameterValue("Origin34",FLinearColor(Ground.X,Ground.Y,Ground.Z+9.,1));
 // All strips sample one world-space wetness field. The old single plane
 // overhung the footway and floated ten centimetres above the traffic lane.
 const double Bank=Ground.Y<0.?-1.:1.;
 double Inside=0.,Outside=0.,Top=Ground.Z;
 for(const auto& Tile:Paving){
  if(Tile.Max.Z<=Ground.Z+.25||Ground.X<Tile.Min.X-3.||Ground.X>Tile.Max.X+3.)continue;
  const double Near=FMath::Min(Bank*Tile.Min.Y,Bank*Tile.Max.Y)-Bank*Ground.Y;
  const double Far=Near+Tile.GetSize().Y;
  if(Near< -193.||Far>=0.)continue;
  Inside=Near;Outside=Far;Top=Tile.Max.Z;break;
 }
 auto Sheet=[&](double From,double To,double Z){
  auto* Piece=Part35("Plane","Runoff37",{476.,To-From,1.},Z-Ground.Z+.6);
  Piece->SetRelativeLocation({0.,Bank*(From+To)*.5,Z-Ground.Z+.6});
  Piece->SetTranslucentSortPriority(-1);
  if(!J.Pool.IsValid())J.Pool=Piece->CreateDynamicMaterialInstance(0);
  else Piece->SetMaterial(0,J.Pool.Get());
 };
 if(Inside<Outside){
  Sheet(-193.,Inside,0.);
  Sheet(Inside,Outside,Top);
  Sheet(Outside,193.,Ground.Z);
 }else Sheet(-193.,193.,Ground.Z);
 J.Pool->SetVectorParameterValue("Frame34",FLinearColor(1.f/238,1.f/193,1,1));
 J.Pool->SetVectorParameterValue("Origin34",FLinearColor(Ground.X,Ground.Y,Ground.Z,1));
 J.Droplets=MakeStreaks(A,false);
 Cue42("Hydrant_Burst","hydrant_break",Ground+FVector(0,0,76),.94f);
 UpdateJets(0);
}
void AZeroRunner::ClearJets()
{
 for(auto& J:Jets)CZFlow::Retire(J);
 Jets.Reset();
}
void AZeroRunner::UpdateJets(float D)
{
 for(auto& J:Jets){
  if(J.Age>=14.5f)continue;
  J.Age+=D;
  if(J.Age>=1.f&&J.Age-D<1.f){
   J.Hiss=Cue42("Hydrant_Jet_Loop","jet",J.Foot+FVector(0,0,72),.8f,2,.38f);
   if(J.Root.IsValid()&&J.Hiss.IsValid())J.Hiss->AttachToComponent(J.Root->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
  }
  if(J.Age>=11.65f&&J.Age-D<11.65f&&J.Hiss.IsValid())J.Hiss->FadeOut(2.8f,0.f);
  const float P=CZFlow::Pressure(J.Age);
  // The upper spray responds after the short climb from the nozzle.
  const FVector Updraft=Life37?Life37->WindAt(StreetClock-.43*P):Wind37;
  if(J.Jet.IsValid())J.Jet->SetVectorParameterValue("Draft37",FLinearColor(Updraft.X*.005f,Updraft.Y*.005f,0,1));
  if(J.Jet.IsValid())J.Jet->SetVectorParameterValue("Phase34",FLinearColor(J.Age,0,P,Wind37.X*.005f));
  // Residual ripples outlast the falling jet. Leave a damp patch when
  // the simulation retires, with no additional actor or looping sound.
  const float ReturnFlow=CZFlow::Pressure(J.Age-1.29f);
  const float Flood=.085f+.33f*FMath::SmoothStep(.03f,1.25f,J.Age)+.58f*FMath::SmoothStep(.91f,5.1f,J.Age)
                    -.21f*FMath::SmoothStep(11.65f,14.4f,J.Age);
  if(J.Pool.IsValid())J.Pool->SetVectorParameterValue("Phase34",FLinearColor(J.Age,Flood,.33f*P+.67f*ReturnFlow,1));
  if(auto* Audio=J.Hiss.Get())Audio->SetWorldLocation(J.Foot+FVector(0,0,16.+92.*P+12.*ReturnFlow));
  FlowParticles(J.Droplets.Get(),J.Foot,J.Age,J.Foot.Y*.05,false);
 }
}
