#include "GasPort5Graph.h"
#if WITH_EDITOR
#include "GasPort5.h"
#include "NovaPlay.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendProfile.h"
#include "Animation/BlendSpace.h"
#include "Animation/BoneReference.h"
#include "Animation/MirrorDataTable.h"
#include "Animation/Skeleton.h"
#include "AnimationBlueprintLibrary.h"
#include "AnimationRuntime.h"
#include "AnimGraph/AnimGraphNode_FootPlacement.h"
#include "AnimGraph/AnimGraphNode_OrientationWarping.h"
#include "AnimGraph/AnimGraphNode_StrideWarping.h"
#include "AnimGraphNode_LegIK.h"
#include "AnimGraphNode_ResetRoot.h"
#include "AnimGraphNode_Slot.h"
#include "AssetCompilingManager.h"
#include "Chooser.h"
#include "ChooserPropertyAccess.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "PoseSearch/PoseSearchAnimNotifies.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchDerivedData.h"
#include "PoseSearch/PoseSearchIndex.h"
#include "PoseSearch/PoseSearchSchema.h"
#include "Serialization/ArchiveReplaceObjectRef.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"

namespace GasGraph5
{
using FMap=TMap<UObject*,UObject*>;
bool Local(const UObject* X)
{
 return X&&X->GetOutermost()->GetName().StartsWith(TEXT("/Game/Zero/GAS5/"));
}

FName Bone(FName Source)
{
 static const TMap<FName,FName> Names={
  {TEXT("root"),TEXT("base31")},{TEXT("ik_foot_root"),TEXT("base31")},{TEXT("pelvis"),TEXT("hips31")},
  {TEXT("spine_01"),TEXT("back31")},{TEXT("spine_02"),TEXT("back31")},{TEXT("spine_03"),TEXT("chest31")},
  {TEXT("spine_04"),TEXT("chest31")},{TEXT("spine_05"),TEXT("chest31")},{TEXT("head"),TEXT("crown31")},
  {TEXT("neck_01"),TEXT("hood31")},{TEXT("neck_02"),TEXT("hood31")},
  {TEXT("foot_l"),TEXT("ankle_l")},{TEXT("foot_r"),TEXT("ankle_r")},
  {TEXT("ball_l"),TEXT("sole_l")},{TEXT("ball_r"),TEXT("sole_r")},
  {TEXT("ik_foot_l"),TEXT("VB NovaFoot_L")},{TEXT("ik_foot_r"),TEXT("VB NovaFoot_R")},
  {TEXT("thigh_l"),TEXT("leg_l")},{TEXT("thigh_r"),TEXT("leg_r")},
  {TEXT("calf_l"),TEXT("knee_l")},{TEXT("calf_r"),TEXT("knee_r")},
  {TEXT("upperarm_l"),TEXT("arm_l")},{TEXT("upperarm_r"),TEXT("arm_r")},
  {TEXT("lowerarm_l"),TEXT("elbow_l")},{TEXT("lowerarm_r"),TEXT("elbow_r")},
  {TEXT("hand_l"),TEXT("palm_l")},{TEXT("hand_r"),TEXT("palm_r")}};
 if(auto* Found=Names.Find(Source))return *Found;
 return Source;
}

bool BindBones(UObject* Object,const FReferenceSkeleton& Ref)
{
 for(TPropertyValueIterator<FStructProperty> It(Object->GetClass(),Object);It;++It){
  if(It.Key()->Struct!=FBoneReference::StaticStruct())continue;
  auto* Value=static_cast<FBoneReference*>(const_cast<void*>(It.Value()));
  if(Value->BoneName.IsNone())continue;
  const FName Remapped=Bone(Value->BoneName);
  if(Ref.FindBoneIndex(Remapped)==INDEX_NONE){
   UE_LOG(LogTemp,Error,TEXT("GAS5 missing bone %s in %s"),*Remapped.ToString(),*Object->GetPathName());
   return false;
  }
  *Value=FBoneReference(Remapped);
 }
 return true;
}

void Replace(UObject* Object,const FMap& Map)
{
 FArchiveReplaceObjectRef<UObject> Archive(Object,Map,
   EArchiveReplaceObjectFlags::IgnoreOuterRef|EArchiveReplaceObjectFlags::IgnoreArchetypeRef);
}

bool Profiles(USkeleton* From,USkeleton* To,FMap& Map)
{
 if(!From||!To||From==To)return false;
 for(FName Name:{FName(TEXT("FastFeet+Root_Weight")),FName(TEXT("FastHead_Weight"))}){
  auto* Old=From->GetBlendProfile(Name);
  if(!Old)return false;
  auto* New=To->GetBlendProfile(Name);
  if(!New)New=To->CreateNewBlendProfile(Name);
  if(!New)return false;
  New->Modify();
  New->ProfileEntries.Reset();
  New->Mode=Old->GetMode();
  for(const auto& Entry:Old->ProfileEntries){
   const FName Key=Bone(Entry.BoneReference.BoneName);
   if(To->GetReferenceSkeleton().FindBoneIndex(Key)!=INDEX_NONE)
    New->SetBoneBlendScale(Key,Entry.BlendScale,false,true);
  }
  if(New->GetNumBlendEntries()==0&&Old->GetNumBlendEntries()>0)return false;
  Map.Add(Old,New);
  UE_LOG(LogTemp,Display,TEXT("GAS5 profile %s entries %d -> %d"),*Name.ToString(),Old->GetNumBlendEntries(),New->GetNumBlendEntries());
 }
 To->MarkPackageDirty();
 return true;
}

void Mirror(UMirrorDataTable* Table,USkeleton* Target)
{
 // Retain all of Epic's curve/notify/sync rows. Replace the mannequin bone
 // pairs using the actual native skeleton, including its virtual ankles.
 Table->Skeleton=Target;
 for(const FName Key:Table->GetRowNames()){
  const auto* Row=Table->FindRow<FMirrorTableRow>(Key,TEXT("GAS5"));
  if(Row&&Row->MirrorEntryType==EMirrorRowType::Bone)Table->RemoveRow(Key);
 }
 const auto& Ref=Target->GetReferenceSkeleton();
 for(int32 Index=0;Index<Ref.GetNum();++Index){
  const FName Name=Ref.GetBoneName(Index);
  const FString Label=Name.ToString();
  FName Other=Name;
  if(Label.EndsWith(TEXT("_l")))Other=FName(*(Label.LeftChop(1)+TEXT("r")));
  else if(Label.EndsWith(TEXT("_r")))Other=FName(*(Label.LeftChop(1)+TEXT("l")));
  if(Ref.FindBoneIndex(Other)==INDEX_NONE)Other=Name;
  Table->AddRow(FName(*(TEXT("Nova_")+Label)),FMirrorTableRow(Name,Other,EMirrorRowType::Bone,true));
 }
 Table->PostEditChange();
}

bool Branches(UAnimSequence* From,UAnimSequence* To,const FMap& Map)
{
 const FName Track(TEXT("GasBranchIn"));
 bool Started=false;
 for(const auto& Event:From->Notifies){
  auto* State=Cast<UAnimNotifyState_PoseSearchBranchIn>(Event.NotifyStateClass);
  if(!State)continue;
  auto* DB=Cast<UPoseSearchDatabase>(Map.FindRef(State->Database.Get()));
  if(State->Database&&!DB)return false;
  if(!Started){
   if(To->AnimNotifyTracks.ContainsByPredicate([Track](const auto& T){return T.TrackName==Track;}))
    UAnimationBlueprintLibrary::RemoveAnimationNotifyTrack(To,Track);
   UAnimationBlueprintLibrary::AddAnimationNotifyTrack(To,Track);
   Started=true;
  }
  auto* Branch=NewObject<UAnimNotifyState_PoseSearchBranchIn>(To);
  Branch->Database=DB;
  const int32 Before=To->Notifies.Num();
  // One authored Walk_Start_RR_Lfoot time is just below zero when
  // decoded as a float. Clamp sub-frame noise only, never shift a step.
  const float Start=FMath::Clamp(Event.GetTime(),0.f,To->GetPlayLength());
  if(!FMath::IsNearlyEqual(Start,Event.GetTime(),1.e-4f))return false;
  UAnimationBlueprintLibrary::AddAnimationNotifyStateEventObject(To,Start,Event.GetDuration(),Branch,Track);
  if(To->Notifies.Num()!=Before+1)return false;
 }
 if(Started)To->MarkPackageDirty();
 return true;
}

EAxis::Type Axis(const FTransform& Bind,FVector V)
{
 const auto A=Bind.InverseTransformVectorNoScale(V).GetAbs();
 return A.X>=A.Y&&A.X>=A.Z?EAxis::X:(A.Y>=A.Z?EAxis::Y:EAxis::Z);
}

bool AddStride(UEdGraph* Graph,UAnimGraphNode_FootPlacement* Placement)
{
 // The CMC sample has orientation warping in both blend stacks, but no
 // stride node. Use measured capsule speed at the common foot-solve input.
 auto* In=Placement->FindPin(TEXT("ComponentPose"),EGPD_Input);
 if(!In||In->LinkedTo.Num()!=1)return false;
 auto* From=In->LinkedTo[0];
 FGraphNodeCreator<UAnimGraphNode_StrideWarping> Maker(*Graph);
 auto* Stride=Maker.CreateNode(false);
 Stride->NodePosX=Placement->NodePosX-330;
 Stride->NodePosY=Placement->NodePosY;
 auto& Node=Stride->Node;
 Node.Mode=EWarpingEvaluationMode::Graph;
 Node.IKFootRootBone.BoneName=TEXT("base31");
 Node.PelvisBone.BoneName=TEXT("hips31");
 Node.StrideScaleModifier.bClampResult=true;
 Node.StrideScaleModifier.ClampMin=.75f;
 Node.StrideScaleModifier.ClampMax=1.25f;
 Node.StrideScaleModifier.bInterpResult=true;
 for(const auto& Foot:Placement->Node.LegDefinitions){
  auto& Side=Node.FootDefinitions.AddDefaulted_GetRef();
  Side.IKFootBone=Foot.IKFootBone;
  Side.FKFootBone=Foot.FKFootBone;
  Side.ThighBone.BoneName=Foot.FKFootBone.BoneName==TEXT("ankle_l")?TEXT("leg_l"):TEXT("leg_r");
 }
 Maker.Finalize();
 FGraphNodeCreator<UK2Node_VariableGet> Reader(*Graph);
 auto* Speed=Reader.CreateNode(false);
 Speed->VariableReference.SetSelfMember(TEXT("WarpSpeed"));
 Speed->NodePosX=Stride->NodePosX-200;
 Speed->NodePosY=Stride->NodePosY+180;
 Reader.Finalize();
 auto* StrideIn=Stride->FindPin(TEXT("ComponentPose"),EGPD_Input);
 auto* SpeedIn=Stride->FindPin(TEXT("LocomotionSpeed"),EGPD_Input);
 UEdGraphPin* Out=nullptr;
 for(auto* Pin:Stride->Pins)if(Pin->Direction==EGPD_Output&&Pin->PinType==In->PinType)Out=Pin;
 if(!Out||!StrideIn||!SpeedIn||!Speed->GetValuePin())return false;
 const auto* Schema=Graph->GetSchema();
 In->BreakLinkTo(From);
 return Schema->TryCreateConnection(From,StrideIn)&&Schema->TryCreateConnection(Out,In)&&
        Schema->TryCreateConnection(Speed->GetValuePin(),SpeedIn);
}

int32 KeepRoot(UAnimBlueprint* BP)
{
 // The sample's two blend stacks reset the root to the FBX reference.
 // On Nova that would rotate +Z into the horizontal plane after extraction.
 // Keep the baked identity root and forward the existing component pose.
 TArray<UEdGraph*> Graphs;
 BP->GetAllGraphs(Graphs);
 TArray<UAnimGraphNode_ResetRoot*> Nodes;
 for(auto* Graph:Graphs)if(Graph)for(UEdGraphNode* Node:Graph->Nodes)
  if(auto* Reset=Cast<UAnimGraphNode_ResetRoot>(Node))Nodes.AddUnique(Reset);
 if(Nodes.IsEmpty())return 0;
 if(Nodes.Num()!=2)return -1;
 BP->Modify();
 for(auto* Reset:Nodes){
  auto* Graph=Reset->GetGraph();
  auto* In=Reset->FindPin(TEXT("ComponentPose"),EGPD_Input);
  if(!Graph||!In||In->LinkedTo.Num()!=1)return -1;
  auto* From=In->LinkedTo[0];
  UEdGraphPin* Out=nullptr;
  for(auto* P:Reset->Pins)if(P->Direction==EGPD_Output&&P->PinType==In->PinType)Out=P;
  if(!Out||Out->LinkedTo.IsEmpty())return -1;
  const auto Consumers=Out->LinkedTo;
  Graph->Modify();
  In->BreakLinkTo(From);
  for(auto* To:Consumers){
   Out->BreakLinkTo(To);
   if(!Graph->GetSchema()->TryCreateConnection(From,To)||!To->LinkedTo.Contains(From))return -1;
  }
  UE_LOG(LogTemp,Display,TEXT("GAS5 identity root in %s, %s -> %s"),*Graph->GetPathName(),
         *From->GetOwningNode()->GetName(),*Consumers[0]->GetOwningNode()->GetName());
  Graph->RemoveNode(Reset);
 }
 return Nodes.Num();
}

bool Reparent(UAnimBlueprint* BP,USkeletalMesh* Mesh,const FMap& Map,FName OriginalContext)
{
 auto* Target=Mesh->GetSkeleton();
 BP->TargetSkeleton=Target;
 BP->ParentClass=UNovaPlay::StaticClass();
 BP->SetPreviewMesh(Mesh);
 Replace(BP,Map);
 if(BP->GeneratedClass)Replace(BP->GeneratedClass->GetDefaultObject(),Map);
 if(KeepRoot(BP)<0)return false;
 TArray<UEdGraph*> Graphs;
 BP->GetAllGraphs(Graphs);
 UAnimGraphNode_FootPlacement* Placement=nullptr;
 int32 Orientation=0,LegSolver=0,Stride=0,Slots=0;
 const auto& Ref=Target->GetReferenceSkeleton();
 for(auto* Graph:Graphs)if(Graph)for(UEdGraphNode* Node:Graph->Nodes){
  if(!Node)continue;
  for(auto* Pin:Node->Pins)if(Pin){
   if(Pin->DefaultObject)if(auto* Mapped=Map.FindRef(Pin->DefaultObject))Pin->DefaultObject=Mapped;
   // EvaluateChooserNode reconstructs object inputs by CLASS NAME. A
   // reference archive updates the type but cannot rename the pin itself.
   // Keep the original self link live through RefreshAllNodes.
   if(Pin->Direction==EGPD_Input&&Pin->PinName==OriginalContext){
    Pin->PinName=BP->GeneratedClass->GetFName();
    Pin->PinType.PinSubCategoryObject=BP->GeneratedClass;
    UE_LOG(LogTemp,Display,TEXT("GAS5 rebound context pin %s on %s"),*Pin->PinName.ToString(),*Node->GetName());
   }
  }
  if(!Node->GetClass()->GetName().StartsWith(TEXT("AnimGraphNode")))continue;
  if(!BindBones(Node,Ref))return false;
  if(auto* Warper=Cast<UAnimGraphNode_OrientationWarping>(Node)){
   // The mannequin's five spine segments collapse to two, not five
   // weighted entries repeatedly rotating the same vertebra.
   auto& Warp=Warper->Node;
   TSet<FName> Seen;
   for(int32 I=0;I<Warp.SpineBones.Num();){
    const auto Key=Warp.SpineBones[I].BoneName;
    if(Seen.Contains(Key))Warp.SpineBones.RemoveAt(I);
    else {Seen.Add(Key);++I;}
   }
   Warp.DistributedBoneOrientationAlpha=1.f;
   ++Orientation;
  }else if(auto* Feet=Cast<UAnimGraphNode_FootPlacement>(Node)){
   Placement=Feet;
   auto& Foot=Feet->Node;
   Foot.PlantSpeedMode=EWarpingEvaluationMode::Manual;
   Foot.TraceSettings.MaxGroundPenetration=0.f;
   for(auto& Leg:Foot.LegDefinitions){
    Leg.SpeedCurveName=Leg.FKFootBone.BoneName==TEXT("ankle_l")?TEXT("BallSpeed_L"):TEXT("BallSpeed_R");
   }
  }else if(auto* Solver=Cast<UAnimGraphNode_LegIK>(Node)){
   // Nova has different local bone roll. The knee hinge and forward
   // axes are determined once from the bind pose, never from runtime IK.
   auto Pose=[&](FName Key){return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Key));};
   for(auto& Leg:Solver->Node.LegsDefinition){
    const bool Left=Leg.FKFootBone.BoneName==TEXT("ankle_l");
    const auto Hip=Pose(Left?TEXT("leg_l"):TEXT("leg_r")),Ankle=Pose(Leg.FKFootBone.BoneName);
    const auto Toe=Pose(Left?TEXT("sole_l"):TEXT("sole_r")).GetLocation()-Ankle.GetLocation();
    Leg.FootBoneForwardAxis=Axis(Ankle,Toe);
    Leg.HingeRotationAxis=Axis(Hip,FVector::CrossProduct(Ankle.GetLocation()-Hip.GetLocation(),Toe));
   }
   ++LegSolver;
  }else if(Node->IsA<UAnimGraphNode_StrideWarping>())++Stride;
  else if(auto* Slot=Cast<UAnimGraphNode_Slot>(Node)){
   if(Slot->Node.SlotName==TEXT("FullBody44")||Slot->Node.SlotName==TEXT("Hands44"))++Slots;
  }
 }
 if(Orientation!=2||LegSolver!=1||!Placement||Stride>1||(Slots!=0&&Slots!=2))return false;
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
 if(!Stride&&!AddStride(Placement->GetGraph(),Placement)){
  UE_LOG(LogTemp,Error,TEXT("GAS5 stride connection failed"));return false;
 }
 if(!Slots&&!UGasPort5::PrepareGraph(BP)){
  UE_LOG(LogTemp,Error,TEXT("GAS5 slot connection failed"));return false;
 }
 FBlueprintEditorUtils::RefreshAllNodes(BP);
 FKismetEditorUtilities::CompileBlueprint(BP,EBlueprintCompileOptions::SkipGarbageCollection);
 if(!BP->GeneratedClass||!BP->GeneratedClass->IsChildOf(UNovaPlay::StaticClass())||
     (BP->Status!=BS_UpToDate&&BP->Status!=BS_UpToDateWithWarnings))return false;
 Replace(BP->GeneratedClass->GetDefaultObject(),Map);
 BP->MarkPackageDirty();
 return true;
}

