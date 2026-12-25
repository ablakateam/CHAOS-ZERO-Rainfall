#include "CmcSource5.h"
#include "Edge13.h"
#include "Body12.h"
#include "Zero.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "BoneControllers/AnimNode_FootPlacement.h"
#include "BoneControllers/AnimNode_LegIK.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "NovaContact7.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/PackageName.h"
#if UE_BUILD_DEVELOPMENT
#include "Animation/BlendProfile.h"
#include "PoseSearch/AnimNode_MotionMatching.h"
#endif

namespace NovaContact7
{
#if UE_BUILD_DEVELOPMENT
// Read the two actual mesh bindings before the sample mesh is released.
// The AnimationRuntime translation policy lives on the skeleton asset.
static void ReadBind(const USkeletalMesh& Sample,const USkeletalMesh& Body)
{
 const auto* A=Sample.GetSkeleton();
 const auto* B=Body.GetSkeleton();
 if(!A||!B)return;
 UE_LOG(LogTemp,Display,TEXT("WO7 bind %s -> %s use_source_modes=%d"),
        *A->GetName(),*B->GetName(),int(B->GetUseRetargetModesFromCompatibleSkeleton()));
 for(const auto* Key:{TEXT("root"),TEXT("pelvis"),TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("ball_l"),
     TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("ball_r"),TEXT("ik_foot_root"),TEXT("ik_foot_l"),TEXT("ik_foot_r")}){
  const FName Name(Key);
  const auto& RA=Sample.GetRefSkeleton();
  const auto& RB=Body.GetRefSkeleton();
  const int32 IA=RA.FindBoneIndex(Name),IB=RB.FindBoneIndex(Name);
  const int32 SA=A->GetReferenceSkeleton().FindBoneIndex(Name),SB=B->GetReferenceSkeleton().FindBoneIndex(Name);
  if(IA==INDEX_NONE||IB==INDEX_NONE||SA==INDEX_NONE||SB==INDEX_NONE)continue;
  const auto TA=FAnimationRuntime::GetComponentSpaceTransformRefPose(RA,IA);
  const auto TB=FAnimationRuntime::GetComponentSpaceTransformRefPose(RB,IB);
  UE_LOG(LogTemp,Display,TEXT("WO7 bind %s modes=%d/%d src=%s dst=%s local_length=%.4f/%.4f angle=%.3f"),
   Key,int(A->GetBoneTranslationRetargetingMode(SA)),int(B->GetBoneTranslationRetargetingMode(SB)),
   *TA.GetTranslation().ToString(),*TB.GetTranslation().ToString(),
   RA.GetRefBonePose()[IA].GetTranslation().Size(),RB.GetRefBonePose()[IB].GetTranslation().Size(),
   FMath::RadiansToDegrees(TA.GetRotation().AngularDistance(TB.GetRotation())));
 }
}

// GAS reads Get_MMBlendTime through a worker-thread property binding.
// Keep the binding and its jump/landing rules. The profile has no pin.
static bool FasterLegs(UAnimInstance& Graph,FAnimNode_MotionMatching& Node)
{
 const auto* Field=FindFProperty<FObjectPropertyBase>(FAnimNode_MotionMatching::StaticStruct(),TEXT("BlendProfile"));
 const auto* Standard=Field?Cast<UBlendProfile>(Field->GetObjectPropertyValue_InContainer(&Node)):nullptr;
 if(Standard&&Standard->GetOuter()==&Graph&&Standard->HasAnyFlags(RF_Transient))
  return Standard->GetBoneBlendScale(FName(TEXT("foot_r")))==3.75f&&
         Standard->GetBoneBlendScale(FName(TEXT("pelvis")))==2.5f;
 if(!Standard||Standard->GetMode()!=EBlendProfileMode::WeightFactor||
    Standard->GetFName()!=TEXT("FastFeet+Root_Weight")||!Standard->GetSkeleton())return false;
 const auto& Ref=Standard->GetSkeleton()->GetReferenceSkeleton();
 for(const auto* Key:{TEXT("pelvis"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("ik_foot_root"),
                      TEXT("ik_foot_l"),TEXT("ik_foot_r"),TEXT("foot_l"),TEXT("foot_r")})
  if(Ref.FindBoneIndex(FName(Key))==INDEX_NONE)return false;
 // This copy belongs only to this instance. At a half-second transition
 // the new feet blend in four frames and the pelvis in six (at 30 fps).
 auto* Local=DuplicateObject<UBlendProfile>(Standard,&Graph);
 if(!Local||Local==Standard)return false;
 Local->SetFlags(RF_Transient);
 Local->ClearFlags(RF_Public|RF_Standalone);
 Local->SetSkeleton(Standard->GetSkeleton());
 for(const auto* Key:{TEXT("thigh_l"),TEXT("thigh_r"),TEXT("ik_foot_root")})
  Local->SetBoneBlendScale(FName(Key),3.75f,true,true);
 Local->SetBoneBlendScale(FName(TEXT("pelvis")),2.5f,false,true);
 if(Local->GetBoneBlendScale(FName(TEXT("foot_l")))!=3.75f||
    Local->GetBoneBlendScale(FName(TEXT("ik_foot_r")))!=3.75f||
    Standard->GetBoneBlendScale(FName(TEXT("foot_l")))!=1.5f)return false;
 Field->SetObjectPropertyValue_InContainer(&Node,Local);
 UE_LOG(LogTemp,Display,TEXT("WO7 fast blend source=%s instance=%s pelvis=2.5 legs=3.75"),
        *Standard->GetPathName(),*Local->GetPathName());
 return Field->GetObjectPropertyValue_InContainer(&Node)==Local;
}
#endif

// The fit-specific post graph takes over placement. Run a single lock
// pass, never both. Keep the stock settings in comparison captures.
static bool Configure(UAnimInstance& Graph,bool Bare)
{
 const auto* Interface=IAnimClassInterface::GetFromClass(Graph.GetClass());
 if(!Interface)return false;
 bool KeepDefaults=Bare;
#if UE_BUILD_DEVELOPMENT
 KeepDefaults|=FParse::Param(FCommandLine::Get(),TEXT("ZeroStock7"));
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroFastBlend7"))){
  if(KeepDefaults)return false;
  int32 Count=0;
  for(const auto* Prop:Interface->GetAnimNodeProperties()){
   if(Prop->Struct!=FAnimNode_MotionMatching::StaticStruct())continue;
   if(!FasterLegs(Graph,*Prop->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(&Graph)))return false;
   ++Count;
  }
  if(Count!=1)return false;
 }
#endif
 int32 Feet=0,Solvers=0;
 for(const auto* Prop:Interface->GetAnimNodeProperties()){
  if(Prop->Struct==FAnimNode_FootPlacement::StaticStruct()){
   auto* Plant=Prop->ContainerPtrToValuePtr<FAnimNode_FootPlacement>(&Graph);
   if(!KeepDefaults){
    Plant->AlphaInputType=EAnimAlphaInputType::Float;
    Plant->Alpha=0.f;
    Plant->AlphaScaleBias.Scale=0.f;
    Plant->AlphaScaleBias.Bias=0.f;
   }
   UE_LOG(LogTemp,Display,TEXT("WO7 standard plant stock=%d speed_mode=%d trace=%d penetration=%.3f"),
          int(KeepDefaults),int(Plant->PlantSpeedMode),int(Plant->TraceSettings.bEnabled),
          Plant->TraceSettings.MaxGroundPenetration);
   for(const auto& Leg:Plant->LegDefinitions)
    UE_LOG(LogTemp,Display,TEXT("WO7 standard plant %s speed=%s disable=%s unlock=%s"),
           *Leg.FKFootBone.BoneName.ToString(),*Leg.SpeedCurveName.ToString(),
           *Leg.DisableLegCurveName.ToString(),*Leg.DisableLockCurveName.ToString());
   Feet+=Plant->LegDefinitions.Num();
  }else if(Prop->Struct==FAnimNode_LegIK::StaticStruct()){
   const auto* Solver=Prop->ContainerPtrToValuePtr<FAnimNode_LegIK>(&Graph);
   for(const auto& Leg:Solver->LegsDefinition)
    UE_LOG(LogTemp,Display,TEXT("WO7 standard solver %s target=%s forward=%d hinge=%d limit=%d twist=%d"),
     *Leg.FKFootBone.BoneName.ToString(),*Leg.IKFootBone.BoneName.ToString(),int(Leg.FootBoneForwardAxis.GetValue()),
     int(Leg.HingeRotationAxis.GetValue()),int(Leg.bEnableRotationLimit),int(Leg.bEnableKneeTwistCorrection));
   Solvers+=Solver->LegsDefinition.Num();
  }
 }
 return Feet>=2&&Solvers>=2;
}

static bool Validate(const USkeletalMesh& Body)
{
 const auto* Physics=Body.GetPhysicsAsset();
 if(!Physics||Physics->GetPathName()!=TEXT("/Game/MetaHuman6/Nova6A/Body/PHYS_Nova6A.PHYS_Nova6A"))return false;
 int32 Shapes=0,Tests=0;
 TSet<FName> Bones;
 bool Valid=true;
 for(const auto& Setup:Physics->SkeletalBodySetups){
  if(!Setup){Valid=false;continue;}
  const auto Bone=Setup->BoneName;
  const bool Exists=Body.GetRefSkeleton().FindBoneIndex(Bone)!=INDEX_NONE;
  const auto& Geometry=Setup->AggGeom;
  const int32 Count=Geometry.GetElementCount();
  int32 Samples=0;
  ForEach(*Setup,[&](const FKSphylElem& Cap){
   Valid&=!Cap.Center.ContainsNaN()&&!Cap.Rotation.ContainsNaN()&&Cap.Radius>0.f&&Cap.Length>=0.f;
   ++Samples;
  });
  UE_LOG(LogTemp,Display,TEXT("WO7 shape bone=%s mapped=%d capsules=%d boxes=%d spheres=%d total=%d probes=%d"),
      *Bone.ToString(),int(Exists),Geometry.SphylElems.Num(),Geometry.BoxElems.Num(),Geometry.SphereElems.Num(),Count,Samples);
  Valid&=Exists&&!Bones.Contains(Bone)&&Count>0&&Samples>=Count&&
         Count==Geometry.SphylElems.Num()+Geometry.BoxElems.Num()+Geometry.SphereElems.Num();
  Bones.Add(Bone);
  Shapes+=Count;
  Tests+=Samples;
 }
 for(const auto* Name:{TEXT("head"),TEXT("pelvis"),TEXT("spine_04"),TEXT("upperarm_l"),TEXT("upperarm_r"),
                       TEXT("lowerarm_l"),TEXT("lowerarm_r"),TEXT("hand_l"),TEXT("hand_r"),TEXT("thigh_l"),TEXT("thigh_r"),
                       TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r")}){
  if(!Bones.Contains(FName(Name))){
   UE_LOG(LogTemp,Error,TEXT("WO7 missing physics bone %s"),Name);
   Valid=false;
  }
 }
 Valid&=Physics->ConstraintSetup.Num()>0;
 UE_LOG(LogTemp,Display,TEXT("WO7 PA %s bodies=%d constraints=%d shapes=%d probes=%d valid=%d"),
        *Physics->GetPathName(),Bones.Num(),Physics->ConstraintSetup.Num(),Shapes,Tests,int(Valid));
 return Valid;
}
}

bool ACmcSource5::Enabled()
{
 return FPackageName::DoesPackageExist(TEXT("/Game/Zero/GAS5/DA_CMCSource5"));
}

bool ACmcSource5::ConfigureFeet8(UAnimInstance& Graph) {return NovaContact7::Configure(Graph,false);}

void ACmcSource5::ResetShowcase7(USkeletalMeshComponent& Body,bool Entering)
{
 // Offset Root Bone otherwise preserves the old world heading through
 // the menu cut. Initialize from the new component frame on both cuts.
 bool Bare=false;
#if UE_BUILD_DEVELOPMENT
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroNoNative7")))return;
 Bare=FParse::Param(FCommandLine::Get(),TEXT("ZeroBare7"));
#endif
 Body.InitAnim(true);
 auto* Graph=Body.GetAnimInstance();
 if(!Graph||!NovaContact7::Configure(*Graph,Bare)||(!Bare&&!Body.GetPostProcessInstance())){
  UE_LOG(LogTemp,Error,TEXT("WO7 missing animation after showcase reset"));
  return;
 }
 UE_LOG(LogTemp,Display,TEXT("WO7 showcase entering=%d mesh_yaw=%.2f main=%s post=%s"),
        int(Entering),Body.GetComponentRotation().Yaw,*GetNameSafe(Graph),
        *GetNameSafe(Body.GetPostProcessInstance()));
}

bool AZeroRunner::StartSource5()
{
 if(!ACmcSource5::Enabled())return false;
 auto* Bundle=LoadObject<ULiveDependencies5>(nullptr,TEXT("/Game/Zero/GAS5/DA_CMCSource5.DA_CMCSource5"));
 UClass* Original=Bundle?Bundle->Driver.Get():nullptr;
 if(!Original)return false;
 auto* World=GetWorld();
 FActorSpawnParameters Params;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 Params.ObjectFlags|=RF_Transient;
 auto* Driver=World->SpawnActor<ACharacter>(Original,GetActorTransform(),Params);
 if(!Driver)return false;
 Source5=Driver;
 SourceController5=World->SpawnActor<ACmcSource5>(ACmcSource5::StaticClass(),GetActorTransform(),Params);
 if(!SourceController5)return false;
 SourceController5->Possess(Driver);
 if(Driver->GetController()!=SourceController5)return false;
 // The sample's PreCMC input is an ActorComponent. The default deadline
 // there would demote the whole dependent chain into DuringPhysics.
 for(UActorComponent* Pre5:Driver->GetComponents()){
  if(Pre5&&Pre5->GetClass()->GetFName()==TEXT("AC_PreCMCTick_C")){
   auto& Tick5=Pre5->PrimaryComponentTick;
   UE_LOG(LogTemp,Display,TEXT("Nova5 PreCMC %s %d/%d to PrePhysics"),
          *Pre5->GetName(),int(Tick5.TickGroup),int(Tick5.EndTickGroup));
   Tick5.TickGroup=TG_PrePhysics;
   Tick5.EndTickGroup=TG_PrePhysics;
  }
 }
 // The sample pawn owns the visible MetaHuman. The player proxy routes
 // controller input and camera events but never evaluates a second pose.
 Driver->SetOwner(this);
 Driver->SetActorHiddenInGame(false);
 Driver->SetCanBeDamaged(false);
 auto* SourceMesh=Driver->GetMesh();
 auto* Movement=Driver->GetCharacterMovement();
 auto* Capsule=Driver->GetCapsuleComponent();
 if(!SourceMesh||!Movement||!Capsule||!SourceMesh->GetSkeletalMeshAsset()||!SourceMesh->GetAnimInstance())return false;
 if(SourceMesh->GetAnimInstance()->GetClass()->GetName()!=TEXT("SandboxCharacter_CMC_ABP_C")){
  UE_LOG(LogTemp,Error,TEXT("Unexpected GAS source graph %s"),*SourceMesh->GetAnimInstance()->GetClass()->GetPathName());
  return false;
 }
 // Retain the sample ABP's original owning pawn, movement history and
 // capsule. Swap the mesh before the first tick, then rebind the instance.
 auto* MainClass=SourceMesh->GetAnimInstance()->GetClass();
 CmcBind7=SourceMesh->GetRelativeTransform();
 auto* Body7=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/MetaHuman6/Native7/SKM_Nova7.SKM_Nova7"));
 if(!Body7||!NovaContact7::Validate(*Body7)){
  UE_LOG(LogTemp,Error,TEXT("WO7 body or collision asset unavailable. Body %s, PA %s"),
    *GetPathNameSafe(Body7),*GetPathNameSafe(Body7?Body7->GetPhysicsAsset():nullptr));
  return false;
 }
 for(const FName Helper:{FName(TEXT("ik_foot_root")),FName(TEXT("ik_foot_l")),FName(TEXT("ik_foot_r")),
     FName(TEXT("ik_hand_root")),FName(TEXT("ik_hand_l")),FName(TEXT("ik_hand_r")),FName(TEXT("ik_hand_gun"))})
  if(Body7->GetRefSkeleton().FindBoneIndex(Helper)==INDEX_NONE){
   UE_LOG(LogTemp,Error,TEXT("WO7 missing IK helper %s"),*Helper.ToString());
   return false;
  }
 TInlineComponentArray<USkeletalMeshComponent*> OriginalParts(Driver);
 for(auto* Part:OriginalParts){
  if(Part==SourceMesh)continue;
  Part->SetLeaderPoseComponent(nullptr);
  Part->SetAnimInstanceClass(nullptr);
  Part->SetSkeletalMesh(nullptr);
  Part->SetComponentTickEnabled(false);
  Part->SetVisibility(false,false);
 }
 bool IdleOnly=false,Bare=false;
#if UE_BUILD_DEVELOPMENT
 IdleOnly=FParse::Param(FCommandLine::Get(),TEXT("ZeroNoNative7"));
 Bare=FParse::Param(FCommandLine::Get(),TEXT("ZeroBare7"));
 NovaContact7::ReadBind(*SourceMesh->GetSkeletalMeshAsset(),*Body7);
#endif
 SourceMesh->SetAnimInstanceClass(nullptr);
 SourceMesh->EmptyOverrideMaterials();
 FBody12::Refit(*Body7);
 SourceMesh->SetSkeletalMesh(Body7);
 if(SourceMesh->GetPhysicsAsset()!=Body7->GetPhysicsAsset())
  SourceMesh->SetPhysicsAsset(Body7->GetPhysicsAsset());
 if(SourceMesh->GetPhysicsAsset()!=Body7->GetPhysicsAsset())return false;
 SourceMesh->SetDisablePostProcessBlueprint(false);
 if(IdleOnly){
  auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop.M_Neutral_Stand_Idle_Loop"));
  if(!Idle)return false;
  SourceMesh->PlayAnimation(Idle,true);
  UE_LOG(LogTemp,Warning,TEXT("WO7 isolated idle diagnostic. No CMC animation on Nova."));
 }else{
  FString OverlayName=TEXT("ABP_Nova7Rise");
#if UE_BUILD_DEVELOPMENT
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroContact7")))OverlayName=TEXT("ABP_Nova7Contact");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroStable7")))OverlayName=TEXT("ABP_Nova7Stable");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroRecover7")))OverlayName=TEXT("ABP_Nova7Recover");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroStride7")))OverlayName=TEXT("ABP_Nova7Stride");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroGait7")))OverlayName=TEXT("ABP_Nova7Gait");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroStock7")))OverlayName=TEXT("ABP_Nova7Post");
#endif
  const FString OverlayPath=TEXT("/Game/MetaHuman6/Native7/")+OverlayName;
  if(!Bare){
   if(!FPackageName::DoesPackageExist(OverlayPath)){
    UE_LOG(LogTemp,Error,TEXT("WO7 missing authored post graph %s"),*OverlayPath);
    return false;
   }
   auto* Overlay=LoadClass<UAnimInstance>(nullptr,*(OverlayPath+TEXT(".")+OverlayName+TEXT("_C")));
   if(!Overlay)return false;
   SourceMesh->SetOverridePostProcessAnimBP(Overlay,false);
  }
  SourceMesh->SetAnimInstanceClass(MainClass);
  if(!SourceMesh->GetAnimInstance()||SourceMesh->GetAnimInstance()->GetClass()!=MainClass){
   UE_LOG(LogTemp,Error,TEXT("WO7 CMC graph expected %s, got %s"),*GetNameSafe(MainClass),*GetNameSafe(SourceMesh->GetAnimInstance()));
   return false;
  }
  if(!NovaContact7::Configure(*SourceMesh->GetAnimInstance(),Bare)){
   UE_LOG(LogTemp,Error,TEXT("WO7 missing standard Foot Placement or Leg IK in CMC"));
   return false;
  }
  if(!Bare&&(SourceMesh->GetDisablePostProcessBlueprint()||!SourceMesh->GetPostProcessInstance()||
     SourceMesh->GetPostProcessInstance()->GetClass()->GetName()!=OverlayName+TEXT("_C"))){
   UE_LOG(LogTemp,Error,TEXT("WO7 failed to bind action layer, got %s"),*GetNameSafe(SourceMesh->GetPostProcessInstance()));
   return false;
  }
 }
 if(SourceMesh->GetSkeletalMeshAsset()!=Body7||!SourceMesh->GetAnimInstance())return false;
 SourceMesh->SetVisibility(true,false);
 SourceMesh->SetHiddenInGame(false,false);
 SourceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 SourceMesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 SourceMesh->bEnableUpdateRateOptimizations=false;
 SourceMesh->SetComponentTickEnabled(true);
 // Traces that already skip the player's proxy must also pass through its
 // driver. Keep all physical surfaces blocking the actual moving capsule.
 Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
 Capsule->IgnoreActorWhenMoving(this,true);
 GetCapsuleComponent()->IgnoreActorWhenMoving(Driver,true);
 GetCharacterMovement()->SetComponentTickEnabled(false);
 GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 PrimaryActorTick.AddPrerequisite(Movement,Movement->PrimaryComponentTick);
 SourceMesh->AddTickPrerequisiteComponent(Movement);
 // Publish the new reset position before evaluating source floor contacts.
 SourceMesh->AddTickPrerequisiteActor(this);
 UE_LOG(LogTemp,Display,TEXT("WO7 native body %s main %s post %s idle=%d bare=%d"),
        *GetPathNameSafe(Body7),*GetNameSafe(SourceMesh->GetAnimInstance()),*GetNameSafe(SourceMesh->GetPostProcessInstance()),int(IdleOnly),int(Bare));
 UE_LOG(LogTemp,Display,TEXT("WO5 live source %s %s root-to-feet %.2f"),
        *Driver->GetName(),*SourceMesh->GetAnimInstance()->GetClass()->GetPathName(),Capsule->GetScaledCapsuleHalfHeight());
 return true;
}

