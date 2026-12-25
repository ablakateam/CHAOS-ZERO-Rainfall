#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "RetargetGraph5.generated.h"

class UAnimBlueprint;
class UIKRetargeter;
class USkeletalMesh;

// Editor authoring only. The generated graph executes UE's IKRig runtime node.
UCLASS()
class URetargetGraph5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Nova|Bake")
 static bool BuildLive(UAnimBlueprint* Blueprint,USkeletalMesh* Target,UIKRetargeter* Rig,bool VerifyOnly);
#endif
};
