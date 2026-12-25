#include "NovaContact7.h"
#include "Body12.h"
#include "Zero.h"
#include "Perspective36.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "PBDRigidsSolver.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Dynamics37.inl"
#include "Contact41.inl"

namespace BodyFall
{
// Exposed end caps measured on the separate bevelled cylinder islands in
// Blender/{Rift,Shard}{0,1,2}.fbx. Unreal asset coordinates before scaling.
// Only the outer part of each bar extends beyond the fractured surface.
struct FBar {FVector Foot,Tip;};
static const FBar Bars[]={
 {{27,-45.1,154.8},{20,-123.1,121.8}},{{-135.1,-45.1,154.8},{-128.8,-123.1,170.9}},
 {{-99.6,-45.1,154.8},{-96,-123.1,150.5}},{{64,-45.1,154.8},{53.3,-123.1,157.9}},
 {{25.3,-45.1,154.8},{16.9,-123.1,130.2}},{{-30.5,-45.1,154.8},{-32.5,-123.1,123}},
 {{96.4,-45.1,154.8},{84.6,-123.1,147.6}},{{94.3,-45.1,154.8},{99.8,-123.1,119.8}},
 {{-100.9,-45.3,154.5},{-93.2,-123.3,161.7}},{{-138.3,-45.3,154.5},{-132,-123.3,155.1}},
 {{-44.3,-45.3,154.5},{-54.5,-123.3,133}},{{-30.8,-45.3,154.5},{-40.7,-123.3,145.7}},
 {{96.5,-45.3,154.5},{87.7,-123.3,168.8}},{{-123.5,-45.3,154.5},{-121.4,-123.3,156}},
 {{172.3,-45.3,154.5},{166.9,-123.3,170.3}},{{3,-45.3,154.5},{14.1,-123.3,113.3}},
 {{3.1,-44.7,154},{-7.5,-122.7,166.9}},{{-73.7,-44.7,154},{-66,-122.7,117.8}},
 {{-150.2,-44.7,154},{-152.9,-122.7,137.5}},{{-96,-44.7,154},{-87.4,-122.7,165}},
 {{-122.6,-44.7,154},{-130.6,-122.7,149.5}},{{-126.6,-44.7,154},{-137.7,-122.7,152.8}},
 {{-138.4,-44.7,154},{-127.4,-122.7,128.5}},{{172.6,-44.7,154},{183.5,-122.7,141.3}},
 {{-11.8,-22.5,3},{-19.4,-59.5,9.5}},{{13.8,-22.5,3},{10.5,-50.1,.4}},
 {{-11,-22.5,3},{-2.7,-47.6,8.4}},{{6,-22.5,3},{5.5,-53.7,3.7}},
 {{-18,-24.5,3.1},{-18.1,-53.1,1.2}},{{-14.6,-24.5,3.1},{-10.4,-48.5,3.8}},
 {{19.5,-24.5,3.1},{27.5,-59.4,-2}},{{12.4,-24.5,3.1},{12.8,-57.2,1.2}},
 {{-.6,-22.3,3},{.6,-60.1,9.9}},{{-16.6,-22.3,3},{-11,-54,1.5}},
 {{5.9,-22.3,3},{-.8,-45.6,3.4}},{{2.4,-22.3,3},{2.8,-60.3,1.7}}
};

static const FName Chains[4][3]={
 {"arm_l","elbow_l","palm_l"},{"arm_r","elbow_r","palm_r"},
 {"leg_l","knee_l","ankle_l"},{"leg_r","knee_r","ankle_r"}};

struct FSkeleton
{
 const FReferenceSkeleton& Ref;
 TArray<FTransform>& Bones;
 const FTransform Base;
 FTransform World(int32 Id)const
 {
  FTransform R=FTransform::Identity;
  while(Bones.IsValidIndex(Id)){R*=Bones[Id];Id=Ref.GetParentIndex(Id);}
  return R*Base;
 }
 FVector Point(FName N)const{return World(Ref.FindBoneIndex(N)).GetLocation();}
 void Swing(FName N,FQuat Delta)
 {
  const int32 Id=Ref.FindBoneIndex(N);
  if(!Bones.IsValidIndex(Id))return;
  const FQuat Q=World(Ref.GetParentIndex(Id)).GetRotation();
  Bones[Id].SetRotation((Q.Inverse()*Delta*Q*Bones[Id].GetRotation()).GetNormalized());
 }
 void Aim(FName Parent,FName Child,FVector End)
 {
  const FVector A=Point(Parent),B=Point(Child);
  if(!(End-A).IsNearlyZero())Swing(Parent,FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(End-A).GetSafeNormal()));
 }
};
struct FLink
{
 FVector Position,Speed,Initial;
 double Floor=0.;
};
struct FLimb
{
 FLink Hinge,End;
 FVector PreviousRoot=FVector::ZeroVector;
 double Upper=0,Lower=0;
};
}

struct FRunnerImpact
{
 TWeakObjectPtr<UPrimitiveComponent> Body;
 FTransform Last=FTransform::Identity;
 FVector Origin,Axis,Side,Strike,Focus;
 FVector Extent=FVector::ZeroVector;
 FVector StartEdge=FVector::ZeroVector;
 FVector ContactLocal=FVector::ZeroVector;
 FVector Land=FVector::ZeroVector;
 FVector Targets[4]={};
 TArray<FTransform> Entry;
 BodyFall::FLimb Limbs[4];
 double Ground=0.,ContactTravel=0.,Weight=0.,Roll=0.,DropTime=.36,NextView=0.;
 int First=0,Count=0,ViewIndex=0;
 FVector EdgePoint=FVector::ZeroVector,EdgeNormal=FVector::ZeroVector;
 bool AtRest=false,SideContact=false;
 double Remainder41=0.;
 FDelegateHandle NativePublished;
};

