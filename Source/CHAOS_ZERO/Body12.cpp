#include "Body12.h"
#include "NovaContact7.h"
#include "Replay10.h"
#include "Rival8.h"
#include "Topple10.h"
#include "Zero.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace Body12
{
struct FLimb { FName Bone; int32 Body=0; FVector Center,Half; double Radius; }; // In the space of the bone.
struct FPlan
{
 TArray<FLimb> Was,Now;
 TMap<uint32,double> Rest; // How deep two authored parts already sit in each other in the bind pose.
 TSet<uint32> Joined;
};
TMap<TWeakObjectPtr<const UPhysicsAsset>,TSharedPtr<FPlan>> Plans;

uint32 Key(int32 A,int32 B){return uint32(FMath::Min(A,B)*256+FMath::Max(A,B));}

void Read(const UPhysicsAsset& Asset,TArray<FLimb>& Out)
{
 Out.Reset();
 for(int32 I=0;I<Asset.SkeletalBodySetups.Num();++I)if(const auto* Setup=Asset.SkeletalBodySetups[I].Get())
  NovaContact7::ForEach(*Setup,[&](const FKSphylElem& Shape){
   Out.Add({Setup->BoneName,I,Shape.Center,Shape.Rotation.Quaternion().GetAxisZ()*(.5*Shape.Length),Shape.Radius});
  });
}

double Gap(const FBody12::FCap& A,const FBody12::FCap& B)
{
 FVector P,Q;
 FMath::SegmentDistToSegmentSafe(A.A,A.B,B.A,B.B,P,Q);
 return FVector::Dist(P,Q)-A.R-B.R;
}

FBody12::FCap Place(const FLimb& L,const FTransform& T)
{
 const FVector C=T.TransformPosition(L.Center),H=T.TransformVector(L.Half);
 return {C-H,C+H,L.Radius*T.GetScale3D().GetAbsMax(),L.Bone};
}

// Extra thickness of cloth over the authored shapes, measured on the two outfits.
double Cloth(const FString& Bone,bool Rival)
{
 struct FRow { const TCHAR* Name; double Nova,Axiom; };
 static const FRow Rows[]={{TEXT("pelvis"),1.6,1.1},{TEXT("spine_02"),2.2,1.8},{TEXT("spine_04"),1.7,2.1},{TEXT("thigh"),.6,.6},
  {TEXT("upperarm"),.8,.2},{TEXT("lowerarm"),.5,.4},{TEXT("neck"),.4,0.},{TEXT("ball"),.5,0.}};
 for(const auto& R:Rows)if(Bone.StartsWith(R.Name))return Rival?R.Axiom:R.Nova;
 return 0.;
}
}

bool FBody12::Old()
{
#if UE_BUILD_SHIPPING
 return false;
#else
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("ZeroOldBody12"));
 return On;
#endif
}

