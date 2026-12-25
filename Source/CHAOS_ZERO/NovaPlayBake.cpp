#include "NovaPlay.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "AnimPose.h"
#include "AnimationBlueprintLibrary.h"
#include "PoseSearch/PoseSearchAnimNotifies.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_MotionMatching.h"
#include "AnimGraphNode_PoseSearchHistoryCollector.h"
#include "NovaWarp.h"
#include "AnimGraphNode_Slot.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "NovaTread.h"
#include "Retargeter/IKRetargetProcessor.h"
#include "Retargeter/IKRetargeter.h"
#include "UObject/Package.h"

namespace NovaPlayBake
{
using FPose=TArray<FTransform>;

// Measure the visible boot surface in source-key space. This never changes
// ankle, knee or foot rotations and does not pin a foot in world space.
template<size_t Count>
double FloorZ(const FTransform& Skin,const double (&Points)[Count][3])
{
 double MinZ=DBL_MAX;
 for(const auto& P:Points)MinZ=FMath::Min(MinZ,Skin.TransformPosition({P[0],P[1],P[2]}).Z);
 return MinZ;
}

bool Curve(IAnimationDataController& Controller,FName Name,const TArray<float>& Samples,FFrameRate Rate)
{
 const FAnimationCurveIdentifier Id(Name,ERawCurveTrackTypes::RCT_Float);
 TArray<FRichCurveKey> Keys;
 for(int32 I=0;I<Samples.Num();++I){
  auto& Key=Keys.Emplace_GetRef(float(I*Rate.AsInterval()),Samples[I]);
  Key.InterpMode=RCIM_Linear;
 }
 return Controller.AddCurve(Id,AACF_Editable,false)&&Controller.SetCurveKeys(Id,Keys,false);
}

TArray<float> BallSpeed(const TArray<FVector>& Points,FFrameRate Rate)
{
 TArray<float> Values;
 for(int32 I=0;I<Points.Num();++I){
  const int32 From=FMath::Max(I-1,0),To=FMath::Min(I+1,Points.Num()-1);
  Values.Add(float(FVector::Distance(Points[From],Points[To])*Rate.AsDecimal()/(To-From)));
 }
 return Values;
}

FTransform Bind(const FReferenceSkeleton& Ref,FName Name)
{
 return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name));
}

// Keep the complete approach/recovery trajectories for database indexing.
// Jump pools are selected by the capsule's vertical phase at runtime.
void Crop(const FString& Name,const FPose& Root,FFrameRate Rate,int32& First,int32& Last)
{
 if(Root.Num()!=Last+1||Name.Contains(TEXT("_Loop")))return;
 auto Ticks=[&](double Seconds){return Rate.AsFrameNumber(Seconds).Value;};
 auto Point=[&](int32 I){return Root[FMath::Clamp(I,0,Root.Num()-1)].GetLocation();};
 const int32 End=Last;
 if(Name.Contains(TEXT("Jump_"))){
  const bool Start=Name.Contains(TEXT("_Start_"));
  int32 Contact=Start?0:End;
  const int32 Advance=Start?1:-1;
  const double Baseline=Point(Contact).Z;
  while(Contact>=0&&Contact<=End&&FMath::Abs(Point(Contact).Z-Baseline)<1.)Contact+=Advance;
  // Some clips have a flat root throughout. Keep those intact if no
  // takeoff or landing can be identified from the source trajectory.
  if(Contact<0||Contact>End)return;
  First=FMath::Max(0,Contact-Ticks(Start?.25:.1));
  Last=FMath::Min(End,Contact+Ticks(Start?.24:.5));
 }
 if(Last-First<Ticks(.25)){First=0;Last=End;}
}

template<typename T> T* Add(UEdGraph& Graph,int32 X)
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

bool Socket(USkeleton* Skeleton,FName Name,FName Bone)
{
 if(Skeleton->GetReferenceSkeleton().FindBoneIndex(Bone)==INDEX_NONE)return false;
 if(const auto* Existing=Skeleton->FindSocket(Name))return Existing->BoneName==Bone;
 auto* NewSocket=NewObject<USkeletalMeshSocket>(Skeleton,NAME_None,RF_Transactional);
 NewSocket->SocketName=Name;
 NewSocket->BoneName=Bone;
 Skeleton->Sockets.Add(NewSocket);
 Skeleton->MarkPackageDirty();
 return true;
}

