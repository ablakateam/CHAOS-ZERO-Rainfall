#pragma once
#include "CoreMinimal.h"
#include "Echo11.h"

class AZeroRunner;
struct FShot;
struct FMinimalViewInfo;

// R13. SOLO, seen again from the air. When the last throw is spent and the dust has settled the city stands up once
// more, and a drone follows the whole round from above: the runner as a figure of light with a trail on the street,
// every throw on its moment, every house down again in the same order. The way between two throws is run through
// quickly. The throws and the falls are real: the tape gives the moments, the game does the rest.
struct FRecall13
{
 struct FStop
 {
  float Tape=0.f,Play=0.f,Need=1.f;
  int32 Section=INDEX_NONE;
  bool Big=false,Stay=false; // Stay: too soon after the last one, or nothing to go for.
  FVector At=FVector::ZeroVector,Runner=FVector::ZeroVector;
  FVector Out=FVector::ForwardVector,Foot=FVector::ZeroVector; // The street before the house, and what is walked round.
  double Az=0.,Far=2500.,High=2100.,Drift=6.,Lift=0.,Merit=0.;
 };
 struct FKnot { float Play=0.f,Tape=0.f; };
 // What the page of results tells. The second time counts for nothing.
 struct FTold { int32 Score=0,Towers=0,Spans=0,Fixtures=0,Props=0,Peak=0,MaxCombo=0,TotalShots=0,Ammo=0; };

 FEcho11::FTape Tape;
 TArray<FEcho11::FFall> Falls;
 float Clock=0.f;            // Of the round.
 float Idle=0.f;             // Since the last throw and the last house.
 bool On=false,Done=false;
 bool Holds=false; // The results stand over the ruins seen from the air.
 bool Buried=false; // How the round ended.

 float Play=0.f,Length=0.f,Real=0.f;
 int32 DueAct=0,DueFall=0,Forced=0,Thrown=0;
 TArray<FStop> Stops;
 TArray<FKnot> Knots;
 FVector Middle=FVector::ZeroVector,Crown=FVector(0.,0.,6000.); // The last look, from high up.
 FVector Lens=FVector::ZeroVector,Look13=FVector::ZeroVector;
 bool Set=false;
 TArray<FVector> Walked;        // The whole way of the runner, laid over the rubble at the end.
 FTold Told;

 void Reset();
 void Tick(AZeroRunner& G,float D);
 void Note(AZeroRunner& G,const FShot& A,float Late);
 void Fell(AZeroRunner& G,int32 Section);
 bool Spares(const AZeroRunner& G,int32 Section) const; // A house that stood at the end of the round stays up.
 bool Ready(const AZeroRunner& G) const;  // There is something to be seen.
 bool Wanted(const AZeroRunner& G) const; // By itself, once, when the last throw is spent.
 void Begin(AZeroRunner& G);
 void Stop(AZeroRunner& G);
 bool View(AZeroRunner& G,FMinimalViewInfo& V);
 float At(float P) const;
 int32 Now() const; // The place of the camera that is being used.

private:
 bool Bound=false;
 void Sample(AZeroRunner& G);
 void Plan(AZeroRunner& G);
 void Choose(AZeroRunner& G,FStop& S,double Before) const;
 void Rise(AZeroRunner& G);
 FVector Ran(float T) const; // Where the runner was.
 double Roof(const AZeroRunner& G,const FVector& P,double Edge) const;
 void Trail(AZeroRunner& G,float T);
 FVector Place(const FStop& S,float P) const;
};
