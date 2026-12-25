#pragma once
#include "CoreMinimal.h"

class AZeroRunner;
struct FMinimalViewInfo;

namespace NovaFinale7
{
FVector FaceCenter(const AZeroRunner& Game);
void KeepHeadInShot(const AZeroRunner& Game,FMinimalViewInfo& View);
void HairGround(AZeroRunner& Game,bool Enable);
}
