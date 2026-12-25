#include "NovaProps6.h"
#include "Zero.h"
#include "Aim8.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "NovaKit6.inl"

namespace NovaProps6
{
namespace
{
FName Hand(bool Left)
{
 return Left?FName(TEXT("hand_l")):FName(TEXT("hand_r"));
}

FTransform Rest(const FReferenceSkeleton& Skeleton,FName Name)
{
 return FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Skeleton.FindBoneIndex(Name));
}

// Inverse of the hand rotation correction in FGesture. Express each basis
// in its own wrist space. Axis lengths are needed only to locate the centre
// of the new palm, never to scale the object itself.
struct FPalm
{
 FQuat Basis;
 FVector Span,Scale;
 bool Read(const USkeletalMeshComponent& Mesh,bool Left,bool Target)
 {
  const auto& Ref=Mesh.GetSkeletalMeshAsset()->GetRefSkeleton();
  const FName Wrist=Target?Hand(Left):FName(Left?TEXT("palm_l"):TEXT("palm_r"));
  const FName Mid=Target?(Left?TEXT("middle_01_l"):TEXT("middle_01_r")):(Left?TEXT("middle_base_l"):TEXT("middle_base_r"));
  const FName Index=Target?(Left?TEXT("index_01_l"):TEXT("index_01_r")):(Left?TEXT("index_base_l"):TEXT("index_base_r"));
  const FName Pinky=Target?(Left?TEXT("pinky_01_l"):TEXT("pinky_01_r")):(Left?TEXT("little_base_l"):TEXT("little_base_r"));
  for(const FName Name:{Wrist,Mid,Index,Pinky})if(Ref.FindBoneIndex(Name)==INDEX_NONE)return false;
  const auto Origin=Rest(Ref,Wrist);
  const FVector Along=Rest(Ref,Mid).GetLocation()-Origin.GetLocation();
  const FVector Across=Rest(Ref,Index).GetLocation()-Rest(Ref,Pinky).GetLocation();
  const FVector Cross=FVector::CrossProduct(Along.GetSafeNormal(),Across);
  if(Along.IsNearlyZero()||Cross.IsNearlyZero())return false;
  Basis=(Origin.GetRotation().Inverse()*FRotationMatrix::MakeFromXZ(Along,Across).ToQuat()).GetNormalized();
  Span=FVector(Along.Size(),FMath::Sqrt(Along.Size()*Cross.Size()),Cross.Size());
  Scale=Origin.GetScale3D()*Mesh.GetComponentScale();
  return !Basis.ContainsNaN()&&!Span.ContainsNaN()&&!Scale.ContainsNaN()&&Scale.GetMin()>KINDA_SMALL_NUMBER;
 }
};

// Wrist-space centres from the visible Fit01 glove and the six render
// meshes. Offsets are applied once, both on initial equip and view swap.
// The independent contact replay still samples triangle intersections.
FVector PalmAdjustment6(int32 Slot,bool First)
{
 switch(Slot){
 // Fit01 / Native7. Move the stone 0.153 mm in wrist space towards the
 // middle pad. Keep the six original witnesses and the index clearance.
 case 3:return FVector(1.5867,.4374,-.4116);
 case 4:return First?FVector(.905,-1.616,.197):FVector(.746,-1.029,-.275);
 case 5:return FVector(-1.651,.738,.172);
 // Native7 Fit01. Constant offsets in wrist cm preserve the hand-off
 // through the ring finger (Orbit) and thumb pad (Pulse) opening.
 case 6:return FVector(.357,.048,1.079);
 case 17:return FVector(-.02,.570,.015);
 case 18:return FVector(.014,.449,.887);
 default:return FVector::ZeroVector;
 }
}
void AdjustPivot6(FTransform& Pose,int32 Slot,bool First)
{
 if(Slot==5){
  const auto Turn=FQuat::MakeFromRotationVector(FVector(1.84,3.21,-1.92)*(UE_PI/180.));
  Pose.SetRotation((Turn*Pose.GetRotation()).GetNormalized());
 }
 if(Slot==6){
  // Rotate about the existing pivot. Keep the release origin unchanged.
  const auto Turn=FQuat::MakeFromRotationVector(FVector(1.7,7.5,0.)*(UE_PI/180.));
  Pose.SetRotation((Turn*Pose.GetRotation()).GetNormalized());
 }
 Pose.AddToTranslation(PalmAdjustment6(Slot,First));
}
struct FMount
{
 FVector SourceGrip,TargetGrip,SourceScale,TargetScale;
 FQuat Rotation;

