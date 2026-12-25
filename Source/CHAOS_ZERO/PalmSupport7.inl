// Included by NativeLeg7.cpp within WITH_EDITOR. The cooked graph uses
// ordinary Epic controls. It never needs a game-thread bone correction.
#include "Animation/AnimSequence.h"
#include "AnimGraphNode_CopyBone.h"
#include "AnimGraphNode_LayeredBoneBlend.h"

bool UNovaPost7::AddPalmSupport(UAnimBlueprint* Blueprint)
{
 if(!IsRunningCommandlet()||!Blueprint||Blueprint->ParentClass!=StaticClass()||
    !Blueprint->TargetSkeleton)return false;
 const bool Arc7=Blueprint->GetName()==TEXT("ABP_Nova7Rise");
 const bool Balance7=Arc7||Blueprint->GetName()==TEXT("ABP_Nova7Balance");
 const bool Support7=Balance7||Blueprint->GetName()==TEXT("ABP_Nova7Contact");
 if(!Support7&&Blueprint->GetName()!=TEXT("ABP_Nova7Stable"))return false;
 const auto& Ref=Blueprint->TargetSkeleton->GetReferenceSkeleton();
 const FName WristGoal(TEXT("ik_hand_root")),FingerProbe(TEXT("ik_foot_root"));
 // After the leg solver, these unweighted handles can be reused in the
 // prone portion of a rise. Their local Z is measured relative to root.
 for(FName Bone:{WristGoal,FingerProbe}){
  const int32 Index=Ref.FindBoneIndex(Bone);
  if(Index<=0||Ref.GetParentIndex(Index)!=0||
     FMath::Abs(Ref.GetRefBonePose()[Index].GetLocation().Z)>.1){
   UE_LOG(LogTemp,Error,TEXT("WO7 unexpected helper %s"),*Bone.ToString());
   return false;
  }
 }
 auto* Action=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/MetaHuman6/Native7/A_Nova7Actions.A_Nova7Actions"));
 if(!Action||Action->GetSkeleton()!=Blueprint->TargetSkeleton)return false;
 for(UEdGraph* G:Blueprint->FunctionGraphs){
  if(!G||G->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  G->GetNodesOfClass(Roots);
  if(Roots.Num()!=1)return false;
  UEdGraphPin* End=nullptr;
  for(auto* Pin:Roots[0]->Pins)
   if(Pin->Direction==EGPD_Input&&Pin->LinkedTo.Num()==1)End=Pin;
  if(!End)return false;
  using LegGraph7::FChain;
  auto* Previous=End->LinkedTo[0];
  End->BreakLinkTo(Previous);
  FChain Chain{*G,Previous,Roots[0]->NodePosX};
  const auto Plain=[](auto&){};
  if(!Chain.Attach(*Chain.Create<UAnimGraphNode_LocalToComponentSpace>(Plain)))return false;
  const FName HipSample7(TEXT("ik_foot_l"));
  const double Floor7=Balance7?23.85:26.;
  if(Balance7){
   // This non-skinned child is free after Leg IK. Store the pelvis
   // height in its parent space before moving either common handle.
   if(Ref.FindBoneIndex(HipSample7)==INDEX_NONE)return false;
   auto* Sample=Chain.Create<UAnimGraphNode_CopyBone>([&](auto& Item){
    auto& N=Item.Node;
    N.SourceBone.BoneName=TEXT("pelvis");
    N.TargetBone.BoneName=HipSample7;
    N.bCopyTranslation=true;
    N.bCopyRotation=N.bCopyScale=false;
    N.ControlSpace=BCS_ParentBoneSpace;
   });
   if(!Chain.Attach(*Sample,TEXT("Palm7")))return false;
  }
  if(Support7){
   // Share the compression with the hips only during the low part of
   // the get-up. Keep ankle and wrist goals within reach without stretch.
   const FName Hip7(TEXT("pelvis"));
   const int32 Index7=Ref.FindBoneIndex(Hip7);
   if(Index7<=0||Ref.GetParentIndex(Index7)!=0)return false;
   const double Base7=Ref.GetRefBonePose()[Index7].GetLocation().Z;
   auto* Lift=Chain.Create<UAnimGraphNode_BoneDrivenController>([&](auto& Item){
    auto& N=Item.Node;
    N.SourceBone.BoneName=N.TargetBone.BoneName=Hip7;
    N.SourceComponent=EComponentType::TranslationZ;
    N.DestinationMode=EDrivenDestinationMode::Bone;
    N.ModificationMode=EDrivenBoneModificationMode::AddToInput;
    N.bAffectTargetTranslationZ=N.bUseRange=true;
    N.RangeMin=-25.-Base7;
    N.RangeMax=Floor7-Base7;
    N.RemappedMin=Floor7+25.;
    N.RemappedMax=0.;
    N.Multiplier=1.f;
   });
   if(!Chain.Attach(*Lift,TEXT("Palm7")))return false;
  }
  // Two temporary goal bones are reused serially. Re-derive them per
  // limb from the just-evaluated pose, including the rolling toe.
  for(int32 I=0;I<(Support7?4:2);++I){
   const bool Leg=I>=2;
   const FName Active(Leg?TEXT("RiseSole7"):TEXT("Palm7"));
   const bool R=(I&1)!=0;
   const FName Hand(Leg?(R?TEXT("foot_r"):TEXT("foot_l")):(R?TEXT("hand_r"):TEXT("hand_l")));
   const FName Finger(Leg?(R?TEXT("indextoe_02_r"):TEXT("indextoe_02_l")):
                           (R?TEXT("middle_03_r"):TEXT("middle_03_l")));
   if(Ref.FindBoneIndex(Finger)==INDEX_NONE)return false;
   auto Copy=[&](FName From,FName To,bool Rotate){
    auto* Part=Chain.Create<UAnimGraphNode_CopyBone>([&](auto& Item){
     auto& N=Item.Node;
     N.SourceBone.BoneName=From;
     N.TargetBone.BoneName=To;
     N.bCopyTranslation=true;
     N.bCopyRotation=Rotate;
     N.bCopyScale=false;
     N.ControlSpace=BCS_ComponentSpace;
    });
    return Chain.Attach(*Part,Active);
   };
   if(!Copy(Hand,WristGoal,true)||!Copy(Finger,FingerProbe,false))return false;
   if(Balance7&&(Leg||!R)){
    // Raising the hips should not carry the supporting shoe or palm up.
    // Cancel only the added height, then constrain the original anchors.
    const double Bind7=Ref.GetRefBonePose()[Ref.FindBoneIndex(HipSample7)].GetLocation().Z;
    for(FName Handle:{WristGoal,FingerProbe}){
     auto* Return=Chain.Create<UAnimGraphNode_BoneDrivenController>([&](auto& Item){
      auto& N=Item.Node;
      N.SourceBone.BoneName=HipSample7;
      N.TargetBone.BoneName=Handle;
      N.SourceComponent=EComponentType::TranslationZ;
      N.DestinationMode=EDrivenDestinationMode::Bone;
      N.ModificationMode=EDrivenBoneModificationMode::AddToInput;
      N.bAffectTargetTranslationZ=N.bUseRange=true;
      N.RangeMin=-25.-Bind7;
      N.RangeMax=Floor7-Bind7;
      N.RemappedMin=-25.-Floor7;
      N.RemappedMax=0.;
      N.Multiplier=1.f;
     });
     if(!Chain.Attach(*Return,Leg?TEXT("Palm7"):TEXT("RiseReach7")))return false;
    }
   }
   // First lift the wrist by the distal finger deficit. Then account
   // for the palm radius at a flat placement. No reach extension.
   for(FName Probe:{FingerProbe,WristGoal}){
    const double Pad=Leg?(Probe==FingerProbe?(R?3.25:3.1):(R?9.50:9.40)):
     Support7?(Probe==FingerProbe?5.1:6.2):(Probe==FingerProbe?3.6:5.2);
    auto* Limit=Chain.Create<UAnimGraphNode_BoneDrivenController>([&](auto& Item){
     auto& Node=Item.Node;
     Node.SourceBone.BoneName=Probe;
     Node.TargetBone.BoneName=WristGoal;
     Node.SourceComponent=EComponentType::TranslationZ;
     Node.DestinationMode=EDrivenDestinationMode::Bone;
     Node.ModificationMode=EDrivenBoneModificationMode::AddToInput;
     Node.bAffectTargetTranslationZ=true;
     Node.bUseRange=true;
     Node.RangeMin=-25.;
     Node.RangeMax=Pad;
     Node.RemappedMin=25.+Pad;
     Node.RemappedMax=0.;
     Node.Multiplier=1.f;
    });
    if(!Chain.Attach(*Limit,Active))return false;
   }
   if(Leg){
    // Protect the outer welt at the toe roll, where the toe bone alone
    // underestimates the shoe edge. Transform the probe back after clamping.
    const auto Welt=[&](const FVector& P){
     return Chain.Offset(WristGoal,P)&&
            Chain.Band(WristGoal,0.,-45.,1.,46.,0.)&&
            Chain.Offset(WristGoal,-P);
    };
    if(R){
     if(!Welt(FVector(3.22,-21.12,2.09))||!Welt(FVector(6.3,-15.4,6.9)))return false;
    }else if(!Welt(FVector(-6.5,14.1,4.65)))return false;
   }
   if(Arc7&&Leg&&!R&&!Chain.Offset(WristGoal,FVector(0.,0.,23.),TEXT("RiseFootArc7")))return false;
   if(Support7&&!Leg&&!Chain.Offset(WristGoal,FVector(0.,0.,22.),TEXT("PushBlend7")))return false;
   if(Balance7&&!Leg&&!R&&!Chain.Offset(WristGoal,FVector(0.,0.,Arc7?22.:16.),TEXT("RiseBrace7")))return false;
   auto* Arm=Chain.Create<UAnimGraphNode_TwoBoneIK>([&](auto& Item){
    auto& Node=Item.Node;
    Node.IKBone.BoneName=Hand;
    Node.EffectorTarget.BoneReference.BoneName=WristGoal;
    Node.EffectorLocationSpace=BCS_BoneSpace;
    Node.EffectorLocation=FVector::ZeroVector;
    Node.bTakeRotationFromEffectorSpace=true;
    Node.bAllowStretching=false;
    Node.JointTarget.BoneReference.BoneName=Leg?(R?TEXT("calf_r"):TEXT("calf_l")):
      (R?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
    Node.JointTargetLocationSpace=BCS_BoneSpace;
    Node.JointTargetLocation=FVector::ZeroVector;
   });
   if(!Chain.Attach(*Arm,Active))return false;
  }
  if(!Chain.Attach(*Chain.Create<UAnimGraphNode_ComponentToLocalSpace>(Plain)))return false;
  // Retain the local wrist and finger pose during the running arm swing.
  // The shoulder and elbow remain controlled by locomotion.
  auto* Grip=Chain.Create<UAnimGraphNode_SequenceEvaluator>([&](auto& Item){
   Item.Node.SetSequence(Action);
   Item.Node.SetShouldLoop(false);
   Item.Node.SetTeleportToExplicitTime(true);
  });
  Grip->NodePosY=400;
  auto* Layer=Chain.Create<UAnimGraphNode_LayeredBoneBlend>(Plain);
  if(Layer->Node.LayerSetup.Num()!=1)return false;
  Layer->Node.bMeshSpaceRotationBlend=false;
  Layer->Node.bUpdateBasePoseFirst=true;
  Layer->Node.CurveBlendOption=ECurveBlendOption::UseBasePose;
  auto& Branch=Layer->Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
  Branch.BoneName=TEXT("hand_r");
  Branch.BlendDepth=1;
  auto Read=[&](FName Name,int32 Y){
   FGraphNodeCreator<UK2Node_VariableGet> Make(*G);
   auto* V=Make.CreateNode(false);
   V->NodePosX=Grip->NodePosX-360;
   V->NodePosY=Y;
   V->VariableReference.SetSelfMember(Name);
   Make.Finalize();
   return V->GetValuePin();
  };
  auto Out=[&](UEdGraphNode* Node)->UEdGraphPin*{
   for(auto* Pin:Node->Pins)if(Pin->Direction==EGPD_Output&&Pin->PinType==End->PinType)return Pin;
   return nullptr;
  };
  Roots[0]->NodePosX=Chain.X+140;
  if(!FChain::Link(Chain.Last,Layer->FindPin(TEXT("BasePose"),EGPD_Input))||
     !FChain::Link(Out(Grip),Layer->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
     !FChain::Link(Read(TEXT("Phase7"),475),Grip->FindPin(TEXT("ExplicitTime"),EGPD_Input))||
     !FChain::Link(Read(TEXT("CarryGrip7"),235),Layer->FindPin(TEXT("BlendWeights_0"),EGPD_Input))||
     !FChain::Link(Out(Layer),End))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
  FKismetEditorUtilities::CompileBlueprint(Blueprint);
  return Blueprint->Status==BS_UpToDate||Blueprint->Status==BS_UpToDateWithWarnings;
 }
 return false;
}
