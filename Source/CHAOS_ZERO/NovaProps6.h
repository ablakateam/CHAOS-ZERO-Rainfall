#pragma once
#include "CoreMinimal.h"

class AZeroRunner;

namespace NovaProps6
{
// The old animation graph still solves its support-hand target in its own
// palm space. It must not consume a child transform from the rendered rig.
FTransform DriverMount(const AZeroRunner& Game,int32 Item);
bool Bind(AZeroRunner& Game);
bool Refit(AZeroRunner& Game,int32 Item);
#if UE_BUILD_DEVELOPMENT
void Measure(AZeroRunner& Game,const FTransform& Model,const FVector& Marker);
#endif
}
