#include "RetargetGraph5.h"
#if WITH_EDITOR
#include "GasPort5.h"
#include "NovaPlay.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "AnimGraph/AnimGraphNode_FootPlacement.h"
#include "AnimGraphNode_BlendBoneByChannel.h"
#include "AnimGraphNode_LegIK.h"
#include "AnimGraphNode_ModifyBone.h"
#include "AnimGraphNode_TwoWayBlend.h"
#include "AnimGraphNode_RetargetPoseFromMesh.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "AnimGraphNode_LocalRefPose.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_TwoBoneIK.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Retargeter/IKRetargeter.h"
#include "UObject/UnrealType.h"

namespace RetargetGraph5
{
using FLive=FAnimNode_RetargetPoseFromMesh;

// A root-space contact pass for a skeleton imported with a 90-degree bind roll.
// Only stock graph nodes affect the pose. Do not edit the sample or its root.
static bool ContactGraph(UEdGraph& Graph,UAnimGraphNode_Root& Root,USkeletalMesh& Mesh)
{
 const auto& Ref=Mesh.GetRefSkeleton();
 const auto& Skeleton=Mesh.GetSkeleton()->GetReferenceSkeleton();
 const FName Base(TEXT("base31")),Hips(TEXT("hips31"));
 if(Ref.FindBoneIndex(Base)!=0||Ref.FindBoneIndex(Hips)<=0)return false;
 struct FLegBones {FName Hip,Knee,Ankle,Ball,Goal;};
 const FLegBones Legs[]={
  {TEXT("leg_l"),TEXT("knee_l"),TEXT("ankle_l"),TEXT("sole_l"),TEXT("VB NovaFoot_L")},
  {TEXT("leg_r"),TEXT("knee_r"),TEXT("ankle_r"),TEXT("sole_r"),TEXT("VB NovaFoot_R")}
 };
 for(const auto& L:Legs){
  if(Skeleton.FindBoneIndex(L.Goal)==INDEX_NONE)return false;
  FName Prior=Hips;
  for(const auto B:{L.Hip,L.Knee,L.Ankle,L.Ball}){
   const int32 Id=Ref.FindBoneIndex(B);
   if(Id<=0||Ref.GetParentIndex(Id)!=Ref.FindBoneIndex(Prior))return false;
   Prior=B;
  }
 }
 UEdGraphPin* End=nullptr;
 for(auto* P:Root.Pins)if(P->Direction==EGPD_Input&&P->LinkedTo.Num()==1){End=P;break;}
 if(!End)return false;
 auto* Original=End->LinkedTo[0];
 const int32 X=Root.NodePosX,Y=Root.NodePosY;
 auto Add=[&]<class T>(int32 DX,int32 DY,auto Configure)->T*{
  FGraphNodeCreator<T> Creator(Graph);
  auto* Node=Creator.CreateNode(false);
  Node->NodePosX=X+DX; Node->NodePosY=Y+DY;
  Configure(*Node); Creator.Finalize();
  return Node;
 };
 auto Link=[&](UEdGraphNode* A,UEdGraphNode* B,FName Port=NAME_None){
  for(auto* Out:A->Pins)if(Out->Direction==EGPD_Output&&Out->LinkedTo.IsEmpty())
   for(auto* In:B->Pins)if(In->Direction==EGPD_Input&&In->PinType==Out->PinType&&
       In->LinkedTo.IsEmpty()&&(Port.IsNone()||Port==In->PinName))
    return Graph.GetSchema()->TryCreateConnection(Out,In);
  return false;
 };
 auto* Cached=Add.operator()<UAnimGraphNode_SaveCachedPose>(0,0,[](auto& Node){
  Node.CacheName=TEXT("LiveRetargetBeforePlacement5");
 });
 auto Read=[&](int32 DX,int32 DY){
  return Add.operator()<UAnimGraphNode_UseCachedPose>(DX,DY,[&](auto& Node){
   Node.SaveCachedPoseNode=Cached;
  });
 };
 auto* ToCS=Add.operator()<UAnimGraphNode_LocalToComponentSpace>(620,0,[](auto&){});
 auto* Flat=Add.operator()<UAnimGraphNode_ModifyBone>(880,0,[&](auto& Editor){
  auto& N=Editor.Node;
  N.BoneToModify.BoneName=Base;
  N.RotationSpace=BCS_ComponentSpace;
  N.RotationMode=BMM_Replace;
  N.Rotation=FRotator::ZeroRotator;
 });
 auto* Local=Add.operator()<UAnimGraphNode_ComponentToLocalSpace>(1160,0,[](auto&){});

 // BlendBoneByChannel writes a sorted set of component transforms in one
 // operation. Preserve the original hips in component space while seeding
 // each virtual target from the actual retargeted ankle, never its bind pose.
 auto Transfer=[&](int32 DX,bool Seed){
  return Add.operator()<UAnimGraphNode_BlendBoneByChannel>(DX,0,[&](auto& Editor){
   auto& N=Editor.BlendNode;
   N.TransformsSpace=BCS_ComponentSpace;
   N.Alpha=1.f;
   auto Copy=[&](FName From,FName To){
    auto& D=N.BoneDefinitions.AddDefaulted_GetRef();
    D.SourceBone.BoneName=From; D.TargetBone.BoneName=To;
    D.bBlendTranslation=true;D.bBlendRotation=true;D.bBlendScale=false;
   };
   Copy(Hips,Hips);
   for(const auto& L:Legs){
    // Transfer full CS transforms at unit weight. The final local-space
    // Blend handles entry and exit without shortening rigid segments.
    if(!Seed){
     Copy(L.Hip,L.Hip);Copy(L.Knee,L.Knee);Copy(L.Ankle,L.Ankle);
    }
    Copy(Seed?L.Ankle:L.Goal,L.Goal);
   }
  });
 };
 auto* Prepare=Transfer(1460,true);
 auto* Contact=Add.operator()<UAnimGraphNode_LocalToComponentSpace>(1770,0,[](auto&){});
 auto* Place=Add.operator()<UAnimGraphNode_FootPlacement>(2040,0,[&](auto& Editor){
  auto& N=Editor.Node;
  N.IKFootRootBone.BoneName=Base; N.PelvisBone.BoneName=Hips;
  // Live retarget carries no baked Nova BallSpeed curves. Use graph-derived
  // ball speed only for stationary or nearly stationary ground movement.
  N.PlantSpeedMode=EWarpingEvaluationMode::Graph;
  N.PlantSettings.LockType=EFootPlacementLockType::LockRotation;
  N.PlantSettings.DistanceToGround=8.f;
  N.PlantSettings.SpeedThreshold=120.f;
  N.PlantSettings.UnalignmentSpeedThreshold=210.f;
  N.PlantSettings.UnplantAngle=78.f;
  N.PlantSettings.UnplantRadius=18.f;
  N.PelvisSettings.MaxOffset=3.f;
  N.PelvisSettings.HorizontalRebalancingWeight=0.f;
  N.PelvisSettings.bDisablePelvisOffsetInAir=true;
  N.TraceSettings.MaxGroundPenetration=0.f;
  for(const auto& L:Legs){
   auto& Foot=N.LegDefinitions.AddDefaulted_GetRef();
   Foot.IKFootBone.BoneName=L.Goal;Foot.FKFootBone.BoneName=L.Ankle;
   Foot.BallBone.BoneName=L.Ball;Foot.NumBonesInLimb=2;
  }
 });
 auto* Solve=Add.operator()<UAnimGraphNode_LegIK>(2350,0,[&](auto& Editor){
  auto Pose=[&](FName Bone){return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Bone));};
  Editor.Node.ReachPrecision=.01f;
  for(const auto& L:Legs){
   const FTransform Foot=Pose(L.Ankle);
   const FVector Axis=Foot.InverseTransformVectorNoScale(Pose(L.Ball).GetLocation()-Foot.GetLocation()).GetAbs();
   auto& Def=Editor.Node.LegsDefinition.AddDefaulted_GetRef();
   Def.IKFootBone.BoneName=L.Goal;Def.FKFootBone.BoneName=L.Ankle;
   Def.NumBonesInLimb=2;Def.bEnableKneeTwistCorrection=true;
   Def.FootBoneForwardAxis=Axis.X>=Axis.Y&&Axis.X>=Axis.Z?EAxis::X:Axis.Y>=Axis.Z?EAxis::Y:EAxis::Z;
  }
 });
 auto* Back=Add.operator()<UAnimGraphNode_ComponentToLocalSpace>(2600,0,[](auto&){});
 auto* Restore=Transfer(2900,false);
 auto* Gate=Add.operator()<UAnimGraphNode_TwoWayBlend>(3230,0,[](auto&){});
 auto* Weight=Add.operator()<UK2Node_VariableGet>(2910,410,[](auto& Node){
  Node.VariableReference.SetSelfMember(GET_MEMBER_NAME_CHECKED(UNovaPlay,FootLockWeight5));
 });
 auto* Alpha=Gate->FindPin(TEXT("Alpha"),EGPD_Input);
 if(!Alpha||Alpha->bHidden||!Weight->GetValuePin()||
    !Graph.GetSchema()->TryCreateConnection(Weight->GetValuePin(),Alpha))return false;
 End->BreakLinkTo(Original);
 Root.NodePosX=X+3550;
 return Link(Original->GetOwningNode(),Cached)&&Link(Read(300,0),ToCS)&&Link(ToCS,Flat)&&
        Link(Flat,Local)&&Link(Local,Prepare,TEXT("A"))&&Link(Read(1140,220),Prepare,TEXT("B"))&&
        Link(Prepare,Contact)&&Link(Contact,Place)&&Link(Place,Solve)&&Link(Solve,Back)&&
        Link(Read(2570,180),Restore,TEXT("A"))&&Link(Back,Restore,TEXT("B"))&&
        Link(Read(2910,240),Gate,TEXT("A"))&&Link(Restore,Gate,TEXT("B"))&&Link(Gate,&Root);
}

