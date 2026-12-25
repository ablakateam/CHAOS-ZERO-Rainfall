#include "GasPort5.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "AnimationBlueprintLibrary.h"
#include "PoseSearch/PoseSearchAnimNotifies.h"
#include "Animation/Skeleton.h"
#include "Animation/BoneReference.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"

bool UGasPort5::MountSample(const FString& ContentPath)
{
 if(!IsRunningCommandlet()||!FPaths::FileExists(FPaths::Combine(ContentPath,TEXT("Blueprints/SandboxCharacter_CMC_ABP.uasset"))))return false;
 // Mount only in this commandlet. Native project content under /Game/Zero
 // and /Game/Characters/Mannequins stays visible. No save is allowed here.
 for(const TCHAR* Folder:{TEXT("Characters/UEFN_Mannequin/"),TEXT("Blueprints/"),TEXT("Audio/"),TEXT("Misc/")}){
  FString Path=FPaths::Combine(ContentPath,Folder);
  if(!FPaths::DirectoryExists(Path))return false;
  if(!Path.EndsWith(TEXT("/")))Path+=TEXT("/");
  FPackageName::RegisterMountPoint(FString(TEXT("/Game/"))+Folder,Path);
 }
 return true;
}

FString UGasPort5::DescribeGraph(UAnimBlueprint* Blueprint)
{
 if(!IsRunningCommandlet()||!Blueprint||!Blueprint->GeneratedClass||!Blueprint->TargetSkeleton)return {};
 FString Report;
 TArray<UEdGraph*> Graphs;
 Blueprint->GetAllGraphs(Graphs);
 for(UEdGraph* Graph:Graphs)if(Graph)for(UEdGraphNode* Node:Graph->Nodes){
  if(!Node)continue;
  if(Graph->GetName().Contains(TEXT("ShouldTurnInPlace"))||Graph->GetName().Contains(TEXT("Get_OffsetRootRotationMode"))){
   Report+=FString::Printf(TEXT("condition\t%s\t%s\t%s"),*Graph->GetName(),*Node->GetName(),*Node->GetNodeTitle(ENodeTitleType::ListView).ToString());
   if(const FProperty* Path=Node->GetClass()->FindPropertyByName(TEXT("Path"))){
    FString Text;
    Path->ExportText_InContainer(0,Text,Node,nullptr,Node,PPF_None);
    Report+=TEXT("\t")+Text;
   }
   for(const UEdGraphPin* Pin:Node->Pins)if(Pin&&Pin->Direction==EGPD_Input&&!Pin->bHidden){
    Report+=TEXT("\t")+Pin->PinName.ToString()+TEXT("=")+Pin->DefaultValue;
    for(const auto* Link:Pin->LinkedTo)if(Link)Report+=GetNameSafe(Link->GetOwningNode())+TEXT(".")+Link->PinName.ToString();
   }
   Report+=TEXT("\n");
  }
  if(!Node->GetClass()->GetName().StartsWith(TEXT("AnimGraphNode")))continue;
  TArray<FString> Bones;
  for(TPropertyValueIterator<FStructProperty> It(Node->GetClass(),Node);It;++It)
   if(It.Key()->Struct==FBoneReference::StaticStruct())Bones.Add(static_cast<const FBoneReference*>(It.Value())->BoneName.ToString());
  Report+=FString::Printf(TEXT("graph\t%s\t%s\t%s\n"),*Graph->GetName(),*Node->GetName(),*FString::Join(Bones,TEXT(",")));
 }
 auto* CDO=Blueprint->GeneratedClass->GetDefaultObject();
 for(TFieldIterator<FProperty> It(Blueprint->GeneratedClass,EFieldIteratorFlags::ExcludeSuper);It;++It){
  const FString Name=It->GetName();
  if(Name.StartsWith(TEXT("Anim"))||Name.StartsWith(TEXT("__"))||Name.StartsWith(TEXT("K2"))||Name.StartsWith(TEXT("ExecuteUbergraph")))continue;
  FString Value;
  It->ExportText_InContainer(0,Value,CDO,nullptr,CDO,PPF_None);
  Report+=FString::Printf(TEXT("default\t%s\t%s\n"),*Name,*Value.Left(512).Replace(TEXT("\n"),TEXT(" ")));
 }
 return Report;
}

namespace GasPort5
{
bool IsOutput(const UObject* Object)
{
 return IsRunningCommandlet()&&Object&&Object->GetOutermost()->GetName().StartsWith(TEXT("/Game/Zero/GAS5/"));
}

void ResetTrack(UAnimSequence* Target,FName Name)
{
 if(Target->AnimNotifyTracks.ContainsByPredicate([Name](const auto& Track){return Track.TrackName==Name;}))
  UAnimationBlueprintLibrary::RemoveAnimationNotifyTrack(Target,Name);
 UAnimationBlueprintLibrary::AddAnimationNotifyTrack(Target,Name);
}
}

int32 UGasPort5::CopyMotionData(UAnimSequence* Source,UAnimSequence* Target)
{
 if(!Source||!GasPort5::IsOutput(Target)||Source==Target||!Source->GetDataModel()||!Target->GetDataModel()
    ||Source->GetDataModel()->GetNumberOfKeys()!=Target->GetDataModel()->GetNumberOfKeys())return -1;
 // The same sample times are required by the Chooser, database ranges, lock
 // curves and search notifies. The Nova bake additionally supplies boot speeds.
 auto& Controller=Target->GetController();
 Controller.OpenBracket(FText::FromString(TEXT("GAS animation curves")),false);
 bool Ok=true;
 for(const FFloatCurve& Curve:Source->GetDataModel()->GetFloatCurves()){
  const FAnimationCurveIdentifier Id(Curve.GetName(),ERawCurveTrackTypes::RCT_Float);
  if(Target->GetDataModel()->FindFloatCurve(Id))continue;
  Ok=Controller.AddCurve(Id,Curve.GetCurveTypeFlags(),false)&&Ok;
  if(Curve.FloatCurve.GetNumKeys()>0)Ok=Controller.SetCurveKeys(Id,Curve.FloatCurve.GetConstRefOfKeys(),false)&&Ok;
 }
 Controller.CloseBracket(false);
 if(!Ok)return -1;
 // Branch-in references form a cycle with the linked databases. They are
 // connected after all database copies exist. Sample Foley stays in Fab.
 const FName Track(TEXT("GasSearch"));
 GasPort5::ResetTrack(Target,Track);
 const int32 Before=Target->Notifies.Num();
 int32 Count=0;
 for(const auto& Event:Source->Notifies){
  auto* State=Cast<UAnimNotifyState_PoseSearchBase>(Event.NotifyStateClass);
  if(!State||State->IsA<UAnimNotifyState_PoseSearchBranchIn>())continue;
  UAnimationBlueprintLibrary::AddAnimationNotifyStateEventObject(Target,Event.GetTime(),Event.GetDuration(),
      DuplicateObject<UAnimNotifyState>(State,Target,MakeUniqueObjectName(Target,State->GetClass())),Track);
  ++Count;
 }
 return Target->Notifies.Num()-Before==Count?Count:-1;
}
#endif
