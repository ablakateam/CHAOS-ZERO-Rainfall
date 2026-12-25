#include "Zero.h"
#include "NovaProps6.h"
#include "Aim8.h"
#include "NovaPost7.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace NovaHands
{
static const FName Socket[]={"Grip_Stone","Grip_Bow","Grip_Sling","Grip_Boomerang"};
static const FVector Pivot[]={{0,0,0},{-7.45,0,0},{0,0,-11.6},{.57,-19.6,0}};
// Rigid translations in the prop's unscaled axes, from the offline mesh
// comparison. A vertex touching the glove is only a lower bound on grip QA.
static const FVector Fit[2][4]={
 {{1.0254738,-5.8395310,-1.8138363},{1.9160876,-5.2315128,4.0710909},{-1.8453057,5.4769407,3.0261374},{3.7435942,7.7005314,4.2155691}},
 {{1.0254738,-5.8395310,-1.8138363},{2.3318216,-4.2181953,3.3880280},{1.9104031,3.9003462,-1.5860645},{3.7435942,7.7005314,4.2155691}}};
static const FVector RotVecDeg[2][4]={
 {{-3.5704878,-1.9331610,-0.1668573},{7.4739272,8.1696808,-7.9751901},{-15.9993655,1.5441850,2.3393896},{14.9474417,0.9479258,-15.4351507}},
 {{-3.5704878,-1.9331610,-0.1668573},{10.9710892,9.6774682,-8.8948285},{5.1095179,0.8171543,-1.4549551},{14.9474417,0.9479258,-15.4351507}}};
static const FVector Fit2[2]={{36.5986247,-6.7526007,-1.8269767},{0.7332430,-6.1452010,-1.1755937}};
static const FVector Rot2[2]={{16.0000000,-4.3291710,-9.3041870},{-2.7393092,6.4525743,-7.4965087}};
static FTransform PalmFrame(const USkeletalMeshComponent& Mesh,bool Left)
{
 const auto& Ref=Mesh.GetSkeletalMeshAsset()->GetRefSkeleton();
 const auto Bind=[&](FName Name){
  return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name));
 };
 const auto Palm=Bind(Left?"palm_l":"palm_r");
 const auto Grip=Bind(Left?"grip_l":"grip_r");
 const auto Index=Bind(Left?"index_base_l":"index_base_r");
 const auto Pinky=Bind(Left?"little_base_l":"little_base_r");
 const auto Forward=Grip.GetLocation()-Palm.GetLocation();
 const auto Up=Index.GetLocation()-Pinky.GetLocation();
 return FTransform(FRotationMatrix::MakeFromXZ(Forward,Up).ToQuat(),Grip.GetLocation()).GetRelativeTransform(Palm);
}
}

double AZeroRunner::ItemScale44(int32 Index) const
{
 // Keep the small two-handed prop on its normal whole-hand scale.
 // The first-person projection handles framing, independently of grip.
 if(NovaBody6&&Index==2)return 1.;
 return ArmsRaised44?(Index==1?.72:Index==2?.41:1.):1.;
}

FTransform NovaProps6::DriverMount(const AZeroRunner& Game,int32 Index)
{
 const double Size=Game.ItemScale44(Index);
 const auto Mount=NovaHands::PalmFrame(*Game.NativeBody,Index==1||Index==2);
 const auto Model=Index==1?FRotator(0,180,0):Index==3?FRotator(0,0,-75):FRotator::ZeroRotator;
 const bool FirstFit=Game.ArmsRaised44&&!(Game.NovaBody6&&Index==2);
 const FVector Delta=NovaHands::RotVecDeg[FirstFit?1:0][Index]*(PI/180.);
 const auto Rot=(Mount.GetRotation()*Model.Quaternion()*FQuat::MakeFromRotationVector(Delta)).GetNormalized();
 const auto Scale=Game.NativeBody->GetComponentScale();
 const auto Position=Mount.GetLocation()+Rot.RotateVector(NovaHands::Fit[FirstFit?1:0][Index]-NovaHands::Pivot[Index]*Size)/Scale;
 return FTransform(Rot,Position,Game.HoldScale43[Index]*Size/Scale);
}

