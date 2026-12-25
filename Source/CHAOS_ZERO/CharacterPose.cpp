#include "Zero.h"
#include "NovaPlay.h"
#include "NovaTitle.h"
#include "Perspective36.h"
#include "City37.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

#include "AnimationRuntime.h"
#if UE_BUILD_DEVELOPMENT
#include "Animation/AnimClassInterface.h"
#include "Animation/Skeleton.h"
#include "BoneControllers/AnimNode_FootPlacement.h"
#include "BoneControllers/AnimNode_StrideWarping.h"
#include "BoneControllers/AnimNode_TwoBoneIK.h"
#include "BoneControllers/AnimNode_LegIK.h"
#include "PoseSearch/AnimNode_MotionMatching.h"
#include "PoseSearch/PoseSearchDatabase.h"
#endif

namespace
{
constexpr const TCHAR* NovaMeshPath=TEXT("/Game/Zero/Kit/SK_Nova40.SK_Nova40");
}

bool AZeroRunner::HasNovaMesh() const
{
 const auto* Asset=PresentedBody()->GetSkinnedAsset();
 if(NovaActor6)return Asset&&NovaBody6&&NovaHead6&&NovaOutfit6&&
    Asset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/SKM_Nova7.SKM_Nova7")&&
    Source5&&Source5->GetMesh()==NovaBody6.Get()&&NativeBody==NovaBody6&&
    NovaHead6->GetSkinnedAsset()&&NovaHead6->GetSkinnedAsset()->GetPathName().StartsWith(TEXT("/Game/MetaHuman6/Nova6A/Face/"))&&
    NovaOutfit6->GetSkinnedAsset()&&NovaOutfit6->GetSkinnedAsset()->GetName()==TEXT("SK_NovaOutfit6")&&
    NovaOutfit6->LeaderPoseComponent.Get()==NovaBody6.Get()&&NovaBody6->GetAnimInstance()&&NovaHead6->GetPostProcessInstance();
 return Asset&&(Asset->GetPathName()==NovaMeshPath||Asset->GetPathName()==TEXT("/Game/Zero/B1/SK_NovaB1.SK_NovaB1")||Asset->GetPathName()==TEXT("/Game/Zero/B15/SK_NovaB1.SK_NovaB1"));
}

