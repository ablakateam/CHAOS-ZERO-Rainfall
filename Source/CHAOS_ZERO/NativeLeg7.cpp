#include "NativeLeg7.h"

#if WITH_EDITOR
#include "NovaPost7.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/Skeleton.h"
#include "AnimGraph/AnimGraphNode_FootPlacement.h"
#include "AnimGraph/AnimGraphNode_StrideWarping.h"
#include "AnimGraphNode_BoneDrivenController.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_LegIK.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "AnimGraphNode_ModifyBone.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_TwoBoneIK.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace LegGraph7
{
struct FChain
{
 UEdGraph& Graph;
 UEdGraphPin* Last;
 int32 X;
 template<class T,class Init> T* Create(Init Setup)
 {
  FGraphNodeCreator<T> Make(Graph);
  auto* N=Make.CreateNode(false);
  N->NodePosX=X;
  N->NodePosY=0;
  Setup(*N);
  Make.Finalize();
  X+=335;
  return N;
 }
 static bool Link(UEdGraphPin* From,UEdGraphPin* To)
 {
  return From&&To&&From->GetOwningNode()->GetSchema()->TryCreateConnection(From,To);
 }
 bool Bind(UEdGraphNode& N,FName Input,FName Member,int32 Y=290)
 {
  FGraphNodeCreator<UK2Node_VariableGet> Read(Graph);
  auto* V=Read.CreateNode(false);
  V->NodePosX=N.NodePosX-130;
  V->NodePosY=Y;
  V->VariableReference.SetSelfMember(Member);
  Read.Finalize();
  if(Link(V->GetValuePin(),N.FindPin(Input,EGPD_Input)))return true;
  UE_LOG(LogTemp,Error,TEXT("WO7 cannot bind %s.%s to %s"),*N.GetClass()->GetName(),*Input.ToString(),*Member.ToString());
  return false;
 }
 bool Attach(UEdGraphNode& N,FName Weight=NAME_None)
 {
  UEdGraphPin* In=nullptr;
  UEdGraphPin* Out=nullptr;
  for(auto* Pin:N.Pins){
   if(Pin->Direction==EGPD_Input&&Pin->PinType==Last->PinType)In=Pin;
   if(Pin->Direction==EGPD_Output)Out=Pin;
  }
  if(!Out||!Link(Last,In)){
   UE_LOG(LogTemp,Error,TEXT("WO7 invalid pose chain entering %s"),*N.GetClass()->GetName());
   return false;
  }
  if(!Weight.IsNone()&&!Bind(N,TEXT("Alpha"),Weight))return false;
  Last=Out;
  return true;
 }
 bool Offset(FName Target,FVector By,FName Weight=NAME_None)
 {
  auto* N=Create<UAnimGraphNode_ModifyBone>([&](auto& Item){
   auto& Move=Item.Node;
   Move.BoneToModify.BoneName=Target;
   Move.TranslationMode=BMM_Additive;
   Move.TranslationSpace=Weight.IsNone()?BCS_BoneSpace:BCS_ComponentSpace;
   Move.Translation=By;
  });
  return Attach(*N,Weight);
 }
 bool Band(FName Target,double Reference,double From,double To,double Start,double End)
 {
  auto* N=Create<UAnimGraphNode_BoneDrivenController>([&](auto& Item){
   auto& Curve=Item.Node;
   Curve.SourceBone.BoneName=Target;
   Curve.TargetBone.BoneName=Target;
   Curve.SourceComponent=EComponentType::TranslationZ;
   Curve.DestinationMode=EDrivenDestinationMode::Bone;
   Curve.ModificationMode=EDrivenBoneModificationMode::AddToInput;
   Curve.bAffectTargetTranslationZ=true;
   Curve.bUseRange=true;
   Curve.Multiplier=1.f;
   // Bone Driven Controller takes the delta from its reference transform.
   Curve.RangeMin=From-Reference;
   Curve.RangeMax=To-Reference;
   Curve.RemappedMin=Start;
   Curve.RemappedMax=End;
  });
  return Attach(*N);
 }
};

bool ArmPlane(UEdGraph& Graph,bool Recover,bool Stable,bool Balance)
{
 TArray<UAnimGraphNode_Root*> Outputs;
 Graph.GetNodesOfClass(Outputs);
 if(Outputs.Num()!=1)return false;
 UEdGraphPin* End=nullptr;
 for(auto* Pin:Outputs[0]->Pins)if(Pin->Direction==EGPD_Input&&Pin->LinkedTo.Num()==1)End=Pin;
 if(!End)return false;
 auto* Previous=End->LinkedTo[0];
 End->BreakLinkTo(Previous);
 Outputs[0]->NodePosX=2800;
 FChain Chain{Graph,Previous,1190};
 const auto Plain=[](auto&){};
 if(!Chain.Attach(*Chain.Create<UAnimGraphNode_LocalToComponentSpace>(Plain)))return false;
 for(int32 I=0;I<2;++I){
  auto* Arm=Chain.Create<UAnimGraphNode_ModifyBone>([I,Recover,Stable,Balance](auto& Item){
   auto& Rotate=Item.Node;
   Rotate.BoneToModify.BoneName=I?TEXT("upperarm_r"):TEXT("upperarm_l");
   Rotate.RotationMode=BMM_Additive;
   Rotate.RotationSpace=BCS_ComponentSpace;
   Rotate.Rotation=I?FRotator(-4.,8.,0.):FRotator(12.,8.,-5.);
   if(Recover)Rotate.Rotation=I?FRotator(-7.,14.,0.):FRotator(14.,14.,-5.);
   if(Stable)Rotate.Rotation=I?FRotator(Balance?-17.:-13.,18.,0.):FRotator(14.,18.,-5.);
  });
  if(!Chain.Attach(*Arm,TEXT("RunSwing7")))return false;
 }
 // At mesh yaw -90, right is local -X. A negative UE pitch takes the
 // hanging upper arm from -Z towards -X without changing its length.
 // This final weight is nonzero only during the stationary stone blend.
 auto* Clear=Chain.Create<UAnimGraphNode_ModifyBone>([](auto& Item){
  auto& Rotate=Item.Node;
  Rotate.BoneToModify.BoneName=TEXT("upperarm_r");
  Rotate.RotationMode=BMM_Additive;
  Rotate.RotationSpace=BCS_ComponentSpace;
  Rotate.Rotation=FRotator(-18.,0.,0.);
 });
 if(!Chain.Attach(*Clear,TEXT("Clear7")))return false;
 if(!Chain.Attach(*Chain.Create<UAnimGraphNode_ComponentToLocalSpace>(Plain)))return false;
 return FChain::Link(Chain.Last,End);
}

bool Author(UEdGraph& Graph,const FReferenceSkeleton& Ref,bool Stride,bool Recover,bool Stable,bool Contact,bool Balance)
{
 TArray<UAnimGraphNode_LinkedInputPose*> Inputs;
 TArray<UAnimGraphNode_SequenceEvaluator*> Layers;
 TArray<UAnimGraphNode_LegIK*> Existing;
 Graph.GetNodesOfClass(Inputs);
 Graph.GetNodesOfClass(Layers);
 Graph.GetNodesOfClass(Existing);
 if(Inputs.Num()!=1||Layers.Num()!=4||!Existing.IsEmpty())return false;
 UEdGraphPin* Entry=nullptr;
 for(auto* Pin:Inputs[0]->Pins)if(Pin->Direction==EGPD_Output&&Pin->LinkedTo.Num()==1)Entry=Pin;
 if(!Entry)return false;
 auto* ReturnTo=Entry->LinkedTo[0];
 Entry->BreakLinkTo(ReturnTo);
 Inputs[0]->NodePosX=Balance?-22200:Stable?-20400:Recover?-17300:-14300;
 FChain Chain{Graph,Entry,Inputs[0]->NodePosX+400};
 const auto Plain=[](auto&){};
 if(!Chain.Attach(*Chain.Create<UAnimGraphNode_LocalToComponentSpace>(Plain)))return false;

 // Footwear landmarks in ankle-local centimetres. Only
 // unweighted IK targets move through these coordinate frames. Their x/y
 // and rotations, the FK bones and animated toe roll remain under GAS.
 auto Footwear=[&](int32 I){
  const FName Foot(I?TEXT("ik_foot_r"):TEXT("ik_foot_l"));
  const int32 Id=Ref.FindBoneIndex(Foot);
  if(Id==INDEX_NONE)return false;
  const double BindHeight=Ref.GetRefBonePose()[Id].GetTranslation().Z;
  if(BindHeight<8.||BindHeight>11.)return false;
  // Preserve the free swing. The low band accounts for the different
  // sole depth of the UEFN boots and Nova's fitted boots. A deceleration
  // blend affects the last grounded step, never jump or turn-in-place.
  if(Recover){
   // Apply the standard GAS contact ramp after locking. Unload a
   // swinging toe without changing the horizontal support point.
   auto* Ramp=Chain.Create<UAnimGraphNode_ModifyBone>([&](auto& Item){
    auto& Move=Item.Node;
    Move.BoneToModify.BoneName=Foot;
    Move.TranslationMode=BMM_Additive;
    Move.TranslationSpace=BCS_ComponentSpace;
    Move.Translation=FVector(0.,0.,Stable?1.65:2.5);
    Move.AlphaInputType=EAnimAlphaInputType::Curve;
    Move.AlphaCurveName=I?TEXT("contact_r"):TEXT("contact_l");
    Move.AlphaScaleBiasClamp.Scale=.01f;
   });
   if(Balance&&!Chain.Bind(*Ramp,TEXT("Translation"),TEXT("SwingLift7")))return false;
   if(!Chain.Attach(*Ramp))return false;
   if(Balance){
    auto* Opposite=Chain.Create<UAnimGraphNode_ModifyBone>([&](auto& Item){
     auto& Move=Item.Node;
     Move.BoneToModify.BoneName=Foot;
     Move.TranslationMode=BMM_Additive;
     Move.TranslationSpace=BCS_ComponentSpace;
     Move.AlphaInputType=EAnimAlphaInputType::Curve;
     Move.AlphaCurveName=I?TEXT("contact_l"):TEXT("contact_r");
     Move.AlphaScaleBiasClamp.Scale=.01f;
    });
    if(!Chain.Bind(*Opposite,TEXT("Translation"),TEXT("StanceRoll7"))||!Chain.Attach(*Opposite))return false;
   }
   if(!Chain.Band(Foot,BindHeight,12.,24.,Stable?-3.25:-2.8,0.)||
      !Chain.Offset(Foot,FVector(0.,0.,Stable?-11.05:-11.9),Balance?TEXT("BalanceBrace7"):TEXT("Brace7")))return false;
  }else if(!Chain.Band(Foot,BindHeight,10.,21.,Stride?-1.32:-1.1,0.)||
           !Chain.Offset(Foot,FVector(0.,0.,Stride?-9.5:-10.),TEXT("Brake7")))return false;
  const FVector Heel=I?FVector(8.49,7.0,2.0):FVector(-8.35,-7.0,-1.6);
  const FVector Inside=I?FVector(7.95,-14.9,-1.2):FVector(-7.9,14.9,1.2);
  const FVector Outside=I?FVector(7.86,-14.8,5.0):FVector(-7.83,14.8,-5.0);
  TArray<FVector,TInlineAllocator<5>> Pads={Heel,Inside,Outside};
  if(Stride)Pads.Add(I?FVector(6.2,-18.25,2.):FVector(-6.2,16.95,-2.));
  if(Stable){
   // H707 exposed the outer corner of the rolling toe.
   // These local support samples come from the skinned Fit01 boots.
   if(I)Pads={FVector(8.61,7.93,.87),FVector(7.73,-15.65,.2),FVector(7.86,-14.12,5.33),
             FVector(6.14,-17.15,1.93),FVector(6.71,-16.16,-4.17)};
   else Pads={FVector(-8.43,-7.80,-.32),FVector(-7.73,15.36,.62),FVector(-7.83,14.52,-5.10),
              FVector(-6.46,16.95,-1.89),FVector(-7.10,16.95,1.2)};
  }
  const double Floor=Balance?.035:Stable?-.055:.05;
  for(const auto& Landmark:Pads){
   // A range clamp has zero gain above the reference floor. It does
   // not flatten raised toes or use a previous-frame world anchor.
   if(!Chain.Offset(Foot,Landmark)||
      !Chain.Band(Foot,BindHeight,-45.,Floor,45.+Floor,0.)||
      !Chain.Offset(Foot,-Landmark))return false;
  }
  return true;
 };
 if(!Recover&&(!Footwear(0)||!Footwear(1)))return false;
 if(Balance){
  auto* Warp=Chain.Create<UAnimGraphNode_StrideWarping>([](auto& Item){
   auto& Step=Item.Node;
   Step.Mode=EWarpingEvaluationMode::Manual;
   Step.StrideScale=1.02f;
   // The mesh is yawed -90 degrees. Forward motion maps to component Y.
   Step.StrideDirection=FVector::RightVector;
   Step.PelvisBone.BoneName=TEXT("pelvis");
   Step.IKFootRootBone.BoneName=TEXT("ik_foot_root");
   Step.bClampIKUsingFKLimits=true;
   Step.bCompensateIKUsingFKThighRotation=true;
   Step.FootDefinitions.Reset();
   for(int32 I=0;I<2;++I){
    auto& Side=Step.FootDefinitions.AddDefaulted_GetRef();
    Side.IKFootBone.BoneName=I?TEXT("ik_foot_r"):TEXT("ik_foot_l");
    Side.FKFootBone.BoneName=I?TEXT("foot_r"):TEXT("foot_l");
    Side.ThighBone.BoneName=I?TEXT("thigh_r"):TEXT("thigh_l");
   }
  });
  if(!Chain.Attach(*Warp,TEXT("StrideWeight7")))return false;
 }
 // Share deep compression with the pelvis on the first grounded pose.
 // Each mapping is expressed relative to the ankle reference height.
 // Normal heel strikes and the airborne animation lie outside the band.
 if(Stable)for(int32 I=0;I<2;++I){
  auto* Cushion=Chain.Create<UAnimGraphNode_BoneDrivenController>([I](auto& Item){
   auto& Curve=Item.Node;
   Curve.SourceBone.BoneName=I?TEXT("ik_foot_r"):TEXT("ik_foot_l");
   Curve.TargetBone.BoneName=TEXT("pelvis");
   Curve.SourceComponent=EComponentType::TranslationZ;
   Curve.DestinationMode=EDrivenDestinationMode::Bone;
   Curve.ModificationMode=EDrivenBoneModificationMode::AddToInput;
   Curve.bAffectTargetTranslationZ=true;
   Curve.bUseRange=true;
   Curve.Multiplier=1.f;
   Curve.RangeMin=-3.65f;
   Curve.RangeMax=-.75f;
   Curve.RemappedMin=5.f;
   Curve.RemappedMax=0.f;
  });
  if(!Chain.Attach(*Cushion,TEXT("Ground7")))return false;
 }
 auto* Placement=Chain.Create<UAnimGraphNode_FootPlacement>([Stride,Recover,Stable,Contact](auto& Item){
  auto& Plant=Item.Node;
  Plant.PelvisBone.BoneName=TEXT("pelvis");
  Plant.IKFootRootBone.BoneName=TEXT("ik_foot_root");
  // H705 confirmed both contact curves are present in every main pose.
  // Sample their binary contact weights instead of estimating velocity
  // from root motion that was already consumed by the CMC graph.
  Plant.PlantSpeedMode=Stride?EWarpingEvaluationMode::Manual:EWarpingEvaluationMode::Graph;
  Plant.TraceSettings.MaxGroundPenetration=0.f;
  Plant.PlantSettings.SeparatingDistance=6.f;
  Plant.PlantSettings.LockType=EFootPlacementLockType::PivotAroundBall;
  Plant.PlantSettings.MaxExtensionRatio=.95f;
  Plant.PlantSettings.bAdjustHeelBeforePlanting=true;
  if(Stride){
   Plant.PlantSettings.SpeedThreshold=40.f;
   Plant.PlantSettings.UnalignmentSpeedThreshold=95.f;
   Plant.PlantSettings.LockType=EFootPlacementLockType::LockRotation;
   Plant.PlantSettings.bAdjustHeelBeforePlanting=false;
   Plant.PlantSettings.MaxExtensionRatio=.52f;
   Plant.PelvisSettings.HeelLiftRatio=0.f;
   Plant.PelvisSettings.bEnableInterpolation=false;
   Plant.PelvisSettings.ActorMovementCompensationMode=EActorMovementCompensationMode::ComponentSpace;
   if(Recover){
    // Retain a support point through a strafe reversal. Limit the
    // automatic pelvis response during the transition from falling.
    Plant.PlantSettings.UnplantRadius=51.f;
    Plant.PlantSettings.UnplantAngle=72.f;
    Plant.PelvisSettings.MaxOffset=4.5f;
    Plant.PelvisSettings.MaxOffsetHorizontal=16.f;
    Plant.PelvisSettings.PelvisHeightMode=EPelvisHeightMode::AllPlantedFeet;
    if(Stable){
     // The engine only clamps pelvis displacement in its interpolation
     // pass. Release an old support before it drags a reversing stride.
     Plant.PelvisSettings.bEnableInterpolation=true;
     Plant.PelvisSettings.LinearStiffness=440.f;
     Plant.PelvisSettings.LinearDamping=1.f;
     Plant.PelvisSettings.MaxOffset=3.25f;
     Plant.PelvisSettings.MaxOffsetHorizontal=5.f;
     Plant.PelvisSettings.HorizontalRebalancingWeight=.12f;
     // Stable unlocked too early during the direction reversal. Keep
     // the tighter horizontal pelvis limit and the same swing release.
     Plant.PlantSettings.UnplantRadius=Contact?23.f:11.f;
     Plant.PlantSettings.UnplantAngle=Contact?38.f:26.f;
     Plant.PlantSettings.ReplantRadiusRatio=.55f;
     Plant.PlantSettings.ReplantAngleRatio=.45f;
     Plant.InterpolationSettings.UnplantLinearStiffness=425.f;
    }
   }
  }
  Plant.InterpolationSettings.bEnableSeparationInterpolation=false;
  Plant.LegDefinitions.Reset();
  for(int32 I=0;I<2;++I){
   auto& Leg=Plant.LegDefinitions.AddDefaulted_GetRef();
   Leg.FKFootBone.BoneName=I?TEXT("foot_r"):TEXT("foot_l");
   Leg.IKFootBone.BoneName=I?TEXT("ik_foot_r"):TEXT("ik_foot_l");
   Leg.BallBone.BoneName=I?TEXT("ball_r"):TEXT("ball_l");
   if(Stride)Leg.SpeedCurveName=I?TEXT("contact_r"):TEXT("contact_l");
  }
 });
 if(Balance){
  const int32 Settings=Placement->ShowPinForProperties.IndexOfByPredicate(
   [](const FOptionalPinFromProperty& Pin){return Pin.PropertyName==TEXT("PlantSettings");});
  if(Settings==INDEX_NONE)return false;
  Placement->SetPinVisibility(true,Settings);
  if(!Chain.Bind(*Placement,TEXT("PlantSettings"),TEXT("BalancePlant7"),540))return false;
 }
 if(!Chain.Attach(*Placement,TEXT("Ground7")))return false;
 if(Recover&&(!Footwear(0)||!Footwear(1)||
    !Chain.Offset(TEXT("pelvis"),FVector(0.,0.,-2.4),TEXT("Brace7"))))return false;
 auto* Solver=Chain.Create<UAnimGraphNode_LegIK>([](auto& Item){
  auto& Node=Item.Node;
  Node.ReachPrecision=.01f;
  Node.MaxIterations=24;
  Node.LegsDefinition.Reset();
  for(int32 I=0;I<2;++I){
   auto& Leg=Node.LegsDefinition.AddDefaulted_GetRef();
   Leg.FKFootBone.BoneName=I?TEXT("foot_r"):TEXT("foot_l");
   Leg.IKFootBone.BoneName=I?TEXT("ik_foot_r"):TEXT("ik_foot_l");
   Leg.FootBoneForwardAxis=EAxis::Y;
   Leg.HingeRotationAxis=EAxis::Z;
   Leg.bEnableKneeTwistCorrection=true;
  }
 });
 if(!Chain.Attach(*Solver,TEXT("Ground7")))return false;
 if(Recover)for(int32 I=0;I<2;++I){
  // The foot itself is the effector. Preserve the position and
  // orientation resolved above, using the moving calf as the pole
  // reference so a side-step does not force a fixed world direction.
  auto* Knee=Chain.Create<UAnimGraphNode_TwoBoneIK>([I,Contact,Balance](auto& Item){
   auto& Node=Item.Node;
   Node.IKBone.BoneName=I?TEXT("foot_r"):TEXT("foot_l");
   Node.EffectorTarget.BoneReference.BoneName=Node.IKBone.BoneName;
   Node.EffectorLocationSpace=BCS_BoneSpace;
   Node.EffectorLocation=FVector::ZeroVector;
   Node.bTakeRotationFromEffectorSpace=true;
   Node.bAllowStretching=false;
   Node.JointTarget.BoneReference.BoneName=I?TEXT("calf_r"):TEXT("calf_l");
   Node.JointTargetLocationSpace=BCS_BoneSpace;
   Node.JointTargetLocation=I?FVector(0.,-10.,6.):FVector(0.,10.,-5.);
   // Move the pole outward in calf space, not the support foot.
   if(Contact&&!Balance)Node.JointTargetLocation.Z+=I?1.5:-1.5;
  });

  if(Balance&&!Chain.Bind(*Knee,TEXT("JointTargetLocation"),I?TEXT("RightPole7"):TEXT("LeftPole7")))return false;
  if(!Chain.Attach(*Knee,TEXT("Ground7")))return false;
 }
 if(!Chain.Attach(*Chain.Create<UAnimGraphNode_ComponentToLocalSpace>(Plain)))return false;
 return FChain::Link(Chain.Last,ReturnTo)&&(!Stride||ArmPlane(Graph,Recover,Stable,Balance));
}
}

