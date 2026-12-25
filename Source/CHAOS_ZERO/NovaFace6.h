#pragma once

#include "Animation/AnimInstance.h"
#include "NovaFace6.generated.h"

class UAnimBlueprint;

// Drive the character's own DNA through the engine RigLogic node. The
// optimized assembly may omit the optional postprocess Animation Blueprint.
UCLASS(Transient)
class UNovaFace6 final : public UAnimInstance
{
 GENERATED_BODY()
public:
 static bool Bind(USkeletalMeshComponent* Face,USkeletalMeshComponent* Body);
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool BuildFaceGraph(UAnimBlueprint* Blueprint);
#endif
 // Normalized gaze (+X right, +Y up). A negative lid value restores natural blinks.
 static void Drive(USkeletalMeshComponent* Face,bool Portrait,FVector2D Gaze=FVector2D::ZeroVector,float LidOverride=-1.f);
 // Development only. Call on the game thread after final bone transforms are published.
 static bool Sample(USkeletalMeshComponent* Face,int32 Frame,FString& Rows);

 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
 virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

 FVector2D TargetGaze=FVector2D::ZeroVector;
 bool PortraitMode=true;
 float Closure=-1.f;
};
