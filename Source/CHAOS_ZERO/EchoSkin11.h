#pragma once
#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "EchoSkin11.generated.h"

// R11. The body of a shadow. It never animates: it shows exactly the joints it is given, and
// everything it wears follows it.
UCLASS(Transient)
class UEchoSkin11 : public UPoseableMeshComponent
{
 GENERATED_BODY()
public:
 UEchoSkin11(const FObjectInitializer& Init);
 // Joints in the space of the component, one for each bone of the mesh.
 void Take(const TArray<FTransform>& Joints11);
 virtual void RefreshBoneTransforms(FActorComponentTickFunction* TickFunction=nullptr) override;
 UPROPERTY(Transient) TArray<TObjectPtr<USkinnedMeshComponent>> Clothes;
private:
 void Lay();
 TArray<FTransform> Kept;
};
