#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class AActor;
class AZeroRunner;
class UDecalComponent;
class UEchoSkin11;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FMinimalViewInfo;
struct FShot;

// R11, phase 2. ECHO: a match of three turns of time on the same street. When a turn ends, time
// runs back to the start, and a shadow of each fighter runs the last turn again and throws
// everything again. The first death of a fighter is only a premonition: time runs back from it,
// and on the next turn the fighter sees where and when it will happen and can change it.
// Side 0 is the player, 1 is AXIOM. A shot of a shadow has Side 2 or 3, and what it brings down
// has Cause8 3 or 4.
struct FEcho11
{
 friend struct FRecall13; // Shows a round of SOLO with the same tape and the same figure.
 static constexpr int32 Turns=3;
 static constexpr float Every=1.f/30.f;   // Between two samples of a tape.
 static constexpr float Warning=3.f;      // The street tells that the turn is ending.
 static constexpr float Dying=2.35f;      // Real seconds a premonition is shown before time turns.
 static constexpr float Stop=.36f,Back=1.98f,Whole=2.72f; // Of the turn itself: standstill, back at the start, over.
 static constexpr float Fading=.7f;       // A shadow at the end of its tape.

 struct FAct { float At=0.f,Power=0.f; int32 Tool=0; FVector P,V,Aim; FRotator Attitude; };
 struct FFall { float At=0.f; int32 Section=INDEX_NONE,Cause=0; };
 // Everything one fighter did in one turn.
 struct FTape
 {
  int32 Joints=0;
  float End=0.f;
  TArray<float> Times;
  TArray<FTransform3f> Roots;
  TArray<int16> Pose;       // Eight numbers a joint: rotation, place, size.
  TArray<uint8> Items;      // Which of the six things were to be seen.
  TArray<int32> First;      // Their places start here in Things.
  TArray<FTransform3f> Things;
  TArray<FAct> Acts;
  void Reset();
 };
 struct FGhost
 {
  TWeakObjectPtr<AActor> Home;
  TWeakObjectPtr<UEchoSkin11> Skin;
  TWeakObjectPtr<UStaticMeshComponent> Hair,Items[6];
  TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
  FTransform Scalp=FTransform::Identity; // From the head at rest to the space of the hair.
  FVector At=FVector::ZeroVector;
  int32 Crown=INDEX_NONE;
  float Fade=0.f,Leaving=-1.f;
  bool Shown=false;
 };
 // Where and when a fighter is going to die, unless something changes.
 struct FFate { bool Set=false,Passed=false,Told=false; float At=0.f,Since=9.f; FVector P=FVector::ZeroVector; TWeakObjectPtr<UDecalComponent> Mark; TWeakObjectPtr<UMaterialInstanceDynamic> Ink; };
 struct FHeld { TWeakObjectPtr<UPrimitiveComponent> Piece; FVector P,V,W; FQuat Q; double Age=0.; };

 bool On=false;
 int32 Turn=0,Length[Turns]={24,30,40};
 bool Sight[2]={true,true};  // The premonition is still there.
 FTape Now[2],Past[2];
 FFate Fate[2];
 FGhost Ghosts[2];
 TArray<FFall> Falls;        // Of this turn.
 TArray<FFall> Before;       // Of the last one.
 int32 Due[2]={0,0};

 int32 Dead=INDEX_NONE,Cause=INDEX_NONE; // Whose premonition runs, and why.
 FString Reason,Line;        // One phrase for the end, one for a moment on the street.
 float LineAge=9.f;
 float T=-1.f;               // Real seconds since time stopped.
 bool Whole11=true;          // The street behind the veil is restored.
 float Flow=1.f,RealStep=0.f,After=0.f; // After: seconds of the game since the death that is shown.
 int32 Beat=0;
 bool Muffled=false;

 // Figures for the checks.
 int32 Thrown[2]={0,0},Skipped=0,Changed=0,Turned=0;
 double WorstAct=0.,RestoreMs=0.,TapeMs=0.,ShowMs=0.;
 int32 Census=0;

 void Open(AZeroRunner& G,int32 Seed);
 void Leave(AZeroRunner& G);
 // The start of a frame of the game, before its rules.
 void Tick(AZeroRunner& G,float D);
 bool Live(const AZeroRunner& G) const;
 bool Last() const {return Turn>=Turns-1;}
 float Left(const AZeroRunner& G) const;
 // Asked by the rules at a death. True: it was a premonition.
 bool Saves(AZeroRunner& G,int32 Who,const FVector& Point);
 void Closed(AZeroRunner& G,int32 Winner);
 void Note(AZeroRunner& G,const FShot& A,float Late);
 void Fell(AZeroRunner& G,int32 Section,int32 Author);
 void Emit(AZeroRunner& G,float Dt);
 FVector Hand(int32 Who) const;
 float Pace(const AZeroRunner& G) const;
 double Street(float D) const;       // How far the weather moves in this frame. Back, too.
 bool Lens(AZeroRunner& G,FMinimalViewInfo& V);
 void Grade(FMinimalViewInfo& V) const;
 bool Turning() const {return On&&T>=0.f;}
 // The old street stands still behind the veil.
 bool Holding() const {return Turning()&&!Whole11;}
 // The veil hides the street while it is put back.
 float Veil() const;
 int32 Count(AZeroRunner& G) const;  // Everything that stands on the street.

private:
 TArray<FTransform> Shown;
 TArray<FHeld> Loose;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Trail;
 TStrongObjectPtr<UMaterialInstanceDynamic> Glass;
 TArray<FHeld> Flying;      // Loose parts of the facades, in the order of the scatter.
 FVector From=FVector::ZeroVector;
 FQuat FromTurn=FQuat::Identity;
 float FromFov=78.f,Run=0.f,Drain=0.f,Wave=-1.f;
 double Room=0.;  // How far the lens can rise from where time stopped.
 bool Wide=false; // The picture has cut to a view of the whole place.
 bool Bound=false,Turned11=false,Freed=false;

 USkeletalMeshComponent* Body(const AZeroRunner& G,int32 Who) const;
 UStaticMeshComponent* Thing(const AZeroRunner& G,int32 Who,int32 I) const;
 void Build(AZeroRunner& G);
 void Sample(AZeroRunner& G,int32 Who);
 void Write(AZeroRunner& G,int32 Who,FTape& Tape,float At); // One moment of a fighter onto a tape.
 bool Read(const FTape& Tape,float At,TArray<FTransform>& Out,FTransform& Root,uint8& Items,TArray<FTransform,TInlineAllocator<6>>& Things) const;
 void Show(AZeroRunner& G,int32 Who,const FTape& Tape,float At,float Fade,float Heat);
 void Hide(int32 Who);
 void Begin(AZeroRunner& G);
 void Restore(AZeroRunner& G);
 void Freeze(AZeroRunner& G);
 void Stand(AZeroRunner& G);
 void Draw(AZeroRunner& G,float U);
 void Mark(AZeroRunner& G);
 void Unmark();
 void Conceal(AZeroRunner& G) const;
 void Say(const FString& Text);
 void Muffle(AZeroRunner& G,bool Active);
 int32 Blame(const AZeroRunner& G,const FVector& Point,bool& Several) const;
 void Finish(AZeroRunner& G);
};
