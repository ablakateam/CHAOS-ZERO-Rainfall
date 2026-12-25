#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "GasPort5Graph.generated.h"

class USkeletalMesh;
class UAnimBlueprint;

UCLASS()
class UGasPort5Graph : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool DeferIndexes();
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static int32 PreserveLockedRoot(UAnimBlueprint* Blueprint);
 // Sources and Copies are parallel arrays. The Python caller owns the
 // destination allowlist, content hashing and package saves.
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static FString Connect(USkeletalMesh* Target,const TArray<UObject*>& Sources,const TArray<UObject*>& Copies);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static FString Validate(USkeletalMesh* Target,const TArray<UObject*>& Copies);
#endif
};