bool AddFootTarget(USkeleton* Skeleton,FName Name,FName Ankle)
{
 for(const FVirtualBone& Bone:Skeleton->GetVirtualBones())
  if(Bone.VirtualBoneName==Name)return Bone.TargetBoneName==Ankle&&Bone.SourceBoneName==TEXT("base31");
 return Skeleton->AddNewNamedVirtualBone(TEXT("base31"),Ankle,Name);
}
}

FString UNovaPlay::BakePlayClip(UAnimSequence* Input,UAnimSequence* Result,USkeletalMesh* Source,
 USkeletalMesh* Target,UIKRetargeter* Rig)
{
 using namespace NovaPlayBake;
 if(!IsRunningCommandlet()||!Input||!Result||!Source||!Target||!Rig||Result->GetSkeleton()!=Target->GetSkeleton())return {};
 const auto* Data=Input->GetDataModel();
 if(!Data||!Data->IsValidBoneTrackName(TEXT("pelvis"))||!Data->IsValidBoneTrackName(TEXT("root")))return {};
 const auto& A=Source->GetRefSkeleton();
 const auto& B=Target->GetRefSkeleton();
 const FFrameRate Rate=Data->GetFrameRate();
 const int32 SourceCount=Data->GetNumberOfKeys();
 if(SourceCount<2||!Rate.IsValid()||A.GetBoneName(0)!=TEXT("root")||B.GetBoneName(0)!=TEXT("base31"))return {};

 FIKRetargetProcessor Processor;
 FRetargetInitParameters Init;
 Init.SourceSkeletalMesh=Source;
 Init.TargetSkeletalMesh=Target;
 Init.RetargeterAsset=Rig;
 Processor.Initialize(Init);
 if(!Processor.IsInitialized())return {};

 // Use the same source-mesh pose evaluation as UE's retarget frame
 // evaluator. Reading raw local tracks here bypasses skeleton retargeting.
 FAnimPoseEvaluationOptions Options;
 Options.OptionalSkeletalMesh=Source;
 Options.bExtractRootMotion=false;
 Options.bIncorporateRootMotionIntoPose=true;
 FPose RootKeys;
 Data->GetBoneTrackTransforms(TEXT("root"),RootKeys);
 TArray<FPose> Frames;
 const int32 BallL=A.FindBoneIndex(TEXT("ball_l")),BallR=A.FindBoneIndex(TEXT("ball_r"));
 const int32 AnkleL=B.FindBoneIndex(TEXT("ankle_l")),AnkleR=B.FindBoneIndex(TEXT("ankle_r"));
 if(BallL<0||BallR<0||AnkleL<0||AnkleR<0||RootKeys.IsEmpty())return {};
 int32 First=0,Last=SourceCount-1;
 const bool FullGAS=Result->GetOutermost()->GetName().StartsWith(TEXT("/Game/Zero/GAS5/"));
 if(!FullGAS)Crop(Input->GetName(),RootKeys,Rate,First,Last);
 int32 Count=Last-First+1;
 const auto InverseL=Bind(B,TEXT("ankle_l")).Inverse(),InverseR=Bind(B,TEXT("ankle_r")).Inverse();
 // UAnimSequence::ExtractRootMotionFromRange removes the reference root
 // before taking the delta. Nova's imported root has FBX bone roll.
 // Conjugate into that basis, preserving an identity locked root at t=0.
 const FTransform BindRoot=Result->GetSkeleton()->GetReferenceSkeleton().GetRefBonePose()[0];
 const FTransform InverseBind=BindRoot.Inverse();
 const double Scale=Bind(B,TEXT("hips31")).GetLocation().Z/Bind(A,TEXT("pelvis")).GetLocation().Z;
 TArray<FVector> Left,Right;
 TArray<float> Angle;
 TArray<FVector2D> SourceHeight,FootHeight;
 TArray<FTransform> Targets[2];
 TArray<bool> Crossover;
 double Heading=0.;
 const bool Turn=Input->GetName().Contains(TEXT("Stand_Turn_"));
 const bool Jump=Input->GetName().Contains(TEXT("Jump_"));
 const bool Takeoff=Jump&&Input->GetName().Contains(TEXT("_Start_"));
 const int32 HeelL=A.FindBoneIndex(TEXT("foot_l")),HeelR=A.FindBoneIndex(TEXT("foot_r"));
 const int32 KneeL=B.FindBoneIndex(TEXT("knee_l")),KneeR=B.FindBoneIndex(TEXT("knee_r"));
 if(HeelL<0||HeelR<0||KneeL<0||KneeR<0)return {};
 // Project Manny's ankle and metatarsal pivots to the bind ground once.
 // The resulting sole markers live in two different bone spaces. A pitched
 // ankle no longer subtracts the same vertical radius as a flat shoe.
 const FTransform Ground=A.GetRefBonePose()[0];
 const FVector GroundUp=Ground.GetUnitAxis(EAxis::Z);
 auto SoleMarker=[&](int32 Bone){
  const auto Joint=FAnimationRuntime::GetComponentSpaceTransformRefPose(A,Bone);
  const FVector Point=Joint.GetLocation();
  const double Height=(Point-Ground.GetLocation())|GroundUp;
  return Joint.InverseTransformPosition(Point-Height*GroundUp);
 };
 const FVector HeelLocal[]={SoleMarker(HeelL),SoleMarker(HeelR)};
 const FVector BallLocal[]={SoleMarker(BallL),SoleMarker(BallR)};
 for(int32 F=First;F<=Last;++F){
  FPose Pose=A.GetRefBonePose();
  const auto& Root=RootKeys[FMath::Min(F,RootKeys.Num()-1)];
  // Strip the source root before retargeting. The movement component owns
  // translation and yaw. Unwrap past 180 degrees for continuous step turns.
  const double Yaw=(Root.GetRotation()*RootKeys[First].GetRotation().Inverse()).Rotator().Yaw;
  Heading+=FMath::FindDeltaAngleDegrees(Heading,Yaw);
  Angle.Add(float(Heading));
  FAnimPose Evaluated;
  UAnimPoseExtensions::GetAnimPoseAtFrame(Input,F,Options,Evaluated);
  for(int32 Bone=1;Bone<A.GetRawBoneNum();++Bone){
   Pose[Bone]=UAnimPoseExtensions::GetBonePose(Evaluated,A.GetBoneName(Bone),EAnimPoseSpaces::Local);
   Pose[Bone].SetScale3D(FVector::OneVector);
   Pose[Bone]*=Pose[A.GetParentIndex(Bone)];
  }
  // Ground travels with the authored root. Evaluate in the stripped root
  // frame, so jump height is applied by CharacterMovement only once.
  const FVector BallSole[]={Pose[BallL].TransformPosition(BallLocal[0]),
                            Pose[BallR].TransformPosition(BallLocal[1])};
  auto LiftAt=[&](int32 Side,int32 Heel){
   const FVector HeelSole=Pose[Heel].TransformPosition(HeelLocal[Side]);
   const double Front=(BallSole[Side]-Ground.GetLocation())|GroundUp;
   const double Back=(HeelSole-Ground.GetLocation())|GroundUp;
   // Resolve source sole penetration against the ground, leaving any
   // positive clearance intact. No lock threshold or velocity heuristic.
   return Scale*FMath::Max(0.,FMath::Min(Front,Back));
  };
  SourceHeight.Emplace(LiftAt(0,HeelL),LiftAt(1,HeelR));
  // Foot Placement's Manual mode expects absolute ball speed including
  // displacement of the authored root. Each side has an independent curve.
  const auto Original=Pose[0].Inverse()*Root;
  Left.Add(Original.TransformPosition(BallSole[0])*Scale);
  Right.Add(Original.TransformPosition(BallSole[1])*Scale);
  Processor.ApplySourceScaleToPose(Pose);
  FRetargetRunParameters Run;
  Run.SourceGlobalPose=&Pose;
  Run.DeltaTime=float(Rate.AsInterval());
  FPose Output=Processor.RunRetargeter(Run);
  if(Output.Num()<B.GetRawBoneNum())return {};
  // Carry the two independent GAS contact trajectories into the existing
  // foot targets. Preserve each boot's own tread depth and local roll.
  Targets[0].Add(Output[AnkleL]);
  Targets[1].Add(Output[AnkleR]);
  FootHeight.Emplace(FloorZ(InverseL*Output[AnkleL],NovaTread::L),
                     FloorZ(InverseR*Output[AnkleR],NovaTread::R));
  Crossover.Add(Output[KneeR].GetLocation().X>Output[KneeL].GetLocation().X);
  // base31 has no skin weights. Keep its up axis vertical for the IK
  // ground plane, and express the hips relative to this in-place root.
  Output[0]=FTransform::Identity;
  for(int32 I=B.GetRawBoneNum()-1;I>0;--I)
   Output[I]=Output[I].GetRelativeTransform(Output[B.GetParentIndex(I)]);
  // Reattach the authored trajectory *after* converting every child to
  // local space. Native indexing and warping read this root displacement.
  // IgnoreRootMotion extracts it at playback without moving the capsule.
  const FVector Delta=(Root.GetTranslation()-RootKeys[First].GetTranslation())*Scale;
  Output[0]=BindRoot*FTransform(FRotator(0.,Heading,0.),Delta)*InverseBind;
  Frames.Add(MoveTemp(Output));
 }
 if(Turn&&!FullGAS){
  // Root yaw settles before the trailing foot is lifted. Cut only the quiet
  // tail after both source feet finish, retaining time for the montage fade.
  const auto L=BallSpeed(Left,Rate),R=BallSpeed(Right,Rate);
  int32 Moving=Count-1;
  while(Moving>0&&L[Moving]<3.f&&R[Moving]<3.f&&FMath::Abs(Angle[Moving]-Angle.Last())<.1f)--Moving;
  Last=FMath::Min(Last,First+Moving+Rate.AsFrameNumber(.2).Value);
  Count=Last-First+1;
  Frames.SetNum(Count);
  Angle.SetNum(Count);
  Left.SetNum(Count);
  Right.SetNum(Count);
  Heading=Angle.Last();
 }
 const double Seconds=(Count-1)*Rate.AsInterval();
 const auto Travel=RootKeys[FMath::Min(Last,RootKeys.Num()-1)].GetLocation()-RootKeys[First].GetLocation();
 const float Speed=float(Travel.Size2D()*Scale/Seconds);
 if(!FMath::IsFinite(Speed))return {};
 // Keep the support height and flight authored in GAS. Don't snap a
 // swinging heel down to support the whole body. Native FootPlacement
 // still owns world-space locking and LegIK solves on the visible mesh.
 const auto SpeedL=BallSpeed(Left,Rate),SpeedR=BallSpeed(Right,Rate);
 double MeanLift=0.;
 for(int32 I=0;I<Count;++I){
  const double KeyLift=FMath::Min(SourceHeight[I].X,SourceHeight[I].Y)-FMath::Min(FootHeight[I].X,FootHeight[I].Y);
  if(!FMath::IsFinite(KeyLift))return {};
  MeanLift+=KeyLift/Count;
  for(int32 Bone=1;Bone<B.GetRawBoneNum();++Bone)
   if(B.GetParentIndex(Bone)==0)Frames[I][Bone].AddToTranslation({0.,0.,KeyLift});
  for(int32 Side=0;Side<2;++Side){
   const double Delta=SourceHeight[I][Side]-FootHeight[I][Side];
   Targets[Side][I].AddToTranslation({0.,0.,Delta});
  }
 }
 auto& Controller=Result->GetController();
 Result->bEnableRootMotion=true;
 Result->RootMotionRootLock=ERootMotionRootLock::AnimFirstFrame;
 Result->bForceRootLock=true;
 Controller.OpenBracket(FText::FromString(TEXT("Bake Nova locomotion")),false);
 Controller.RemoveAllBoneTracks(false);
 Controller.RemoveAllCurvesOfType(ERawCurveTrackTypes::RCT_Float,false);
 Controller.SetFrameRate(Rate,false);
 Controller.SetNumberOfFrames(FFrameNumber(Count-1),false);
 bool Ok=true;
 for(int32 Bone=0;Bone<B.GetRawBoneNum();++Bone){
  TArray<FVector> Pos,Scales;
  TArray<FQuat> Rot;
  for(const auto& Frame:Frames){
   const FTransform& Local=Frame[Bone];
   Pos.Add(Local.GetTranslation());
   Rot.Add(Local.GetRotation().GetNormalized());
   Scales.Add(Local.GetScale3D());
  }
  const auto Name=B.GetBoneName(Bone);
  Ok=Controller.AddBoneCurve(Name,false)&&Controller.SetBoneTrackKeys(Name,Pos,Rot,Scales,false)&&Ok;
 }
 for(int32 Side=0;Side<2;++Side){
  const FName Name(Side?TEXT("VB NovaFoot_R"):TEXT("VB NovaFoot_L"));
  TArray<FVector> Pos,Scales;
  TArray<FQuat> Rot;
  for(int32 I=0;I<Count;++I){
   Pos.Add(Targets[Side][I].GetTranslation());
   Rot.Add(Targets[Side][I].GetRotation().GetNormalized());
   Scales.Add(FVector::OneVector);
  }
  Ok=Controller.AddBoneCurve(Name,false)&&Controller.SetBoneTrackKeys(Name,Pos,Rot,Scales,false)&&Ok;
 }
 Ok=Curve(Controller,TEXT("GaitCmSec"),{Speed},Rate)&&Ok;
 Ok=Curve(Controller,TEXT("TurnYaw"),Angle,Rate)&&Ok;
 Ok=Curve(Controller,TEXT("BallSpeed_L"),SpeedL,Rate)&&Ok;
 Ok=Curve(Controller,TEXT("BallSpeed_R"),SpeedR,Rate)&&Ok;
 const bool Flight=Takeoff||Input->GetName().Contains(TEXT("Jump_Loop"));
 Ok=Curve(Controller,TEXT("DisableFootPlacement"),{Flight?1.f:0.f},Rate)&&Ok;
 Controller.NotifyPopulated();
 Controller.CloseBracket(false);
 if(!Ok)return {};
 // GAS contains genuine crossover steps. Flag such passages at indexing
 // time instead of steering a playing knee. Keep looping tracks continuous.
 const FName Track(TEXT("NovaSearch"));
 if(Result->AnimNotifyTracks.ContainsByPredicate([&](const auto& T){return T.TrackName==Track;}))
  UAnimationBlueprintLibrary::RemoveAnimationNotifyTrack(Result,Track);
 if(!Jump&&!Turn&&!Result->bLoop&&Crossover.Contains(true)){
  UAnimationBlueprintLibrary::AddAnimationNotifyTrack(Result,Track);
  for(int32 I=0;I<Count;){
   if(!Crossover[I]){++I;continue;}
   const int32 Begin=I;
   while(I<Count&&Crossover[I])++I;
   const int32 End=FMath::Min(Count-1,I);
   if(End>Begin&&!UAnimationBlueprintLibrary::AddAnimationNotifyStateEvent(Result,Track,
     float(Begin*Rate.AsInterval()),float((End-Begin)*Rate.AsInterval()),
     UAnimNotifyState_PoseSearchExcludeFromDatabase::StaticClass()))return {};
  }
 }
 return FString::Printf(TEXT("%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d"),Count,Rate.Numerator,Rate.Denominator,
  B.GetRawBoneNum(),Speed,Heading,MeanLift,Travel.X,Travel.Y,Scale,First,Last,SourceCount);
}

