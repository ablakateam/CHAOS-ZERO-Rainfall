#include "Zero.h"
#include "City37.h"
#include "AnimationRuntime.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NovaTread.h"
#include "SoleProbe7.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

// Reuse the engine friction and density. Only the surface tag changes.
// The dressing, drain grilles and wet film share one continuous collider.
UPhysicalMaterial* AZeroRunner::Material42(int Index)
{
 if(Surfaces42.IsEmpty()){
  Surfaces42.SetNum(10);
  for(int i=1;i<=9;++i){
   auto* Material=NewObject<UPhysicalMaterial>(this,NAME_None,RF_Transient,GEngine->DefaultPhysMaterial.Get());
   Material->SurfaceType=static_cast<EPhysicalSurface>(i);
   Surfaces42[i]=Material;
  }
 }
 return Surfaces42.IsValidIndex(Index)?Surfaces42[Index].Get():nullptr;
}

int AZeroRunner::Surface42(FVector Point,double Ground,const FHitResult& Hit)
{
 // The foot ray sees the deepest tread vertex. The rest of the boot may
 // cross loose stone fragments under the toe even on an asphalt collider.
 if(!TreadBatches5.IsEmpty()){
  const FVector Sole(Point.X,Point.Y,Ground+1.);
  for(const auto& Ref5:TreadBatches5){
   auto* Batch=Ref5.Get();
   if(!Batch||!Batch->ComponentHasTag(TEXT("Rubble"))||!Batch->GetStaticMesh()||!Batch->IsVisible())continue;
   for(int Instance:Batch->GetInstancesOverlappingSphere(Sole,14.f,true)){
    FTransform T;
    if(!Batch->GetInstanceTransform(Instance,T,true))continue;
    const auto Bounds=Batch->GetStaticMesh()->GetBounds().TransformBy(T);
    if(Bounds.BoxExtent.Z<=12.&&Bounds.Origin.Z<Ground+9.&&Bounds.Origin.Z>=Ground-1.&&
       Bounds.GetBox().ComputeSquaredDistanceToPoint(Sole)<81.)return int(SurfaceType2);
   }
  }
 }
 auto* Material=Hit.PhysMaterial.Get();
 if(Hit.GetComponent()&&Hit.GetComponent()->ComponentHasTag(TEXT("Rubble")))Material=Material42(2);
 else if(Ground<=.5){
  // Same 74 x 16 cm drain at 3 m centres as the street mesh.
  const double X=300.*FMath::RoundToDouble(Point.X/300.);
  const bool Grate=FMath::Abs(X)>750&&X>=-5100&&X<5100&&FMath::Abs(Point.X-X)<=37&&FMath::Abs(FMath::Abs(Point.Y)-529.)<=8;
  const double Film=Life37?Life37->Film38(*this,Point,Ground):0.;
  Material=Material42(Grate?3:Film>=3.75?5:Film>=1.85?4:1);
 }
 return int(UPhysicalMaterial::DetermineSurfaceType(Material));
}

void AZeroRunner::Movement42(float D)
{
 const FVector P=GetActorLocation(),V=GetVelocity();
 const double Speed=V.Size2D();
 const bool Falling=GetCharacterMovement()->IsFalling();
 if(Falling){
  if(!Air42&&V.Z>0)Cue42("Jump","take_off",P,.9f);
  Fall42=FMath::Max(Fall42,float(-V.Z));Air42=true;
  Sole42[0]=Sole42[1]=false;
 }
 if(!Falling&&Velocity42.Size2D()>300&&(Speed<80||V.GetSafeNormal2D().Dot(Velocity42.GetSafeNormal2D())<=-.5))
  Cue42("Skid","pivot",P,.62f);
 if(Speed>410&&!Falling)Sprint42+=D;
 else if(Speed<270){
  if(Sprint42>3.5f)Cue42("Exhale","winded",P,.45f);
  Sprint42=0;
 }
 Velocity42=V;
 const float Angle=GetActorRotation().Yaw;
 if(Speed<35&&FMath::Abs(FRotator::NormalizeAxis(Angle-Yaw42))>75)Cue42("Jacket","turn",P,.24f);
 if(Speed>=35||FMath::Abs(FRotator::NormalizeAxis(Angle-Yaw42))>75)Yaw42=Angle;
 if(Charging&&!Charge42){
  Cue42("Charge_Rise","windup",Origin(),.7f);
  Cue42("Jacket","windup",P,.36f);
 }
 if(Charging&&Power>=.995f&&!Ready42){
  Ready42=true;Cue42("Charge_Ready","full_charge",Origin(),.75f);
  Hold42=Cue42("Charge_Hold_Loop","hold",Origin(),.45f,2,.1f);
 }
 if(auto* A=Hold42.Get())A->SetWorldLocation(Origin());
 if(!Charging&&Charge42){
  if(auto* A=Hold42.Get())A->FadeOut(.08f,0.f);
  Ready42=false;Hold42.Reset();
  if(!Shots.ContainsByPredicate([](const FShot& S){return !S.Side&&S.Windup>0;}))Cue42("Charge_Cancel","cancel",P,.62f);
 }
 Charge42=Charging;
 if(Focus42!=Zoom){Focus42=Zoom;Cue42(Zoom?"Focus_In":"Focus_Out","focus",{},.44f,4);}
 const bool Hazard=InDanger();
 if(Hazard&&!Danger42)Cue42("Danger","danger",{},1.f,4);
 Danger42=Hazard;
}

