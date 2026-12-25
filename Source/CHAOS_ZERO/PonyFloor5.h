#pragma once

#include "Zero.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"

// Optional B15 card-only contact layer. The title uses its original groom
// and material response. The rigid skull receives no force from the pony.
namespace PonyFloor5
{
inline bool Requested()
{
 static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ZeroPonyFloor5"));
 return Enabled;
}

inline void Clear(USkeletalMeshComponent& Body)
{
 if(!Requested())return;
 constexpr float Data[8]={};
 Body.SetCustomPrimitiveDataFloatArray(0,TConstArrayView<float>(Data,8));
}

inline bool Install(USkeletalMeshComponent& Body)
{
 if(!Requested())return true;
 const int32 Slot=Body.GetMaterialIndex(TEXT("HairB1"));
 if(Slot==INDEX_NONE||!Body.GetMaterial(Slot)||
    Body.GetMaterial(Slot)->GetPathName()!=TEXT("/Game/Zero/PortraitFix5/M_U5_HairB1.M_U5_HairB1")||
    !Body.GetCustomPrimitiveData().Data.IsEmpty())return false;
 const TCHAR* Path=TEXT("/Game/Zero/PortraitFix5/M_PonyFloor5.M_PonyFloor5");
 auto* Surface=LoadObject<UMaterialInterface>(nullptr,Path);
 if(!Surface||Surface->GetPathName()!=Path)return false;
 Body.SetMaterial(Slot,Surface);
 if(Body.GetMaterial(Slot)!=Surface||
    Body.GetCustomPrimitiveDataIndexForVectorParameter(TEXT("PonySlide5"))!=0||
    Body.GetCustomPrimitiveDataIndexForVectorParameter(TEXT("PonyKnot5"))!=4)return false;
 Clear(Body);
 UE_LOG(LogTemp,Display,TEXT("PonyFloor5 slot %d %s"),Slot,Path);
 return true;
}

inline void Publish(AZeroRunner& Runner)
{
 if(!Requested())return;
 auto& Body=*Runner.NativeBody;
 const int32 I=Body.GetBoneIndex(TEXT("hood31"));
 if(I==INDEX_NONE||I>=Body.GetNumComponentSpaceTransforms()||!Body.GetSkeletalMeshAsset()){
  Clear(Body);
  UE_LOG(LogTemp,Error,TEXT("PonyFloor5 missing skull pose"));
  return;
 }
 const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(
     Body.GetSkeletalMeshAsset()->GetRefSkeleton(),I);
 const FTransform Head=Bind.Inverse()*Body.GetBoneTransform(I);
 const FVector Knot=Head.TransformPosition(FVector(-10.24,-.28,161.9));
 const double Floor=Runner.PavingZ(Knot);
 // The strands are swept slightly to the character's left. The head
 // determines that axis even when the body is facing the opposite way.
 const FVector Side=-Head.GetRotation().GetAxisY().GetSafeNormal2D();
 if(Knot.Z>Floor+28.||Side.SizeSquared2D()<.5){Clear(Body);return;}
 const float Data[8]={float(Side.X),float(Side.Y),float(Floor),0.f,
                      float(Knot.X),float(Knot.Y),float(Knot.Z),0.f};
 Body.SetCustomPrimitiveDataFloatArray(0,TConstArrayView<float>(Data,8));
}
}