#include "EntryContact41.inl"

static void UpdateImpactLight(AZeroRunner& G,const FRunnerImpact& S)
{
 if(auto* Light=G.Fill.Get()){
  Light->SetVisibility(true);
  const bool Under7=G.NovaBody6&&G.Finale5.Active&&!G.Finale5.Nonlethal;
  const FVector Key7=S.Focus+S.Axis*62.-S.Side*34.+FVector::UpVector*99.;
  // Bring a grazing bounce under the slab when the face is close to
  // the pavement. Keep the wet hair edge separate from the reflection.
  const double Fill7=Under7?FMath::SmoothStep(.55,1.65,double(G.ImpactAge)):0.;
  const FVector Head7=Under7?G.NovaBody6->GetBoneLocation(TEXT("head")):S.Focus;
  // Orthonormal placement keeps the grazing source out of the eyes
  // when the camera and the incoming slab approach the same axis.
  const FVector Optical7=(Head7-G.Eye).GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector);
  const FVector Edge7=Head7+Optical7.RotateAngleAxis(-54.,FVector::UpVector)*62.+FVector::UpVector*31.;
  Light->SetWorldLocation(FMath::Lerp(Key7,Edge7,Fill7));
  Light->SetLightColor({.75f,.86f,1.f});
  Light->SetIntensity(float(FMath::Lerp(2150.,885.,Fill7)));
 }
}

#include "PonyFloor5.h"
#include "NovaImpact.inl"

void AZeroRunner::BeginImpactPose(FVector HitPoint,FVector HitVelocity,FVector HitNormal,UPrimitiveComponent* Fragment)
{
 using namespace BodyFall;
 // PA owns the source pose. The visual MetaHuman receives the result
 // from NovaFinale6 and must never be indexed with the source bone table.
 auto* Skin=NativeBody?static_cast<USkinnedMeshComponent*>(NativeBody.Get()):PresentedBody();
 auto* SkinnedBody=Cast<USkeletalMesh>(Skin->GetSkinnedAsset());
 if(!SkinnedBody||ImpactState.IsValid()||(!NativeBody&&BodyPose->BoneSpaceTransforms.Num()!=SkinnedBody->GetRefSkeleton().GetNum()))return;
 if(auto* M=Cast<UMaterialInstanceDynamic>(Skin->GetMaterial(0)))
  M->SetVectorParameterValue(TEXT("Expression35"),FLinearColor(1,0,0,1));
 ImpactGuard40=false;ImpactFace40=0.;ImpactMinimum40=10000.;ImpactSamples40=0;
 // Let UpdateImpactLight own the close-up once control passes to the fall.
 if(Rim.IsValid())Rim->SetVisibility(false);
 ImpactState=MakeShared<FRunnerImpact>();
 auto& S=*ImpactState;
 BodyPose->SetVisibility(!NativeBody);
 // The capsule stays at the point of impact. The skinned silhouette may
 // extend well beyond the standing bounds during the fall.
 Skin->SetBoundsScale(3.35f);
 // Camera-local scale must not become part of the world-space fall.
 const bool HiddenHood=NativeBody&&NativeBody->IsFirstPersonRelevant();
 CourierView::SyncView(*this,false);
 if(HiddenHood)NativeBody->RefreshBoneTransforms();
 if(!NativeBody)S.Entry=BodyPose->BoneSpaceTransforms;
 FSkeleton Bones{SkinnedBody->GetRefSkeleton(),S.Entry,Skin->GetComponentTransform()};
 S.Origin=NativeBody?Skin->GetBoneLocation(NovaBody6?"pelvis":"hips31"):Bones.Point("hips31");
 S.Focus=NativeBody?Skin->GetBoneLocation(NovaBody6?"spine_04":"chest31"):Bones.Point("chest31");
 S.Strike=HitPoint;
 S.Body=Fragment;
 S.Ground=RubbleSupport(GetActorLocation()+FVector(0,0,-42));
 S.Weight=FMath::Clamp(HitVelocity.Size()/1140.,.24,1.);
 const double H=FMath::Max(35.,S.Origin.Z-S.Ground-16.);
 const double Drive=FMath::Clamp(-HitVelocity.Z*.23,74.,320.);
 S.DropTime=FMath::Clamp((FMath::Sqrt(Drive*Drive+1960.*H)-Drive)/980.,.19,1.1);
 const FVector Forward=GetActorForwardVector();
 FVector Push=(HitVelocity.GetSafeNormal2D()*FMath::Clamp(HitVelocity.Size2D()/180.,0.,1.)+
               HitNormal.GetSafeNormal2D()*.32+Forward*.22).GetSafeNormal2D();
 if(Push.IsNearlyZero())Push=Forward;
 S.Axis=Push;
 S.Land=S.Origin+Push*31.;
 if(Fragment){
  S.Last=Fragment->GetComponentTransform();
  S.ContactLocal=S.Last.InverseTransformPosition(HitPoint);
  S.Extent=Fragment->Bounds.BoxExtent;
  if(auto* PartMesh=Cast<UStaticMeshComponent>(Fragment);PartMesh&&PartMesh->GetStaticMesh()){
   const UStaticMesh* Asset=PartMesh->GetStaticMesh();
   const FString Label=Asset->GetName();
   S.Extent=Asset->GetBounds().BoxExtent*S.Last.GetScale3D().GetAbs();
   for(int j=0;j<3;j++){
    if(Label==FString("Rift")+FString::FromInt(j)){S.First=j*8;S.Count=8;}
    if(Label==FString("Shard")+FString::FromInt(j)){S.First=24+j*4;S.Count=4;}
   }
  }
  // Choose the nearest edge consistent with the contact impulse. This
  // identifies the contact face that must stay outside the flexed legs.
  double Cost=1.e9;
  for(int j=0;j<6;j++){
   const FVector Unit=S.Last.GetUnitAxis(j<2?EAxis::X:j<4?EAxis::Y:EAxis::Z)*(j%2?1.:-1.);
   if(Unit.SizeSquared2D()<.52)continue;
   const FVector D=Unit.GetSafeNormal2D();
   const double RimDistance=(S.Extent[j/2]-(S.Origin-S.Last.GetLocation()).Dot(Unit))/Unit.Size2D();
   const double Candidate=FMath::Abs(RimDistance-12.)-32.*Push.Dot(D);
   if(Candidate<Cost){
    Cost=Candidate;S.Axis=D;
    // A low, sideways hit meets the shin before the hips. Preserve
    // which side of the moving face the knees and boots started on.
    S.SideContact=(Fragment->Bounds.Origin.Z<S.Ground+99.&&RimDistance<32.)||
                  (HitVelocity.Z<-165.&&RimDistance>=-14.&&RimDistance<=115.);
    S.EdgeNormal=S.Last.InverseTransformVectorNoScale(Unit);
    S.EdgePoint=S.Last.InverseTransformPosition(S.Origin+D*RimDistance);
    S.Land=S.Origin+D*FMath::Clamp(RimDistance+(S.SideContact?22.:3.),8.,145.);
   }
  }
  S.StartEdge=S.Last.InverseTransformPosition(S.Land);
 }
 S.Side=FVector::UpVector^S.Axis;
 if(NativeBody){
  NovaImpact::Begin(*this,S,HitVelocity);
  return;
 }
 S.Roll=((S.Origin-HitPoint).Dot(S.Side)>0?1.:-1.)*(.14+.12*S.Weight);
 for(int j=0;j<4;j++){
  auto& L=S.Limbs[j];
  const auto& Names=Chains[j];
  const double Side=j%2?1.:-1.;
  L.PreviousRoot=Bones.Point(Names[0]);
  L.Hinge.Initial=L.Hinge.Position=Bones.Point(Names[1]);
  L.End.Initial=L.End.Position=Bones.Point(Names[2]);
  L.Upper=(L.Hinge.Initial-Bones.Point(Names[0])).Size();
  L.Lower=(L.End.Initial-L.Hinge.Initial).Size();
  for(FLink* P:{&L.Hinge,&L.End}){
   const double Scale=FMath::Clamp(1.-(P->Initial-HitPoint).Size()/214.,.1,1.);
   P->Speed=(HitVelocity*.18).GetClampedToMaxSize(290.)*Scale+
     S.Side*Side*(j<2?114.:45.)+S.Axis*(j<2?142.:18.)*S.Weight;
  }
  S.Targets[j]=j<2?L.End.Initial:S.Focus;
 }
}

