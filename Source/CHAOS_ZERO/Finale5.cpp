#include "Finale5.h"
#include "NovaFinale6.h"
#include "NovaContact7.h"
#include "Zero.h"
#include "Edge13.h"
#include "Paint11.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace FinaleContact5
{
int32 Side(const AZeroRunner& G,FVector Approach)
{
 const double Y=Approach.GetSafeNormal2D().Dot(G.GetActorRightVector());
 return Y<-.43?-1:Y>.43?1:0;
}

// Minimize convex segment-to-OBB distance over the complete PA capsule.
// Negative values include the radius even when the axis itself is inside.
double Clearance(const FTransform& Box,FVector Extent,const FTransform& T,const FKSphylElem& Shape)
{
 const FVector C=Box.InverseTransformPositionNoScale(T.TransformPosition(Shape.Center));
 const FVector H=Box.InverseTransformVectorNoScale(
    T.TransformVector(Shape.Rotation.Quaternion().GetAxisZ()*(.5*Shape.Length)));
 const auto Offset=[&](double U){
  const FVector P=C+H*U;
  return P-P.ComponentMax(-Extent).ComponentMin(Extent);
 };
 double Lo=-1.,Hi=1.;
 for(int32 I=0;I<19;++I){
  const double Mid=(Lo+Hi)*.5;
  if(Offset(Mid).Dot(H)>0.)Hi=Mid;
  else Lo=Mid;
 }
 return Offset((Lo+Hi)*.5).Size()-Shape.Radius*T.GetScale3D().GetAbsMax();
}

bool ClearToStand(const AZeroRunner& G)
{
 const auto* Capsule=G.GetCapsuleComponent();
 FCollisionQueryParams Query(NAME_None,false,&G);
 if(G.Source5)Query.AddIgnoredActor(G.Source5.Get());
 return !G.GetWorld()->OverlapBlockingTestByChannel(Capsule->GetComponentLocation(),
    Capsule->GetComponentQuat(),ECC_Pawn,FCollisionShape::MakeCapsule(
      Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()-1.f),Query);
}
}

void FFinale5::Predict(AZeroRunner& G,float Dt)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 if(Active||G.Crushed||!G.NativeBody||G.Screen!=EScreen::Run||Dt<=0.f)return;
 const FVector Target=G.NativeBody->GetBoneLocation(Rig7.Head)+FVector(0.,0.,11.);
 const FVector V=G.GetVelocity();
 double Best=.64;
 FVector Incoming=FVector::ZeroVector;
 bool Overhead=false;
 auto Consider=[&](const UStaticMeshComponent& C,FVector Speed){
  const auto& Bounds=C.Bounds;
  const double Z=Bounds.Origin.Z-Bounds.BoxExtent.Z-Target.Z;
  if(Z< -12.||Z>1800.||Speed.Z>20.||Speed.ContainsNaN())return;
  const double Relative=Speed.Z-V.Z;
  const double T=(Relative+FMath::Sqrt(FMath::Max(0.,Relative*Relative+1960.*Z)))/980.;
  if(T<0.||T>=Best)return;
  const FVector Offset=Bounds.Origin-Target+(Speed-V)*T;
  if(FMath::Abs(Offset.X)>Bounds.BoxExtent.X+23.||FMath::Abs(Offset.Y)>Bounds.BoxExtent.Y+23.)return;
  Best=T;
  Overhead=Speed.Z< -110.&&C.GetComponentQuat().GetAxisZ().Z>.995&&
     C.GetStaticMesh()==G.MeshFor(TEXT("Cube"));
  Incoming=Speed.GetSafeNormal2D();
  if(Incoming.IsNearlyZero())Incoming=(Target-Bounds.Origin).GetSafeNormal2D();
  if(Incoming.IsNearlyZero())Incoming=G.GetActorForwardVector();
 };
 for(const auto& M:G.Masonry)if(M.Large&&!M.Struck&&M.Model.IsValid()){
  if(auto* C=Cast<UStaticMeshComponent>(M.Model->GetRootComponent());C&&
     FVector::DistSquared2D(C->Bounds.Origin,Target)<FMath::Square(1150.))
   Consider(*C,C->GetPhysicsLinearVelocity());
 }
 for(const auto& M:G.Runout)if(M.Large&&!M.Struck&&M.Model.IsValid())
  if(auto* C=Cast<UStaticMeshComponent>(M.Model->GetRootComponent()))Consider(*C,M.Velocity);
 // Keep the original CharacterMovement queries, but let a falling
 // slab approach the real guarding arm before it collides with a tall
 // invisible standing capsule. Restore physics after a miss or retry.
 if(G.Source5&&Overhead&&Best<.16){
  auto* Capsule=G.Source5->GetCapsuleComponent();
  if(Capsule->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics){
   RestoreCapsule=true;
   Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  }
 }else if(RestoreCapsule)ReleaseDriver(G);
 const bool Threat=Best<.64;
 if(Threat){
  Approach=Incoming;
  Direction=FinaleContact5::Side(G,Approach);
 }
 LookUp=FMath::FInterpConstantTo(LookUp,Threat?1.f:0.f,Dt,Threat?6.2f:3.5f);
 Guard=FMath::FInterpConstantTo(Guard,Best<.46?1.f:0.f,Dt,Threat?4.3f:3.1f);
 if(Guard>.12f){
  for(int32 I:{3,4,5,6,17,18})if(G.Wear.IsValidIndex(I)&&G.Wear[I].IsValid())G.Wear[I]->SetActorHiddenInGame(true);
  for(auto& Strip:G.GlowStrips)if(Strip.IsValid())Strip->SetActorHiddenInGame(true);
 }
}

// Refine only an existing broad-phase hit on a nearly level descending
// box. Samples the published PA shape, including the additional face
// capsule. No bone, runner or camera is translated to close the gap.
// Return false to allow a subsequent real sweep, never to invent a hit.
bool FFinale5::RefineOverhead(AZeroRunner& G,const UStaticMeshComponent& C,
 const FTransform& A,const FTransform& B,double& Time,FVector& Point,FVector& Normal)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 TouchBody=NAME_None;
 if(Active||!G.NativeBody||!G.NativeBody->GetPhysicsAsset()||Guard<.45f||
    !C.GetStaticMesh()||Normal.Z>-.94||B.GetLocation().Z>=A.GetLocation().Z||
    A.GetRotation().GetAxisZ().Z<.995||B.GetRotation().GetAxisZ().Z<.995||
    A.GetRotation().AngularDistance(B.GetRotation())>.02)return true;
 const auto Bounds=C.GetStaticMesh()->GetBounds();
 if(!Bounds.Origin.IsNearlyZero(.01))return true;
 const FVector Extent=Bounds.BoxExtent*B.GetScale3D().GetAbs();
 if(Extent.Z>=FMath::Min(Extent.X,Extent.Y))return true;
 const double T0=Time;
 const FVector Travel=B.GetLocation()-A.GetLocation();
 // For an almost level box, the upper PA envelope meets the underside
 // on one of the segment ends. An edge strike or a starting overlap is
 // left to the original continuous mesh sweep.
 auto TransformAt=[&](double T){
  return FTransform(FQuat::Slerp(A.GetRotation(),B.GetRotation(),T).GetNormalized(),
                    A.GetLocation()+Travel*T);
 };
 const FTransform Initial=TransformAt(T0);
 double First=2.;
 FName Winner=NAME_None;
 FVector Witness=FVector::ZeroVector,Outward=FVector::ZeroVector;
 bool Covered=false;
 for(const auto& Setup:G.NativeBody->GetPhysicsAsset()->SkeletalBodySetups){
  if(!Setup)continue;
  const FName Bone=Setup->BoneName;
  if(Bone!=Rig7.UpperarmL&&Bone!=Rig7.UpperarmR&&Bone!=Rig7.LowerarmL&&Bone!=Rig7.LowerarmR&&
     Bone!=Rig7.HandL&&Bone!=Rig7.HandR&&Bone!=Rig7.Head&&Bone!=Rig7.Chest)continue;
  const FTransform T=G.NativeBody->GetBoneTransform(Bone);
  NovaContact7::ForEach(*Setup,[&](const FKSphylElem& Cap){
   const FVector Center=T.TransformPosition(Cap.Center);
   const FVector HalfAxis=T.TransformVector(Cap.Rotation.Quaternion().GetAxisZ()*(.5*Cap.Length));
   const double Radius=Cap.Radius*T.GetScale3D().GetAbsMax();
   for(int32 Sign:{-1,1}){
    const FVector Tip=Center+HalfAxis*Sign;
    const FVector Start=Initial.InverseTransformPositionNoScale(Tip);
    const FVector End=B.InverseTransformPositionNoScale(Tip);
    const auto Inside=[&](const FVector& X){
     return FMath::Abs(X.X)+Radius<Extent.X&&FMath::Abs(X.Y)+Radius<Extent.Y;
    };
    // Require the complete swept guard to lie on the face. The broad
    // sweep remains authoritative for incidental glances at an edge.
    if(!Inside(Start)||!Inside(End))continue;
    Covered=true;
    if(End.Z+Extent.Z+Radius<0.)continue;
    double Lo=T0,Hi=1.;
    if(Start.Z+Extent.Z+Radius>=0.)Hi=T0;
    else for(int32 K=0;K<17;++K){
     const double Mid=(Lo+Hi)*.5;
     const auto X=TransformAt(Mid).InverseTransformPositionNoScale(Tip);
     if(X.Z+Extent.Z+Radius>=0.)Hi=Mid;
     else Lo=Mid;
    }
    if(Hi>=First)continue;
    First=Hi; Winner=Bone;
    const auto Plane=TransformAt(Hi);
    Outward=-Plane.GetRotation().GetAxisZ();
    Witness=Tip-Outward*Radius;
   }
  });
 }
 if(!Covered)return true;
 if(Winner.IsNone())return false;
 Time=First; Point=Witness; Normal=Outward; TouchBody=Winner;
 return true;
}