void FBody12::Refit(const USkeletalMesh& Mesh)
{
 using namespace Body12;
 auto* Asset=Mesh.GetPhysicsAsset();
 if(!Asset||Plans.Contains(Asset))return;
 auto Plan=MakeShared<FPlan>();
 Plans.Add(Asset,Plan);
 Read(*Asset,Plan->Was);
 const int32 Bodies=Asset->SkeletalBodySetups.Num();
 // The bind pose tells which neighbours share so much flesh that they must not push each other.
 const auto& Bones=Mesh.GetRefSkeleton();
 TArray<FTransform> Pose=Bones.GetRefBonePose();
 for(int32 I=1;I<Pose.Num();++I)if(const int32 Up=Bones.GetParentIndex(I);Up!=INDEX_NONE)Pose[I]*=Pose[Up];
 const auto Measure=[&](const TArray<FLimb>& Limbs,TMap<uint32,double>& Out){
  TArray<FCap> Set;
  for(const auto& L:Limbs)if(const int32 I=Bones.FindBoneIndex(L.Bone);I!=INDEX_NONE)Set.Add(Place(L,Pose[I]));else Set.AddDefaulted();
  for(int32 A=0;A<Set.Num();++A)for(int32 B=A+1;B<Set.Num();++B)if(Limbs[A].Body!=Limbs[B].Body){
   auto& Deep=Out.FindOrAdd(Key(Limbs[A].Body,Limbs[B].Body),-1.e6);
   Deep=FMath::Max(Deep,-Gap(Set[A],Set[B]));
  }
 };
 Measure(Plan->Was,Plan->Rest);
 for(const auto& Joint:Asset->ConstraintSetup)if(Joint){
  const int32 A=Asset->FindBodyIndex(Joint->DefaultInstance.ConstraintBone1),B=Asset->FindBodyIndex(Joint->DefaultInstance.ConstraintBone2);
  if(A!=INDEX_NONE&&B!=INDEX_NONE)Plan->Joined.Add(Key(A,B));
 }
 const auto Name=[&](int32 I){return Asset->SkeletalBodySetups[I]->BoneName.ToString();};
#if !UE_BUILD_SHIPPING
 {
  FString Off;int32 Count=0;
  for(int32 A=0;A<Bodies;++A)for(int32 B=A+1;B<Bodies;++B)if(!Asset->IsCollisionEnabled(A,B)){
   ++Count;
   if(!Plan->Joined.Contains(Key(A,B)))Off+=FString::Printf(TEXT(" %s-%s(%.1f)"),*Name(A),*Name(B),Plan->Rest.FindRef(Key(A,B)));
  }
  UE_LOG(LogTemp,Display,TEXT("Body12 %s authored: %d bodies, %d joints, %d of %d pairs never touch, without the joints:%s"),*Asset->GetName(),Bodies,Plan->Joined.Num(),Count,Bodies*(Bodies-1)/2,*Off);
 }
#endif
 Plan->Now=Plan->Was;
 if(Old())return;
 const bool Rival=Asset->GetName().Contains(TEXT("Rival"));
 for(auto& Setup:Asset->SkeletalBodySetups)if(Setup){
  const double More=Cloth(Setup->BoneName.ToString(),Rival);
  for(auto& Shape:Setup->AggGeom.SphylElems)Shape.Radius+=float(More);
 }
 Read(*Asset,Plan->Now);
 TMap<uint32,double> Rest;
 Measure(Plan->Now,Rest);
 // Parts that touch while a person stands upright must not push each other, or the push never ends and
 // drives the joint between them like a motor. Two joints apart they need some room for the bend as well.
 const auto Close=[&](int32 A,int32 B){
  for(int32 I=0;I<Bodies;++I)if(I!=A&&I!=B&&Plan->Joined.Contains(Key(A,I))&&Plan->Joined.Contains(Key(B,I)))return true;
  return false;
 };
 int32 Opened=0;FString Shut;
 for(int32 A=0;A<Bodies;++A)for(int32 B=A+1;B<Bodies;++B){
  const uint32 K=Key(A,B);
  if(Plan->Joined.Contains(K))continue;
  const double Deep=Rest.FindRef(K);
  if(Deep>(Close(A,B)?-6.:-.4)){
   Asset->DisableCollision(A,B);
   Shut+=FString::Printf(TEXT(" %s-%s(%.1f)"),*Name(A),*Name(B),Deep);
  }else if(!Asset->IsCollisionEnabled(A,B)){Asset->EnableCollision(A,B);++Opened;}
 }
 // R12. The joints were authored for the standard body. On these two they sat elsewhere: the moment one
 // of them fell, the solver pulled the neck into the chest, 8 cm on AXIOM and 3 cm on the player.
 FString Moved;
 for(auto& Joint:Asset->ConstraintSetup)if(Joint){
  auto& Own=Joint->DefaultInstance;
  const int32 Child=Bones.FindBoneIndex(Own.ConstraintBone1),Above=Bones.FindBoneIndex(Own.ConstraintBone2);
  // The two spare ones between hip and calf only limit an angle.
  if(Child==INDEX_NONE||Above==INDEX_NONE||Own.GetLinearXMotion()==LCM_Free)continue;
  const FVector Seat=Pose[Child].TransformPosition(FVector(Own.Pos1));
  const double Off=FVector::Dist(Seat,Pose[Above].TransformPosition(FVector(Own.Pos2)));
  if(Off<.05)continue;
  Own.Pos2=Pose[Above].InverseTransformPosition(Seat);
  Moved+=FString::Printf(TEXT(" %s(%.1f)"),*Own.JointName.ToString(),Off);
 }
 UE_LOG(LogTemp,Display,TEXT("Body12 %s joints moved to where the bones are:%s"),*Asset->GetName(),*Moved);
#if !UE_BUILD_SHIPPING
 {
  // How far each joint is turned from its own middle while the person only stands.
  FString Bent;
  for(const auto& Joint:Asset->ConstraintSetup)if(Joint){
   const auto& Own=Joint->DefaultInstance;
   const int32 Child=Bones.FindBoneIndex(Own.ConstraintBone1),Above=Bones.FindBoneIndex(Own.ConstraintBone2);
   if(Child==INDEX_NONE||Above==INDEX_NONE)continue;
   const FQuat One=Pose[Child].GetRotation()*FRotationMatrix::MakeFromXY(Own.PriAxis1,Own.SecAxis1).ToQuat();
   const FQuat Two=Pose[Above].GetRotation()*FRotationMatrix::MakeFromXY(Own.PriAxis2,Own.SecAxis2).ToQuat();
   FQuat Swing,Twist;
   (Two.Inverse()*One).ToSwingTwist(FVector::ForwardVector,Swing,Twist);
   const FVector Way=FMath::RadiansToDegrees(Swing.ToRotationVector());
   const auto& Cone=Own.ProfileInstance.ConeLimit;
   Bent+=FString::Printf(TEXT(" %s(%.0f/%.0f %.0f/%.0f %.0f/%.0f)"),*Own.JointName.ToString(),Way.Z,Cone.Swing1LimitDegrees,Way.Y,Cone.Swing2LimitDegrees,
                         FMath::RadiansToDegrees(FMath::UnwindRadians(Twist.GetTwistAngle(FVector::ForwardVector))),Own.ProfileInstance.TwistLimit.TwistLimitDegrees);
  }
  UE_LOG(LogTemp,Display,TEXT("Body12 %s authored swing1 swing2 twist while standing, each with its limit:%s"),*Asset->GetName(),*Bent);
 }
#endif
 // The engine makes every angular limit a weak spring by default. Under a slab the joint simply
 // went on bending. Here the limit is a stop.
 int32 Stops=0;
 const auto Stop=[&](FConstraintProfileProperties& P){
  P.ConeLimit.bSoftConstraint=false;P.TwistLimit.bSoftConstraint=false;
  P.ConeLimit.Restitution=P.TwistLimit.Restitution=0.f;
 };
 for(auto& Joint:Asset->ConstraintSetup)if(Joint){
  Stop(Joint->DefaultInstance.ProfileInstance);++Stops;
  for(auto& Handle:Joint->ProfileHandles)Stop(Handle.ProfileProperties);
  // The hip was authored around a leg already 27 degrees out and went 30 more to each side, a split.
  // Now 14 degrees out and 24 to each side: from the knees crossed to a wide step.
  auto& Own=Joint->DefaultInstance;
  const FString At=Own.JointName.ToString();
  if(At.StartsWith(TEXT("clavicle_"))){
   // The neckline of the coat and the skin of the shoulder follow the collar bones, the collar follows
   // the spine. A shoulder went 30 degrees to any side of a middle that was not its own, and between
   // the two the bare shoulder came out. Now a shrug: 14 degrees around the way a person stands.
   const int32 Child=Bones.FindBoneIndex(Own.ConstraintBone1),Above=Bones.FindBoneIndex(Own.ConstraintBone2);
   if(Child!=INDEX_NONE&&Above!=INDEX_NONE){
    Own.PriAxis2=Pose[Above].InverseTransformVectorNoScale(Pose[Child].TransformVectorNoScale(Own.PriAxis1)).GetSafeNormal();
    Own.SecAxis2=Pose[Above].InverseTransformVectorNoScale(Pose[Child].TransformVectorNoScale(Own.SecAxis1)).GetSafeNormal();
   }
   const auto Shrug=[](FConstraintProfileProperties& P){
    P.ConeLimit.Swing1LimitDegrees=P.ConeLimit.Swing2LimitDegrees=14.f;P.TwistLimit.TwistLimitDegrees=10.f;
   };
   Shrug(Own.ProfileInstance);
   for(auto& Handle:Joint->ProfileHandles)Shrug(Handle.ProfileProperties);
   continue;
  }
  if(At!=TEXT("thigh_l")&&At!=TEXT("thigh_r"))continue;
  const FVector Pri=Own.PriAxis2.GetSafeNormal(),Sec=Own.SecAxis2.GetSafeNormal();
  const FVector In=Pri.RotateAngleAxis(13.,Sec),Out=Pri.RotateAngleAxis(-13.,Sec);
  const FVector Turned=(FMath::Abs(In.Z)<FMath::Abs(Out.Z)?In:Out).GetSafeNormal();
  UE_LOG(LogTemp,Display,TEXT("Body12 %s %s hip axis %s to %s, swing %.0f %.0f"),*Asset->GetName(),*At,*Pri.ToCompactString(),*Turned.ToCompactString(),
         Own.ProfileInstance.ConeLimit.Swing1LimitDegrees,Own.ProfileInstance.ConeLimit.Swing2LimitDegrees);
  Own.PriAxis2=Turned;
  Own.ProfileInstance.ConeLimit.Swing2LimitDegrees=24.f;
  for(auto& Handle:Joint->ProfileHandles)Handle.ProfileProperties.ConeLimit.Swing2LimitDegrees=FMath::Min(24.f,Handle.ProfileProperties.ConeLimit.Swing2LimitDegrees);
 }
 UE_LOG(LogTemp,Display,TEXT("Body12 %s refitted: %d pairs opened, %d joints with a stop, still closed:%s"),*Asset->GetName(),Opened,Stops,*Shut);
}