void AZeroRunner::CaptureImpactRest(UPrimitiveComponent* Piece)
{
 if(ImpactState.IsValid()&&Piece==ImpactState->Body.Get()){
  ImpactState->Last=Piece->GetComponentTransform();
  ImpactState->AtRest=true;
 }
}

void AZeroRunner::TickImpactPose(float Dt)
{
 using namespace BodyFall;
 ImpactAge+=Dt;
 if(!ImpactState.IsValid()||Dt<=0.f)return;
 if(NativeBody){
  NovaImpact::Blend(*this,Dt);
  return;
 }
 auto& S=*ImpactState;
 auto* SkinnedBody=Cast<USkeletalMesh>(BodyPose->GetSkinnedAsset());
 if(!SkinnedBody||(ImpactAge>3.2f&&(S.AtRest||!S.Body.IsValid())))return;
 if(S.Body.IsValid()&&!S.AtRest)S.Last=S.Body->GetComponentTransform();
 const bool Response41=Contact41::Respond(*this);
 const double T=ImpactAge+S.Remainder41;
 const FVector Up=FVector::UpVector;
 // A descending slab can outrun the free fall. Use the displacement of
 // its point of contact to bring the shoulders around the rim in time.
 if(S.Body.IsValid()||S.AtRest){
  const double Travel=S.Strike.Z-S.Last.TransformPosition(S.ContactLocal).Z;
  S.ContactTravel=FMath::Max(S.ContactTravel,FMath::Clamp(Travel/113.,0.,1.));
 }
 const double EdgeFold=FMath::SmoothStep(0.,1.,S.ContactTravel);
 const double U=FMath::Max(S.ContactTravel,FMath::Clamp(T/S.DropTime,0.,1.));
 const double Fold=FMath::Max(EdgeFold,FMath::SmoothStep(0.,S.DropTime+.12,T));
 const double LandTime=FMath::Max(0.,T-S.DropTime);
 const double Shock=FMath::Exp(-10.*LandTime)*sin(27.*LandTime)*S.Weight;
 const auto Support=[&](FVector P){
  // Start below the top of the pinning slab. A downward trace from
  // above it would lift the entire character onto the fallen piece.
  P.Z=S.Ground+34.;
  FHitResult H;
  FCollisionQueryParams Skip(NAME_None,false,this);
  if(S.Body.IsValid())Skip.AddIgnoredComponent(S.Body.Get());
  if(GetWorld()->LineTraceSingleByObjectType(H,P,P-Up*240.,FCollisionObjectQueryParams(ECC_WorldStatic),Skip)
      &&!H.bStartPenetrating&&H.ImpactNormal.Z>.4)return FMath::Max(0.,H.ImpactPoint.Z);
  return S.Ground;
 };
 FVector Land=S.Land;
 if(S.Body.IsValid()||S.AtRest){
  // Drag follows a point on the rotating fragment. Break the constraint
  // when a tumbling piece rolls away instead of dragging the mesh forever.
  const FVector Drift=S.Last.TransformPosition(S.StartEdge)-S.Land;
  const double Stick=1.-FMath::SmoothStep(70.,180.,Drift.Size2D());
  Land+=FVector(Drift.X,Drift.Y,0).GetClampedToMaxSize(32.)*Stick;
 }
 FVector Pelvis=FMath::Lerp(S.Origin,Land,FMath::Max(EdgeFold,FMath::SmoothStep(0.,S.DropTime+.04,T)));
 // Stay next to a descending face even if the scene reports a side normal
 // at the instant of first contact. Resolve the hips before solving the legs.
 const FVector Normal40=S.Last.TransformVectorNoScale(S.EdgeNormal).GetSafeNormal();
 const FVector Plane40=Normal40.GetSafeNormal2D();
 const FVector Edge40=S.Last.TransformPosition(S.EdgePoint);
 if(Plane40.Dot(S.Axis)>.68&&S.Extent.GetMax()>35.&&S.Last.GetLocation().Z<S.Origin.Z+112.&&
     (Edge40-S.Origin).Dot(Plane40)>-13.&&(Edge40-S.Origin).Dot(Plane40)<116.)S.SideContact=true;
 if(S.SideContact&&Plane40.Dot(S.Axis)>.68){
  // Translate with the contact, leaving room for both femurs. A small
  // side load does not justify carrying the entire body off the impact.
  const double Radius40=FMath::Lerp(24.,58.,FMath::SmoothStep(.28,.98,S.ContactTravel));
  const FVector HipPlane40(Pelvis.X,Pelvis.Y,Support(Pelvis)+19.);
  const double Depth40=(Radius40-(HipPlane40-Edge40).Dot(Normal40))/FMath::Max(.5,Normal40.Size2D());
  if(Depth40>0.&&Depth40<155.)Pelvis+=Plane40*Depth40*Fold;
 }
 const double Back=GetActorForwardVector().Dot(S.Axis)>=0.?1.:-1.;
 const double RestHeight=Back>0?16.5:Response41?15.5:22.;
 const double PelvisSupport41=Support(Pelvis);
 Pelvis.Z=FMath::Lerp(S.Origin.Z,PelvisSupport41+RestHeight,.61*U+.39*U*U)+3.2*Shock;
 // Forward fall. Preserve the measured 17.77 cm skinned trunk envelope
 // on the compressive half of the rebound before solving limb lengths.
 // The mirrored pose rests on a different surface of the jacket.
 if(Response41)Pelvis.Z=FMath::Max(Pelvis.Z,PelvisSupport41+(Back>0.?17.9:15.4));
 ImpactDrop=S.Origin.Z-Pelvis.Z;
 auto& Local=BodyPose->BoneSpaceTransforms;
 const auto& Ref=SkinnedBody->GetRefSkeleton();
 Local=Ref.GetRefBonePose();
 FSkeleton B{Ref,Local,BodyPose->GetComponentTransform()};
 // Close the skinned lids in bind space first so the fall carries their
 // local offsets through the head rotation and the entry blend.
 if(Ref.FindBoneIndex("closure_l")!=INDEX_NONE){
  const auto BindFrame=B.World(Ref.FindBoneIndex("hood31"));
  const auto Tuck=[&](FName Bone,double Lift){
   const int32 LidId=Ref.FindBoneIndex(Bone);
   if(Local.IsValidIndex(LidId)){
    const FVector Wrap=GetActorForwardVector()*(Lift<0.?.29:.12);
    Local[LidId].AddToTranslation(BindFrame.InverseTransformVector(FVector::UpVector*Lift+Wrap));
   }
  };
  Tuck("closure_l",-.562);Tuck("closure_r",-.562);
  Tuck("lift_l",.261);Tuck("lift_r",.261);
 }
 const int HipId=Ref.FindBoneIndex("hips31");
 const int BaseId=Ref.GetParentIndex(HipId);
 const double Tilt=FMath::Clamp((Support(Pelvis+S.Axis*51.)-Support(Pelvis))/51.,-.18,.43);
 const FVector Spine=(S.Axis+Up*(Tilt+(Back>0?.07:.14))).GetSafeNormal();
 const FQuat BodyFrame=FQuat(Spine,S.Roll)*
    FRotationMatrix::MakeFromZX(Spine,-Back*Up).ToQuat()*GetActorQuat().Inverse();
 B.Swing("hips31",BodyFrame);
 B.Swing("back31",FQuat(S.Side,.065+.085*Shock));
 B.Swing("chest31",FQuat(Spine,-1.45*S.Roll+.075*Shock));
 // Turn the hood to the unloaded side instead of driving the face
 // straight down as the upper torso hits the surface.
 B.Swing("hood31",FQuat(Spine,(S.Roll>0.?1.:-1.)*(Back>0?1.16:.55))*FQuat(S.Side,-.06+.1*Shock));
 for(int i=0;i<Local.Num();i++){
  const double A=i==HipId?Fold:FMath::Max(EdgeFold,FMath::SmoothStep(.018,S.DropTime+.155,T));
  const FTransform Result=Local[i];
  Local[i].Blend(S.Entry[i],Result,float(A));
 }
 Local[HipId].SetLocation(B.World(BaseId).InverseTransformPosition(Pelvis));
 const FVector BeforeEntry41=Pelvis;
 double Shift41=0.;
 // During entry the top of the head can reach the slab while both ankles
 // and the pelvis are still below it. Test the live oriented bounds before
 // solving the limbs. Translate the spine as one chain, preserving its skin.
 if(!Plane40.IsNearlyZero()&&Plane40.Dot(S.Axis)>.68&&S.Extent.GetMax()>35.&&T<.52){
  const auto Margin40=[&](FVector Centre40,double R40){
   const FVector Dist40=S.Last.GetRotation().UnrotateVector(Centre40-S.Last.GetLocation()).GetAbs()-S.Extent;
   return Dist40.GetMax()-R40;
  };
  const auto Probe40=[&](double& Gap40){
   double Move40=0.;
   Gap40=1.e6;
   const auto Sphere40=[&](FVector P40,double Size40){
    const double HitGap40=Margin40(P40,Size40);
    Gap40=FMath::Min(Gap40,HitGap40);
    // Moving only the overlapping sample can move a neighboring sphere
    // through another face on a tipped slab. Clear the whole shoulder span.
    Move40=FMath::Max(Move40,(Size40+2.4-(P40-Edge40).Dot(Normal40))/FMath::Max(.5,Normal40.Size2D()));
   };
   Sphere40(FMath::Lerp(B.Point("hood31"),B.Point("crown31"),.54),12.8);
   Sphere40(B.Point("hood31"),9.5);
   Sphere40(B.Point("arm_l"),9.);
   Sphere40(B.Point("arm_r"),9.);
   Sphere40(B.Point("chest31"),13.);
   return Move40;
  };
  double Before40,After40;
  const double Clear40=Probe40(Before40);
  const double Shift40=Before40<0.?FMath::Clamp(Clear40,0.,116.):0.;
  Shift41=Shift40;
  if(Shift40>0.){
   Pelvis+=Plane40*Shift40;
   Local[HipId].SetLocation(B.World(BaseId).InverseTransformPosition(Pelvis));
  }
  Probe40(After40);
  if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPersona40"))){
   Report+=FString::Printf(TEXT("Entry frame %d, head and shoulder margins %.3f to %.3f cm, correction %.3f cm\n"),
      Frame-1,Before40,After40,Shift40);
   if(After40<-.5){
    ++Checks;++Failures;Report+=TEXT("FAIL upper-body proxy penetrated the slab during entry\n");
   }
  }
 }
 const double Integration41=double(Dt)+(ImpactAge==Dt?S.Remainder41:0.);
 const int Steps=FMath::Clamp(FMath::CeilToInt32(Integration41*120.),1,12);
 const double H=Integration41/Steps;
 ImpactContacts=0;ImpactFloorError=0.;
 FBar WorldBars[8];
 for(int n=0;n<S.Count;n++){
  const FBar& Rod=Bars[S.First+n];
  WorldBars[n]={S.Last.TransformPosition(FMath::Lerp(Rod.Foot,Rod.Tip,.72)),S.Last.TransformPosition(Rod.Tip)};
 }
 // Only existing exposed geometry participates. Project a sleeve, glove
 // or trouser contact onto the outside of the moving rod, with friction.
 const auto Separate=[&](FVector& A,FVector& Z,double Radius,bool FixedRoot){
  bool Touch=false;
  for(int n=0;n<S.Count;n++){
   const auto& Rod=WorldBars[n];
   FVector OnLimb,OnRod;
   FMath::SegmentDistToSegmentSafe(A,Z,Rod.Foot,Rod.Tip,OnLimb,OnRod);
   const FVector Gap=OnLimb-OnRod;
   const double Limit=Radius+(S.First<24?2.65:.96)*S.Last.GetScale3D().GetAbsMin();
   if(Gap.SizeSquared()<Limit*Limit){
    // A contact between joints applies leverage to both ends. Shoulders
    // and hip sockets stay anchored to the moving torso.
    const double Ratio=FMath::Clamp((OnLimb-A).Dot(Z-A)/FMath::Max(1.,(Z-A).SizeSquared()),0.,1.);
    const double Parent=FixedRoot?0.:1.-Ratio;
    const double Child=FixedRoot?FMath::Max(.16,Ratio):Ratio;
    const FVector Correction=(Gap.IsNearlyZero()?Up:Gap.GetSafeNormal())*
     FMath::Min(4.,(Limit-Gap.Size())/FMath::Max(.18,Parent*Parent+Child*Child));
    A+=Correction*Parent;
    Z+=Correction*Child;
    Touch=true;
   }
  }
  return Touch;
 };
 // A face anchored at impact height can move obliquely by several
 // centimetres before the feet arrive. Keep the full 3D normal.
 const FVector FaceNormal=Normal40;
 const FVector FaceAnchor=S.Last.TransformPosition(S.EdgePoint);
 const bool GuardSleeves40=T<.52&&FaceNormal.Dot(S.Axis)>.68&&S.Extent.GetMax()>35.&&
    (S.SideContact||FMath::Abs((FaceAnchor-Pelvis).Dot(FaceNormal))<72.);
 const bool GuardShins=S.SideContact&&FaceNormal.Dot(S.Axis)>.68&&
  FMath::Abs((FaceAnchor-Pelvis).Dot(FaceNormal))<67.;
 ImpactGuard40=GuardShins;
 ImpactFace40=GuardShins?(Pelvis-FaceAnchor).Dot(FaceNormal)-15.:0.;
 FString SupportRows41;
 const bool Measure41=Contact41::Record(*this);
 for(int j=0;j<4;j++){
  auto& L=S.Limbs[j];
  auto& Joint=L.Hinge;
  auto& End=L.End;
  const auto& Names=Chains[j];
  const bool Arm=j<2;
  const double Sign=j%2?1.:-1.;
  const FVector Out=S.Side*(Sign*Back);
  const FVector FinalRoot41=B.Point(Names[0]);
  const double Radius=Arm?7.8:10.6;
  Joint.Floor=Support(Joint.Position)+Radius;
  // The glove remains between the wrist and the ground after settling.
  // Only the boot needs the transient allowance during rolling contact.
  const double Pad41=Response41?FMath::SmoothStep(.08,.17,T)*(Arm?1.:1.-FMath::SmoothStep(.36,.62,T)):0.;
  End.Floor=Support(End.Position)+(Arm?6.5+(4.3-.8*FMath::SmoothStep(.35,.62,T))*Pad41:Response41?15.8+.7*Pad41:11.2);
  // During rearward rotation the swept boot reaches farther than its
  // stationary sole. Fade this volume out as the leg stops rotating.
  if(Response41&&!Arm&&Back<0.)End.Floor+=4.5*(1.-FMath::SmoothStep(.11,.32,T));
  for(int k=0;k<Steps;k++){
   // The shoulder and hip sockets are moving anchors. Feed each internal
   // solve its own portion of this exposure's travel, not a full-frame jump.
   const FVector Root=Response41?FMath::Lerp(L.PreviousRoot,FinalRoot41,(k+1.)/Steps):FinalRoot41;
   const FVector Mid0=Joint.Position,End0=End.Position;
   for(FLink* P:{&Joint,&End}){
    if(Response41&&Arm&&T>.085){
     // Friction against the jacket damps the rebound after the initial fold.
     P->Speed*=FMath::Exp(-H*5.8*(1.-FMath::SmoothStep(.16,.38,T)));
    }
    P->Speed.Z-=1050.*H;
    P->Position+=P->Speed*H;
   }
   // Position-based dynamics. Pull limbs around the shoulder and pelvis
   // in opposite directions, alternating mass-weighted distance and
   // support constraints. Live animation supplies the initial bend plane.
   const double Bias=FMath::Clamp(T*4.,0.,1.);
   const FVector LegSpread=GuardShins?Out*(j==2?15.:23.)-S.Axis*(j==2?51.:44.):
     Out*(j==2?16.:31.)-S.Axis*(j==2?76.:62.);
   const FVector Spread=Arm?Out*(j==0?39.:46.)+S.Axis*(j==0?23.:-14.):LegSpread;
   const FVector Guide=Root+Spread;
   End.Position+=FVector(Guide.X-End.Position.X,Guide.Y-End.Position.Y,0)*(H*H*Bias*92.);
   const FVector Bend=Arm?(-S.Axis*.87+Out*.52):GuardShins?
     (-S.Axis*.39+Out*.16+Up*(j==2?1.28:.93)):Out*.48+Up*.78;
   Joint.Position+=(Root+Bend*18.+Spread*.42-Joint.Position)*(H*H*Bias*54.);
   if(!Arm&&GuardShins){
    // Select a bent-knee solution rather than driving both legs flat
    // against the blocking side. Maintain the measured segment lengths.
    const double Spring40=FMath::Clamp(H*Bias*10.,0.,.21);
    const FVector Target40=Root-S.Axis*(j==2?27.:30.)+Out*(j==2?6.:10.)+Up*(j==2?28.:22.);
    Joint.Position=FMath::Lerp(Joint.Position,Target40,Spring40);
    const FVector Ankle40(Guide.X,Guide.Y,End.Floor+1.);
    End.Position=FMath::Lerp(End.Position,Ankle40,Spring40);
   }
   bool Touched=false;
   for(int Pass=0;Pass<6;Pass++){
    Joint.Position=Root+(Joint.Position-Root).GetSafeNormal()*L.Upper;
    const FVector Lower=End.Position-Joint.Position;
    const FVector Correction=(Lower-Lower.GetSafeNormal()*L.Lower);
    Joint.Position+=Correction*.36;End.Position-=Correction*.64;
    if(Pass==1||Pass==4){
     FVector Socket=Root;
     Touched|=Separate(Socket,Joint.Position,Radius*(Arm?1.:1.25),true);
     Touched|=Separate(Joint.Position,End.Position,Radius*.91,false);
    }
    if(!Arm&&GuardShins){
     for(FLink* P:{&Joint,&End}){
      const double Overlap=(P==&End?14.:12.)-(P->Position-FaceAnchor).Dot(FaceNormal);
      if(Overlap>0.)P->Position+=FaceNormal*Overlap;
     }
     End.Position.Z=FMath::Min(End.Position.Z,End.Floor+7.);
    }
    End.Position.Z=FMath::Max(End.Position.Z,End.Floor);
    Joint.Position.Z=FMath::Max(Joint.Position.Z,Joint.Floor);
   }
   if(Touched)++ImpactRodContacts;
   const auto Velocity=[&](FLink& P,const FVector& Old){
    const bool OnFloor=P.Position.Z<P.Floor+.15;
    const double Friction=Touched?31.:OnFloor?16.:2.9;
    P.Speed=((P.Position-Old)/H).GetClampedToMaxSize(890.)*FMath::Exp(-Friction*H);
   };
   Velocity(Joint,Mid0);Velocity(End,End0);
  }
  const FVector Root=FinalRoot41;
  L.PreviousRoot=Root;
  // Rotate the original bones about their own pivots. Approximation in
  // the solver can never stretch the rendered arms or legs.
  // Link constraints can move the rendered end back inside the face even
  // when the particle is clear. Limit its normal component and preserve
  // the measured length by rotating the remainder in the tangent plane.
  const auto Outside40=[&](FVector Start40,FVector Target40,double Length40,double Limit40){
   if(!(Arm?GuardSleeves40:GuardShins))return Target40;
   const FVector Aim40=(Target40-Start40).GetSafeNormal();
   const double Allow40=FMath::Clamp((Limit40-(Start40-FaceAnchor).Dot(FaceNormal))/Length40,-1.,1.);
   if(Aim40.Dot(FaceNormal)>=Allow40)return Target40;
   FVector Tangent40=FVector::VectorPlaneProject(Aim40,FaceNormal).GetSafeNormal();
   if(Tangent40.IsNearlyZero())Tangent40=Out;
   return Start40+Length40*(FaceNormal*Allow40+Tangent40*FMath::Sqrt(FMath::Max(0.,1.-Allow40*Allow40)));
  };
  const double Entry40=1.-FMath::SmoothStep(.15,.41,T);
  B.Aim(Names[0],Names[1],Outside40(Root,Joint.Position,L.Upper,Arm?9.2:13.+7.*Entry40));
  const FVector Hinge41=B.Point(Names[1]);
  FVector Next41=Outside40(Hinge41,End.Position,L.Lower,Arm?14.+7.*Entry40:16.+11.*Entry40);
  if(Response41&&(!Arm||Pad41>0.)){
   // The lower leg rotates about the knee. Clamping a particle alone leaves
   // the rendered endpoint below grade after the segment is normalized.
   const FVector Aim41=(Next41-Hinge41).GetSafeNormal();
   const double Limit41=FMath::Clamp((End.Floor-Hinge41.Z)/L.Lower,-1.,1.);
   if(Aim41.Z<Limit41){
    const FVector Flat41=Aim41.GetSafeNormal2D();
    Next41=Hinge41+L.Lower*(Flat41*FMath::Sqrt(1.-Limit41*Limit41)+Up*Limit41);
   }
  }
  B.Aim(Names[1],Names[2],Next41);
  const FVector Mid=B.Point(Names[1]),Tip=B.Point(Names[2]);
  if(Response41&&Arm&&GuardSleeves40){
   // Start the next integration from the articulated endpoints. A particle
   // left inside a slab would repeatedly pull the same sleeve through it.
   Joint.Position=Mid;
   End.Position=Tip;
   {
    for(FLink* Link:{&Joint,&End}){
     const double Clearance=(Link->Position-FaceAnchor).Dot(FaceNormal);
     if(Clearance<(Arm?15.:17.))Link->Speed-=FaceNormal*FMath::Min(0.,Link->Speed.Dot(FaceNormal));
    }
   }
  }
  if(Arm){
   const FName Palm=j?"middle_base_r":"middle_base_l";
   if(Ref.FindBoneIndex(Palm)!=INDEX_NONE){
    FVector PalmDir=(Tip-Mid).GetSafeNormal();
    PalmDir.Z=FMath::Max(-.18,PalmDir.Z);
    if(GuardSleeves40)PalmDir+=FaceNormal*FMath::Max(0.,.16-PalmDir.Dot(FaceNormal))*Entry40;
    const FQuat Relax=FQuat::FindBetweenNormals((B.Point(Palm)-Tip).GetSafeNormal(),PalmDir.GetSafeNormal());
    B.Swing(Names[2],FQuat::Slerp(FQuat::Identity,Relax,(GuardSleeves40?FMath::Max(.78*Entry40,FMath::SmoothStep(.06,.46,T)):FMath::SmoothStep(.06,.46,T))*.94));
   }
   if(GuardSleeves40&&Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPersona40"))){
    const double Clearance40=FMath::Min((Mid-FaceAnchor).Dot(FaceNormal)-7.8,(Tip-FaceAnchor).Dot(FaceNormal)-6.5);
    Report+=FString::Printf(TEXT("Sleeve frame %d side %d margin %.3f cm\n"),Frame-1,j,Clearance40);
    if(Clearance40<-.5){
     ++Checks;++Failures;Report+=TEXT("FAIL arm proxy entered slab\n");
    }
   }
   ImpactMotion=FMath::Max(ImpactMotion,(Tip-End.Initial).Size());
   S.Targets[j]=Tip+Up*5.;
  }else{
   const FName Sole=j==2?"sole_l":"sole_r";
   const FVector Toe=B.Point(Sole)-Tip;
   if(GuardShins){
    ImpactFace40=FMath::Min(ImpactFace40,FMath::Min((Mid-FaceAnchor).Dot(FaceNormal)-10.6,(Tip-FaceAnchor).Dot(FaceNormal)-11.2));
   }
   const FVector FloorDir=(GuardShins?Out+S.Axis*.8:-S.Axis+Out*.46).GetSafeNormal();
   const FQuat Roll=FQuat::FindBetweenNormals(Toe.GetSafeNormal(),(FloorDir*16.-Up*10.).GetSafeNormal());
   B.Swing(Names[2],FQuat::Slerp(FQuat::Identity,Roll,GuardShins?FMath::Max(EdgeFold,FMath::SmoothStep(.015,.29,T)):FMath::SmoothStep(.035,.48,T)));
  }
  if(Measure41){
   // Re-query below the articulated endpoints at publication. The solver's
   // floor constraints were sampled under their previous positions.
   const double TipRadius41=Arm?6.5:11.2;
   const FVector Extremity=B.Point(Arm?(j?"middle_base_r":"middle_base_l"):(j==2?"sole_l":"sole_r"));
   SupportRows41+=Contact41::Stamp(*this)+FString::Printf(TEXT(",%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n"),
    *Names[0].ToString(),int(Arm?GuardSleeves40:GuardShins),
    (Mid-FaceAnchor).Dot(FaceNormal)-Radius,(Tip-FaceAnchor).Dot(FaceNormal)-TipRadius41,
    Mid.Z-Joint.Floor,Tip.Z-End.Floor,Mid.Z-Support(Mid)-Radius,Tip.Z-Support(Tip)-TipRadius41,
    Extremity.Z-Support(Extremity));
  }
  if(Tip.Z<=End.Floor+1.65)++ImpactContacts;
  if(Mid.Z<=Joint.Floor+1.65)++ImpactContacts;
  ImpactFloorError=FMath::Max(ImpactFloorError,FMath::Max(End.Floor-Tip.Z,Joint.Floor-Mid.Z));
 }
 Contact41::Append(*this,TEXT("limbs41.csv"),
   TEXT("frame,engine,clock_s,chain,guard,hinge_face_cm,end_face_cm,hinge_solver_cm,end_solver_cm,hinge_support_cm,end_support_cm,marker_support_cm\n"),SupportRows41);
 if(GuardShins&&Fold>.98){
  ++ImpactSamples40;
  ImpactMinimum40=FMath::Min(ImpactMinimum40,ImpactFace40);
 }
 ImpactSpread40=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
   (B.Point("knee_l")-B.Point("leg_l")).GetSafeNormal().Dot((B.Point("knee_r")-B.Point("leg_r")).GetSafeNormal()),-1.,1.)));
 S.Targets[2]=B.Point("hood31")+Up*9.;
 S.Targets[3]=B.Point("chest31")+Up*14.;
 const FVector Goal=FMath::Lerp(Pelvis,S.Targets[2],.49);
 S.Focus=FMath::Lerp(S.Focus,Goal,1.-FMath::Exp(-14.*Dt));
 // This is the post-physics tick. Publish the constrained skin now, in
 // the same frame as the moving fragment and the results camera.
 BodyPose->RefreshBoneTransforms();
 Contact41::Pose(*this,S.Last,S.Extent,TEXT("impact"),T,-1.,BeforeEntry41,Pelvis,Shift41);
 UpdateImpactLight(*this,S);
}

