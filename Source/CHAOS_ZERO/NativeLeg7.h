#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NativeLeg7.generated.h"

class UAnimBlueprint;

// Authoring only. The cooked game evaluates ordinary Unreal skeletal controls.
UCLASS()
class UNativeLeg7 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool BuildGait(UAnimBlueprint* GraphAsset);
#endif
};