namespace Body12
{
// Signed distance from a point to a box, negative inside.
double Outside(const FVector& P,const FVector& Half)
{
 const FVector D=P.GetAbs()-Half;
 return D.ComponentMax(FVector::ZeroVector).Size()+FMath::Min(0.,D.GetMax());
}
double Outside(const FBody12::FCap& C,const FTransform& Box,const FVector& Half,FVector* At=nullptr)
{
 const FVector A=Box.InverseTransformPositionNoScale(C.A),B=Box.InverseTransformPositionNoScale(C.B);
 double Least=1.e6;
 for(int32 I=0;I<=6;++I){
  const FVector P=FMath::Lerp(A,B,I/6.);
  const double D=Outside(P,Half);
  if(D<Least){Least=D;if(At)*At=P;}
 }
 return Least-C.R;
}
}

bool FBody12::Near(const FBox& Box,double Margin,bool Lying) const
{
 for(int32 Who=0;Who<2;++Who)if((Down[Who]||!Lying)&&Reach[Who].IsValid&&Reach[Who].ExpandBy(Margin).Intersect(Box))return true;
 return false;
}

bool FBody12::Holds(UPrimitiveComponent& Piece,float Age,float Still) const
{
 if(Old()||!Fell()||Age>15.f||!Piece.IsSimulatingPhysics()||!Near(Piece.Bounds.GetBox(),8.))return false;
 return Still<=.42f||Deep(Piece)>1.5;
}

bool FBody12::Lay(const FBoxSphereBounds& Shape,FTransform& Tx,UPrimitiveComponent* Source)
{
 if(Old()||!Fell())return true;
 // What the solver brought to rest is right by its own hull.
 if(Source&&Source->IsSimulatingPhysics()&&Deep(*Source)<2.5)return true;
 // The hull of a broken piece is smaller than its box.
 const FVector Half=(Shape.BoxExtent*Tx.GetScale3D().GetAbs()*.88).ComponentMax(FVector(.5));
 const FVector P=Tx.TransformPosition(Shape.Origin);
 const FQuat Q=Tx.GetRotation();
 if(!Near(FBox::BuildAABB(P,FVector(Half.Size())),0.))return true;
 FVector Out;
 if(Deep(P,Q,Half,Out,true)<1.2)return true;
 FVector Way=FVector::ZeroVector;
 const double Need=Slide(P,Q,Half,Way);
 if(Need<(Half.GetMax()<45.?75.:48.)){Tx.AddToTranslation(Way*(Need+.4));++Slid;return true;}
 ++Left;
 return false;
}

