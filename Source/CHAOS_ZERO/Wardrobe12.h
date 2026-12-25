#pragma once
#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Wardrobe12.generated.h"

// R12. The clothes of AXIOM take their joints from the body. From 16 metres on the body drops its
// fingers, the gloves do not: they went on hanging from wherever the fingers were last, as long
// black ribbons. This tells the body which joints its clothes still need at each level.
UCLASS(Transient)
class UWardrobe12 : public USkeletalMeshComponent
{
 GENERATED_BODY()
public:
 virtual void GetAdditionalRequiredBonesForLeader(int32 LODIndex,TArray<FBoneIndexType>& InOutRequiredBones) const override;
};

// R12. What the clothes cover is not drawn: skin came through the back of the coat when a body lay
// bent, and shreds of the coat through the insert of the collar. Scripts/Cover12.py makes the
// materials. Leather is the coat's own material, another one on it stays.
namespace Wardrobe12
{
 bool Cover(const TCHAR* Who,USkeletalMeshComponent* Body,USkeletalMeshComponent* Head,USkeletalMeshComponent* Coat,const TCHAR* Leather);
}
