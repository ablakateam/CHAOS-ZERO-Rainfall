#include "NovaStrands5.h"
#include "NovaStyle5.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "HairStrandsInterface.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "RHI.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "HairDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

namespace NovaStrands5
{
constexpr TCHAR PackageName[]=TEXT("/Game/Zero/B15/G_Nova15");
constexpr TCHAR ObjectName[]=TEXT("/Game/Zero/B15/G_Nova15.G_Nova15");
constexpr TCHAR MeshName[]=TEXT("/Game/Zero/B15/SK_NovaB1.SK_NovaB1");
}

void UNovaStrands5::Show(USkeletalMeshComponent* Body,bool Visible)
{
 if(!Body||!Body->GetSkeletalMeshAsset()||
    Body->GetSkeletalMeshAsset()->GetPathName()!=NovaStrands5::MeshName)return;
 AActor* Owner=Body->GetOwner();
 if(!Owner)return;
 const FName Name(TEXT("NovaPortraitGroom5"));
 auto* Groom=FindObjectFast<UGroomComponent>(Owner,Name);
 if(!Visible){
  if(Groom&&Groom->IsRegistered()){
   // Invisible registered components can still tick. Remove the proxy and
   // its render updates for the entire playable section.
   Groom->UnregisterComponent();
   UE_LOG(LogTemp,Display,TEXT("Nova15 groom off for gameplay"));
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroCards15"))||
    !IsHairStrandsEnabled(EHairStrandsShaderType::Strands,GMaxRHIShaderPlatform)){
  UE_LOG(LogTemp,Display,TEXT("Nova15 cards only (option or strands unavailable)"));
  return;
 }
 if(Groom&&Groom->IsRegistered())return;
 if(!Groom){
  const FName Head(TEXT("hood31"));
  const int32 I=Body->GetBoneIndex(Head);
  auto* Asset=LoadObject<UGroomAsset>(nullptr,NovaStrands5::ObjectName);
  if(I==INDEX_NONE||!Asset||Asset->GetNumHairGroups()!=1){
   UE_LOG(LogTemp,Warning,TEXT("Nova15 groom missing or invalid, card fallback"));
   return;
  }
  Groom=NewObject<UGroomComponent>(Owner,Name);
  Owner->AddInstanceComponent(Groom);
  Groom->SetupAttachment(Body,Head);
  Groom->AttachmentName=Head.ToString();
  // Groom positions are in the approved reference mesh coordinates.
  // Explicitly set the same inverse basis as the rigid groom attachment.
  Groom->SetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(
      Body->GetSkeletalMeshAsset()->GetRefSkeleton(),I).Inverse());
  Groom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Groom->SetCanEverAffectNavigation(false);
  Groom->SetCastShadow(false);
  Groom->SetGroomAsset(Asset);
  Groom->AddTickPrerequisiteComponent(Body);
 }
 Groom->SetLightingChannels(Body->LightingChannels.bChannel0,Body->LightingChannels.bChannel1,Body->LightingChannels.bChannel2);
 if(NovaStyle5::Umber()){
  const TCHAR* Path=TEXT("/Game/Zero/PortraitFix5/M_U5_Groom.M_U5_Groom");
  auto* Surface=LoadObject<UMaterialInterface>(nullptr,Path);
  if(Surface)Groom->SetMaterial(0,Surface);
  if(!Surface||Surface->GetPathName()!=Path||Groom->GetMaterial(0)!=Surface){
   UE_LOG(LogTemp,Error,TEXT("PortraitFix5 rejected groom"));
   return;
  }
  UE_LOG(LogTemp,Display,TEXT("PortraitFix5 material Groom %s"),*Surface->GetPathName());
 }
 Groom->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("Nova15 title groom registered %d on %s"),int32(Groom->IsRegistered()),*Groom->GetAttachSocketName().ToString());
}