double FBody12::Deep(const FVector& P,const FQuat& Q,const FVector& Half,FVector& Out,bool Lying) const
{
 using namespace Body12;
 const FTransform Box(Q,P);
 double Most=0.;
 const FBox World=FBox(-Half,Half).TransformBy(Box);
 for(int32 Who=0;Who<2;++Who)if((Down[Who]||!Lying)&&Reach[Who].IsValid&&Reach[Who].Intersect(World))for(const auto& C:Caps[Who]){
  FVector At;
  const double D=-Outside(C,Box,Half,&At);
  if(D<=Most)continue;
  Most=D;
  // From the limb towards the box.
  const FVector Edge=At.ComponentMax(-Half).ComponentMin(Half);
  FVector Away=Edge-At;
  if(Away.IsNearlyZero(1.e-3)){
   int32 Axis=0;
   for(int32 K=1;K<3;++K)if(Half[K]-FMath::Abs(At[K])<Half[Axis]-FMath::Abs(At[Axis]))Axis=K;
   Away=FVector::ZeroVector;Away[Axis]=At[Axis]>0.?-1.:1.;
  }
  Out=Box.TransformVectorNoScale(Away.GetSafeNormal(1.e-6,FVector::UpVector));
 }
 return Most;
}

double FBody12::Slide(const FVector& P,const FQuat& Q,const FVector& Half,FVector& Way) const
{
 using namespace Body12;
 // Only the limbs at the height of the piece count. The rest of the body lies over it.
 TArray<FCap,TInlineAllocator<44>> Set;
 const FBox World=FBox(-Half,Half).TransformBy(FTransform(Q,P));
 for(int32 Who=0;Who<2;++Who)if(Down[Who]&&Reach[Who].IsValid&&Reach[Who].ExpandBy(4.).Intersect(World))for(const auto& C:Caps[Who])
  if(FMath::Min(C.A.Z,C.B.Z)-C.R<World.Max.Z-.6&&FMath::Max(C.A.Z,C.B.Z)+C.R>World.Min.Z+.6)Set.Add(C);
 const auto Sunk=[&](const FVector& At){
  const FTransform Box(Q,At);
  double Most=0.;
  for(const auto& C:Set)Most=FMath::Max(Most,-Outside(C,Box,Half));
  return Most;
 };
 if(!Set.Num()||Sunk(P)<=.5)return 0.;
 const auto March=[&](const FVector& Along,double Limit){
  double S=0.;
  for(int32 I=0;I<48&&S<Limit;++I){
   const double D=Sunk(P+Along*S);
   if(D<=.4)return S;
   S+=FMath::Max(1.5,D);
  }
  return S;
 };
 if(!Way.IsNearlyZero()){
  const double S=March(Way,190.);
  if(S<120.)return S;
 }
 double Best=1.e9;
 for(int32 I=0;I<12;++I){
  const FVector Along=FRotator(0.,30.*I+Q.Rotator().Yaw,0.).Vector();
  const double S=March(Along,FMath::Min(Best,300.));
  if(S<Best){Best=S;Way=Along;}
 }
 return Best;
}

double FBody12::Shed(const FVector& P,const FQuat& Q,const FVector& Half,const FVector& V,FVector& Way) const
{
 using namespace Body12;
 TArray<FCap,TInlineAllocator<44>> Set;
 const FBox World=FBox(-Half,Half).TransformBy(FTransform(Q,P)).ExpandBy(30.);
 for(int32 Who=0;Who<2;++Who)if(Reach[Who].IsValid&&Reach[Who].Intersect(World))for(const auto& C:Caps[Who])
  if(World.Intersect(FBox(C.A.ComponentMin(C.B)-FVector(C.R),C.A.ComponentMax(C.B)+FVector(C.R))))Set.Add(C);
 const auto Sunk=[&](const FVector& At){
  const FTransform Box(Q,At);
  double Most=0.;
  for(const auto& C:Set)Most=FMath::Max(Most,-Outside(C,Box,Half));
  return Most;
 };
 if(!Set.Num()||Sunk(P)<=.3)return 0.;
 const FVector Go=V.GetSafeNormal(1.e-3,-FVector::UpVector);
 const int32 Thin=Half.X<Half.Y?(Half.X<Half.Z?0:2):(Half.Y<Half.Z?1:2);
 const FVector Face=Thin==0?Q.GetAxisX():Thin==1?Q.GetAxisY():Q.GetAxisZ();
 TArray<FVector,TInlineAllocator<14>> Ways;
 if(!Way.IsNearlyZero())Ways.Add(Way);
 Ways.Add(-Go);Ways.Add(FVector::UpVector);Ways.Add((Face|Go)>0.?-Face:Face);
 for(int32 I=0;I<8;++I)Ways.Add(FRotator(0.,45.*I,0.).Vector());
 double Best=1.e9,Need=0.;
 const FVector Before=Way;
 for(const FVector& Along:Ways){
  // Back where it came from, or to the side. On through the person costs too much to be chosen.
  double Price=1.+3.*FMath::Max(0.,(Along|Go)-.15);
  if(!Before.IsNearlyZero()&&(Along|Before)>.95)Price*=.5;
  double S=0.;
  for(int32 I=0;I<30&&S*Price<Best;++I){
   const double D=Sunk(P+Along*S);
   if(D<=.3)break;
   S+=FMath::Max(1.2,D);
  }
  if(S*Price<Best){Best=S*Price;Need=S;Way=Along;}
 }
 return Need;
}

double FBody12::Deep(UPrimitiveComponent& Piece) const
{
 double Most=0.;
 const FBox World=Piece.Bounds.GetBox();
 for(int32 Who=0;Who<2;++Who)if(Down[Who]&&Reach[Who].IsValid&&Reach[Who].Intersect(World))for(const auto& C:Caps[Who]){
  const FVector Axis=C.B-C.A;
  if(FBox(C.A.ComponentMin(C.B)-FVector(C.R),C.A.ComponentMax(C.B)+FVector(C.R)).Intersect(World)==false)continue;
  FMTDResult Out;
  if(Piece.ComputePenetration(Out,FCollisionShape::MakeCapsule(float(C.R),float(.5*Axis.Size()+C.R)),(C.A+C.B)*.5,
     FRotationMatrix::MakeFromZ(Axis.IsNearlyZero()?FVector::UpVector:Axis).ToQuat()))Most=FMath::Max(Most,double(Out.Distance));
 }
 return Most;
}

