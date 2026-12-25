#pragma once
#include "Animation/AnimInstance.h"
#include "BoneControllers/AnimNode_FootPlacement.h"
#include "Aim8.h"
#include "NovaPost7.generated.h"

class UAnimBlueprint;
class UAnimSequence;
class USkeletalMesh;

// A post-process blueprint consumes the actual sample Character mesh pose.
// Character movement supplies only control parameters. The graph owns the pose.
UCLASS(Transient, Blueprintable)
class UNovaPost7 : public UAnimInstance
{
 GENERATED_BODY()
public:
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float Phase7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float Left7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float Right7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float BodyTime7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float BodyStone7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float BodyOrbit7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float Ground7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float Brake7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float Brace7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float RunSwing7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") FFootPlacementPlantSettings BalancePlant7;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float StrideWeight7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") float BalanceBrace7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") FVector SwingLift7=FVector::ZeroVector;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") FVector StanceRoll7=FVector::ZeroVector;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") FVector LeftPole7=FVector(0.,10.,-5.);
 UPROPERTY(BlueprintReadOnly, Category="Nova|Gait") FVector RightPole7=FVector(0.,-10.,6.);
 float LandingWindow7=0.f;
 float PivotWindow7=0.f;
 float LateralBrake7=0.f;
 float StopHold7=0.f;
 bool FastApproach7=false;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Layer") float Clear7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseTime7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseB7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseF7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseL7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseR7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float Palm7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseSole7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float PushBlend7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseBrace7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseFootArc7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Recovery") float RiseReach7=0.f;
 UPROPERTY(BlueprintReadOnly, Category="Nova|Action") float CarryGrip7=0.f;
 float PreviousPace7=0.f;
 float Lift7=0.f;
 int32 LiftItem7=INDEX_NONE;
 int32 BodyClip7=INDEX_NONE;
 float Grip8=0.f; // CarryGrip7 without the step.
 // How firmly the draw hand holds the string, 0..1.
 float Contact8=0.f;
 static double Contact(const USkeletalMeshComponent& Body);
 virtual void NativeUpdateAnimation(float DeltaSeconds) override;
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override {return new FAimProxy8(this);}
 virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override {delete Proxy;}
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool AuthorActions(UAnimSequence* Clip, USkeletalMesh* Mesh, const TArray<FName>& Tracks, const TArray<FQuat>& Keys);
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool RefineStep(UAnimSequence* Clip,USkeletalMesh* Mesh);
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool AddRise(UAnimBlueprint* Blueprint,const TArray<UAnimSequence*>& Clips);
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool AddPalmSupport(UAnimBlueprint* Blueprint);
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool BindActions(UAnimBlueprint* GraphAsset,UAnimSequence* Clip);
 UFUNCTION(BlueprintCallable,Category="Nova|Authoring")
 static bool AddMovement(UAnimBlueprint* GraphAsset,UAnimSequence* Stone,UAnimSequence* Orbit);
#endif
};
