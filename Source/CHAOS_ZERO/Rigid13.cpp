#include "Rigid13.h"
#include "Zero.h"
#include "Topple10.h"
#include "Body12.h"
#include "Rival8.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "Physics/Experimental/PhysScene_Chaos.h"

namespace Rigid13
{
bool Old()
{
#if UE_BUILD_DEVELOPMENT
 static const bool Control=FParse::Param(FCommandLine::Get(),TEXT("ZeroOldDebris13"));
 return Control;
#else
 return false;
#endif
}
int32 Falls(const AZeroRunner& G)
{
 static constexpr int32 Room[]={104,150,210,280};
 return Old()?104:Room[FMath::Clamp(int32(G.Quality),0,3)];
}
int32 Loose(const AZeroRunner& G)
{
 static constexpr int32 Room[]={130,300,640,1000};
 return Old()?0:Room[FMath::Clamp(int32(G.Quality),0,3)];
}

FBody Make(AZeroRunner& G,const FVector& P,const FQuat& Q,const FVector& Half,double Kg,bool Moves)
{
 auto* Cube=G.MeshFor("Cube");
 auto* Setup=Cube?Cube->GetBodySetup():nullptr;
 auto* Scene=G.GetWorld()?G.GetWorld()->GetPhysicsScene():nullptr;
 if(!Setup||!Scene||P.ContainsNaN()||Q.ContainsNaN())return nullptr;
 auto* B=new FBodyInstance;
 B->SetObjectType(Moves?ECC_PhysicsBody:ECC_WorldDynamic);
 B->SetResponseToAllChannels(ECR_Ignore);
 // A storey that still stands only holds debris. The walls of the street do not stop it.
 if(Moves){B->SetResponseToChannel(ECC_WorldStatic,ECR_Block);B->SetResponseToChannel(ECC_WorldDynamic,ECR_Block);}
 B->SetResponseToChannel(ECC_PhysicsBody,ECR_Block);
 B->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly,false);
 B->bSimulatePhysics=Moves;
 B->bEnableGravity=Moves;
 B->bStartAwake=true;
 B->bAutoWeld=false;
 B->LinearDamping=Moves?.10f:0.f;
 B->AngularDamping=Moves?.55f:0.f;
 // What is born a little inside something else is eased out, not shot out.
 B->SetMaxDepenetrationVelocity(260.f);
 if(Moves)B->SetMassOverride(float(Kg),true);
 const FVector Own=Cube->GetBounds().BoxExtent.ComponentMax(FVector(1.));
 FInitBodySpawnParams How(false,false);
 B->InitBody(Setup,FTransform(Q,P,Half/Own),nullptr,Scene,How);
 if(!B->IsValidBodyInstance()){delete B;return nullptr;}
 return FBody(B,[](FBodyInstance* Gone){if(Gone){Gone->TermBody();delete Gone;}});
}
void Push(FBodyInstance& B,const FVector& V,const FVector& Spin)
{
 B.SetLinearVelocity(V,false);
 B.SetAngularVelocityInRadians(Spin,false);
}
FTransform Where(const FBodyInstance& B){return B.GetUnrealWorldTransform();}
void Carry(FBodyInstance& B,const FTransform& To){B.SetBodyTransform(To,ETeleportType::None);}
void Firm(FBodyInstance& B,bool Stands)
{
 if(Stands){
  B.SetLinearVelocity(FVector::ZeroVector,false);
  B.SetAngularVelocityInRadians(FVector::ZeroVector,false);
 }
 B.SetInstanceSimulatePhysics(!Stands);
 if(!Stands)B.WakeInstance();
}
void FWarden::Open(AZeroRunner& G)
{
 Home=&G;
 bCanEverTick=true;bStartWithTickEnabled=true;TickGroup=TG_PostPhysics;EndTickGroup=TG_PostPhysics;
 RegisterTickFunction(G.GetLevel());
 if(auto* Scene=G.GetWorld()->GetPhysicsScene())Start=Scene->OnPhysScenePreTick.AddLambda([this](FPhysScene_Chaos*,float){Begun=FPlatformTime::Seconds();});
}
void FWarden::Close()
{
 if(Home&&Home->GetWorld())if(auto* Scene=Home->GetWorld()->GetPhysicsScene())Scene->OnPhysScenePreTick.Remove(Start);
 if(IsTickFunctionRegistered())UnRegisterTickFunction();
 Home=nullptr;
}
float FWarden::Strain() const
{
 if(Old()||!Home||Home->Capture)return 0.f; // A film has its own clock.
 const float Told=FMath::Clamp((Ms-4.5f)/6.f,0.f,1.f);
 // With somebody on the ground everything near them costs many times more. It is not left to come so far.
 return Home->Body12&&Home->Body12->Fell()?FMath::Max(.35f,Told):Told;
}
// The joints of a body on the ground ask for 96 passes, or an elbow bends the wrong way. The solver gives the same number to
// everything that touches the body, and to all that touches that, the whole heap: this was the jerk after a burial.
void FWarden::Joints(int32 Want)
{
 if(!Home||!Home->Body12||!Home->Body12->Fell()){Passes=96;return;}
 if(Want==Passes)return;
 Passes=Want;
 const auto Tell=[&](USkeletalMeshComponent* C){
  if(!C||!C->IsAnySimulatingPhysics())return;
  C->ForEachBodyBelow(NAME_None,true,false,[&](FBodyInstance* B){
   B->SetPositionSolverIterationCount(uint8(Want));
   B->SetVelocitySolverIterationCount(uint8(Want>60?12:6));
  });
 };
 if(Home->Crushed)Tell(Home->NativeBody.Get());
 if(Home->Rival8&&Home->Rival8->Buried)Tell(Home->Rival8->Body.Get());
}
void FWarden::ExecuteTick(float,ELevelTick,ENamedThreads::Type,const FGraphEventRef&)
{
 if(Begun<=0.)return;
 const float Now=float((FPlatformTime::Seconds()-Begun)*1000.);
 Begun=0.;
 Ms=FMath::Lerp(Ms,Now,Now>Ms?.5f:.10f);
 Worst=FMath::Max(Worst,Now);
 // Under strain two steps of a hundred and twentieth become one of a sixtieth.
 const float Pull=Strain();
 // Back to all of them only when there is time again for sure.
 const float Late=Old()||Home->Capture?0.f:Ms;
 const int32 Want=Late<6.f?96:Late<8.5f?56:Late<11.f?40:28;
 if(Want<Passes||Late<3.f)Joints(Want);
 GetMutableDefault<UPhysicsSettings>()->MaxSubstepDeltaTime=FMath::Lerp(1.f/120.f,1.f/60.f,FMath::Clamp(2.f*Pull-.6f,0.f,1.f));
}

