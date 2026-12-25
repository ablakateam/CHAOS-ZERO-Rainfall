#pragma once
#include "CoreMinimal.h"

// Background music of R10. One loop serves both the menu and the street, so a
// match keeps the mood picked for it. The opening ident keeps its own sound.
struct FTrack10
{
 const TCHAR* Family;
 const TCHAR* Title;
 double Seconds;                 // Exact loop length. The film cuts follow it.
 TConstArrayView<uint8> Marks;   // Tenth of the strongest rise in each second.
};

namespace Music10
{
inline const TCHAR* const Opening=TEXT("Echo_Loop");
TConstArrayView<FTrack10> All();
const FTrack10* Find(const FString& Family);
}
