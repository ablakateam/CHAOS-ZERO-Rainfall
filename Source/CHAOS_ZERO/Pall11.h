#pragma once
#include "CoreMinimal.h"

class AZeroRunner;
class UInstancedStaticMeshComponent;

// R11. The smoke of a fallen front hangs over the street for half a minute, climbs, leans with the wind and comes
// apart in holes. R13. All dust and smoke of a collapse has a volume. The flat clips of clouds and of blasts on a
// floor had a level underside, and in the air it looked as if they stood on a sheet of glass. Now every cloud is a
// ball of noise in the world that the eye looks through: it goes round slabs and people, it is darker below, and it
// turns as one walks past it. One batch of cards, one draw. The cards only open the pixels.
struct FPall11
{
 struct FPuff
 {
  FVector P=FVector::ZeroVector,V=FVector::ZeroVector;
  float Age=0.f,Life=30.f,Size=800.f,Lean=0.f,Spin=0.f,Pick=0.f,Dense=.5f,Rush=1.f;
  double Climb=60.;
  // R13.
   float Flat=.84f,Tone=.35f,Grow=1.25f,Warm=0.f,Drag=.75f;
  float Seen=-1.f,Looks=8.f; // Its part in the picture, see Ration.
  bool Quick=false; // A burst: out fast, slowed by the air, gone in seconds.
  bool Low=false;   // It rolls over the street.
 };
 TArray<FPuff> Puffs;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Cloud;
 FRandomStream Dice{1107};
 int32 Released=0,Peak=0;
 float Longest=0.f;
 double WorstMs=0.,Cost=0.; // Cost: pictures full of smoke times looks into it, the most so far.
 float Thrift=1.f;
 int32 Warmed=0; // The card draws the first cloud of a session for the driver, unseen, before a house falls.

 static int32 Limit(const AZeroRunner& G);
 // The volume is there. -ZeroOldSmoke13 shows the flat cards of before, Development only.
 static bool Deep(AZeroRunner& G);
 void Emit(AZeroRunner& G,const FVector& P,const FVector& Out,float Size,int32 Count);
 // Pressed out of a wall or a seam: Wide along the wall, Force 0 to 1.5.
 void Jet(AZeroRunner& G,const FVector& P,const FVector& Out,double Wide,float Force,int32 Count);
 // The wave that runs over the street from the foot of a fall.
 void Ring(AZeroRunner& G,const FVector& Foot,double Reach,float Force,int32 Count);
 // A slab lands.
 void Thud(AZeroRunner& G,const FVector& P,float Size,float Force);
 void Tick(AZeroRunner& G,float D);
 void Clear();
private:
 FPuff* Room(AZeroRunner& G);
 static double Radius(const FPuff& A);
 void Ration(AZeroRunner& G,const FVector& Lens,float Steps,float D);
};