void FBody12::Ease(USkeletalMeshComponent& Body,int32 Who)
{
 Starts[Who].Reset();Eased[Who]=9.f;
 if(Old()||!Body.GetPhysicsAsset())return;
 for(auto* C:Body.Constraints)if(C&&C->IsValidConstraintInstance()){
  const auto& L=C->ProfileInstance;
  const auto Over=[](double Angle,EAngularConstraintMotion Kind,double Limit){
   if(Kind==ACM_Free)return 0.f;
   return float(FMath::Max(0.,FMath::Abs(FMath::RadiansToDegrees(FMath::UnwindRadians(Angle)))-(Kind==ACM_Locked?0.:Limit)));
  };
  FStart S;S.Joint=C->JointName;
  S.Swing1=Over(C->GetCurrentSwing1(),L.ConeLimit.Swing1Motion,L.ConeLimit.Swing1LimitDegrees);
  S.Swing2=Over(C->GetCurrentSwing2(),L.ConeLimit.Swing2Motion,L.ConeLimit.Swing2LimitDegrees);
  S.Twist=Over(C->GetCurrentTwist(),L.TwistLimit.TwistMotion,L.TwistLimit.TwistLimitDegrees);
  if(FMath::Max3(S.Swing1,S.Swing2,S.Twist)<1.5f)continue;
  Starts[Who].Add(S);
 }
 if(Starts[Who].Num())Eased[Who]=0.f;
 Yield(Body,Who,0.f);
 Stilled[Who]=false;
 Smooth(Body);
 FString Names;
 for(const auto& S:Starts[Who])Names+=FString::Printf(TEXT(" %s(%.0f %.0f %.0f)"),*S.Joint.ToString(),S.Swing1,S.Swing2,S.Twist);
 UE_LOG(LogTemp,Display,TEXT("Body12 %s falls, joints led back to their stop:%s"),Who?TEXT("AXIOM"):TEXT("player"),*Names);
}

void FBody12::Yield(USkeletalMeshComponent& Body,int32 Who,float Dt)
{
 constexpr float Time=.34f;
 if(Eased[Who]>Time)return;
 Eased[Who]+=Dt;
 const float Left12=1.f-FMath::SmoothStep(0.f,Time,Eased[Who]);
 for(const auto& S:Starts[Who])if(auto* C=Body.FindConstraintInstance(S.Joint)){
  const int32 I=Body.GetPhysicsAsset()->FindConstraintIndex(S.Joint);
  if(I==INDEX_NONE)continue;
  const auto& Own=Body.GetPhysicsAsset()->ConstraintSetup[I]->GetConstraintProfilePropertiesOrDefault(TEXT("Ragdoll"));
  if(S.Swing1>0.f)C->SetAngularSwing1Limit(ACM_Limited,FMath::Min(179.f,Own.ConeLimit.Swing1LimitDegrees+(S.Swing1+3.f)*Left12));
  if(S.Swing2>0.f)C->SetAngularSwing2Limit(ACM_Limited,FMath::Min(179.f,Own.ConeLimit.Swing2LimitDegrees+(S.Swing2+3.f)*Left12));
  if(S.Twist>0.f)C->SetAngularTwistLimit(ACM_Limited,FMath::Min(179.f,Own.TwistLimit.TwistLimitDegrees+(S.Twist+3.f)*Left12));
 }
}

void FBody12::Smooth(USkeletalMeshComponent& Body)
{
 const auto Make=[](TStrongObjectPtr<UPhysicalMaterial>& Hold,float Rub){
  if(Hold.IsValid())return Hold.Get();
  auto* M=NewObject<UPhysicalMaterial>();
  M->Friction=M->StaticFriction=Rub;M->Restitution=0.f;
  M->bOverrideFrictionCombineMode=M->bOverrideRestitutionCombineMode=true;
  M->FrictionCombineMode=M->RestitutionCombineMode=EFrictionCombineMode::Min;
  Hold=TStrongObjectPtr<UPhysicalMaterial>(M);
  return M;
 };
 auto* Loose=Make(Limb,.06f);
 auto* Firm=Make(Trunk,.38f);
 const auto* Asset=Body.GetPhysicsAsset();
 for(int32 I=0;I<Body.Bodies.Num();++I)if(auto* B=Body.Bodies[I];B&&B->IsValidBodyInstance()&&Asset->SkeletalBodySetups.IsValidIndex(I)&&Asset->SkeletalBodySetups[I]){
  const FString Bone=Asset->SkeletalBodySetups[I]->BoneName.ToString();
  bool Arm=false;
  for(const TCHAR* Part:{TEXT("thigh"),TEXT("calf"),TEXT("foot"),TEXT("ball"),TEXT("upperarm"),TEXT("lowerarm"),TEXT("hand")})Arm|=Bone.StartsWith(Part);
  B->SetPhysMaterialOverride(Arm?Loose:Firm);
  const auto& Own=Asset->SkeletalBodySetups[I]->DefaultInstance; // Calm() left the last fall frozen.
  B->LinearDamping=Own.LinearDamping;B->AngularDamping=Own.AngularDamping;
  B->UpdateDampingProperties();
 }
}

