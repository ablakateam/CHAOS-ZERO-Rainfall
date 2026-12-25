#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SurfaceFace7.generated.h"

class UStaticMesh;
class UTexture2D;

UCLASS()
class CHAOS_ZERO_API USurfaceFace7 : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
#if WITH_EDITOR
    // Apply UV marks to a derivative, never the original Creator maps.
    UFUNCTION(BlueprintCallable, Category="Rainfall|Bake")
    static int32 AddSurface(UTexture2D* Texture, int32 Mode, const TArray<FVector>& Scar,
                            const TArray<FVector>& Drops);

    UFUNCTION(BlueprintCallable, Category="Rainfall|Bake")
    static int32 ShadeCrown(UTexture2D* Texture, const TArray<FVector>& Triangles);

    UFUNCTION(BlueprintCallable, Category="Rainfall|Bake")
    static UStaticMesh* MakeWisps(const TArray<FVector>& Control, int32 Steps);
#endif
};
