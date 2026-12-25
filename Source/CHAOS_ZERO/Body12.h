#pragma once
#include "CoreMinimal.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/StrongObjectPtr.h"

class AZeroRunner;
class USkeletalMesh;
class USkeletalMeshComponent;
class UPrimitiveComponent;

// Version 12. A fallen fighter is solid: no limb goes through a limb, no joint past what a
// person can do, and what comes down on the street does not come to rest inside a body.
struct FBody12
{
 // One rounded part of a fallen body, in the world.
 struct FCap { FVector A=FVector::ZeroVector,B=FVector::ZeroVector; double R=0.; FName Bone; };
 TArray<FCap> Caps[2]; // 0 the player, 1 AXIOM, on their feet or not.
 FBox Reach[2]={FBox(ForceInit),FBox(ForceInit)};
 bool Down[2]={false,false};

 // Which parts of the body may touch, how thick the dressed limbs are, how far a joint goes.
 // Once for each physics asset, before the first body is made from it.
 static void Refit(const USkeletalMesh& Mesh);
 static bool Old(); // -ZeroOldBody12: the bodies of version 11, for comparison.

 void AfterSolver(AZeroRunner& G,float Dt);
 void Clear();
 bool Any() const {return Caps[0].Num()||Caps[1].Num();}
 bool Fell() const {return Down[0]||Down[1];}
 bool Near(const FBox& Box,double Margin,bool Lying=true) const;
 // A solid piece near a fallen body stays in the solver until it lies on the body or beside it.
 bool Holds(UPrimitiveComponent& Piece,float Age,float Still) const;
 // Before a piece is laid for good: moved off the body, or refused.
 bool Lay(const FBoxSphereBounds& Shape,FTransform& Tx,UPrimitiveComponent* Source);
 // How deep a box sits in a fallen body, and the way out of it. Zero when it is clear.
 double Deep(const FVector& P,const FQuat& Q,const FVector& Half,FVector& Out,bool Lying=false) const;
 // The shortest slide along the street that frees a box lying in a body. Way keeps the choice.
 double Slide(const FVector& P,const FQuat& Q,const FVector& Half,FVector& Way) const;
 // The way off a person for a part in flight, on their feet or not. It never goes on through them.
 double Shed(const FVector& P,const FQuat& Q,const FVector& Half,const FVector& V,FVector& Way) const;
 double Deep(UPrimitiveComponent& Piece) const; // The same for a solid piece, by its own hull.
 // A joint that starts beyond its stop is led back to it. A stop that bites at once would throw the limb.
 void Ease(USkeletalMeshComponent& Body,int32 Who);
 void Yield(USkeletalMeshComponent& Body,int32 Who,float Dt);
 // What comes down on a person presses them to the street. The solver alone would sooner fling them.
 void Calm(USkeletalMeshComponent& Body,int32 Who,const AZeroRunner& G);
 // Boots do not hold on a wall: arms and legs slip off what stands beside them, the trunk hardly slides.
 void Smooth(USkeletalMeshComponent& Body);

 struct FStart { FName Joint; float Swing1=0.f,Swing2=0.f,Twist=0.f; };
 TArray<FStart> Starts[2];
 float Eased[2]={9.f,9.f};
 float Lain[2]={0.f,0.f}; // Seconds since the fall began.
 bool Stilled[2]={false,false}; // It has come to rest and stays so.
 int32 Calmed=0;
 TStrongObjectPtr<UPhysicalMaterial> Limb,Trunk;
 int32 Slid=0,Bounced=0,Kept=0,Left=0;

#if !UE_BUILD_SHIPPING
 // The worst of a fall, read from the published pose. Centimetres and degrees.
 struct FWorst { double Self=0.,Joint=0.,Solid=0.,Loose=0.,Ground=0.; FString SelfAt,JointAt,SolidAt,LooseAt; double SelfSum=0.,SolidSum=0.,LooseSum=0.,JointSum=0.,High=0.; int32 Frames=0; };
 FWorst Worst[2],Alive[2];
 float Fallen[2]={0.f,0.f};
 int32 Tick=0;
 void Audit(AZeroRunner& G,int32 Who,const USkeletalMeshComponent& Body,bool Lies);
 FString Sum(int32 Who) const;
#endif
};