 bool Read(const AZeroRunner& Game,bool Left)
 {
  FPalm From,To;
  if(!From.Read(*Game.NativeBody,Left,false)||!To.Read(*Game.NovaBody6,Left,true))return false;
  const auto& Ref=Game.NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton();
  const FName Grip=Left?TEXT("grip_l"):TEXT("grip_r");
  const FName Palm=Left?TEXT("palm_l"):TEXT("palm_r");
  if(Ref.FindBoneIndex(Grip)==INDEX_NONE)return false;
  SourceGrip=Rest(Ref,Grip).GetRelativeTransform(Rest(Ref,Palm)).GetLocation();
  const FVector Unit=From.Basis.UnrotateVector(SourceGrip*Rest(Ref,Palm).GetScale3D())/From.Span;
  TargetGrip=To.Basis.RotateVector(Unit*To.Span)*Game.NovaBody6->GetComponentScale()/To.Scale;
  Rotation=(To.Basis*From.Basis.Inverse()).GetNormalized();
  SourceScale=From.Scale;
  TargetScale=To.Scale;
  return !TargetGrip.ContainsNaN()&&!Rotation.ContainsNaN();
 }

 FTransform Convert(const FTransform& Legacy) const
 {
  const FVector Offset=(Legacy.GetLocation()-SourceGrip)*SourceScale;
  return FTransform((Rotation*Legacy.GetRotation()).GetNormalized(),
                    TargetGrip+Rotation.RotateVector(Offset)/TargetScale,
                    Legacy.GetScale3D()*SourceScale/TargetScale);
 }
};
}

bool Refit(AZeroRunner& Game,int32 Item)
{
 if(!Game.NativeBody||!Game.NovaBody6||Item<0||Item>3||!Game.Wear.IsValidIndex(Item+3))return false;
 auto* Piece=Game.Wear[Item+3].Get();
 auto* Root=Piece?Piece->GetRootComponent():nullptr;
 const bool Left=Item==1||Item==2;
 if(!Root||Root->GetAttachParent()!=Game.NovaBody6.Get()||Root->GetAttachSocketName()!=Hand(Left)||
    !Game.GripReady7)return false;
 // Start from the canonical camera-specific placement on every switch.
 // CourierView already applies the common first-person projection layer.
 auto Pose=Game.GripBase7[Game.ArmsRaised44?1:0][Item];
 AdjustPivot6(Pose,Item+3,Game.ArmsRaised44);
 if(Pose.ContainsNaN())return false;
 Root->SetRelativeTransform(Pose);
 return true;
}

bool Bind(AZeroRunner& Game)
{
 auto* Body=Game.NovaBody6.Get();
 auto* Driver=Game.NativeBody.Get();
 if(!Body||!Driver||!Body->GetSkeletalMeshAsset()||!Driver->GetSkeletalMeshAsset()||Game.Wear.Num()!=20)return false;
 if(!ApplyKit6(Game))return false;
 FMount Maps[2];
 if(!Maps[0].Read(Game,false)||!Maps[1].Read(Game,true))return false;
 for(int32 View=0;View!=2;++View){
  TGuardValue<bool> ViewScope(Game.ArmsRaised44,View==1);
  for(int32 Item=0;Item!=4;++Item){
   const auto& Map=Maps[(Item==1||Item==2)?1:0];
   Game.GripBase7[View][Item]=Map.Convert(DriverMount(Game,Item));
   Game.GripSite7[Item]=Map.TargetGrip;
   if(Game.GripBase7[View][Item].ContainsNaN())return false;
  }
 }
 Game.GripReady7=true;
 const auto& Ref=Driver->GetSkeletalMeshAsset()->GetRefSkeleton();
 const auto Grip=Rest(Ref,TEXT("grip_r")).GetRelativeTransform(Rest(Ref,TEXT("palm_r")));
 for(int32 Slot:{3,4,5,6,17,18}){
  auto* Piece=Game.Wear[Slot].Get();
  auto* Root=Piece?Piece->GetRootComponent():nullptr;
  if(!Root||Root->GetAttachParent()!=Driver)return false;
  const bool Left=Slot==4||Slot==5;
  const FName Socket=Hand(Left);
  // Secondary pieces were on the child grip bone, not directly on the
  // wrist. Resolve that rigid transform before detaching the legacy rig.
  const auto Legacy=Slot>=17?Root->GetRelativeTransform()*Grip:DriverMount(Game,Slot-3);
  auto Pose=Maps[Left?1:0].Convert(Legacy);
  AdjustPivot6(Pose,Slot,Game.ArmsRaised44);
  // The arrow and the pellet belong to the fingers of the draw hand.
  if(Slot>=17)Pose=Aim8::Carry(Slot,Pose.GetScale3D(),1.);
  if(Pose.ContainsNaN()||!Piece->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket))return false;
  Root->SetRelativeTransform(Pose);
  // The legacy driver was hidden recursively. The per-actor visibility
  // switches in Pose and Step still own stow, hand-off and return timing.
  Root->SetVisibility(true,true);
  Root->SetHiddenInGame(false,true);
 }
 if(!Game.BindNock7())return false;
 Body->RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(&Game,&AZeroRunner::PublishHands44));
 UE_LOG(LogTemp,Display,TEXT("Nova6 mounted six game props on %s"),*Body->GetSkeletalMeshAsset()->GetName());
 return true;
}

