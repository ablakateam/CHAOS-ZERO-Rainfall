#pragma once
// R9. The four companies of the owner as tenants of the district.
// 0 Ablaka, 1 EboxLab, 2 Salonity, 3 ForkTag. Art: Scripts/Brands9.py, Graffiti9.py, BrandMeshes9.py.
#include "CoreMinimal.h"

namespace Brands9
{
 // Shop identities 0, 1, 2 and 6 belong to the companies. The others stay as they were.
 inline FString Tenant(int N)
 {
  const int Brand=N==0?1:N==1?3:N==2?0:N==6?2:-1;
  return Brand<0?FString::Printf(TEXT("36%d"),N):FString::Printf(TEXT("9%d"),Brand);
 }
 // Pole pennant at this place, the same one on the pole and on the falling frame.
 inline FString Flag(const FVector& P)
 {
  const int I=FMath::RoundToInt((P.X+4700.)/1060.);
  return FString::Printf(TEXT("Flag9%d"),(I/2+(P.Y>0.?2:0)+8)%4);
 }
 // Prints whose first texel sits at the lower right of the engine plane.
 inline bool Print(const FString& Finish)
 {
  if(Finish.StartsWith(TEXT("Mem10"))||Finish.StartsWith(TEXT("Rod10")))return true; // Parody signs of the alleys.
  if(Finish.Len()<6||Finish[Finish.Len()-2]!='9')return false;
  return Finish.StartsWith(TEXT("Shop9"))||Finish.StartsWith(TEXT("Blade9"))||Finish.StartsWith(TEXT("Board9"))||
         Finish.StartsWith(TEXT("Drape9"))||Finish.StartsWith(TEXT("Long9"))||Finish.StartsWith(TEXT("Flag9"));
 }
}