bool Context(UChooserTable* Table,UClass* Graph)
{
 int32 Matches=0;
 for(auto& Value:Table->ContextData){
  auto* Context=Value.GetMutablePtr<FContextObjectTypeClass>();
  if(Context&&Context->Class&&Context->Class->IsChildOf(UAnimInstance::StaticClass())){
   Context->Class=Graph;
   ++Matches;
  }
 }
 return Matches==1;
}
}

int32 UGasPort5Graph::PreserveLockedRoot(UAnimBlueprint* Blueprint)
{
 if(!IsRunningCommandlet()||!GasGraph5::Local(Blueprint)||Blueprint->ParentClass!=UNovaPlay::StaticClass())return -1;
 const int32 Changed=GasGraph5::KeepRoot(Blueprint);
 if(Changed<=0)return Changed;
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
 FKismetEditorUtilities::CompileBlueprint(Blueprint,EBlueprintCompileOptions::SkipGarbageCollection);
 if((Blueprint->Status!=BS_UpToDate&&Blueprint->Status!=BS_UpToDateWithWarnings)||
     GasGraph5::KeepRoot(Blueprint)!=0)return -1;
 Blueprint->MarkPackageDirty();
 return Changed;
}

bool UGasPort5Graph::DeferIndexes()
{
 if(!IsRunningCommandlet()||IsRunningCookCommandlet())return false;
 // Source notifies load databases recursively. PostLoad workers may
 // otherwise sample sequences while duplicate references are changing.
 // This is process-local. Validate() explicitly indexes every target.
 auto* Setting=IConsoleManager::Get().FindConsoleVariable(TEXT("a.MotionMatch.RequestAsyncBuildIndexOnPostLoad"));
 if(!Setting)return false;
 Setting->Set(0,ECVF_SetByCode);
 return !Setting->GetBool();
}

