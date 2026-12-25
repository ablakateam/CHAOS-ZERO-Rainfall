// Offline Nova authoring pass. No registration in a packaged game.
#if WITH_EDITOR
#include "CoreMinimal.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ReferenceSkeleton.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace NovaPhysics40
{
struct FSegment40
{
 FName Bone;
 int Parent;
 FVector A,B;
 float Radius,Mass,Swing1,Swing2,Twist,Bend;
};

static bool Author()
{
 if(!IsRunningCommandlet()||!FParse::Param(FCommandLine::Get(),TEXT("ZeroNovaPhysics40")))return false;
 const FString Path=TEXT("/Game/Zero/Kit/PA_Nova40");
 auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Zero/Kit/SK_Nova40.SK_Nova40"));
 if(!Mesh||Mesh->GetLODNum()<1)return false;
 if(Mesh->GetPhysicsAsset()&&Mesh->GetPhysicsAsset()->GetOutermost()->GetName()!=Path)return false;
 const auto& Ref=Mesh->GetRefSkeleton();
 TArray<FTransform> Pose=Ref.GetRefBonePose();
 TMap<FName,FTransform> Bind;
 for(int I=0;I<Pose.Num();++I){
  const int Parent=Ref.GetParentIndex(I);
  if(Parent!=INDEX_NONE)Pose[I]=Pose[I]*Pose[Parent];
  Bind.Add(Ref.GetBoneName(I),Pose[I]);
 }
 // Derive axes and distances from the imported component-space rest pose.
 const auto Point=[&](FName Name){return Bind.FindChecked(Name).GetLocation();};
 for(const TCHAR* Name:{TEXT("hips31"),TEXT("back31"),TEXT("chest31"),TEXT("hood31"),TEXT("crown31")})
  if(!Bind.Contains(FName(Name)))return false;
 for(const FString& Side:{FString(TEXT("_l")),FString(TEXT("_r"))})
  for(const TCHAR* Stem:{TEXT("leg"),TEXT("knee"),TEXT("ankle"),TEXT("sole"),TEXT("arm"),TEXT("elbow"),TEXT("palm"),TEXT("middle_pad")})
   if(!Bind.Contains(FName(*(FString(Stem)+Side))))return false;
 const FVector Hip=Point(TEXT("hips31")),Back=Point(TEXT("back31")),Chest=Point(TEXT("chest31"));
 const FVector Neck=Point(TEXT("hood31")),Top=Point(TEXT("crown31"));
 const FVector Up=(Top-Hip).GetSafeNormal();
 const FVector Across=(Point(TEXT("arm_l"))-Point(TEXT("arm_r"))).GetSafeNormal();
 if(FVector::Distance(Hip,Top)<75.||FVector::Distance(Hip,Top)>95.)return false;
 TArray<FSegment40> Parts;
 const auto Add=[&](FName Name,int Parent,FVector A,FVector B,float R,float Kg,float S1,float S2,float T,float Bend=0.f){
  return Parts.Add(FSegment40{Name,Parent,A,B,R,Kg,S1,S2,T,Bend});
 };
 const int Pelvis=Add(TEXT("hips31"),-1,Hip+Up*4.-Across*7.,Hip+Up*4.+Across*7.,9.f,10.f,0,0,0);
 const int Waist=Add(TEXT("back31"),Pelvis,Back-Up*3.,Back+Up*6.,9.7f,7.f,16,22,18);
 const int Rib=Add(TEXT("chest31"),Waist,Chest+Up*5.-Across*6.,Chest+Up*5.+Across*6.,11.f,14.f,18,23,20);
 Add(TEXT("hood31"),Rib,Neck+Up*8.,Top-Up*9.5,9.f,5.f,32,38,48);
 for(const FString& Side:{FString(TEXT("_l")),FString(TEXT("_r"))}){
  const auto Bone=[&](const TCHAR* Stem){return FName(*(FString(Stem)+Side));};
  const auto P=[&](const TCHAR* Stem){return Point(Bone(Stem));};
  const auto Limb=[&](const TCHAR* Stem,const TCHAR* End,int Parent,float R,float Kg,float S1,float S2,float Twist,float Bend=0.f){
   const FVector A=P(Stem),B=P(End),Dir=(B-A).GetSafeNormal();
   return Add(Bone(Stem),Parent,A+Dir*(R*.8),B-Dir*(R*.8),R,Kg,S1,S2,Twist,Bend);
  };
  const int Thigh=Limb(TEXT("leg"),TEXT("knee"),Pelvis,7.7f,7.4f,42,65,33,-20);
  const int Shin=Limb(TEXT("knee"),TEXT("ankle"),Thigh,5.8f,3.4f,6,63,10,57);
  const FVector Ankle=P(TEXT("ankle")),Toe=P(TEXT("sole"));
  const FVector Forward=FVector::VectorPlaneProject(Toe-Ankle,Up).GetSafeNormal();
  const FVector Heel=Ankle+Up*((Toe-Ankle).Dot(Up)+4.6);
  Add(Bone(TEXT("ankle")),Shin,Heel-Forward*2.,Toe+Up*4.6,4.6f,1.1f,18,33,15);
  const int Arm=Limb(TEXT("arm"),TEXT("elbow"),Rib,5.6f,2.1f,78,83,58);
  const int Fore=Limb(TEXT("elbow"),TEXT("palm"),Arm,4.5f,1.3f,7,65,24,-56);
  Limb(TEXT("palm"),TEXT("middle_pad"),Fore,3.8f,.55f,26,45,34);
 }
 for(const auto& S:Parts){
  const auto& T=Bind.FindChecked(S.Bone);
  if(!T.GetScale3D().Equals(FVector::OneVector,.01)||T.ContainsNaN()||FVector::Distance(S.A,S.B)<1.){
   UE_LOG(LogTemp,Error,TEXT("Nova physics invalid segment %s scale %s"),*S.Bone.ToString(),*T.GetScale3D().ToString());
   return false;
  }
 }
 UPhysicsAsset* PA=nullptr;
 if(FPackageName::DoesPackageExist(Path)){
  PA=LoadObject<UPhysicsAsset>(nullptr,*(Path+TEXT(".PA_Nova40")));
  if(!PA)return false;
  PA->GetOutermost()->FullyLoad();
 }else{
  PA=NewObject<UPhysicsAsset>(CreatePackage(*Path),TEXT("PA_Nova40"),RF_Public|RF_Standalone|RF_Transactional);
 }
 PA->Modify();
 PA->SkeletalBodySetups.Reset();
 PA->ConstraintSetup.Reset();
 PA->CollisionDisableTable.Reset();
 PA->EditorBodyFlags.Reset();
 PA->SolverType=EPhysicsAssetSolverType::World;
 PA->PreviewSkeletalMesh=Mesh;
 FString Rows=TEXT("id,bone,parent,ax,ay,az,bx,by,bz,radius_cm,mass_kg,swing1,swing2,twist,bend_deg,disabled_previous_ids\n");
 for(int I=0;I<Parts.Num();++I){
  const auto& S=Parts[I];
  const auto& T=Bind.FindChecked(S.Bone);
  auto* Body=NewObject<USkeletalBodySetup>(PA,NAME_None,RF_Transactional);
  Body->BoneName=S.Bone;
  Body->PhysicsType=PhysType_Default;
  Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
  Body->bConsiderForBounds=true;
  auto& Instance=Body->DefaultInstance;
  Instance.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics,false);
  Instance.SetMassOverride(S.Mass,true);
  Instance.LinearDamping=.08f;
  Instance.AngularDamping=.9f;
  Instance.bUseCCD=true;
  // Shape inertia is calculated from the capsule and mass by the engine.
  auto& Capsule=Body->AggGeom.SphylElems.AddDefaulted_GetRef();
  Capsule.Center=T.InverseTransformPosition((S.A+S.B)*.5);
  Capsule.Rotation=FRotationMatrix::MakeFromZ(T.InverseTransformVectorNoScale(S.B-S.A)).Rotator();
  Capsule.Radius=S.Radius;
  Capsule.Length=float(FVector::Distance(S.A,S.B));
  PA->SkeletalBodySetups.Add(Body);
  PA->EditorBodyFlags.Add(0);
  if(S.Parent!=INDEX_NONE){
   const auto& Other=Parts[S.Parent];
   const auto& ParentTM=Bind.FindChecked(Other.Bone);
   auto* Joint=NewObject<UPhysicsConstraintTemplate>(PA,NAME_None,RF_Transactional);
   auto& C=Joint->DefaultInstance;
   C.JointName=C.ConstraintBone1=S.Bone;
   C.ConstraintBone2=Other.Bone;
   // Same anatomical pivot in both bone spaces. X follows the limb, Y is
   // transverse. Bias the flexion arc to resist hinge hyperextension.
   const FVector LongAxis=I<4?Up:(S.B-S.A).GetSafeNormal();
   const FQuat Axes=FRotationMatrix::MakeFromXY(LongAxis,Across).ToQuat();
   const FQuat Offset(Axes.GetAxisY(),FMath::DegreesToRadians(double(S.Bend)));
   C.SetRefFrame(EConstraintFrame::Frame1,FTransform(T.GetRotation().Inverse()*Axes,FVector::ZeroVector));
   C.SetRefFrame(EConstraintFrame::Frame2,FTransform(ParentTM.GetRotation().Inverse()*Offset*Axes,
    ParentTM.InverseTransformPosition(T.GetLocation())));
   C.SetLinearLimits(LCM_Locked,LCM_Locked,LCM_Locked,0.f);
   C.SetAngularSwing1Limit(ACM_Limited,S.Swing1);
   C.SetAngularSwing2Limit(ACM_Limited,S.Swing2);
   C.SetAngularTwistLimit(ACM_Limited,S.Twist);
   C.SetDisableCollision(true);
   Joint->UpdateProfileInstance();
   PA->ConstraintSetup.Add(Joint);
  }
  FString Disabled;
  for(int J=0;J<I;++J){
   const auto& Prev=Parts[J];
   FVector X,Y;
   FMath::SegmentDistToSegmentSafe(S.A,S.B,Prev.A,Prev.B,X,Y);
   if(S.Parent==J||FVector::Distance(X,Y)<S.Radius+Prev.Radius){
    PA->DisableCollision(I,J);
    Disabled+=FString::FromInt(J)+TEXT(" ");
   }
  }
  Rows+=FString::Printf(TEXT("%d,%s,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%s\n"),
   I,*S.Bone.ToString(),S.Parent,S.A.X,S.A.Y,S.A.Z,S.B.X,S.B.Y,S.B.Z,double(S.Radius),double(S.Mass),
   double(S.Swing1),double(S.Swing2),double(S.Twist),double(S.Bend),*Disabled.TrimEnd());
 }
 PA->UpdateBodySetupIndexMap();
 PA->UpdateBoundsBodiesArray();
 if(PA->SkeletalBodySetups.Num()!=16||PA->ConstraintSetup.Num()!=15||PA->BoundsBodies.Num()!=16)return false;
 PA->MarkPackageDirty();
 FSavePackageArgs Args;
 Args.TopLevelFlags=RF_Public|RF_Standalone;
 Args.SaveFlags=SAVE_NoError;
 const FString Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
 if(!UPackage::SavePackage(PA->GetOutermost(),PA,*Filename,Args))return false;
 Mesh->Modify();
 Mesh->SetPhysicsAsset(PA);
 Mesh->MarkPackageDirty();
 // The companion Python commandlet verifies the assignment and saves SK_Nova40.
 return FFileHelper::SaveStringToFile(Rows,*(FPaths::ProjectSavedDir()/TEXT("Nova40/physics40.csv")));
}

static FAutoConsoleCommand Build(TEXT("Zero.BuildNova40"),TEXT("Author Nova reference-pose physics"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(!Author()){UE_LOG(LogTemp,Error,TEXT("Nova40 physics generation failed"));return;}
  UE_LOG(LogTemp,Display,TEXT("Nova40 created 16 bodies and 15 constraints"));
 }));
}
#endif
