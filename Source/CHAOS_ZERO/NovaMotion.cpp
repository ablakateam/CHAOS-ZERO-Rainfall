#include "Zero.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

USkinnedMeshComponent* AZeroRunner::PresentedBody() const
{
 if(NovaBody6)return NovaBody6.Get();
 if(NativeBody)return NativeBody.Get();
 return BodyPose.Get();
}

bool AZeroRunner::SetupNativeComparison()
{
#if UE_BUILD_DEVELOPMENT || UE_BUILD_SHIPPING
 if(!StartSource5())return false;
 auto* BindMesh=Cast<USkeletalMesh>(BodyPose->GetSkinnedAsset());
 if(!BindMesh||!Source5||!Source5->GetMesh())return false;
 // Six legacy items are authored in a different wrist basis. Keep only
 // their bind-space transforms. This scratch mesh has no animation graph,
 // never ticks, and is destroyed immediately after mounting in BeginNova6.
 NativeBody=NewObject<USkeletalMeshComponent>(this,TEXT("NovaBindSpace7"));
 NativeBody->SetupAttachment(GetRootComponent());
 NativeBody->SetRelativeScale3D(BodyPose->GetRelativeScale3D());
 NativeBody->SetVisibility(false);
 NativeBody->SetHiddenInGame(true);
 NativeBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 NativeBody->SetGenerateOverlapEvents(false);
 NativeBody->SetCanEverAffectNavigation(false);
 NativeBody->SetDisablePostProcessBlueprint(true);
 NativeBody->SetSkeletalMesh(BindMesh);
 NativeBody->RegisterComponent();
 NativeBody->SetComponentTickEnabled(false);
 BodyPose->SetVisibility(false);
 BodyPose->SetComponentTickEnabled(false);
 GetMesh()->SetComponentTickEnabled(false);
 return NativeBody->IsRegistered()&&!NativeBody->GetAnimInstance();
#else
 return true;
#endif
}