// Sample at exposure, after parallel animation has published its transforms.
// World transforms are independent of the Q solver's joints and item sockets.
void AZeroRunner::RecordNativePose()
{
#if UE_BUILD_DEVELOPMENT
 // Read only the published main graph. The previous trace depended on a
 // second AnimInstance and survived mesh resets by re-finding this node.
 if(auto* Anim=NativeBody->GetAnimInstance();Anim&&Source5&&Source5->GetMesh()==NativeBody.Get()){
  if(const auto* Interface=IAnimClassInterface::GetFromClass(Anim->GetClass())){
   // -1 distinguishes an absent node from an existing inactive node.
   float FootAlpha7=-1.f,LegAlpha7=-1.f;
   float PostFoot7=-1.f,PostLeg7=-1.f;
   float WarpAlpha7=-1.f,WarpScale7=-1.f,SupportRadius7=-1.f;
   double PoleL7=0.,PoleR7=0.;
   if(auto* Gait=NativeBody->GetPostProcessInstance()){
    if(const auto* PostClass=IAnimClassInterface::GetFromClass(Gait->GetClass())){
     for(const auto* P:PostClass->GetAnimNodeProperties()){
      if(P->Struct==FAnimNode_FootPlacement::StaticStruct()){
       const auto* Anchor7=P->ContainerPtrToValuePtr<FAnimNode_FootPlacement>(Gait);
       PostFoot7=Anchor7->ActualAlpha;
       SupportRadius7=Anchor7->PlantSettings.UnplantRadius;
      }else if(P->Struct==FAnimNode_StrideWarping::StaticStruct()){
       const auto* Step7=P->ContainerPtrToValuePtr<FAnimNode_StrideWarping>(Gait);
       WarpAlpha7=Step7->ActualAlpha;
       WarpScale7=Step7->StrideScale;
      }else if(P->Struct==FAnimNode_TwoBoneIK::StaticStruct()){
       const auto* Bend7=P->ContainerPtrToValuePtr<FAnimNode_TwoBoneIK>(Gait);
       // Skip recovery controls. Only the gait poles use the solved
       // ankle itself as effector and preserve its orientation.
       const FName End7=Bend7->IKBone.BoneName;
       if(Bend7->EffectorTarget.BoneReference.BoneName==End7){
        if(End7==TEXT("foot_l"))PoleL7=Bend7->JointTargetLocation.Z;
        if(End7==TEXT("foot_r"))PoleR7=Bend7->JointTargetLocation.Z;
       }
      }else if(P->Struct==FAnimNode_LegIK::StaticStruct())
       PostLeg7=P->ContainerPtrToValuePtr<FAnimNode_LegIK>(Gait)->ActualAlpha;
     }
    }
   }
   int32 SpeedMode7=-1;
   float PlantSpeed7[2]={-1.f,-1.f},Unlock7[2]={-1.f,-1.f},DisableLeg7[2]={-1.f,-1.f};
   for(const auto* Prop:Interface->GetAnimNodeProperties()){
    if(Prop->Struct==FAnimNode_FootPlacement::StaticStruct()){
     const auto* Plant=Prop->ContainerPtrToValuePtr<FAnimNode_FootPlacement>(Anim);
     FootAlpha7=FMath::Max(FootAlpha7,Plant->ActualAlpha);
     SpeedMode7=int32(Plant->PlantSpeedMode);
     for(const auto& Leg:Plant->LegDefinitions){
      const int32 S=Leg.FKFootBone.BoneName==TEXT("foot_l")?0:1;
      auto Curve=[Anim](FName Key){
       float V=0.f;
       return !Key.IsNone()&&Anim->GetCurveValue(Key,V)?V:-1.f;
      };
      PlantSpeed7[S]=Curve(Leg.SpeedCurveName);
      Unlock7[S]=Curve(Leg.DisableLockCurveName);
      DisableLeg7[S]=Curve(Leg.DisableLegCurveName);
     }
     if(NativeSupportTrace.IsEmpty()){
      UE_LOG(LogTemp,Display,TEXT("WO7 FootPlacement root=%s pelvis=%s legs=%d speed_mode=%d threshold=%.3f distance=%.3f trace=%d"),
        *Plant->IKFootRootBone.BoneName.ToString(),*Plant->PelvisBone.BoneName.ToString(),Plant->LegDefinitions.Num(),
        int(Plant->PlantSpeedMode),Plant->PlantSettings.SpeedThreshold,Plant->PlantSettings.DistanceToGround,int(Plant->TraceSettings.bEnabled));
      for(const auto& Leg:Plant->LegDefinitions)
       UE_LOG(LogTemp,Display,TEXT("WO7 plant fk=%s ik=%s ball=%s speed_curve=%s"),
         *Leg.FKFootBone.BoneName.ToString(),*Leg.IKFootBone.BoneName.ToString(),*Leg.BallBone.BoneName.ToString(),*Leg.SpeedCurveName.ToString());
     }
    }else if(Prop->Struct==FAnimNode_LegIK::StaticStruct()){
     const auto* IK=Prop->ContainerPtrToValuePtr<FAnimNode_LegIK>(Anim);
     LegAlpha7=FMath::Max(LegAlpha7,IK->ActualAlpha);
    }
   }
   for(const auto* Prop:Interface->GetAnimNodeProperties()){
    if(Prop->Struct!=FAnimNode_MotionMatching::StaticStruct())continue;
    auto* Match=Prop->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(Anim);
    const auto* Selected=Match->GetMotionMatchingState().SearchResult.SelectedDatabase.Get();
    const auto* Intent=FindFProperty<FObjectPropertyBase>(Anim->GetClass(),TEXT("CurrentSelectedDatabase"));
    auto* Request=Intent?Cast<UPoseSearchDatabase>(Intent->GetObjectPropertyValue_InContainer(Anim)):nullptr;
    const double Weight=Match->AnimPlayers.IsEmpty()?0.:Match->AnimPlayers[0].GetBlendInWeight();
    if(Reel42=="Knees"){
     if(WarpAlpha7>=0.f)
      UE_LOG(LogTemp,Display,TEXT("WO7 balance frame=%d stride=%.5f scale=%.5f radius=%.5f pole_l=%.5f pole_r=%.5f"),
             Frame-1,WarpAlpha7,WarpScale7,SupportRadius7,PoleL7,PoleR7);
     float Pace7=0.f,Warp7=0.f;
     const bool HasPace7=Anim->GetCurveValue(FName(TEXT("MoveData_Speed")),Pace7);
     const bool HasWarp7=Anim->GetCurveValue(FName(TEXT("Enable_Warping")),Warp7);
     const float Rate7=Match->AnimPlayers.IsEmpty()?0.f:Match->AnimPlayers[0].GetPlayRate();
     UE_LOG(LogTemp,Display,TEXT("WO7 stride frame=%d pace=%.5f warp=%.5f rate=%.5f curves=%d%d"),
            Frame-1,Pace7,Warp7,Rate7,int(HasPace7),int(HasWarp7));
    }
    // The global stack weight does not show the faster per-bone blends.
    // Read the weights actually consumed by the active GAS player.
    if(Weight>0.&&Weight<1.&&FParse::Param(FCommandLine::Get(),TEXT("ZeroFastBlend7"))){
     const auto& Player7=Match->AnimPlayers[0];
     const auto* Asset7=NativeBody->GetSkeletalMeshAsset();
     const auto* Skeleton7=Asset7?Asset7->GetSkeleton():nullptr;
     if(Skeleton7&&Player7.GetBlendInWeightsNum()==Skeleton7->GetReferenceSkeleton().GetNum()){
      TArray<float,TInlineAllocator<512>> Weights7;
      Weights7.SetNumUninitialized(Player7.GetBlendInWeightsNum());
      Player7.GetBlendInWeights(MakeArrayView(Weights7));
      const auto Read7=[&](const TCHAR* Bone7){
       const int32 Id7=Skeleton7->GetReferenceSkeleton().FindBoneIndex(FName(Bone7));
       return Weights7.IsValidIndex(Id7)?Weights7[Id7]:-1.f;
      };
      UE_LOG(LogTemp,Display,TEXT("WO7 blend frame=%d main=%.6f pelvis=%.6f foot=%.6f ik=%.6f"),
             Frame-1,Weight,Read7(TEXT("pelvis")),Read7(TEXT("foot_r")),Read7(TEXT("ik_foot_r")));
     }
    }
    const bool Air=Source5->GetCharacterMovement()->IsFalling();
    const double Speed=Source5->GetVelocity().Size2D();
    if(NativeSupportTrace.IsEmpty())
     NativeSupportTrace=TEXT("frame,clip,position_s,speed_cm_s,capsule_yaw,view_yaw,airborne,manny_paused,clip_weight,group,database,warp_cm_s,selected_database,foot_placement_alpha,leg_ik_alpha,plant_speed_mode,speed_curve_l,speed_curve_r,unlock_curve_l,unlock_curve_r,disable_leg_curve_l,disable_leg_curve_r,post_foot_placement_alpha,post_leg_ik_alpha\n");
    NativeSupportTrace+=FString::Printf(TEXT("%d,%s,%.6f,%.4f,%.5f,%.5f,%d,%d,%.6f,%s,%s,%.4f,%s,%.5f,%.5f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),
       Frame-1,*GetNameSafe(Match->GetAnimAsset()),Match->GetCurrentAssetTime(),Speed,
       Source5->GetActorRotation().Yaw,Look.Yaw,int(Air),int(!GetMesh()->GetSkinnedAsset()&&!GetMesh()->GetAnimInstance()),
       Weight,*GetNameSafe(Selected),*GetNameSafe(Request),Air?0.:Speed,*GetNameSafe(Selected),FootAlpha7,LegAlpha7,
       SpeedMode7,PlantSpeed7[0],PlantSpeed7[1],Unlock7[0],Unlock7[1],DisableLeg7[0],DisableLeg7[1],PostFoot7,PostLeg7);
    break;
   }
  }
 }
#endif
 const bool WithProps=Capture&&!Ambient37&&!Folder.IsEmpty()&&Frame>0&&Phase<90;
 #include "Geometry37.inl"
 if(NativePoseTrace.IsEmpty())NativePoseTrace=TEXT("frame,engine,clock_s,bone,x,y,z,qx,qy,qz,qw,sx,sy,sz\n");
 const auto& Ref=NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton();
 auto Rest=Ref.GetRefBonePose();
 const FString Prefix=FString::Printf(TEXT("%d,%llu,%.6f,"),Frame-1,(unsigned long long)GFrameCounter,double(Clock));
 if(Source5&&Reel42=="Knees")TraceSource5(Prefix);
 const auto Transform=[](const FTransform& T){
  const FVector X=T.GetLocation(),S=T.GetScale3D();
  const FQuat Q=T.GetRotation();
  return FString::Printf(TEXT(",%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f,%.7f,%.7f,%.7f\n"),
    X.X,X.Y,X.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
 };
 for(int32 Index=0;Index<Rest.Num();++Index){
  const FString Name=Ref.GetBoneName(Index).ToString();
  const FTransform World=NativeBody->GetBoneTransform(Index);
  NativePoseTrace+=Prefix+Name+Transform(World);
  if(Reel42=="Knees"&&(Name=="ankle_l"||Name=="ankle_r"))
   NativePoseTrace+=Prefix+TEXT("skin_")+Name+Transform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).Inverse()*World);
  if(WithProps){
   const FTransform Reference=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index);
   const FVector X=Reference.GetLocation();
   NativeHeader+=FString::Printf(TEXT("bone,%s,%.7f,%.7f,%.7f"),*Name,X.X,X.Y,X.Z)+Transform(Reference.Inverse()*World);
  }
 }
 if(Reel42=="Knees"&&Wear[19].IsValid())
  NativePoseTrace+=Prefix+TEXT("pouch")+Transform(Wear[19]->GetActorTransform());
 if(WithProps){
  for(int32 Index:{Item44+3,17,18}){
   auto* Prop=Wear[Index].Get();
   if(!Prop||Prop->IsHidden())continue;
   auto* Component=Cast<UStaticMeshComponent>(Prop->GetRootComponent());
   if(!Component||!Component->GetStaticMesh())continue;
   const auto Extent=Component->GetStaticMesh()->GetBounds().BoxExtent;
   NativeHeader+=FString::Printf(TEXT("prop,%s,%.7f,%.7f,%.7f"),*Component->GetStaticMesh()->GetName(),
    Extent.X,Extent.Y,Extent.Z)+Transform(Component->GetComponentTransform());
  }
  PoseIndex38+=FString::Printf(TEXT("%d,%llu,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),
    Frame-1,(unsigned long long)GFrameCounter,Item44,int(Charging),int(HandOff44),double(PoseTime44),
    double(GestureAge-GestureLength),GetVelocity().Size2D()/570.,double(Look.Pitch),double(Obstruction36),double(Swap));
  if(!FFileHelper::SaveStringToFile(NativeHeader,*(Folder/TEXT("poses37.csv")),
     FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){
   ++Checks;++Failures;
   Report+=TEXT("FAIL native poses37.csv write\n");
  }
 }
}

// Infer Nova's local frame from the reference arm span and crown once.
bool AZeroRunner::BindNova()
{
 auto* Asset=LoadObject<USkeletalMesh>(nullptr,NovaMeshPath);
 auto* Material=Mat("Nova40");
 if(!Asset||!Material)return false;
 const auto& Ref=Asset->GetRefSkeleton();
 for(FName N:{"base31","arm_l","arm_r","elbow_l","elbow_r","palm_l","palm_r","leg_l","leg_r","knee_l","knee_r",
              "hips31","back31","chest31","hood31","crown31","ankle_l","ankle_r","grip_l","grip_r","sole_l","sole_r",
              "tie40","tip40","jaw35","closure_l","closure_r","lift_l","lift_r","thumb_pad_l","thumb_pad_r","middle_pad_l","middle_pad_r"})
  if(Ref.FindBoneIndex(N)==INDEX_NONE)return false;
 const auto Point=[&](FName Bone){return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Bone)).GetLocation();};
 const FVector Right=Point("arm_r")-Point("arm_l");
 const FVector Up=Point("crown31")-Point("base31");
 if(Up.IsNearlyZero()||Right.IsNearlyZero())return false;
 const FQuat FrameRotation=FRotationMatrix::MakeFromZY(Up,Right).ToQuat().Inverse();
 const double Scale=176./Up.Size();
 if(!FMath::IsFinite(Scale))return false;
 ResetPerformancePose();
 BodyPose->EmptyOverrideMaterials();
 BodyPose->SetRelativeTransform(FTransform(FrameRotation,FVector(0,0,-94.)-FrameRotation.RotateVector(Point("base31"))*Scale,FVector(Scale)));
 BodyPose->SetSkinnedAssetAndUpdate(Asset);
 BodyPose->SetMaterial(0,Material);
 return HasNovaMesh()&&BodyPose->CreateDynamicMaterialInstance(0)!=nullptr;
}