static TArray<FName> DigitGroup(bool Leading)
{
 static const TCHAR* Digits[]={TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("little")};
 TArray<FName> Result;
 for(int32 Finger=Leading?0:2;Finger<(Leading?2:5);++Finger)
  for(const auto* Joint:{TEXT("base"),TEXT("mid"),TEXT("pad")})
   Result.Emplace(*FString::Printf(TEXT("%s_%s_r"),Digits[Finger],Joint));
 return Result;
}

// Follow this evaluation's upper arm. Retain the authored local wrist
// through the IK pass and layer finger recovery after FullBody44.
static bool SupportGraph(UEdGraph& Graph,UAnimGraphNode_Root& Root,USkeletalMesh& Target)
{
 const auto& Ref=Target.GetRefSkeleton();
 auto ParentIs=[&](FName Bone,FName Parent){
  const int32 Index=Ref.FindBoneIndex(Bone);
  return Index>0&&Ref.GetParentIndex(Index)==Ref.FindBoneIndex(Parent);
 };
 for(const auto* Side:{TEXT("l"),TEXT("r")}){
  const FName Arm(*(FString(TEXT("arm_"))+Side));
  const FName Elbow(*(FString(TEXT("elbow_"))+Side));
  const FName Palm(*(FString(TEXT("palm_"))+Side));
  if(!ParentIs(Arm,TEXT("chest31"))||!ParentIs(Elbow,Arm)||!ParentIs(Palm,Elbow))return false;
 }
 if(!ParentIs(TEXT("grip_r"),TEXT("palm_r")))return false;
 UEdGraphPin* End=nullptr;
 for(auto* P:Root.Pins)if(P->Direction==EGPD_Input&&P->LinkedTo.Num()==1){End=P;break;}
 if(!End)return false;
 auto* Previous=End->LinkedTo[0];
 auto* Slot=Cast<UAnimGraphNode_Slot>(Previous->GetOwningNode());
 if(!Slot||Slot->Node.SlotName!=TEXT("FullBody44"))return false;
 const int32 X=Root.NodePosX,Y=Root.NodePosY;
 auto Add=[&]<class T>(int32 DX,int32 DY,auto Configure)->T*{
  FGraphNodeCreator<T> C(Graph);
  auto* Node=C.CreateNode(false);
  Node->NodePosX=X+DX;
  Node->NodePosY=Y+DY;
  Configure(*Node);
  C.Finalize();
  return Node;
 };
 auto* ToCS=Add.operator()<UAnimGraphNode_LocalToComponentSpace>(0,0,[](auto&){});
 auto* IK=Add.operator()<UAnimGraphNode_TwoBoneIK>(300,0,[](auto& Editor){
  auto& Node=Editor.Node;
  Node.IKBone.BoneName=TEXT("palm_r");
  Node.EffectorTarget=FBoneSocketTarget(TEXT("arm_r"));
  Node.JointTarget=FBoneSocketTarget(TEXT("arm_r"));
  Node.EffectorLocationSpace=BCS_BoneSpace;
  Node.JointTargetLocationSpace=BCS_BoneSpace;
  Node.bAllowStretching=false;
  Node.bTakeRotationFromEffectorSpace=false;
  Node.bMaintainEffectorRelRot=true;
  Node.Alpha=0.f;
 });
 auto* ToLocal=Add.operator()<UAnimGraphNode_ComponentToLocalSpace>(670,0,[](auto&){});
 const auto* Schema=Graph.GetSchema();
 auto Bind=[&](FName Member,FName Input,int32 DY){
  auto* Getter=Add.operator()<UK2Node_VariableGet>(0,DY,[&](auto& Var){
   Var.VariableReference.SetSelfMember(Member);
  });
  auto* Pin=IK->FindPin(Input,EGPD_Input);
  return Pin&&!Pin->bHidden&&Getter->GetValuePin()&&Schema->TryCreateConnection(Getter->GetValuePin(),Pin);
 };
 if(!Bind(GET_MEMBER_NAME_CHECKED(UNovaPlay,SupportWrist5),TEXT("EffectorLocation"),160)||
    !Bind(GET_MEMBER_NAME_CHECKED(UNovaPlay,SupportPole5),TEXT("JointTargetLocation"),260)||
    !Bind(GET_MEMBER_NAME_CHECKED(UNovaPlay,SupportWeight5),TEXT("Alpha"),360))return false;
 auto Link=[&](UEdGraphNode* A,UEdGraphNode* B){
  for(auto* Out:A->Pins)if(Out->Direction==EGPD_Output)
   for(auto* In:B->Pins)if(In->Direction==EGPD_Input&&In->PinType==Out->PinType&&In->LinkedTo.IsEmpty())
    return Schema->TryCreateConnection(Out,In);
  return false;
 };
 End->BreakLinkTo(Previous);
 if(!Link(Slot,ToCS)||!Link(ToCS,IK)||!Link(IK,ToLocal))return false;
 UEdGraphNode* Base=ToLocal;
 for(bool Leading:{true,false}){
  const auto Bones=DigitGroup(Leading);
  for(FName Bone:Bones)if(Ref.FindBoneIndex(Bone)==INDEX_NONE)return false;
  const int32 DX=Leading?1160:1700;
  auto* Open=Add.operator()<UAnimGraphNode_LocalRefPose>(DX-250,155,[](auto&){});
  auto* Fingers=Add.operator()<UAnimGraphNode_BlendBoneByChannel>(DX,0,[&](auto& Editor){
   auto& Node=Editor.BlendNode;
   Node.TransformsSpace=BCS_BoneSpace;
   Node.Alpha=0.f;
   Node.BoneDefinitions.Reset();
   for(FName Bone:Bones){
    auto& Channel=Node.BoneDefinitions.AddDefaulted_GetRef();
    Channel.SourceBone.BoneName=Bone;
    Channel.TargetBone.BoneName=Bone;
    Channel.bBlendTranslation=false;
    Channel.bBlendRotation=true;
    Channel.bBlendScale=false;
   }
  });
  auto* Control=Add.operator()<UK2Node_VariableGet>(DX-250,260,[&](auto& Var){
   Var.VariableReference.SetSelfMember(Leading?GET_MEMBER_NAME_CHECKED(UNovaPlay,OpenLeading5):
                                             GET_MEMBER_NAME_CHECKED(UNovaPlay,OpenFollowing5));
  });
  auto ConnectPose=[&](UEdGraphNode* From,FName Input){
   auto* Pin=Fingers->FindPin(Input,EGPD_Input);
   if(!Pin||!Pin->LinkedTo.IsEmpty())return false;
   for(auto* Out:From->Pins)if(Out->Direction==EGPD_Output&&Out->PinType==Pin->PinType)
    return Schema->TryCreateConnection(Out,Pin);
   return false;
  };
  auto* Weight=Fingers->FindPin(TEXT("Alpha"),EGPD_Input);
  if(!ConnectPose(Base,TEXT("A"))||!ConnectPose(Open,TEXT("B"))||!Weight||Weight->bHidden||
     !Control->GetValuePin()||!Schema->TryCreateConnection(Control->GetValuePin(),Weight))return false;
  Base=Fingers;
 }
 if(!Link(Base,&Root))return false;
 Root.NodePosX=X+2120;
 return true;
}