void FFinale5::Contact(AZeroRunner& G,UStaticMeshComponent* C,const FTransform& A,const FTransform& B,double Time)
{
 if(Active||!G.NativeBody||!IsValid(C)||G.Crushed||(G.SafetyProbe&&G.Test)||Time<0.||Time>=1.)return;
 // The relative sweep may span 30 cm during one exposure. Resolve the
 // still-unpublished slab at its time of impact before enabling ragdoll.
 // Never translate the player, camera, or a bone to resolve tunnelling.
 const FVector P=FMath::Lerp(A.GetLocation(),B.GetLocation(),Time);
 const FQuat Q=FQuat::Slerp(A.GetRotation(),B.GetRotation(),Time).GetNormalized();
 C->SetWorldLocationAndRotation(P,Q,false,nullptr,ETeleportType::TeleportPhysics);
}

void FFinale5::UpdateSlab(UStaticMeshComponent& C)
{
 const auto Bounds=C.GetStaticMesh()->GetBounds();
 const auto& T=C.GetComponentTransform();
 SlabPose=FTransform(T.GetRotation(),T.TransformPosition(Bounds.Origin));
 Half=Bounds.BoxExtent*T.GetScale3D().GetAbs();
}

void FFinale5::BuildBearings(AZeroRunner& G,UStaticMeshComponent& C,FVector V)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 // Four masonry blocks at the corners leave a real open span for the
 // torso and legs. A narrow girder or an upright wall cannot bridge it.
 const FQuat Q=SlabPose.GetRotation();
 if(FMath::Abs(Q.GetAxisZ().Z)<.96||FMath::Min(Half.X,Half.Y)<57.||
    SlabPose.GetLocation().Z-Half.Z<Ground+99.)return;
 // Build the higher bearing stack before impact for the wider new clothing.
 // Keep the slab fully simulated, including after the solver goes to sleep.
 const double Top=Ground+(G.NovaBody6?58.:49.);
 const FVector Drift=V.GetClampedToMaxSize2D(300.)*FVector(.052,.052,0.);
 const FRotator R(0.,Q.Rotator().Yaw,0.);
 const double Edge=FMath::Clamp(.26*FMath::Min(Half.X,Half.Y),15.,27.);
 for(int32 I:{-1,1})for(int32 J:{-1,1}){
  FVector Foot=SlabPose.GetLocation()+Drift+Q.RotateVector({I*(Half.X-1.19*Edge),J*(Half.Y-.89*Edge),0.});
  Foot.Z=G.RubbleSupport(FVector(Foot.X,Foot.Y,Top-6.));
  const double Exclusion=FMath::Square(32.+.74*Edge);
  if(Foot.Z>Top-14.||FVector::DistSquared2D(Foot,G.GetActorLocation())<FMath::Square(38.+.65*Edge)||
    FVector::DistSquared2D(Foot,G.NativeBody->GetBoneLocation(Rig7.HandL))<Exclusion||
    FVector::DistSquared2D(Foot,G.NativeBody->GetBoneLocation(Rig7.HandR))<Exclusion)continue;
  const double Height=Top-Foot.Z;
  // The solid is simple collision for a stack of visible chipped
  // sections. It cannot touch the player or carry the slab until the
  // individual corner pieces have actually reached the bearing seat.
  auto* Pillar=G.Part("Cube","Concrete45",Foot+FVector(0.,0.,.5*Height),FVector(Edge,Edge,Height),R,false);
  if(!Pillar)continue;
  auto* Support=CastChecked<UStaticMeshComponent>(Pillar->GetRootComponent());
  Support->ComponentTags.Add(TEXT("FallenBearing5"));
  Support->SetVisibility(false,false);
  Support->SetCastShadow(false);
  Support->CanCharacterStepUpOn=ECB_No;
  // All starting transforms, including the rotated mesh bounds, lie
  // within the original plate. Only rigid rotation and translation
  // change over time. Avoid a burst of already full-height columns.
  FRandomStream Stream(int32(Foot.X*73.+Foot.Y*19.));
  const int32 First=Corners.Num();
  const int32 Rows=FMath::Clamp(FMath::CeilToInt(Height/FMath::Max(1.,1.65*Half.Z)),2,4);
  const double Thickness=Height/Rows;
  // Fit irregular spalled pieces into the existing support envelope. The
  // base and cap stay flush with pavement and slab. Only interior seams vary.
  FRandomStream Seams7(int32(117.*Foot.Y-23.*Foot.X));
  double Levels7[5]={};
  for(int32 K7=1;K7<Rows;++K7)
   Levels7[K7]=K7*Thickness+FMath::Min(.16*Thickness,.46*(2.*Half.Z-1.-Thickness))*Seams7.FRandRange(-1.f,1.f);
  Levels7[Rows]=Height;
  const double Bias7=Seams7.FRandRange(-.48f,.48f);
  if(Thickness>2.*Half.Z-1.){Pillar->Destroy();continue;}
  for(int32 Layer=0;Layer<Rows;++Layer)for(int32 Piece=0;Piece<2;++Piece){
   const bool Cap=Layer==Rows-1&&!Piece;
   const int32 Fragment7=Cap?Seams7.RandRange(0,8):Stream.RandRange(0,8);
   // Side spalls are individual Voronoi wedges from the Blender fracture
   // library. Each has a broad horizontal base containing its own pivot.
   // Rotate the pointed end toward the load instead of stacking two piers.
   static constexpr int Wedges7[]={2,14,21,27,37,47,48,57,63,64,73};
   static constexpr double Nose7[]={135.,69.,45.,-135.,139.,63.,-135.,135.,133.,-37.,135.};
   static_assert(UE_ARRAY_COUNT(Nose7)==UE_ARRAY_COUNT(Wedges7));
   const int32 Pick7=Seams7.RandRange(0,int32(UE_ARRAY_COUNT(Wedges7))-1);
   auto* Chunk=G.MeshFor(Piece?FString::Printf(TEXT("Cr45%03d"),Wedges7[Pick7]):
                               TEXT("Cell37")+FString::FromInt(Fragment7));
   if(!Chunk)continue;
   const auto Bounds=Chunk->GetBounds();
   const double Width=Edge*(Cap?1.:Piece?Stream.FRandRange(.75f,1.12f):Stream.FRandRange(1.22f,1.38f));
   const double Dz7=Levels7[Layer+1]-Levels7[Layer];
   // Fan the split concrete out from road level, with the tall broken
   // ends leaning against the core. No second column of hovering shards.
   const double Height7=Piece?Height*Seams7.FRandRange(.65f,.91f)*(Layer==1?1.:Layer==0?.66:.48):Dz7;
   const double Across7=Width*(Cap?1.08:Seams7.FRandRange(.95f,1.17f));
   const FVector Size(Piece?FMath::Min(Across7,Half.Z*2.-.7):Across7,
                      Width*(Piece?Seams7.FRandRange(.87f,1.26f):Seams7.FRandRange(.9f,1.1f)),Height7);
   const FVector Scale=Size/(2.*Bounds.BoxExtent).ComponentMax(FVector(1.));
   // Anchor the broad base of each wedge to the surface below the slab.
   const FVector Outside=FVector(I*.78,J*.63,0.).GetSafeNormal();
   const double Taper=double(Layer)/double(Rows-1);
   const auto Shoulder7=Outside.RotateAngleAxis(30.*Bias7+110.*(Taper-.5)+Seams7.FRandRange(-9.f,9.f),FVector::UpVector);
   const FVector Seat=Foot+FVector::UpVector*((Piece?0.:Levels7[Layer])+.5*Height7)+
     R.RotateVector(Shoulder7)*(Piece?(.76+.21*FMath::Abs(2.*Taper-1.))*Edge:Seams7.FRandRange(-.14f,.14f)*Edge);
   const double Twist=Piece?Shoulder7.Rotation().Yaw+180.-Nose7[Pick7]+Seams7.FRandRange(-11.f,11.f):
                       Cap?Seams7.FRandRange(-24.f,24.f):Stream.FRandRange(-70.f,70.f);
   const FQuat EndQ=FRotator(0.,R.Yaw+Twist,0.).Quaternion();
   const FQuat StartQ=Q*FRotator(Piece?90.:0.,Stream.FRandRange(-12.f,12.f),0.).Quaternion();
   const FVector Padding=Bounds.TransformBy(
      FTransform(Q.Inverse()*StartQ,FVector::ZeroVector,Scale)).BoxExtent+FVector(.1);
   const FVector Room=Half-Padding;
   if(Room.GetMin()<=0.)continue;
   const FVector Inset=FVector(I*(Half.X-(.65+Layer*.45)*Edge),
      J*(Half.Y-(Piece?.75:1.47)*Edge),0.).ComponentMax(-Room).ComponentMin(Room);
   auto* Loose=NewObject<UStaticMeshComponent>(Pillar);
   Loose->SetMobility(EComponentMobility::Movable);
   Loose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Loose->SetCanEverAffectNavigation(false);Loose->SetGenerateOverlapEvents(false);
   Loose->SetStaticMesh(Chunk);
   for(int32 Slot7=0;Slot7<Chunk->GetStaticMaterials().Num();++Slot7){
    const FString Grade7=Slot7?TEXT("Masonry"):Piece?TEXT("Pier"):TEXT("Cast32");
    UMaterialInterface* EdgeMat7=G.Finishes.FindRef(TEXT("Spall6_")+Grade7).Get();
    Loose->SetMaterial(Slot7,EdgeMat7?EdgeMat7:G.Mat(Grade7));
   }
   Loose->SetupAttachment(Support);Loose->SetAbsolute(true,true,true);
   auto& Chip=Corners.AddDefaulted_GetRef();
   Chip.Mesh=Loose;
   Chip.Start=FTransform(StartQ,SlabPose.TransformPosition(Inset)-StartQ.RotateVector(Bounds.Origin*Scale),Scale);
   Chip.End=FTransform(EndQ,Seat-EndQ.RotateVector(Bounds.Origin*Scale),Scale);
   const double Drop=FMath::Max(1.,Chip.Start.GetLocation().Z-Chip.End.GetLocation().Z);
   const double Speed=FMath::Clamp(-V.Z,585.,1080.);
   Chip.Seconds=2.*Drop/(FMath::Sqrt(Speed*Speed+1960.*Drop)+Speed);
   Loose->SetWorldTransform(Chip.Start);Loose->RegisterComponent();
  }
  if(Corners.Num()-First!=2*Rows){
   Corners.SetNum(First,EAllowShrinking::No);Pillar->Destroy();
  }else Supports.Add(Pillar);
 }
 Retain=Supports.Num()>=3;
 if(!Retain){
  for(auto& A:Supports)if(A.IsValid())A->Destroy();
  Supports.Reset();Corners.Reset();
  return;
 }
 C.SetUseCCD(true);
 C.SetAngularDamping(9.f);
 C.SetLinearDamping(6.85f);
 C.SetPhysicsAngularVelocityInRadians(C.GetPhysicsAngularVelocityInRadians()*.18);
 // Dissipate the contact's normal velocity once. Chaos resolves gravity,
 // the light articulated body, support impulses and final angular motion.
 // A confirmed contact follows the downward component of the ragdoll
 // handoff (0.15 of the incoming velocity), then Chaos handles separation.
 const double Descent=TouchBody.IsNone()?FMath::Clamp(V.Z*.046,-95.,0.):
                                         FMath::Clamp(V.Z*.17,-190.,0.);
 C.SetPhysicsLinearVelocity(FVector(V.X*.17,V.Y*.17,Descent));
 // Exposed ties use the kit's ribbed mesh. Keep them outside the span
 // and inherit the moving slab rotation without inheriting slab scale.
 if(!G.GCRebarMesh5)G.GCRebarMesh5=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Zero/GC5/SM_GC5_Rebar.SM_GC5_Rebar"));
 if(G.GCRebarMesh5)for(int32 Sign:{-1,1}){
  auto* Rod=NewObject<UStaticMeshComponent>(C.GetOwner());
  Rod->SetMobility(EComponentMobility::Movable);
  Rod->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Rod->SetCanEverAffectNavigation(false);Rod->SetGenerateOverlapEvents(false);
  Rod->SetStaticMesh(G.GCRebarMesh5);Rod->SetupAttachment(&C);
  Rod->SetAbsolute(false,false,true);
  const FVector Base=SlabPose.TransformPosition(FVector(-Half.X*.63,Sign*(Half.Y-7.),0.));
  const FVector Direction5=Q.RotateVector(FVector(.24,Sign,-.21)).GetSafeNormal();
  Rod->SetWorldTransform(FTransform(Direction5.Rotation().Quaternion(),Base,FVector(.76,1.,1.)));
  Rod->RegisterComponent();
 }
}

