#include "NovaPlay.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Zero.h"
#include "RunnerBridge5.h"
#include "CmcSource5.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimClassInterface.h"
#include "Chooser.h"
#include "ChooserFunctionLibrary.h"
#include "PoseSearch/AnimNode_MotionMatching.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "Support5.inl"

UClass* UNovaPlay::Graph()
{
 if(ACmcSource5::Enabled())return LoadClass<UNovaPlay>(nullptr,TEXT("/Game/Zero/GAS5/ABP_NovaLive5.ABP_NovaLive5_C"));
 if(URunnerBridge5::Available())return LoadClass<UNovaPlay>(nullptr,TEXT("/Game/Zero/GAS5/ABP_NovaCMC.ABP_NovaCMC_C"));
 return LoadClass<UNovaPlay>(nullptr,TEXT("/Game/Zero/Motion/Play/ABP_NovaPlay.ABP_NovaPlay_C"));
}

bool UNovaPlay::AttachPouch(AZeroRunner& G)
{
 const FName Socket(G.NovaBody6?TEXT("pelvis"):TEXT("Pouch_R"));
 auto* Body=G.NovaBody6?G.NovaBody6.Get():G.NativeBody.Get();
 auto* Pack=G.Wear.IsValidIndex(19)?G.Wear[19].Get():nullptr;
 if(!Pack||!Body||!Body->DoesSocketExist(Socket))return false;
 const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
 const auto Hip=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(G.NovaBody6?TEXT("pelvis"):TEXT("hips31")));
 const auto Frame=G.NovaBody6?Body->GetComponentTransform().GetRelativeTransform(G.GetActorTransform()):G.BodyPose->GetRelativeTransform();
 const auto Bind=(Hip*Frame).GetRotation();
 const auto Offset=Bind.UnrotateVector(G.NovaBody6?FVector(-13.,9.,-3.):FVector(-22.,8.,-4.))/Frame.GetScale3D();
 const auto Rotation=Bind.Inverse()*FRotator(-3,-17,-6).Quaternion();
 if(!Pack->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket))return false;
 Pack->GetRootComponent()->SetRelativeLocationAndRotation(Offset,Rotation);
 if(G.NovaBody6){
  Pack->GetRootComponent()->SetHiddenInGame(false,true);
  Pack->GetRootComponent()->SetVisibility(true,true);
 }
 return true;
}

bool UNovaPlay::CanRunParallelWork() const
{
 // For this target only, finish the graph inline while the ragdoll
 // owns the pose. UE 5.9 shares a task slot and evaluation buffers
 // between parallel animation and physics blending. Keep the hidden
 // source, normal locomotion and Chaos blend on their standard paths.
 if(!IsInGameThread())return false;
 const auto* Mesh5=Cast<USkeletalMeshComponent>(GetOuter());
 const auto* Runner5=Mesh5?Cast<AZeroRunner>(Mesh5->GetOwner()):nullptr;
 return (!Runner5||!Runner5->Crushed)&&Super::CanRunParallelWork();
}

void UNovaPlay::NativeInitializeAnimation()
{
 Super::NativeInitializeAnimation();
 if(!Cast<AZeroRunner>(GetOwningActor())||!GetWorld()->IsGameWorld())return;
 Facial.Reset(GetSkelMeshComponent(),CastChecked<AZeroRunner>(GetOwningActor())->Seed^0x1783);
 Pitch=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Zero/Motion/Hands/NovaPitch44.NovaPitch44"));
 OrbitToss5=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Zero/Motion/Hands/NovaOrbit5.NovaOrbit5"));
 BodyTool5=INDEX_NONE;
 PitchMotion=nullptr;
 Hands.Reset();
 SupportWeight5=0.f;
 HeldIndex=INDEX_NONE;
 Upper=nullptr;
 for(int32 Index=0;Index<8;++Index){
  const FString Id=FString::Printf(TEXT("NovaGrip%d_%d"),CastChecked<AZeroRunner>(GetOwningActor())->Source5?5:44,Index);
  auto* Key=LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Zero/Motion/Hands/")+Id+TEXT(".")+Id));
  if(!Key)UE_LOG(LogTemp,Error,TEXT("Missing arm animation %s"),*Id);
  Hands.Add(Key);
 }
 RootMotionMode=ERootMotionMode::IgnoreRootMotion;
 Airborne=false;
 ClipTime=ClipWeight=Settle=Landing=TurnAge=0.f;
 TurnGoal=0.;
 MotionGroup=TurnGroup=NAME_None;
 CurrentClip=nullptr;
 SelectedPool=nullptr;
 Database=nullptr;
 Match=nullptr;
 const bool CMC=CastChecked<AZeroRunner>(GetOwningActor())->Motion5;
 MotionTable=CMC?nullptr:LoadObject<UChooserTable>(nullptr,TEXT("/Game/Zero/Motion/Play/CHT_NovaMotion.CHT_NovaMotion"));
 if(CastChecked<AZeroRunner>(GetOwningActor())->Source5)return;
 const auto* Class=IAnimClassInterface::GetFromClass(GetClass());
 if(Class)for(const auto* Prop:Class->GetAnimNodeProperties()){
  if(Prop->Struct==FAnimNode_MotionMatching::StaticStruct()){
   Match=Prop->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(this);
   break;
  }
 }
 if(CMC){
  if(!Match){UE_LOG(LogTemp,Error,TEXT("Sample AnimBP has no compiled Motion Matching node"));}
  else{UE_LOG(LogTemp,Display,TEXT("WO5 CMC running %s"),*GetClass()->GetPathName());}
  return;
 }
 if(!Match||!MotionTable){
  UE_LOG(LogTemp,Error,TEXT("Nova Motion Matching requires both compiled node and Chooser"));
  return;
 }
 SelectMotion(TEXT("Idle"));
}