bool Author(UAnimBlueprint* BP,UEdGraph* Graph,USkeletalMesh* Target,UIKRetargeter* Rig)
{
 TArray<UAnimGraphNode_Root*> Roots;
 Graph->GetNodesOfClass(Roots);
 if(Roots.Num()!=1)return false;
 BP->Modify();
 Graph->Modify();
 BP->SetPreviewMesh(Target);
 // This graph is generator-owned and contains only the retarget node and
 // existing Nova slots. Never alter the sample graph, mesh or retargeter.
 TArray<UEdGraphNode*> Previous;
 Graph->GetNodesOfClass(Previous);
 for(auto* N:Previous)if(N!=Roots[0])Graph->RemoveNode(N);
 Roots[0]->NodePosX=-1690;
 Roots[0]->NodePosY=0;
 FGraphNodeCreator<UAnimGraphNode_RetargetPoseFromMesh> Creator(*Graph);
 auto* Live=Creator.CreateNode(false);
 Live->NodePosX=-2100;
 Live->NodePosY=0;
 // The editor node's private UPROPERTY must be initialized before it
 // allocates asset-specific pins and validates its source selection.
 const auto* Field=FindFProperty<FStructProperty>(Live->GetClass(),TEXT("Node"));
 if(!Field||Field->Struct!=FLive::StaticStruct())return false;
 auto* Data=Field->ContainerPtrToValuePtr<FLive>(Live);
 Data->RetargetFrom=ERetargetSourceMode::ParentSkeletalMeshComponent;
 Data->IKRetargeterAsset=Rig;
 Data->MaxLOD=-1;
 Data->MaxLODForIK=-1;
 Data->bUseCustomOverrideSets=false;
 Data->bSuppressWarnings=false;
 Creator.Finalize();
 bool Linked=false;
 for(auto* Out:Live->Pins)if(Out->Direction==EGPD_Output)
  for(auto* In:Roots[0]->Pins)if(In->Direction==EGPD_Input&&In->PinType==Out->PinType&&In->LinkedTo.IsEmpty())
   Linked=Graph->GetSchema()->TryCreateConnection(Out,In);
 if(!Linked||!ContactGraph(*Graph,*Roots[0],*Target)||
    !UGasPort5::PrepareGraph(BP)||!SupportGraph(*Graph,*Roots[0],*Target))return false;
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
 FKismetEditorUtilities::CompileBlueprint(BP,EBlueprintCompileOptions::SkipGarbageCollection);
 BP->MarkPackageDirty();
 return BP->Status==BS_UpToDate||BP->Status==BS_UpToDateWithWarnings;
}

