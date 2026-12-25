// Standalone Test route. Never simulate the player or the menu component.
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"

namespace NovaDrop40
{
static bool Tick(AZeroRunner& G,float Dt)
{
 struct FTrial40
 {
  TWeakObjectPtr<ASkeletalMeshActor> Doll;
  TWeakObjectPtr<AActor> Deck;
  int Frame=0,Rest=0;
  double T=0.,Previous=0.,Start=0.,MinGap=1.e6,MaxV=0.,MaxSpin=0.,MaxJoint=0.;
  double RestGap=0.,RestSpeed=0.,RestSpin=0.,MinFall=1.e6,FirstTouch=-1.;
  FString Trace=TEXT("frame,t,dt,id,bone,mass,x,y,z,vx,vy,vz,wx,wy,wz,qx,qy,qz,qw,cx,cy,cz,axis_z,radius,length,gap,awake\n");
 };
 static FTrial40 S;
 if(G.Clock<1.25f)return false;
 const FVector Origin(0.,0.,12900.);
 const auto Check=[&](bool Ok,const FString& Line){
  ++G.Checks;
  if(!Ok)++G.Failures;
  G.Report+=(Ok?TEXT("PASS "):TEXT("FAIL "))+Line+TEXT("\n");
 };
 const auto Finish=[&](const TCHAR* Problem){
  if(Problem)Check(false,Problem);
  if(S.Doll.IsValid())S.Doll->Destroy();
  if(S.Deck.IsValid())S.Deck->Destroy();
  Check(FFileHelper::SaveStringToFile(S.Trace,*(G.Folder/TEXT("nova_drop40.csv"))),TEXT("40 Nova body history saved"));
  return true;
 };
 if(!S.Frame){
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Zero/Kit/SK_Nova40.SK_Nova40"));
  auto* Asset=Mesh?Mesh->GetPhysicsAsset():nullptr;
  if(!Asset||Asset->GetPathName()!=TEXT("/Game/Zero/Kit/PA_Nova40.PA_Nova40")||
     Asset->SkeletalBodySetups.Num()!=16||Asset->ConstraintSetup.Num()!=15)return Finish(TEXT("40 Nova mesh or assigned physics mismatch"));
  S.Deck=G.Part(TEXT("Cube"),TEXT("Masonry"),Origin-FVector(0.,0.,10.),FVector(2400.,2400.,20.),FRotator::ZeroRotator,true);
  S.Doll=G.GetWorld()->SpawnActor<ASkeletalMeshActor>(Origin+FVector(0.,0.,175.),FRotator(77.,0.,17.));
  if(!S.Doll.IsValid()||!S.Deck.IsValid())return Finish(TEXT("40 Nova isolation spawn failed"));
  S.Deck->SetActorHiddenInGame(true);
  S.Doll->SetActorHiddenInGame(true);
  auto* C=S.Doll->GetSkeletalMeshComponent();
  C->SetSkeletalMesh(Mesh,true);
  C->SetCollisionProfileName(TEXT("Ragdoll"));
  C->SetGenerateOverlapEvents(false);
  C->SetSimulatePhysics(true);
  C->SetAllBodiesSimulatePhysics(true);
  C->SetAllBodiesPhysicsBlendWeight(1.f);
  C->WakeAllRigidBodies();
  G.Report+=FString::Printf(TEXT("40 Nova SK_Nova40 PA_Nova40 16 bodies 15 joints seed %d gravity %.4f cm/s2 initial height 175 pitch 77 roll 17\n"),
   G.Seed,double(G.GetWorld()->GetGravityZ()));
 }
 if(!S.Doll.IsValid()||!S.Deck.IsValid())return Finish(TEXT("40 Nova isolated actors lost"));
 auto* C=S.Doll->GetSkeletalMeshComponent();
 auto* PA=C->GetPhysicsAsset();
 if(!PA||PA->SkeletalBodySetups.Num()!=16||PA->ConstraintSetup.Num()!=15)return Finish(TEXT("40 Nova asset lost"));
 S.T+=S.Previous;
 double Gap=1.e6,Speed=0.,Spin=0.,Mass=0.,Height=0.;
 TMap<FName,FTransform> Poses;
 for(int K=0;K<16;++K){
  const auto* Setup=PA->SkeletalBodySetups[K].Get();
  if(!Setup||Setup->AggGeom.SphylElems.Num()!=1)return Finish(TEXT("40 Nova unexpected body geometry"));
  const FName Bone=Setup->BoneName;
  auto* Body=C->GetBodyInstance(Bone);
  if(!Body||!Body->IsInstanceSimulatingPhysics())return Finish(TEXT("40 Nova inactive rigid body"));
  const FTransform T=Body->GetUnrealWorldTransform(false);
  const FVector V=Body->GetUnrealWorldVelocity(),W=Body->GetUnrealWorldAngularVelocityInRadians();
  if(T.ContainsNaN()||V.ContainsNaN()||W.ContainsNaN()||!T.GetRotation().IsNormalized())return Finish(TEXT("40 Nova nonfinite state"));
  Poses.Add(Bone,T);
  const auto& Capsule=Setup->AggGeom.SphylElems[0];
  const FVector Center=T.TransformPosition(Capsule.Center)-Origin,P=T.GetLocation()-Origin;
  const FQuat Q=T.GetRotation();
  const double AxisZ=(Q*Capsule.Rotation.Quaternion()).GetAxisZ().Z;
  const double Bottom=Center.Z-double(Capsule.Radius)-.5*double(Capsule.Length)*FMath::Abs(AxisZ);
  const double Kg=Body->GetBodyMass();
  if(!(Kg>0.)||FMath::Abs(Center.X)>1100.||FMath::Abs(Center.Y)>1100.)return Finish(TEXT("40 Nova mass or deck bounds"));
  Mass+=Kg;
  Height+=Center.Z*Kg;
  Gap=FMath::Min(Gap,Bottom);
  Speed=FMath::Max(Speed,V.Size());
  Spin=FMath::Max(Spin,W.Size());
  S.Trace+=FString::Printf(TEXT("%d,%.9f,%.9f,%d,%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.6f,%.6f,%.6f,%.9f,%.5f,%.5f,%.6f,%d\n"),
    S.Frame,S.T,S.Previous,K,*Bone.ToString(),Kg,P.X,P.Y,P.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z,Q.X,Q.Y,Q.Z,Q.W,
    Center.X,Center.Y,Center.Z,AxisZ,double(Capsule.Radius),double(Capsule.Length),Bottom,int(Body->IsInstanceAwake()));
 }
 if(Poses.Num()!=16||FMath::Abs(Mass-67.7)>.05)return Finish(TEXT("40 Nova distinct body or total mass mismatch"));
 for(const auto& Joint:PA->ConstraintSetup){
  if(!Joint)return Finish(TEXT("40 Nova joint missing"));
  const auto& J=Joint->DefaultInstance;
  const auto* A=Poses.Find(J.ConstraintBone1);
  const auto* B=Poses.Find(J.ConstraintBone2);
  if(!A||!B)return Finish(TEXT("40 Nova joint body mismatch"));
  S.MaxJoint=FMath::Max(S.MaxJoint,FVector::Distance(A->TransformPosition(J.Pos1),B->TransformPosition(J.Pos2)));
 }
 Height/=Mass;
 if(!S.Frame)S.Start=Height;
 if(Gap<=.5&&S.FirstTouch<0.)S.FirstTouch=S.T;
 S.MinGap=FMath::Min(S.MinGap,Gap);
 S.MaxV=FMath::Max(S.MaxV,Speed);
 S.MaxSpin=FMath::Max(S.MaxSpin,Spin);
 if(S.T>=7.5){
  ++S.Rest;
  S.RestGap=FMath::Max(S.RestGap,FMath::Abs(Gap));
  S.RestSpeed=FMath::Max(S.RestSpeed,Speed);
  S.RestSpin=FMath::Max(S.RestSpin,Spin);
  S.MinFall=FMath::Min(S.MinFall,S.Start-Height);
 }
 S.Previous=Dt;
 ++S.Frame;
 if(S.T<8.&&S.Frame<2000&&Gap>-20.&&Speed<4000.)return false;
 Check(S.T>=8.&&S.Rest>=5&&S.MinFall>=120.&&S.FirstTouch>.2&&S.FirstTouch<1.2,
  FString::Printf(TEXT("40 Nova %.4f s frames %d first contact %.5f s mass %.4f kg minimum sustained drop %.4f cm"),S.T,S.Frame,S.FirstTouch,Mass,S.MinFall));
 Check(S.MinGap>=-2.&&S.MaxV<1800.&&S.MaxSpin<80.&&S.MaxJoint<=6.,
  FString::Printf(TEXT("40 Nova lowest signed gap %.5f cm peak speed %.5f cm/s spin %.5f rad/s joint error %.5f cm"),S.MinGap,S.MaxV,S.MaxSpin,S.MaxJoint));
 Check(S.Rest>=5&&S.RestGap<=.5&&S.RestSpeed<=2.&&S.RestSpin<=.10,
  FString::Printf(TEXT("40 Nova rest samples %d worst support %.5f cm speed %.5f cm/s spin %.5f rad/s"),S.Rest,S.RestGap,S.RestSpeed,S.RestSpin));
 return Finish(nullptr);
}
}