void UNovaPlay::SelectMotion(FName Group)
{
 if(!Match||!MotionTable)return;
 if(Database&&MotionGroup==Group){
  // An interrupt is valid for one update only, even if the graph skipped
  // the search. Keep it pending until the published stack acknowledges it.
  if(SelectedPool!=Database)
   Match->SetInterruptMode(EPoseSearchInterruptMode::InterruptOnDatabaseChangeAndInvalidateContinuingPose);
  return;
 }
 MotionGroup=Group;
 Database=Cast<UPoseSearchDatabase>(UChooserFunctionLibrary::EvaluateChooser(this,MotionTable,UPoseSearchDatabase::StaticClass()));
 if(!Database){
  UE_LOG(LogTemp,Error,TEXT("Nova Chooser found no result for %s"),*Group.ToString());
  return;
 }
 Match->SetDatabaseToSearch(Database,EPoseSearchInterruptMode::InterruptOnDatabaseChangeAndInvalidateContinuingPose);
}

void UNovaPlay::NativePostEvaluateAnimation()
{
 Super::NativePostEvaluateAnimation();
 // The live retargeter has no second search. Resolve the source instance
 // at exposure so changing a mesh or returning from the title cannot leave
 // an address into a previous AnimInstance.
 UAnimInstance* Owner=this;
 if(auto* Pawn=Cast<AZeroRunner>(GetOwningActor());Pawn&&Pawn->Source5){
  Match=nullptr;
  Owner=Pawn->Source5->GetMesh()->GetAnimInstance();
  if(!Owner)return;
  if(const auto* Class=IAnimClassInterface::GetFromClass(Owner->GetClass())){
   for(const auto* Prop:Class->GetAnimNodeProperties())if(Prop->Struct==FAnimNode_MotionMatching::StaticStruct()){
    Match=Prop->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(Owner);
    break;
   }
  }
 }
 // Read the published stack only after parallel evaluation has completed.
 if(!Match)return;
 CurrentClip=Cast<UAnimSequence>(Match->GetAnimAsset());
 SelectedPool=Match->GetMotionMatchingState().SearchResult.SelectedDatabase;
 if(!MotionTable&&SelectedPool){
  MotionGroup=SelectedPool->GetFName();
  // Keep Blueprint selection separate from the published stack. Never
  // copy the observed database into both sides of the check.
  const auto* Request=FindFProperty<FObjectPropertyBase>(Owner->GetClass(),TEXT("CurrentSelectedDatabase"));
  Database=Request?Cast<UPoseSearchDatabase>(Request->GetObjectPropertyValue_InContainer(Owner)):nullptr;
 }
 ClipTime=Match->GetCurrentAssetTime();
 ClipWeight=Match->AnimPlayers.IsEmpty()?0.f:Match->AnimPlayers[0].GetBlendInWeight();
}

