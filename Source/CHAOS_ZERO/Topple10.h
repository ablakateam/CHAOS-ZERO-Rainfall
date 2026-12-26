#pragma once
#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Rigid13.h"

class AZeroRunner;
class AActor;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

// R10. A building that is hit does not turn into slabs at once. The hit leaves a hole with
// fire or smoke, the tower shudders, leans over a hinge storey, creaks, and breaks up storey
// by storey. For that time its facade is drawn by a moving copy of the very same instances.

// What a slab, a room or a lintel takes over from the leaning part it breaks out of.
struct FToss10
{
 FTransform Move=FTransform::Identity;
 FVector Base=FVector::ZeroVector,Pivot=FVector::ZeroVector,Spin=FVector::ZeroVector,Drift=FVector::ZeroVector;
 FRotator Facing=FRotator::ZeroRotator;
 double Sink=0.;
 mutable int32 Turn=0; // Slabs take turns: some go with the swing, some drop where they broke off.
 bool Mirror=false; // Falls to the rear: the plates of the front change sides.
 void Apply(FVector& P,FRotator& R,FVector& V) const;
};

// Loose parts of a facade in flight: frames, rails, pipes, units, whole signs. They hurt nobody and stay for
// the round. Since R13 each has a body of its own in the solver: they land on the rubble, not inside it.
struct FScatter10
{
 struct FPool { TWeakObjectPtr<UStaticMesh> Mesh; TArray<TWeakObjectPtr<UObject>> Slots; TWeakObjectPtr<UInstancedStaticMeshComponent> Comp; };
 struct FPart { int32 Pool=0,Slot=0; FTransform Rel; };
 struct FBody
 {
  FVector P=FVector::ZeroVector,V=FVector::ZeroVector,Spin=FVector::ZeroVector,Half=FVector::OneVector;
  FQuat Q=FQuat::Identity,Flat=FQuat::Identity;
  float Age=0.f,Lie=-1.f;
  int32 Hits=0,Id=0;
  bool Out=false; // Left out of the picture, it stood before a camera.
  bool Moved=false; // R12: it lay where a body fell and is being pushed aside.
  float Held=0.f,Propped=0.f,Idle=0.f; // Seconds on top of a body, and without a push.
  FVector Way=FVector::ZeroVector;
  // A mast turns about its foot first. Tall is zero for everything that flies free.
  FVector Foot=FVector::ZeroVector,Axis=FVector::ForwardVector,Arm=FVector::ZeroVector;
  double Tall=0.,Tilt=0.,Swing=0.;
  TArray<FPart,TInlineAllocator<2>> Parts;
  Rigid13::FBody Rigid;
  float Quiet=0.f; // Seconds it has hardly moved.
  bool Firm=false; // At rest it is part of the ground.
 };
 TArray<FPool> Pools;
 TArray<FBody> Active,Rested;
 int32 Serial=0;
 TWeakObjectPtr<AActor> Home;
 TMap<FString,TWeakObjectPtr<UInstancedStaticMeshComponent>> Models;
 int32 Laid=0,Peak=0,Solid13=0,PeakSolid13=0;
 void Wake(const FBox& Where); // What it lay on is gone.
 void Let(); // Time stands still: nothing moves them any more.
 void Add(AZeroRunner& G,TConstArrayView<TPair<UStaticMeshComponent*,FTransform>> Parts,const FVector& Reach,const FQuat& Q,const FVector& P,const FVector& V,const FVector& Spin);
 // A plain lump of wall or steel in one of the kit shapes.
 void Lump(AZeroRunner& G,const FString& Shape,const FString& Finish,const FVector& P,const FQuat& Q,const FVector& Size,const FVector& V,const FVector& Spin);
 // The pole of a street section goes over as one piece, lamp, arm, boxes and all.
 bool Mast(AZeroRunner& G,int32 Section,const FVector& Toward);
 int32 PoolFor(AZeroRunner& G,UStaticMeshComponent* Like);
 void Drop(FBody& Body);
 void Tick(AZeroRunner& G,float D);
 void Clear();
};

struct FTopple10
{
 struct FClone { TWeakObjectPtr<UStaticMeshComponent> Copy,Source; TArray<uint8> Storey; int32 Left=0,Part=0; bool Pane=false; };
 struct FRider { TWeakObjectPtr<USceneComponent> Comp; FTransform Rest; int32 Storey=0; };
 struct FBurst { int32 Clone=0,Item=0; float At=0.f; };

