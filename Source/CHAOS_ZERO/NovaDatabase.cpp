#include "NovaPlay.h"

#if WITH_EDITOR
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "ChooserFunctionLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "NameColumn.h"
#include "ObjectChooser_Asset.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchDerivedData.h"
#include "PoseSearch/PoseSearchFeatureChannel_Pose.h"
#include "PoseSearch/PoseSearchFeatureChannel_SamplingTime.h"
#include "PoseSearch/PoseSearchFeatureChannel_Trajectory.h"
#include "PoseSearch/PoseSearchIndex.h"
#include "PoseSearch/PoseSearchSchema.h"
#include "UObject/Package.h"

// Asset creation only. BuildDatabase45.py saves the validated packages.
namespace NovaDatabase
{
template<class T>
T* Edit(const FString& Name)
{
 const FString Path=TEXT("/Game/Zero/Motion/Play/")+Name;
 T* Object=nullptr;
 if(FPackageName::DoesPackageExist(Path)){
  Object=LoadObject<T>(nullptr,*(Path+TEXT(".")+Name));
 }else{
  Object=NewObject<T>(CreatePackage(*Path),FName(*Name),RF_Public|RF_Standalone|RF_Transactional);
  if(Object)FAssetRegistryModule::AssetCreated(Object);
 }
 if(Object)Object->Modify();
 else UE_LOG(LogTemp,Error,TEXT("Nova cannot open %s"),*Path);
 return Object;
}

UPoseSearchSchema* SchemaFor(USkeleton* Skeleton,bool Turn)
{
 auto* Schema=Edit<UPoseSearchSchema>(Turn?TEXT("PSS_NovaTurn"):TEXT("PSS_NovaMotion"));
 if(!Schema)return nullptr;
 if(Schema->GetRoledSkeletons().IsEmpty())Schema->AddSkeleton(Skeleton);
 if(Schema->GetRoledSkeletons().Num()!=1||Schema->GetRoledSkeletons()[0].Skeleton!=Skeleton)return nullptr;

 // Reuse the two serialized channels on subsequent bakes. UE generates
 // extra transient subchannels on PostEditChange and again on PostLoad.
 auto* Trajectory=Schema->FindFirstChannelOfType<UPoseSearchFeatureChannel_Trajectory>();
 auto* Posture=Schema->FindFirstChannelOfType<UPoseSearchFeatureChannel_Pose>();
 if(!Trajectory)Schema->AddChannel(NewObject<UPoseSearchFeatureChannel_Trajectory>(Schema,NAME_None,RF_Transactional));
 if(!Posture){
  auto* Pose=NewObject<UPoseSearchFeatureChannel_Pose>(Schema,NAME_None,RF_Transactional);
  Pose->SampledBones.Reset();
  for(FName Joint:{FName(TEXT("ankle_l")),FName(TEXT("ankle_r")),FName(TEXT("hips31"))}){
   auto& Sample=Pose->SampledBones.AddDefaulted_GetRef();
   Sample.Reference.BoneName=Joint;
   Sample.Flags=int32(EPoseSearchBoneFlags::Position|EPoseSearchBoneFlags::Velocity);
   Sample.Weight=Joint==TEXT("hips31")?.5f:1.f;
  }
  Schema->AddChannel(Pose);
 }
 // At rest the capsule follows TurnYaw, so the exact chooser-selected
 // angle must start near t=0 even when the last pose is also stationary.
 if(Turn&&!Schema->FindFirstChannelOfType<UPoseSearchFeatureChannel_SamplingTime>()){
  auto* Time=NewObject<UPoseSearchFeatureChannel_SamplingTime>(Schema,NAME_None,RF_Transactional);
  Time->TimeToMatch=0.f;
  Time->Weight=2000.f;
  Schema->AddChannel(Time);
 }
 Schema->SampleRate=30;
 Schema->PostEditChange();
 return Schema->SchemaCardinality>0?Schema:nullptr;
}

FString Classify(const FString& Clip)
{
 if(Clip==TEXT("Nova_Stand_Idle_Loop"))return TEXT("Idle");
 if(Clip.StartsWith(TEXT("Nova_Stand_Turn_")))return TEXT("Turn")+Clip.Right(5).Replace(TEXT("_"),TEXT(""));
 if(Clip.StartsWith(TEXT("Nova_Walk_")))return TEXT("Walk");
 if(Clip.StartsWith(TEXT("Nova_Run_")))return TEXT("Run");
 if(Clip.StartsWith(TEXT("Nova_Jump_F_Start_")))return TEXT("JumpStart");
 if(Clip.StartsWith(TEXT("Nova_Jump_F_Land_")))return TEXT("JumpLand");
 if(Clip==TEXT("Nova_Jump_Loop_Fall"))return TEXT("Fall");
 return {};
}

bool Index(UPoseSearchDatabase* Database,const TArray<UAnimSequence*>& Clips,UPoseSearchSchema* Schema,FString& Report)
{
 using namespace UE::PoseSearch;
 Database->Schema=Schema;
 // Exact search keeps all poses available in the small single-clip
 // groups too. Trim only three frames from non-looping transitions.
 // Facing() consumes TurnYaw through the last step, so index it in full.
 Database->PoseSearchMode=EPoseSearchMode::BruteForce;
 Database->ExcludeFromDatabaseParameters=FFloatInterval(0.f,Clips.Num()==1?0.f:-.10f);
 for(int32 I=Database->GetNumAnimationAssets()-1;I>=0;--I)Database->RemoveAnimationAssetAt(I);
 for(UAnimSequence* Sequence:Clips){
  FPoseSearchDatabaseAnimationAsset Entry;
  Entry.AnimAsset=Sequence;
  Entry.bDisableReselection=Sequence->bLoop||Clips.Num()==1;
  Database->AddAnimationAsset(Entry);
 }
 Database->PostEditChange();

 const auto Flags=ERequestAsyncBuildFlag::NewRequest|ERequestAsyncBuildFlag::WaitForCompletion;
 if(FAsyncPoseSearchDatabasesManagement::RequestAsyncBuildIndex(Database,Flags)!=EAsyncBuildIndexResult::Success)return false;
 const auto& Data=Database->GetSearchIndex();
 if(Data.Values.IsEmpty()||Data.WeightsSqrt.Num()!=Schema->SchemaCardinality)return false;
 for(float Value:Data.Values)if(!FMath::IsFinite(Value))return false;
 for(float Weight:Data.WeightsSqrt)if(!FMath::IsFinite(Weight))return false;
 const auto* Trajectory=Schema->FindFirstChannelOfType<UPoseSearchFeatureChannel_Trajectory>();
 if(!Trajectory)return false;
 TSet<int32> Indexed;
 for(const auto& Asset:Data.Assets){
  const int32 SourceIndex=Asset.GetSourceAssetIdx();
  if(!Clips.IsValidIndex(SourceIndex)||Asset.GetNumPoses()<=0||
     Database->GetAnimationAsset(SourceIndex)!=Clips[SourceIndex]||Asset.IsLooping()!=Clips[SourceIndex]->bLoop)return false;
  if(Asset.IsLooping()&&Clips.Num()>1){
   // The old in-place bakes were valid animations but produced identical
   // zero trajectories for every direction. Check actual indexed features.
   FVector Travel=FVector::ZeroVector;
   for(int32 I=0;I<Asset.GetNumPoses();++I)
    Travel+=Trajectory->GetEstimatedFutureRootMotionVelocity(Data.GetPoseValues(Asset.GetFirstPoseIdx()+I));
   Travel/=Asset.GetNumPoses();
   // UE removes the FBX reference rotation during root extraction.
   // Compare in component space and cross-check against the source gait.
   const auto* Clip=Clips[SourceIndex];
   const double Length=Clip->GetPlayLength();
   if(Length<=0.)return false;
   const FAnimExtractContext Context(0.,true,FDeltaTimeRecord(Length),true);
   const FVector Root=Clip->ExtractRootMotionFromRange(0.,Length,Context).GetTranslation()/Length;
   const float Gait=Clip->EvaluateCurveData(TEXT("GaitCmSec"),FAnimExtractContext(0.));
   UE_LOG(LogTemp,Display,TEXT("NOVA_MM_TRAJECTORY %s index %.2f %.2f root %.2f %.2f gait %.2f cm/s"),
    *Clip->GetName(),Travel.X,Travel.Y,Root.X,Root.Y,Gait);
   if(Travel.ContainsNaN()||Root.ContainsNaN()||!FMath::IsFinite(Gait)||Gait<=0.||
      (Travel-Root).Size2D()>.03*Gait||FMath::Abs(Travel.Size2D()-Gait)>.03*Gait||
      FMath::Abs(Root.Size2D()-Gait)>.03*Gait)return false;
   Report+=FString::Printf(TEXT("Velocity\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n"),
    *Clip->GetName(),Travel.X,Travel.Y,Root.X,Root.Y,Gait);
  }
  Indexed.Add(SourceIndex);
 }
 if(Indexed.Num()!=Clips.Num())return false;
 UE_LOG(LogTemp,Display,TEXT("NOVA_MM_INDEX %s clips=%d poses=%d dimensions=%d"),
  *Database->GetName(),Clips.Num(),Data.GetNumPoses(),Schema->SchemaCardinality);
 Report+=FString::Printf(TEXT("%s\t%s\t%d\t%d\t%d\n"),*Database->GetName(),*Schema->GetName(),
                         Clips.Num(),Data.GetNumPoses(),Schema->SchemaCardinality);
 return true;
}
}