void AZeroRunner::ResetSource5()
{
 if(!Source5)return;
 auto* M=Source5->GetCharacterMovement();
 M->StopMovementImmediately();
 const double Difference=Source5->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 Source5->SetActorLocationAndRotation(GetActorLocation()+FVector::UpVector*Difference,GetActorRotation(),
                                      false,nullptr,ETeleportType::TeleportPhysics);
 M->SetMovementMode(Screen==EScreen::Run?MOVE_Walking:MOVE_None);
 if(Screen==EScreen::Run)M->FindFloor(Source5->GetActorLocation(),M->CurrentFloor,false);
 SourceController5->SetControlRotation(GetActorRotation());
}

void AZeroRunner::FollowSource5()
{
 if(!Source5||Screen!=EScreen::Run||Crushed)return;
 if(Edge13)Edge13->Tick(*this,GetWorld()->GetDeltaSeconds());
 auto* M=Source5->GetCharacterMovement();
 auto* Proxy=GetCharacterMovement();
 const double Difference=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-Source5->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 SetActorLocationAndRotation(Source5->GetActorLocation()+Difference*FVector::UpVector,Source5->GetActorRotation(),
                             false,nullptr,ETeleportType::TeleportPhysics);
 Proxy->Velocity=M->Velocity;
 Proxy->MovementMode=M->MovementMode;
 Proxy->CurrentFloor=M->CurrentFloor;
}

