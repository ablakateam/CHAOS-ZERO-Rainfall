#include "Edge13.h"
#include "Zero.h"
#include "Rival8.h"
#include "Duel8.h"
#include "Echo11.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool FEdge13::Old()
{
#if UE_BUILD_DEVELOPMENT
 static const bool Control=FParse::Param(FCommandLine::Get(),TEXT("ZeroOldEdge13"));
 return Control;
#else
 return false;
#endif
}

void FEdge13::Forget()
{
 for(auto& T:Who){T.Known=false;T.Stuck=T.Caged=0.f;}
}

// Thirty metres of solid ground behind every wall and below the street, for people only. A place in there
// is never free, so the engine has to walk the body out along the street side.
void FEdge13::Build(AZeroRunner& G)
{
 if(Old())return;
 auto* World=G.GetWorld();
 FActorSpawnParameters Args;
 Args.ObjectFlags|=RF_Transient;
 auto* Rim=World->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Args);
 if(!Rim)return;
 auto* Root=NewObject<USceneComponent>(Rim);
 Rim->SetRootComponent(Root);
 Root->RegisterComponent();
 auto Solid=[&](const FVector& Centre,const FVector& Half){
  auto* C=NewObject<UBoxComponent>(Rim);
  C->SetMobility(EComponentMobility::Static);
  C->InitBoxExtent(Half);
  C->SetupAttachment(Root);
  C->SetRelativeLocation(Centre);
  // No query of the game asks for this type: neither lenses, throws nor debris know it is there.
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  C->SetCollisionObjectType(ECC_Destructible);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetHiddenInGame(true);
  C->RegisterComponent();
 };
 // Two centimetres behind the visible face, so that people still touch the real wall.
 constexpr double Deep=1500.,High=3600.,Wide=X+2.*Deep;
 for(double S:{-1.,1.}){
  Solid({S*(X+2.+Deep),0.,High-600.},{Deep,Wide,High});
  Solid({0.,S*(Y+2.+Deep),High-600.},{Wide,Deep,High});
 }
 Solid({0.,0.,-6.-Deep},{Wide,Wide,Deep});
}

void FEdge13::Tick(AZeroRunner& G,float D)
{
 if(G.Echo11&&G.Echo11->Turning()){Forget();return;}
 Hold(G,G.Source5?G.Source5.Get():&G,Who[0],D);
 if(G.Versus8&&G.Rival8&&G.Rival8->Active&&!G.Rival8->Buried)Hold(G,G.Rival8->Driver,Who[1],D);
 else Who[1].Known=false;
}

