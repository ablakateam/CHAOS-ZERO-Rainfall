#pragma once
#include "CoreMinimal.h"
#include "Topple10.h"

class AZeroRunner;
class AActor;
class USceneComponent;
class USkeletalMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
struct FMinimalViewInfo;

// R10. The moment a fighter is buried. FOrbit10 is the live part: the street slows down and
// the lens flies round the body, close. FReplay10 is the kill cam of a duel: the last second
// and the blow itself, played again from a tape with a lens that knows what is coming.

struct FOrbit10
{
 static constexpr float Length=3.4f; // Real seconds of the live flight.
 bool On=false,Cut=false,Fast=false; // Fast: the sound of time picking up again has played.
 float Age=0.f;
 double Yaw0=0.,Dir=1.,Sweep=235.,Rise=0.,Scale=1.,Reach0=300.,Lift0=20.;
 // Where the lens comes to rest in solo when the closing view of the finale is walled in.
 bool Judged=false,Rest=false;
 TMap<TWeakObjectPtr<AActor>,float> Veils; // How long something has stood before the lens.
 TMap<TWeakObjectPtr<AActor>,FBox> Wholes; // R12. The size of a piece with all that is fixed to it.
 double RestSeen=0.; // How much of the body the closing view shows, 0 to 1.
 FVector RestAt=FVector::ZeroVector;
 FRotator RestTurn=FRotator::ZeroRotator;
 FVector Focus=FVector::ZeroVector,Lens=FVector::ZeroVector,From=FVector::ZeroVector;
 FQuat FromTurn=FQuat::Identity;
 float FromFov=78.f;

 // Slow motion around the blow, from real seconds since.
 static float Pace(float Real);
 // CutTo: the subject is far from the present view, so the flight opens with a cut.
 // End: the bearing to finish on, if it matters.
 void Begin(AZeroRunner& G,const FVector& Subject,bool CutTo,TOptional<double> End={});
 void View(AZeroRunner& G,FMinimalViewInfo& V,const FVector& Subject,float Real);
 void Settle(AZeroRunner& G,const FVector& Subject,const USkeletalMeshComponent* Who=nullptr);
 void Unveil(AZeroRunner& G,const FVector& Glass,const FVector& Mark10,float Real); // Rubble that has come to lie in front of the lens is left out.
 // A piece that comes to rest across the closing view.
 bool Bars(const UStaticMesh* Shape,const FTransform& Tx) const;
 void Reset(){*this=FOrbit10();}
};

struct FReplay10
{
 static constexpr double Before=1.25,Beyond=1.15; // Game seconds kept on each side of the blow.
 struct FFigure { FTransform Root; TArray<FTransform3f> Bones; uint32 Items=0; };
 struct FPiece { int32 Track=0; FVector3f P; FQuat4f Q; };
 struct FWallPose { int32 Section=INDEX_NONE; FTransform Move[2]; double Stump=0.,Base=0.,Top=0.; };
 struct FShot10 { double Time=0.; FFigure Figure[2]; TArray<FPiece> Pieces; TArray<FWallPose> Walls; };
 struct FPart { int32 Pool=0,Slot=INDEX_NONE; FTransform Rel; };
 struct FTrack { TArray<FPart,TInlineAllocator<1>> Parts; FVector Mid=FVector::ZeroVector,Half=FVector::OneVector; bool Used=false,Out=false,Drawn=false,Placed=false; };
 // Rubble that lies still, from this moment on.
 struct FStill { int32 Track=0; FVector P; FQuat Q; double From=0.,To=1.e18; };
 struct FStamp { TWeakObjectPtr<UInstancedStaticMeshComponent> Batch; FTransform Tx; double Time=0.; };
 struct FHide { TWeakObjectPtr<UInstancedStaticMeshComponent> Batch; int32 Item=INDEX_NONE; FTransform Rest; double Time=0.; };
 struct FWall { int32 Section=INDEX_NONE; double Time=0.; TWeakObjectPtr<AActor> Frame; TWeakObjectPtr<USceneComponent> Root[2]; };
 // Two shots: the last steps, wide, then the blow itself, close.
 struct FPath { int32 Shot=0; double Yaw=0.,Dir=1.,Lift=12.,Near=1.; double Merit=-1.e9; float Seen=0.f; };
 static constexpr double Splice=-.17;