void AZeroRunner::ImpactCamera(float Dt,FMinimalViewInfo& View)
{
 if(Finale5.Active){Finale5.Camera(*this,View,Dt);return;}
 if(!ImpactState.IsValid())return;
 auto& S=*ImpactState;
 // Reserve the left of the frame for results. Keep the subject at
 // x=.695 independently of focal length and supported aspect ratio.
 const double T=ImpactAge;
 const double Dolly=FMath::SmoothStep(.11,1.38,T);
 const double Distance=FMath::Lerp(305.,S.SideContact?312.:245.,Dolly);
 const double Fov=FMath::Lerp(60.,52.,Dolly);
 const double Half=Distance*FMath::Tan(FMath::DegreesToRadians(Fov*.5));
 const FVector Target=S.Focus-S.Axis*(5.+(1.-Dolly)*11.);
 const double OrbitOffset=FMath::Lerp(-5.,3.,Dolly);
 // A small, fixed set of camera positions around the outward hemisphere.
 // Each pair favors an exposed shoulder and the raised edge behind it.
 static const double Azimuth[]={-62.,58.,-28.,30.,-82.,84.,0.,-41.,41.,0.};
 static const double Elevation[]={34.,34.,45.,45.,48.,48.,56.,64.,64.,78.};
 const auto Lens=[&](int Id,FVector& P,FRotator& R){
  R={-Elevation[Id],S.Axis.Rotation().Yaw+180.+Azimuth[Id]+OrbitOffset,0.};
  P=Target-R.RotateVector({Distance,.39*Half,0.});
 };
 if(S.NextView<=T){
  // Moving Chaos bodies ignore ECC_Camera. Include them and the settled
  // instanced rubble in the same object query, skipping the runner capsule.
  FCollisionObjectQueryParams Mask(ECC_WorldStatic);
  Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
  Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
  FCollisionQueryParams Skip(NAME_None,false,this);
  const int Current=S.ViewIndex;
  int Best=-1,Seen=0;
  for(int k=0;k<int(UE_ARRAY_COUNT(Azimuth));k++){
   const int Choice=k==0?Current:k<=Current?k-1:k;
   FVector P;
   FRotator R;
   Lens(Choice,P,R);
   if(GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(12),Skip))continue;
   int AngleMerit=Choice==Current?2:0,Visible=0;
   for(int n=3;n>=0;n--){
    const FVector Local=R.UnrotateVector(S.Targets[n]-P);
    if(Local.X<20.||Local.Y<-.08*Half||Local.Y>Half*.98||FMath::Abs(Local.Z)>Half*.55)continue;
    FHitResult H;
    if(!GetWorld()->LineTraceSingleByObjectType(H,P,S.Targets[n],Mask,Skip)){
     ++Visible;
     AngleMerit+=n==2?6:n==3?4:1;
    }
   }
   if(AngleMerit>Best){Best=AngleMerit;S.ViewIndex=Choice;Seen=Visible;}
   if(AngleMerit>=11)break;
  }
  if(S.ViewIndex!=Current&&PC&&PC->PlayerCameraManager)
   PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  ImpactVisible=Seen;
  // Let the first impact read from one side before evaluating a new lens.
  S.NextView=T+(T<.26?.28:T<1.7?.095:.28);
 }
 View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 View.FOV=float(Fov);
 Lens(S.ViewIndex,View.Location,View.Rotation);
 Eye=View.Location;
}
