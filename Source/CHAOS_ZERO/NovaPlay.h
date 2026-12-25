#pragma once

#include "Animation/AnimInstance.h"
#include "NovaFace.h"
#include "NovaPlay.generated.h"

class AZeroRunner;
class UAnimBlueprint;
class UIKRetargeter;

// Baked GAS sequences evaluated by ABP_NovaPlay on SK_Nova40_Skeleton.
// Animation never displaces the gameplay capsule.
UCLASS(Transient, Blueprintable)
class UNovaPlay : public UAnimInstance
{
 GENERATED_BODY()
public:
 UPROPERTY(BlueprintReadOnly, Category="Nova|Motion") FName MotionGroup;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Motion") FVector WarpVelocity=FVector::ZeroVector;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Motion") float WarpSpeed=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Motion") float FootLockWeight5=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Motion") float NovaCarryWeight5=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Contact") float SupportWeight5=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Contact") FVector SupportWrist5=FVector::ZeroVector;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Contact") FVector SupportPole5=FVector::ZeroVector;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Contact") float OpenLeading5=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Contact") float OpenFollowing5=0.f;
 void UpdateHands(const AZeroRunner& Runner);
 static UClass* Graph();
 static bool AttachPouch(AZeroRunner& Runner);

 virtual bool CanRunParallelWork() const override;
 virtual void NativeInitializeAnimation() override;
 virtual void NativeUpdateAnimation(float DeltaSeconds) override;
 virtual void NativePostEvaluateAnimation() override;
 double Facing(const AZeroRunner& Runner, double TravelYaw, float DeltaSeconds);
 void Trace(int32 Frame,FString& Out);

#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool BakeHandKeys(UAnimSequence* Result, USkeletalMesh* Target, const TArray<FName>& Tracks, const TArray<FQuat>& Keys, const TArray<FVector>& PelvisKeys);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static FString BakePlayClip(UAnimSequence* Input, UAnimSequence* Result, USkeletalMesh* Source, USkeletalMesh* Target, UIKRetargeter* Rig);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool BuildPlayDatabase(USkeletalMesh* Target, const TArray<UAnimSequence*>& Sequences);
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool BuildPlayGraph(UAnimBlueprint* Blueprint, UAnimSequence* Idle, USkeletalMesh* Target);
#endif
private:
 UPROPERTY(Transient) TObjectPtr<class UChooserTable> MotionTable;
 UPROPERTY(Transient) TObjectPtr<class UPoseSearchDatabase> Database;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> CurrentClip;
 UPROPERTY(Transient) TObjectPtr<const class UPoseSearchDatabase> SelectedPool;
 struct FAnimNode_MotionMatching* Match=nullptr;
 void SelectMotion(FName Group);
 UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Hands;
 UPROPERTY(Transient) TObjectPtr<UAnimMontage> Upper;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> Pitch;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> OrbitToss5;
 int32 BodyTool5=INDEX_NONE;
 UPROPERTY(Transient) TObjectPtr<UAnimMontage> PitchMotion;
 int32 HeldIndex=INDEX_NONE;
 void UpdatePitch(const AZeroRunner& Runner);
 FNovaFace Facial;
 FName TurnGroup;
 bool Airborne=false;
 float ClipTime=0.f, ClipWeight=0.f, Settle=0.f, Landing=0.f, TurnAge=0.f;
 double TurnOrigin=0,TurnGoal=0;
};
