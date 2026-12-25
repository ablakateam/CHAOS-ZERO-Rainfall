#include "NovaTitle.h"

#if WITH_EDITOR
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "AnimGraphNode_LookAt.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_Slot.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "NovaTread.h"
#include "Retargeter/IKRetargetProcessor.h"
#include "Retargeter/IKRetargeter.h"
#include "TwoBoneIK.h"

namespace NovaBake
{
using FPose=TArray<FTransform>;

// Meshy #36 shares Nova's original rig. ScratchTitleNova.py maps the
// collapsed clavicles and finger chains to bind-relative component deltas.
// The source FBX never enters the Unreal content directory.
bool Scratch(const FReferenceSkeleton& Ref,TArray<FPose>& Frames)
{
 TArray<FString> Keys;
 if(!FFileHelper::LoadFileToStringArray(Keys,*(FPaths::ProjectSavedDir()/TEXT("WO2/Meshy/Nova36Upper.txt"))))return false;
 if(Keys.Num()!=129*40||Frames.Num()<129)return false;
 Frames.SetNum(129);
 const int32 Hips=Ref.FindBoneIndex(TEXT("hips31"));
 TArray<FTransform> Components;
 Components.SetNum(Ref.GetNum());
 TArray<int32> Joints;
 for(int32 F=0;F<Frames.Num();++F){
  auto& Local=Frames[F];
  FTransform Pelvis=Local[Hips];
  for(int32 I=Ref.GetParentIndex(Hips);I>=0;I=Ref.GetParentIndex(I))Pelvis*=Local[I];
  const FTransform Facing(FRotator(0.,105.,0.),Pelvis.GetTranslation());
  const auto RefHip=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Hips);
  Joints.Reset();
  for(int32 K=0;K<40;++K){
   TArray<FString> Values;
   Keys[F*40+K].ParseIntoArrayWS(Values);
   if(Values.Num()!=9||FCString::Atoi(*Values[0])!=F)return false;
   const auto Name=FName(*Values[1]);
   const int32 I=Ref.FindBoneIndex(Name);
   if(I<0||Joints.Contains(I))return false;
   Joints.Add(I);
   const auto V=[&](int32 N){return FCString::Atod(*Values[N]);};
   const auto Rest=I==Hips?RefHip:FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I);
   const FQuat Delta(V(5),V(6),V(7),V(8));
   if(!Delta.IsNormalized())return false;
   Components[I]=FTransform(Delta*Rest.GetRotation(),FVector(V(2),V(3),V(4)))*Facing;
  }
  const double Blend=FMath::SmoothStep(0.,11.,double(F))*FMath::SmoothStep(0.,16.,double(Frames.Num()-1-F));
  // Keep the GAS pelvis and both planted legs, including their original
  // weight transfer. Preserve the full sampled reaching arc above the hips.
  Components[Hips]=Pelvis;
  for(int32 I:Joints){
   if(I==Hips)continue;
   const int32 Parent=Ref.GetParentIndex(I);
   if(!Joints.Contains(Parent))return false;
   const auto Target=Components[I].GetRelativeTransform(Components[Parent]);
   Local[I].BlendWith(Target,Blend);
  }
  // Additive shoulder keys for Meshy #36 only. This upper-body track replaces
  // the GAS arm pose, so retarget spacing cannot affect the scratch itself.
  // Preserve its right hand-to-hair interval and open on the return stroke.
  const double Left=FMath::SmoothStep(38.,53.,double(F))*FMath::SmoothStep(0.,17.,double(128-F));
  const double Right=FMath::SmoothStep(80.,90.,double(F))*FMath::SmoothStep(0.,25.,double(128-F));
  auto Open=[&](FName Bone,double Angle){
   const int32 I=Ref.FindBoneIndex(Bone);
   const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I);
   const FQuat Delta(Bind.InverseTransformVectorNoScale(FVector::ForwardVector).GetSafeNormal(),FMath::DegreesToRadians(Angle));
   Local[I].SetRotation((Local[I].GetRotation()*Delta).GetNormalized());
  };
  Open(TEXT("arm_l"),-8.*Left);
  Open(TEXT("arm_r"),8.*Right);
 }
 return true;
}

UAnimSequence* ClipAsset(const FString& Name)
{
 const FString Path=TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/")+Name+TEXT(".")+Name;
 return LoadObject<UAnimSequence>(nullptr,*Path);
}

struct FBoot
{
 int32 Foot,Knee,Leg;
 FTransform Inverse;
 FTransform Stance=FTransform::Identity;

