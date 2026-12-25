#pragma once
#include "CoreMinimal.h"

// Fixed, sparse original exposures. A/B uses the same simulation clock, lens
// and indices. Brackets allow a physical contact to be inspected on both sides.
namespace CZLook5
{
struct FShot
{
 const TCHAR* Name;
 int32 Begin;
 float HFov;
 int32 Samples[5];
};
inline constexpr int32 End=800;
inline constexpr FShot Shots[]={
 {TEXT("guard"),     0,62.f,{ 56, 58, 60, 62, 63}},
 {TEXT("contact"),  64,58.f,{ 68, 81, 88, 91, 94}},
 {TEXT("hold"),    114,47.f,{144,157,171,192,219}},
 {TEXT("street"),  240,58.f,{287,295,302,310,317}},
 {TEXT("portrait"),320,42.f,{344,350,358,364,370}},
 {TEXT("run"),     380,64.f,{400,403,406,409,412}},
 {TEXT("panel"),   440,58.f,{483,491,495,498,500}},
 {TEXT("blast"),   501,58.f,{502,504,508,512,516}},
 {TEXT("collapse"),560,69.f,{663,667,670,675,682}},
 {TEXT("debris"),  686,70.f,{694,701,708,714,720}},
};
inline constexpr int32 Expected=UE_ARRAY_COUNT(Shots)*UE_ARRAY_COUNT(Shots[0].Samples);
inline const FShot& At(int32 Index)
{
 for(int32 I=UE_ARRAY_COUNT(Shots)-1;I>0;--I)
  if(Index>=Shots[I].Begin)return Shots[I];
 return Shots[0];
}
inline bool Expose(int32 Index)
{
 for(const int32 I:At(Index).Samples)if(Index==I)return true;
 return false;
}
}
