#include "Wardrobe12.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

bool Wardrobe12::Cover(const TCHAR* Who,USkeletalMeshComponent* Body,USkeletalMeshComponent* Head,USkeletalMeshComponent* Coat,const TCHAR* Leather)
{
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroOldSkin12")))return false;
#endif
 static const TCHAR* const Kinds[4][3]={
  {TEXT("body_shader_shader"),TEXT("Body"),TEXT("MI_Body_Baked")},
  {TEXT("head_LOD1_shader_shader"),TEXT("Face"),TEXT("MI_Face_Skin_Baked_LOD1")},
  {TEXT("head_LOD3_shader_shader"),TEXT("Face"),TEXT("MI_Face_Skin_Baked_LOD3")},
  {TEXT("head_LOD57_shader_shader"),TEXT("Face"),TEXT("MI_Face_Skin_Baked_LOD5to7")}};
 int32 Slots12[4];
 UMaterialInterface* Skins[4]={};
 // All four or none, so that the neck never ends twice.
 for(int32 I=0;I<4;++I){
  auto* On=I?Head:Body;
  Slots12[I]=On?On->GetMaterialIndex(FName(Kinds[I][0])):INDEX_NONE;
  const FString Path=FString::Printf(TEXT("/Game/MetaHuman6/Cover12/%s/%s/%s"),Who,Kinds[I][1],Kinds[I][2]);
  if(Slots12[I]!=INDEX_NONE&&FPackageName::DoesPackageExist(Path))
   Skins[I]=LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Kinds[I][2]));
  if(!Skins[I]){
   UE_LOG(LogTemp,Error,TEXT("Wardrobe12 %s: no covered skin for %s"),Who,Kinds[I][0]);
   return false;
  }
 }
 for(int32 I=0;I<4;++I)(I?Head:Body)->SetMaterial(Slots12[I],Skins[I]);
 bool Lined=false;
 const FString Path=FString::Printf(TEXT("/Game/MetaHuman6/Cover12/%s/Coat/%s"),Who,Leather);
 if(Coat&&GetNameSafe(Coat->GetMaterial(0))==Leather&&FPackageName::DoesPackageExist(Path))
  if(auto* Lining=LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Leather))){Coat->SetMaterial(0,Lining);Lined=true;}
 UE_LOG(LogTemp,Display,TEXT("Wardrobe12 %s: skin under the clothes is hidden, the coat in the collar %s"),Who,Lined?TEXT("too"):TEXT("is not"));
 return true;
}

void UWardrobe12::GetAdditionalRequiredBonesForLeader(int32 LODIndex,TArray<FBoneIndexType>& InOutRequiredBones) const
{
 const auto* Leader=LeaderPoseComponent.Get();
 const auto* Own=GetSkeletalMeshAsset();
 const auto* Data=GetSkeletalMeshRenderData();
 if(!Leader||!Leader->GetSkinnedAsset()||!Own||!Data||!Data->LODRenderData.Num())return;
 const auto& Theirs=Leader->GetSkinnedAsset()->GetRefSkeleton();
 const auto& Mine=Own->GetRefSkeleton();
 TArray<FBoneIndexType> More;
 for(const FBoneIndexType I:Data->LODRenderData[FMath::Clamp(LODIndex,0,Data->LODRenderData.Num()-1)].RequiredBones)
  for(int32 B=Theirs.FindBoneIndex(Mine.GetBoneName(I));B!=INDEX_NONE;B=Theirs.GetParentIndex(B))More.AddUnique(FBoneIndexType(B));
 More.Sort();
 const int32 Before=InOutRequiredBones.Num();
 MergeInBoneIndexArrays(InOutRequiredBones,More);
#if !UE_BUILD_SHIPPING
 UE_LOG(LogTemp,Display,TEXT("Wardrobe12 level %d: the body keeps %d joints, its clothes need %d more"),LODIndex,Before,InOutRequiredBones.Num()-Before);
#endif
}