void FEdge13::Hold(AZeroRunner& G,ACharacter* Body,FTrack& T,float D)
{
 if(!Body)return;
 const FVector P=Body->GetActorLocation();
 T.Worst=FMath::Max(T.Worst,Beyond(P));
 if(Old())return;
 auto* World=G.GetWorld();
 auto* Move=Body->GetCharacterMovement();
 const auto* Capsule=Body->GetCapsuleComponent();
 const double R=Capsule->GetScaledCapsuleRadius(),H=Capsule->GetScaledCapsuleHalfHeight();
 FCollisionQueryParams Skip(NAME_None,false,&G);
 Skip.AddIgnoredActor(Body);
 if(G.Rival8){Skip.AddIgnoredActor(G.Rival8.Get());if(G.Rival8->Driver)Skip.AddIgnoredActor(G.Rival8->Driver.Get());}
 if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
 // Exactly what stops this body when it walks. What it may pass through does not hold it.
 FCollisionResponseParams Feels;
 Capsule->InitSweepCollisionParams(Skip,Feels);
 const ECollisionChannel Kind=Capsule->GetCollisionObjectType();
 auto Taken=[&](const FVector& At,double Less){
  return World->OverlapBlockingTestByChannel(At,FQuat::Identity,Kind,FCollisionShape::MakeCapsule(float(R-Less),float(H-Less)),Skip,Feels);
 };
 T.Since+=D;
 const bool Out=Beyond(P)>-R+14.||P.Z<H-60.;
 // Can somebody get from here to a place eight metres away, walking and jumping? A small flood over
 // the paving and the rubble with the body itself. Nothing leaves the pocket a slab makes with a wall.
 const double Leap=FMath::Square(double(Move->JumpZVelocity))/FMath::Max(1.,-2.*double(Move->GetGravityZ()))*.8;
 auto Closed=[&](const FVector& At){
  constexpr double Step=80.;
  constexpr int32 Most=330;
  const FCollisionShape Slim=FCollisionShape::MakeCapsule(float(R-9.),float(H-9.));
  // On an open street one look is enough.
  for(int32 K=0;K<8;++K){
   FHitResult Hit;
   const FVector Far=At+FRotator(0.,45.*K,0.).Vector()*900.;
   if(!World->SweepSingleByChannel(Hit,At+FVector(0.,0.,8.),Far+FVector(0.,0.,8.),FQuat::Identity,Kind,Slim,Skip,Feels))return false;
  }
  TArray<FVector,TInlineAllocator<96>> Open;
  TSet<FIntPoint> Seen;
  Open.Add(At);Seen.Add(FIntPoint::ZeroValue);
  TArray<FIntPoint,TInlineAllocator<96>> Cells;Cells.Add(FIntPoint::ZeroValue);
  for(int32 I=0;I<Open.Num()&&I<Most;++I){
   if(FVector::DistSquared2D(Open[I],At)>FMath::Square(800.))return false;
   for(const FIntPoint& Go:{FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)}){
    const FIntPoint Cell=Cells[I]+Go;
    if(Seen.Contains(Cell))continue;
    const FVector Aside(Step*Go.X,Step*Go.Y,0.);
    for(double Lift:{6.,Leap}){
     const FVector Up=Open[I]+FVector(0.,0.,Lift);
     FHitResult Hit;
     if(World->SweepSingleByChannel(Hit,Open[I]+FVector(0.,0.,4.),Up,FQuat::Identity,Kind,Slim,Skip,Feels)||
        World->SweepSingleByChannel(Hit,Up,Up+Aside,FQuat::Identity,Kind,Slim,Skip,Feels))continue;
     FVector Land=Up+Aside-FVector(0.,0.,Lift+400.);
     if(World->SweepSingleByChannel(Hit,Up+Aside,Land,FQuat::Identity,Kind,Slim,Skip,Feels)){
      Land=Hit.Location;
      if(Land.Z>Open[I].Z+30.&&Hit.GetComponent()&&Hit.ImpactNormal.Z<Hit.GetComponent()->GetWalkableSlopeOverride().ModifyWalkableFloorZ(Move->GetWalkableFloorZ()))continue;
     }
     Seen.Add(Cell);Open.Add(Land);Cells.Add(Cell);
     break;
    }
   }
  }
  return Open.Num()<Most;
 };
 bool Caged=false;
 if(!Out&&!Taken(P,9.)){
  T.Stuck=0.f;
  if(FVector::DistSquared2D(P,T.Home)>FMath::Square(320.)){T.Home=P;T.Caged=0.f;}
  else if(Move->GetCurrentAcceleration().SizeSquared2D()>1.)T.Caged+=D;
  // Whoever has walked for two seconds without getting anywhere may be walled in.
  if(T.Caged>2.f){T.Caged=-2.f;Caged=Closed(P);}
  if(!Caged){
   if(Move->IsMovingOnGround()||!T.Known){T.Good=P;T.Known=true;}
   return;
  }
 }else T.Stuck+=D;
 // Small overlaps are the business of the engine. Only a body that cannot get out by itself is helped.
 if(!Out&&!Caged&&T.Stuck<.4f)return;
 const FVector From(FMath::Clamp(P.X,-X+R+4.,X-R-4.),FMath::Clamp(P.Y,-Y+R+4.,Y-R-4.),FMath::Max(P.Z,H+2.));
 const FVector Eye=T.Known?T.Good:From;
 FVector Best=FVector::ZeroVector;
 bool Found=false;
 // Somebody who got stuck again right after being helped is taken further away each time.
 T.Tries=T.Since<(Caged?12.f:3.f)?T.Tries+1:0;
 // The nearest place on the ground with room to stand, first within sight of the last good one.
 for(int32 Pass=Caged;Pass<2+Caged&&!Found;++Pass)for(int32 Ring=FMath::Min(2*T.Tries,12);Ring<=(Caged?22:16)&&!Found;++Ring){
  double Near=1.e9;
  for(int32 K=0;K<(Ring?16:1);++K){
   const FVector Off=FRotator(0.,22.5*K,0.).Vector()*(55.*Ring);
   FVector Q=From+Off;
   if(Beyond(Q)>-R-3.)continue;
   FHitResult Floor;
   if(!World->SweepSingleByChannel(Floor,Q+FVector(0.,0.,240.),Q-FVector(0.,0.,H+260.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(R-6.)),Skip)||
      Floor.bStartPenetrating||Floor.ImpactNormal.Z<.75)continue;
   // Rubble does not carry anybody on a slope: they would slide straight back into the gap.
   if(Pass<=int32(Caged)&&Floor.GetComponent()&&Floor.ImpactNormal.Z<Floor.GetComponent()->GetWalkableSlopeOverride().ModifyWalkableFloorZ(Move->GetWalkableFloorZ()))continue;
   Q.Z=Floor.ImpactPoint.Z+H+3.;
   // Beside it before on top of it.
   if(Q.Z<H-10.||(Pass<=int32(Caged)&&Q.Z>From.Z+60.)||Taken(Q,1.))continue;
   FHitResult Wall;
   if(!Pass&&T.Known&&World->SweepSingleByChannel(Wall,Eye,Q,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(12.f),Skip)&&!Wall.bStartPenetrating)continue;
   if(Caged&&Closed(Q))continue;
   // The street before the top of a heap.
   const double Far=FVector::DistSquared(Q,Eye)+FMath::Square(3.*FMath::Max(0.,Q.Z-From.Z));
   if(Far<Near){Near=Far;Best=Q;Found=true;}
  }
 }
 if(!Found){
  if(!Out||!T.Known)return;
  Best=T.Good;
 }
 if(Out)++T.Kept;else if(Caged)++T.Dug;else ++T.Freed;
 UE_LOG(LogTemp,Display,TEXT("Edge13 side %d %s from %s to %s"),int32(&T-Who),Out?TEXT("kept"):Caged?TEXT("dug out"):TEXT("freed"),*P.ToCompactString(),*Best.ToCompactString());