 FBoot(const FReferenceSkeleton& Ref,FName Ankle)
 {
  Foot=Ref.FindBoneIndex(Ankle);
  Knee=Ref.GetParentIndex(Foot);
  Leg=Ref.GetParentIndex(Knee);
  Inverse=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Foot).Inverse();
 }

 template<size_t Count>
 double Gap(const FPose& Pose,const double (&Sole)[Count][3]) const
 {
  const auto Skin=Inverse*Pose[Foot];
  double Low=DBL_MAX;
  for(const auto& V:Sole)Low=FMath::Min(Low,Skin.TransformPosition({V[0],V[1],V[2]}).Z);
  return Low;
 }

 // Work from the actual heel path and ankle yaw. A vertical threshold alone
 // leaves the foot stuck until the middle of a step, then teleports it.
 template<size_t Count>
 FTransform Goal(const FPose& Pose,const double (&Sole)[Count][3],double Yaw,double Turn)
 {
  const auto& Tip=Pose[Foot];
  auto A=Stance*FTransform(FRotator(0,Yaw,0));
  const auto B=Stance*FTransform(FRotator(0,Yaw+Turn,0));
  // Idle breaks transfer weight without stepping. Height differences from
  // the source and target leg proportions are absorbed at the knees.
  double Lift=0.;
  if(Turn!=0.){
   const auto Delta=B.GetLocation()-A.GetLocation();
   const double Travel=(Tip.GetLocation()-A.GetLocation()).Dot(Delta)/FMath::Max(1.,Delta.SizeSquared());
   const double Angle=(Tip.GetRotation()*A.GetRotation().Inverse()).Rotator().Yaw/Turn;
   const double Phase=FMath::Clamp((Travel+Angle)*.5,0.,1.);
   // Let the sole clear the ground before releasing its planted contact.
   const double Swing=FMath::SmoothStep(.045,.955,Phase);
   const double Clear=FMath::Sin(Phase*UE_DOUBLE_PI);
   A.BlendWith(B,Swing);
   Lift=4.6*Clear;
  }
  const double Roll=FMath::SmoothStep(.6,3.,Lift);
  A.SetRotation(FQuat::Slerp(A.GetRotation(),Tip.GetRotation(),Roll));
  const auto Skin=Inverse*A;
  double Low=DBL_MAX;
  for(const auto& V:Sole)Low=FMath::Min(Low,Skin.TransformPosition({V[0],V[1],V[2]}).Z);
  A.AddToTranslation({0,0,.12+Lift-Low});
  return A;
 }

 double RequiredDrop(const FPose& Pose,const FTransform& Dest) const
 {
  const double Length=FVector::Distance(Pose[Leg].GetLocation(),Pose[Knee].GetLocation())+
                      FVector::Distance(Pose[Knee].GetLocation(),Pose[Foot].GetLocation())-.2;
  const auto Reach=Pose[Leg].GetLocation()-Dest.GetLocation();
  return FMath::Max(0.,Reach.Z-FMath::Sqrt(FMath::Max(0.,Length*Length-Reach.SizeSquared2D())));
 }

 void Plant(FPose& Pose,const FTransform& Dest) const
 {
  auto& Tip=Pose[Foot];
  const FVector Pole=Pose[Knee].GetLocation();
  AnimationCore::SolveTwoBoneIK(Pose[Leg],Pose[Knee],Tip,Pole,Dest.GetLocation(),false,1.,1.);
  Tip.SetRotation(Dest.GetRotation());
 }
};

template<typename T> T* AddNode(UEdGraph& Graph,int32 X)
{
 FGraphNodeCreator<T> Creator(Graph);
 T* Node=Creator.CreateNode();
 Node->NodePosX=X;
 Creator.Finalize();
 return Node;
}

bool Link(UEdGraphNode* A,UEdGraphNode* B)
{
 for(auto* Out:A->Pins)if(Out->Direction==EGPD_Output)
  for(auto* In:B->Pins)if(In->Direction==EGPD_Input&&Out->PinType==In->PinType)
   return A->GetSchema()->TryCreateConnection(Out,In);
 return false;
}
}

bool UNovaTitle::MountSample(const FString& ContentPath)
{
 if(!IsRunningCommandlet()||!FPaths::DirectoryExists(ContentPath))return false;
 // Only expose the skeleton, source tracks and compression settings. The
 // sample's notify blueprints require its pawn, gait enums and Pose Search
 // databases. No notify objects or graph logic enter the generated sequences.
 for(const TCHAR* Folder:{TEXT("Characters/UEFN_Mannequin/Meshes/"),TEXT("Misc/"),
                          TEXT("Characters/UEFN_Mannequin/Animations/Idle/"),
                          TEXT("Characters/UEFN_Mannequin/Animations/Walk/"),
                          TEXT("Characters/UEFN_Mannequin/Animations/Run/"),
                          TEXT("Characters/UEFN_Mannequin/Animations/Jump/")}){
  const FString Path=FPaths::Combine(ContentPath,Folder);
  if(FPaths::DirectoryExists(Path))FPackageName::RegisterMountPoint(FString(TEXT("/Game/"))+Folder,Path);
 }
 return true;
}

