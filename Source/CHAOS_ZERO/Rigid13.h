#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

struct FBodyInstance;
class AZeroRunner;
class UStaticMeshComponent;

// R13. Every piece of a broken house has a volume. A body of the solver without an actor: it costs a fraction of one,
// so that frames, pipes, rails and plates of cladding get what only the big slabs had. They meet the street, the
// rubble, the slabs and each other. No query of the game sees them and they hurt nobody.
namespace Rigid13
{
using FBody=TSharedPtr<FBodyInstance>;

bool Old();                              // -ZeroOldDebris13, the control of the tests. Development only.
int32 Falls(const AZeroRunner& G);       // Heavy pieces in the solver at once.
int32 Loose(const AZeroRunner& G);       // Light pieces with a body, moving or asleep.

// Moves: a free body. Otherwise the solid storey of a house that still stands or leans.
FBody Make(AZeroRunner& G,const FVector& P,const FQuat& Q,const FVector& Half,double Kg,bool Moves);
void Push(FBodyInstance& B,const FVector& V,const FVector& Spin);
FTransform Where(const FBodyInstance& B);
void Carry(FBodyInstance& B,const FTransform& To);
void Firm(FBodyInstance& B,bool Stands); // A piece at rest becomes part of the ground: it carries others and costs nothing.

// What the solver took, measured on this computer and in this frame. A heap of hundreds of pieces that all touch each other
// took 80 ms, and since a longer frame asks for more steps it fed itself. With strain the heap comes to rest sooner.
struct FWarden:FTickFunction
{
 AZeroRunner* Home=nullptr;
 double Begun=0.;
 float Ms=0.f,Worst=0.f;
 int32 Passes=96;    // Of the solver, for a fallen fighter.
 FDelegateHandle Start;
 void Open(AZeroRunner& G);
 void Close();
 float Strain() const; // 0 there is time, 1 there is none left.
private:
 void Joints(int32 Want);
public:
 virtual void ExecuteTick(float D,ELevelTick Type,ENamedThreads::Type Thread,const FGraphEventRef& Done) override;
 virtual FString DiagnosticMessage() override {return TEXT("Warden13");}
};

#if !UE_BUILD_SHIPPING
// How deep the pieces are inside each other, counted while a film runs with -ZeroOverlap13.
struct FCount13
{
 int32 Frames=0;
 int64 Pairs[4]={0,0,0,0},Seen=0; // Heavy with heavy, heavy with light, light with light, with a standing storey.
 double Depth[4]={0.,0.,0.,0.},Worst[4]={0.,0.,0.,0.};
 int32 Most=0,Told13=0;
 double Ms=0.;
};
void Measure(AZeroRunner& G,FCount13& C);
FString Tell(const FCount13& C);
#endif
}