#if WITH_EDITOR
bool UNovaStrands5::BuildStrands(UMaterialInterface* Surface,bool VerifyOnly)
{
 const FString PackagePath=NovaStrands5::PackageName;
 if(!Surface||Surface->GetPathName()!=TEXT("/Game/Zero/B15/M_Groom15.M_Groom15"))return false;
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectSavedDir()/TEXT("WO5/NovaDetail5/Nova5.groom"))))return false;
 FMemoryReader Data(Bytes);
 uint32 Magic=0,Curves=0,Points=0;
 Data<<Magic<<Curves<<Points;
 if(Data.IsError()||Magic!=0x3547524E||Curves<500||Curves>20000||Points<Curves*2||
    Points>500000||Data.TotalSize()!=12+4*int64(Curves)+16*int64(Points))return false;
 auto Valid=[&](UGroomAsset* Asset){
  if(!Asset||Asset->GetNumHairGroups()!=1||!Asset->AreGroupsValid()||
     Asset->GetHairGroupsMaterials().Num()!=1||Asset->GetHairGroupsMaterials()[0].Material!=Surface||
     Asset->GetHairGroupsLOD().Num()!=1||Asset->GetHairGroupsLOD()[0].LODs.IsEmpty())return false;
  for(const auto& L:Asset->GetHairGroupsLOD()[0].LODs){
   if(L.GeometryType!=EGroomGeometryType::Strands||L.BindingType!=EGroomBindingType::Rigid||
      L.Simulation!=EGroomOverrideType::Disable||L.GlobalInterpolation!=EGroomOverrideType::Disable)return false;
  }
  const auto Stored=Asset->GetHairDescription();
  return Stored.IsValid()&&Stored.GetNumStrands()==int32(Curves)&&Stored.GetNumVertices()==int32(Points);
 };
 if(VerifyOnly)return Valid(LoadObject<UGroomAsset>(nullptr,NovaStrands5::ObjectName));
 if(FPackageName::DoesPackageExist(PackagePath))return false;
 FHairDescription Hair;
 int32 Total=0;
 for(uint32 C=0;C<Curves;++C){
  int32 N=0;
  Data<<N;
  if(N<2||N>64)return false;
  Total+=N;
  const auto Index=Hair.AddStrand();
  SetHairStrandAttribute(Hair,Index,HairAttribute::Strand::VertexCount,N);
  SetHairStrandAttribute(Hair,Index,HairAttribute::Strand::GroupID,0);
 }
 if(Total!=int32(Points))return false;
 for(uint32 P=0;P<Points;++P){
  FVector3f V;
  float D=0;
  Data<<V.X<<V.Y<<V.Z<<D;
  if(Data.IsError()||V.ContainsNaN()||V.Size()>220.f||V.Z<100.f||!FMath::IsFinite(D)||D<=0.f||D>.02f)return false;
  const auto Index=Hair.AddVertex();
  SetHairVertexAttribute(Hair,Index,HairAttribute::Vertex::Position,V);
  SetHairVertexAttribute(Hair,Index,HairAttribute::Vertex::Width,D);
 }
 if(!Data.AtEnd()||!Hair.IsValid())return false;
 auto* Package=CreatePackage(*PackagePath);
 auto* Asset=NewObject<UGroomAsset>(Package,TEXT("G_Nova15"),RF_Public|RF_Standalone|RF_Transactional);
 Asset->SetNumGroup(1);
 if(!Asset->AreGroupsValid())return false;
 auto& Materials=Asset->GetHairGroupsMaterials();
 Materials.SetNum(1);
 Materials[0].SlotName=TEXT("Chestnut5");
 Materials[0].Material=Surface;
 auto& Render=Asset->GetHairGroupsRendering()[0];
 Render.MaterialSlotName=Materials[0].SlotName;
 Render.AdvancedSettings.bUseStableRasterization=true;
 auto& LODs=Asset->GetHairGroupsLOD()[0].LODs;
 if(LODs.IsEmpty())LODs.AddDefaulted();
 for(auto& L:LODs){
  L.BindingType=EGroomBindingType::Rigid;
  L.GeometryType=EGroomGeometryType::Strands;
  L.Simulation=EGroomOverrideType::Disable;
  L.GlobalInterpolation=EGroomOverrideType::Disable;
 }
 Asset->CommitHairDescription(MoveTemp(Hair),EHairDescriptionType::Source);
 if(!Asset->CacheDerivedDatas()||!Valid(Asset))return false;
 FAssetRegistryModule::AssetCreated(Asset);
 const FString File=FPackageName::LongPackageNameToFilename(PackagePath,FPackageName::GetAssetPackageExtension());
 FSavePackageArgs Save;
 Save.TopLevelFlags=RF_Public|RF_Standalone;
 Save.SaveFlags=SAVE_NoError;
 if(!UPackage::SavePackage(Package,Asset,*File,Save)||!FPackageName::DoesPackageExist(PackagePath))return false;
 UE_LOG(LogTemp,Display,TEXT("Nova15 saved %u strands and %u points, rigid title attachment"),Curves,Points);
 return true;
}
#endif