void FFinale5::SettleCorners()
{
 if(Corners.IsEmpty()||Seated7)return;
 bool Done=true;
 for(auto& Chip:Corners)if(auto* Loose=Chip.Mesh.Get()){
  const double T=FMath::Clamp(double(Age)/Chip.Seconds,0.,1.);
  FVector P=FMath::Lerp(Chip.Start.GetLocation(),Chip.End.GetLocation(),T);
  P.Z+=490.*Chip.Seconds*Chip.Seconds*T*(1.-T);
  const FQuat Q=FQuat::Slerp(Chip.Start.GetRotation(),Chip.End.GetRotation(),T).GetNormalized();
  Loose->SetWorldLocationAndRotation(P,Q);
  Done&=T>=1.;
 }
 if(!Done)return;
 for(auto& A:Supports)if(A.IsValid()){
  auto* Core=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
  Core->SetCollisionProfileName(TEXT("BlockAllDynamic"));
  Core->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
  Core->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 }
 Seated7=true;
}

bool FFinale5::Holds(const UStaticMeshComponent* C) const
{
 return Active&&Retain&&C&&Slab.Get()==C;
}

void FFinale5::CheckBearings(float Dt)
{
 auto* C=Slab.Get();
 if(!C||!C->GetStaticMesh())return;
 UpdateSlab(*C);
 const bool Slow=C->GetPhysicsLinearVelocity().SizeSquared()<36.&&
                 C->GetPhysicsAngularVelocityInRadians().SizeSquared()<.0036;
 Still=Slow?Still+Dt:0.f;
 AtRest|=Still>=.18f;
 FeetInContact=0;
 for(auto& A:Supports)if(A.IsValid()){
  auto* Floor=Cast<UStaticMeshComponent>(A->GetRootComponent());
  if(!Floor||!Floor->IsCollisionEnabled())continue;
  const FVector Top=Floor->Bounds.Origin+FVector(0.,0.,Floor->Bounds.BoxExtent.Z);
  FHitResult Hit;
  if(C->LineTraceComponent(Hit,Top-FVector(0.,0.,6.),Top+FVector(0.,0.,7.),FCollisionQueryParams())&&
     FMath::Abs(Hit.ImpactPoint.Z-Top.Z)<=1.45&&Hit.ImpactNormal.Z<-.6)++FeetInContact;
 }
 Supported=FeetInContact>=2;
}

