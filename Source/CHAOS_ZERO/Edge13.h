#pragma once
#include "CoreMinimal.h"

class ACharacter;
class AZeroRunner;

// R13. The end of the street. The walls are a metre and a half thick. The engine frees a body from a slab
// by putting it where there is room, up to five metres away in one step, and behind the wall there was room.
struct FEdge13
{
 // The faces of the walls that look at the street, District.cpp.
 static constexpr double X=5330.,Y=5276.;
 struct FTrack
 {
  FVector Good=FVector::ZeroVector;
  bool Known=false;
  float Stuck=0.f,Since=99.f; // How long inside something, and since the last help.
  int32 Tries=0;
  FVector Home=FVector::ZeroVector; // Where the body was when it last got anywhere.
  float Caged=0.f;                  // How long somebody has tried to walk since.
  int32 Kept=0,Freed=0,Dug=0; // Brought back from outside, let out of a slab, let out of a closed pocket.
  double Worst=-1.e6;   // Furthest the middle of the body got past a face, cm.
 };
 FTrack Who[2];
 double Lens=-1.e6; // The same for the lens of the game.

 void Build(AZeroRunner& G);
 void Tick(AZeroRunner& G,float D);
 void Forget();
 void Look(FVector& Eye,bool Playing);
 static double Beyond(const FVector& P) {return FMath::Max(FMath::Abs(P.X)-X,FMath::Abs(P.Y)-Y);}
 static bool Old(); // -ZeroOldEdge13, the control of the test. Development only.
private:
 void Hold(AZeroRunner& G,ACharacter* Body,FTrack& T,float D);
};
