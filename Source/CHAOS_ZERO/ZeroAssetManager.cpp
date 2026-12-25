#include "ZeroAssetManager.h"

#if WITH_EDITOR
void UZeroAssetManager::ModifyCook(TConstArrayView<const ITargetPlatform*> Platforms, TArray<FName>& Include,
                                   TArray<FName>& Exclude)
{
 Super::ModifyCook(Platforms, Include, Exclude);
 // /Game/Zero is always cooked for runtime name lookups. Exclude only the retired character.
 auto Retire = [&](const FString& Relative)
 {
  const FName Package(*(TEXT("/Game/Zero/") + Relative));
  Include.Remove(Package);
  Exclude.AddUnique(Package);
 };
 for (int Revision : {31,32,35,36})
 {
  FString Name = FString::Printf(TEXT("Kit/SK_Ivo%d"), Revision);
  Retire(Name);
  Retire(Name + TEXT("_Skeleton"));
 }
 for (int Revision : {31,35,36,37,38}) Retire(FString::Printf(TEXT("M_Ivo%d"), Revision));
 for (auto Channel : {TEXT("D"),TEXT("MR"),TEXT("N")}) Retire(FString(TEXT("Art/T_Ivo1_")) + Channel);
}
#endif
