#include "NovaFace6.h"
#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_RigLogic.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace NovaRigBake6
{
template<class Node>
Node* Add(UEdGraph& Graph,int32 X)
{
 FGraphNodeCreator<Node> Builder(Graph);
 Node* Item=Builder.CreateNode(false);
 Item->NodePosX=X;
 Item->NodePosY=0;
 Builder.Finalize();
 return Item;
}
bool Connect(UEdGraphNode* From,UEdGraphNode* To)
{
 for(auto* Out:From->Pins)if(Out->Direction==EGPD_Output)
  for(auto* In:To->Pins)if(In->Direction==EGPD_Input&&Out->PinType==In->PinType)
   return From->GetSchema()->TryCreateConnection(Out,In);
 return false;
}
}

bool UNovaFace6::BuildFaceGraph(UAnimBlueprint* Blueprint)
{
 if(!IsRunningCommandlet()||!Blueprint||!Blueprint->TargetSkeleton||
    Blueprint->GetPathName()!=TEXT("/Game/MetaHuman6/Rigs/ABP_NovaRig6.ABP_NovaRig6")||
    Blueprint->TargetSkeleton->GetReferenceSkeleton().FindBoneIndex(TEXT("FACIAL_C_FacialRoot"))<0)return false;
 for(UEdGraph* Graph:Blueprint->FunctionGraphs){
  if(!Graph||Graph->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  Graph->GetNodesOfClass(Roots);
  if(Roots.Num()!=1||Graph->Nodes.Num()!=1)return false;
  auto* Input=NovaRigBake6::Add<UAnimGraphNode_LinkedInputPose>(*Graph,-640);
  auto* Face=NovaRigBake6::Add<UAnimGraphNode_RigLogic>(*Graph,-315);
  if(!NovaRigBake6::Connect(Input,Face)||!NovaRigBake6::Connect(Face,Roots[0]))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
  FKismetEditorUtilities::CompileBlueprint(Blueprint);
  return Blueprint->Status==BS_UpToDate||Blueprint->Status==BS_UpToDateWithWarnings;
 }
 return false;
}
#endif
