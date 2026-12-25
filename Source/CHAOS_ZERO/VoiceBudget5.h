#pragma once
#include "CoreMinimal.h"

// H530 full district captures. One strike can request 15 contacts in
// one tick. Natural tails overlap up to 38 contacts and 54 debris waves.
// UE still owns voice arbitration and stops the quietest when full.
namespace RainfallAudio5
{
struct FLimit { const TCHAR* Name; int32 Count; };
inline constexpr FLimit Counts[] = {
 {TEXT("Footsteps"),4}, {TEXT("Foley"),8}, {TEXT("Contacts"),44}, {TEXT("Debris"),60},
 {TEXT("Destruction"),6}, {TEXT("Explosions"),4}, {TEXT("Electric"),8}, {TEXT("Water"),6},
 {TEXT("UI"),4}, {TEXT("Score"),8}
};
}
