#include "NovaFace6.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/UnrealType.h"

namespace NovaExpression6
{
// The MetaHuman face has its own skeleton. Copy the shared body / neck
// transforms first. Supply raw control curves BEFORE the face post-process.
// No face morph target or joint is written directly by the runner.
struct FProxy final : FAnimInstanceProxy
{
 FAnimNode_CopyPoseFromMesh Copy;
 FRandomStream Random{0x6a51};
 FVector2D Focus=FVector2D::ZeroVector,Offset=FVector2D::ZeroVector;
 float Age=0.f,NextBlink=1.72f,NextShift=.72f;
 float Blink=0.f,Lift=0.f,Smile=0.f,Press=0.f,Squint=0.f;
#if UE_BUILD_DEVELOPMENT
 // Read back the evaluated curve container going into the face post-process.
 // The proxy owns this worker-thread snapshot until evaluation completes.
 TArray<TPair<FName,float>,TInlineAllocator<20>> EvaluatedControls6;
 uint64 EvaluationSerial6=0;
#endif

 explicit FProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance)
 {
  Copy.bUseAttachedParent=true;
  Copy.bCopyCurves=false;
 }
 virtual FAnimNode_Base* GetCustomRootNode() override {return &Copy;}
 virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Nodes) override {Nodes.Add(&Copy);}

 virtual void PreUpdate(UAnimInstance* Instance,float Dt) override
 {
  // The registered Copy node reads the body pose here on the game thread.
  FAnimInstanceProxy::PreUpdate(Instance,Dt);
  const auto* Driver=CastChecked<UNovaFace6>(Instance);
  const bool Portrait=Driver->PortraitMode;
  Age+=Dt;
  const float T=Age-NextBlink;
  const float AutoBlink=T<.077f?FMath::SmoothStep(0.f,.077f,T):1.f-FMath::SmoothStep(.103f,.249f,T);
  if(T>.249f)NextBlink=Age+Random.FRandRange(2.45f,5.28f);
  Blink=Driver->Closure<0.f?AutoBlink:Driver->Closure;
  if(Age>=NextShift){
   Offset={Random.FRandRange(-.18f,.18f),Random.FRandRange(-.085f,.095f)};
   NextShift=Age+Random.FRandRange(.53f,1.83f);
  }
  // Eye motion leads the slower shoulder / neck motion. Softly return
  // toward primary gaze as the lids meet.
  const FVector2D Target=(Driver->TargetGaze*.48+Offset).GetClampedToMaxSize(.58);
  Focus+=(Target*(1.-.68*Blink)-Focus)*(1.-FMath::Exp(-36.*Dt));
  const float Phase=FMath::Fmod(Age,9.82f);
  auto Accent=[Phase](float Start,float Apex,float End){
   return FMath::SmoothStep(Start,Apex,Phase)*(1.f-FMath::SmoothStep(Apex,End,Phase));
  };
  const float Alert=Driver->Closure>=0.f?1.f-Blink:1.f;
  Lift=Alert*((Portrait?.29f:.11f)*Accent(.29f,.93f,1.94f)+.18f*Accent(4.10f,4.48f,5.27f));
  Smile=Portrait?Alert*(.23f*Accent(.72f,1.45f,2.65f)+.16f*Accent(5.56f,6.40f,7.81f)):0.f;
  Press=Alert*(.12f*Accent(2.8f,3.17f,4.03f)+.10f*Accent(7.92f,8.31f,9.50f));
  Squint=.32f*Smile+(Portrait?0.f:.045f*Alert);
 }

 virtual bool Evaluate_WithRoot(FPoseContext& Out,FAnimNode_Base* Node) override
 {
  if(Node!=GetRootNode())return false;
  EvaluateAnimationNode_WithRoot(Out,Node);
  // Keep a stable curve set including the zeroes. The RigLogic node
  // caches a per-LOD mapping of curve indices to raw control indices.
  const float X=float(Focus.X),Y=float(Focus.Y);
  static const FName Names[]={
   TEXT("CTRL_expressions_eyeBlinkL"),TEXT("CTRL_expressions_eyeBlinkR"),
   TEXT("CTRL_expressions_eyeLookLeftL"),TEXT("CTRL_expressions_eyeLookLeftR"),
   TEXT("CTRL_expressions_eyeLookRightL"),TEXT("CTRL_expressions_eyeLookRightR"),
   TEXT("CTRL_expressions_eyeLookUpL"),TEXT("CTRL_expressions_eyeLookUpR"),
   TEXT("CTRL_expressions_eyeLookDownL"),TEXT("CTRL_expressions_eyeLookDownR"),
   TEXT("CTRL_expressions_browRaiseInL"),TEXT("CTRL_expressions_browRaiseInR"),
   TEXT("CTRL_expressions_browRaiseOuterL"),TEXT("CTRL_expressions_browRaiseOuterR"),
   TEXT("CTRL_expressions_eyeSquintInnerL"),TEXT("CTRL_expressions_eyeSquintInnerR"),
   TEXT("CTRL_expressions_mouthCornerPullL"),TEXT("CTRL_expressions_mouthCornerPullR"),
   TEXT("CTRL_expressions_mouthLipsPressL"),TEXT("CTRL_expressions_mouthLipsPressR")};
  const float Values[]={
   Blink,Blink,-X,-X,X,X,Y,Y,-Y,-Y,
   Lift,.86f*Lift,.74f*Lift,.48f*Lift,Squint,Squint,Smile,.85f*Smile,Press,Press};
  static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(Values));
  for(int32 I=0;I<int32(UE_ARRAY_COUNT(Names));++I)Out.Curve.Set(Names[I],FMath::Clamp(Values[I],0.f,1.f));