double UNovaPlay::Facing(const AZeroRunner& G,double TravelYaw,float D)
{
 if(G.FirstPerson||G.Shoulder>.1f||G.Charging||G.GetVelocity().Size2D()>5.||
    G.GetCharacterMovement()->IsFalling()||!G.GetLastMovementInputVector().IsNearlyZero()){
  TurnGoal=0.;
  return TravelYaw;
 }
 const double Here=G.GetActorRotation().Yaw;
 if(TurnGoal){
  // Apply exactly the selected turn curve. No inferred velocity from the
  // camera, and no second copy of root rotation on the character.
  TurnAge+=D;
  if(TurnAge>2.5f){
   TurnGoal=0.;
   return Here;
  }
  if(!CurrentClip||MotionGroup!=TurnGroup||!Database||
     SelectedPool!=Database||ClipTime>TurnAge+D*2.f)return Here;
  const double At=FMath::Min(double(CurrentClip->GetPlayLength()),double(ClipTime+D));
  const double Signed=CurrentClip->EvaluateCurveData(TEXT("TurnYaw"),FAnimExtractContext(At));
  if(At>=CurrentClip->GetPlayLength()-.04f)TurnGoal=0.;
  return FRotator::NormalizeAxis(TurnOrigin+Signed);
 }
 const double Delta=FRotator::NormalizeAxis(G.Look.Yaw-Here);
 if(FMath::Abs(Delta)<28.||Settle>0.f||Landing>0.f)return Here;
 const int Steps=FMath::Clamp(FMath::RoundToInt(FMath::Abs(Delta)/45.),1,4);
 TurnAge=0.f;
 TurnOrigin=Here;
 TurnGoal=FMath::Sign(Delta)*45.*Steps;
 TurnGroup=FName(*FString::Printf(TEXT("Turn%03d%s"),Steps*45,Delta>0.?TEXT("R"):TEXT("L")));
 return Here;
}

// Use the authored full-body motion only while supported and stationary.
// A moving capsule or an eye camera retains its own locomotion/view layer.
void UNovaPlay::UpdatePitch(const AZeroRunner& G)
{
 const bool Orbit5=G.Item44==3&&G.Source5&&OrbitToss5;
 if(!Pitch)return;
 const double After=G.GestureAge-G.GestureLength;
 const bool Ready=(G.Item44==0||Orbit5)&&!G.ArmsRaised44&&G.GetVelocity().Size2D()<5.&&
     !G.GetCharacterMovement()->IsFalling()&&!G.Crushed;
 const bool FollowThrough=G.GestureTool==G.Item44&&After>=0.&&After<1.38&&G.TotalShots>0;
 const bool Continuing=PitchMotion&&Montage_IsActive(PitchMotion);
 const bool Partial=!G.Charging&&G.GestureStrength<.90f;
 if(!Ready||Partial||(Continuing&&G.Item44!=BodyTool5)||(!G.Charging&&!G.HandOff44&&!(Continuing&&FollowThrough))){
  if(Continuing)Montage_Stop(Partial?.13f:.22f,PitchMotion);
  PitchMotion=nullptr;
  return;
 }
 // Never start a full-body step halfway through a short input.
 if(!Continuing){
  if(!G.Charging||G.Power>.18f)return;
  BodyTool5=G.Item44;
  PitchMotion=PlaySlotAnimationAsDynamicMontage(Orbit5?OrbitToss5.Get():Pitch.Get(),TEXT("FullBody44"),.18f,.18f,1.f);
  if(!PitchMotion)return;
  Montage_SetPlayRate(PitchMotion,0.f);
 }
 const double SourceKey=G.Charging?FMath::Lerp(9.,44.,FMath::Min(1.,G.Power/.90)):
     G.HandOff44?44.+4.*FMath::Clamp(double(G.PoseTime44-.2f)*10.,0.,1.):48.+30.*After;
 Montage_SetPosition(PitchMotion,float(SourceKey/30.));
}

void UNovaPlay::UpdateHands(const AZeroRunner& Runner)
{
 const int32 Index=Runner.Item44+(Runner.ArmsRaised44?4:0);
 if(!Hands.IsValidIndex(Index)||!Hands[Index])return;
 if(Index!=HeldIndex||!Upper||!Montage_IsActive(Upper)){
  SupportWeight5=OpenLeading5=OpenFollowing5=0.f;
  // A persistent slot for each selection. Gameplay controls the sample time,
  // including a stationary hold. Locomotion uses its own montage group.
  Upper=PlaySlotAnimationAsDynamicMontage(Hands[Index],TEXT("Hands44"),
    Runner.Source5||HeldIndex==INDEX_NONE?0.f:.085f,0.f,1.f);
  if(!Upper)return;
  HeldIndex=Index;
  Montage_SetPlayRate(Upper,0.f);
 }
 Montage_SetPosition(Upper,FMath::Clamp(Runner.PoseTime44,0.f,.5f));
}

