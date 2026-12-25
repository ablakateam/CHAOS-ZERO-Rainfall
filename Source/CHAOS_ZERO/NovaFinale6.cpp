#include "NovaFinale6.h"
#include "Zero.h"
#include "Camera/CameraTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace NovaFinale7
{
FVector FaceCenter(const AZeroRunner& G)
{
 if(G.NovaHead6){
  const int32 L=G.NovaHead6->GetBoneIndex(TEXT("FACIAL_L_Eye"));
  const int32 R=G.NovaHead6->GetBoneIndex(TEXT("FACIAL_R_Eye"));
  if(L!=INDEX_NONE&&R!=INDEX_NONE)
   return (G.NovaHead6->GetBoneTransform(L).GetLocation()+G.NovaHead6->GetBoneTransform(R).GetLocation())*.5;
 }
 return G.NovaBody6->GetBoneLocation(TEXT("head"));
}

void KeepHeadInShot(const AZeroRunner& G,FMinimalViewInfo& View)
{
 const FVector Aim=(FaceCenter(G)+G.NovaBody6->GetBoneLocation(TEXT("head")))*.5;
 const FVector Delta=Aim-View.Location;
 if(Delta.Size()<1.)return;
 // Constrain the angular error only outside the safe area. The camera
 // remains at the collision-tested location throughout the original arc.
 const double Half=FMath::DegreesToRadians(.5*double(View.FOV));
 const double Padding=FMath::Asin(FMath::Clamp(17./Delta.Size(),0.,1.));
 const FRotator Wanted=Delta.Rotation();
 const FRotator Diff=(View.Rotation-Wanted).GetNormalized();
 const auto Limit=[&](double Angle,double Max){
  const double Range=FMath::RadiansToDegrees(FMath::Max(0.,Max-Padding));
  return FMath::Clamp(Angle,-Range,Range);
 };
 View.Rotation.Yaw=Wanted.Yaw+Limit(Diff.Yaw,Half*.92);
 View.Rotation.Pitch=Wanted.Pitch+Limit(Diff.Pitch,FMath::Atan(FMath::Tan(Half)*.50));
}

void HairGround(AZeroRunner& G,bool Enable)
{
 if(!G.NovaBody6||!G.NovaActor6)return;
 const FName Tag=TEXT("NovaHairGround6");
 auto* Ground=G.NovaActor6->FindComponentByTag<USkeletalMeshComponent>(Tag);
 if(!Enable&&!Ground)return;
 const FVector Head=FaceCenter(G);
 const FVector Floor(Head.X,Head.Y,G.PavingZ(Head));
 if(Enable&&Ground){
  Ground->SetWorldLocation(Floor);
  return;
 }
 TInlineComponentArray<UGroomComponent*> Grooms(G.NovaActor6.Get());
 for(auto* Hair:Grooms){
  if(!Hair->GroomAsset||!Hair->GroomAsset->GetName().Contains(TEXT("Ponytail")))continue;
  if(Enable){
   if(!Ground){
    // A read-only Niagara collision source, excluded from scene physics,
    // overlaps, rendering and navigation. Ground remains horizontal when
    // the ragdoll turns and follows the pavement directly below the head.
    Ground=NewObject<USkeletalMeshComponent>(G.NovaActor6.Get(),NAME_None,RF_Transient);
    Ground->ComponentTags.Add(Tag);
    Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ground->SetGenerateOverlapEvents(false);
    Ground->SetCanEverAffectNavigation(false);
    Ground->SetHiddenInGame(true);
    Ground->SetVisibility(false);
    Ground->SetCastShadow(false);
    Ground->SetSkeletalMesh(G.NovaBody6->GetSkeletalMeshAsset());
    auto* Physics=NewObject<UPhysicsAsset>(Ground,NAME_None,RF_Transient);
    auto* Setup=NewObject<USkeletalBodySetup>(Physics,NAME_None,RF_Transient);
    Setup->BoneName=TEXT("root");
    auto& Box=Setup->AggGeom.BoxElems.AddDefaulted_GetRef();
    Box.X=Box.Y=420.f;
    Box.Z=35.f;
    Box.Center=FVector(0.,0.,-17.5);
    Physics->SkeletalBodySetups.Add(Setup);
    Physics->UpdateBodySetupIndexMap();
    Ground->SetPhysicsAsset(Physics);
    Ground->SetWorldLocation(Floor);
    Ground->RegisterComponent();
    Ground->SetComponentTickEnabled(false);
   }
   Hair->AddCollisionComponent(Ground);
  }else Hair->CollisionComponents.Remove(Ground);
  Hair->ResetSimulation();
  Hair->UpdateHairSimulation();
  UE_LOG(LogTemp,Display,TEXT("Nova6 ponytail ground %d %s Niagara systems %d"),
         int32(Enable),*Hair->GroomAsset->GetName(),Hair->NiagaraComponents.Num());
 }
 if(!Enable&&Ground)Ground->DestroyComponent();
}
}