bool Check(UAnimBlueprint* BP,UEdGraph* Graph,UIKRetargeter* Rig)
{
 if(!BP->GeneratedClass||!BP->GeneratedClass->IsChildOf(UNovaPlay::StaticClass())||BP->Status==BS_Error)return false;
 TArray<UAnimGraphNode_SaveCachedPose*> Saved;
 TArray<UAnimGraphNode_UseCachedPose*> Reads;
 TArray<UAnimGraphNode_Slot*> Slots;
 TArray<UAnimGraphNode_LayeredBoneBlend*> Layers;
 Graph->GetNodesOfClass(Saved);
 Graph->GetNodesOfClass(Reads);
 Graph->GetNodesOfClass(Slots);
 Graph->GetNodesOfClass(Layers);
 if(Saved.Num()!=2||Reads.Num()!=6||Slots.Num()!=2||Layers.Num()!=2)return false;
 TSet<FString> CacheNames;
 for(auto* Cache:Saved){
  int32 Count=0;
  for(auto* Reader:Reads)if(Reader->SaveCachedPoseNode.Get()==Cache)++Count;
  if(Cache->CacheName==TEXT("LiveRetargetBeforePlacement5")){if(Count!=4)return false;}
  else if(Cache->CacheName==TEXT("NovaLocomotionBeforeHands5")){if(Count!=2)return false;}
  else return false;
  CacheNames.Add(Cache->CacheName);
 }
 if(CacheNames.Num()!=2)return false;
 TSet<FName> Names;
 for(const auto* Slot:Slots)Names.Add(Slot->Node.SlotName);
 if(!Names.Contains(TEXT("Hands44"))||!Names.Contains(TEXT("FullBody44")))return false;
 const auto* Class=IAnimClassInterface::GetFromClass(BP->GeneratedClass);
 if(!Class)return false;
 const auto* CDO=BP->GeneratedClass->GetDefaultObject();
 int32 Retargets=0,SlotCount=0,SupportCount=0,Placement=0,FootSolve=0,Seeds=0,Restores=0,Flat=0;
 int32 LeadingCount=0,FollowingCount=0;
 for(const auto* Prop:Class->GetAnimNodeProperties()){
  if(Prop->Struct==FAnimNode_Slot::StaticStruct())++SlotCount;
  if(Prop->Struct==FAnimNode_ModifyBone::StaticStruct()){
   const auto& N=*Prop->ContainerPtrToValuePtr<FAnimNode_ModifyBone>(CDO);
   if(N.BoneToModify.BoneName!=TEXT("base31")||N.RotationSpace!=BCS_ComponentSpace||
      N.RotationMode!=BMM_Replace||!N.Rotation.IsNearlyZero())return false;
   ++Flat;
  }
  if(Prop->Struct==FAnimNode_BlendBoneByChannel::StaticStruct()){
   const auto& N=*Prop->ContainerPtrToValuePtr<FAnimNode_BlendBoneByChannel>(CDO);
   if(N.TransformsSpace==BCS_BoneSpace){
    const bool Leading=N.BoneDefinitions.Num()==6;
    const auto Expected=DigitGroup(Leading);
    if(N.BoneDefinitions.Num()!=Expected.Num())return false;
    for(int32 I=0;I<Expected.Num();++I){
     const auto& Channel=N.BoneDefinitions[I];
     if(Channel.SourceBone.BoneName!=Expected[I]||Channel.TargetBone.BoneName!=Expected[I]||
        Channel.bBlendTranslation||Channel.bBlendScale||!Channel.bBlendRotation)return false;
    }
    if(Leading)++LeadingCount;else ++FollowingCount;
    continue;
   }
   if(N.TransformsSpace!=BCS_ComponentSpace||N.Alpha!=1.f)return false;
   if(N.BoneDefinitions.Num()==3)++Seeds;
   else if(N.BoneDefinitions.Num()==9)++Restores;
   else return false;
  }
  if(Prop->Struct==FAnimNode_FootPlacement::StaticStruct()){
   const auto& N=*Prop->ContainerPtrToValuePtr<FAnimNode_FootPlacement>(CDO);
   if(N.PlantSpeedMode!=EWarpingEvaluationMode::Graph||N.PlantSettings.LockType!=EFootPlacementLockType::LockRotation||
      N.IKFootRootBone.BoneName!=TEXT("base31")||N.PelvisBone.BoneName!=TEXT("hips31")||
      N.LegDefinitions.Num()!=2||N.LegDefinitions[0].IKFootBone.BoneName!=TEXT("VB NovaFoot_L")||
      N.LegDefinitions[1].IKFootBone.BoneName!=TEXT("VB NovaFoot_R"))return false;
   ++Placement;
  }
  if(Prop->Struct==FAnimNode_LegIK::StaticStruct()){
   const auto& N=*Prop->ContainerPtrToValuePtr<FAnimNode_LegIK>(CDO);
   if(N.LegsDefinition.Num()!=2||N.LegsDefinition[0].FKFootBone.BoneName!=TEXT("ankle_l")||
      N.LegsDefinition[1].FKFootBone.BoneName!=TEXT("ankle_r"))return false;
   ++FootSolve;
  }
  if(Prop->Struct==FAnimNode_TwoBoneIK::StaticStruct()){
   const auto& IK=*Prop->ContainerPtrToValuePtr<FAnimNode_TwoBoneIK>(CDO);
   if(IK.IKBone.BoneName!=TEXT("palm_r")||IK.bAllowStretching||
      IK.EffectorLocationSpace!=BCS_BoneSpace||IK.EffectorTarget.BoneReference.BoneName!=TEXT("arm_r")||
      IK.JointTargetLocationSpace!=BCS_BoneSpace||IK.JointTarget.BoneReference.BoneName!=TEXT("arm_r")||
      IK.bTakeRotationFromEffectorSpace||!IK.bMaintainEffectorRelRot)return false;
   ++SupportCount;
  }
  if(Prop->Struct!=FLive::StaticStruct())continue;
  const auto* Node=Prop->ContainerPtrToValuePtr<FLive>(CDO);
  if(Node->IKRetargeterAsset!=Rig||Node->RetargetFrom!=ERetargetSourceMode::ParentSkeletalMeshComponent||
     Node->MaxLOD!=-1||Node->MaxLODForIK!=-1||Node->bUseCustomOverrideSets||Node->bSuppressWarnings)return false;
  ++Retargets;
 }
 UE_LOG(LogTemp,Display,TEXT("GAS5 live parent retargets=%d slots=%d cached inputs=%d support=%d"),Retargets,SlotCount,Reads.Num(),SupportCount);
 return LeadingCount==1&&FollowingCount==1&&
        Retargets==1&&SlotCount==2&&SupportCount==1&&Flat==1&&Seeds==1&&Restores==1&&Placement==1&&FootSolve==1;
}
}

bool URetargetGraph5::BuildLive(UAnimBlueprint* Blueprint,USkeletalMesh* Target,UIKRetargeter* Rig,bool VerifyOnly)
{
 if(!IsRunningCommandlet()||!Blueprint||!Target||!Rig||Blueprint->ParentClass!=UNovaPlay::StaticClass()||
    Blueprint->GetOutermost()->GetName()!=TEXT("/Game/Zero/GAS5/ABP_NovaLive5")||
    Rig->GetOutermost()->GetName()!=TEXT("/Game/Zero/GAS5/RTG_NovaLive5")||
    !Target->GetSkeleton()||Blueprint->TargetSkeleton!=Target->GetSkeleton()||
    !Rig->GetIKRig(ERetargetSourceOrTarget::Source)||!Rig->GetIKRig(ERetargetSourceOrTarget::Target))return false;
 for(UEdGraph* Graph:Blueprint->FunctionGraphs)if(Graph&&Graph->GetFName()==TEXT("AnimGraph")){
  if(!VerifyOnly&&!RetargetGraph5::Author(Blueprint,Graph,Target,Rig))return false;
  return RetargetGraph5::Check(Blueprint,Graph,Rig);
 }
 return false;
}
#endif