#if !UE_BUILD_SHIPPING
 {
  TArray<FOverlapResult> By;
  World->OverlapMultiByChannel(By,P,FQuat::Identity,Kind,FCollisionShape::MakeCapsule(float(R-9.),float(H-9.)),Skip,Feels);
  FString Names;
  for(const auto& O:By)if(const auto* C=O.GetComponent();C&&O.bBlockingHit){
   const auto* M=Cast<UStaticMeshComponent>(C);
   Names+=FString::Printf(TEXT(" [%s %s moves %d]"),*C->GetName(),M?*GetNameSafe(M->GetStaticMesh()):TEXT("-"),int32(C->IsSimulatingPhysics()));
  }
  UE_LOG(LogTemp,Display,TEXT("Edge13 try %d held by%s"),T.Tries,*Names);
 }
#endif
 T.Since=0.f;
 Body->SetActorLocation(Best,false,nullptr,ETeleportType::TeleportPhysics);
 Move->StopMovementImmediately();
 Move->SetMovementMode(MOVE_Falling);
 T.Stuck=T.Caged=0.f;T.Good=T.Home=Best;T.Known=true;
}

// The last word on every lens of the game: it stays on the street side of the walls.
void FEdge13::Look(FVector& Eye,bool Playing)
{
 if(!Playing)return;
 if(!Old()){
  // The near plane of the third-person lens reaches 17 cm into the corners of a wide picture.
  constexpr double Air=20.;
  Eye.X=FMath::Clamp(Eye.X,-X+Air,X-Air);
  Eye.Y=FMath::Clamp(Eye.Y,-Y+Air,Y-Air);
 }
 Lens=FMath::Max(Lens,Beyond(Eye));
}
