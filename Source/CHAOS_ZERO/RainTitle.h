#pragma once
#include "Engine/DataAsset.h"
#include "RainTitle.generated.h"

USTRUCT(BlueprintType)
struct FTitleDirection
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere) FName Layout;
 UPROPERTY(EditAnywhere) FName Word;
 UPROPERTY(EditAnywhere) FName Menu;
 UPROPERTY(EditAnywhere) FLinearColor Ink=FLinearColor(.97f,.94f,.84f);
 UPROPERTY(EditAnywhere) FLinearColor Accent=FLinearColor(.14f,.94f,.92f);
};
UCLASS()
class URainTitle : public UDataAsset
{
 GENERATED_BODY()
public:
 UPROPERTY(EditAnywhere) int32 DefaultDirection=0;
 UPROPERTY(EditAnywhere) TArray<FTitleDirection> Directions;
 UPROPERTY(EditAnywhere) TObjectPtr<class UFont> Type;
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Title")
 static bool BakeFonts();
#endif
};
