#pragma once
#include "CoreMinimal.h"

class AZeroRunner;
class UInstancedStaticMeshComponent;

// R11. The smoke of a fallen front. The bursts of Janga5 are over in four seconds. What they
// leave behind hangs over the street for half a minute, climbs, leans with the wind and comes
// apart in holes. One batch of cards, one draw.
struct FPall11
{
 struct FPuff
 {
  FVector P=FVector::ZeroVector,V=FVector::ZeroVector;
  float Age=0.f,Life=30.f,Size=800.f,Lean=0.f,Spin=0.f,Pick=0.f,Dense=.5f,Rush=1.f;
  double Climb=60.;
 };
 TArray<FPuff> Puffs;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Cloud;
 FRandomStream Dice{1107};
 int32 Released=0,Peak=0;
 float Longest=0.f;
 double WorstMs=0.;

 static int32 Limit(const AZeroRunner& G);
 void Emit(AZeroRunner& G,const FVector& P,const FVector& Out,float Size,int32 Count);
 void Tick(AZeroRunner& G,float D);
 void Clear();
};