bool UNovaPlay::BuildPlayDatabase(USkeletalMesh* Target,const TArray<UAnimSequence*>& Sequences)
{
 using namespace NovaDatabase;
 if(!IsRunningCommandlet()||!Target||!Target->GetSkeleton()||Sequences.Num()!=134)return false;
 TMap<FString,TArray<UAnimSequence*>> Groups;
 TArray<UObject*> Inputs;
 for(auto* Clip:Sequences){
  if(!Clip||Clip->GetSkeleton()!=Target->GetSkeleton()||!Clip->HasRootMotion()||Inputs.Contains(Clip))return false;
  const FString Key=Classify(Clip->GetName());
  if(Key.IsEmpty())return false;
  Groups.FindOrAdd(Key).Add(Clip);
  Inputs.Add(Clip);
 }
 if(Groups.Num()!=14)return false;
 // Pose Search cannot compute its derived-data key while an animation
 // sequence still has outstanding compression jobs from PostLoad.
 FAssetCompilingManager::Get().FinishCompilationForObjects(Inputs);
 auto* Locomotion=SchemaFor(Target->GetSkeleton(),false);
 auto* Turns=SchemaFor(Target->GetSkeleton(),true);
 auto* Table=Edit<UChooserTable>(TEXT("CHT_NovaMotion"));
 if(!Locomotion||!Turns||!Table)return false;
 Table->OutputObjectType=UPoseSearchDatabase::StaticClass();
 Table->ContextData.Reset();
 Table->ContextData.AddDefaulted_GetRef().InitializeAs<FContextObjectTypeClass>().Class=StaticClass();
 Table->ColumnsStructs.Reset();
 Table->ResultsStructs.Reset();
 Table->DisabledRows.Reset();
 Table->FallbackResult.Reset();
 auto& Filter=Table->ColumnsStructs.AddDefaulted_GetRef().InitializeAs<FChooserNameColumn>();
 auto& Binding=Filter.InputValue.GetMutable<FNameContextProperty>().Binding;
 Binding.ContextIndex=0;
 Binding.PropertyBindingChain={GET_MEMBER_NAME_CHECKED(UNovaPlay,MotionGroup)};
 Binding.DisplayName=TEXT("MotionGroup");

 FString Report;
 for(const auto& Group:Groups){
  auto* Pool=Edit<UPoseSearchDatabase>(TEXT("PSD_Nova")+Group.Key);
  if(!Pool||!Index(Pool,Group.Value,Group.Key.StartsWith(TEXT("Turn"))?Turns:Locomotion,Report)){
   UE_LOG(LogTemp,Error,TEXT("Nova Pose Search failed for %s"),*Group.Key);
   return false;
  }
  Filter.RowValues.AddDefaulted_GetRef().Value=FName(*Group.Key);
  Table->ResultsStructs.AddDefaulted_GetRef().InitializeAs<FAssetChooser>().Asset=Pool;
  Table->DisabledRows.Add(false);
 }
 Table->Compile(true);
 // Exercise the actual object binding and result for each row. A broken
 // name binding can otherwise silently send every gait to the first row.
 auto* Probe=NewObject<UNovaPlay>(NewObject<USkeletalMeshComponent>());
 for(const auto& Group:Groups){
  Probe->MotionGroup=FName(*Group.Key);
  auto* Result=UChooserFunctionLibrary::EvaluateChooser(Probe,Table,UPoseSearchDatabase::StaticClass());
  if(!Result||Result->GetName()!=TEXT("PSD_Nova")+Group.Key)return false;
 }
 return FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("NovaMotionIndex45.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
#endif