 // The tape.
 TArray<FShot10> Ring;
 int32 Next=0,Filled=0;
 double Now=0.,Last=-1.;
 TArray<FTrack> Tracks;
 TMap<TWeakObjectPtr<AActor>,int32> Known;
 TArray<FHide> Hides;
 TArray<FStill> Stills;
 TArray<FStamp> Stamps;
 TMap<int32,int32> Loose; // Loose parts of a facade by their number.
 int32 StampNext=0;
 TArray<FWall> Walls;
 FScatter10 Ghost; // Only its pools: one batch for each mesh with its materials.

 // The cut.
 int32 Victim=INDEX_NONE;
 bool Sealed=false,Ready=false,Playing=false,Done=false;
 double Hit=0.,S=0.,S0=0.,S1=0.;
 FVector Blow=FVector::ZeroVector;
 float Run=0.f,Total=0.f;
 TArray<int32> Order;       // Shots in time.
 TArray<FVector> Aim,Crown; // The smoothed chest and the head, one for each shot.
 TArray<double> Times;      // Tape time at every sixtieth of the cut.
 float First=0.f;           // Real length of the opening shot.
 TArray<FPath> Paths;
 FPath Best[2];
 bool Second=false;
 int32 LitShot=INDEX_NONE,LitSpot=0;
 int32 Tried=0,Built=0,HideNext=0,PairAt=INDEX_NONE;
 TMap<int32,int32> Pair;
 bool Struck=false,Bound=false;
 TArray<TWeakObjectPtr<AActor>> Blanked;
 TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Batches; // Rubble of today with pieces that came down since.
 TArray<FTransform> Shown[2];
 FTransform ShownRoot[2];
 FVector Lens=FVector::ZeroVector,Focus=FVector::ZeroVector;
 FRotator Turn=FRotator::ZeroRotator;
 float Fov=50.f;
 double WorstTape=0.,WorstPlay=0.,WorstPlan=0.;

 static double Pace(double T); // Of the tape, from seconds around the blow.
 void Record(AZeroRunner& G,float Dt);
 void Mark(AZeroRunner& G,int32 Who,const FVector& Point);
 bool Waiting() const {return Victim!=INDEX_NONE&&!Done&&!Playing;}
 // The tape keeps no face. Up to the blow the eyes are open, they close as it lands.
 // Real seconds in which a slab hid both the body and the face, for each of the two shots.
 float Masked[2]={0.f,0.f};
 bool Behind=false;
 float Lids() const {return Playing?FMath::SmoothStep(-.015f,.17f,float(S)):1.f;}
 void Start(AZeroRunner& G);
 void Tick(AZeroRunner& G,float Real);
 void Stop(AZeroRunner& G);
 void Clear(AZeroRunner& G);
 void Light(AZeroRunner& G,float Real); // Key, fill and rim of the cut.
 // The wall copies of a building tell the tape what leaves them, and are kept for the cut.
 void Hide(UInstancedStaticMeshComponent* Batch,int32 Item,const FTransform& Rest);
 // A piece came to rest: as part of the street rubble, or as a loose part that nobody trips over.
 void Rest(UInstancedStaticMeshComponent* Batch,const FTransform& Tx);
 void Lie(AZeroRunner& G,const FScatter10::FBody& Body);
 void Rise(const FScatter10::FBody& Body); // R12: a part at rest is moved again.
 bool Keep(int32 Section,AActor* Frame,USceneComponent* A,USceneComponent* B);

private:
 USkeletalMeshComponent* Skin(const AZeroRunner& G,int32 Who) const;
 AActor* Item(const AZeroRunner& G,int32 Who,int32 I) const;
 int32 TrackOf(AZeroRunner& G,AActor* Model);
 int32 TrackOf(AZeroRunner& G,const FScatter10::FBody& Body);
 void Absorb(AZeroRunner& G);
 void Lay(int32 Budget);
 void Publish(AZeroRunner& G,int32 Who);
 void Prepare(AZeroRunner& G);
 void Try(AZeroRunner& G,FPath& Path,const FCollisionQueryParams& Skip);
 int32 At(double T,double& Alpha) const; // Index into Order.
 FVector AimAt(double T) const {return Along(Aim,T);}
 FVector Along(const TArray<FVector>& Line,double T) const;
 void Choose();
 void Look(const FPath& Path,double U,double T,FVector& P,FVector& To,float& Angle,float& Roll) const;
 void Draw(AZeroRunner& G);
};