FString UNovaTitle::BakeClip(const FString& Clip,UAnimSequence* Result,USkeletalMesh* Source,
 USkeletalMesh* Target,UIKRetargeter* Rig)
{
 using namespace NovaBake;
 auto* Input=ClipAsset(Clip);
 if(!Input||!Result||!Source||!Target||!Rig||Result->GetSkeleton()!=Target->GetSkeleton())return {};
 const auto& A=Source->GetRefSkeleton();
 const auto& B=Target->GetRefSkeleton();
 FIKRetargetProcessor Processor;
 FRetargetInitParameters Init;
 Init.SourceSkeletalMesh=Source;
 Init.TargetSkeletalMesh=Target;
 Init.RetargeterAsset=Rig;
 Processor.Initialize(Init);
 if(!Processor.IsInitialized())return {};
 const FFrameRate Rate=Input->GetDataModel()->GetFrameRate();
 TArray<FPose> Frames;
 FBoot Left(B,TEXT("ankle_l")),Right(B,TEXT("ankle_r"));
 auto Append=[&](UAnimSequence* Seq,double Yaw,int32 Limit=MAX_int32){
  if(!Seq)return false;
  const auto* Data=Seq->GetDataModel();
  if(!Data||Data->GetFrameRate()!=Rate||!Data->IsValidBoneTrackName(TEXT("pelvis")))return false;
  Processor.OnPlaybackReset();
  const FTransform Offset(FRotator(0,Yaw,0));
  const double Angle=Seq->GetName().Contains(TEXT("Turn_045"))?(Seq->GetName().EndsWith(TEXT("_L"))?-45.:45.):0.;
  const int32 Count=FMath::Min(Data->GetNumberOfKeys(),Limit);
  TArray<FPose> Keys;
  Keys.SetNum(A.GetNum());
  for(int32 Bone=0;Bone<A.GetNum();++Bone){
   const auto Name=A.GetBoneName(Bone);
   if(Data->IsValidBoneTrackName(Name))Data->GetBoneTrackTransforms(Name,Keys[Bone]);
  }
  for(int32 F=0;F<Count;++F){
   FPose In=A.GetRefBonePose();
   for(int32 Bone=0;Bone<A.GetNum();++Bone){
    if(Keys[Bone].Num())In[Bone]=Keys[Bone][FMath::Min(F,Keys[Bone].Num()-1)];
    In[Bone].SetScale3D(FVector::OneVector);
    if(Bone)In[Bone]*=In[A.GetParentIndex(Bone)];
   }
   Processor.ApplySourceScaleToPose(In);
   FRetargetRunParameters Run;
   Run.SourceGlobalPose=&In;
   Run.DeltaTime=float(Rate.AsInterval());
   FPose Pose=Processor.RunRetargeter(Run);
   if(Pose.Num()!=B.GetNum())return false;
   for(auto& Joint:Pose)Joint*=Offset;
   // Align to the actual sole, keep clearance for a swinging foot, and
   // lower the pelvis slightly to keep both knee chains within reach.
   const double L=Left.Gap(Pose,NovaTread::L),R=Right.Gap(Pose,NovaTread::R);
   const double Floor=FMath::Min(L,R);
   for(auto& Joint:Pose)Joint.AddToTranslation({0.,0.,-.6-Floor});
   if(!Frames.Num()){
    Left.Stance=Pose[Left.Foot];
    Right.Stance=Pose[Right.Foot];
   }
   const auto Lead=Left.Goal(Pose,NovaTread::L,Yaw,Angle);
   const auto Trail=Right.Goal(Pose,NovaTread::R,Yaw,Angle);
   const double Drop=FMath::Max(Left.RequiredDrop(Pose,Lead),Right.RequiredDrop(Pose,Trail));
   for(auto& Joint:Pose)Joint.AddToTranslation({0.,0.,-Drop});
   FPose Local=Pose;
   for(int32 I=B.GetNum()-1;I>0;--I)Local[I]=Pose[I].GetRelativeTransform(Pose[B.GetParentIndex(I)]);
   auto Solve=[&](FBoot& Boot,const FTransform& Goal){
    Boot.Plant(Pose,Goal);
    for(int32 I:{Boot.Leg,Boot.Knee,Boot.Foot})Local[I]=Pose[I].GetRelativeTransform(Pose[B.GetParentIndex(I)]);
   };
   Solve(Left,Lead);
   Solve(Right,Trail);
   Frames.Add(MoveTemp(Local));
  }
  return Count>1;
 };
 if(!Append(Input,0.))return {};
 if(Result->GetName()==TEXT("Nova_Break_05")&&!Scratch(B,Frames))return {};
 const bool Turn=Clip.Contains(TEXT("Turn_045"));
 if(Turn){
  // A matched outward and return step keeps the idle facing stable. No
  // instantaneous rotation of the actor or of the skeletal mesh component.
  const bool LeftFirst=Clip.EndsWith(TEXT("_L"));
  const double Heading=LeftFirst?-45.:45.;
  const FString Other=Clip.LeftChop(1)+(LeftFirst?TEXT("R"):TEXT("L"));
  const FString Breath=Clip.StartsWith(TEXT("M_Relaxed_"))?TEXT("M_Relaxed_Stand_Idle_Loop"):TEXT("M_Neutral_Stand_Idle_Loop");
  if(!Append(ClipAsset(Breath),Heading,Rate.AsFrameNumber(2.6).Value)
     ||!Append(ClipAsset(Other),Heading))return {};
 }
 auto& Controller=Result->GetController();
 Controller.OpenBracket(FText::FromString(TEXT("Bake Nova title")),false);
 Controller.RemoveAllBoneTracks(false);
 Controller.SetFrameRate(Rate,false);
 Controller.SetNumberOfFrames(FFrameNumber(Frames.Num()-1),false);
 bool Ok=true;
 // The play graph adds virtual foot goals. Unreal reconstructs these from
 // ankle keys. Never write tracks for virtual bones into the title clips.
 for(int32 Bone=0;Bone<B.GetRawBoneNum();++Bone){
  TArray<FVector> Pos,Scale;
  TArray<FQuat> Rot;
  for(const auto& Pose:Frames){
   Pos.Add(Pose[Bone].GetTranslation());
   Rot.Add(Pose[Bone].GetRotation().GetNormalized());
   Scale.Add(Pose[Bone].GetScale3D());
  }
  const auto Name=B.GetBoneName(Bone);
  Ok=Controller.AddBoneCurve(Name,false)&&Controller.SetBoneTrackKeys(Name,Pos,Rot,Scale,false)&&Ok;
 }
 Controller.NotifyPopulated();
 Controller.CloseBracket(false);
 if(!Ok)return {};
 return FString::Printf(TEXT("%d,%d,%d,%d"),Frames.Num(),Rate.Numerator,Rate.Denominator,B.GetRawBoneNum());
}