void FFinale5::SetDuck(AZeroRunner& G,bool Enabled)
{
 if(Ducked==Enabled)return;
 if(!Enabled){
  if(G.FinaleMix5)UGameplayStatics::PopSoundMixModifier(&G,G.FinaleMix5);
  Ducked=false;return;
 }
 if(G.Classes42.Num()<5)return;
 if(!G.FinaleMix5){
  auto* Mix=NewObject<USoundMix>(&G);
  Mix->Duration=-1.f;Mix->FadeInTime=.065f;Mix->FadeOutTime=.84f;
  for(int32 I:{1,2,3}){
   auto& Bus=Mix->SoundClassEffects.AddDefaulted_GetRef();
   Bus.SoundClassObject=G.Classes42[I];
   Bus.VolumeAdjuster=I==2?.57f:.38f;
   Bus.LowPassFilterFrequency=I==2?1550.f:820.f;
   Bus.bApplyToChildren=true;
  }
  G.FinaleMix5=Mix;
 }
 UGameplayStatics::PushSoundMixModifier(&G,G.FinaleMix5);
 Ducked=true;
}

void FFinale5::Start(AZeroRunner& G,UPrimitiveComponent* Fragment,FVector P,FVector Velocity,FVector ApproachSpeed7)
{
 auto* C=Cast<UStaticMeshComponent>(Fragment);
 // R12. A stone or an arrow: the same fall, and nothing lands on top.
 const bool Bare=Fragment==nullptr;
 if((!Bare&&(!C||!C->GetStaticMesh()))||!G.NativeBody||!G.NativeBody->GetPhysicsAsset())return;
 if(Bare){
  Slab.Reset();Half=FVector::ZeroVector;TouchBody=NAME_None;
  SlabPose=FTransform(P-FVector(0.,0.,1.e5));
 }else{Slab=C;UpdateSlab(*C);}
 Active=true;Recovered=false;Recovering=false;AtRest=false;Supported=false;
 Retain=CameraReady=Aftershock=Splashed=WaterChecked=Shed=FX=Driven=false;
 FeetInContact=Capsules=0;Gap=SupportGap=0.;
 Ground=G.PavingZ(G.GetActorLocation());
 if(G.NovaBody6)NovaFinale7::HairGround(G,true);
 if(G.NovaHead6&&!LateFace7){
  auto& Tick7=G.NovaHead6->PrimaryComponentTick;
  FaceStart7=Tick7.TickGroup;
  FaceEnd7=Tick7.EndTickGroup;
  // CopyPose must see the current physics-blended neck, not the last
  // rendered transform, especially while rolling onto one knee.
  Tick7.TickGroup=Tick7.EndTickGroup=TG_PostPhysics;
  LateFace7=true;
 }
 Age=Still=GetUp=GetUpTime=ReturnTime=0.f;
 Axis=Velocity.GetSafeNormal2D();
 if(Axis.IsNearlyZero())Axis=Approach.GetSafeNormal2D();
 Direction=FinaleContact5::Side(G,Axis);
 Nonlethal=!Bare&&Half.GetMax()<=62.5&&8.*Half.X*Half.Y*Half.Z<180000.&&Velocity.Size()<1350.;
 if(auto* Camera=G.PC?G.PC->PlayerCameraManager.Get():nullptr){
  StartView=Camera->GetCameraLocation();
  StartLook=Camera->GetCameraRotation().Quaternion();
  StartFov=Camera->GetFOVAngle();
 }else{
  StartView=G.Eye;
  StartLook=(P-G.Eye).Rotation().Quaternion();
 }
 LastView=StartView;
 DownCamera7=(-G.GetActorForwardVector()+G.GetActorRightVector()*.54).GetSafeNormal2D();
 BearingLimit7=0.;
 RiseSlot7=INDEX_NONE;
 if(G.Source5){
  auto* Move=G.Source5->GetCharacterMovement();
  Move->StopMovementImmediately();Move->DisableMovement();
  // Let the slab reach the physical mesh below standing height.
  auto* Capsule=G.Source5->GetCapsuleComponent();
  if(Capsule->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics){
   RestoreCapsule=true;
   Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  }
 }
 const bool Resume=!Bare&&!C->IsSimulatingPhysics()&&(Nonlethal||
     (FMath::Abs(SlabPose.GetRotation().GetAxisZ().Z)>=.96&&FMath::Min(Half.X,Half.Y)>=57.&&
      SlabPose.GetLocation().Z-Half.Z>=Ground+99.));
 if(Resume){
  // A runout handoff is query-only. Restore the real body before impact.
  C->SetCollisionProfileName(TEXT("PhysicsActor"));
  C->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
  C->SetSimulatePhysics(true);
  C->SetPhysicsLinearVelocity(Velocity);
 }
 if(Nonlethal){
  Retain=true;
  const FVector Side=(FVector::UpVector^Axis).GetSafeNormal();
  const double Sign=(C->Bounds.Origin-G.GetActorLocation()).Dot(Side)<0.?-1.:1.;
  if(TouchBody.IsNone()){
   C->SetPhysicsLinearVelocity(Axis*246.+Side*(Sign*218.)+FVector(0.,0.,71.));
   C->SetPhysicsAngularVelocityInRadians(Side*2.1);
  }else{
   // Deflect away from the actual pressure point. Never launch the plate
   // upwards on the first frame, or force a wrist through a spring target.
   const FVector Lever=SlabPose.GetLocation()-P;
   const FVector Away=Lever.GetSafeNormal2D(UE_SMALL_NUMBER,Side*Sign);
   const double NormalSpeed=FMath::Max(0.,-Velocity.Z);
   // The running character also carries lateral momentum. Resolve the
   // glancing impulse with the velocity sampled before disabling CMC.
   // The mass fraction bounds tangential transfer on a heavy fragment.
   const FVector Slide0=Velocity*FVector(1.,1.,0.)+Away*(.22*NormalSpeed);
   const double MovingKg=FMath::Max(1.,double(G.GetCharacterMovement()->Mass));
   const double PlateKg=FMath::Max(1.,double(C->GetMass()));
   const FVector Transfer7=(ApproachSpeed7-Slide0).GetClampedToMaxSize2D(.65*NormalSpeed);
   const FVector Slide=Slide0+Transfer7*(MovingKg/(MovingKg+PlateKg));
   const FVector Out=Slide.GetClampedToMaxSize2D(360.)-FVector::UpVector*FMath::Min(176.,.15*NormalSpeed);
   C->SetPhysicsLinearVelocity(Out.GetClampedToMaxSize(Velocity.Size()));
   C->SetPhysicsAngularVelocityInRadians((FVector::UpVector^Away)*FMath::Min(2.1,NormalSpeed*.003));
  }
 }else if(!Bare)BuildBearings(G,*C,Velocity);
 // If obstacles excluded too many support points, let the resumed body
 // simulate without supports. Never also advance its former runout path.
 Retain|=Resume&&C->IsSimulatingPhysics(); // Resume is never set without a slab.
 SetDuck(G,true);
}

void FFinale5::ReleaseDriver(AZeroRunner& G)
{
 if(RestoreCapsule&&IsValid(G.Source5.Get()))
  G.Source5->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 RestoreCapsule=false;
}

