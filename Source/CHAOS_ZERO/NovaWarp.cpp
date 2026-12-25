#include "NovaWarp.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "AnimGraph/AnimGraphNode_FootPlacement.h"
#include "AnimGraph/AnimGraphNode_OrientationWarping.h"
#include "AnimGraph/AnimGraphNode_StrideWarping.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_LegIK.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "K2Node_VariableGet.h"

namespace NovaWarp
{
namespace
{
struct FLeg
{
 FName Thigh, Knee, Ankle, Ball, Goal, Speed;
};

const FLeg Legs[]={
 {TEXT("leg_l"),TEXT("knee_l"),TEXT("ankle_l"),TEXT("sole_l"),TEXT("VB NovaFoot_L"),TEXT("BallSpeed_L")},
 {TEXT("leg_r"),TEXT("knee_r"),TEXT("ankle_r"),TEXT("sole_r"),TEXT("VB NovaFoot_R"),TEXT("BallSpeed_R")}
};

template<class T, class Setup>
T* MakeNode(UEdGraph& Graph,int32 X,int32 Y,Setup Configure)
{
 FGraphNodeCreator<T> Creator(Graph);
 T* Node=Creator.CreateNode(false);
 Node->NodePosX=X;
 Node->NodePosY=Y;
 Configure(*Node);
 Creator.Finalize();
 return Node;
}

bool PoseLink(UEdGraphNode* From,UEdGraphNode* To)
{
 for(auto* Out:From->Pins)if(Out->Direction==EGPD_Output)
  for(auto* In:To->Pins)if(In->Direction==EGPD_Input&&In->PinType==Out->PinType&&In->LinkedTo.IsEmpty())
   if(From->GetSchema()->TryCreateConnection(Out,In))return true;
 UE_LOG(LogTemp,Error,TEXT("NovaWarp missing pose link %s -> %s"),*From->GetName(),*To->GetName());
 return false;
}

bool Bind(UK2Node_VariableGet* Getter,UEdGraphNode* Node,FName Name)
{
 UEdGraphPin* In=Node->FindPin(Name,EGPD_Input);
 UEdGraphPin* Out=Getter->GetValuePin();
 if(In&&!In->bHidden&&Out&&Node->GetSchema()->TryCreateConnection(Out,In))return true;
 UE_LOG(LogTemp,Error,TEXT("NovaWarp failed to bind %s -> %s.%s"),
  *Getter->GetVarNameString(),*Node->GetName(),*Name.ToString());
 return false;
}

// Bone roll is baked into this FBX. Pick the closest *local* axis once at
// authoring time instead of assuming the mannequin's knee and toe axes.
EAxis::Type LocalAxis(const FTransform& Bone,const FVector& Direction)
{
 const FVector V=Bone.InverseTransformVectorNoScale(Direction).GetAbs();
 if(V.X>=V.Y&&V.X>=V.Z)return EAxis::X;
 return V.Y>=V.Z?EAxis::Y:EAxis::Z;
}

void MovementAlpha(FAnimNode_SkeletalControlBase& Node)
{
 // At rest there is no movement direction to match. Apply this only to the
 // two warps. The ground contact node remains active during turns and stops.
 auto& Alpha=Node.AlphaScaleBiasClamp;
 Alpha.bMapRange=true;
 Alpha.InRange=FInputRange(10.f,60.f);
 Alpha.OutRange=FInputRange(0.f,1.f);
 Alpha.bClampResult=true;
}
}

bool Connect(UEdGraph& Graph,USkeletalMesh& Target,UEdGraphNode* Input,UEdGraphNode* Output)
{
 if(!Input||!Output||!Target.GetSkeleton())return false;
 const auto& Ref=Target.GetRefSkeleton();
 const auto& Rig=Target.GetSkeleton()->GetReferenceSkeleton();
 const FName Base(TEXT("base31")),Pelvis(TEXT("hips31")),Disable(TEXT("DisableFootPlacement"));
 auto ParentIs=[&](FName Bone,FName Parent){
  const int32 Index=Ref.FindBoneIndex(Bone);
  return Index>0&&Ref.GetParentIndex(Index)==Ref.FindBoneIndex(Parent);
 };
 if(Ref.FindBoneIndex(Base)!=0||!ParentIs(Pelvis,Base)||!ParentIs(TEXT("back31"),Pelvis)||
    !ParentIs(TEXT("chest31"),TEXT("back31")))return false;
 for(const auto& Side:Legs){
  if(!ParentIs(Side.Thigh,Pelvis)||!ParentIs(Side.Knee,Side.Thigh)||
     !ParentIs(Side.Ankle,Side.Knee)||!ParentIs(Side.Ball,Side.Ankle)||
     Rig.FindBoneIndex(Side.Goal)==INDEX_NONE){
   UE_LOG(LogTemp,Error,TEXT("NovaWarp unexpected leg hierarchy for %s"),*Side.Ankle.ToString());
   return false;
  }
 }
 const int32 X=Input->NodePosX+310,Y=Input->NodePosY;
 auto* Component=MakeNode<UAnimGraphNode_LocalToComponentSpace>(Graph,X,Y,[](auto&){});
 auto* Velocity=MakeNode<UK2Node_VariableGet>(Graph,X,Y+190,[](auto& Getter){
  Getter.VariableReference.SetSelfMember(TEXT("WarpVelocity"));
 });
 auto* Speed=MakeNode<UK2Node_VariableGet>(Graph,X,Y+300,[](auto& Getter){
  Getter.VariableReference.SetSelfMember(TEXT("WarpSpeed"));
 });
 auto* Orientation=MakeNode<UAnimGraphNode_OrientationWarping>(Graph,X+260,Y,[&](auto& Editor){
  auto& Node=Editor.Node;
  Node.Mode=EWarpingEvaluationMode::Graph;
  Node.IKFootRootBone.BoneName=Base;
  // Virtual feet are direct children of base31. Allocate all yaw to that
  // common root so the second IK-root pass cannot rotate it a second time.
  Node.DistributedBoneOrientationAlpha=1.f;
  for(const auto& Side:Legs)Node.IKFootBones.AddDefaulted_GetRef().BoneName=Side.Goal;
  for(const auto* Bone:{TEXT("back31"),TEXT("chest31")})Node.SpineBones.AddDefaulted_GetRef().BoneName=Bone;
  MovementAlpha(Node);
 });
 auto* Stride=MakeNode<UAnimGraphNode_StrideWarping>(Graph,X+590,Y,[&](auto& Editor){
  auto& Node=Editor.Node;
  Node.Mode=EWarpingEvaluationMode::Graph;
  Node.IKFootRootBone.BoneName=Base;
  Node.PelvisBone.BoneName=Pelvis;
  // Bound short-lived ratios when the sampled root slows ahead of the capsule.
  Node.StrideScaleModifier.bClampResult=true;
  Node.StrideScaleModifier.ClampMin=.75f;
  Node.StrideScaleModifier.ClampMax=1.25f;
  Node.StrideScaleModifier.bInterpResult=true;
  for(const auto& Side:Legs){
   auto& Foot=Node.FootDefinitions.AddDefaulted_GetRef();
   Foot.IKFootBone.BoneName=Side.Goal;
   Foot.FKFootBone.BoneName=Side.Ankle;
   Foot.ThighBone.BoneName=Side.Thigh;
  }
  MovementAlpha(Node);
 });
 auto* Placement=MakeNode<UAnimGraphNode_FootPlacement>(Graph,X+880,Y,[&](auto& Editor){
  auto& Node=Editor.Node;
  Node.IKFootRootBone.BoneName=Base;
  Node.PelvisBone.BoneName=Pelvis;
  // The bake samples each ball in authored trajectory space. A turn in
  // place still has foot speeds even though the capsule has zero velocity.
  Node.PlantSpeedMode=EWarpingEvaluationMode::Manual;
  Node.PlantSettings.LockType=EFootPlacementLockType::PivotAroundBall;
  Node.TraceSettings.MaxGroundPenetration=0.f;
  Node.PelvisSettings.DisablePelvisCurveName=Disable;
  for(const auto& Side:Legs){
   auto& Foot=Node.LegDefinitions.AddDefaulted_GetRef();
   Foot.IKFootBone.BoneName=Side.Goal;
   Foot.FKFootBone.BoneName=Side.Ankle;
   Foot.BallBone.BoneName=Side.Ball;
   Foot.SpeedCurveName=Side.Speed;
   Foot.DisableLockCurveName=Disable;
   Foot.DisableLegCurveName=Disable;
  }
 });
 auto* Solve=MakeNode<UAnimGraphNode_LegIK>(Graph,X+1180,Y,[&](auto& Editor){
  auto Pose=[&](FName Name){return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name));};
  for(const auto& Side:Legs){
   const FTransform Hip=Pose(Side.Thigh),Ankle=Pose(Side.Ankle);
   const FVector Toe=Pose(Side.Ball).GetLocation()-Ankle.GetLocation();
   auto& Leg=Editor.Node.LegsDefinition.AddDefaulted_GetRef();
   Leg.IKFootBone.BoneName=Side.Goal;
   Leg.FKFootBone.BoneName=Side.Ankle;
   Leg.NumBonesInLimb=2;
   Leg.FootBoneForwardAxis=LocalAxis(Ankle,Toe);
   Leg.HingeRotationAxis=LocalAxis(Hip,FVector::CrossProduct(Ankle.GetLocation()-Hip.GetLocation(),Toe));
   Leg.bEnableKneeTwistCorrection=true;
  }
 });
 auto* Local=MakeNode<UAnimGraphNode_ComponentToLocalSpace>(Graph,X+1420,Y,[](auto&){});
 Output->NodePosX=X+1680;
 return Bind(Velocity,Orientation,TEXT("LocomotionDirection"))&&Bind(Speed,Orientation,TEXT("Alpha"))&&
        Bind(Speed,Stride,TEXT("LocomotionSpeed"))&&Bind(Speed,Stride,TEXT("Alpha"))&&
        PoseLink(Input,Component)&&PoseLink(Component,Orientation)&&PoseLink(Orientation,Stride)&&
        PoseLink(Stride,Placement)&&PoseLink(Placement,Solve)&&PoseLink(Solve,Local)&&PoseLink(Local,Output);
}

