#pragma once

#include "Animation/AnimInstance.h"
#include "NovaFace.h"
#include "NovaTitle.generated.h"

class AZeroRunner;
class UAnimBlueprint;
class UIKRetargeter;

// The generated AnimBP owns evaluation. This instance only schedules its slot
// and updates the LookAt node's world target on the game thread.
UCLASS(Transient, Blueprintable)
class UNovaTitle : public UAnimInstance
{
 GENERATED_BODY()
public:
 static bool Select(AZeroRunner& Runner);
 virtual void NativeInitializeAnimation() override;
 virtual void NativeUninitializeAnimation() override;
 virtual void NativeUpdateAnimation(float DeltaSeconds) override;

#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool MountSample(const FString& ContentPath);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static FString BakeClip(const FString& Clip, UAnimSequence* Result, USkeletalMesh* Source,
                         USkeletalMesh* Target, UIKRetargeter* Rig);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool BuildTitleGraph(UAnimBlueprint* Blueprint, UAnimSequence* Idle, USkeletalMesh* Target);
#endif

private:
 UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Breaks;
 UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Turns;
 FNovaFace Facial;
 FRandomStream Random;
 FVector2D Goal=FVector2D::ZeroVector,Angles=FVector2D::ZeroVector,Velocity=FVector2D::ZeroVector;
 float NextBreak=0,NextTurn=0,NextLook=0,Age=0;
 int32 Previous=INDEX_NONE,Focus=INDEX_NONE;
 FDelegateHandle Published;
 FString Playing;
 int32 ReelIndex=0;
 float Closure=0,GazeWeight=1;
 void ReadContacts();
 bool Raised[2]={};
};