void AZeroRunner::ResetPerformancePose()
{
 if(ImpactState.IsValid()){
  ResetNativeImpact();
  BodyPose->SetBoundsScale(1.42f);
  ImpactState.Reset();
 }
 ImpactAge=0;ImpactDrop=ImpactMotion=ImpactFloorError=0;
 ImpactContacts=ImpactVisible=ImpactRodContacts=0;
 GestureAge=2;GestureStrength=ArmTension=KitLag=ShoulderLag=0;
 CatchAge=LandingAge=1;LandingLoad=0;CatchCount=Returns;
 PreviousMotion=BodyInertia=FVector::ZeroVector;
 ArmHistory41=false;ViewMix41=RaiseView41=0.;OrbitGrip41=false;Phase41=.27;Walk41=Run41=Float41=0.;Axis41=FVector::ForwardVector;
 OverEdge41[0]=OverEdge41[1]=false;
 Standing41=true;Flight41=false;Stop41=1.;AirTime41=StepEntry41=0.;Planted41[0]=Planted41[1]=false;
 WasAirborne=false;GestureTool=StowedTool=0;
 FootOffset[0]=FootOffset[1]=FloorTilt[0]=FloorTilt[1]=0;
 StopJumping();
}

void AZeroRunner::BeginPerformanceRelease(float Duration,float Strength)
{
 GestureAge=0;GestureLength=Duration;GestureStrength=Strength;GestureTool=Tool;
 Swap=0;CatchAge=1;
}