void AZeroRunner::AddMovementInput(FVector Direction,float Amount,bool Force)
{
 if(Source5)Source5->AddMovementInput(Direction,Amount,Force);
 else Super::AddMovementInput(Direction,Amount,Force);
}

void AZeroRunner::Jump()
{
 if(Source5)Source5->Jump();
 else Super::Jump();
}

void AZeroRunner::StopJumping()
{
 if(Source5)Source5->StopJumping();
 else Super::StopJumping();
}

void AZeroRunner::TraceSource5(const FString& Prefix)
{
#if UE_BUILD_DEVELOPMENT
 if(SourcePose5.IsEmpty())SourcePose5=TEXT("frame,engine,clock_s,bone,x,y,z,qx,qy,qz,qw,sx,sy,sz\n");
 const auto* SourceMesh=Source5->GetMesh();
 for(auto* Key:{TEXT("root"),TEXT("pelvis"),TEXT("neck_01"),TEXT("head"),TEXT("foot_l"),TEXT("foot_r"),TEXT("ball_l"),TEXT("ball_r")}){
  const FTransform World=SourceMesh->GetSocketTransform(Key);
  const auto X=World.GetLocation(),S=World.GetScale3D();
  const auto Q=World.GetRotation();
  SourcePose5+=Prefix+FString::Printf(TEXT("%s,%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f,%.7f,%.7f,%.7f\n"),
    Key,X.X,X.Y,X.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
 }
#endif
}
