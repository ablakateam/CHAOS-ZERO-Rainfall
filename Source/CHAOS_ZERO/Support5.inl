// WO5-2. Sample local montage keys at the gameplay clock. The IK node
// evaluates after the two slots, relative to this frame's upper arm.
// No actor motion, previous-frame transforms or changes to hand-off timing.
#include "TwoBoneIK.h"
#include "NovaProps6.h"
namespace Support5
{
struct FContactTrack
{
 FVector Ready,Hold;       // contact marker in mounted prop axes, visual cm
 FVector ReadyPole,HoldPole,ExitPole; // elbow guide in chest31 space
};

// Calibrated from H506 lens38 and native41 at frames 190, 218, 231,
// 340, 369 and 380. Express the eye targets in model coordinates. Both
// hands therefore travel with the same carrier through camera changes.
static const FContactTrack Tracks[]={
 {{11,-11,2},{26,-20,13.5},{23.48,-7.22,16.85},{16.70,-14.22,34.52},{23.73,-14.83,19.04}},
 {{-16,14,-6},{-35,20,4},{23.48,-7.22,16.85},{16.70,-14.22,34.52},{23.73,-14.83,19.04}},
 {{1,-18,8},{2,-20,11.4},{12.89,-32.31,11.14},{17.27,-28.28,10.99},{17.27,-28.28,10.99}},
 {{-11,24,0},{-14.2,26.5,1.8},{14.37,-31.11,10.94},{18.68,-26.45,10.89},{18.68,-26.45,10.89}}
};

// The stock node preserves the authored wrist relative to its forearm.
// Consequently the palm marker rotates while the solver moves the elbow.
// Iterate the marker offset in the local montage, then drive the stock
// graph node in upper-arm space. The two slots still own spine and root.
static bool Goals(const UAnimSequence& Clip,double Time,FVector Marker,FVector Pole,
                  FVector& WristGoal,FVector& PoleGoal)
{
 const auto* Skeleton=Clip.GetSkeleton();
 if(!Skeleton)return false;
 const auto& Ref=Skeleton->GetReferenceSkeleton();
 const int32 Grip=Ref.FindBoneIndex(TEXT("grip_r"));
 if(Grip==INDEX_NONE)return false;
 const FAnimExtractContext Context(Time);
 auto Sample=[&](FName Bone,FTransform& Local){
  const int32 Index=Ref.FindBoneIndex(Bone);
  if(Index==INDEX_NONE)return false;
  Local=Ref.GetRefBonePose()[Index];
  Clip.GetBoneTransform(Local,FSkeletonPoseBoneIndex(Index),Context,false);
  return !Local.ContainsNaN();
 };
 FTransform L0,L1,L2,R0,R1,R2;
 if(!Sample(TEXT("arm_l"),L0)||!Sample(TEXT("elbow_l"),L1)||!Sample(TEXT("palm_l"),L2)||
    !Sample(TEXT("arm_r"),R0)||!Sample(TEXT("elbow_r"),R1)||!Sample(TEXT("palm_r"),R2))return false;
 const FVector Desired=(L2*L1*L0).TransformPosition(Marker);
 const FVector Pad=Ref.GetRefBonePose()[Grip].GetLocation();
 const FTransform Forearm=R1*R0,Palm=R2*Forearm;
 const double Reach=R1.GetLocation().Size()+R2.GetLocation().Size();
 if(Reach<1.)return false;
 const FVector Shoulder=R0.GetLocation();
 FVector Offset=Palm.TransformVector(Pad),Goal=Palm.GetLocation();
 for(int32 Pass=0;Pass<8;++Pass){
  // Define a reachable annulus about the joint itself. Keep a bend at
  // extension and a free corridor about the shoulder on short gestures.
  const FVector Ray=Desired-Offset-Shoulder;
  if(Ray.IsNearlyZero())return false;
  Goal=Shoulder+Ray.GetClampedToSize(Reach*.36,Reach*.98);
  FTransform Upper=R0,Lower=Forearm,End=Palm;
  AnimationCore::SolveTwoBoneIK(Upper,Lower,End,Pole,Goal,false,1.,1.);
  const FVector Next=(R2*Lower).TransformVector(Pad);
  if((Next-Offset).SizeSquared()<1.e-7)break;
  Offset=FMath::Lerp(Offset,Next,.70);
 }
 WristGoal=R0.InverseTransformPosition(Goal);
 PoleGoal=R0.InverseTransformPosition(Pole);
 return !WristGoal.ContainsNaN()&&!PoleGoal.ContainsNaN();
}

// A local reference blend affects only finger rotations, after FullBody44
// too. Use actual actor visibility. A visible grip must retain every key.
static void Relax(UNovaPlay& Anim,const AZeroRunner& G)
{
 Anim.OpenLeading5=Anim.OpenFollowing5=0.f;
 const int32 Slot=G.Item44;
 if(!G.Source5||Slot<1||Slot>3)return;
 const int32 Child=Slot==3?6:16+Slot;
 if(!G.Wear.IsValidIndex(Child)||!G.Wear[Child].IsValid()||!G.Wear[Child]->IsHidden())return;
 // On the first free frame HandOff44 can still be true. Stagger the
 // thumb/index and the other fingers, then settle into a softer curl.
 const bool Recent=G.GestureTool==Slot&&G.TotalShots>0&&!G.Charging;
 const float Age=Recent?FMath::Max(0.f,G.GestureAge-G.GestureLength):1.f;
 const float Ease=FMath::SmoothStep(.16f,.53f,Age);
 Anim.OpenLeading5=FMath::SmoothStep(-.019f,.060f,Age)*FMath::Lerp(.87f,.61f,Ease);
 Anim.OpenFollowing5=FMath::SmoothStep(-.006f,.087f,Age)*FMath::Lerp(.72f,.43f,Ease);
}

static void Update(UNovaPlay& Anim,const AZeroRunner& G,const UAnimSequence* Clip,int32 Active,float Delta)
{
 Relax(Anim,G);
 const int32 Slot=G.Item44;
 if(!G.Source5||!G.NativeBody||!Clip||(Slot!=1&&Slot!=2)||Active!=Slot+(G.ArmsRaised44?4:0)||
    !G.Wear.IsValidIndex(16+Slot)){
  Anim.SupportWeight5=0.f;
  return;
 }
 const auto* Primary=G.Wear[3+Slot].Get();
 const auto* Secondary=G.Wear[16+Slot].Get();
 const auto* Mount=Primary?Primary->GetRootComponent():nullptr;
 const auto* Carrier=G.NovaBody6?G.NovaBody6.Get():G.NativeBody.Get();
 if(!Mount||!Secondary||Primary->IsHidden()||Mount->GetAttachParent()!=Carrier||
    Carrier->GetSocketBoneName(Mount->GetAttachSocketName())!=(G.NovaBody6?TEXT("hand_l"):TEXT("palm_l"))){
  Anim.SupportWeight5=0.f;
  return;
 }
 // Step can hide the secondary while the pending pose is still true.
 // Only a visible contact locks the arm. Keep the last local goal for
 // a short fade into the authored follow-through, then restore arm swing.
 if(Secondary->IsHidden()||(!G.Charging&&!G.HandOff44)){
  Anim.SupportWeight5=FMath::Max(0.f,Anim.SupportWeight5-Delta*12.f);
  return;
 }
 const double Time=FMath::Clamp(double(G.PoseTime44),0.,.3);
 const auto& Keys=Tracks[Slot-1+(G.ArmsRaised44?2:0)];
 const double U=FMath::Clamp(Time*10.-1.,0.,1.);
 const double V=FMath::Clamp(Time*10.-2.,0.,1.);
 const FVector Contact=FMath::Lerp(Keys.Ready,Keys.Hold,U);
 // Reconstruct the source-local target for Nova6. Reading the posed hand
 // here would feed the output of this graph back into its own next tick.
 const FTransform Model=G.NovaBody6?NovaProps6::DriverMount(G,Slot):
  Mount->GetRelativeTransform()*G.NativeBody->GetSocketTransform(Mount->GetAttachSocketName(),RTS_ParentBoneSpace);
 const FVector Marker=Model.TransformPositionNoScale(Contact/G.NativeBody->GetComponentScale());
 const FVector Pole=FMath::Lerp(FMath::Lerp(Keys.ReadyPole,Keys.HoldPole,U),Keys.ExitPole,V);
 if(!Goals(*Clip,Time,Marker,Pole,Anim.SupportWrist5,Anim.SupportPole5)){
  Anim.SupportWeight5=0.f;
  return;
 }
 Anim.NovaCarryWeight5=0.f;
 Anim.SupportWeight5=1.f;
}
}
