#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FractureAsset5.generated.h"

class UMaterial;
class UStaticMesh;

UCLASS()
class CHAOS_ZERO_API UFractureAsset5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 // Returns a tab-separated audit of the actual collection, or an empty
 // string on failure. Verification never changes or resaves a package.
 UFUNCTION(BlueprintCallable,Category="Rainfall|Bake")
 static FString BakeCollection(int32 Family,int32 Variant,UStaticMesh* Source,
   UMaterial* Exterior,UMaterial* Interior,bool VerifyOnly);

 UFUNCTION(BlueprintCallable,Category="Rainfall|Bake")
 static int32 BakeRebar(UMaterial* Surface,bool VerifyOnly);
#endif
};