void FBody12::Calm(USkeletalMeshComponent& Body,int32 Who,const AZeroRunner& G)
{
 if(Lain[Who]>=6.f){
  // The dust has settled. A body that lies does not creep on through what lies beside it.
  if(Stilled[Who])return;
  Stilled[Who]=true;
  Body.ForEachBodyBelow(NAME_None,true,false,[&](FBodyInstance* B){
   if(!B||!B->IsValidBodyInstance()||!B->IsInstanceSimulatingPhysics())return;
   B->SetLinearVelocity(FVector::ZeroVector,false);B->SetAngularVelocityInRadians(FVector::ZeroVector,false);
   B->LinearDamping=B->AngularDamping=60.f;B->UpdateDampingProperties();
   B->PutInstanceToSleep();
  });
  return;
 }
 const double Late=FMath::SmoothStep(.1,.9,double(Lain[Who]));
 const double Side=FMath::Lerp(620.,240.,Late),Up=FMath::Lerp(210.,45.,Late),Heavy=1500.*Late;
 Body.ForEachBodyBelow(NAME_None,true,false,[&](FBodyInstance* B){
  if(!B||!B->IsValidBodyInstance()||!B->IsInstanceSimulatingPhysics())return;
  // Whatever is still held up comes down with more than its own weight, until it lies.
  const FVector P=B->GetUnrealWorldTransform().GetLocation();
  const double High=P.Z-G.PavingZ(P);
  if(Heavy>0.&&High>24.)B->AddForce(FVector(0.,0.,-Heavy*FMath::SmoothStep(24.,48.,High)),true,true);
  const FVector V=B->GetUnrealWorldVelocity(),Flat(V.X,V.Y,0.);
  if(V.Z<=Up&&Flat.SizeSquared()<=Side*Side)return;
  B->SetLinearVelocity(Flat.GetClampedToMaxSize(Side)+FVector(0.,0.,FMath::Min(V.Z,Up)),false);
  ++Calmed;
 });
}

void FBody12::Clear()
{
 if(Slid+Bounced+Kept+Left)UE_LOG(LogTemp,Display,TEXT("Body12 around the bodies: %d parts moved aside, %d bounced off, %d pieces kept in the solver, %d not laid, %d speeds held back"),Slid,Bounced,Kept,Left,Calmed);
 Slid=Bounced=Kept=Left=Calmed=0;
 for(int32 Who=0;Who<2;++Who){
  Starts[Who].Reset();Eased[Who]=9.f;Down[Who]=false;Lain[Who]=0.f;
  Caps[Who].Reset();Reach[Who]=FBox(ForceInit);
#if !UE_BUILD_SHIPPING
  if(Worst[Who].Frames)UE_LOG(LogTemp,Display,TEXT("%s"),*Sum(Who));
  Worst[Who]=FWorst();Alive[Who]=FWorst();Fallen[Who]=0.f;
#endif
 }
}

void FBody12::AfterSolver(AZeroRunner& G,float Dt)
{
 using namespace Body12;
#if !UE_BUILD_SHIPPING
 static const bool Standing=FParse::Param(FCommandLine::Get(),TEXT("ZeroBody12All"));
 ++Tick;
#endif
 const bool Cut=G.Tape10&&G.Tape10->Playing;
 for(int32 Who=0;Who<2;++Who){
  auto* R=Who?G.Rival8.Get():nullptr;
  USkeletalMeshComponent* Body=Who?(R&&R->Active?R->Body.Get():nullptr):G.NativeBody.Get();
  Down[Who]=Body&&(Who?R->Buried:G.Crushed);
  Caps[Who].Reset();Reach[Who]=FBox(ForceInit);
  if(!Body||!Body->GetPhysicsAsset()||!Body->IsRegistered())continue;
  const auto Plan=Plans.FindRef(Body->GetPhysicsAsset());
  if(!Plan)continue;
  if(!Down[Who])Lain[Who]=0.f;
  else if(Dt>0.f){
   Yield(*Body,Who,Dt);
   Lain[Who]+=Dt;
   if(!Old())Calm(*Body,Who,G);
  }
  for(const auto& L:Plan->Now){
   // During the replay the skin shows the tape. The body itself lies where the solver has it.
   FTransform At=Body->GetBoneTransform(L.Bone);
   if(Down[Who])if(const auto* Live=Body->GetBodyInstance(L.Bone);Live&&Live->IsValidBodyInstance()&&Live->IsInstanceSimulatingPhysics()){
    const FTransform T=Live->GetUnrealWorldTransform();
    At.SetRotation(T.GetRotation());At.SetLocation(T.GetLocation());
   }
   const FCap C=Place(L,At);
   if(C.A.ContainsNaN()||C.B.ContainsNaN())continue;
   Caps[Who].Add(C);
   Reach[Who]+=FBox(C.A.ComponentMin(C.B)-FVector(C.R),C.A.ComponentMax(C.B)+FVector(C.R));
  }
#if !UE_BUILD_SHIPPING
  if(Dt>0.f&&(G.Capture||G.Test||G.Demo)){
   if(Down[Who])Fallen[Who]+=Dt;
   if(!Cut&&(Down[Who]||(Standing&&Tick%3==0&&G.Screen==EScreen::Run)))Audit(G,Who,*Body,Down[Who]);
  }
#endif
 }
 (void)Cut;
 if(Old()||!Fell())return;
 // Tons against a wrist: the solver gives way at the wrist. Beside a body a piece weighs what it can carry.
 constexpr float Most=320.f;
 // What stands beside a body stops pushing it after a second.
 const double Roll=FMath::Lerp(320.,45.,FMath::SmoothStep(.35,1.3,double(FMath::Max(Down[0]?Lain[0]:0.f,Down[1]?Lain[1]:0.f))));
 for(const auto& F:G.Masonry)if(auto* C=F.Model.IsValid()?Cast<UStaticMeshComponent>(F.Model->GetRootComponent()):nullptr)
  if(C->IsSimulatingPhysics()&&Near(C->Bounds.GetBox(),60.)){
   if(C->GetMass()>Most*1.02f){C->SetMassOverrideInKg(NAME_None,Most,true);++Kept;}
   if(!Near(C->Bounds.GetBox(),12.))continue;
   // It lands on them and stays. A wall that rolls on would take them along.
   const FVector V=C->GetPhysicsLinearVelocity(),W=C->GetPhysicsAngularVelocityInRadians(),Flat(V.X,V.Y,0.);
   const FVector Held=Flat.GetClampedToMaxSize(Roll)+FVector(0.,0.,FMath::Clamp(V.Z,-560.,50.));
   if(!Held.Equals(V,1.)){C->SetPhysicsLinearVelocity(Held);++Calmed;}
   if(W.SizeSquared()>FMath::Square(2.2))C->SetPhysicsAngularVelocityInRadians(W.GetClampedToMaxSize(2.2));
  }
}

