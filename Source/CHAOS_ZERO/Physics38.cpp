#include "Physics38.h"
#include "Zero.h"
#include "Dynamics37.inl"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "PBDRigidsSolver.h"
#include "EventManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ScopeLock.h"

namespace Physics38
{
namespace
{
constexpr int Rates[]={15,30,60,120,144,0};
constexpr int Variable[]={15,60,120,30,144,60};
constexpr int Count=6;
constexpr double FloorZ=9300.;
constexpr double Half=35.;
constexpr int Bodies=5;
constexpr double Duration39=6.;

double StackSeparation39(const FVector& Delta,const FQuat& Lower,const FQuat& Upper)
{
 const FVector A[]={Lower.GetAxisX(),Lower.GetAxisY(),Lower.GetAxisZ()};
 const FVector B[]={Upper.GetAxisX(),Upper.GetAxisY(),Upper.GetAxisZ()};
 double Best=-1.e9;
 const auto Project=[&](const FVector& V){
  const double Length=V.Size();
  if(Length<=1.e-8)return;
  const FVector N=V/Length;
  double Distance=FMath::Abs(N.Dot(Delta));
  for(int I=0;I<3;++I)Distance-=Half*(FMath::Abs(N.Dot(A[I]))+FMath::Abs(N.Dot(B[I])));
  Best=FMath::Max(Best,Distance);
 };
 for(const FVector& N:A)Project(N);
 for(const FVector& N:B)Project(N);
 for(const FVector& X:A)for(const FVector& Y:B)Project(X^Y);
 return Best;
}

void Gate(AZeroRunner& G,bool OK,const FString& Message);
#include "PhysicsSweep40.inl"

// Keep probes separate from the live city simulation and its retention counters.
struct FTrial
{
 FSweep40 Sweep;
 int Group=0,Step=0;
 double Elapsed=0.,PreviousDt=0.,FastestGap=0.,MaxClockError=0.;
 double MaxFlight=0.,MaxVelocity=0.;
 double MinSAT=0.,RestGap=0.,RestV=0.,RestW=0.,FastAt22=-1.;
 int RestSamples=0;
 FCriticalSection AdvanceLock;
 FDelegateHandle AdvanceHandle;
 TArray<double> Intervals;
 FString Advances=TEXT("hz,step,world_dt,advance_count,advance_total,advance_max,wall_dt\n");
 double LastWall=0.,MaxAdvanceError=0.;
 bool Simulated=true,Armed=false;
 TWeakObjectPtr<AActor> Deck;
 TWeakObjectPtr<UStaticMeshComponent> Body[Bodies];
 FRandomStream Noise;
 FString Samples=TEXT("hz,step,index,t,dt,x,y,z,vx,vy,vz,wx,wy,wz,qx,qy,qz,qw,mass,ix,iy,iz,gap,gravity\n");
 FString Contacts=TEXT("case,x0,y0,z0,x1,y1,z1,ax,ay,az,aw,bx,by,bz,bw,hit,toi,gap\n");
 double Seconds(int Frame)const
 {
  return 1./(Rates[Group]?Rates[Group]:Variable[Frame%Count]);
 }
 void Spawn(AZeroRunner& Owner)
 {
  Elapsed=FastestGap=MaxClockError=MaxFlight=MaxVelocity=0.;
  RestGap=RestV=RestW=MinSAT=MaxAdvanceError=0.;
  FastAt22=-1.;
  RestSamples=0;
  Step=0;
  Simulated=true;
  Intervals.Reset();
  // Solver callbacks may execute on a worker. Only capture raw durations.
  // A pre-advance callback can itself enclose internal integration steps.
  auto* Solver=Owner.GetWorld()->GetPhysicsScene()->GetSolver();
  AdvanceHandle=Solver->AddPreAdvanceCallback(FSolverPreAdvance::FDelegate::CreateLambda([this](Chaos::FReal SecondsAdvanced){
   FScopeLock Guard(&AdvanceLock);
   if(SecondsAdvanced>0.)Intervals.Add(double(SecondsAdvanced));
  }));
  Noise.Initialize(Owner.Seed);
  Deck=Owner.Part(TEXT("Cube"),TEXT("Masonry"),{0.,0.,FloorZ-6.},{4200.,3400.,12.},FRotator::ZeroRotator,true);
  Deck->SetActorHiddenInGame(true);
  for(int K=0;K<Bodies;++K){
   // 0 vertical free fall, 1 oblique spin, 2 fast CCD, 3 and 4 stack.
   const FVector Where(K<3?-1200.+K*700.:1110.,0.,FloorZ+420.+(K==4?75.:0.));
   AActor* Actor=Owner.Part(TEXT("Cube"),TEXT("Masonry"),Where,FVector(2.*Half),FRotator::ZeroRotator,true);
   Actor->SetActorHiddenInGame(true);
   auto* C=CastChecked<UStaticMeshComponent>(Actor->GetRootComponent());
   Body[K]=C;
   C->SetCollisionProfileName(TEXT("PhysicsActor"));
   C->SetLinearDamping(0.f);
   C->SetAngularDamping(0.f);
   C->SetUseCCD(true);
   C->SetSimulatePhysics(true);
   const FVector V=K==1?FVector(211.,-86.,-195.):K==2?FVector(0.,0.,-2150.):FVector::ZeroVector;
   C->SetPhysicsLinearVelocity(V);
   C->SetPhysicsAngularVelocityInRadians(K==1?Noise.VRand()*2.:FVector::ZeroVector);
  }
  if(Sweep.Enabled)Sweep.Spawn(Owner,Rates[Group]);
 }
 void Clear(AZeroRunner& Owner)
 {
  Owner.GetWorld()->GetPhysicsScene()->GetSolver()->RemovePreAdvanceCallback(AdvanceHandle);
  if(Sweep.Enabled)Sweep.Clear(Owner);
  for(auto& C:Body)if(C.IsValid())C->GetOwner()->Destroy();
  if(Deck.IsValid())Deck->Destroy();
 }
 void Sample(AZeroRunner& Owner,double Dt)
 {
  const double Gravity=Owner.GetWorld()->GetGravityZ();
  const double Used=Step?PreviousDt:0.;
  Elapsed+=Used;
  const double Now=FPlatformTime::Seconds();
  {
   FScopeLock Guard(&AdvanceLock);
   double Total=0.,Peak=0.;
   for(double Interval:Intervals){Total+=Interval;Peak=FMath::Max(Peak,Interval);}
   Advances+=FString::Printf(TEXT("%d,%d,%.9f,%d,%.9f,%.9f,%.9f\n"),
     Rates[Group],Step,Used,Intervals.Num(),Total,Peak,Step?Now-LastWall:0.);
   MaxAdvanceError=FMath::Max(MaxAdvanceError,FMath::Abs(Total-Used));
   Intervals.Reset();
  }
  LastWall=Now;
  MaxClockError=FMath::Max(MaxClockError,FMath::Abs(Dt-Seconds(Step)));
  FVector Bottom=FVector::ZeroVector;
  FQuat BottomQ=FQuat::Identity;
  const bool Rest=Elapsed>=Duration39-.25;
  if(Rest)++RestSamples;
  for(int K=0;K<Bodies;++K){
   auto* C=Body[K].Get();
   if(!C){Simulated=false;continue;}
   const FVector P=C->GetComponentLocation()-FVector(0.,0.,FloorZ);
   const FQuat Q=C->GetComponentQuat();
   const FVector V=C->GetPhysicsLinearVelocity(),W=C->GetPhysicsAngularVelocityInRadians();
   const FVector I=C->GetInertiaTensor();
   const double M=C->GetMass();
   const double Gap=P.Z-Half*Q.UnrotateVector(FVector::UpVector).GetAbs().Dot(FVector::OneVector);
   Simulated&=C->IsSimulatingPhysics()&&M>0.&&I.GetMin()>0.&&!P.ContainsNaN()&&!V.ContainsNaN()&&!W.ContainsNaN()&&Q.IsNormalized()&&
    FMath::Abs(P.X)<=2039.&&FMath::Abs(P.Y)<=1639.;
   FastestGap=FMath::Min(FastestGap,Gap);
   if(K==2&&Elapsed>=2.2&&FastAt22<0.)FastAt22=V.Size();
   if(K==3){Bottom=P;BottomQ=Q;}
   const double Support=K==4?StackSeparation39(P-Bottom,BottomQ,Q):Gap;
   if(K==4){
    MinSAT=FMath::Min(MinSAT,Support);
    Simulated&=P.Z>Bottom.Z&&FVector::Dist2D(P,Bottom)<2.*Half;
   }
   if(Rest){
    RestGap=FMath::Max(RestGap,FMath::Abs(Support));
    RestV=FMath::Max(RestV,V.Size());
    RestW=FMath::Max(RestW,W.Size());
   }
   if(!K&&Elapsed<=.40001){
    MaxFlight=FMath::Max(MaxFlight,FMath::Abs(P.Z-420.-.5*Gravity*Elapsed*Elapsed));
    MaxVelocity=FMath::Max(MaxVelocity,FMath::Abs(V.Z-Gravity*Elapsed));
   }
   Samples+=FString::Printf(TEXT("%d,%d,%d,%.9f,%.9f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.7f,%.7f,%.7f,%.7f,%.6f,%.5f\n"),
    Rates[Group],Step,K,Elapsed,Used,P.X,P.Y,P.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z,Q.X,Q.Y,Q.Z,Q.W,M,I.X,I.Y,I.Z,Gap,Gravity);
  }
  if(Sweep.Enabled)Sweep.Sample(Step,Elapsed);
  PreviousDt=Dt;
  ++Step;
 }
};

void Gate(AZeroRunner& G,bool OK,const FString& Message)
{
 ++G.Checks;
 if(!OK)++G.Failures;
 G.Report+=(OK?TEXT("PASS "):TEXT("FAIL "))+Message+TEXT("\n");
}

void CapsuleControls(AZeroRunner& G,FTrial& S)
{
 // Probe the actual continuous relative-motion narrow phase with paired
 // paths. Each offset path clears the full circumscribed sphere by >40 cm.
 FRandomStream Angles(G.Seed);
 int FalseHit=0,Miss=0;
 double Largest=0.;
 const FVector Extent(38.,64.5,24.);
 for(int K=0;K<128;++K){
  FQuat A=FQuat::Identity,B=FQuat::Identity;
  FVector P,R;
  if(K<64){
   const FVector AxisA=Angles.VRand(),AxisB=Angles.VRand();
   A=K<2?FQuat::Identity:FQuat(AxisA,Angles.FRand()*2.);
   B=K<2?A:FQuat(AxisB,Angles.FRand()*1.4)*A;
   const double Slide=K<2?0.:Angles.FRandRange(-12.f,12.f);
   P=FVector(K%2?161.:0.,Slide,330.);
   R=FVector(P.X,-Slide,-330.);
  }else{
   // Paired parallel passes on either side of the tangent plane. Roll about
   // local X preserves that plane and rotates the two supporting edge axes.
   FRandomStream Pair(G.Seed+7919*(K/2));
   const FQuat Yaw(FVector::UpVector,double(Pair.FRandRange(-3.f,3.f)));
   A=Yaw*FQuat(FVector::ForwardVector,double(Pair.FRandRange(-.3f,.3f)));
   B=Yaw;
   const double Margin=.05*(1+(K/2)%8);
   P=Yaw.RotateVector(FVector(74.+(K%2?Margin:-Margin),0.,148.));
   R=FVector(P.X,P.Y,0.);
  }
  double At=0.,Gap=0.;
  FVector Point,Normal;
  const bool Hit=Dynamics37::FirstBoxContact(FVector::ZeroVector,FVector::ZeroVector,
   FTransform(A,P),FTransform(B,R),Extent,36.,94.,At,Point,Normal);
  if(Hit){
   if(K%2)++FalseHit;
   // Uniformly resample the independent axis at 0.57 mm spacing.
   const FVector Center=FMath::Lerp(P,R,At);
   const FQuat Q=FQuat::Slerp(A,B,At);
   Gap=1.e6;
   for(int I=0;I<=2048;I++){
    const FVector Z=Q.UnrotateVector(FVector(0.,0.,58.*(I/1024.-1.))-Center);
    Gap=FMath::Min(Gap,(Z.GetAbs()-Extent).ComponentMax(FVector::ZeroVector).Size()-36.);
   }
   Largest=FMath::Max(Largest,FMath::Abs(Gap));
  }else if(!(K%2))++Miss;
  S.Contacts+=FString::Printf(TEXT("%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%d,%.10f,%.7f\n"),
   K,P.X,P.Y,P.Z,R.X,R.Y,R.Z,A.X,A.Y,A.Z,A.W,B.X,B.Y,B.Z,B.W,int(Hit),Hit?At:-1.,Gap);
 }
 Gate(G,FalseHit==0&&Miss==0&&Largest<=.05,
  FString::Printf(TEXT("39 capsule controls FP %d/64 FN %d/64 max abs gap %.6f cm"),FalseHit,Miss,Largest));
}
}

bool Tick(AZeroRunner& G,float Dt)
{
 // Only a single application-scoped test is run per packaged process.
 static FTrial S;
 if(S.Group>=Count)return true;
 if(G.Clock<1.25f)return false;
 static double Wall=0.;
 const double Spare=1./50.-(FPlatformTime::Seconds()-Wall);
 if(Spare>0.)FPlatformProcess::SleepNoStats(float(Spare));
 Wall=FPlatformTime::Seconds();
 if(!S.Armed){
  if(S.Group==0){
   const auto* Phys=UPhysicsSettings::Get();
   G.Report+=FString::Printf(TEXT("38 solver seed %d, MaxPhysicsDeltaTime %.8f, substepping %d, substep %.8f, max %d\n"),
    G.Seed,double(Phys->MaxPhysicsDeltaTime),int(Phys->bSubstepping),double(Phys->MaxSubstepDeltaTime),Phys->MaxSubsteps);
   CapsuleControls(G,S);
   S.Sweep.Enabled=FParse::Param(FCommandLine::Get(),TEXT("ZeroPhysicsSweep40"));
  }
  // Set the next world's interval before spawning anything. Samples taken
  // at pre-physics read the previous step's integrated positions.
  UGameplayStatics::SetGlobalTimeDilation(&G,float(30.*S.Seconds(0)));
  S.Armed=true;
  return false;
 }
 if(!S.Deck.IsValid())S.Spawn(G);
 S.Sample(G,double(Dt));
 if(S.Elapsed<Duration39&&S.Step<950){
  UGameplayStatics::SetGlobalTimeDilation(&G,float(30.*S.Seconds(S.Step)));
  return false;
 }
 const int Hz=Rates[S.Group];
 constexpr double Bound=1.8;
 Gate(G,S.Simulated&&S.MaxClockError<=.0001&&S.Elapsed>=Duration39,
   FString::Printf(TEXT("38 rate %d dt max error %.7f s, elapsed %.6f s, samples %d"),Hz,S.MaxClockError,S.Elapsed,S.Step));
 Gate(G,S.MaxFlight<=Bound&&S.MaxVelocity<=1.,
   FString::Printf(TEXT("38 rate %d flight max %.5f / %.5f cm, velocity %.5f cm/s"),Hz,S.MaxFlight,Bound,S.MaxVelocity));
 Gate(G,S.MaxAdvanceError<=.0001,FString::Printf(TEXT("39 rate %d solver advance sum error %.8f s"),Hz,S.MaxAdvanceError));
 Gate(G,S.FastestGap>=-.70&&S.MinSAT>=-1.40,
   FString::Printf(TEXT("39 rate %d min deck gap %.5f cm, stack SAT %.5f cm"),Hz,S.FastestGap,S.MinSAT));
 Gate(G,S.RestSamples>=3&&S.RestGap<=.35&&S.RestV<=2.&&S.RestW<=.05,
   FString::Printf(TEXT("39 rate %d final window %d samples max gap %.5f cm velocity %.5f cm/s spin %.5f rad/s fast at 2.2 s %.5f cm/s"),
    Hz,S.RestSamples,S.RestGap,S.RestV,S.RestW,S.FastAt22));
 S.Clear(G);
 S.Armed=false;
 ++S.Group;
 if(S.Group<Count)return false;
 UGameplayStatics::SetGlobalTimeDilation(&G,1.f);
 if(S.Sweep.Enabled)S.Sweep.Save(G);
 Gate(G,FFileHelper::SaveStringToFile(S.Samples,*(G.Folder/TEXT("solver38.csv")))&&
        FFileHelper::SaveStringToFile(S.Advances,*(G.Folder/TEXT("advance39.csv")))&&
        FFileHelper::SaveStringToFile(S.Contacts,*(G.Folder/TEXT("capsule38.csv"))),TEXT("38 solver histories persisted"));
 return true;
}
}