bool UNovaTitle::BuildTitleGraph(UAnimBlueprint* Blueprint,UAnimSequence* Idle,USkeletalMesh* Target)
{
 using namespace NovaBake;
 if(!Blueprint||!Idle||!Target||Blueprint->ParentClass!=StaticClass())return false;
 for(UEdGraph* Graph:Blueprint->FunctionGraphs){
  TArray<UAnimGraphNode_Root*> Roots;
  Graph->GetNodesOfClass(Roots);
  if(Roots.Num()!=1)continue;
  TArray<UEdGraphNode*> Old;
  Graph->GetNodesOfClass(Old);
  for(auto* Node:Old)if(Node!=Roots[0])Graph->RemoveNode(Node);
  auto* Base=AddNode<UAnimGraphNode_SequencePlayer>(*Graph,-1540);
  Base->Node.SetSequence(Idle);
  Base->Node.SetLoopAnimation(true);
  auto* Slot=AddNode<UAnimGraphNode_Slot>(*Graph,-1230);
  Slot->Node.SlotName=TEXT("DefaultSlot");
  Slot->Node.bAlwaysUpdateSourcePose=true;
  auto* ToCS=AddNode<UAnimGraphNode_LocalToComponentSpace>(*Graph,-960);
  auto* Head=AddNode<UAnimGraphNode_LookAt>(*Graph,-720);
  Head->Node.BoneToModify.BoneName=TEXT("hood31");
  Head->Node.LookAtClamp=23.f;
  const auto& Ref=Target->GetRefSkeleton();
  const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(TEXT("hood31")));
  Head->Node.LookAt_Axis.Axis=Bind.InverseTransformVectorNoScale(FVector::ForwardVector);
  auto* Local=AddNode<UAnimGraphNode_ComponentToLocalSpace>(*Graph,-300);
  if(!Link(Base,Slot)||!Link(Slot,ToCS)||!Link(ToCS,Head)||!Link(Head,Local)||!Link(Local,Roots[0]))return false;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
  FKismetEditorUtilities::CompileBlueprint(Blueprint);
  return Blueprint->Status==BS_UpToDate||Blueprint->Status==BS_UpToDateWithWarnings;
 }
 return false;
}
#endif