#if UE_BUILD_DEVELOPMENT
  EvaluatedControls6.Reset();
  for(FName Control6:Names){
   bool Found6=false;
   const float Value6=Out.Curve.Get(Control6,Found6);
   // A missing curve must remain distinguishable from a real zero.
   EvaluatedControls6.Emplace(Control6,Found6?Value6:-1.f);
  }
  ++EvaluationSerial6;
#endif
  return true;
 }
};

bool HasRig(USkeletalMeshComponent* Face)
{
 auto* Post=Face?Face->GetPostProcessInstance():nullptr;
 if(!Post||Face->GetDisablePostProcessBlueprint())return false;
 const auto* Graph=IAnimClassInterface::GetFromClass(Post->GetClass());
 if(!Graph)return false;
 static const FName Rig(TEXT("AnimNode_RigLogic"));
 for(const auto* Prop:Graph->GetAnimNodeProperties())if(Prop->Struct&&Prop->Struct->GetFName()==Rig)return true;
 return false;
}
}

FAnimInstanceProxy* UNovaFace6::CreateAnimInstanceProxy()
{
 return new NovaExpression6::FProxy(this);
}

void UNovaFace6::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
 delete static_cast<NovaExpression6::FProxy*>(InProxy);
}

bool UNovaFace6::Bind(USkeletalMeshComponent* Face,USkeletalMeshComponent* Body)
{
 if(!Face||!Body||!Face->IsRegistered()||!Body->IsRegistered()||Face->GetAttachParent()!=Body||
    Face->LeaderPoseComponent.IsValid()||!Face->GetSkeletalMeshAsset()||!Body->GetSkeletalMeshAsset()||
    Face->GetBoneIndex(TEXT("FACIAL_C_FacialRoot"))==INDEX_NONE||Body->GetBoneIndex(TEXT("head"))==INDEX_NONE)return false;
 Face->AddTickPrerequisiteComponent(Body);
 Face->SetDisablePostProcessBlueprint(false);
 Face->SetAnimInstanceClass(StaticClass());
 if(!NovaExpression6::HasRig(Face)){
  auto* Solve=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/MetaHuman6/Rigs/ABP_NovaRig6.ABP_NovaRig6_C"));
  if(!Solve){UE_LOG(LogTemp,Error,TEXT("Missing Nova6 postprocess Animation Blueprint"));return false;}
  Face->SetOverridePostProcessAnimBP(Solve,true);
  Face->SetDisablePostProcessBlueprint(false);
 }
 const bool Ready=Cast<UNovaFace6>(Face->GetAnimInstance())&&NovaExpression6::HasRig(Face);
 UE_LOG(LogTemp,Display,TEXT("Nova6 face=%s graph=%s post=%s RigLogic=%d"),
        *GetNameSafe(Face->GetSkeletalMeshAsset()),*GetNameSafe(Face->GetAnimInstance()),
        *GetNameSafe(Face->GetPostProcessInstance()),int(Ready));
 return Ready;
}

