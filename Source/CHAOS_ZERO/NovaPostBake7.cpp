#include "NovaPost7.h"
#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_Root.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

bool UNovaPost7::AuthorActions(UAnimSequence* Clip, USkeletalMesh* Mesh, const TArray<FName>& Tracks, const TArray<FQuat>& Keys)
{
 constexpr int Samples=8*61;
 if(!IsRunningCommandlet()||!Clip||!Mesh||Clip->GetSkeleton()!=Mesh->GetSkeleton()||
    Clip->GetPathName()!=TEXT("/Game/MetaHuman6/Native7/A_Nova7Actions.A_Nova7Actions")||
    Tracks.Num()!=53||Keys.Num()!=Samples*Tracks.Num())return false;
 const auto& Ref=Mesh->GetRefSkeleton();
 TSet<FName> Seen;
 for(FName Track:Tracks){
  if(Seen.Contains(Track)||Ref.FindBoneIndex(Track)==INDEX_NONE)return false;
  Seen.Add(Track);
 }
 for(const auto& Key:Keys)if(Key.ContainsNaN()||!Key.IsNormalized())return false;
 auto& Controller=Clip->GetController();
 Controller.OpenBracket(FText::FromString(TEXT("Nova upper body actions")),false);
 Controller.RemoveAllBoneTracks(false);
 Controller.SetNumberOfFrames(FFrameNumber(3),false);
 Controller.SetFrameRate(FFrameRate(30,1),false);
 Controller.SetNumberOfFrames(FFrameNumber(Samples-1),false);
 bool Ok=true;
 for(int32 I=0;I<Tracks.Num();++I){
  const FName Track=Tracks[I];
  const auto& Reference=Ref.GetRefBonePose()[Ref.FindBoneIndex(Track)];
  TArray<FVector> Positions,Scales;
  Positions.Init(Reference.GetTranslation(),Samples);
  Scales.Init(Reference.GetScale3D(),Samples);
  TArray<FQuat> Rotations;
  Rotations.Append(Keys.GetData()+I*Samples,Samples);
  Ok=Controller.AddBoneCurve(Track,false)&&Controller.SetBoneTrackKeys(Track,Positions,Rotations,Scales,false)&&Ok;
 }
 Controller.NotifyPopulated();
 Controller.CloseBracket(false);
 return Ok;
}