void FFinale5::DriveBody(AZeroRunner& G)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 if(!Active||!G.NativeBody)return;
 auto* PA=NewObject<UPhysicalAnimationComponent>(&G);
 PA->RegisterComponent();
 if(!PA->IsRegistered()){PA->DestroyComponent();return;}
 PA->SetSkeletalMeshComponent(G.NativeBody);
 FPhysicalAnimationData Profile;
 // In UE 5.9 UpdateTargetActors checks the editable component pose,
 // but ComputeLocalSpaceTargetTM can index an empty bone-space buffer
 // during parallel blending. Use the checked component-space path.
 // Angular drive only. No limb is pulled to a world-space position.
 Profile.bIsLocalSimulation=false;
 Profile.PositionStrength=Profile.VelocityStrength=Profile.MaxLinearForce=0.f;
 Profile.OrientationStrength=690.f;
 Profile.AngularVelocityStrength=47.f;
 Profile.MaxAngularForce=5400.f;
 // Leave the root free to translate and rotate with the collision.
 PA->ApplyPhysicalAnimationSettingsBelow(Rig7.Pelvis,Profile,false);
 // Only the contacting arm loses the orientation spring, from the upper
 // arm through the palm. Keep angular damping and the other PA drives.
 // Do not use the local-space path or restart the motor on recovery.
 const bool Left=TouchBody==Rig7.UpperarmL||TouchBody==Rig7.LowerarmL||TouchBody==Rig7.HandL;
 const bool Right=TouchBody==Rig7.UpperarmR||TouchBody==Rig7.LowerarmR||TouchBody==Rig7.HandR;
 if(Left||Right){
  FPhysicalAnimationData FreeArm=Profile;
  FreeArm.OrientationStrength=0.f;
  PA->ApplyPhysicalAnimationSettingsBelow(Left?Rig7.UpperarmL:Rig7.UpperarmR,FreeArm,true);
 }
 PA->SetStrengthMultiplyer(1.f);
 Motor=PA;Driven=true;Drive=1.f;Blend=.94f;
 if(!TouchBody.IsNone())return; // contact transfers once through Chaos
 auto& Body=*G.NativeBody;
 const FVector Lateral=FVector::UpVector^Axis;
 Body.AddImpulse(FVector(0.,0.,Nonlethal?-66.:-156.),Rig7.Chest,true);
 Body.AddImpulse(Axis*(Nonlethal?88.:219.)+Lateral*(Direction<0?-132.:132.),Direction<0?Rig7.HandL:Rig7.HandR,true);
}

void FFinale5::Published(AZeroRunner& G)
{
 if(!Active||!G.NativeBody||!G.NativeBody->GetPhysicsAsset())return;
 if(auto* C=Slab.Get();C&&C->GetStaticMesh())UpdateSlab(*C);
 double Minimum=TNumericLimits<double>::Max(),Nearest=TNumericLimits<double>::Max();
 Capsules=0;
 for(const auto& Setup:G.NativeBody->GetPhysicsAsset()->SkeletalBodySetups){
  if(!Setup)continue;
  const auto T=G.NativeBody->GetBoneTransform(Setup->BoneName);
  NovaContact7::ForEach(*Setup,[&](const FKSphylElem& Capsule){
   Minimum=FMath::Min(Minimum,FinaleContact5::Clearance(SlabPose,Half,T,Capsule));
   for(const auto& A:Supports)if(A.IsValid()){
    auto* Block=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
    const FVector Extent=Block->GetStaticMesh()->GetBounds().BoxExtent*Block->GetComponentScale().GetAbs();
    const FTransform Box(Block->GetComponentQuat(),Block->Bounds.Origin);
    Nearest=FMath::Min(Nearest,FinaleContact5::Clearance(Box,Extent,T,Capsule));
   }
   ++Capsules;
  });
 }
 if(Capsules)Gap=Minimum;
 if(Capsules&&!Supports.IsEmpty())SupportGap=Nearest;
}

void FFinale5::RestoreFace7(AZeroRunner& G)
{
 if(G.NovaHead6&&LateFace7){
  auto& Tick7=G.NovaHead6->PrimaryComponentTick;
  Tick7.TickGroup=FaceStart7;
  Tick7.EndTickGroup=FaceEnd7;
 }
 LateFace7=false;
}

void FFinale5::FinishGetUp(AZeroRunner& G)
{
 RestoreFace7(G);
 if(G.NovaBody6)NovaFinale7::HairGround(G,false);
 // A transferred body that resumed simulation must not resume an old
 // kinematic trajectory when the player regains control.
 if(auto* C=Slab.Get();C&&C->IsSimulatingPhysics()){
  const int32 Slot=G.Runout.IndexOfByPredicate([&](const FRunout& F){return F.Model.Get()==C->GetOwner();});
  if(Slot!=INDEX_NONE){
   FRunout Previous=G.Runout[Slot];G.Runout.RemoveAtSwap(Slot);
   G.LimitFalls5(1);
   auto& Debris=G.Masonry.AddDefaulted_GetRef();
   Debris.Model=Previous.Model;Debris.Large=Debris.Struck=true;
   Debris.Start=C->GetComponentLocation();Debris.Previous=C->GetComponentTransform();
   G.AudioBodies.Add(C,Previous.Acoustics);
   C->SetNotifyRigidBodyCollision(true);
   C->OnComponentHit.AddUniqueDynamic(&G,&AZeroRunner::StructureContact);
  }
 }
 if(auto* PA=Motor.Get()){
  PA->SetComponentTickEnabled(false);
  PA->SetSkeletalMeshComponent(nullptr);
  PA->DestroyComponent();
 }
 Motor.Reset();Drive=Blend=0.f;
 G.ResetPerformancePose();
 if(G.NovaBody6)G.NativeBody->SetConstraintProfileForAll(NAME_None,true);
 G.NativeBody->SetBoundsScale(1.42f);
 G.Crushed=false;G.CrushPoint=FVector::ZeroVector;
 G.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 ReleaseDriver(G);
 G.ResetSource5();
 for(auto& Shot:G.Shots)if(auto* A=Shot.Model.Get())A->SetActorHiddenInGame(false);
 SetDuck(G,false);
 Active=Retain=Recovering=Driven=false;
 Recovered=true;Guard=LookUp=0.f;TouchBody=NAME_None;
 // Normal Pose() restores clothing and the held item at their sockets.
}

#include "RisePath7.inl"

