#include "Perspective36.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void CourierView::SyncView(AZeroRunner& Runner,bool Immersive)
{
 auto* Skin=Runner.NovaBody6.Get();
 if(!Skin||Runner.Wear.Num()<19||Skin->IsFirstPersonRelevant()==Immersive)return;
 const auto Layer=Immersive?EFirstPersonPrimitiveType::FirstPerson:EFirstPersonPrimitiveType::None;
 Skin->SetFirstPersonPrimitiveType(Layer);
 if(Runner.NovaOutfit6)Runner.NovaOutfit6->SetFirstPersonPrimitiveType(Layer);
 if(auto* Head=Runner.NovaHead6.Get()){
  Head->SetVisibility(!Immersive,true);
  Head->SetComponentTickEnabled(!Immersive);
 }
 auto ApplyLayer=[Layer](AActor* Piece){
  if(Piece)if(auto* Surface=Cast<UPrimitiveComponent>(Piece->GetRootComponent()))Surface->SetFirstPersonPrimitiveType(Layer);
 };
 for(int Slot:{3,4,5,6,17,18})ApplyLayer(Runner.Wear[Slot].Get());
 for(const auto& Strip:Runner.GlowStrips)ApplyLayer(Strip.Get());
 for(const auto& Bind:Runner.NockLines7)if(Bind.IsValid())Bind->SetFirstPersonPrimitiveType(Layer);

 if(Runner.PC&&Runner.PC->PlayerCameraManager)Runner.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

FKey AZeroRunner::PerspectiveKey() const
{
 static const FKey Choices[]={EKeys::V,EKeys::B,EKeys::G,EKeys::X,EKeys::Z};
 return Choices[FMath::Clamp(ViewKey,0,int(UE_ARRAY_COUNT(Choices))-1)];
}

bool AZeroRunner::InFirst() const
{
 return FirstPerson&&RaiseView41<=0.&&!InShowcase()&&!Crushed&&Screen!=EScreen::Results&&
        !Inspect&&Chase<.001f&&!ReviewImpact&&!GripReview&&!DuelLens8();
}

void AZeroRunner::ToggleView()
{
 if(Screen!=EScreen::Run)return;
 FirstPerson=!FirstPerson;
 // Begin the gesture immediately. The eye lens cuts once the raised
 // fingers enter its frustum. Do not interpolate the lens through the head.
 RaiseView41=FirstPerson&&ArmHistory41?.076:0.;
 Obstruction36=BoomLength36=0;
 if(!FirstPerson)Look.Pitch=FMath::Clamp(Look.Pitch,-59.,71.);
 // Cut across the body. Interpolating through the hood exposes its lining
 // and also carries ghost images into the next view on temporal AA.
 if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 Sound("Navigate",{},.28f,4,FirstPerson?1.09f:.95f);
}

float AZeroRunner::ShoulderLength6(float Dt,const FVector& Pivot,const FVector& Desired,float Clear)
{
 // AimAt also evaluates zero-time views. A seek, camera cut or teleport
 // cannot supply a velocity sample for the following real frame.
 const bool Cut=Dt<.001f||Dt>.10f||Inspect||Crushed||Chase>.001f||BoomLength36<=0;
 const bool HaveSample=!LastDesired6.IsZero();
 const FVector PivotStep=Pivot-LastPivot6,LensStep=Desired-LastDesired6;
 LastPivot6=Pivot;
 LastDesired6=Cut?FVector::ZeroVector:Desired;
 if(Cut)return Clear;
#if UE_BUILD_DEVELOPMENT
 const bool Previous6=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousCamera6"));
#else
 constexpr bool Previous6=false;
#endif
 float Target=Clear;
 if(!Previous6&&HaveSample&&Clear>86.f&&PivotStep.SizeSquared()<85.*85.&&LensStep.SizeSquared()<125.*125.&&
    (LensStep.SizeSquared()>.01||PivotStep.SizeSquared()>.01)){
  // Six thin sweeps span the next 200 ms of orbit and translation. Keep
  // probe spacing below the diameter of the lens, even on a quick pan.
  const FVector DP=(PivotStep/(double(Dt)*30.)).GetClampedToMaxSize(26.);
  const FVector DL=(LensStep/(double(Dt)*30.)).GetClampedToMaxSize(26.);
  const FCollisionQueryParams Query(NAME_None,false,this);
  const auto Probe=FCollisionShape::MakeSphere(14.f);
  for(int I=1;I<=6;++I){
   FHitResult Hit;
   if(!GetWorld()->SweepSingleByChannel(Hit,Pivot+DP*double(I),Desired+DL*double(I),
       FQuat::Identity,ECC_Camera,Probe,Query)||Hit.bStartPenetrating)continue;
   // Retain the existing close-wall slide. A future hit cannot push the
   // camera into Nova's hood or extend the actual arm through geometry.
   const float Near=FMath::Clamp(Hit.Distance,86.f,Clear);
   Target=FMath::Min(Target,FMath::Lerp(Near,Clear,FMath::SmoothStep(0.f,6.f,float(I))));
  }
 }
 float Distance=Previous6?FMath::FInterpTo(BoomLength36,Clear,Dt,14.f):
     FMath::Lerp(BoomLength36,Target,1.f-FMath::Exp(-(Target<BoomLength36?38.f:8.f)*Dt));
 Distance=FMath::Min(Distance,Clear);
#if UE_BUILD_DEVELOPMENT
 if(Capture&&Reel42=="Run"&&Frame>=160&&Frame<=260)
  UE_LOG(LogTemp,Display,TEXT("Shoulder6 frame=%d clear=%.3f target=%.3f actual=%.3f control=%d"),
         int32(Frame),double(Clear),double(Target),double(Distance),int32(Previous6));
#endif
 return Distance;
}

void AZeroRunner::FirstCamera(float Dt,FMinimalViewInfo& V)
{
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.Rotation=Look;
 V.FOV=FirstFov-12.f*Shoulder;
 V.PerspectiveNearClipPlane=2.5f;
 ChaseArm=FVector::ZeroVector;ChaseView=0;ChaseVisibility=0;
 const FVector Root=GetActorLocation()+FVector(0.,0.,47.);
 const FCollisionQueryParams Skip(NAME_None,false,this);
 FHitResult Contact;
 Eye=CourierView::Lens(*this);
 Eye.Z+=.48*Shake*sin(Clock*48.);
 if(GetWorld()->SweepSingleByChannel(Contact,Root,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(8.f),Skip))
  Eye=Contact.bStartPenetrating?Root:Contact.Location;
 // Compress only the rendered layer when an obstacle enters arm's reach.
 // Grip locations, traces and physical debris remain in world space.
 float Tuck=0;
 if(GetWorld()->SweepSingleByChannel(Contact,Eye,Eye+Look.Vector()*103.,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(16.f),Skip))
  Tuck=1.f-FMath::SmoothStep(0.f,1.f,Contact.Time);
 // Keep depth clearance immediate. Smooth only the arm animation, including
 // on fast turns across wall edges. A duplicate zero-delta view cannot snap it.
 if(Dt>0)Obstruction36=FMath::Lerp(Obstruction36,Tuck,1.f-FMath::Exp(-(Tuck>Obstruction36?18.f:11.f)*Dt));
 V.bUseFirstPersonParameters=true;
 // UE scales around the eye to prevent wall clipping. Angular size comes
 // from the same wrist targets as the world pose and the per-tool lens.
 static constexpr float Depth[]={.88f,.64f,.68f,.72f};
 static constexpr float LensFov[]={84.f,98.f,99.f,119.f};
 const int Index=FMath::Clamp(Swap>.58f?StowedTool:Tool,0,3);
 V.FirstPersonScale=FMath::Lerp(Depth[Index],.17f,FMath::Max(Tuck,Obstruction36));
 // Retain the world camera and input FOV. On the isolated foreground
 // projection leave room for the upper silhouette and the near glove.
 static constexpr float MetaLens[]={91.f,106.f,104.f,112.f};
 V.FirstPersonFOV=NovaBody6?MetaLens[Index]:LensFov[Index];
}