// Blender authored, track-major local keys. Keep translations and bone
// lengths from the native reference skeleton. No runtime joint solving.
bool UNovaPlay::BakeHandKeys(UAnimSequence* Result,USkeletalMesh* Target,const TArray<FName>& Tracks,const TArray<FQuat>& Keys,const TArray<FVector>& PelvisKeys)
{
 const bool Full=!PelvisKeys.IsEmpty();
 const int32 Count=Full?120:6;
 if(Full&&(!Tracks.Contains(TEXT("hips31"))||PelvisKeys.Num()!=Count))return false;
 for(const auto& P:PelvisKeys)if(P.ContainsNaN()||P.Size()>350.)return false;
 if(!IsRunningCommandlet()||!Result||!Target||Tracks.IsEmpty()||Keys.Num()!=Tracks.Num()*Count||
    Result->GetSkeleton()!=Target->GetSkeleton())return false;
 const auto& Ref=Target->GetRefSkeleton();
 TSet<FName> Seen;
 for(FName Name:Tracks){
  if(Seen.Contains(Name)||Ref.FindBoneIndex(Name)==INDEX_NONE)return false;
  Seen.Add(Name);
 }
 for(const auto& Key:Keys)if(Key.ContainsNaN()||!Key.IsNormalized())return false;
 auto& Controller=Result->GetController();
 Controller.OpenBracket(FText::FromString(TEXT("Nova hand keys")),false);
 Controller.RemoveAllBoneTracks(false);
 Controller.RemoveAllCurvesOfType(ERawCurveTrackTypes::RCT_Float,false);
 Controller.SetNumberOfFrames(FFrameNumber(3),false);
 const FFrameRate Rate(Full?30:10,1);
 Controller.SetFrameRate(Rate,false);
 Controller.SetNumberOfFrames(FFrameNumber(Count-1),false);
 bool Ok=true;
 for(int32 Track=0;Track<Tracks.Num();++Track){
  const auto Name=Tracks[Track];
  const auto& Bind=Ref.GetRefBonePose()[Ref.FindBoneIndex(Name)];
  TArray<FVector> Pos,Scales;
  TArray<FQuat> Rot;
  for(int32 Key=0;Key<Count;++Key){
   Pos.Add(Full&&Name==TEXT("hips31")?PelvisKeys[Key]:Bind.GetTranslation());
   Scales.Add(Bind.GetScale3D());
   Rot.Add(Keys[Track*Count+Key]);
  }
  Ok=Controller.AddBoneCurve(Name,false)&&Controller.SetBoneTrackKeys(Name,Pos,Rot,Scales,false)&&Ok;
 }
 Controller.NotifyPopulated();
 Controller.CloseBracket(false);
 return Ok;
}

