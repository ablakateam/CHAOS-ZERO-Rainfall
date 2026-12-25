#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "JangaBake5.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS()
class CHAOS_ZERO_API UJangaBake5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 // One independent emitter per atlas. The game layers different systems
 // with independent pivots, dimensions and shader parameters at the contact.
 UFUNCTION(BlueprintCallable,Category="Rainfall|Bake")
 static bool BuildJanga(const FString& Pack,UMaterialInterface* Material,FVector2D Pivot,
                        float Duration,float MaximumSize,bool VerifyOnly);
 UFUNCTION(BlueprintCallable,Category="Rainfall|Bake")
 static bool RefineSlab6(UStaticMesh* Source,UStaticMesh* Copy,bool VerifyOnly);
 UFUNCTION(BlueprintCallable,Category="Rainfall|Bake")
 static bool BuckleGirder7(UStaticMesh* Source,UStaticMesh* Copy,bool VerifyOnly);
#endif
};