bool Validate(const UAnimBlueprint& Blueprint)
{
 const auto* Class=IAnimClassInterface::GetFromClass(Blueprint.GeneratedClass);
 if(!Class)return false;
 const UObject* Defaults=Blueprint.GeneratedClass->GetDefaultObject();
 int32 Orientation=0,Stride=0,Placement=0,Solve=0;
 for(const auto* Prop:Class->GetAnimNodeProperties()){
  if(Prop->Struct==FAnimNode_OrientationWarping::StaticStruct()){
   const auto* Node=Prop->ContainerPtrToValuePtr<FAnimNode_OrientationWarping>(Defaults);
   if(Node->Mode!=EWarpingEvaluationMode::Graph||Node->SpineBones.Num()!=2||
      Node->IKFootBones.Num()!=2||Node->DistributedBoneOrientationAlpha!=1.f)return false;
   ++Orientation;
  }else if(Prop->Struct==FAnimNode_StrideWarping::StaticStruct()){
   const auto* Node=Prop->ContainerPtrToValuePtr<FAnimNode_StrideWarping>(Defaults);
   if(Node->Mode!=EWarpingEvaluationMode::Graph||Node->FootDefinitions.Num()!=2)return false;
   ++Stride;
  }else if(Prop->Struct==FAnimNode_FootPlacement::StaticStruct()){
   const auto* Node=Prop->ContainerPtrToValuePtr<FAnimNode_FootPlacement>(Defaults);
   if(Node->PlantSettings.LockType!=EFootPlacementLockType::PivotAroundBall||Node->LegDefinitions.Num()!=2)return false;
   for(int32 I=0;I<2;++I)if(Node->LegDefinitions[I].SpeedCurveName!=Legs[I].Speed)return false;
   ++Placement;
  }else if(Prop->Struct==FAnimNode_LegIK::StaticStruct()){
   const auto* Node=Prop->ContainerPtrToValuePtr<FAnimNode_LegIK>(Defaults);
   if(Node->LegsDefinition.Num()!=2)return false;
   for(int32 I=0;I<2;++I)if(Node->LegsDefinition[I].IKFootBone.BoneName!=Legs[I].Goal)return false;
   ++Solve;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("NovaWarp compiled Orientation=%d Stride=%d Placement=%d LegIK=%d"),
        Orientation,Stride,Placement,Solve);
 return Orientation==1&&Stride==1&&Placement==1&&Solve==1;
}
}
#endif