bool UNovaPlay::BuildPlayGraph(UAnimBlueprint* Blueprint,UAnimSequence* Idle,USkeletalMesh* Target)
{
 using namespace NovaPlayBake;
 if(!IsRunningCommandlet()||!Blueprint||!Idle||!Target||Blueprint->ParentClass!=StaticClass())return false;
 auto* Skeleton=Target->GetSkeleton();
 if(!Skeleton||!Socket(Skeleton,TEXT("Pouch_R"),TEXT("hips31"))
    ||!Socket(Skeleton,TEXT("Grip_Stone"),TEXT("palm_r"))||!Socket(Skeleton,TEXT("Grip_Boomerang"),TEXT("palm_r"))
    ||!Socket(Skeleton,TEXT("Grip_Bow"),TEXT("palm_l"))||!Socket(Skeleton,TEXT("Grip_Sling"),TEXT("palm_l")))return false;
 const FName Feet[2]={TEXT("ankle_l"),TEXT("ankle_r")};
 const FName Goals[2]={TEXT("VB NovaFoot_L"),TEXT("VB NovaFoot_R")};
 for(int32 I=0;I<2;++I)if(!AddFootTarget(Skeleton,Goals[I],Feet[I]))return false;
 for(UEdGraph* Graph:Blueprint->FunctionGraphs){
  TArray<UAnimGraphNode_Root*> Roots;
  Graph->GetNodesOfClass(Roots);
  if(Roots.Num()!=1)continue;
  TArray<UEdGraphNode*> Old;
  Graph->GetNodesOfClass(Old);
  for(auto* Node:Old)if(Node!=Roots[0])Graph->RemoveNode(Node);
  // Configure before pins are allocated so graph defaults follow the node.
  FGraphNodeCreator<UAnimGraphNode_MotionMatching> Creator(*Graph);
  auto* Base=Creator.CreateNode(false);
  Base->NodePosX=-2840;
  const auto* Field=FindFProperty<FStructProperty>(Base->GetClass(),TEXT("Node"));
  if(!Field||Field->Struct!=FAnimNode_MotionMatching::StaticStruct())return false;
  auto* Search=Field->ContainerPtrToValuePtr<FAnimNode_MotionMatching>(Base);
  // MotionMatching's editable properties are private on the UE node.
  auto* Blend=FindFProperty<FFloatProperty>(Field->Struct,TEXT("BlendTime"));
  auto* Throttle=FindFProperty<FFloatProperty>(Field->Struct,TEXT("SearchThrottleTime"));
  auto* Rate=FindFProperty<FStructProperty>(Field->Struct,TEXT("PlayRate"));
  if(!Blend||!Throttle||!Rate||Rate->Struct!=TBaseStructure<FFloatInterval>::Get())return false;
  Blend->SetPropertyValue_InContainer(Search,.16f);
  Throttle->SetPropertyValue_InContainer(Search,0.f);
  *Rate->ContainerPtrToValuePtr<FFloatInterval>(Search)=FFloatInterval(.82f,1.26f);
  Creator.Finalize();
  FGraphNodeCreator<UAnimGraphNode_PoseSearchHistoryCollector> Capture(*Graph);
  auto* History=Capture.CreateNode(false);
  History->NodePosX=-2380;
  const auto* HistoryField=FindFProperty<FStructProperty>(History->GetClass(),TEXT("Node"));
  if(!HistoryField||HistoryField->Struct!=FAnimNode_PoseSearchHistoryCollector::StaticStruct())return false;
  auto* Log=HistoryField->ContainerPtrToValuePtr<FAnimNode_PoseSearchHistoryCollector>(History);
  Log->bGenerateTrajectory=true;
  Log->PoseCount=16;
  Log->SamplingInterval=1.f/30.f;
  Log->TrajectoryHistoryCount=16;
  Log->TrajectoryPredictionCount=10;
  Log->PredictionSamplingInterval=.1f;
  for(auto* Name:{TEXT("hips31"),TEXT("ankle_l"),TEXT("ankle_r")})
   Log->CollectedBones.AddDefaulted_GetRef().BoneName=Name;
  Capture.Finalize();
  // A separate group prevents a turn, landing or stop from cancelling
  // the arm pose. Only the two arm branches inherit the authored keys.
  const FName UpperSlot(TEXT("Hands44"));
  if(Skeleton->GetSlotGroupName(UpperSlot)!=TEXT("NovaArms")){
   Skeleton->SetSlotGroupName(UpperSlot,TEXT("NovaArms"));
   Skeleton->MarkPackageDirty();
  }
  auto* Hands=Add<UAnimGraphNode_Slot>(*Graph,-1750);
  Hands->NodePosY=370;
  Hands->Node.SlotName=UpperSlot;
  auto* Layer=Add<UAnimGraphNode_LayeredBoneBlend>(*Graph,-1520);
  if(Skeleton->GetSlotGroupName(TEXT("FullBody44"))!=TEXT("NovaActions")){
   Skeleton->SetSlotGroupName(TEXT("FullBody44"),TEXT("NovaActions"));
   Skeleton->MarkPackageDirty();
  }
  auto* ActionSlot=Add<UAnimGraphNode_Slot>(*Graph,60);
  ActionSlot->Node.SlotName=TEXT("FullBody44");
  ActionSlot->Node.bAlwaysUpdateSourcePose=true;
  if(Layer->Node.LayerSetup.Num()!=1||Layer->Node.BlendWeights.Num()!=1)return false;
  Layer->Node.BlendWeights[0]=1.f;
  for(const auto* Name:{TEXT("arm_l"),TEXT("arm_r")}){
   FBranchFilter& Branch=Layer->Node.LayerSetup[0].BranchFilters.AddDefaulted_GetRef();
   Branch.BoneName=Name;
   Branch.BlendDepth=1;
  }
  if(!Link(Base,History)||!Link(History,Layer))return false;
  bool Connected=false;
  for(auto* Input:Layer->Pins)if(Input->Direction==EGPD_Input&&Input->LinkedTo.IsEmpty()){
   for(auto* Output:Hands->Pins)if(Output->Direction==EGPD_Output&&Input->PinType==Output->PinType)
    Connected=Hands->GetSchema()->TryCreateConnection(Output,Input);
  }
  if(!Connected||!NovaWarp::Connect(*Graph,*Target,Layer,ActionSlot)||!Link(ActionSlot,Roots[0]))return false;
  Roots[0]->NodePosX=ActionSlot->NodePosX+300;
  FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
  FKismetEditorUtilities::CompileBlueprint(Blueprint);
  if(Blueprint->Status!=BS_UpToDate&&Blueprint->Status!=BS_UpToDateWithWarnings)return false;
  const auto* Class=IAnimClassInterface::GetFromClass(Blueprint->GeneratedClass);
  if(!Class)return false;
  int32 Matches=0,Histories=0;
  for(const auto* Prop:Class->GetAnimNodeProperties()){
   if(Prop->Struct==FAnimNode_MotionMatching::StaticStruct())++Matches;
   if(Prop->Struct==FAnimNode_PoseSearchHistoryCollector::StaticStruct()){
    const auto* Node=Prop->ContainerPtrToValuePtr<FAnimNode_PoseSearchHistoryCollector>(Blueprint->GeneratedClass->GetDefaultObject());
    if(!Node->bGenerateTrajectory||Node->CollectedBones.Num()!=3)return false;
    ++Histories;
   }
  }
  return Matches==1&&Histories==1&&NovaWarp::Validate(*Blueprint);
 }
 return false;
}
#endif