void AZeroRunner::FitItem44(int32 Index)
{
 if(NovaBody6){
  if(!NovaProps6::Refit(*this,Index))UE_LOG(LogTemp,Error,TEXT("Nova6 could not refit item %d"),Index);
  return;
 }
 auto* Part44=Wear[3+Index]->GetRootComponent();
 const auto Mount=NovaProps6::DriverMount(*this,Index);
 Part44->SetRelativeLocationAndRotation(Mount.GetLocation(),Mount.GetRotation());
 Part44->SetRelativeScale3D(Mount.GetScale3D());
}

bool AZeroRunner::AttachItems44()
{
 if(!NativeBody||Wear.Num()!=20)return false;
 for(int32 I=0;I<4;++I){
  const auto Socket=NovaHands::Socket[I];
  if(!NativeBody->DoesSocketExist(Socket)||!Wear[3+I].IsValid()||
     !Wear[3+I]->AttachToComponent(NativeBody,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket))return false;
  FitItem44(I);
 }
 // The carried copies of the two secondary objects stay on the animated
 // right hand. The flight actors are separate from these socket children.
 for(int32 I:{17,18}){
  auto* Extra=Wear[I].Get();
  if(!Extra||!Extra->AttachToComponent(NativeBody,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("grip_r")))return false;
  const auto Mount=NovaHands::PalmFrame(*NativeBody,false);
  auto* C=Extra->GetRootComponent();
  const auto Rot=(NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton().GetRefBonePose()[
    NativeBody->GetBoneIndex("grip_r")].GetRotation().Inverse()*Mount.GetRotation()*
    FQuat::MakeFromRotationVector(NovaHands::Rot2[I-17]*(PI/180.))).GetNormalized();
  C->SetRelativeLocationAndRotation(Rot.RotateVector(NovaHands::Fit2[I-17])/NativeBody->GetComponentScale(),Rot);
 }
 NativeBody->RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this,[this](){
   if(!NovaBody6)PublishHands44();
  }));
 return true;
}

