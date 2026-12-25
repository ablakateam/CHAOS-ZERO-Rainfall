#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "GasPort5.generated.h"

class UAnimBlueprint;
class UAnimSequence;
class USkeletalMesh;

// WO5-1. Only used by the Python editor commandlet. No runtime pose driver.
UCLASS()
class UGasPort5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool MountSample(const FString& ContentPath);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static FString DescribeGraph(UAnimBlueprint* Blueprint);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static int32 CopyMotionData(UAnimSequence* Source, UAnimSequence* Target);
 static bool PrepareGraph(UAnimBlueprint* Blueprint);
#endif
};
