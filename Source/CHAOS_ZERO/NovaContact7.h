#pragma once
#include "CoreMinimal.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

// Query helpers for the local MetaHuman PA. Read-only. Chaos continues to
// solve the original capsule and box primitives, their mass and constraints.
namespace NovaContact7
{
struct FContactNames
{
 FName Pelvis;
 FName ThighL;
 FName ThighR;
 FName CalfL;
 FName CalfR;
 FName FootL;
 FName FootR;
 FName Head;
 FName Chest;
 FName UpperarmL;
 FName UpperarmR;
 FName LowerarmL;
 FName LowerarmR;
 FName HandL;
 FName HandR;
};
inline const FContactNames& Names(bool MetaHuman)
{
 static const FContactNames Nova={
  TEXT("pelvis"),
  TEXT("thigh_l"),
  TEXT("thigh_r"),
  TEXT("calf_l"),
  TEXT("calf_r"),
  TEXT("foot_l"),
  TEXT("foot_r"),
  TEXT("head"),
  TEXT("spine_04"),
  TEXT("upperarm_l"),
  TEXT("upperarm_r"),
  TEXT("lowerarm_l"),
  TEXT("lowerarm_r"),
  TEXT("hand_l"),
  TEXT("hand_r")
 };
 static const FContactNames Legacy={
  TEXT("hips31"),
  TEXT("leg_l"),
  TEXT("leg_r"),
  TEXT("knee_l"),
  TEXT("knee_r"),
  TEXT("ankle_l"),
  TEXT("ankle_r"),
  TEXT("hood31"),
  TEXT("chest31"),
  TEXT("arm_l"),
  TEXT("arm_r"),
  TEXT("elbow_l"),
  TEXT("elbow_r"),
  TEXT("palm_l"),
  TEXT("palm_r")
 };
 return MetaHuman?Nova:Legacy;
}

template<class Visitor>
inline void ForEach(const USkeletalBodySetup& Setup,Visitor&& Visit)
{
 const auto& Geometry=Setup.AggGeom;
 for(const auto& Capsule:Geometry.SphylElems)Visit(Capsule);
 for(const auto& Sphere:Geometry.SphereElems){
  FKSphylElem Probe;
  Probe.Center=Sphere.Center;
  Probe.Radius=Sphere.Radius;
  Probe.Length=0.f;
  Probe.Rotation=FRotator::ZeroRotator;
  Visit(Probe);
 }
 // Sample the long axis and both outer rails of each hand / foot box.
 // Each capsule is strictly inscribed. The four sharp corners remain
 // the responsibility of Chaos, outside this early contact estimate.
 for(const auto& Box:Geometry.BoxElems){
  const FVector Size(Box.X,Box.Y,Box.Z);
  if(Size.GetMin()<=0.)continue;
  int32 Along=0;
  for(int32 Axis=1;Axis!=3;++Axis)if(Size[Axis]>Size[Along])Along=Axis;
  const int32 A=(Along+1)%3,B=(Along+2)%3;
  const int32 Across=Size[A]>=Size[B]?A:B;
  const double Spread=.5*(Size[Across]-Size.GetMin());
  const int32 Extent=Spread>UE_KINDA_SMALL_NUMBER?1:0;
  FVector AxisVector=FVector::ZeroVector;
  AxisVector[Along]=1.;
  FKSphylElem Probe;
  Probe.Length=float(Size[Along]-Size.GetMin());
  Probe.Radius=float(.5*Size.GetMin());
  Probe.Rotation=FRotationMatrix::MakeFromZ(Box.Rotation.RotateVector(AxisVector)).Rotator();
  for(int32 Side=-Extent;Side<=Extent;++Side){
   FVector Offset=FVector::ZeroVector;
   Offset[Across]=Spread*Side;
   Probe.Center=Box.Center+Box.Rotation.RotateVector(Offset);
   Visit(Probe);
  }
 }
}
}