#if UE_BUILD_DEVELOPMENT
void Measure(AZeroRunner& Game,const FTransform& Model,const FVector& Marker)
{
 auto* Body=Game.NovaBody6.Get();
 const int32 Slot=Game.Item44;
 const bool Left=Slot==1||Slot==2;
 if(!Body||!Game.GripReady7||Slot<0||Slot>3)return;
 const FTransform MountBase=Game.GripBase7[Game.ArmsRaised44?1:0][Slot];
 FTransform Adjusted=MountBase;
 AdjustPivot6(Adjusted,Slot+3,Game.ArmsRaised44);
 const FVector Local=Adjusted.TransformPosition(MountBase.InverseTransformPosition(Game.GripSite7[Slot]));
 const FVector Grip=Body->GetSocketTransform(Hand(Left)).TransformPosition(Local);
 Game.GripGap[Slot]=FMath::Max(Game.GripGap[Slot],FVector::Dist(Grip,Marker));
 ++Game.GripSamples[Slot];
 const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
 const auto Point=[&](FName Name){return Body->GetBoneLocation(Name);};
 const auto Angle=[](FVector A,FVector B){
  return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(A.GetSafeNormal().Dot(B.GetSafeNormal()),-1.,1.)));
 };
 for(int32 Side=0;Side<2;++Side){
  const FName Wrist=Hand(!Side),Mid=Side?TEXT("middle_01_r"):TEXT("middle_01_l");
  const FName Elbow=Side?TEXT("lowerarm_r"):TEXT("lowerarm_l"),Arm=Side?TEXT("upperarm_r"):TEXT("upperarm_l");
  const FName Tip=Side?TEXT("middle_03_r"):TEXT("middle_03_l");
  if(Ref.FindBoneIndex(Tip)==INDEX_NONE)continue;
  const auto Offset=Rest(Ref,Tip).GetRelativeTransform(Rest(Ref,Wrist)).GetLocation();
  const auto Palm=Body->GetSocketTransform(Wrist);
  Game.FingerTravel[Side]=FMath::Max(Game.FingerTravel[Side],FVector::Dist(Palm.TransformPosition(Offset),Point(Tip)));
  const auto Forearm=Point(Wrist)-Point(Elbow);
  Game.PeakWrist=FMath::Max(Game.PeakWrist,Angle(Forearm,Point(Mid)-Point(Wrist)));
  Game.PeakFlex=FMath::Max(Game.PeakFlex,Angle(Point(Elbow)-Point(Arm),Forearm));
  Game.PublishGap=FMath::Max(Game.PublishGap,FVector::Dist(Point(Wrist),Palm.GetLocation()));
  ++Game.PublishSamples;
 }
 if(Slot==0&&Game.Charging&&Game.Power>.84f){
  // QA ellipsoid proxy only. Finger-pad centres are extrapolated from
  // the distal joint's local axis. Actual surface checks need skinned data.
  for(const TCHAR* Digit:{TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky"),TEXT("thumb")}){
   const FName Middle(*(FString(Digit)+TEXT("_02_r"))),Tip(*(FString(Digit)+TEXT("_03_r")));
   if(Ref.FindBoneIndex(Middle)==INDEX_NONE||Ref.FindBoneIndex(Tip)==INDEX_NONE)continue;
   const auto Offset=Rest(Ref,Middle).GetRelativeTransform(Rest(Ref,Tip)).GetLocation()*-.5;
   const auto Pad=Body->GetSocketTransform(Tip).TransformPosition(Offset);
   const auto Ray=Model.InverseTransformPositionNoScale(Pad);
   const double Radius=(Ray/FVector(5.4,4.85,4.65)).Size();
   Game.PeakPadGap=FMath::Max(Game.PeakPadGap,Ray.Size()*FMath::Abs(1.-1./FMath::Max(.001,Radius)));
   ++Game.PadCount;
  }
  // Retain the independent regression proxy above. Check the visible LOD0
  // fingertip and glove render samples too. Each bind-local influence is
  // transformed by its own current bone, including the thumb glove seam.
  // The paired coordinates lie on the actual Kit01 triangles before scale.
  // Distances to fixed witnesses are conservative upper bounds. Only the
  // all-surface GripContact6 replay can rule out other crossings.
  if(Game.Test){
   const auto* Item6=Game.Wear[3].Get();
   const auto* Held6=Item6?Cast<UStaticMeshComponent>(Item6->GetRootComponent()):nullptr;
   const auto* Glove6=Game.NovaOutfit6.Get();
   bool Valid6=Body->GetPredictedLODLevel()==0&&Glove6&&Glove6->GetPredictedLODLevel()==0&&
    Glove6->GetSkeletalMeshAsset()&&Glove6->GetSkeletalMeshAsset()->GetName()==TEXT("SK_NovaOutfit6")&&
    Body->GetSkeletalMeshAsset()->GetName()==TEXT("SKM_Nova7")&&
    Held6&&Held6->GetStaticMesh()&&Held6->GetStaticMesh()->GetName()==TEXT("SM_N6_Rock03");
   double Span6=0.,Side6=TNumericLimits<double>::Max();
   int32 Count6=0;
   const auto Joint6=[&](FName Name6,const FVector& Local6){
    const int32 Bone6=Body->GetBoneIndex(Name6);
    if(Bone6<0||!Body->GetComponentSpaceTransforms().IsValidIndex(Bone6)){
     Valid6=false;
     return FVector::ZeroVector;
    }
    return Body->GetBoneTransform(Bone6).TransformPosition(Local6);
   };
   const auto Pad6=[&](const FVector& P6,const FVector& Rock6,const FVector& Out6){
    const auto Separation6=Model.InverseTransformPositionNoScale(P6)-Model.GetScale3D()*Rock6;
    Valid6&=!Separation6.ContainsNaN();
    Span6=FMath::Max(Span6,Separation6.Size()*10.);
    Side6=FMath::Min(Side6,FVector::DotProduct(Separation6,Out6)*10.);
    ++Count6;
   };
   // body vertex 7353, rock triangle 3044
   Pad6(Joint6(TEXT("index_03_r"),FVector(-1.8501669730,0.2217319968,-0.4613465058))*1.0000000000,
        FVector(4.7422168741,2.1867269876,2.1561829331),FVector(0.8291953890,0.0529797973,0.5564424031));
   // body vertex 8861, rock triangle 19311
   Pad6(Joint6(TEXT("middle_03_bulge_r"),FVector(-1.2621896463,-0.1513220890,0.3329117864))*0.7176470543+
        Joint6(TEXT("middle_03_r"),FVector(-2.0360971156,0.2575596380,-0.2066276649))*0.2823529457,
        FVector(5.1946509958,2.9314095238,-0.4425799490),FVector(0.9632114548,0.1456195982,0.2258730308));
   // body vertex 17919, rock triangle 6304
   Pad6(Joint6(TEXT("ring_03_r"),FVector(-1.8808298463,-0.1313049605,0.2865392705))*1.0000000000,
        FVector(3.9278514655,3.7701283710,-2.4237347567),FVector(0.2505174645,0.9501782605,-0.1854784983));
   // body vertex 18665, rock triangle 6979
   Pad6(Joint6(TEXT("pinky_03_r"),FVector(-2.1043309063,-0.2388308237,0.2997793908))*1.0000000000,
        FVector(0.3066899249,4.9001830952,-1.5265418975),FVector(0.2309777331,0.9474267572,-0.2214313132));
   // body vertex 19843, rock triangle 4568
   Pad6(Joint6(TEXT("thumb_03_r"),FVector(-2.4716747047,0.4767067410,-0.5341510200))*1.0000000000,
        FVector(2.0498214125,0.6007234038,3.7880237750),FVector(0.3755368169,0.0171330290,0.9266491021));
   // glove vertex 103604, rock triangle 1205
   Pad6(Joint6(TEXT("thumb_01_r"),FVector(-1.8337161206,2.0174561000,0.5724405566))*0.8745097984+
        Joint6(TEXT("middle_metacarpal_r"),FVector(-0.8746965437,3.0680343476,1.4980292933))*0.1254902016,
        FVector(-2.0470229840,3.5881550586,4.6959228656),FVector(-0.4037469726,0.6979497748,0.5914849905));
   const bool Pass6=Valid6&&Count6==6&&Span6<=.5&&Side6>=0.;
   // Per-exposure telemetry is aggregated into one gameplay assertion.
   Game.Report+=FString::Printf(TEXT("Contact6 %s Nova6 visible stone witnesses at engine %llu, valid %d, count %d, max %.5f mm, min outward %.5f mm\n"),
     Pass6?TEXT("valid"):TEXT("invalid"),(unsigned long long)GFrameCounter,int(Valid6),Count6,Span6,Side6);
  }
 }
}
#endif
}