void FFinale5::Tick(AZeroRunner& G,float Dt)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 if(!Active||!G.NativeBody||Dt<=0.f)return;
 Age=G.ImpactAge;
 Guard=FMath::Max(0.f,Guard-Dt*3.4f);
 LookUp=FMath::Max(0.f,LookUp-Dt*6.f);
 SettleCorners();
 CheckBearings(Dt);
 if(G.NovaBody6)NovaFinale7::HairGround(G,true);
 const FVector Hip=G.NativeBody->GetBoneLocation(Rig7.Pelvis);
 // Knees and upper body can strike the wet margin of a puddle
 // even when the pelvis lands on the dry side. Emit at most one splash.
 // R11. A fatal blow throws paint, not water.
 if(!WaterChecked&&Age<1.3f&&!(G.Paint11&&G.Paint11->Fatal)){
  const FName Sites[]={Rig7.Pelvis,Rig7.Chest,Rig7.UpperarmL,Rig7.UpperarmR,Rig7.CalfL,Rig7.CalfR};
  static const FName VisibleSites[]={TEXT("pelvis"),TEXT("spine_05"),TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("calf_l"),TEXT("calf_r")};
  static_assert(UE_ARRAY_COUNT(Sites)==UE_ARRAY_COUNT(VisibleSites));
  for(int32 I=0;I<UE_ARRAY_COUNT(Sites);++I){
   const FVector Spot=G.NovaBody6?G.NovaBody6->GetBoneLocation(VisibleSites[I]):G.NativeBody->GetBoneLocation(Sites[I]);
   if(Spot.Z-G.PavingZ(Spot)<21.&&G.Layers5.BodyWater(G,Spot)){
    Splashed=WaterChecked=true;
    break;
   }
  }
 }
 if(!Shed&&Age>.16f){
  Shed=true;
  // Called after the city loop, never while iterating Masonry or Runout.
  // Only mineral debris sheds these three small secondary spalls.
  auto* C=Slab.Get();
  const auto* Mat=C?C->GetMaterial(0):nullptr;
  if(Mat&&(Mat->GetFName()==TEXT("M_Masonry")||Mat->GetFName()==TEXT("M_Concrete45")||
           Mat->GetFName()==TEXT("M_Cast32"))){
   for(int32 I=0;I<3;++I){
    const FString Mesh=FString::Printf(TEXT("Cell37%d"),I);
    if(!G.MeshFor(Mesh))continue;
    const FVector S=SlabPose.GetRotation().GetAxisY()*(I==1?-1.:1.);
    const FVector P=SlabPose.GetLocation()+S*(Half.Y+8.)+SlabPose.GetRotation().GetAxisX()*((I-1)*.53*Half.X);
    G.Debris(Mesh,"Masonry",P,FVector(13.+I*2.,8.,5.),SlabPose.Rotator(),S*(85.+I*31.)+Axis*58.,false);
    Aftershock=true;
   }
  }
 }
 if(Nonlethal){
  const bool Down=Age>1.16f&&Hip.Z<Ground+53.&&
   G.NativeBody->GetPhysicsLinearVelocity(Rig7.Head).SizeSquared()<2025.&&
   G.NativeBody->GetPhysicsLinearVelocity(Rig7.Pelvis).SizeSquared()<1369.;
  if(!Recovering&&Age>.72f&&Down)
   Recovering=G.NovaBody6?NovaRise7::Select(G,*this):FinaleContact5::ClearToStand(G);
  if(Recovering){
   // Pause in the supported crouch if a new obstacle enters the capsule.
   if(GetUp<.55f||FinaleContact5::ClearToStand(G))GetUpTime+=Dt;
   const float Duration7=RiseSlot7==INDEX_NONE?1.67f:FMath::Clamp(RiseLength7+.19f,1.46f,2.64f);
   GetUp=FMath::Min(1.f,GetUpTime/Duration7);
   if(RiseSlot7!=INDEX_NONE)RiseTime7=RiseBegin7+RiseLength7*FMath::Clamp((GetUp-.105f)/.855f,0.f,1.f);
   if(RiseSlot7!=INDEX_NONE&&G.Source5&&GetUp<.55f){
    const auto Base7=FMath::Lerp(RiseStart7,RiseEnd7,FMath::SmoothStep(.12f,.46f,GetUp));
    G.Source5->SetActorLocation(Base7+FVector::UpVector*G.Source5->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    G.SetActorLocation(Base7+FVector::UpVector*G.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
   }
   if(GetUp>=1.f)ReturnTime+=Dt;
  }
 }
 Drive=1.f-FMath::SmoothStep(.035f,.43f,Age);
 Blend=FMath::Lerp(.94f,1.f,FMath::SmoothStep(0.f,.08f,Age));
 if(Recovering){
  Drive=0.f;
  // Leave the fallen physics pose in control while the matching clip
  // evaluates its floor pose. Only its final stance fades to locomotion.
  Blend=1.f-FMath::SmoothStep(0.f,RiseSlot7==INDEX_NONE?.11f:.24f,GetUp);
 }
 if(auto* PA=Motor.Get()){
  PA->SetStrengthMultiplyer(Drive);
  if(Drive<=0.f){
   // The short motor impulse is over. Leave the physical bodies in
   // Chaos and release transient constraints before sleep or reset.
   PA->SetComponentTickEnabled(false);
   PA->SetSkeletalMeshComponent(nullptr);
   PA->DestroyComponent();
   Motor.Reset();Driven=false;
  }
 }
 G.NativeBody->SetAllBodiesPhysicsBlendWeight(Blend);
 const float Blink=FMath::SmoothStep(.03f,.23f,Age)*(1.f-FMath::SmoothStep(.0f,.28f,GetUp));
 const FName Eyes[]={TEXT("B1_blink25"),TEXT("B1_blink50"),TEXT("B1_blink75"),TEXT("B1_blink")};
 for(int32 I=0;I<4;++I)G.NativeBody->SetMorphTarget(Eyes[I],FMath::Max(0.f,1.f-FMath::Abs(4.f*Blink-(I+1))));
 for(const FName Key:{FName("B1_lookUp"),FName("B1_lookDown"),FName("B1_lookLeft"),FName("B1_lookRight")})
  G.NativeBody->SetMorphTarget(Key,0.f);
 // The normal facial update stops here. Release the anticipatory expression
 // while Finale5 controls the eyelids. No new curves on the original mesh.
 for(const FName Key:{FName("B1_browL"),FName("B1_browR"),FName("B1_smile"),FName("B1_lipSet")})
  if(G.NativeBody->GetMorphTarget(Key)!=0.f)G.NativeBody->SetMorphTarget(Key,0.f);
 if((Nonlethal&&GetUp>.48f)||Age>3.26f)SetDuck(G,false);
 if(Recovering&&ReturnTime>.26f&&FinaleContact5::ClearToStand(G))FinishGetUp(G);
}

namespace FinaleContact5
{
// One bounded search before the push-in. A point may project inside the
// frame yet be covered by Nova's own torso. Test the real PA separately
// from the world, which deliberately ignores the runner in the camera sweep.
static void FindView(AZeroRunner& G,FVector Out,double Floor,FName& Hand,double& Delta)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 auto* Mesh=G.NativeBody.Get();
 if(!Mesh||!Mesh->GetPhysicsAsset()||Out.IsNearlyZero())return;
 struct FCover { FName Name; FVector Start,End; double Radius; };
 TArray<FCover,TInlineAllocator<24>> Covers;
 for(const auto& Setup:Mesh->GetPhysicsAsset()->SkeletalBodySetups)if(Setup){
  const auto T=Mesh->GetBoneTransform(Setup->BoneName);
  NovaContact7::ForEach(*Setup,[&](const FKSphylElem& Cap){
   const FVector C=T.TransformPosition(Cap.Center);
   const FVector HalfAxis=T.TransformVector(Cap.Rotation.Quaternion().GetAxisZ()*(.5*Cap.Length));
   Covers.Add(FCover{Setup->BoneName,C-HalfAxis,C+HalfAxis,Cap.Radius*T.GetScale3D().GetAbsMax()});
  });
 }
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip(NAME_None,false,&G);
 if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
 auto Clear=[&](FVector Eye,FVector End,FName Target){
  FHitResult Wall;
  if(G.GetWorld()->LineTraceSingleByObjectType(Wall,Eye,End,Mask,Skip))return false;
  for(const auto& Cover:Covers)if(Cover.Name!=Target){
   FVector A,B;
   FMath::SegmentDistToSegmentSafe(Eye,End,Cover.Start,Cover.End,A,B);
   if(FVector::DistSquared(A,B)<FMath::Square(Cover.Radius))return false;
  }
  return true;
 };
 const auto Hood=Mesh->GetBoneLocation(Rig7.Head),Chest=Mesh->GetBoneLocation(Rig7.Chest);
 const auto Eyes=G.NovaBody6?NovaFinale7::FaceCenter(G):(Mesh->GetBoneLocation("lid_l")+Mesh->GetBoneLocation("lid_r"))*.5;
 const auto Face=FVector::VectorPlaneProject(Eyes-Hood,
    (G.NovaBody6?Hood-Mesh->GetBoneLocation(TEXT("neck_01")):Mesh->GetBoneLocation("crown31")-Hood).GetSafeNormal()).GetSafeNormal();
 const double Tan=FMath::Tan(FMath::DegreesToRadians(24.5));
 double Best=-1.e6;
 for(FName Name:{Rig7.HandL,Rig7.HandR}){
  const FVector Palm=Mesh->GetBoneLocation(Name);
  const FVector Aim=Eyes*.55+Palm*.28+Chest*.17;
  for(int32 Degrees:{0,-22,22,-44,44,-66,66,-88,88}){
   const FVector Side=Out.RotateAngleAxis(Degrees,FVector::UpVector);
   FVector Eye=Aim+Side*148.;
   Eye.Z=Floor+19.;
   FHitResult Obstacle;
   if(G.GetWorld()->SweepSingleByObjectType(Obstacle,Eye,Eye+FVector::UpVector,FQuat::Identity,
      Mask,FCollisionShape::MakeSphere(6.f),Skip))continue;
   const auto Right=(Aim-Eye).Rotation().Quaternion().GetAxisY();
   const auto Look=(Aim-Right*(Tan*FVector::Dist(Aim,Eye)*.24)-Eye).Rotation().Quaternion();
   auto Place=[&](FVector Point){
    const FVector Local=Look.UnrotateVector(Point-Eye);
    return FVector2D(Local.Y,Local.Z)/(Tan*FMath::Max(8.,Local.X));
   };
   const auto Head=Place(Eyes),Glove=Place(Palm);
   if(FMath::Abs(Head.X)>.79||FMath::Abs(Head.Y)>.38||
      FMath::Abs(Glove.X)>.85||FMath::Abs(Glove.Y)>.46)continue;
   const bool SeeEyes7=Clear(Eye,Eyes,Rig7.Head);
   // A face-down impact can hide both eyes behind the support arm.
   // Keep the physical pose. Frame the head beyond the shoulder line
   // when the close view would otherwise end on the back of the jacket.
   const bool Prone7=G.NovaBody6&&Face.Z<-.62;
   if(!SeeEyes7&&(!Prone7||!Clear(Eye,Hood,Rig7.Head)))continue;
   const auto View7=(Eye-Eyes).GetSafeNormal();
   const double Frontal=Face.Dot(View7);
   const double Profile7=Prone7?(Hood-Mesh->GetBoneLocation(TEXT("spine_05"))).GetSafeNormal2D().Dot(View7):0.;
   const double Rank=3.*Frontal+2.5*double(Clear(Eye,Palm,Name))+
    4.75*Profile7-(SeeEyes7?0.:1.5)-
    .009*FMath::Abs(Degrees)-FMath::Abs(Head.X-.34)-.50*FMath::Abs(Glove.X-.20);
   if(Rank>Best){Best=Rank;Delta=Degrees;Hand=Name;}
  }
 }
}
}