void UNovaFace6::Drive(USkeletalMeshComponent* Face,bool Portrait,FVector2D Gaze,float LidOverride)
{
 if(auto* Driver=Face?Cast<UNovaFace6>(Face->GetAnimInstance()):nullptr){
  Driver->PortraitMode=Portrait;
  Driver->TargetGaze=Gaze.ContainsNaN()?FVector2D::ZeroVector:Gaze.GetClampedToMaxSize(1.);
  Driver->Closure=LidOverride>=0.f?FMath::Min(1.f,LidOverride):-1.f;
 }
}

bool UNovaFace6::Sample(USkeletalMeshComponent* Face,int32 Frame,FString& Rows)
{
#if UE_BUILD_DEVELOPMENT
 auto* Driver=Face?Cast<UNovaFace6>(Face->GetAnimInstance()):nullptr;
 if(!Driver||!NovaExpression6::HasRig(Face))return false;
 // Finish any pending parallel evaluation before reading the controls and
 // the corresponding head-relative transforms from this exposure.
 const auto& Proxy6=Driver->GetProxyOnGameThread<NovaExpression6::FProxy>();
 if(!Proxy6.EvaluationSerial6||Proxy6.EvaluatedControls6.IsEmpty())return false;
 const auto& Bones=Face->GetComponentSpaceTransforms();
 const int32 Head=Face->GetBoneIndex(TEXT("head"));
 if(!Bones.IsValidIndex(Head))return false;
 // Express the final, solved transforms relative to head, so locomotion
 // and camera motion cannot pass the expression test by themselves.
 static const FName Names[]={
  TEXT("FACIAL_L_Eye"),TEXT("FACIAL_R_Eye"),TEXT("FACIAL_L_EyelidUpperA"),TEXT("FACIAL_R_EyelidUpperA"),
  TEXT("FACIAL_L_ForeheadIn"),TEXT("FACIAL_R_ForeheadIn"),TEXT("FACIAL_L_LipCorner"),TEXT("FACIAL_R_LipCorner")};
 if(Rows.IsEmpty()){
  Rows=TEXT("frame,mesh,post,lod,visible,portrait");
  for(FName Name:Names)for(const auto* Field:{TEXT("x"),TEXT("y"),TEXT("z"),TEXT("qx"),TEXT("qy"),TEXT("qz"),TEXT("qw")})
   Rows+=FString::Printf(TEXT(",%s_%s"),*Name.ToString(),Field);
  Rows+=TEXT(",engine,eval_serial");
  for(const auto& Control6:Proxy6.EvaluatedControls6)Rows+=TEXT(",")+Control6.Key.ToString();
  Rows+=TEXT("\n");
 }
 FString Row=FString::Printf(TEXT("%d,%s,%s,%d,%d,%d"),Frame,*GetNameSafe(Face->GetSkeletalMeshAsset()),
        *Face->GetPostProcessInstance()->GetClass()->GetName(),Face->GetPredictedLODLevel(),int(Face->IsVisible()),int(Driver->PortraitMode));
 for(FName Name:Names){
  const int32 Index=Face->GetBoneIndex(Name);
  if(!Bones.IsValidIndex(Index))return false;
  const FTransform T=Bones[Index].GetRelativeTransform(Bones[Head]);
  if(T.ContainsNaN())return false;
  const auto P=T.GetLocation();const auto Q=T.GetRotation();
  Row+=FString::Printf(TEXT(",%.7f,%.7f,%.7f,%.8f,%.8f,%.8f,%.8f"),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W);
 }
 Row+=FString::Printf(TEXT(",%llu,%llu"),(unsigned long long)GFrameCounter,(unsigned long long)Proxy6.EvaluationSerial6);
 for(const auto& Control6:Proxy6.EvaluatedControls6)Row+=FString::Printf(TEXT(",%.8f"),Control6.Value);
 Rows+=Row+TEXT("\n");
 return true;
#else
 return false;
#endif
}
