#include "RainTitle.h"
#if WITH_EDITOR
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
namespace RainBake
{
 template<typename T> T* Asset(FString Name)
 {
  UPackage* P=CreatePackage(*(TEXT("/Game/Zero/UI/")+Name));
  P->FullyLoad();
  T* Object=FindObject<T>(P,*Name);
  if(!Object){
   Object=NewObject<T>(P,*Name,RF_Standalone|RF_Public);
   FAssetRegistryModule::AssetCreated(Object);
  }
  return Object;
 }
 bool Write(UObject* Obj)
 {
  UPackage* P=Obj->GetOutermost();
  P->MarkPackageDirty();
  FSavePackageArgs Args;
  Args.TopLevelFlags=RF_Public|RF_Standalone;
  return UPackage::SavePackage(P,Obj,*FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension()),Args);
 }
}
bool URainTitle::BakeFonts()
{
 UFont* Family=RainBake::Asset<UFont>("F_Rainfall");
 Family->FontCacheType=EFontCacheType::Runtime;
 auto& Fonts=Family->GetMutableInternalCompositeFont().DefaultTypeface.Fonts;
 Fonts.Reset();
 TArray<FString> Files;
 const FString Dir=FPaths::ProjectContentDir()/TEXT("Zero/UI/Fonts");
 IFileManager::Get().FindFilesRecursive(Files,*Dir,TEXT("*.ttf"),true,false);
 Files.Sort();
 if(Files.Num()!=13)return false;
 for(const FString& File:Files){
  FString Key=FPaths::GetBaseFilename(File);
  TArray<uint8> Blob;
  if(!FFileHelper::LoadFileToArray(Blob,*File))return false;
  const bool Known=FPackageName::DoesPackageExist(TEXT("/Game/Zero/UI/FF_")+Key);
  auto* Face=RainBake::Asset<UFontFace>(TEXT("FF_")+Key);
  // A face that is already on disk keeps its data. The engine fills a face only once.
  if(!Known)Face->InitializeFromBulkData(FPaths::GetCleanFilename(File),EFontHinting::Default,Blob.GetData(),Blob.Num());
  Face->LoadingPolicy=EFontLoadingPolicy::Inline;
  if(!Known&&!RainBake::Write(Face))return false;
  auto& Entry=Fonts.AddDefaulted_GetRef();
  Entry.Name=FName(*Key);
  Entry.Font=FFontData(Face);
 }
 if(!RainBake::Write(Family))return false;
 auto* Book=RainBake::Asset<URainTitle>("DA_Rainfall");
 Book->Type=Family;
 {
  Book->DefaultDirection=0;
  Book->Directions.Reset(1);
  Book->Directions.Add({TEXT("Sign"),TEXT("Stencil"),TEXT("Metro")});
 }
 return RainBake::Write(Book);
}
#endif
