#pragma once
#include "Engine/AssetManager.h"
#include "ZeroAssetManager.generated.h"

UCLASS()
class UZeroAssetManager final : public UAssetManager
{
 GENERATED_BODY()
#if WITH_EDITOR
public:
 virtual void ModifyCook(TConstArrayView<const ITargetPlatform*> Platforms, TArray<FName>& Include,
                         TArray<FName>& Exclude) override;
#endif
};
