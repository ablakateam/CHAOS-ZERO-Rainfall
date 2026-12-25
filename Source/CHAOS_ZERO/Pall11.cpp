#include "Pall11.h"
#include "Zero.h"
#include "City37.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

int32 FPall11::Limit(const AZeroRunner& G)
{
 static constexpr int32 Most[]={12,22,36,52};
 return Most[FMath::Clamp(G.Quality,0,3)];
}

void FPall11::Emit(AZeroRunner& G,const FVector& P,const FVector& Out,float Size,int32 Count)
{
 if(P.ContainsNaN()||G.InShowcase())return;
 const int32 Room=Limit(G);
 for(int32 I=0;I<Count;++I){
  if(Puffs.Num()>=Room){
   // The oldest gives way, but in its own time. It thins out faster instead of vanishing.
   int32 Old=INDEX_NONE;
   float Most=.3f;
   for(int32 J=0;J<Puffs.Num();++J){
    const float U=Puffs[J].Age/Puffs[J].Life;
    if(Puffs[J].Rush<2.f&&U>Most){Most=U;Old=J;}
   }
   if(Old!=INDEX_NONE)Puffs[Old].Rush=6.f;
   if(Puffs.Num()>=Room+6)return;
  }
  auto& A=Puffs.AddDefaulted_GetRef();
  const FVector Across=FVector::CrossProduct(FVector::UpVector,Out.GetSafeNormal2D());
  A.P=P+Across*Dice.FRandRange(-380.f,380.f)+Out*Dice.FRandRange(-120.f,160.f)+FVector(0.,0.,Dice.FRandRange(-90.f,150.f));
  A.P.Z=FMath::Max(A.P.Z,G.PavingZ(A.P)+Size*.22);
  A.V=Out*Dice.FRandRange(70.f,210.f)+Across*Dice.FRandRange(-90.f,90.f)+FVector(0.,0.,Dice.FRandRange(80.f,230.f));
  A.Life=Dice.FRandRange(25.f,38.f);
  A.Size=Size*Dice.FRandRange(.78f,1.24f);
  A.Lean=Dice.FRandRange(-.55f,.55f);
  A.Spin=Dice.FRandRange(-.022f,.022f);
  A.Pick=Dice.FRandRange(.001f,.999f);
  A.Dense=Dice.FRandRange(.50f,.80f);
  A.Climb=Dice.FRandRange(34.f,88.f);
  ++Released;
 }
 Peak=FMath::Max(Peak,Puffs.Num());
}

void FPall11::Tick(AZeroRunner& G,float D)
{
 if(Puffs.IsEmpty()){
  if(auto* C=Cloud.Get();C&&C->IsVisible())C->SetVisibility(false);
  return;
 }
 const double Begin=FPlatformTime::Seconds();
 const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
 for(int32 I=Puffs.Num()-1;I>=0;--I){
  auto& A=Puffs[I];
  A.Age+=D*A.Rush;
  if(A.Age>=A.Life){Puffs.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
  Longest=FMath::Max(Longest,A.Age);
  const double U=A.Age/A.Life;
  // Hot at first, then it only drifts. The wind is stronger over the roofs than between them.
  const double High=FMath::SmoothStep(200.,1900.,A.P.Z);
  const FVector Wind=(G.Wind37*(.22+.38*High)).GetClampedToMaxSize(135.);
  const FVector Goal=Wind+FVector(0.,0.,A.Climb*(1.-.75*U));
  A.V+=(Goal-A.V)*(1.-FMath::Exp(-.75*D));
  A.P+=A.V*D;
  A.Lean+=A.Spin*D;
 }
 if(Puffs.IsEmpty())return;
 auto* C=Cloud.Get();
 const int32 Slots=Limit(G)+6;
 if(!C||C->GetInstanceCount()<Slots){
  if(C)C->DestroyComponent();
  if(!G.Mat("Pall11")||!G.MeshFor("Plane"))return;
  C=NewObject<UInstancedStaticMeshComponent>(&G);
  C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(G.GetRootComponent());
  C->SetAbsolute(true,true,true);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);
  C->SetReceivesDecals(false);
  C->SetNumCustomDataFloats(4);
  C->SetStaticMesh(G.MeshFor("Plane"));
  C->SetMaterial(0,G.Mat("Pall11"));
  C->RegisterComponent();
  TArray<FTransform> Hidden;
  Hidden.Init(FTransform(FQuat::Identity,FVector(0.,0.,-400.),FVector(.0001)),Slots);
  C->AddInstances(Hidden,false,true,false);
  Cloud=C;
 }
 if(!C->IsVisible())C->SetVisibility(true);
 // Far ones first, so that a near card lies over them.
 Puffs.Sort([&](const FPuff& A,const FPuff& B){return FVector::DistSquared(A.P,Lens)>FVector::DistSquared(B.P,Lens);});
 TArray<FTransform> Draw;
 Draw.Reserve(Slots);
 for(int32 I=0;I<Slots;++I){
  if(!Puffs.IsValidIndex(I)){Draw.Emplace(FQuat::Identity,FVector(0.,0.,-400.),FVector(.0001));continue;}
  const auto& A=Puffs[I];
  const double U=A.Age/A.Life,Away=FVector::Dist(A.P,Lens);
  const double Size=A.Size*(1.+1.55*FMath::Sqrt(U));
  const FVector Back=(Lens-A.P).GetSafeNormal();
  FVector Right=FVector::CrossProduct(Back,FVector::UpVector).GetSafeNormal();
  if(Right.IsNearlyZero())Right=FVector::RightVector;
  const FVector Below=FVector::CrossProduct(Back,Right);
  Draw.Emplace(FRotationMatrix::MakeFromXY(Right,Below).ToQuat(),A.P,FVector(Size,Size*.86,1.)*.01);
  // It opens within the first second, under the bursts, and never fills the lens.
  const double Level=A.Dense*FMath::SmoothStep(0.,.9,double(A.Age))*(1.-FMath::SmoothStep(.66,1.,U))*FMath::SmoothStep(.16,.62,Away/Size);
  const float Own[]={float(Level),A.Pick,A.Lean,float(FMath::Pow(U,1.15))};
  C->SetCustomData(I,Own,false);
 }
 C->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
 WorstMs=FMath::Max(WorstMs,(FPlatformTime::Seconds()-Begin)*1000.);
}

void FPall11::Clear()
{
 Puffs.Reset();
 if(auto* C=Cloud.Get())C->SetVisibility(false);
}