void AZeroRunner::PublishHands44()
{
 if(!NativeBody||Crushed||InShowcase()||Wear.Num()!=20||!Wear[Item44+3].IsValid())return;
 auto* Body=NovaBody6?NovaBody6.Get():NativeBody.Get();
 const bool Pair=Item44==1||Item44==2;
 // Bone finalization can precede child propagation. Compose this frame's
 // transforms directly from the attached primitives and published sockets.
 const auto Current=[&](int32 Slot){
  const auto* Root=Wear[Slot]->GetRootComponent();
  return Root->GetRelativeTransform()*Body->GetSocketTransform(Root->GetAttachSocketName());
 };
 const auto Model=Current(3+Item44);
 const auto Size=ItemScale44(Item44);
 if(Pair){
  const bool Arc=Item44==1;
  const double Twang8=GestureTool==Item44&&TotalShots>0?Aim8::Twang(double(GestureAge-GestureLength)):0.;
  const FVector Rest=Model.TransformPositionNoScale((Arc?FVector(12.+Twang8,0,0):FVector(-4.+Twang8,0,10))*Size);
  // Use the published secondary's visibility. The pending flag remains
  // set during the simulation tick which hands it to the flight actor.
  const auto* Secondary=Wear[16+Item44].Get();
  const bool InHand=Secondary&&!Secondary->IsHidden();
  // Use the posed secondary as the strip endpoint. The palm marker is
  // several centimetres away from its surface, especially during an IK turn.
  const FVector Join=InHand?Current(16+Item44).TransformPositionNoScale(
    Arc?FVector(-41.6,.2,0.):FVector(0.,0.,0.)):Rest;
  FVector Lower7=Join,Upper7=Join;
  if(InHand&&NovaBody6){
   // The fingers hook the string itself (Aim8). Its two halves meet at the
   // nock once the stance is up, and stay on the tool before that.
   const auto Held8=Current(16+Item44);
   const FVector Nock8=Arc?Held8.TransformPositionNoScale(FVector(-41.6,.2,0.)*Held8.GetScale3D()):Held8.GetLocation();
   Lower7=Upper7=FMath::Lerp(Rest,Nock8,UNovaPost7::Contact(*NovaBody6));
  }
  for(int32 I=0;I<2;++I)if(auto* Strip=GlowStrips[I].Get()){
   const double Sign=I?1.:-1.;
   const FVector Edge=Model.TransformPositionNoScale((Arc?FVector(12,0,Sign*54.):FVector(0,Sign*13,14.))*Size);
   const FVector End7=I?Upper7:Lower7;
   const FVector Axis=End7-Edge;
   Strip->SetActorLocationAndRotation((Edge+End7)*.5,FRotationMatrix::MakeFromZ(Axis).Rotator());
   Strip->SetActorScale3D(FVector(Arc?.0038:.005,Arc?.0038:.005,Axis.Size()*.01));
  }
 }
#if UE_BUILD_DEVELOPMENT
 if(!(Capture||Demo||Test)||Wear[Item44+3]->IsHidden())return;
 const auto Point=[&](FName Bone){return Body->GetBoneLocation(Bone);};
 const auto Contact=Model.TransformPositionNoScale(NovaHands::Pivot[Item44]*Size-NovaHands::Fit[ArmsRaised44&&!(NovaBody6&&Item44==2)?1:0][Item44]);
 if(NovaBody6){
  NovaProps6::Measure(*this,Model,Contact);
  return;
 }
 GripGap[Item44]=FMath::Max(GripGap[Item44],FVector::Dist(Contact,Point(Pair?"grip_l":"grip_r")));
 ++GripSamples[Item44];
 const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
 for(int32 I=0;I<2;++I){
  const FName Palm=I?"palm_r":"palm_l",Tip=I?"middle_pad_r":"middle_pad_l";
  const auto Bind=[&](FName Name){return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name));};
  const auto Offset=Bind(Tip).GetRelativeTransform(Bind(Palm)).GetLocation();
  FingerTravel[I]=FMath::Max(FingerTravel[I],FVector::Dist(Body->GetSocketTransform(Palm).TransformPosition(Offset),Point(Tip)));
  const FName Base=I?"middle_base_r":"middle_base_l",Arm=I?"arm_r":"arm_l",Elbow=I?"elbow_r":"elbow_l";
  const auto Forearm=Point(Palm)-Point(Elbow);
  const auto Angle=[](FVector A,FVector B){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(A.GetSafeNormal().Dot(B.GetSafeNormal()),-1.,1.)));};
  const double Wrist5=Angle(Forearm,Point(Base)-Point(Palm));
  const double Flex5=Angle(Point(Elbow)-Point(Arm),Forearm);
  if(Test&&((Wrist5>=41.&&Wrist5>PeakWrist)||(Flex5>=150.&&Flex5>PeakFlex)))
   Report+=FString::Printf(TEXT("Joint5 engine %llu time %.5f phase %d slot %d side %s pose_s %.5f charge %d release %d eye %d wrist %.4f elbow %.4f\n"),
     (unsigned long long)GFrameCounter,double(Clock),int(Phase),int(Item44),I?TEXT("R"):TEXT("L"),
     double(PoseTime44),int(Charging),int(HandOff44),int(ArmsRaised44),Wrist5,Flex5);
  PeakWrist=FMath::Max(PeakWrist,Wrist5);
  PeakFlex=FMath::Max(PeakFlex,Flex5);
  PublishGap=FMath::Max(PublishGap,FVector::Distance(Point(Palm),Body->GetSocketLocation(NovaHands::Socket[I?0:1])));
  ++PublishSamples;
 }
 if(Item44==0&&Charging&&Power>.84f){
  static const FName Pads[]={"index_pad_r","middle_pad_r","ring_pad_r","little_pad_r","thumb_pad_r"};
  static const FVector Surface[]={{.63828,2.80592,-1.19591},{.84482,4.04915,-1.73664},
    {.69318,2.99312,-1.10267},{.14024,3.04395,-.86486},{-.07581,2.29960,-.27112}};
  for(int32 I=0;I<5;++I){
   const FVector P=Body->GetSocketTransform(Pads[I]).TransformPosition(Surface[I]);
   const FVector Ray=Model.InverseTransformPositionNoScale(P);
   const double Radius=(Ray/FVector(5.4,4.85,4.65)).Size();
   PeakPadGap=FMath::Max(PeakPadGap,Ray.Size()*FMath::Abs(1.-1./FMath::Max(.001,Radius)));
   ++PadCount;
  }
 }
#endif
}