bool UNativeLeg7::BuildGait(UAnimBlueprint* GraphAsset)
{
 const bool Balance=GraphAsset&&(GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Balance.ABP_Nova7Balance")||
   GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Rise.ABP_Nova7Rise"));
 const bool Contact=Balance||(GraphAsset&&GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Contact.ABP_Nova7Contact"));
 const bool Stable=Contact||(GraphAsset&&GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Stable.ABP_Nova7Stable"));
 const bool Recover=Stable||(GraphAsset&&GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Recover.ABP_Nova7Recover"));
 const bool Stride=Recover||(GraphAsset&&GraphAsset->GetPathName()==TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Stride.ABP_Nova7Stride"));
 if(!IsRunningCommandlet()||!GraphAsset||GraphAsset->ParentClass!=UNovaPost7::StaticClass()||
    (!Stride&&GraphAsset->GetPathName()!=TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Gait.ABP_Nova7Gait"))||
    !GraphAsset->TargetSkeleton||GraphAsset->TargetSkeleton->GetName()!=TEXT("SK_Nova7"))return false;
 for(UEdGraph* G:GraphAsset->FunctionGraphs){
  if(!G||G->GetFName()!=TEXT("AnimGraph"))continue;
  if(!LegGraph7::Author(*G,GraphAsset->TargetSkeleton->GetReferenceSkeleton(),Stride,Recover,Stable,Contact,Balance))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GraphAsset);
  FKismetEditorUtilities::CompileBlueprint(GraphAsset);
  return GraphAsset->Status==BS_UpToDate||GraphAsset->Status==BS_UpToDateWithWarnings;
 }
 return false;
}
#include "PalmSupport7.inl"
#endif
