#include "EchoSkin11.h"

UEchoSkin11::UEchoSkin11(const FObjectInitializer& Init):Super(Init)
{
 PrimaryComponentTick.bCanEverTick=false;
 bTickInEditor=false;
}
void UEchoSkin11::Take(const TArray<FTransform>& Joints11)
{
 if(Joints11.Num()!=GetNumComponentSpaceTransforms())return;
 Kept=Joints11;
 Lay();
}
void UEchoSkin11::Lay()
{
 auto& Into=GetEditableComponentSpaceTransforms();
 if(Into.Num()!=Kept.Num())return;
 Into=Kept;
 bNeedToFlipSpaceBaseBuffers=true;
 FlipEditableSpaceBases();
 bHasValidBoneTransform=true;
 InvalidateCachedBounds();
 UpdateBounds();
 MarkRenderTransformDirty();
 MarkRenderDynamicDataDirty();
 for(auto& Cloth:Clothes)if(IsValid(Cloth))Cloth->UpdateFollowerComponent();
}
void UEchoSkin11::RefreshBoneTransforms(FActorComponentTickFunction* TickFunction)
{
 // The engine asks for this on registration and on a change of detail. The pose stays the taken one.
 if(Kept.Num()&&Kept.Num()==GetNumComponentSpaceTransforms())Lay();
 else Super::RefreshBoneTransforms(TickFunction);
}
