#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "NovaStrands5.generated.h"

class USkeletalMeshComponent;
class UMaterialInterface;

UCLASS()
class UNovaStrands5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 // Called once when entering/leaving live title animation, never per frame.
 static void Show(USkeletalMeshComponent* Body,bool Visible);
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Nova|Bake")
 static bool BuildStrands(UMaterialInterface* Surface,bool VerifyOnly);
#endif
};
