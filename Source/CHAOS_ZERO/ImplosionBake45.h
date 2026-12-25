#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ImplosionBake45.generated.h"

class UMaterialInterface;

UCLASS()
class CHAOS_ZERO_API UImplosionBake45 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Rainfall|Bake")
 static bool BuildDust(UMaterialInterface* Material);
#endif
};
