#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OwnerAudioFactory.generated.h"

/** Import-time only. The game consumes ordinary Unreal audio assets. */
UCLASS()
class CHAOS_ZERO_API UOwnerAudioFactory : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Zero|Import")
    static bool BuildOwnerMix();
};