void UNovaPlay::NativeUpdateAnimation(float D)
{
 Super::NativeUpdateAnimation(D);
 FootLockWeight5=0.f;
 OpenLeading5=OpenFollowing5=0.f;
 auto* G=Cast<AZeroRunner>(GetOwningActor());
 if(!G||(!G->Source5&&!Match)||G->Crushed||G->InShowcase()){SupportWeight5=0.f;return;}
 if(!G->Source5)UpdateHands(*G);
 UpdatePitch(*G);
 const double Yaw=FRotator::NormalizeAxis(G->Look.Yaw-G->GetActorRotation().Yaw);
 const double Notice=G->Finale5.LookUp;
 Facial.Update(GetSkelMeshComponent(),D,{Yaw*.018-G->Finale5.Direction*.48*Notice,G->Look.Pitch*.014+.87*Notice});
 const auto* Movement=G->GetCharacterMovement();
 const FVector V=G->GetVelocity();
 const bool Falling=Movement->IsFalling();
 WarpVelocity=Falling?FVector::ZeroVector:FVector(V.X,V.Y,0.);
 WarpSpeed=float(WarpVelocity.Size());
 // Keep the original GAS plant. The extra lock released both soles at
 // once on side starts. Retain the rejected graph only for comparisons.
#if !UE_BUILD_SHIPPING
 static const bool ComparePlant=FParse::Param(FCommandLine::Get(),TEXT("ZeroComparePlant5"));
 if(ComparePlant&&G->Source5&&G->Screen==EScreen::Run&&Movement->IsMovingOnGround())
  FootLockWeight5=1.f-FMath::SmoothStep(4.f,60.f,WarpSpeed);
#endif
 if(G->Motion5){
  Airborne=Falling;
  const bool Carry=!G->ArmsRaised44&&!G->FirstPerson&&!G->Charging&&!G->HandOff44&&G->Shoulder<.05f&&G->Release<=0.f;
  const float Amount=Carry?FMath::Clamp((WarpSpeed-35.f)/150.f,0.f,1.f):0.f;
  NovaCarryWeight5=FMath::FInterpTo(NovaCarryWeight5,Amount,D,18.f);
  Support5::Update(*this,*G,Hands.IsValidIndex(HeldIndex)?Hands[HeldIndex].Get():nullptr,HeldIndex,D);
  return;
 }
 // Chooser limits the gait pool. Pose Search resolves the actual animation,
 // phase, support foot, direction and transitions from the measured history.
 if(Airborne&&!Falling)Landing=.38f;
 Airborne=Falling;
 Landing=FMath::Max(0.f,Landing-D);
 Settle=FMath::Max(0.f,Settle-D);
 if(Falling)SelectMotion(V.Z>0.?TEXT("JumpStart"):TEXT("Fall"));
 else if(Landing>0.f)SelectMotion(TEXT("JumpLand"));
 else if(TurnGoal)SelectMotion(TurnGroup);
 else if(!Movement->GetCurrentAcceleration().IsNearlyZero()||WarpSpeed>6.f){
  const float Demand=Movement->GetMaxSpeed()*Movement->GetAnalogInputModifier();
  if(!Movement->GetCurrentAcceleration().IsNearlyZero()||Settle<=0.f)
   SelectMotion(FMath::Max(Demand,WarpSpeed)>280.f?TEXT("Run"):TEXT("Walk"));
  Settle=.24f;
 }else if(Settle<=0.f)SelectMotion(TEXT("Idle"));
}

void UNovaPlay::Trace(int32 Frame,FString& Out)
{
#if UE_BUILD_DEVELOPMENT
 const auto* G=Cast<AZeroRunner>(GetOwningActor());
 if(!G)return;
 if(Out.IsEmpty())Out=TEXT("frame,clip,position_s,speed_cm_s,capsule_yaw,view_yaw,airborne,manny_paused,clip_weight,group,database,warp_cm_s,selected_database\n");
 FString Id=GetNameSafe(CurrentClip);
 Id.RemoveFromStart(TEXT("Nova_"));
 Out+=FString::Printf(TEXT("%d,%s,%.6f,%.4f,%.5f,%.5f,%d,%d,%.6f,%s,%s,%.4f,%s\n"),Frame,
  *Id,ClipTime,G->GetVelocity().Size2D(),G->GetActorRotation().Yaw,G->Look.Yaw,int(Airborne),
  int(!G->Source5&&!G->GetMesh()->GetSkinnedAsset()),ClipWeight,*MotionGroup.ToString(),*GetNameSafe(Database),WarpSpeed,*GetNameSafe(SelectedPool.Get()));
#endif
}