void FFinale5::Camera(AZeroRunner& G,FMinimalViewInfo& V,float Dt)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 if(!Active||!G.NativeBody)return;
 const FVector Head=G.NovaBody6?NovaFinale7::FaceCenter(G):
                    G.NativeBody->GetBoneLocation(Rig7.Head)+FVector(0.,0.,6.);
 const FVector Palm=G.NativeBody->GetBoneLocation(Direction<0?Rig7.HandL:Rig7.HandR);
 const FVector Chest=G.NovaBody6?G.NovaBody6->GetBoneLocation(TEXT("spine_05")):G.NativeBody->GetBoneLocation(Rig7.Chest);
 FVector Aim=Head*.75+Palm*.11+Chest*.14;
 const double Progress=FMath::SmoothStep(.14,3.14,double(Age));
 const double ApproachTime=FMath::SmoothStep(.0,.48,double(Age));
 // Sweep an arc around the impact instead of crossing its centre.
 // Recovery stays on the gameplay side to keep the horizon level.
 const FVector Out=Nonlethal?DownCamera7:
                    Axis.RotateAngleAxis(Direction==0?15.:Direction<0?-35.:-38.,FVector::UpVector);
 if(!Nonlethal&&HoldTime<0.&&Age>1.21f&&
    (AtRest||G.NativeBody->GetPhysicsLinearVelocity(Rig7.Head).SizeSquared()<1600.)){
  HoldTime=Age;
  FinaleContact5::FindView(G,Out,Ground,HeldPalm,HoldYaw);
 }
 const double Focus=HeldPalm.IsNone()?0.:FMath::SmoothStep(HoldTime,HoldTime+1.47,double(Age));
 if(Focus>0.){
  const auto Eyes=G.NovaBody6?Head:(G.NativeBody->GetBoneLocation("lid_l")+G.NativeBody->GetBoneLocation("lid_r"))*.5;
  const auto Hand=G.NativeBody->GetBoneLocation(HeldPalm);
  Aim=FMath::Lerp(Aim,Eyes*.55+Hand*.28+Chest*.17,Focus);
 }
 const FVector From=StartView-Aim;
 // Complete more of the sideways sweep while there is still clearance
 // above the corner debris. Keep the original framing at both endpoints.
 const double Lead7=G.NovaBody6&&!Nonlethal?.138*FMath::SmoothStep(.02,.41,double(Age))*
   (1.-FMath::SmoothStep(.57,1.24,double(Age))):0.;
 const double Arc=FMath::SmoothStep(.015,Nonlethal?.66:1.28,double(Age)+Lead7);
 const double Yaw0=From.Rotation().Yaw;
 const double Bearing=Yaw0+FMath::FindDeltaAngleDegrees(Yaw0,Out.Rotation().Yaw)*Arc+HoldYaw*Focus;
 const double Push=FMath::SmoothStep(.62,3.14,double(Age));
 const double Radius5=FMath::Lerp(From.Size2D(),FMath::Lerp(Nonlethal?271.:221.,Nonlethal?250.:FMath::Lerp(136.,148.,Focus),Push),ApproachTime);
 FVector Desired=Aim+FRotator(0.,Bearing,0.).Vector()*Radius5;
 const double Height5=Nonlethal?Aim.Z+57.:FMath::Lerp(FMath::Max(Ground+62.,Aim.Z-15.),Ground+19.,ApproachTime);
 Desired.Z=FMath::Lerp(StartView.Z,Height5,FMath::SmoothStep(.04,.78,double(Age)));
 if(G.NovaBody6&&Age<1.f){
  // Clear the lower lip on the first drop before performing the ordinary
  // obstruction sweeps. The light fixture also tumbles across the exit ray.
  const double Dip=FMath::SmoothStep(-.045,.1,double(Age))*(1.-FMath::SmoothStep(.23,.58,double(Age)));
  Desired.Z=FMath::Max(Ground+19.,Desired.Z-35.*Dip);
  if(Nonlethal){
   const double SideArc=FMath::SmoothStep(0.,.28,double(Age))*(1.-FMath::SmoothStep(.4,1.,double(Age)));
   Desired=Aim+(Desired-Aim).RotateAngleAxis(40.*SideArc,FVector::UpVector);
  }
 }
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip(NAME_None,false,&G);
 if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
 // Simple collision covers only the centre of each support. Account for
 // visible chips before the continuous sweep. A short soft shoulder lets
 // the camera move in before it would pass behind an outer edge.
 if(G.NovaBody6&&!Nonlethal&&!Corners.IsEmpty()&&Age>.12f){
  const FVector Pivot7=FMath::Lerp(Head,Chest,.23);
  const FVector Delta7=Desired-Pivot7;
  const double Range7=Delta7.Size2D();
  const FVector Ray7=Delta7.GetSafeNormal2D();
  double Limit7=Range7;
  for(const auto& Chip7:Corners)if(auto* Piece7=Chip7.Mesh.Get()){
   const auto& Bounds7=Piece7->Bounds;
   const FVector Offset7=Bounds7.Origin-Pivot7;
   const double Along7=Ray7.Dot(Offset7);
   if(Along7<78.||Along7>Range7+55.)continue;
   const double Across7=FMath::Sqrt(FMath::Max(0.,Offset7.SizeSquared2D()-Along7*Along7));
   const double Radius7=Bounds7.BoxExtent.Size2D()+8.;
   const double Clear7=FMath::SmoothStep(Radius7,Radius7+32.,Across7);
   const double Safe7=FMath::Max(98.,Along7-Radius7-7.);
   Limit7=FMath::Min(Limit7,FMath::Lerp(Safe7,Range7,Clear7));
  }
  if(BearingLimit7<=0.)BearingLimit7=Range7;
  BearingLimit7=FMath::FInterpConstantTo(BearingLimit7,Limit7,double(Dt),Limit7<BearingLimit7?810.:104.);
  if(BearingLimit7<Range7){
   const double Z7=Desired.Z;
   const double Shoulder7=FMath::SmoothStep(.12,.33,double(Age));
   Desired=Pivot7+Ray7*FMath::Lerp(Range7,BearingLimit7,Shoulder7);
   Desired.Z=Z7;
  }
 }
 if(!CameraReady){LastView=StartView;LastLook7=StartLook;CameraReady=true;}
 // Keep a single continuous camera. Clip travel against actual scene
 // obstruction rather than switching between discrete cameras.
 const double Step=FMath::Clamp(double(Dt),0.,.09);
 FVector Candidate=FMath::VInterpConstantTo(LastView,Desired,Step,Age<1.41f?1370.:234.);
 // Shorten the boom before the lateral sweep, especially beside parked cars.
 // Test the line from the face, not just the distance travelled by the eye.
 FHitResult H;
 if(Age>.61f&&!Nonlethal){
  const FVector Sight=Head+FVector(0.,0.,3.);
  if(G.GetWorld()->SweepSingleByObjectType(H,Sight,Desired,FQuat::Identity,Mask,FCollisionShape::MakeSphere(7.f),Skip)
     &&!H.bStartPenetrating&&FVector::Dist(H.Location,Sight)>78.)
   Candidate=FMath::VInterpConstantTo(LastView,H.Location+H.Normal*8.,Step,830.);
 }
 if(G.GetWorld()->SweepSingleByObjectType(H,LastView,Candidate,FQuat::Identity,Mask,FCollisionShape::MakeSphere(5.f),Skip)
    &&!H.bStartPenetrating){
  const FVector Slide=FVector::VectorPlaneProject(Candidate-H.Location,H.Normal);
  const FVector Outside=H.Location+H.Normal*4.;
  FHitResult Wall;
  Candidate=G.GetWorld()->SweepSingleByObjectType(Wall,Outside,Outside+Slide,FQuat::Identity,Mask,FCollisionShape::MakeSphere(5.f),Skip)?
            Outside:Outside+Slide;
 }
 // If the underside of a falling panel makes the first sweep slide
 // sharply down, cross the open gap above the debris in a shallower arc.
 // Test the entire replacement path against moving and static obstacles.
 if(G.NovaBody6&&!Nonlethal&&Slab.IsValid()&&Age<.8f&&
    !Corners.IsEmpty()&&LastView.Z-Candidate.Z>450.*Step){
  const auto& Surface7=Slab->Bounds;
  const double Ceiling7=Surface7.Origin.Z-Surface7.BoxExtent.Z-10.;
  const double Z7=FMath::Min(Ceiling7,LastView.Z-305.*Step);
  if(Z7>Candidate.Z&&Z7>Ground+67.){
   FVector Through7=Candidate;
   Through7.Z=Z7;
   const FVector Gap7=(Desired-Candidate).GetSafeNormal2D();
   for(const double Lead7Cm:{13.,6.,0.}){
    const FVector Via7=Through7+Gap7*Lead7Cm;
    if((Via7-LastView).Size()>1370.*Step)continue;
    if(!G.GetWorld()->SweepSingleByObjectType(H,LastView,Via7,FQuat::Identity,Mask,FCollisionShape::MakeSphere(5.f),Skip)){
     Candidate=Via7;
     break;
    }
   }
  }
 }
 Candidate.Z=FMath::Max(Candidate.Z,G.PavingZ(Candidate)+9.);
 LastView=Candidate;
 const double Recovery=FMath::SmoothStep(.60,1.,double(GetUp));
 const double Fov=FMath::Lerp(double(StartFov),FMath::Lerp(65.,Nonlethal?64.:49.,Progress),ApproachTime);
 const double Offset=FMath::Tan(FMath::DegreesToRadians(Fov*.5))*FVector::Dist(Aim,LastView)*(.14+.10*Focus)*Progress;
 // A reflex above the face needs headroom until the hand settles.
 // Adjust the optical target after the sweep. Never displace the camera
 // or change the reach of a simulated arm to keep the fingers in shot.
 double Raised7=0.;
 if(G.NovaBody6&&!Nonlethal){
  const double Top7=FMath::Max(G.NativeBody->GetBoneLocation(Rig7.HandL).Z,
                               G.NativeBody->GetBoneLocation(Rig7.HandR).Z);
  Raised7=FMath::SmoothStep(11.,31.,Top7-Head.Z)*ApproachTime;
  Aim.Z+=10.*Raised7;
 }
 const auto Look=(Aim-LastView).Rotation();
 const auto AimQ=(Aim-Look.RotateVector({0.,Offset,0.})-LastView).Rotation().Quaternion();
 V.Location=FMath::Lerp(LastView,V.Location,Recovery);
 const double LookTime6=G.NovaBody6&&Nonlethal?FMath::SmoothStep(.0,.28,double(Age)):ApproachTime;
 V.Rotation=FQuat::Slerp(FQuat::Slerp(StartLook,AimQ,LookTime6),V.Rotation.Quaternion(),Recovery).Rotator();
 V.Rotation.Roll=0.;
 V.FOV=float(FMath::Lerp(Fov+8.*Raised7,double(V.FOV),Recovery));
 // Keep the gameplay aspect constraint during the push and recovery.
 V.AspectRatioAxisConstraint.Reset();
 if(G.NovaBody6){
  // A short collision slide can rotate the target direction much faster
  // than the surrounding orbit. Settle the optical axis independently
  // of travel, retaining the head framing guard as the final constraint.
  if(!Nonlethal&&Age<1.5f&&Step>0.){
   const auto Wanted7=V.Rotation.Quaternion();
   const double Angle7=LastLook7.AngularDistance(Wanted7);
   const double Budget7=FMath::DegreesToRadians(279.)*Step;
   if(Angle7>Budget7){
    V.Rotation=FQuat::Slerp(LastLook7,Wanted7,Budget7/Angle7).Rotator();
    V.Rotation.Roll=0.;
   }
  }
  NovaFinale7::KeepHeadInShot(G,V);
  LastLook7=V.Rotation.Quaternion();
 }
 G.Eye=V.Location;
 G.ImpactVisible=0;
 for(FVector P:{Head,Palm,Chest}){
  const FVector Local=V.Rotation.UnrotateVector(P-V.Location);
  const double Radius=Local.X*FMath::Tan(FMath::DegreesToRadians(.5*V.FOV));
  if(Local.X>8.&&FMath::Abs(Local.Y)<Radius&&FMath::Abs(Local.Z)<.5625*Radius&&
     !G.GetWorld()->LineTraceSingleByObjectType(H,V.Location,P,Mask,Skip))++G.ImpactVisible;
 }
}

