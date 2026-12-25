#pragma once

#include "CoreMinimal.h"

class AZeroRunner;
class UPhysicalAnimationComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FMinimalViewInfo;

// One instance on each runner. Published state is read by the camera and
// the independent capture. The raw signed clearance is never thresholded.
struct FFinale5
{
 bool Active=false,Nonlethal=false,AtRest=false,Supported=false;
 bool Recovering=false,Recovered=false,Ducked=false,FX=false,Driven=false;
 bool Aftershock=false,Splashed=false;
 int32 Direction=0;
 int32 RiseSlot7=INDEX_NONE;
 float RiseBegin7=0.f,RiseTime7=0.f,RiseLength7=0.f;
 FVector RiseStart7=FVector::ZeroVector,RiseEnd7=FVector::ZeroVector;
 float Guard=0.f,LookUp=0.f,Blend=0.f,Drive=0.f,GetUp=0.f,Age=0.f;
 double Gap=0.,SupportGap=0.;
 TWeakObjectPtr<UStaticMeshComponent> Slab;
 TWeakObjectPtr<UPhysicalAnimationComponent> Motor;
 FTransform SlabPose=FTransform::Identity;
 FVector Half=FVector::ZeroVector;
 int32 Capsules=0,FeetInContact=0;
 FVector Approach=FVector::ForwardVector;

 void Predict(AZeroRunner& G,float Dt);
 bool RefineOverhead(AZeroRunner& G,const UStaticMeshComponent& C,const FTransform& A,
                     const FTransform& B,double& Time,FVector& Point,FVector& Normal);
 void Contact(AZeroRunner& G,UStaticMeshComponent* C,const FTransform& A,const FTransform& B,double Time);
 void Start(AZeroRunner& G,UPrimitiveComponent* Fragment,FVector P,FVector Velocity,FVector ApproachSpeed7);
 float RestoreGrip7() const{return FMath::SmoothStep(0.f,.23f,ReturnTime);}
 void DriveBody(AZeroRunner& G);
 void Published(AZeroRunner& G);
 void Tick(AZeroRunner& G,float Dt);
 void Camera(AZeroRunner& G,FMinimalViewInfo& V,float Dt);
 void Reset(AZeroRunner& G);
 bool Holds(const UStaticMeshComponent* C) const;
 FVector Side10() const{return Axis.RotateAngleAxis(Direction==0?15.:Direction<0?-35.:-38.,FVector::UpVector);} // Where the closing view stands.
#if UE_BUILD_DEVELOPMENT
 FString BearingEvidence(int32 Sample,uint64 EngineFrame) const;
#endif
private:
 FName TouchBody=NAME_None;
 bool Retain=false,CameraReady=false,WaterChecked=false,Shed=false,RestoreCapsule=false;
 float Still=0.f,GetUpTime=0.f,ReturnTime=0.f,StartFov=78.f;
 double Ground=0.;
 FVector DownCamera7=FVector::ForwardVector;
 double BearingLimit7=0.;
 FVector Axis=FVector::ForwardVector,StartView=FVector::ZeroVector,LastView=FVector::ZeroVector;
 FQuat StartLook=FQuat::Identity,LastLook7=FQuat::Identity;
 TArray<TWeakObjectPtr<AActor>> Supports;
 struct FCorner
 {
  TWeakObjectPtr<UStaticMeshComponent> Mesh;
  FTransform Start,End;
  double Seconds;
 };
 TArray<FCorner> Corners;
 bool Seated7=false;
 TEnumAsByte<ETickingGroup> FaceStart7=TG_PrePhysics,FaceEnd7=TG_PrePhysics;
 bool LateFace7=false;
 void RestoreFace7(AZeroRunner& G);
 void SettleCorners();
 void UpdateSlab(UStaticMeshComponent& C);
 void BuildBearings(AZeroRunner& G,UStaticMeshComponent& C,FVector V);
 void CheckBearings(float Dt);
 void ReleaseDriver(AZeroRunner& G);
 void SetDuck(AZeroRunner& G,bool Enabled);
 void FinishGetUp(AZeroRunner& G);
 FName HeldPalm=NAME_None;
 double HoldYaw=0.,HoldTime=-1.;
};