// Work only on the two owned, already retargeted editor sequences. Joint
// angles are measured in forearm space, independent of the CMC trajectory.
// No pose processing occurs in a cooked build.
bool UNovaPost7::RefineStep(UAnimSequence* Clip,USkeletalMesh* Mesh)
{
 if(!IsRunningCommandlet()||!Clip||!Mesh||Clip->GetSkeleton()!=Mesh->GetSkeleton())return false;
 const auto Name=Clip->GetPathName();
 if(Name!=TEXT("/Game/MetaHuman6/Native7/Clips/NovaPitch44.NovaPitch44")&&
    Name!=TEXT("/Game/MetaHuman6/Native7/Clips/NovaOrbit5.NovaOrbit5"))return false;
 const auto* Model=Clip->GetDataModel();
 if(!Model||Model->GetNumberOfKeys()<119||Model->GetNumberOfKeys()>122)return false;
 const auto& Ref=Mesh->GetRefSkeleton();
 struct FChannel7{
  FName Bone;
  TArray<FVector> Positions,Scales;
  TArray<FQuat> Rotations;
 } Channels[2];
 for(int I=0;I<2;++I){
  auto& Channel=Channels[I];
  Channel.Bone=I?TEXT("hand_r"):TEXT("hand_l");
  const int Metacarpal=Ref.FindBoneIndex(I?TEXT("middle_metacarpal_r"):TEXT("middle_metacarpal_l"));
  const int Knuckle=Ref.FindBoneIndex(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
  if(Metacarpal==INDEX_NONE||Knuckle==INDEX_NONE||!Model->IsValidBoneTrackName(Channel.Bone))return false;
  const auto& Bind=Ref.GetRefBonePose();
  const FVector PalmAxis=Bind[Metacarpal].TransformPosition(Bind[Knuckle].GetTranslation()).GetSafeNormal();
  TArray<FTransform> Keys;
  Model->GetBoneTrackTransforms(Channel.Bone,Keys);
  if(Keys.Num()!=Model->GetNumberOfKeys()||PalmAxis.IsNearlyZero())return false;
  double Peak=0.;
  for(const auto& Key:Keys){
   const FVector LongAxis=Key.GetTranslation().GetSafeNormal();
   if(LongAxis.IsNearlyZero())return false;
   const FQuat Original=Key.GetRotation();
   const FVector Direction=Original.RotateVector(PalmAxis);
   const double Arc=FMath::Acos(FMath::Clamp(Direction|LongAxis,-1.,1.));
   Peak=FMath::Max(Peak,FMath::RadiansToDegrees(Arc));
   // Ease compression across the final few degrees of travel. Keep axial
   // twist and finger articulation, including the held stone, unchanged.
   const double Start=FMath::DegreesToRadians(20.);
   const double Range=FMath::DegreesToRadians(4.);
   const double Target=Arc<=Start?Arc:Start+Range*(1.-FMath::Exp((Start-Arc)/Range));
   FQuat Q=Original;
   if(Arc>Start){
    const FQuat Toward=FQuat::FindBetweenNormals(Direction,LongAxis);
    Q=(FQuat::Slerp(FQuat::Identity,Toward,(Arc-Target)/Arc)*Original).GetNormalized();
   }
   if(!Channel.Rotations.IsEmpty())Q.EnforceShortestArcWith(Channel.Rotations.Last());
   Channel.Rotations.Add(Q);
   Channel.Positions.Add(Key.GetTranslation());
   Channel.Scales.Add(Key.GetScale3D());
  }
  UE_LOG(LogTemp,Display,TEXT("WO7_CLIP %s %s %d keys peak %.3f"),*Name,*Channel.Bone.ToString(),Keys.Num(),Peak);
 }
 auto& Editor=Clip->GetController();
 Editor.OpenBracket(FText::FromString(TEXT("Refine wrist arc")),false);
 bool Ok=true;
 for(auto& Track:Channels){
  Ok=Editor.SetBoneTrackKeys(Track.Bone,Track.Positions,Track.Rotations,Track.Scales,false)&&Ok;
 }
 Editor.NotifyPopulated();
 Editor.CloseBracket(false);
 return Ok;
}

namespace PostAuthor7
{
template<class T> T* Add(UEdGraph& G,int X,int Y)
{
 FGraphNodeCreator<T> Make(G);
 T* Node=Make.CreateNode(false);
 Node->NodePosX=X;
 Node->NodePosY=Y;
 Make.Finalize();
 return Node;
}
UEdGraphPin* Pin(UEdGraphNode* Node,EEdGraphPinDirection D,const UEdGraphPin* Pattern)
{
 for(auto* P:Node->Pins)if(P->Direction==D&&(!Pattern||Pattern->PinType==P->PinType))return P;
 return nullptr;
}
bool Wire(UEdGraphPin* A,UEdGraphPin* B)
{
 return A&&B&&A->GetOwningNode()->GetSchema()->TryCreateConnection(A,B);
}
UEdGraphPin* Read(UEdGraph& G,int X,int Y,FName Prop)
{
 FGraphNodeCreator<UK2Node_VariableGet> Make(G);
 auto* Node=Make.CreateNode(false);
 Node->NodePosX=X;
 Node->NodePosY=Y;
 Node->VariableReference.SetSelfMember(Prop);
 Make.Finalize();
 return Node->GetValuePin();
}
}

bool UNovaPost7::BindActions(UAnimBlueprint* GraphAsset,UAnimSequence* Clip)
{
 using namespace PostAuthor7;
 if(!IsRunningCommandlet()||!GraphAsset||!Clip||GraphAsset->TargetSkeleton!=Clip->GetSkeleton()||
    GraphAsset->ParentClass!=StaticClass()||
    GraphAsset->GetName()!=TEXT("ABP_Nova7Post"))return false;
 for(UEdGraph* G:GraphAsset->FunctionGraphs){
  if(!G||G->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  G->GetNodesOfClass(Roots);
  if(Roots.Num()!=1||G->Nodes.Num()!=1)return false;
  auto* Output=Pin(Roots[0],EGPD_Input,nullptr);
  auto* Linked=Add<UAnimGraphNode_LinkedInputPose>(*G,-1520,0);
  auto* Previous=Pin(Linked,EGPD_Output,Output);
  for(int Side=0;Side<2;++Side){
   const int X=-1170+Side*570;
   auto* Sample=Add<UAnimGraphNode_SequenceEvaluator>(*G,X-260,260+Side*300);
   Sample->Node.SetSequence(Clip);
   Sample->Node.SetShouldLoop(false);
   Sample->Node.SetTeleportToExplicitTime(true);
   auto* Blend=Add<UAnimGraphNode_LayeredBoneBlend>(*G,X,0);
   if(Blend->Node.LayerSetup.Num()!=1)return false;
   Blend->Node.bMeshSpaceRotationBlend=true;
   Blend->Node.bUpdateBasePoseFirst=true;
   Blend->Node.CurveBlendOption=ECurveBlendOption::UseBasePose;
   auto& Branch=Blend->Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
   Branch.BoneName=Side?TEXT("clavicle_r"):TEXT("clavicle_l");
   Branch.BlendDepth=1;
   if(!Wire(Previous,Blend->FindPin(TEXT("BasePose"),EGPD_Input))||
      !Wire(Pin(Sample,EGPD_Output,Output),Blend->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
      !Wire(Read(*G,X-520,310+Side*300,TEXT("Phase7")),Sample->FindPin(TEXT("ExplicitTime"),EGPD_Input))||
      !Wire(Read(*G,X-240,155,Side?TEXT("Right7"):TEXT("Left7")),Blend->FindPin(TEXT("BlendWeights_0"),EGPD_Input)))return false;
   Previous=Pin(Blend,EGPD_Output,Output);
  }
  if(!Wire(Previous,Output))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GraphAsset);
  FKismetEditorUtilities::CompileBlueprint(GraphAsset);
  return GraphAsset->Status==BS_UpToDate||GraphAsset->Status==BS_UpToDateWithWarnings;
 }
 return false;
}

bool UNovaPost7::AddMovement(UAnimBlueprint* GraphAsset,UAnimSequence* Stone,UAnimSequence* Orbit)
{
 using namespace PostAuthor7;
 if(!IsRunningCommandlet()||!GraphAsset||!Stone||!Orbit||
    GraphAsset->ParentClass!=StaticClass()||GraphAsset->GetName()!=TEXT("ABP_Nova7Post")||
    GraphAsset->TargetSkeleton!=Stone->GetSkeleton()||GraphAsset->TargetSkeleton!=Orbit->GetSkeleton())return false;
 for(UEdGraph* G:GraphAsset->FunctionGraphs){
  if(!G||G->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  TArray<UAnimGraphNode_SequenceEvaluator*> Samples;
  G->GetNodesOfClass(Roots);
  G->GetNodesOfClass(Samples);
  if(Roots.Num()!=1||Samples.Num()!=2)return false;
  auto* Output=Pin(Roots[0],EGPD_Input,nullptr);
  if(!Output||Output->LinkedTo.Num()!=1)return false;
  auto* Previous=Output->LinkedTo[0];
  Output->BreakLinkTo(Previous);
  Roots[0]->NodePosX=1160;
  for(int Index=0;Index<2;++Index){
   const int X=Index*570;
   auto* Eval=Add<UAnimGraphNode_SequenceEvaluator>(*G,X-260,320+Index*330);
   Eval->Node.SetSequence(Index?Orbit:Stone);
   Eval->Node.SetShouldLoop(false);
   Eval->Node.SetTeleportToExplicitTime(true);
   auto* Layer=Add<UAnimGraphNode_LayeredBoneBlend>(*G,X,0);
   if(Layer->Node.LayerSetup.Num()!=1)return false;
   Layer->Node.bUpdateBasePoseFirst=true;
   Layer->Node.bMeshSpaceRotationBlend=false;
   Layer->Node.CurveBlendOption=ECurveBlendOption::UseBasePose;
   const auto Filter=[&](FName Joint,int Depth){
    auto& Branch7=Layer->Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
    Branch7.BoneName=Joint;
    Branch7.BlendDepth=Depth;
   };
   // Preserve the animated glove articulation in wrist-local space. The
   // original step and recovery include a different, legacy finger skeleton.
   Filter(TEXT("pelvis"),1);
   for(const TCHAR* Suffix:{TEXT("_l"),TEXT("_r")}){
    for(const TCHAR* Digit:{TEXT("thumb_01"),TEXT("index_metacarpal"),TEXT("middle_metacarpal"),
           TEXT("ring_metacarpal"),TEXT("pinky_metacarpal")}){
     Filter(FName(*(FString(Digit)+Suffix)),-1);
    }
   }
   if(!Wire(Previous,Layer->FindPin(TEXT("BasePose"),EGPD_Input))||
      !Wire(Pin(Eval,EGPD_Output,Output),Layer->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
      !Wire(Read(*G,X-480,360+Index*330,TEXT("BodyTime7")),Eval->FindPin(TEXT("ExplicitTime"),EGPD_Input))||
      !Wire(Read(*G,X-215,180,Index?TEXT("BodyOrbit7"):TEXT("BodyStone7")),Layer->FindPin(TEXT("BlendWeights_0"),EGPD_Input)))return false;
   Previous=Pin(Layer,EGPD_Output,Output);
  }
  if(!Wire(Previous,Output))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GraphAsset);
  FKismetEditorUtilities::CompileBlueprint(GraphAsset);
  return GraphAsset->Status==BS_UpToDate||GraphAsset->Status==BS_UpToDateWithWarnings;
 }
 return false;
}

// Four installed GAS sequences are compatible with Nova's skeleton. The
// final blend begins at the pelvis. Capsule motion stays under CMC.
bool UNovaPost7::AddRise(UAnimBlueprint* Blueprint,const TArray<UAnimSequence*>& Clips)
{
 using namespace PostAuthor7;
 if(!IsRunningCommandlet()||!Blueprint||Blueprint->ParentClass!=StaticClass()||
    (Blueprint->GetName()!=TEXT("ABP_Nova7Recover")&&Blueprint->GetName()!=TEXT("ABP_Nova7Stable")&&
     Blueprint->GetName()!=TEXT("ABP_Nova7Contact")&&Blueprint->GetName()!=TEXT("ABP_Nova7Balance")&&
     Blueprint->GetName()!=TEXT("ABP_Nova7Rise"))||
    Clips.Num()!=4)return false;
 const TCHAR* Labels[]={TEXT("B"),TEXT("F"),TEXT("L"),TEXT("R")};
 for(int I=0;I<4;++I){
  const FString Expected=FString(TEXT("M_ragdoll_getup_stand_"))+Labels[I];
  if(!Clips[I]||Clips[I]->GetName()!=Expected||!Clips[I]->GetSkeleton()||
     Clips[I]->GetSkeleton()->GetName()!=TEXT("SK_UEFN_Mannequin"))return false;
 }
 for(UEdGraph* G:Blueprint->FunctionGraphs){
  if(!G||G->GetFName()!=TEXT("AnimGraph"))continue;
  TArray<UAnimGraphNode_Root*> Roots;
  TArray<UAnimGraphNode_SequenceEvaluator*> Samples;
  G->GetNodesOfClass(Roots);
  G->GetNodesOfClass(Samples);
  if(Roots.Num()!=1||Samples.Num()!=4)return false;
  UEdGraphPin* Output=Pin(Roots[0],EGPD_Input,nullptr);
  if(!Output||Output->LinkedTo.Num()!=1)return false;
  auto* Previous=Output->LinkedTo[0];
  Output->BreakLinkTo(Previous);
  const int X0=Roots[0]->NodePosX+400;
  Roots[0]->NodePosX=X0+2580;
  for(int I=0;I<4;++I){
   const int X=X0+I*620;
   auto* Sample=Add<UAnimGraphNode_SequenceEvaluator>(*G,X-260,375);
   Sample->Node.SetSequence(Clips[I]);
   Sample->Node.SetShouldLoop(false);
   Sample->Node.SetTeleportToExplicitTime(true);
   auto* Layer=Add<UAnimGraphNode_LayeredBoneBlend>(*G,X,0);
   if(Layer->Node.LayerSetup.Num()!=1)return false;
   Layer->Node.bUpdateBasePoseFirst=true;
   Layer->Node.bMeshSpaceRotationBlend=false;
   Layer->Node.CurveBlendOption=ECurveBlendOption::UseBasePose;
   auto& Filter=Layer->Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
   Filter.BoneName=TEXT("pelvis");
   Filter.BlendDepth=1;
   const FName Weight(*FString::Printf(TEXT("Rise%s7"),Labels[I]));
   if(!Wire(Previous,Layer->FindPin(TEXT("BasePose"),EGPD_Input))||
      !Wire(Pin(Sample,EGPD_Output,Output),Layer->FindPin(TEXT("BlendPoses_0"),EGPD_Input))||
      !Wire(Read(*G,X-500,403,TEXT("RiseTime7")),Sample->FindPin(TEXT("ExplicitTime"),EGPD_Input))||
      !Wire(Read(*G,X-260,175,Weight),Layer->FindPin(TEXT("BlendWeights_0"),EGPD_Input)))return false;
   Previous=Pin(Layer,EGPD_Output,Output);
  }
  if(!Wire(Previous,Output))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
  FKismetEditorUtilities::CompileBlueprint(Blueprint);
  return Blueprint->Status==BS_UpToDate||Blueprint->Status==BS_UpToDateWithWarnings;
 }
 return false;
}

#endif