#if !UE_BUILD_SHIPPING
namespace
{
struct FSolid13 { FVector C,H; FVector A[3]; double R=0.; int32 Kind=0; FString Name; const FBodyInstance* Hull=nullptr; }; // 0 heavy, 1 light, 2 a storey.
// How far two boxes would have to be moved apart, 0 if they are apart already.
double Inside(const FSolid13& X,const FSolid13& Y)
{
 const FVector D=Y.C-X.C;
 double Least=1.e9;
 const auto Test=[&](FVector Axis){
  const double L=Axis.Size();
  if(L<1.e-4)return true;
  Axis/=L;
  double Reach=0.;
  for(int32 K=0;K<3;++K)Reach+=X.H[K]*FMath::Abs(X.A[K]|Axis)+Y.H[K]*FMath::Abs(Y.A[K]|Axis);
  const double In=Reach-FMath::Abs(D|Axis);
  Least=FMath::Min(Least,In);
  return In>0.;
 };
 for(int32 K=0;K<3;++K)if(!Test(X.A[K])||!Test(Y.A[K]))return 0.;
 for(int32 I=0;I<3;++I)for(int32 J=0;J<3;++J)if(!Test(X.A[I]^Y.A[J]))return 0.;
 return Least;
}
}
void Measure(AZeroRunner& G,FCount13& C)
{
 const double Begun=FPlatformTime::Seconds();
 TArray<FSolid13> All;
 const auto Add=[&](const FVector& P,const FQuat& Q,const FVector& Half,int32 Kind){
  FSolid13 S;
  S.C=P;S.H=Half;S.A[0]=Q.GetAxisX();S.A[1]=Q.GetAxisY();S.A[2]=Q.GetAxisZ();S.R=Half.Size();S.Kind=Kind;
  All.Add(S);
 };
 const auto Heavy=[&](AActor* A){
  const auto* M=A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
  if(!M||!M->GetStaticMesh())return;
  const FTransform T=M->GetComponentTransform();
  const auto B=M->GetStaticMesh()->GetBounds();
  const FVector Half=B.BoxExtent*T.GetScale3D().GetAbs();
  if(Half.GetMax()>24.){
   Add(T.TransformPosition(B.Origin),T.GetRotation(),Half,0);
   const auto* F=G.Masonry.FindByPredicate([&](const FFalling& X){return X.Model.Get()==A;});
   All.Last().Hull=M->GetBodyInstance();
   All.Last().Name=FString::Printf(TEXT("%s %.0fx%.0fx%.0f %s%.1f"),*M->GetStaticMesh()->GetName(),2.*Half.X,2.*Half.Y,2.*Half.Z,F?TEXT("age "):TEXT("RUNOUT "),F?F->Age:0.f);
  }
 };
 for(const auto& F:G.Masonry)Heavy(F.Model.Get());
 for(const auto& F:G.Runout)Heavy(F.Model.Get());
 if(G.Topples10){
  for(const auto& B:G.Topples10->Scatter.Active)if(!B.Out&&B.Tall<=0.&&B.Half.GetMax()>18.)Add(B.P,B.Q,B.Half,1);
  for(const auto& T:G.Topples10->Live)if(T->Built&&T->Fallen>=0.f)for(int32 S=0;S<=T->Floors;++S){
   FVector P,Half;FQuat Q;
   if(T->Storey13(G,S,P,Q,Half))Add(P,Q,Half*.9,2);
  }
 }
 if(All.IsEmpty())return;
 ++C.Frames;C.Seen+=All.Num();C.Most=FMath::Max(C.Most,All.Num());
 All.Sort([](const FSolid13& X,const FSolid13& Y){return X.C.X-X.R<Y.C.X-Y.R;});
 for(int32 I=0;I<All.Num();++I)for(int32 J=I+1;J<All.Num();++J){
  const auto& X=All[I];const auto& Y=All[J];
  if(Y.C.X-Y.R>X.C.X+X.R)break;
  if(X.Kind==2&&Y.Kind==2)continue;
  if(FVector::DistSquared(X.C,Y.C)>FMath::Square(X.R+Y.R))continue;
  double In=Inside(X,Y);
  if(In>5.&&X.Hull&&Y.Hull){
   // Their boxes meet, but a torn slab fills only a part of its box. Which share of the smaller one is truly inside the other?
   const auto& Few=X.R<Y.R?X:Y;const auto& Big=X.R<Y.R?Y:X;
   int32 Own=0,Both=0;
   for(int32 A=0;A<5;++A)for(int32 B=0;B<5;++B)for(int32 D=0;D<5;++D){
    const FVector P=Few.C+Few.A[0]*(Few.H.X*(A-2)*.42)+Few.A[1]*(Few.H.Y*(B-2)*.42)+Few.A[2]*(Few.H.Z*(D-2)*.42);
    float Off=1.f;FVector At;
    if(!Few.Hull->GetSquaredDistanceToBody(P,Off,At)||Off>1.f)continue;
    ++Own;
    if(Big.Hull->GetSquaredDistanceToBody(P,Off,At)&&Off<=1.f)++Both;
   }
   if(Own<6||Both<.06*Own)continue;
   In=2.*Few.H.GetMin()*FMath::Min(1.,double(Both)/Own*1.6);
  }
  // The meshes are ragged inside their boxes. A third of the thinner one, and at least five centimetres, is no accident.
  const double Thin=2.*FMath::Min(X.H.GetMin(),Y.H.GetMin());
  if(In<5.||In<.34*Thin)continue;
  const int32 K=X.Kind==2||Y.Kind==2?3:X.Kind+Y.Kind;
  if(K==0&&In>40.&&C.Told13<60&&C.Frames%5==0){++C.Told13;UE_LOG(LogTemp,Display,TEXT("Overlap13 pair %.0f cm: %s | %s"),In,*X.Name,*Y.Name);}
  ++C.Pairs[K];C.Depth[K]+=In;C.Worst[K]=FMath::Max(C.Worst[K],In);
 }
 C.Ms+=(FPlatformTime::Seconds()-Begun)*1000.;
}
FString Tell(const FCount13& C)
{
 const double N=FMath::Max(1,C.Frames);
 const auto Mean=[&](int32 K){return C.Pairs[K]?C.Depth[K]/double(C.Pairs[K]):0.;};
 return FString::Printf(TEXT("Overlap13 frames %d pieces %.0f most %d | pairs a frame: heavy-heavy %.2f (%.0f cm, worst %.0f) heavy-light %.2f (%.0f, %.0f) light-light %.2f (%.0f, %.0f) storey %.2f (%.0f, %.0f) | probe %.1f ms"),
  C.Frames,double(C.Seen)/N,C.Most,C.Pairs[0]/N,Mean(0),C.Worst[0],C.Pairs[1]/N,Mean(1),C.Worst[1],C.Pairs[2]/N,Mean(2),C.Worst[2],C.Pairs[3]/N,Mean(3),C.Worst[3],C.Ms/N);
}
#endif
}