FString UGasPort5Graph::Connect(USkeletalMesh* Target,const TArray<UObject*>& Sources,const TArray<UObject*>& Copies)
{
 using namespace GasGraph5;
 if(!IsRunningCommandlet()||!Target||!Target->GetSkeleton()||Copies.Num()!=Sources.Num())return {};
 USkeleton* Skeleton=Target->GetSkeleton();
 FMap Map;
 UAnimBlueprint *Original=nullptr,*BP=nullptr;
 TArray<UObject*> Animations;
 for(int32 I=0;I<Copies.Num();++I){
  auto* A=Sources[I];
  auto* B=Copies[I];
  if(!A||!Local(B)||A==B||A->GetClass()!=B->GetClass())return {};
  Map.Add(A,B);
  if(auto* Graph=Cast<UAnimBlueprint>(A)){
   Original=Graph;
   BP=CastChecked<UAnimBlueprint>(B);
  }
  if(B->IsA<UAnimSequence>()){Animations.Add(A);Animations.Add(B);}
 }
 if(!Original||!BP||!BP->GeneratedClass||!Original->GeneratedClass||Animations.Num()!=2*766)return {};
 FAssetCompilingManager::Get().FinishCompilationForObjects(Animations);
 Map.Add(Original->TargetSkeleton,Skeleton);
 Map.Add(Original->GeneratedClass,BP->GeneratedClass);
 if(!Profiles(Original->TargetSkeleton,Skeleton,Map)){
  UE_LOG(LogTemp,Error,TEXT("GAS5 could not map the two blend profiles"));return {};
 }
 UE_LOG(LogTemp,Display,TEXT("GAS5 rebinding %d objects"),Copies.Num());
 for(auto* X:Copies){
  if(X==BP||X->IsA<UAnimSequence>())continue;
  Replace(X,Map);
  X->MarkPackageDirty();
  if(auto* Table=Cast<UMirrorDataTable>(X))Mirror(Table,Skeleton);
  if(auto* Space=Cast<UBlendSpace>(X)){
   Space->SetSkeleton(Skeleton);
   Space->SetPreviewMesh(Target);
   for(const auto& Sample:Space->GetBlendSamples())if(Sample.Animation&&Sample.Animation->GetSkeleton()!=Skeleton)return {};
   Space->PostEditChange();
  }
  if(auto* Table=Cast<UChooserTable>(X)){
   if(!Context(Table,BP->GeneratedClass))return {};
  }
 }
 for(auto* X:Copies)if(auto* Schema=Cast<UPoseSearchSchema>(X)){
  if(Schema->GetRoledSkeletons().Num()!=1||Schema->GetRoledSkeletons()[0].Skeleton!=Skeleton)return {};
  TArray<UObject*> Channels;
  GetObjectsWithOuter(Schema,Channels);
  for(auto* Channel:Channels)if(!BindBones(Channel,Skeleton->GetReferenceSkeleton()))return {};
  Schema->PostEditChange();
  if(Schema->SchemaCardinality<=0)return {};
  UE_LOG(LogTemp,Display,TEXT("GAS5 %s cardinality %d"),*Schema->GetName(),Schema->SchemaCardinality);
 }
 for(int32 I=0;I<Copies.Num();++I){
  auto* Sequence=Cast<UAnimSequence>(Copies[I]);
  if(!Sequence)continue;
  if(Sequence->GetSkeleton()!=Skeleton||!Branches(CastChecked<UAnimSequence>(Sources[I]),Sequence,Map)){
   UE_LOG(LogTemp,Error,TEXT("GAS5 bad sequence %s"),*Sequence->GetName());return {};
  }
 }
 FAssetCompilingManager::Get().FinishCompilationForObjects(Animations);
 UE_LOG(LogTemp,Display,TEXT("GAS5 binding CMC AnimBP and Choosers"));
 if(!Reparent(BP,Target,Map,Original->GeneratedClass->GetFName())){
  UE_LOG(LogTemp,Error,TEXT("GAS5 CMC graph reparent or compile failed"));return {};
 }
 Map.Add(Original->GeneratedClass,BP->GeneratedClass);
 for(auto* X:Copies)if(auto* Table=Cast<UChooserTable>(X)){
  Replace(Table,Map);
  if(!Context(Table,BP->GeneratedClass))return {};
  Table->Compile(true);
  TArray<UObject*> Nested;
  GetObjectsWithOuter(Table,Nested);
  for(auto* Child:Nested)if(auto* Sub=Cast<UChooserTable>(Child))Sub->Compile(true);
 }
 return UGasPort5::DescribeGraph(BP);
}