#if !UE_BUILD_SHIPPING
FString FBody12::Sum(int32 Who) const
{
 const auto& W=Worst[Who];
 const double N=FMath::Max(1,W.Frames);
 return FString::Printf(TEXT("Body12 %s %d frames down: limb in limb worst %.1f cm (%s) mean %.2f, joint past its limit worst %.0f deg (%s) mean %.1f, in rubble worst %.1f cm (%s) mean %.2f, loose parts worst %.1f cm (%s) mean %.2f, under the ground %.1f cm, at the end the highest part lies %.0f cm up"),
  Who?TEXT("AXIOM"):TEXT("player"),W.Frames,W.Self,*W.SelfAt,W.SelfSum/N,W.Joint,*W.JointAt,W.JointSum/N,W.Solid,*W.SolidAt,W.SolidSum/N,W.Loose,*W.LooseAt,W.LooseSum/N,W.Ground,W.High);
}

void FBody12::Audit(AZeroRunner& G,int32 Who,const USkeletalMeshComponent& Body,bool Lies)
{
 using namespace Body12;
 const auto Plan=Plans.FindRef(Body.GetPhysicsAsset());
 auto& W=Lies?Worst[Who]:Alive[Who];
 // -ZeroNeck12: is the neck of the body stretched or bent too far, and does the face stand where the body is?
 static const bool Neck12=FParse::Param(FCommandLine::Get(),TEXT("ZeroNeck12"));
 if(Neck12&&Lies){
  const USkeletalMeshComponent* Face12=nullptr;
  for(const auto& Kid:Body.GetAttachChildren())if(const auto* K=Cast<USkeletalMeshComponent>(Kid.Get());K&&K->GetBoneIndex(TEXT("FACIAL_C_FacialRoot"))!=INDEX_NONE)Face12=K;
  const auto& Rig=Body.GetSkeletalMeshAsset()->GetRefSkeleton();
  FString Line12;
  for(const TCHAR* Name:{TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),TEXT("neck_02"),TEXT("head"),TEXT("clavicle_l"),TEXT("clavicle_r")}){
   const int32 I=Body.GetBoneIndex(Name),P=I==INDEX_NONE?INDEX_NONE:Rig.GetParentIndex(I);
   if(P==INDEX_NONE)continue;
   const FTransform A=Body.GetBoneTransform(Name),Own=A.GetRelativeTransform(Body.GetBoneTransform(Rig.GetBoneName(P))),Ref=Rig.GetRefBonePose()[I];
   Line12+=FString::Printf(TEXT(" %s bent %.0f long %.1f/%.1f"),Name,FMath::RadiansToDegrees(Own.GetRotation().AngularDistance(Ref.GetRotation())),Own.GetTranslation().Size(),Ref.GetTranslation().Size());
   if(Face12&&Face12->GetBoneIndex(Name)!=INDEX_NONE){
    const FTransform F=Face12->GetBoneTransform(Name);
    Line12+=FString::Printf(TEXT(" face off %.1f cm %.0f deg"),FVector::Dist(F.GetLocation(),A.GetLocation()),FMath::RadiansToDegrees(F.GetRotation().AngularDistance(A.GetRotation())));
   }
  }
  UE_LOG(LogTemp,Display,TEXT("Neck12 %d %.2f s:%s"),Who,Fallen[Who],*Line12);
 }
 TArray<FCap> Set; // Always the authored shapes, so that old and new builds are read alike.
 for(const auto& L:Plan->Was)Set.Add(Place(L,Body.GetBoneTransform(L.Bone)));
 double Self=0.,Joint=0.,Solid=0.,Loose=0.,Ground=0.;
 FString SelfAt,JointAt,SolidAt,LooseAt;
 for(int32 A=0;A<Set.Num();++A)for(int32 B=A+1;B<Set.Num();++B){
  const uint32 K=Key(Plan->Was[A].Body,Plan->Was[B].Body);
  if(Plan->Was[A].Body==Plan->Was[B].Body||Plan->Joined.Contains(K))continue;
  const double Rest=Plan->Rest.FindRef(K);
  if(Rest>1.8)continue; // The same shoulder or hip, always inside each other.
  const double Deep=-Gap(Set[A],Set[B])-FMath::Max(0.,Rest);
  if(Deep>Self){Self=Deep;SelfAt=Set[A].Bone.ToString()+TEXT("-")+Set[B].Bone.ToString();}
 }
 if(Lies){
  for(const auto* C:Body.Constraints)if(C&&C->IsValidConstraintInstance()){
   FConstraintProfileProperties Own=C->ProfileInstance;
   if(const int32 I=Body.GetPhysicsAsset()->FindConstraintIndex(C->JointName);I!=INDEX_NONE)Own=Body.GetPhysicsAsset()->ConstraintSetup[I]->GetConstraintProfilePropertiesOrDefault(TEXT("Ragdoll"));
   const auto Past=[](double Angle,EAngularConstraintMotion Kind,double Limit){return Kind==ACM_Free?0.:FMath::Abs(FMath::RadiansToDegrees(FMath::UnwindRadians(Angle)))-(Kind==ACM_Locked?0.:Limit);};
   const double S1=Past(C->GetCurrentSwing1(),Own.ConeLimit.Swing1Motion,Own.ConeLimit.Swing1LimitDegrees);
   const double S2=Past(C->GetCurrentSwing2(),Own.ConeLimit.Swing2Motion,Own.ConeLimit.Swing2LimitDegrees);
   const double S3=Past(C->GetCurrentTwist(),Own.TwistLimit.TwistMotion,Own.TwistLimit.TwistLimitDegrees);
   const double Over=FMath::Max3(S1,S2,S3);
   if(Over>Joint){Joint=Over;JointAt=C->JointName.ToString()+(Over==S1?TEXT(" swing1"):Over==S2?TEXT(" swing2"):TEXT(" twist"));}
  }
  FCollisionQueryParams Skip(SCENE_QUERY_STAT(Body12),false,&G);
  Skip.AddIgnoredActor(Body.GetOwner());
  if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
  if(G.Rival8){Skip.AddIgnoredActor(G.Rival8.Get());if(G.Rival8->Driver)Skip.AddIgnoredActor(G.Rival8->Driver.Get());}
  FCollisionObjectQueryParams Kinds;
  for(const auto Kind:{ECC_WorldStatic,ECC_WorldDynamic,ECC_PhysicsBody})Kinds.AddObjectTypesToQuery(Kind);
  for(const auto& C:Set){
   const FVector Axis=C.B-C.A;
   const auto Shape=FCollisionShape::MakeCapsule(float(C.R),float(.5*Axis.Size()+C.R));
   const FQuat Turn=FRotationMatrix::MakeFromZ(Axis.IsNearlyZero()?FVector::UpVector:Axis).ToQuat();
   const FVector Mid=(C.A+C.B)*.5;
   TArray<FOverlapResult> Found;
   G.GetWorld()->OverlapMultiByObjectType(Found,Mid,Turn,Kinds,Shape,Skip);
   for(const auto& F:Found){
    auto* Part=F.GetComponent();
    if(!Part||Part->IsA<USkeletalMeshComponent>())continue;
    FMTDResult Out;
    if(const auto* Many=Cast<UInstancedStaticMeshComponent>(Part)){
     const auto& All=Many->GetInstanceBodies();
     if(!All.IsValidIndex(F.ItemIndex)||!All[F.ItemIndex]||!All[F.ItemIndex]->OverlapTest(Mid,Turn,Shape,&Out))continue;
    }else if(!Part->ComputePenetration(Out,Shape,Mid,Turn))continue;
    const bool Piece=Part->ComponentHasTag(TEXT("Rubble"))||Part->ComponentHasTag(TEXT("PersistentLarge"))||
      G.Masonry.ContainsByPredicate([&](const FFalling& M){return M.Model.Get()==Part->GetOwner();})||
      G.Runout.ContainsByPredicate([&](const FRunout& M){return M.Model.Get()==Part->GetOwner();});
    if(!Piece){Ground=FMath::Max(Ground,double(Out.Distance));continue;}
    if(Out.Distance>Solid){
     Solid=Out.Distance;
     const auto* Mesh=Cast<UStaticMeshComponent>(Part);
     SolidAt=C.Bone.ToString()+TEXT(" in ")+(Mesh?GetNameSafe(Mesh->GetStaticMesh()):Part->GetName())+(Part->IsSimulatingPhysics()?TEXT(" moving"):Part->ComponentHasTag(TEXT("Rubble"))?TEXT(" at rest"):TEXT(" running out"));
    }
   }
  }
  if(G.Topples10)for(const auto* List:{&G.Topples10->Scatter.Active,&G.Topples10->Scatter.Rested})for(const auto& F:*List){
   if(F.Out||F.Tall>0.||F.Half.GetMin()<2.6)continue; // A sheet may lie under a body.
   const FTransform Box(F.Q,F.P);
   for(const auto& C:Set){
    if(FVector::DistSquared((C.A+C.B)*.5,F.P)>FMath::Square(F.Half.Size()+60.))continue;
    const double Deep=-Outside(C,Box,F.Half);
    if(Deep>Loose){Loose=Deep;LooseAt=C.Bone.ToString()+FString::Printf(TEXT(" in %.0fx%.0fx%.0f"),2.*F.Half.X,2.*F.Half.Y,2.*F.Half.Z);}
   }
  }
 }
 W.High=0.;
 for(const auto& C:Set){const FVector Mid=(C.A+C.B)*.5;W.High=FMath::Max(W.High,Mid.Z-G.PavingZ(Mid));}
 ++W.Frames;
 W.SelfSum+=Self;W.JointSum+=Joint;W.SolidSum+=Solid;W.LooseSum+=Loose;
 const auto Take=[](double Now,const FString& At,double& Best,FString& Where,float Age){if(Now>Best){Best=Now;Where=At+FString::Printf(TEXT(" at %.2f s"),Age);}};
 Take(Self,SelfAt,W.Self,W.SelfAt,Fallen[Who]);Take(Joint,JointAt,W.Joint,W.JointAt,Fallen[Who]);
 Take(Solid,SolidAt,W.Solid,W.SolidAt,Fallen[Who]);Take(Loose,LooseAt,W.Loose,W.LooseAt,Fallen[Who]);
 W.Ground=FMath::Max(W.Ground,Ground);
 if(Lies||Self>2.)UE_LOG(LogTemp,Display,TEXT("Body12Row %d %s %d age %.3f self %.1f [%s] joint %.0f [%s] solid %.1f [%s] loose %.1f [%s] ground %.1f high %.0f"),
  Tick,Who?TEXT("axiom"):TEXT("player"),int(Lies),Fallen[Who],Self,*SelfAt,Joint,*JointAt,Solid,*SolidAt,Loose,*LooseAt,Ground,W.High);
}
#endif
