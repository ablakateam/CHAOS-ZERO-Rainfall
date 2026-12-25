#include "GasPort5.h"
#if WITH_EDITOR
#include "NovaPlay.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "K2Node_VariableGet.h"

namespace NovaSlots5
{
template<class T> T* Add(UEdGraph& Graph, int32 X, int32 Y)
{
 FGraphNodeCreator<T> Creator(Graph);
 T* N=Creator.CreateNode(false);
 N->NodePosX=X;
 N->NodePosY=Y;
 Creator.Finalize();
 return N;
}

UEdGraphPin* Pose(UEdGraphNode* N, EEdGraphPinDirection Dir, UEdGraphPin* Template)
{
 for(auto* P:N->Pins)
  if(P->Direction==Dir && P->PinType==Template->PinType && P->LinkedTo.IsEmpty())return P;
 return nullptr;
}

void Branch(UAnimGraphNode_LayeredBoneBlend& Layer,FName Bone,int32 Depth)
{
 auto& Filter=Layer.Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
 Filter.BoneName=Bone;
 Filter.BlendDepth=Depth;
}
}

// Keep Epic's entire locomotion chain (including the foot solve) upstream of
// the two item montages. Never replace the sample's own slot or cached poses.
bool UGasPort5::PrepareGraph(UAnimBlueprint* BP)
{
 using namespace NovaSlots5;
 if(!BP||!BP->TargetSkeleton||!IsRunningCommandlet())return false;
 const FName WeightName=GET_MEMBER_NAME_CHECKED(UNovaPlay,NovaCarryWeight5);
 if(!BP->ParentClass||!BP->ParentClass->IsChildOf(UNovaPlay::StaticClass())){
  UE_LOG(LogTemp,Error,TEXT("NovaSlots5 requires a UNovaPlay-derived parent for %s"),*WeightName.ToString());
  return false;
 }
 const auto& Ref=BP->TargetSkeleton->GetReferenceSkeleton();
 for(const auto* Suffix:{TEXT("_l"),TEXT("_r")}){
  const int32 Arm=Ref.FindBoneIndex(FName(*(FString(TEXT("arm"))+Suffix)));
  const int32 Elbow=Ref.FindBoneIndex(FName(*(FString(TEXT("elbow"))+Suffix)));
  const int32 Palm=Ref.FindBoneIndex(FName(*(FString(TEXT("palm"))+Suffix)));
  if(Arm<0||Elbow<0||Palm<0||Ref.GetDepthBetweenBones(Elbow,Arm)<1||Ref.GetDepthBetweenBones(Palm,Elbow)<1){
   UE_LOG(LogTemp,Error,TEXT("NovaSlots5 missing arm to palm hierarchy %s"),Suffix);
   return false;
  }
 }
 for(UEdGraph* Graph:BP->FunctionGraphs){
  if(!Graph||Graph->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  Graph->GetNodesOfClass(Roots);
  if(Roots.Num()!=1)return false;
  auto* Root=Roots[0];
  UEdGraphPin* Output=nullptr;
  for(auto* P:Root->Pins)if(P->Direction==EGPD_Input&&P->LinkedTo.Num()==1){Output=P;break;}
  if(!Output)return false;
  auto* Locomotion=Output->LinkedTo[0];
  const int32 X=Root->NodePosX, Y=Root->NodePosY;
  // One saved result, shared by the grip base and moving upper arms. Keep
  // the original graph (and the sample's own caches) evaluated once.
  const FString CacheName=TEXT("NovaLocomotionBeforeHands5");
  TArray<UAnimGraphNode_SaveCachedPose*> Existing;
  Graph->GetNodesOfClass(Existing);
  for(auto* Node:Existing)if(Node->CacheName==CacheName)return false;
  auto* Saved=Add<UAnimGraphNode_SaveCachedPose>(*Graph,X,Y);
  Saved->CacheName=CacheName;
  auto* Base=Add<UAnimGraphNode_UseCachedPose>(*Graph,X+350,Y);
  Base->SaveCachedPoseNode=Saved;
  auto* Swing=Add<UAnimGraphNode_UseCachedPose>(*Graph,X+710,Y+270);
  Swing->SaveCachedPoseNode=Saved;
  auto* Hands=Add<UAnimGraphNode_Slot>(*Graph,X+350,Y+180);
  Hands->Node.SlotName=TEXT("Hands44");
  auto* Layer=Add<UAnimGraphNode_LayeredBoneBlend>(*Graph,X+710,Y);
  if(Layer->Node.LayerSetup.Num()!=1||Layer->Node.BlendWeights.Num()!=1)return false;
  Layer->Node.BlendWeights[0]=1.f;
  // Only the live rig supplies calibrated ancestor keys for the hand layer.
  // Keep the elbow arc stable while the locomotion spine leans into a run.
  Layer->Node.bMeshSpaceRotationBlend=BP->GetName()==TEXT("ABP_NovaLive5");
  auto* Carry=Add<UAnimGraphNode_LayeredBoneBlend>(*Graph,X+1080,Y);
  if(Carry->Node.LayerSetup.Num()!=1||Carry->Node.BlendWeights.Num()!=1)return false;
  // At equal weights the cache updates the first consumer. Pass the
  // full root-motion context from the base before the arm-only overlay.
  Carry->Node.bUpdateBasePoseFirst=true;
  Carry->Node.CurveBlendOption=ECurveBlendOption::UseBasePose;
  for(const auto* Arm:{TEXT("arm_l"),TEXT("arm_r")}){
   Branch(*Layer,Arm,1);
   Branch(*Carry,Arm,1);
  }
  // A negative branch removes the palm and all its descendants from
  // the swing mask. Local wrist/finger transforms always come from Hands44.
  Branch(*Carry,TEXT("palm_l"),-1);
  Branch(*Carry,TEXT("palm_r"),-1);
  FGraphNodeCreator<UK2Node_VariableGet> Creator(*Graph);
  auto* Weight=Creator.CreateNode(false);
  Weight->NodePosX=X+710;
  Weight->NodePosY=Y+410;
  Weight->VariableReference.SetSelfMember(WeightName);
  Creator.Finalize();
  auto* Full=Add<UAnimGraphNode_Slot>(*Graph,X+1440,Y);
  Full->Node.SlotName=TEXT("FullBody44");
  Full->Node.bAlwaysUpdateSourcePose=true;
  const auto* Schema=Graph->GetSchema();
  auto Wire=[Schema](UEdGraphPin* From,UEdGraphPin* To){
   return From&&To&&Schema->TryCreateConnection(From,To);
  };
  if(!Wire(Weight->GetValuePin(),Carry->FindPin(TEXT("BlendWeights_0"),EGPD_Input))||
     !Wire(Pose(Base,EGPD_Output,Output),Layer->FindPin(TEXT("BasePose"),EGPD_Input))||
     !Wire(Pose(Hands,EGPD_Output,Output),Layer->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
     !Wire(Pose(Layer,EGPD_Output,Output),Carry->FindPin(TEXT("BasePose"),EGPD_Input))||
     !Wire(Pose(Swing,EGPD_Output,Output),Carry->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
     !Wire(Pose(Carry,EGPD_Output,Output),Pose(Full,EGPD_Input,Output))){
   UE_LOG(LogTemp,Error,TEXT("NovaSlots5 failed to bind the arm overlay"));
   return false;
  }
  auto* SaveInput=Pose(Saved,EGPD_Input,Output);
  auto* Result=Pose(Full,EGPD_Output,Output);
  if(!SaveInput||!Result)return false;
  Output->BreakLinkTo(Locomotion);
  if(!Wire(Locomotion,SaveInput)||!Wire(Result,Output)){
   if(SaveInput->LinkedTo.Contains(Locomotion))Locomotion->BreakLinkTo(SaveInput);
   Wire(Locomotion,Output);
   return false;
  }
  Root->NodePosX=X+1790;
  return true;
 }
 return false;
}
#endif