FString UGasPort5Graph::Validate(USkeletalMesh* Target,const TArray<UObject*>& Copies)
{
 using namespace GasGraph5;
 using namespace UE::PoseSearch;
 if(!IsRunningCommandlet()||!Target||!Target->GetSkeleton())return {};
 USkeleton* Skeleton=Target->GetSkeleton();
 TArray<UObject*> Inputs;
 UAnimBlueprint* BP=nullptr;
 int32 Locked=0;
 for(auto* X:Copies){
  if(!Local(X))return {};
  if(auto* Graph=Cast<UAnimBlueprint>(X))BP=Graph;
  if(auto* Sequence=Cast<UAnimSequence>(X)){
   if(Sequence->GetSkeleton()!=Skeleton)return {};
   if(X->GetOutermost()->GetName().StartsWith(TEXT("/Game/Zero/GAS5/Motion/"))){
    const auto* Model=Sequence->GetDataModel();
    if(!Sequence->bEnableRootMotion||!Sequence->bForceRootLock||Sequence->RootMotionRootLock!=ERootMotionRootLock::AnimFirstFrame||
       !Model||!Model->IsValidBoneTrackName(TEXT("base31"))||
       !Model->GetBoneTrackTransform(TEXT("base31"),FFrameNumber(0)).Equals(FTransform::Identity,1.e-4)){
     UE_LOG(LogTemp,Error,TEXT("GAS5 missing identity lock %s"),*X->GetName());return {};
    }
    ++Locked;
   }
   Inputs.Add(X);
  }
 }
 if(!BP||!BP->GeneratedClass||BP->TargetSkeleton!=Skeleton||!BP->GeneratedClass->IsChildOf(UNovaPlay::StaticClass()))return {};
 auto* Class=IAnimClassInterface::GetFromClass(BP->GeneratedClass);
 if(!Class||Locked!=747)return {};
 for(const auto* Prop:Class->GetAnimNodeProperties())if(Prop->Struct==FAnimNode_ResetRoot::StaticStruct())return {};
 UE_LOG(LogTemp,Display,TEXT("GAS5 identity locks validated %d, compiled reset nodes 0"),Locked);
 FAssetCompilingManager::Get().FinishCompilationForObjects(Inputs);
 // A changed notify graph can also invalidate a platform key after the
 // current async job finished. Ask UE to satisfy the final key, then
 // check it before any worker is allowed to sample compressed data.
 for(auto* X:Inputs){
  auto* Clip=CastChecked<UAnimSequence>(X);
  Clip->CacheDerivedDataForCurrentPlatform();
 }
 FAssetCompilingManager::Get().FinishCompilationForObjects(Inputs);
 for(auto* X:Inputs){
  auto* Clip=CastChecked<UAnimSequence>(X);
  if(!Clip->IsCompressedDataValid()){
   UE_LOG(LogTemp,Error,TEXT("GAS5 compression pending %s"),*Clip->GetPathName());return {};
  }
 }
 FString Report;
 int32 Tables=0,Databases=0;
 for(auto* X:Copies){
  if(auto* Table=Cast<UChooserTable>(X)){
   bool Valid=false;
   for(const auto& Value:Table->GetContextData()){
    auto* Item=Value.GetPtr<FContextObjectTypeClass>();
    if(Item&&Item->Class==BP->GeneratedClass)Valid=true;
   }
   if(!Valid)return {};
   ++Tables;
  }
  auto* DB=Cast<UPoseSearchDatabase>(X);
  if(!DB)continue;
  if(!Local(DB->Schema)||DB->Schema->GetRoledSkeletons().Num()!=1||DB->Schema->GetRoledSkeletons()[0].Skeleton!=Skeleton)return {};
  for(int32 I=0;I<DB->GetNumAnimationAssets();++I){
   auto* Clip=Cast<UAnimSequence>(DB->GetAnimationAsset(I));
   if(!Local(Clip)||Clip->GetSkeleton()!=Skeleton){
    UE_LOG(LogTemp,Error,TEXT("GAS5 incompatible or missing clip at %s[%d]"),*DB->GetName(),I);return {};
   }
  }
  const auto Flags=ERequestAsyncBuildFlag::NewRequest|ERequestAsyncBuildFlag::WaitForCompletion;
  if(FAsyncPoseSearchDatabasesManagement::RequestAsyncBuildIndex(DB,Flags)!=EAsyncBuildIndexResult::Success){
   UE_LOG(LogTemp,Error,TEXT("GAS5 index failed %s"),*DB->GetName());return {};
  }
  const auto& Data=DB->GetSearchIndex();
  if(Data.GetNumPoses()<=0||Data.WeightsSqrt.Num()!=DB->Schema->SchemaCardinality)return {};
  for(float V:Data.Values)if(!FMath::IsFinite(V))return {};
  for(float V:Data.WeightsSqrt)if(!FMath::IsFinite(V))return {};
  const FString Line=FString::Printf(TEXT("%s\t%s\t%d\t%d\t%d"),*DB->GetOutermost()->GetName(),*DB->Schema->GetName(),
      DB->GetNumAnimationAssets(),Data.GetNumPoses(),DB->Schema->SchemaCardinality);
  UE_LOG(LogTemp,Display,TEXT("GAS5 index %s"),*Line);
  Report+=Line+TEXT("\n");
  ++Databases;
 }
 return Databases==71&&Tables==5?Report:FString();
}
#endif