 int32 Section=INDEX_NONE,Floors=5,Hinge=1,Tool=INDEX_NONE,Cursor=0,Group=0,Due=-1;
 float Lead=2.f,Age=0.f,Fallen=-1.f;
 double Angle=0.,Most=0.,Rate=0.,Sinking=0.,Sunk=0.,Slide=0.,Slid=0.;
 FVector Point=FVector::ZeroVector,Normal=FVector::ForwardVector,Way=FVector::ForwardVector,Pivot=FVector::ZeroVector;
 FTransform Move[2]; // 0 what stands, 1 what comes down.
 bool Hit=false,Built=false,Rung=false,Torn=false,Roomy=false,Rear=false;
 double Over10=0.; // How far it goes over sideways, -1 to 1 along the facade.
 // R13. Not two houses go down the same way. Chosen from where and how it was hit, and by the dice.
 enum class EManner:uint8{Lean,Pancake,Tree,Twist,Slip,Crown};
 struct FManner13
 {
  EManner Kind=EManner::Lean;
  bool TopFirst=false;           // The storeys above the hinge go from the roof down.
  float HoldUp=.07f,HoldDown=.2f; // Until the first of them goes, above and below.
  float PaceUp=1.f,PaceDown=.21f;
  double Lean=1.,Turn=0.;         // Share of the usual lean, and how far it twists, in radians.
  double Tip=1.,Reach=1350.;      // How eagerly it goes over, and how far the roof may land.
  double Sink=540.,SinkMost=900.,Slide=190.,SlideMost=210.;
 };
 FManner13 Manner;
 double Yaw=0.,YawRate=0.;
 TMap<int32,Rigid13::FBody> Cores; // Every storey that has not let go yet is solid for the debris.
 bool Storey13(const AZeroRunner& G,int32 Storey,FVector& P,FQuat& Q,FVector& Half) const;
 int32 Above13() const {return Manner.TopFirst?Hinge+Floors+1-NextUp:NextUp;}
 uint32 Gone=0; // One bit per storey.
 int32 NextUp=0,NextDown=0,Creaks=0,Bursts=0,HoleStorey=0;
 float WaitUp=0.f,WaitDown=0.f,NextPuff=0.f,NextChip=0.f;
 FRandomStream Dice,Fracture,Topology;
 TWeakObjectPtr<AActor> Frame,Flame;
 FVector FlameRest=FVector::ZeroVector;
 TWeakObjectPtr<USceneComponent> Root[2],Crush;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Ties; // The last bars of the crushed storey.
 TWeakObjectPtr<UInstancedStaticMeshComponent> Dark[2];
 TWeakObjectPtr<UMaterialInstanceDynamic> Mark;
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Cracks;
 TArray<TWeakObjectPtr<USceneComponent>> Hidden;
 TArray<FClone> Clones;
 TArray<FRider> Riders;
 TArray<FBurst> Panes;
 TArray<int32> Signs;
 struct FKit { FBox Reach=FBox(ForceInit); int32 Storey=-1; TArray<TPair<int32,int32>> Items; };
 TMap<int32,FKit> Kits;

 int32 StoreyAt(double Z) const;
 int32 PartOf(int32 Storey) const {return Storey>=Hinge?1:0;}
 // Heights over the pavement of what still hangs together: the stump, then the part above the hinge.
 void Extent(double& Stump,double& Base,double& Top) const;
 void Plan(AZeroRunner& G);
 void Breach(AZeroRunner& G);
 void Build(AZeroRunner& G,int32 Budget);
 void Copy(AZeroRunner& G,UStaticMeshComponent* Source);
 void Pose(AZeroRunner& G);
 void Creak(AZeroRunner& G,float D,float S);
 void HideItem(AZeroRunner& G,FClone& C,int32 Item);
 void KnockOut(AZeroRunner& G);
 void Gather(AZeroRunner& G,int32 Circuit);
 bool ThrowSign(AZeroRunner& G,int32 Circuit,const FVector& Extra);
 void Release(AZeroRunner& G,int32 Storey);
 void Crumble(AZeroRunner& G,int32 Storey);
 FToss10 Toss() const;
 // Is this head inside a storey that is coming down? With its speed there.
 bool Over13(const AZeroRunner& G,const FVector& Head,FVector& Speed) const;
 // They break when the storeys go. Nothing holds them in the air after that.
 void Snap11(AZeroRunner& G);
 void Finish(AZeroRunner& G);
};

struct FTopples10
{
 static constexpr float Lead=2.f;  // From the hit until the building lets go.
 static constexpr float Least=.5f;  // Anything queued shorter falls at once, as before.
 TArray<TSharedPtr<FTopple10>> Live;
 FScatter10 Scatter;
 const FToss10* Tossing=nullptr;
 int32 Leaned=0,Storeys=0;
 FTopple10::EManner Last13=FTopple10::EManner::Lean;
 int32 Manners13[6]={0,0,0,0,0,0};
#if !UE_BUILD_SHIPPING
 Rigid13::FCount13 Overlap13;
#endif
 double WorstMs=0.,PartMs[10]={}; // Whole step, and the worst of: hit, copy, release, crumble, pose, signs, slabs, dust, wall, loose parts.

 void Warm(AZeroRunner& G); // Load everything a fall needs before the first one.
 void Queue(AZeroRunner& G,int32 Section,float Delay);
 void Strike(AZeroRunner& G,int32 Section,const FVector& Point,const FVector& Normal,int32 Tool);
 bool Tick(AZeroRunner& G,float D);
 // The bookkeeping of the collapse is done. True if the storeys now follow one by one.
 bool Break(AZeroRunner& G,int32 Section,int32 Group);
 bool Falling(int32 Section) const;
 bool Backward(int32 Section) const;
 double Sideways(int32 Section) const;
 FTransform Carry(int32 Section,double Z) const;
 void Clear(AZeroRunner& G);
 void Meet13(AZeroRunner& G); // Whoever the house itself lands on.
 FTopple10* Find(int32 Section) const;
};