// Called after the visible rig's final bone transforms have been published.
// Use the exact bind-space vertices sampled by the support solver, never a
// capsule timer, root travel, or the hidden comparison pose.
void AZeroRunner::Feet42()
{
 if(Screen!=EScreen::Run||Crushed||!NativeBody||!PresentedBody()->IsVisible()||
    !NativeBody->GetSkeletalMeshAsset()||!GetCharacterMovement()->IsMovingOnGround())return;
 const auto& Ref=NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton();
 // Reversal of the visible wrists relative to travel, sampled after skinning.
 // Contact cadence is independent of the garment, especially after a turn.
 if(GetVelocity().Size2D()>410.&&!Charging){
  const FVector Separation=NovaBody6?NovaBody6->GetSocketLocation("hand_r")-NovaBody6->GetSocketLocation("hand_l"):
                                    NativeBody->GetSocketLocation("palm_r")-NativeBody->GetSocketLocation("palm_l");
  const double Swing=Separation.Dot(GetVelocity().GetSafeNormal2D());
  const double Delta=Swing-ArmSample42;
  if(ArmValid42&&Delta*ArmSpeed42<0.&&FMath::Abs(ArmSample42)>14.&&Clock-LastJacket42>.16f){
   Cue42("Jacket","arm_swing",GetActorLocation(),.22f);LastJacket42=Clock;
  }
  ArmSpeed42=ArmValid42?Delta:0.;
  ArmSample42=Swing;ArmValid42=true;
 }else ArmValid42=false;
 auto Plant=[&](int Side,FName Ankle,const auto& Tread){
  FVector P(0.,0.,1.e10);
  if(NovaBody6){
   if(!SoleProbe7::Lowest(NovaBody6.Get(),Side,P))return;
  }else{
  const int32 Index=Ref.FindBoneIndex(Ankle);
  if(Index<0)return;
  const FTransform Skin=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).Inverse()*NativeBody->GetBoneTransform(Index);
  for(auto& Vertex:Tread){
   const FVector Q=Skin.TransformPosition(FVector(Vertex[0],Vertex[1],Vertex[2]));
   if(Q.Z<P.Z)P=Q;
  }
  }
  FHitResult Hit;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(Feet42),false,this);Query.bReturnPhysicalMaterial=true;
  const bool Traced=GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,9),P-FVector(0,0,30),ECC_Visibility,Query);
  const double Ground=Traced?FMath::Max(PavingZ(P),Hit.ImpactPoint.Z):PavingZ(P);
  const double Gap=P.Z-Ground;
  if(Gap>1.6){Sole42[Side]=false;return;}
  if(Sole42[Side]||Gap>.75||Gap<-5.)return;
  Sole42[Side]=true;
  const FString Sync=Side?"foot_plant_r":"foot_plant_l";
  if(Air42){
   const bool Hard=Fall42>690;
   Cue42(Hard?"Hard_Land":"Land","landing",P,.92f);
   if(Hard)Cue42("Exhale","hard_landing",P,.47f);
   Air42=false;Fall42=0;
   Stride42[0]=Stride42[1]=Clock;
   return;
  }
  const double Speed=GetVelocity().Size2D();
  if(Speed<35||Clock-Stride42[Side]<.12f)return;
  Stride42[Side]=Clock;
  const int Type=Surface42(P,Ground,Hit);
  const FString Name=Type==SurfaceType2?"Rubble":Type==SurfaceType3?"Grate":Type==SurfaceType5?"Deep":
   Type==SurfaceType4?"Puddle":Speed>410?"Sprint":"Wet";
  Cue42(Name,Sync,P,.79f);
 };
 Plant(0,TEXT("ankle_l"),NovaTread::L);Plant(1,TEXT("ankle_r"),NovaTread::R);
}