void AZeroRunner::Pose(float D)
{
 if(Halted11())return;
 const bool Title=InShowcase();
 if(RaiseView41>0.){
  RaiseView41=FirstPerson&&!Title&&!Crushed?FMath::Max(0.,RaiseView41-double(D)):0.;
  if(RaiseView41==0.&&PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 }
 const bool EyeLayer41=InFirst();
 const bool Immersive=EyeLayer41||RaiseView41>0.;
 CourierView::SyncView(*this,EyeLayer41);
 if(UNovaTitle::Select(*this))return;
 // A selection made on the release frame can update the HUD immediately,
 // but the hand must finish the outgoing gesture before lowering the item.
 // Use Step's own countdown rather than comparing two accumulated clocks.
 const FShot* Pending=Shots.FindByPredicate([](const FShot& S){return !S.Side&&S.Windup>0.f;});
 const bool StillHeld=Pending!=nullptr;
 const bool Preparing=Charging&&!StillHeld;
 if(!StillHeld)Swap=FMath::Max(0.f,Swap-D/.36f);
 Release=FMath::Max(0.f,Release-D*3.5f);
 GestureAge+=D;CatchAge+=D;LandingAge+=D;
 if(CatchCount!=Returns){CatchAge=0;CatchCount=Returns;}
 const FVector Motion=GetVelocity();
 const bool Airborne=GetCharacterMovement()->IsFalling();
 if(WasAirborne&&!Airborne){
  LandingLoad=FMath::Clamp(float(-PreviousMotion.Z/500.),0.f,1.f);
  LandingAge=0;
 }
 WasAirborne=Airborne;
 PreviousMotion=Motion;
 Stride+=D*(FMath::Clamp(Motion.Size2D()/570.,0.,1.)*8+4);
 const int Presented=StillHeld?Pending->Tool:Swap>.58f&&!Preparing?StowedTool:Tool;
 const bool Paired=Presented==1||Presented==2,Orbit=Presented==3;
 const double Recovery=Paired?.46:Orbit?.42:.47;
 const double End=GestureLength,T=StillHeld?End-FMath::Max(0.f,Pending->Windup-D):GestureAge;
 Item44=Presented;
 HandOff44=StillHeld;ArmHistory41=true;
 const double After=T-End;
 const bool Releasing=Presented==GestureTool&&!Preparing&&After<Recovery;
 const double KeyPhase=End>0.?FMath::Clamp(T/End,0.,1.):1.;
 // Pose sheet times are in tenths of a second. Native playback blends
 // between keys. The last hold key precedes the gameplay handoff.
 if(StillHeld)PoseTime44=.2f+.1f*KeyPhase;
 else if(Preparing)PoseTime44=.1f+.1f*FMath::SmoothStep(0.f,.82f,Power);
 else if(Releasing)PoseTime44=.3f+.2f*FMath::Clamp(After/Recovery,0.,1.);
 else PoseTime44=.1f*Shoulder;
 if(ArmsRaised44!=EyeLayer41){
  ArmsRaised44=EyeLayer41;
  for(int32 I=0;I<4;++I)FitItem44(I);
 }
 const bool Flying=Orbit?Shots.ContainsByPredicate([](const FShot& Shot){return !Shot.Side&&Shot.Tool==3&&Shot.Windup<=0;}):
    Presented==0&&GestureTool==0&&!StillHeld&&!Preparing&&After<.56;
 if(auto* Bag=Wear[19].Get())Bag->SetActorHiddenInGame(EyeLayer41);
 for(int32 I=0;I<4;++I)Wear[3+I]->SetActorHiddenInGame(I!=Presented||Flying);
 // In the eye view the next arrow or pellet is already on the string.
 const bool Nocked8=EyeLayer41&&!Releasing&&Swap<=.2f&&(Free||Ammo>0);
 for(int32 I=1;I<=2;++I)Wear[16+I]->SetActorHiddenInGame(I!=Presented||(!Preparing&&!StillHeld&&!Nocked8));
 for(auto& Strip:GlowStrips)if(Strip.IsValid())Strip->SetActorHiddenInGame(!Paired);
 ReleaseSocket=Wear[Paired?16+Presented:3+Presented]->GetActorLocation();
 ApplyGameLights5(Immersive);
}