#if UE_BUILD_DEVELOPMENT
FString FFinale5::BearingEvidence(int32 Sample,uint64 EngineFrame) const
{
 FString Rows;
 if(!Sample)Rows=TEXT("frame,engine,index,x,y,z,hx,hy,hz,qx,qy,qz,qw\n");
 int Index=0;
 for(const auto& Chip:Corners){
  ++Index;
  auto* C=Chip.Mesh.Get();
  if(!C||!C->IsVisible()||!C->GetStaticMesh())continue;
  const auto& Pose7=C->GetComponentTransform();
  const auto Bounds=C->GetStaticMesh()->GetBounds();
  const FVector Center=Pose7.TransformPosition(Bounds.Origin);
  const FVector Ext=Pose7.GetScale3D().GetAbs()*Bounds.BoxExtent;
  const FQuat Q=Pose7.GetRotation();
  Rows+=FString::Printf(TEXT("%d,%llu,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f\n"),
    Sample,(unsigned long long)EngineFrame,Index,Center.X,Center.Y,Center.Z,Ext.X,Ext.Y,Ext.Z,Q.X,Q.Y,Q.Z,Q.W);
 }
 return Rows;
}
#endif

void FFinale5::Reset(AZeroRunner& G)
{
 RestoreFace7(G);
 if(G.NovaBody6)NovaFinale7::HairGround(G,false);
 if(auto* PA=Motor.Get()){
  PA->SetComponentTickEnabled(false);
  PA->SetSkeletalMeshComponent(nullptr);
  PA->DestroyComponent();
 }
 ReleaseDriver(G);
 SetDuck(G,false);
 for(auto& A:Supports)if(A.IsValid())A->Destroy();
 if(G.NativeBody&&Active)G.NativeBody->SetBoundsScale(1.42f);
 *this=FFinale5{};
}
