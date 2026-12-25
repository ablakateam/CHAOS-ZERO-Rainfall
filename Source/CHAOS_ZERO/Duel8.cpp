#include "Duel8.h"
#include "Replay10.h"
#include "Zero.h"
#include "Paint11.h"
#include "Echo11.h"
#include "RunnerBridge5.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"

namespace
{
float RealStep8(const AZeroRunner& G,float Dt)
{
 const auto* World=G.GetWorld();
 const float Scale=World&&World->GetWorldSettings()?World->GetWorldSettings()->GetEffectiveTimeDilation():1.f;
 return FMath::Clamp(Dt/FMath::Max(.02f,Scale),0.f,.12f);
}
FCollisionObjectQueryParams Rubble8()
{
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 return Mask;
}
}

bool AZeroRunner::DuelFrozen8() const {return Versus8&&Duel8&&Duel8->Frozen();}
// The player lies under the front. A recoverable knock keeps its own lens.
bool AZeroRunner::OwnGrave8() const
{
 return Versus8&&Duel8&&Rival8&&Crushed&&!Finale5.Nonlethal&&Duel8->Stage!=EStage8::Burial&&!(Duel8->Stage==EStage8::Closed&&Duel8->Winner==0);
}
bool AZeroRunner::DuelLens8() const
{
 if(Versus8&&Echo11&&Echo11->Holding())return true;
 return OwnGrave8()||Versus8&&Duel8&&Rival8&&(Duel8->Stage==EStage8::Burial||Duel8->Presenting()||(Duel8->Stage==EStage8::Closed&&Duel8->Winner==0));
}

float AZeroRunner::Pace8() const
{
 if(Versus8&&Echo11&&Echo11->Turning())return Echo11->Pace(*this);
 if(!Versus8||!Duel8||Duel8->Stage!=EStage8::Burial)return 1.f;
 return FMath::Lerp(.27f,1.f,FMath::SmoothStep(FDuel8::CloseShot-.15f,FDuel8::CloseShot+.75f,Duel8->Age));
}

void AZeroRunner::SetLevel8(int32 Next)
{
 RivalLevel8=(Next%3+3)%3;
 if(Rival8)Rival8->Level=RivalLevel8;
 if(!KeyTest&&!Test&&!Demo&&!Capture&&!PerfTitle&&!ScaleProbe7){
  GConfig->SetInt(TEXT("Zero"),TEXT("RivalLevel"),RivalLevel8,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
}

void AZeroRunner::BeginMatch8(int32 NextSeed)
{
 if(!Rival8)return;
 Free=false;
 Versus8=true;
 Duel8=MakeShared<FDuel8>();
 Rival8->Level=RivalLevel8;
 Rival8->Warm(12.f);
 Rival8->LeanSide=Rival8->LeanFar=0.f;
 Rival8->Lessons=0;
 if(Echo11&&Echo11->On)Echo11->Open(*this,NextSeed);
 Start(NextSeed);
}

void AZeroRunner::NextRound8()
{
 if(!Versus8||!Duel8)return;
 if(Duel8->Decided()||(Echo11&&Echo11->On)){BeginMatch8(FMath::RandRange(1000,99999));return;}
 if(Duel8->Winner!=INDEX_NONE)++Duel8->Round;
 Start(Seed+101);
}

// R, N and the pause rows. A solo round keeps its previous meaning.
void AZeroRunner::Again8(bool Fresh)
{
 const int32 Next=Fresh?FMath::RandRange(1000,99999):Seed;
 if(!Versus8)Start(Next);
 else if(Duel8&&Duel8->Stage==EStage8::Closed)NextRound8();
 else BeginMatch8(Next);
}

void AZeroRunner::LeaveDuel8()
{
 Versus8=false;
 Acting8=0;
 if(Echo11)Echo11->Leave(*this);
 Duel8.Reset();
 if(Rival8)Rival8->Stow();
}

// Called by Start() once the street is whole again.
void AZeroRunner::OpenRound8()
{
 if(!Versus8||!Duel8||!Rival8)return;
 FDuel8 Next;
 Next.Round=Duel8->Round;
 Next.Wins[0]=Duel8->Wins[0];
 Next.Wins[1]=Duel8->Wins[1];
 Next.Stage=EStage8::Count;
 Next.Opening=Next.Round==1?2.7f:0.f;
 const bool Echo=Echo11&&Echo11->On,Again=Echo&&Echo11->Turn>0;
 if(Echo){
  Next.Need=1;
  if(Again){
   // Another turn of the same match: no introduction and no count, time only runs on.
   Next.Stage=EStage8::Rewind;Next.Opening=0.f;
   Next.Landed=Duel8->Landed;Next.Taken=Duel8->Taken;
  }
 }
 *Duel8=Next;
 Ammo=FDuel8::Magazine;
 // The crossing is the widest place on the map and thirty metres away.
 const double Side=(Next.Round&1)?-140.:140.;
 Rival8->Place(FVector(-350.,Side,0.),180.,Seed+(Again?7919*Echo11->Turn:0));
}

void AZeroRunner::EndRound8(int32 Winner)
{
 if(!Versus8||!Duel8||Duel8->Stage==EStage8::Closed)return;
 auto& D=*Duel8;
 D.Stage=EStage8::Closed;
 D.Age=0.f;
 D.Winner=Winner;
 if(Winner!=INDEX_NONE)++D.Wins[Winner];
 const bool Shot12=D.Felled!=INDEX_NONE&&Winner!=INDEX_NONE;
 D.Verdict=Winner==0?(D.Decided()?FString(TEXT("YOU OUTTHOUGHT THE MACHINE")):Shot12?D.Told(1):FString(TEXT("AXIOM BURIED"))):
           Winner==1?(D.Decided()?FString(TEXT("THE MACHINE WINS")):Shot12?D.Told(0):FString(TEXT("BURIED BY THE CITY"))):FString(TEXT("NOBODY LEFT STANDING"));
 if(Echo11&&Echo11->On){
  if(Winner!=INDEX_NONE||!Echo11->Reason.IsEmpty())D.Verdict=Echo11->Reason;
  Echo11->Closed(*this,Winner);
 }
 // Say what it has actually learned. The bot uses the same two numbers.
 if(!D.Decided()&&Rival8->Lessons>0&&FMath::Abs(Rival8->LeanSide)>.2f)
  D.Lesson=FString::Printf(TEXT("AXIOM LEARNED     /     YOU BREAK %s"),Rival8->LeanSide>0.f?TEXT("RIGHT"):TEXT("LEFT"));
 UE_LOG(LogTemp,Display,TEXT("Duel8 round %d winner %d score %d:%d clock %.2f level %d throws %d/%d hits %d/%d dodges %d lean %.2f life %.0f/%.0f felled %d by %d"),
        D.Round,Winner,D.Wins[0],D.Wins[1],D.Clock,RivalLevel8,TotalShots,Rival8->Throws,D.Landed,D.Taken,Rival8->Dodges,Rival8->LeanSide,D.Life[0],D.Life[1],D.Felled,D.FelledBy);
}

void AZeroRunner::RivalBuried8()
{
 if(!Versus8||!Duel8||!Rival8||Duel8->Stage!=EStage8::Fight)return;
 auto& D=*Duel8;
 D.Stage=EStage8::Burial;
 D.Age=0.f;
 D.Shot=INDEX_NONE;
 D.PourAt=-1.f;
 D.Poured=0;
 D.HipWas=D.Slide=FVector::ZeroVector;
 D.Way=Rival8->BurialAxis;
 D.Focus=Rival8->Chest();
 Charging=Zoom=Wheel=Inspect=false;
 Power=Chase=0.f;
 Shake=FMath::Max(Shake,1.f);
 const FVector P=Rival8->BurialPoint;
 Cue42("Concrete_Hit","body_contact",P,.96f);
 Cue42("Hard_Land","body_contact",P,.82f);
 Cue42("Knockout","knockout",{},.9f,4);
 // A stone or an arrow brings no dust and no rubble with it.
 const bool Shot12=D.Felled!=INDEX_NONE;
 if(Shot12)D.Poured=FDuel8::Load;
 else if(Layers5.Ready()){
  Layers5.Fracture(*this,P,.92f,"Concrete_Hit");
 }else FX(0,P,.6f);
 D.Dusted=Shot12;
 if(Paint11)Paint11->Fatal11(*this,1,P,Rival8->BurialAxis*260.-FVector::UpVector*620.);
 if(Echo11&&Echo11->Saves(*this,1,P))return; // Only a premonition. No kill cam, time turns.
 if(Tape10)Tape10->Mark(*this,1,P);
}

// R12. Takes health. The last of it brings the fighter down the way the blow went, without a slab.
bool AZeroRunner::Wound12(int32 Who,float Lost,int32 Kind,int32 By,const FVector& Point,const FVector& Velocity)
{
 if(!Versus8||!Duel8||!Rival8||Duel8->Stage!=EStage8::Fight||Crushed||!Rival8->Alive())return false;
 auto& D=*Duel8;
 D.Life[Who]=FMath::Max(0.f,D.Life[Who]-Lost);
 D.Loss[Who]=Lost;D.LossAge[Who]=0.f;
 UE_LOG(LogTemp,Display,TEXT("Wound12 clock %.2f side %d kind %d by %d takes %.1f leaves %.1f"),D.Clock,Who,Kind,By,Lost,D.Life[Who]);
 if(D.Life[Who]>.5f)return false;
 D.Life[Who]=0.f;D.Felled=Kind;D.FelledBy=By;
 static constexpr double Shove[]={470.,330.,390.,300.,360.};
 const FVector Way=Velocity.GetSafeNormal2D(UE_SMALL_NUMBER,((Who?Rival8->Centre():GetActorLocation())-Point).GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector));
 const FVector Blow=Way*Shove[FMath::Clamp(Kind,0,4)]-FVector::UpVector*50.;
 if(Who){Rival8->Bury(nullptr,Point,Blow);RivalBuried8();}
 else Crush(Point,Blow,Way,nullptr);
 return true;
}

// Pieces too small to end a round bruise. One bruise at a time, or a sliding heap would be a mill.
bool AZeroRunner::Grit12(int32 Who,const FVector& Point,const FVector& Velocity)
{
 if(!Duel8||Duel8->GritAge[Who]<.6f)return false;
 Duel8->GritAge[Who]=0.f;
 return Wound12(Who,5.f+7.f*float(FMath::Clamp((Velocity.Size()-150.)/550.,0.,1.)),FDuel8::Rubble,FDuel8::Rubble,Point,Velocity);
}

// A thrown item breaks a wind-up and costs a step besides the health.
void AZeroRunner::Hurt8(const FVector& Point,const FVector& Velocity,int32 Kind)
{
 if(!Versus8||!Duel8||Duel8->Stage!=EStage8::Fight||Crushed)return;
 auto& D=*Duel8;
 ++D.Taken;
 D.Stun=Kind==2?.38f:.55f;
 D.HurtAge=0.f;
 D.HurtFrom=-Velocity.GetSafeNormal2D();
 Charging=Zoom=false;
 Power=0.f;
 Shake=FMath::Max(Shake,.62f);
 if(Source5)Source5->GetCharacterMovement()->Velocity+=Velocity.GetSafeNormal2D()*(Kind==1?190.:140.);
 if(Paint11)Paint11->Graze(*this,0,Point,Velocity);
 Cue42("Concrete_Hit","body_contact",Point,.5f);
 Cue42("Exhale","hard_landing",GetActorLocation(),.62f);
}

// Body hits for one projectile substep. True when the item met somebody.
bool AZeroRunner::BodyHit8(FShot& A,const FVector& To)
{
 if(!Versus8||!Duel8||!Rival8||A.Struck8||Duel8->Stage!=EStage8::Fight)return false;
 const double Size=A.Tool==3?18.:A.Tool==0?9.:5.;
 FVector At;
 // The head, if it met the shoulders' width at the height of the head.
 const auto Crown12=[&](const USkeletalMeshComponent* Skin){
  if(!Skin)return false;
  const FVector Head=Skin->GetBoneLocation(TEXT("head"));
  return At.Z>Head.Z-5.&&At.Z<Head.Z+27.&&FVector::Dist2D(At,Head)<34.;
 };
 // A shadow hits only the other fighter. Its own body lets the thing through.
 if(!(A.Side&1)){
  if(!Rival8->Alive()||Rival8->Clearance(A.P,To,&At)>Size)return false;
  if(!A.Side)Duel8->HitAge=0.f;
  const bool Head=Duel8->OnHead[1]=Crown12(Rival8->Body.Get());
  if(!Wound12(1,FDuel8::Bite(A.Tool,A.Power,Head),A.Tool,A.Side,At,A.V)){
   Rival8->Stagger(At,A.V,A.Tool);
   if(Paint11)Paint11->Graze(*this,1,At,A.V);
  }
  if(!A.Side){++Duel8->Landed;LastReticleHit=Clock;}
  Cue42(A.Tool==3?"Metal_Hit":"Concrete_Hit","body_contact",At,.72f);
  Cue42("Jacket","arm_swing",At,.5f);
 }else{
  if(Crushed)return false;
  const auto* Capsule=GetCapsuleComponent();
  const FVector C=GetActorLocation(),Half(0.,0.,Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere());
  FVector Other;
  FMath::SegmentDistToSegmentSafe(A.P,To,C-Half,C+Half,At,Other);
  if(FVector::Dist(At,Other)-Capsule->GetScaledCapsuleRadius()>Size)return false;
  const bool Head=Duel8->OnHead[0]=Crown12(NovaBody6?NovaBody6.Get():nullptr);
  Hurt8(At,A.V,A.Tool);
  Wound12(0,FDuel8::Bite(A.Tool,A.Power,Head),A.Tool,A.Side,At,A.V);
 }
 A.Struck8=A.DidBreak=true;
 A.P=At;
 return true;
}

// Slabs in an arc from the nearest roof line. They take 1.75 s to land, long
// enough to see them and run. Three at first, aimed a little ahead of a runner.
// Once the district is down nothing else can end the round, and running straight
// outruns that aim for good. So from HeatAt it leads fully and the arc widens:
// only a change of direction still gets away.
void AZeroRunner::Skyfall8(bool His)
{
 if(!Rival8||!Rival8->Driver)return;
 const FVector From=His?Rival8->Centre():GetActorLocation();
 const FVector Going=(His?Rival8->Driver->GetVelocity():GetVelocity())*FVector(1.,1.,0.);
 const double Heat=Duel8->Heat(),Final=Duel8->Final(),T=FMath::Lerp(double(FDuel8::SkyFall),1.2,Final);
 const int32 Slabs=3+2*FMath::RoundToInt32(Heat)+2*FMath::RoundToInt32(2.*Final);
 FVector Land=From+(Going*T*FMath::Lerp(.6,1.,Heat)).GetClampedToMaxSize(FMath::Lerp(430.,1150.,Heat))+FVector(CityRand.FRandRange(-90.f,90.f),CityRand.FRandRange(-90.f,90.f),0.);
 Land.Z=PavingZ(Land)+40.;
 double Near=1.e12;
 FVector Roof=-GetActorForwardVector();
 for(const auto& B:City)if(B.Type==EBlockType::Tower){
  const double L=FVector::DistSquared2D(B.P,Land);
  if(L<Near&&L>1.){Near=L;Roof=(B.P-Land).GetSafeNormal2D();}
 }
 const FVector Side=FVector::CrossProduct(FVector::UpVector,Roof);
 const double Throw=FMath::Min(820.,FMath::Sqrt(Near)*.8);
 FCollisionQueryParams Skip(NAME_None,false,this);
 for(int32 I=0;I<Slabs;++I){
  const double Ring=(I+1)/2;
  const FVector Aim=Land+Side*(I&1?-205.:205.)*Ring+Roof*70.*Ring;
  const FVector Size=FVector(214.,152.,74.)-FVector(18.,12.,6.)*FMath::Min(I,2);
  for(const double Part:{1.,.5,0.}){
   const FVector V=-Roof*(Throw*Part/T)+FVector(0.,0.,-210.);
   const FVector P=Aim-V*T+FVector(0.,0.,490.*T*T+95.*I);
   if(GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Rubble8(),FCollisionShape::MakeSphere(118.),Skip))continue;
   const int32 Had=Masonry.Num();
   Debris("Cell37"+FString::FromInt((I*2+Duel8->SkyTurn)%9),"Kit",P,Size,FRotator(17.*I-11.,Roof.Rotation().Yaw+41.*I,13.-10.*I),V,true);
   if(Masonry.Num()>=Had&&Masonry.Num()>0)if(auto* Piece=Masonry.Last().Model.Get())if(auto* C=Piece->GetRootComponent())C->ComponentTags.AddUnique(Weight8::Tag);
   if(I==0)FX(0,P,1.f);
   break;
  }
 }
 if(!His)Cue42("Danger","danger",{},.7f,4);
}

// A cracked block can still stand as a wall. Its pieces run out as grit, and
// whatever rested on them comes down instead of hanging in the air. None of
// it carries the Heavy8 tag, so opening a pocket never buries anybody.
void AZeroRunner::Crumble8(int32 Group,const FVector& At)
{
 auto* C=GC5[Group].Component.Get();
 TArray<FVector> Cores;
 if(C){
  const auto& Pose=C->GetComponentSpaceTransforms3f();
  if(Pose.Num()==GC5[Group].LocalCentres.Num())for(int32 I:GC5[Group].Released)if(Pose.IsValidIndex(I))
   Cores.Add(C->GetComponentTransform().TransformPosition(FTransform(Pose[I]).TransformPosition(GC5[Group].LocalCentres[I])));
  if(GetMovementBaseObject()==C)SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
  for(const auto& Rod:GC5[Group].Rods)if(Rod.Model.IsValid())--ActiveRods5;
  C->OnChaosBreakEvent.RemoveDynamic(this,&AZeroRunner::ChaosBreak5);
  C->OnChaosPhysicsCollision.RemoveDynamic(this,&AZeroRunner::LandingGC5);
  if(auto* A=C->GetOwner())A->Destroy();
 }
 ActiveRods5=FMath::Max(0,ActiveRods5);
 ReservedLeaves5=FMath::Max(0,ReservedLeaves5-GC5[Group].Leaves);
 GC5.RemoveAt(Group,1,EAllowShrinking::No);
 if(!C)return;
 // A shard can be flung far away, so the bounds of the block say nothing.
 // Only what stood next to this fighter counts.
 Cores.RemoveAll([&](const FVector& P){return FVector::Dist2D(P,At)>620.||P.Z<PavingZ(P)-30.;});
 if(Cores.IsEmpty())Cores.Add(At+FVector(0.,0.,60.));

 // Pieces that lay on the block. Copied back to the solver in place.
 int32 Freed=0;
 for(const auto& Ref:TArray<TWeakObjectPtr<AActor>>(Ruins)){
  auto* Batch=Ref.IsValid()?Cast<UInstancedStaticMeshComponent>(Ref->GetRootComponent()):nullptr;
  if(!Batch||!Batch->GetStaticMesh()||!Batch->ComponentHasTag(TEXT("Rubble"))||Batch->ComponentHasTag(TEXT("RoomProxy33"))||
     Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)continue;
  const FString Shape=Batch->GetStaticMesh()->GetName();
  const auto* Known=Shapes.Find(Shape);
  if(!Known||*Known!=Batch->GetStaticMesh())continue;
  for(int32 I=Batch->GetInstanceCount()-1;I>=0&&Freed<7;--I){
   FTransform Tx;
   if(!Batch->GetInstanceTransform(I,Tx,true))continue;
   const FBox Part=Batch->GetStaticMesh()->GetBoundingBox().TransformBy(Tx);
   const FVector Mid=Part.GetCenter();
   if(Part.Min.Z<PavingZ(Mid)+45.||FVector::Dist2D(Mid,At)>900.||!Cores.ContainsByPredicate([&](const FVector& P){
       return P.Z<Mid.Z&&P.Z+320.>Part.Min.Z&&P.X>Part.Min.X-60.&&P.X<Part.Max.X+60.&&P.Y>Part.Min.Y-60.&&P.Y<Part.Max.Y+60.;}))continue;
   const FVector Size=Batch->GetStaticMesh()->GetBounds().BoxExtent*2.*Tx.GetScale3D().GetAbs();
   TArray<UMaterialInterface*,TInlineAllocator<8>> Slots;
   for(int32 K=0;K<Batch->GetNumMaterials();++K)Slots.Add(Batch->GetMaterial(K));
   const bool Counted=Batch->ComponentHasTag(TEXT("PersistentLarge"));
   if(!Batch->RemoveInstance(I))continue;
   if(GetMovementBaseObject()==Batch)SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
   --SettledBlocks;
   if(Counted){--RetainedLarge;++SpentLarge;}
   Debris(Shape,"Kit",Tx.GetLocation(),Size,Tx.Rotator(),FVector(0.,0.,-40.),true);
   if(auto* Body=Masonry.Last().Model.IsValid()?Cast<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent()):nullptr){
    Body->SetWorldTransform(Tx,false,nullptr,ETeleportType::TeleportPhysics);
    Masonry.Last().Previous=Tx;
    for(int32 K=0;K<Slots.Num();++K)Body->SetMaterial(K,Slots[K]);
   }
   ++Freed;
  }
 }
 FBox Gone(ForceInit);
 for(const FVector& P:Cores)Gone+=FBox(P-FVector(70.),P+FVector(70.));
 Loosen9(Gone);
 for(int32 I=0;I<FMath::Min(4,Cores.Num());++I){
  const FVector P=Cores[I*Cores.Num()/FMath::Min(4,Cores.Num())];
  if(I<2&&Layers5.Ready())Layers5.Fracture(*this,P,.8f,"Resplit");
  FX(0,P,1.1f);
 }
 for(int32 I=0;I<9;++I){
  const FVector P=Cores[CityRand.RandRange(0,Cores.Num()-1)]+FVector(CityRand.FRandRange(-60.f,60.f),CityRand.FRandRange(-60.f,60.f),CityRand.FRandRange(-20.f,50.f));
  const double K=CityRand.FRandRange(18.f,36.f);
  Debris("Cell37"+FString::FromInt(CityRand.RandRange(0,8)),"Kit",P,FVector(K*1.3,K,K*.8),FRotator(CityRand.FRandRange(0.f,360.f),CityRand.FRandRange(0.f,360.f),0.),
         FVector(CityRand.FRandRange(-90.f,90.f),CityRand.FRandRange(-90.f,90.f),40.),false);
 }
 if(Capture)UE_LOG(LogTemp,Display,TEXT("Crumble8 clock %.2f at %s pieces %d freed %d"),Duel8->Clock,*At.ToCompactString(),Cores.Num(),Freed);
}

// Crack the settled block that stands in the way, the same way a throw does.
// If it is cracked already and still in the way, it goes.
bool AZeroRunner::Breach8(bool His,const FVector& At,const FVector& Want,double Reach)
{
 FCollisionObjectQueryParams Solid(ECC_WorldStatic);
 Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
 Solid.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip(NAME_None,false,this);
 Skip.AddIgnoredActor(Rival8.Get());
 Skip.AddIgnoredActor(Rival8->Driver.Get());
 if(Source5)Skip.AddIgnoredActor(Source5.Get());
 for(int32 K=0;K<16;++K){
  const FVector Way=FRotator(0.,22.5*((K+1)/2)*(K&1?-1.:1.),0.).RotateVector(Want);
  for(const double Up:{-20.,45.}){
   FHitResult Hit;
   const FVector From=At+FVector(0.,0.,Up);
   if(!GetWorld()->SweepSingleByObjectType(Hit,From,From+Way*Reach,FQuat::Identity,Solid,FCollisionShape::MakeSphere(14.f),Skip))continue;
   if(Hit.bStartPenetrating){Hit.ImpactPoint=From+Way*20.;Hit.ImpactNormal=-Way;}
   const int32 Cracked=GC5.IndexOfByPredicate([&](const FCluster5& G){return G.Component.IsValid()&&G.Component.Get()==Hit.GetComponent();});
   if(Cracked!=INDEX_NONE&&Clock-GC5[Cracked].Time>.4)Crumble8(Cracked,At);
   else if(!Refracture(Hit,Way*2900.,1))continue;
   if(Capture)UE_LOG(LogTemp,Display,TEXT("Breach8 side %d clock %.2f at %s turn %.0f away %.0f %s"),int32(His),Duel8->Clock,*At.ToCompactString(),
                     22.5*((K+1)/2)*(K&1?-1.:1.),Hit.Distance,Cracked!=INDEX_NONE?TEXT("again"):TEXT("first"));
   return true;
  }
 }
 return false;
}

// A closed pocket keeps the slabs out and the fighter in, so the round could
// not end. After a moment the block in the way gives in. Same rule for both.
void AZeroRunner::Pockets8(float Dt)
{
 auto& D=*Duel8;
 D.NextFeel-=Dt;
 if(D.NextFeel>0.f||Crushed||!Rival8->Alive())return;
 constexpr float Every=.25f;
 D.NextFeel=Every;
 for(int32 Side=0;Side<2;++Side){
  const bool His=Side==1;
  const FVector At=His?Rival8->Centre():GetActorLocation();
  auto& P=D.Pocket[Side];
  if(FVector::DistSquared2D(At,P.At)>FMath::Square(150.)){P.At=At;P.Still=0.f;}
  else P.Still+=Every;
  bool Open=false;
  for(int32 I=0;I<16&&!Open;++I)Open=Rival8->FreeWay(At,FRotator(0.,22.5*I,0.).Vector(),330.)>=300.;
  P.Shut=Open?0.f:P.Shut+Every;
  // AXIOM never means to stand for long. A person may.
  const bool Sealed=P.Shut>(His?1.3f:2.4f),Held=His&&P.Still>4.5f;
  if(!Sealed&&!Held)continue;
  const FVector Aim=His?(Rival8->Goal-At).GetSafeNormal2D():FVector::ZeroVector;
  const FVector Want=Aim.IsNearlyZero()?FRotator(0.,His?CityRand.FRandRange(0.f,360.f):Look.Yaw,0.).Vector():Aim;
  Breach8(His,At,Want,Sealed?330.:170.);
  // Time for the pieces to drop before the next one goes.
  P.Shut=FMath::Min(P.Shut,His?.5f:1.4f);
  P.Still=0.f;
  if(His)Rival8->GoalAge=0.f;
 }
}

// Pressed into a corner the shoulder lens ends up inside her head or jacket.
void AZeroRunner::Tuck8()
{
 if(!PC)return;
 const bool Close=!FirstPerson&&!Inspect&&!Crushed&&Chase<.001f&&Screen==EScreen::Run&&!InShowcase()&&!DuelLens8()&&
  (!OldLens11()||BoomLength36>0.f)&&BoomLength36<(Tucked8?68.f:56.f); // Zero, too: a slab against the head leaves no way for the lens at all.
 if(Close==Tucked8)return;
 Tucked8=Close;
 TArray<AActor*> Parts;
 GetAttachedActors(Parts,true,true);
 Parts.AddUnique(this);
 if(NovaActor6)Parts.AddUnique(NovaActor6.Get());
 if(Source5)Parts.AddUnique(Source5.Get());
 for(auto* Skin:{NativeBody.Get(),NovaBody6.Get(),NovaOutfit6.Get(),NovaHead6.Get()})if(Skin&&Skin->GetOwner())Parts.AddUnique(Skin->GetOwner());
 for(const auto& Piece:Wear)if(Piece.IsValid())Parts.AddUnique(Piece.Get());
 for(const auto& Strip:GlowStrips)if(Strip.IsValid())Parts.AddUnique(Strip.Get());
 for(const auto& Bind:NockLines7)if(Bind.IsValid()&&Bind->GetOwner())Parts.AddUnique(Bind->GetOwner());
 for(auto* Part:Parts)if(Close)PC->HiddenActors.AddUnique(Part);else PC->HiddenActors.Remove(Part);
}

AActor* AZeroRunner::HeldPiece8(const FShot& A) const
{
 const int32 Slot=A.Tool==1?17:A.Tool==2?18:3+A.Tool;
 if(A.Side==0)return Wear[Slot].Get();
 const auto* C=Rival8?Rival8->Item(Slot):nullptr;
 return C?C->GetOwner():nullptr;
}

void AZeroRunner::AdvanceDuel8(float Dt)
{
 if(!Versus8||!Duel8||!Rival8)return;
 auto& D=*Duel8;
 const float Real=RealStep8(*this,Dt);
 D.Age+=Real;
 D.HurtAge+=Real;
 D.HitAge+=Real;
 for(int32 Who=0;Who<2;++Who){
  D.LossAge[Who]+=Real;D.GritAge[Who]+=Dt;
  // What was lost stays visible for a moment, then the bar closes over it.
  if(D.LossAge[Who]>.45f)D.Shown[Who]=FMath::FInterpConstantTo(D.Shown[Who],D.Life[Who],Real,75.f);
 }
 D.Stun=FMath::Max(0.f,D.Stun-Dt);
 if(Tape10){
  Tape10->Record(*this,Dt);
  Tape10->Tick(*this,Real);
  // The round stands still while the blow is shown again.
  if(Tape10->Playing)D.Age-=Real;
 }
 const auto Replay=[&](float Since){
  if(!Tape10||!Tape10->Waiting()||Since<FOrbit10::Length)return;
  if(Tape10->Ready)Tape10->Start(*this);
  else if(Since>FOrbit10::Length+1.2f)Tape10->Done=true;
 };
 if(OwnGrave8())Replay(D.OwnAge);
 switch(D.Stage){
 case EStage8::Count:{
  Rival8->Advance(Dt,false);
  const int32 Beat=FMath::FloorToInt((D.Age-D.Opening)/(FDuel8::CountTime/3.f))+1;
  if(Beat>D.Beat&&Beat<=3){D.Beat=Beat;Cue42("Navigate","countdown",{},.8f,4);}
  if(D.Age>=D.Opening+FDuel8::CountTime){
   D.Stage=EStage8::Fight;D.Age=0.f;
#if UE_BUILD_DEVELOPMENT
   if(Capture)FParse::Value(FCommandLine::Get(),TEXT("ZeroClock8="),D.Clock); // Reach sudden death within a reel.
#endif
   Cue42("Confirm","countdown",{},1.f,4);
  }
  break;}
 case EStage8::Fight:{
  D.Clock+=Dt;
  if(Ammo<FDuel8::Magazine&&!Crushed){
   D.Refill+=Dt;
   if(D.Refill>=FDuel8::Reload){D.Refill=0.f;++Ammo;}
  }else D.Refill=0.f;
  Rival8->Advance(Dt,true,Crushed);
  if(Rival8->Contact(Dt)){RivalBuried8();break;}
  Pockets8(Dt);
  // Grit runs off a front that is about to go. This is the readable cue.
  D.Sift-=Dt;
  if(D.Sift<=0.f){
   D.Sift=.17f;
   for(const auto& B:City){
    if(B.Down||B.Delay<=.05f||B.Type!=EBlockType::Tower||FVector::DistSquared2D(B.P,Eye)>FMath::Square(4200.))continue;
    FX(0,B.P+B.R.RotateVector({CityRand.FRandRange(-430.,430.),-18.,CityRand.FRandRange(420.,1080.)}),.5f);
   }
  }
  // A neutral collapse. Nobody is credited, both get the same warning.
  const auto Topple8=[&](const FVector& Around,double Reach,float Warning){
   TArray<int32> Options;
   for(int32 I=0;I<City.Num();++I){
    const auto& B=City[I];
    if(!B.Down&&B.Delay<0.f&&B.Type==EBlockType::Tower&&FVector::DistSquared2D(B.P,Around)<FMath::Square(Reach))Options.Add(I);
   }
   if(Options.IsEmpty())return false;
   TGuardValue<int32> Nobody(Acting8,2);
   QueueSection(Options[CityRand.RandRange(0,Options.Num()-1)],Warning);
   return true;
  };
  D.TremorAge+=Dt;
  if(Towers!=D.Fallen){D.Fallen=Towers;D.Quiet=0.f;}
  else D.Quiet+=Dt;
  // In ECHO nothing falls by itself. The shadows bring enough down.
  if(Echo11&&Echo11->On)break;
  if(!D.Sudden&&D.Quiet>FDuel8::QuietAt&&!Crushed){
   D.Quiet=0.f;
   const FVector First=D.Turn&1?Rival8->Centre():GetActorLocation(),Second=D.Turn&1?GetActorLocation():Rival8->Centre();
   if(Topple8(First,2100.,1.7f)||Topple8(Second,2100.,1.7f)||Topple8(First,4200.,1.7f)){
    ++D.Turn;D.TremorAge=0.f;
    Shake=FMath::Max(Shake,.55f);
    Cue42("Danger","danger",{},.9f,4);
   }
  }
  if(D.Clock>FDuel8::SuddenAt){
   if(!D.Sudden){D.Sudden=true;D.NextDrop=1.2f;Cue42("Danger","danger",{},1.f,4);}
   D.NextDrop-=Dt;
   if(D.NextDrop<=0.f){
    // The district gives way around both of them alike.
    D.NextDrop=3.4f;
    const FVector First=D.Turn&1?Rival8->Centre():GetActorLocation(),Second=D.Turn&1?GetActorLocation():Rival8->Centre();
    ++D.Turn;
    if(!Topple8(First,2300.,1.15f))Topple8(Second,2300.,1.15f);
   }
   // Ground with no front left beside it used to be safe for good.
   D.NextSky-=Dt;
   if(D.NextSky<=0.f&&!Crushed){
    D.NextSky=FMath::Lerp(2.6f,1.2f,FMath::Clamp((D.Clock-FDuel8::SuddenAt)/32.f,0.f,1.f))-.35f*D.Final();
    const bool His=(D.SkyTurn++&1)==0;
    Skyfall8(His);
    if(D.Heat()>.6f)Skyfall8(!His);
   }
   if(D.Clock>FDuel8::LimitAt&&!Crushed){EndRound8(INDEX_NONE);Enter(EScreen::Results);}
  }
  break;}
 case EStage8::Burial:{
  Rival8->Advance(Dt,false);
  // The blow reads first. Then the street dust rolls over him.
  if(!D.Dusted&&D.Age>.95f){
   D.Dusted=true;
   const FVector P=Rival8->BurialPoint;
   if(Layers5.Ready())Layers5.Wave(*this,FVector(P.X,P.Y,PavingZ(P)+18.),1.05f);
  }
  // The visible weight on top of him, the same solver bodies as the collapse.
  // The blow throws him several metres, so it waits until he slows down and
  // leads what is left of the slide.
  const FVector Hip=Rival8->Body->GetBoneLocation(TEXT("pelvis"));
  if(Dt>1.e-4f&&!D.HipWas.IsZero())D.Slide=FMath::VInterpTo(D.Slide,(Hip-D.HipWas)/Dt,Dt,22.f);
  const bool Known=!D.HipWas.IsZero();
  D.HipWas=Hip;
  if(D.PourAt<0.f&&Known&&((D.Age>.45f&&D.Slide.Size2D()<170.)||D.Age>2.f))D.PourAt=D.Age;
  while(D.PourAt>=0.f&&D.Poured<FDuel8::Load&&D.Age>=D.PourAt+.10f*D.Poured){
   const int32 I=D.Poured++;
   const bool Slab=I<3;
   const FVector Side=FVector::CrossProduct(FVector::UpVector,D.Way);
   static constexpr double Reach[]={-34.,46.,6.},Slip[]={-58.,44.,8.};
   const double Fan=FMath::DegreesToRadians(137.5*I),Out=18.+9.*I;
   FVector P=Hip+(FVector(D.Slide.X,D.Slide.Y,0.)*.22).GetClampedToMaxSize(95.);
   P+=Slab?D.Way*Reach[I]+Side*Slip[I]:D.Way*(FMath::Cos(Fan)*Out)+Side*(FMath::Sin(Fan)*Out);
   P.Z=Hip.Z+(Slab?330.+70.*I:380.+34.*I);
   const FVector Size=Slab?FVector(176.-22.*I,118.+13.*I,64.-7.*I):FVector(104.-6.*(I-3),76.-5.*(I-3),46.-3.*(I-3));
   // Never start a piece inside the heap. Look for air above it instead.
   FCollisionQueryParams Skip(NAME_None,false,this);
   const auto Room=[&]{return !GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Rubble8(),FCollisionShape::MakeSphere(Size.GetMax()*.46),Skip);};
   for(int32 Try=0;Try<3&&!Room();++Try)P.Z+=130.;
   if(!Room())continue;
   Debris("Cell37"+FString::FromInt((I*3+D.Round)%9),"Kit",P,Size,
          FRotator(-14.+19.*I,D.Way.Rotation().Yaw+37.*I,11.-9.*I),FVector(0.,0.,-690.)+D.Way*20.,Slab);
  }
  Replay(D.Age);
  if(Tape10&&Tape10->Done&&Tape10->Run>0.f)D.Age=FMath::Max(D.Age,FDuel8::BurialTime);
  if(D.Age>=FDuel8::BurialTime&&!Crushed&&!(Tape10&&(Tape10->Playing||Tape10->Waiting()))){EndRound8(0);Enter(EScreen::Results);}
  break;}
 case EStage8::Closed:
 case EStage8::Vision:
 case EStage8::Rewind:
  Rival8->Advance(Dt,false);
  break;
 default:break;
 }
}

// Place the lens on the open side of the fall, outside the rubble. Every
// candidate is tested against bodies in flight as well as settled ones.
void AZeroRunner::DuelCamera8(float Dt,FMinimalViewInfo& V)
{
 struct FLit8{AZeroRunner& G;float Dt;const FMinimalViewInfo& V;~FLit8(){G.DuelLamps8(Dt,V.Location);}} Lit{*this,Dt,V};
 if(!DuelLens8()){
  if(Duel8&&Duel8->Shot!=INDEX_NONE){
   Duel8->Shot=INDEX_NONE;
   if(PC){PC->HiddenActors.Reset();PC->HiddenPrimitiveComponents.Reset();}
   if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  }
  return;
 }
 auto& D=*Duel8;
 const float Real=RealStep8(*this,Dt);
 if(Echo11&&Echo11->Lens(*this,V)){D.Shot=4;D.Lens=V.Location;D.Focus=V.Location+V.Rotation.Vector()*600.;return;}
 if(Tape10&&Tape10->Playing){
  if(D.Shot!=3){
   D.LensAge=0.f;D.Cuts=0;
   if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  }
  D.Shot=3;D.Focus=Tape10->Focus;D.Lens=Tape10->Lens;
  V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
  V.Location=D.Lens;V.Rotation=Tape10->Turn;V.FOV=Tape10->Fov;
  V.PerspectiveNearClipPlane=12.f;
  Eye=V.Location;
  ClearLens8();
  D.LensAge+=Real;
  return;
 }
 if(D.Presenting()){
  // Meet the opponent before the first count. A slow push from below the
  // chest, long lens, with the avenue behind him.
  if(D.Shot==INDEX_NONE&&PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  D.Shot=2;
  const float T=FMath::Clamp(D.Age/D.Opening,0.f,1.f);
  const FVector C=Rival8->Centre();
  const FRotator Face(0.,Rival8->Driver->GetActorRotation().Yaw,0.);
  // Keep a hand's width of air over his hair inside the letterbox.
  D.Focus=C+FVector(0.,0.,FMath::Lerp(46.,63.,double(T)));
  D.Lens=C+Face.RotateVector(FVector(FMath::Lerp(338.,266.,double(T)),FMath::Lerp(-136.,-83.,double(T)),FMath::Lerp(-24.,34.,double(T))));
  V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
  V.Location=D.Lens;
  V.Rotation=(D.Focus-D.Lens).Rotation();
  // He stands right of centre. The name card takes the left.
  V.Rotation.Yaw-=9.5;
  V.FOV=44.f;
  Eye=V.Location;
  return;
 }
 const bool Own=OwnGrave8(),Closed=!Own&&D.Stage==EStage8::Closed;
 auto* Skin=Own?(NovaBody6?NovaBody6.Get():GetMesh()):Rival8->Body.Get();
 if(Own){
  if(D.OwnAge<=0.f){
   // The open side is away from the front that came down.
   double Near=1.e12;
   D.Way=-GetActorForwardVector();
   for(const auto& B:City)if(B.Down&&(B.Type==EBlockType::Tower||B.Type==EBlockType::Span)){
    const double L=FVector::DistSquared2D(B.P,GetActorLocation());
    if(L<Near&&L>1.){Near=L;D.Way=(GetActorLocation()-B.P).GetSafeNormal2D();}
   }
   D.Shot=INDEX_NONE;
  }
  D.OwnAge+=FMath::Max(Real,.0001f);
 }
 const float T=Own?D.OwnAge:Closed?D.Age+FDuel8::BurialTime:D.Age;
 if(!Closed&&Cine10()&&Flight10&&(T<FOrbit10::Length||(Tape10&&Tape10->Waiting()))){
  FVector Near10=((Own?Skin->GetBoneLocation(TEXT("spine_05")):Rival8->Chest())+Skin->GetBoneLocation(TEXT("pelvis")))*.5;
  Near10.Z=FMath::Max(Near10.Z,PavingZ(Near10)+30.);
  if(!Flight10->On){D.LensAge=0.f;Flight10->Begin(*this,Near10,!Own);Cue42("Slow_In","time_slow",{},.9f,4);}
  if(!Flight10->Fast&&T>1.75f){Flight10->Fast=true;Cue42("Slow_Out","time_slow",{},.8f,4);}
  Flight10->View(*this,V,Near10,Real);
  D.Shot=0;D.Focus=Flight10->Focus;D.Lens=Flight10->Lens;
  Eye=V.Location;
  ClearLens8();
  D.LensAge+=Real;
  return;
 }
 const int32 Wanted=T<FDuel8::CloseShot&&!Cine10()?0:1;
 FVector Subject=((Own?Skin->GetBoneLocation(TEXT("spine_05")):Rival8->Chest())+Skin->GetBoneLocation(TEXT("pelvis")))*.5;
 Subject.Z=FMath::Max(Subject.Z,PavingZ(Subject)+34.);
 // R12. The result looks at the body, as it does in solo. The long lens below often stood behind a slab.
 if(Cine10()&&Flight10&&Flight10->On){
  auto& O=*Flight10;
  if(!O.Judged){
   O.Settle(*this,Subject,Skin);
   O.Focus=Subject;
   if(O.RestSeen<.5)O.Rest=false;
   if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  }
  if(O.Rest){
   V.Location=O.RestAt;V.Rotation=O.RestTurn;V.FOV=62.f;V.PerspectiveNearClipPlane=12.f;
   V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
   D.Shot=1;D.Focus=Subject;D.Lens=O.RestAt;D.LensAge+=Real;
   Eye=V.Location;
   O.Unveil(*this,O.RestAt,Subject,Real);
   return;
  }
 }
 const FVector Held=D.Focus;
 D.Focus=FMath::VInterpTo(D.Focus,Subject,Real,D.Shot==INDEX_NONE?1000.f:6.5f);
 const FCollisionObjectQueryParams Mask=Rubble8();
 FCollisionQueryParams Skip(NAME_None,false,this);
 Skip.AddIgnoredActor(Rival8);
 Skip.AddIgnoredActor(Rival8->Driver);
 if(Source5)Skip.AddIgnoredActor(Source5);
 if(NovaActor6)Skip.AddIgnoredActor(NovaActor6);
 const auto Bulb=FCollisionShape::MakeSphere(30.f);
 const auto Hidden=[&](const FVector& P,double& Before){
  // How far in front of him the first surface stands.
  FHitResult Hit;
  Before=0.;
  if(GetWorld()->LineTraceSingleByObjectType(Hit,P,D.Focus,Mask,Skip))Before=FVector::Dist(Hit.ImpactPoint,D.Focus);
  return GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,Bulb,Skip);
 };
 double Before=0.;
 // Travel with a body that slides, so it never runs into the lens.
 if(D.Shot!=INDEX_NONE){
  FVector Along=D.Lens+(D.Focus-Held);
  Along.Z=FMath::Max(Along.Z,PavingZ(Along)+38.);
  double Clear=0.;
  if(!Hidden(Along,Clear))D.Lens=Along;
 }
 // A slab lying on him is the picture. A wall by the lens is not.
 bool Blocked=D.Shot!=INDEX_NONE&&Hidden(D.Lens,Before);
 const double Apart=FVector::Dist(D.Lens,D.Focus);
 Blocked|=D.Shot!=INDEX_NONE&&(Before>FMath::Max(300.,Wanted==0?FMath::Min(520.,Apart-330.):Apart-330.)||Apart<255.);
 D.LensAge+=Real;
 if(D.Shot!=Wanted)D.Cuts=0;
 if(D.Shot!=Wanted||(Blocked&&D.LensAge>(D.Cuts==1?.16f:.4f)&&D.Cuts<3)){
  // Stand off, outside the fall, on a long lens. Nine metres away the
  // camera still sat inside the rubble and saw the side of a slab.
  const TArray<double> Radii=Wanted==0?TArray<double>{1700.,1350.,1000.,720.,480.}:TArray<double>{1900.,1500.,1150.,840.};
  const TArray<double> Lifts=Wanted==0?TArray<double>{9.,16.,25.,36.}:TArray<double>{12.,21.,34.};
  static const FVector2D Panes[]={{-.75,-.3},{-.75,.35},{-.35,.05},{.35,.05},{.75,-.3},{.75,.35}};
  // Awnings, shop signs and cloth of a standing front reach two metres into
  // the street and have no body. Under them the frame is black.
  const auto Shop=[&](const FVector& P){
   for(const auto& B:City)if(!B.Down&&B.Type==EBlockType::Tower&&FVector::DistSquared2D(B.P,P)<FMath::Square(900.)){
    const FVector L=B.R.UnrotateVector(P-B.P);
    if(FMath::Abs(L.X)<560.&&L.Y>-270.&&L.Y<500.&&P.Z-PavingZ(P)<640.)return true;
   }
   return false;
  };
  FVector Marks[3]={Skin->GetBoneLocation(TEXT("head")),Skin->GetBoneLocation(TEXT("pelvis")),Skin->GetBoneLocation(TEXT("foot_l"))};
  if(Wanted==1){Marks[0]=D.Focus+FVector(0.,0.,150.);Marks[1]=D.Focus+FVector(0.,0.,24.);Marks[2]=D.Focus+FVector(0.,0.,260.);}
  double Vista[12];
  for(int32 I=0;I<12;++I){
   // The street behind him gives the frame its depth and its light.
   FHitResult Hit;
   const FVector From=D.Focus+FVector(0.,0.,230.),Way=FRotator(0.,D.Way.Rotation().Yaw+30.*I,0.).Vector();
   Vista[I]=GetWorld()->LineTraceSingleByObjectType(Hit,From,From-Way*3600.,Mask,Skip)?Hit.Distance/3600.:1.;
  }
  TArray<TPair<FVector,FVector>> Air;
  for(const auto& F:Masonry)if(const auto* Piece=F.Model.Get();Piece&&F.Large)Air.Emplace(Piece->GetActorLocation(),Piece->GetVelocity());
  double Best=-1.e9;
  FVector Pick=D.Focus+D.Way*Radii[0]+FVector(0.,0.,190.);
  for(const double Radius:Radii)for(const double Lift:Lifts)for(int32 I=0;I<12;++I){
   const FVector Way=FRotator(Lift,D.Way.Rotation().Yaw+30.*I,0.).Vector();
   FVector P=D.Focus+Way*Radius;
   P.Z=FMath::Max(P.Z,PavingZ(P)+42.);
   double Front=0.;
   if(Hidden(P,Front))continue;
   double Merit=.55*Vista[I]+.35*Way.Dot(D.Way)-.00022*(Radii[0]-Radius)-.006*Lift;
   for(const auto& Mark:Marks){
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByObjectType(Hit,P,Mark,Mask,Skip)||FVector::Dist(Hit.ImpactPoint,Mark)<45.)Merit+=.75;
    else if(FVector::Dist(Hit.ImpactPoint,P)<340.)Merit-=.8;
   }
   if(D.Shot==Wanted)Merit-=.0006*FVector::Dist(P,D.Lens);
   // Overhead lines hang ten metres up. They have no body to trace.
   Merit-=.35*FMath::SmoothStep(520.,760.,P.Z-PavingZ(P));
   if(Shop(P))Merit-=3.;
   else for(const double Part:{.15,.3,.45})if(Shop(FMath::Lerp(P,D.Focus,Part)))Merit-=.5;
   // Everything below only takes away.
   if(Merit<=Best)continue;
   // A clean foreground across the frame, not only along its axis.
   const FVector Line=D.Focus-P,Ahead=Line.GetSafeNormal(),Across=FVector::CrossProduct(FVector::UpVector,Ahead).GetSafeNormal(),Above=FVector::CrossProduct(Ahead,Across);
   const double Half=Wanted==0?300.:600.;
   for(const auto& Pane:Panes){
    FHitResult Hit;
    if(GetWorld()->LineTraceSingleByObjectType(Hit,P,D.Focus+Across*(Pane.X*Half)+Above*(Pane.Y*Half),Mask,Skip)&&Hit.Distance<Line.Size()*.55)Merit-=.24;
   }
   // What is still in the air must neither land on the lens nor cross
   // the view in the next half second.
   int32 Cross=0;
   for(const auto& [At,V8]:Air){
    if(FMath::PointDistToSegment(P,At,At+V8*.5+FVector(0.,0.,FMath::Min(0.,V8.Z)*.3))<330.)Merit-=.55;
    for(const double Later:{.12,.35,.6}){
     const FVector Q=At+V8*Later-FVector(0.,0.,V8.IsNearlyZero(30.)?0.:490.*Later*Later),On=FMath::ClosestPointOnSegment(Q,P,D.Focus);
     if(FVector::Dist(Q,On)<150.&&FVector::Dist(On,D.Focus)>240.){++Cross;break;}
    }
   }
   Merit-=FMath::Min(1.2,.3*Cross);
   if(Merit>Best){Best=Merit;Pick=P;}
  }
  UE_LOG(LogTemp,Display,TEXT("Lens8 round %d age %.2f shot %d cut %d merit %.2f apart %.0f before %.0f from %s to %s"),
         D.Round,T,Wanted,D.Shot==Wanted?D.Cuts:0,Best,FVector::Dist(Pick,D.Focus),Before,*D.Lens.ToCompactString(),*Pick.ToCompactString());
  D.Lens=Pick;
  D.Shot=Wanted;
  D.LensAge=0.f;
  ++D.Cuts;
  if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 }else{
  // Slow push on impact, then a rising orbit over the settled heap.
  const FVector Arm=D.Lens-D.Focus;
  // The same travel in the frame from any distance.
  const double Orbit=(Wanted==0?2.4:Closed?1.6:3.4)*FMath::Min(1.,800./FMath::Max(1.,Arm.Size()))*Real;
  const double Push=Wanted==0?1.-.05*Real:1.;
  FVector Next=D.Focus+Arm.RotateAngleAxis(Orbit,FVector::UpVector)*Push;
  if(Wanted==1&&!Closed)Next.Z+=26.*Real;
  double Ahead=0.;
  if(!Hidden(Next,Ahead))D.Lens=Next;
 }
 // The angle follows the distance, so he keeps his size in the frame.
 const double Away=FMath::Max(255.,FVector::Dist(D.Lens,D.Focus));
 const auto Angle=[&](double Half){return float(FMath::Clamp(2.*FMath::RadiansToDegrees(FMath::Atan(Half/Away)),17.,72.));};
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.Location=D.Lens;
 V.PerspectiveNearClipPlane=60.f;
 V.Rotation=(D.Focus+FVector(0.,0.,Wanted==0?46.:96.)-D.Lens).Rotation();
 V.FOV=Wanted==0?Angle(FMath::Lerp(330.,265.,double(FMath::SmoothStep(0.f,1.4f,T)))):Angle(620.);
 // Results occupy the left third. Keep him to the right of them.
 if(Closed)V.Rotation.Yaw-=11.5*FMath::SmoothStep(0.f,.7f,D.Age);
 if(Own)V.Rotation.Yaw-=11.5*FMath::SmoothStep(2.3f,3.4f,D.OwnAge);
 const float Kick=FMath::Max(Shake,Wanted==0?.55f*(1.f-FMath::SmoothStep(0.f,.7f,T)):0.f);
 V.Rotation+=FRotator(.9*Kick*FMath::Sin(T*61.),.6*Kick*FMath::Cos(T*53.),.7*Kick*FMath::Sin(T*41.));
 Eye=V.Location;
 ClearLens8();
}

// Only this view loses them. The lines over the street have no body, so no trace
// finds them, and a piece that drops past the lens fills the whole frame.
void AZeroRunner::ClearLens8()
{
 if(!PC||!Duel8)return;
 auto& D=*Duel8;
 if(D.LensAge<=0.f){PC->HiddenActors.Reset();PC->HiddenPrimitiveComponents.Reset();}
 if(PC->HiddenPrimitiveComponents.IsEmpty())for(auto& Wire:Wires8)if(Wire.IsValid())PC->HiddenPrimitiveComponents.Add(Wire.Get());
 const FVector Line=D.Focus-D.Lens,Ahead=Line.GetSafeNormal(),Across=FVector::CrossProduct(FVector::UpVector,Ahead).GetSafeNormal(),Above=FVector::CrossProduct(Ahead,Across);
 const double Half=D.Shot==0?150.:300.;
 static const FVector2D Rays[]={{0.,0.},{-1.,-.35},{-1.,.5},{1.,-.35},{1.,.5}};
#if UE_BUILD_DEVELOPMENT
 // -ZeroLens8 names everything drawn between the lens and the first 45 percent.
 static const bool Tell=FParse::Param(FCommandLine::Get(),TEXT("ZeroLens8"));
 if(Tell&&int32(D.LensAge*30.f)%6==0)for(TObjectIterator<UPrimitiveComponent> It;It;++It){
  auto* C=*It;
  if(C->GetWorld()!=GetWorld()||!C->IsRegistered()||!C->IsVisible()||!C->GetOwner()||C->GetOwner()==this)continue;
  auto* Many=Cast<UInstancedStaticMeshComponent>(C);
  const int32 Count=Many?Many->GetInstanceCount():1;
  int32 Most=0,Which=INDEX_NONE;
  for(int32 I=0;I<Count;++I){
   FBox Box=C->Bounds.GetBox();
   if(Many){
    FTransform At;
    if(!Many->GetStaticMesh()||!Many->GetInstanceTransform(I,At,true))continue;
    Box=Many->GetStaticMesh()->GetBoundingBox().TransformBy(At);
   }
   int32 Met=0;
   for(const auto& Ray:Rays){
    const FVector Way=(D.Focus+Across*(Ray.X*Half)+Above*(Ray.Y*Half)-D.Lens)*.45;
    Met+=FMath::LineBoxIntersection(Box.ExpandBy(6.),D.Lens,D.Lens+Way,Way)?1:0;
   }
   if(Met>Most){Most=Met;Which=I;}
  }
  if(!Most)continue;
  auto* Plain=Cast<UStaticMeshComponent>(C);
  UE_LOG(LogTemp,Display,TEXT("Near8 age %.2f shot %d rays %d %s mesh %s mat %s owner %s item %d of %d size %s query %d type %d moving %.0f"),
         D.LensAge,D.Shot,Most,*C->GetClass()->GetName(),Plain&&Plain->GetStaticMesh()?*Plain->GetStaticMesh()->GetName():TEXT("-"),
         C->GetMaterial(0)?*C->GetMaterial(0)->GetName():TEXT("-"),*C->GetOwner()->GetName(),Which,Count,*C->Bounds.GetBox().GetSize().ToCompactString(),
         int32(C->IsQueryCollisionEnabled()),int32(C->GetCollisionObjectType()),C->GetOwner()->GetVelocity().Size());
 }
#endif
 for(const auto& F:Masonry){
  auto* Piece=F.Model.Get();
  if(!Piece||!Piece->GetRootComponent()||Piece->GetVelocity().SizeSquared()<90.*90.||PC->HiddenActors.Contains(Piece))continue;
  const FBox Box=Piece->GetRootComponent()->Bounds.GetBox();
  if(FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(D.Lens))>Line.Size()*.4)continue;
  int32 Met=0;
  for(const auto& Ray:Rays){
   const FVector Way=(D.Focus+Across*(Ray.X*Half)+Above*(Ray.Y*Half)-D.Lens)*.4;
   Met+=FMath::LineBoxIntersection(Box,D.Lens,D.Lens+Way,Way)?1:0;
  }
  if(Met<3)continue;
  PC->HiddenActors.Add(Piece);
  UE_LOG(LogTemp,Verbose,TEXT("Lens8 clears %s size %s speed %.0f rays %d"),*Piece->GetName(),*Box.GetSize().ToCompactString(),Piece->GetVelocity().Size(),Met);
 }
}

// The key goes to the first place that sees the body. A slab over him used to
// leave the whole close shot in its shadow. Exposure on him stays the same.
void AZeroRunner::GraveKey8(const FVector& On,const FVector& Lens,const FVector& Arm,double Side,float Gain,float Rate,float Real)
{
 auto& D=*Duel8;
 auto* L=Lamps8[2].Get();
 const FVector Off=FVector::CrossProduct(FVector::UpVector,Arm);
 // The lens may stand seventeen metres off. The lamp stays near him.
 const double Reach=FMath::Clamp(FVector::Dist2D(Lens,On),240.,680.);
 const FVector Spots[]={
  On+Arm*300.+Off*Side+FVector(0.,0.,330.),
  On+Arm*300.-Off*Side+FVector(0.,0.,330.),
  On+Arm*Reach*.8+Off*170.+FVector(0.,0.,165.),
  On+Arm*Reach*.8-Off*170.+FVector(0.,0.,165.),
  On+Arm*190.+FVector(0.,0.,210.),
  On+(Lens-On).GetClampedToMaxSize(760.)+Arm*25.+Off*45.+FVector(0.,0.,48.)};
 FCollisionQueryParams Skip(NAME_None,false,this);
 if(Rival8){Skip.AddIgnoredActor(Rival8);Skip.AddIgnoredActor(Rival8->Driver);}
 if(Source5)Skip.AddIgnoredActor(Source5);
 if(NovaActor6)Skip.AddIgnoredActor(NovaActor6);
 const auto Clear=[&](int32 I){
  FHitResult Hit;
  return !GetWorld()->LineTraceSingleByObjectType(Hit,Spots[I],On+FVector(0.,0.,12.),Rubble8(),Skip)||FVector::Dist(Hit.ImpactPoint,On)<60.;
 };
 const bool Cut=D.SpotShot!=D.Shot;
 if(Cut||!Clear(D.Spot)){
  D.Spot=UE_ARRAY_COUNT(Spots)-1;
  for(int32 I=0;I<UE_ARRAY_COUNT(Spots);++I)if(Clear(I)){D.Spot=I;break;}
  D.SpotShot=D.Shot;
 }
 const FVector P=Cut?Spots[D.Spot]:FMath::VInterpTo(L->GetComponentLocation(),Spots[D.Spot],Real,9.f);
 L->SetWorldLocation(P);
 const float Want=Gain*float(FMath::Square(FMath::Clamp(FVector::Dist(P,On),220.,900.)/470.));
 L->SetIntensity(Cut?Want:FMath::FInterpTo(L->Intensity,Want,Real,Rate));
}

void AZeroRunner::DuelLamps8(float Dt,const FVector& Lens)
{
 const bool Show=Versus8&&Duel8&&Rival8&&!InShowcase();
 // His introduction opens on a close view. Without this the first half
 // second shows his jacket and skin from the coarsest texture levels.
 if(Rival8&&(Screen==EScreen::Title||Show&&Duel8->Stage==EStage8::Count)&&(Warm8+=Dt)>4.f){
  Warm8=0.f;
  Rival8->Warm(8.f);
 }
 if(!Show&&!Lamps8[0].IsValid())return;
 for(int32 I=0;I<4;++I)if(!Lamps8[I].IsValid()){
  auto* L=NewObject<UPointLightComponent>(this);
  L->SetMobility(EComponentMobility::Movable);
  L->SetupAttachment(GetRootComponent());
  L->SetAbsolute(true,true,true);
  L->SetCastShadows(I==2);
  L->SetVolumetricScatteringIntensity(0.f);
  L->SetIndirectLightingIntensity(I==0?.35f:0.f);
  if(I==0){
   // Even falloff. A wall beside the lens gets no more than the far kerb.
   L->SetUseInverseSquaredFalloff(false);
   L->SetLightFalloffExponent(1.5f);
   L->SetSpecularScale(.04f);
   L->SetLightColor(FLinearColor(.60f,.80f,1.f));
   L->SetAttenuationRadius(3100.f);
  }else if(I==3){
   // R12. Lies on the street and looks up: the underside of a slab was a black hole in the picture.
   L->SetUseInverseSquaredFalloff(false);
   L->SetLightFalloffExponent(1.6f);
   L->SetSpecularScale(1.f); // Steel has nothing but its sheen.
   L->SetSourceRadius(70.f);
   L->SetLightColor(FLinearColor(.78f,.86f,1.f));
   L->SetAttenuationRadius(950.f);
  }else{
   L->SetIntensityUnits(ELightUnits::Candelas);
   L->SetSpecularScale(.30f);
   L->SetSourceRadius(I==1?22.f:40.f);
   L->SetLightColor(I==1?FLinearColor(.74f,.90f,1.f):FLinearColor(1.f,.90f,.80f));
   L->SetAttenuationRadius(I==1?460.f:1500.f);
   if(I==1)L->SetLightingChannels(false,true,false);
  }
  L->SetIntensity(0.f);
  L->RegisterComponent();
  Lamps8[I]=L;
 }
 for(auto& L:Lamps8)if(L->IsVisible()!=Show)L->SetVisibility(Show);
 if(!Show)return;
 auto& D=*Duel8;
 const float Real=RealStep8(*this,Dt);
 if(Tape10&&Tape10->Playing){Tape10->Light(*this,Real);D.SpotShot=INDEX_NONE;return;}
 if(Lamps8[3]->Intensity>0.f)Lamps8[3]->SetIntensity(0.f);
 D.RuinAge+=Real;
 if(D.RuinAge>.3f){
  D.RuinAge=0.f;
  double Dark=0.,All=0.;
  for(const auto& B:City)if(B.Type==EBlockType::Tower){
   const double W=1.-FMath::SmoothStep(1500.,4200.,FVector::Dist2D(B.P,GetActorLocation()));
   All+=W;
   if(B.Down||B.Delay>=0.f)Dark+=W;
  }
  D.Ruin=All>.01?float(Dark/All):0.f;
 }
 const bool Grave=D.Stage==EStage8::Burial||(D.Stage==EStage8::Closed&&D.Winner==0);
 static float Gain[3]={.62f,5.2f,38.f},Intro8[2]={15.f,14.f};
#if UE_BUILD_DEVELOPMENT
 static const bool Tuned=[]{
  FString Text;TArray<FString> W;
  if(FParse::Value(FCommandLine::Get(),TEXT("ZeroLamps8="),Text,false)&&Text.ParseIntoArray(W,TEXT("/"))==3)
   for(int32 I=0;I<3;++I)Gain[I]=FCString::Atof(*W[I]);
  if(FParse::Value(FCommandLine::Get(),TEXT("ZeroPortrait8="),Text,false)&&Text.ParseIntoArray(W,TEXT("/"))==2)
   for(int32 I=0;I<2;++I)Intro8[I]=FCString::Atof(*W[I]);
  return true;}();
 (void)Tuned;
#endif
 const auto Ease=[&](int32 I,float Want,float Rate){Lamps8[I]->SetIntensity(FMath::FInterpTo(Lamps8[I]->Intensity,Want,Real,Rate));};
 // Behind and above the lens, so the face of a slab beside it stays readable.
 Lamps8[0]->SetWorldLocation(Eye-(GetActorLocation()-Eye).GetSafeNormal2D()*130.+FVector(0.,0.,210.));
 Ease(0,Gain[0]*(Grave?.95f:.24f+.76f*FMath::Pow(FMath::Clamp(D.Ruin*1.5f,0.f,1.f),.75f)),Grave?14.f:1.6f);
 if(Grave)Lamps8[0]->SetWorldLocation(D.Shot==0?D.Focus+(D.Lens-D.Focus).GetClampedToMaxSize(800.)+(D.Lens-D.Focus).GetSafeNormal2D()*90.+FVector(0.,0.,130.):D.Focus+FVector(0.,0.,620.));
 // Always from his front, a little above the brow.
 const FVector C=Rival8->Centre();
 FVector Near=(Eye-C).GetSafeNormal2D();
 if(Near.IsNearlyZero())Near=FVector(-1.,0.,0.);
 const FVector Side=FVector::CrossProduct(FVector::UpVector,Near);
 Lamps8[1]->SetWorldLocation(C+Near*128.+Side*(D.Presenting()?-104.:62.)+FVector(0.,0.,118.));
 // Under the slabs the strips of his suit leak out and die away.
 if((Lamps8[1]->AttenuationRadius>500.f)!=Grave){
  Lamps8[1]->SetLightingChannels(Grave,true,false);
  Lamps8[1]->SetAttenuationRadius(Grave?680.f:460.f);
  Lamps8[1]->SetLightColor(Grave?FLinearColor(.24f,.70f,1.f):FLinearColor(.74f,.90f,1.f));
 }
 if(Grave){
  const float Since=D.Age+(D.Stage==EStage8::Closed?FDuel8::BurialTime:0.f);
  const float Beat=.72f+.28f*FMath::Sin(Since*5.4f)*(.6f+.4f*FMath::Sin(Since*17.f));
  const FVector Leak=D.Focus+FVector(0.,0.,62.);
  Lamps8[1]->SetWorldLocation(Leak);
  // While he still stands this spot is beside his head. Hair and brows would burn out.
  const double Off=FVector::Dist(Leak,Rival8->Body->GetBoneLocation(TEXT("head")));
  const float Clear10=float(FMath::Clamp(FMath::Square(Off/105.),.05,1.));
  Ease(1,Gain[1]*3.2f*Beat*Clear10*FMath::Lerp(1.f,.22f,FMath::SmoothStep(2.f,9.f,Since)),Clear10<.5f?40.f:16.f);
 }else Ease(1,!Rival8->Alive()?0.f:D.Presenting()?Intro8[0]:Gain[1],D.Age<.2f?60.f:5.f);
 // The player's own burial gets the same key, in his colour.
 const bool Mine=Crushed&&!Grave;
 if(Mine){
  auto* Skin=NovaBody6?NovaBody6.Get():GetMesh();
  const FVector Hip=Skin&&Skin->GetSkeletalMeshAsset()?Skin->GetBoneLocation(TEXT("pelvis")):GetActorLocation();
  FVector Arm=(Lens-Hip).GetSafeNormal2D();
  if(Arm.IsNearlyZero())Arm=-GetActorForwardVector();
  Lamps8[2]->SetLightColor(FLinearColor(.72f,.89f,1.f));
  GraveKey8(Hip,Lens,Arm,260.,Gain[2]*.95f,5.f,Real);
  Lamps8[0]->SetWorldLocation(Hip+FVector(0.,0.,560.));
  Ease(0,Gain[0]*.9f,9.f);
  return;
 }
 // His introduction has an edge light in his own colour, out of the frame
 // behind the shoulder that faces the dark side of the street.
 const bool Edge=D.Presenting();
 if(Lamps8[2]->LightingChannels.bChannel0==Edge){
  Lamps8[2]->SetLightingChannels(!Edge,true,false);
  Lamps8[2]->SetIntensity(0.f);
  Lamps8[2]->SetLightColor(Edge?FLinearColor(.42f,.82f,1.f):FLinearColor(1.f,.90f,.80f));
 }
 if(Edge){
  Lamps8[2]->SetWorldLocation(C-Near*150.+Side*118.+FVector(0.,0.,150.));
  Ease(2,Intro8[1],D.Age<.2f?60.f:5.f);
  return;
 }
 if(Lamps8[2]->Intensity<.01f)Lamps8[2]->SetLightColor(FLinearColor(1.f,.90f,.80f));
 // The burial key rides beside the lens, so what the lens sees is lit.
 const FVector Arm=(D.Lens-D.Focus).GetSafeNormal2D();
 if(Grave)GraveKey8(D.Focus,D.Lens,Arm,D.Shot==0?150.:270.,Gain[2],7.f,Real);
 else{D.SpotShot=INDEX_NONE;Ease(2,0.f,30.f);}
}

void AZeroRunner::DuelGrade8(FMinimalViewInfo& V) const
{
 if(!Versus8||!Duel8)return;
 auto& P=V.PostProcessSettings;
 const auto& D=*Duel8;
 if(Echo11)Echo11->Grade(V);
 if(Echo11&&Echo11->Holding())return;
 if(D.Presenting()&&Quality>=2){
  P.bOverride_DepthOfFieldFocalDistance=P.bOverride_DepthOfFieldFstop=P.bOverride_DepthOfFieldSensorWidth=true;
  P.DepthOfFieldFocalDistance=float(FVector::Dist(D.Lens,Rival8->Centre()));
  P.DepthOfFieldFstop=2.2f;
  P.DepthOfFieldSensorWidth=36.f;
 }else if(DuelLens8()&&Quality>=2){
  P.bOverride_DepthOfFieldFocalDistance=P.bOverride_DepthOfFieldFstop=P.bOverride_DepthOfFieldSensorWidth=true;
  P.DepthOfFieldFocalDistance=float(FVector::Dist(D.Lens,D.Focus));
  P.DepthOfFieldFstop=D.Shot==0?2.8f:D.Shot==3?2.4f:4.f;
  P.DepthOfFieldSensorWidth=30.f;
 }
 const float Hurt=1.f-FMath::SmoothStep(.05f,.75f,D.HurtAge);
 if(Hurt>0.f&&D.Stage==EStage8::Fight){
  P.VignetteIntensity+=.52f*Hurt;
  P.SceneFringeIntensity+=2.1f*Hurt;
  P.ColorSaturation=FVector4(.94-.42*Hurt,.93-.47*Hurt,.94-.47*Hurt,1.);
 }
 // Close to the end the edges of the picture breathe.
 if(D.Stage==EStage8::Fight&&D.Life[0]<FDuel8::LowAt&&D.Life[0]>0.f&&!Crushed)
  P.VignetteIntensity+=.24f+.16f*FMath::Sin(D.Clock*6.3f);
 if(Tape10&&Tape10->Playing){
  // Drained and hard, with a flash of the lens as it lands.
  const float Snap=float(FMath::Exp(-FMath::Abs(Tape10->S)*22.));
  P.ColorSaturation=FVector4(.58,.60,.66,1.);
  P.ColorContrast=FVector4(1.13,1.14,1.15,1.);
  P.VignetteIntensity+=.30f;
  P.SceneFringeIntensity+=.25f+1.9f*Snap;
  P.BloomIntensity+=.5f*Snap;
 }else if(D.Stage==EStage8::Burial){
  const float Cold=1.f-FMath::SmoothStep(FDuel8::CloseShot-.2f,FDuel8::CloseShot+.6f,D.Age);
  P.ColorSaturation=FVector4(.94-.30*Cold,.93-.29*Cold,.94-.24*Cold,1.);
  P.ColorContrast=FVector4(1.04+.09*Cold,1.05+.09*Cold,1.06+.09*Cold,1.);
  P.VignetteIntensity+=.18f*Cold;
 }
}

FVector AZeroRunner::Lean8(int32 Section) const {return Versus8?Corner8(Section):FVector::ZeroVector;}
FVector AZeroRunner::Corner8(int32 Section) const
{
 if(!City.IsValidIndex(Section))return FVector::ZeroVector;
 const auto& B=City[Section];
 if(B.Type!=EBlockType::Tower)return FVector::ZeroVector;
 const double X=FMath::Abs(B.P.X),Y=FMath::Abs(B.P.Y);
 if(X<1500.&&Y<1100.&&X>Y)return FVector(-FMath::Sign(B.P.X),0.,0.);
 if(Y<1500.&&X<1100.&&Y>X)return FVector(0.,-FMath::Sign(B.P.Y),0.);
 return FVector::ZeroVector;
}

// Without this the crossing would be a place no front can reach, and the
// better fighter would simply stand there. Upper floors travel furthest.
void AZeroRunner::Topple8(int32 Section,int32 First,float Push)
{
 const FVector Way=Lean8(Section);
 for(int32 I=First;I<Masonry.Num();++I){
  auto* Piece=Masonry[I].Model.Get();
  auto* C=Piece?Cast<UPrimitiveComponent>(Piece->GetRootComponent()):nullptr;
  if(!C)continue;
  C->ComponentTags.AddUnique(Weight8::Tag);
  if(!Way.IsNearlyZero()&&C->IsSimulatingPhysics())
   C->SetPhysicsLinearVelocity(C->GetPhysicsLinearVelocity()+Way*Push*FMath::Min(540.,230.+.11*C->Bounds.Origin.Z));
 }
}

// Where both fighters stood, in the footprint of the front, when it was hit
// and when it let go. X runs along the facade, negative Y is the street.
void AZeroRunner::Front8(int32 Section,const TCHAR* Event)
{
 if(!Duel8||!Rival8||!City.IsValidIndex(Section))return;
 const auto& B=City[Section];
 const FVector A=B.R.UnrotateVector(GetActorLocation()-B.P),R=B.R.UnrotateVector(Rival8->Centre()-B.P);
 UE_LOG(LogTemp,Display,TEXT("Front8 round %d clock %.2f section %d %s %s by %d player %.0f %.0f rival %.0f %.0f"),
        Duel8->Round,Duel8->Clock,Section,B.Type==EBlockType::Span?TEXT("span"):TEXT("tower"),Event,B.Cause8,A.X,A.Y,R.X,R.Y);
}

// Reels with their own fixed lens and clock, and the rule tests, keep the plain camera.
bool AZeroRunner::Cine10() const
{
 return !Test&&!KeyTest&&(!Capture||Versus8||Reel42=="Death10")&&(!Demo||Versus8)&&NovaBody6;
}
// Solo has no kill cam. The flight ends on the side from which the finale looks into the face.
void AZeroRunner::SoloFlight10(float Dt,FMinimalViewInfo& V)
{
 if(Versus8||!Flight10||!Crushed||!Finale5.Active||Finale5.Nonlethal||!Cine10())return;
 auto& O=*Flight10;
 if(O.On&&O.Age>4.4f){
  if(O.Rest){
   V.Location=O.RestAt;V.Rotation=O.RestTurn;V.FOV=62.f;V.PerspectiveNearClipPlane=12.f;
   V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
   Eye=V.Location;
   O.Unveil(*this,O.RestAt,O.Focus,RealStep8(*this,Dt));
  }
  return;
 }
 FVector Body=(NovaBody6->GetBoneLocation(TEXT("spine_05"))+NovaBody6->GetBoneLocation(TEXT("pelvis")))*.5;
 Body.Z=FMath::Max(Body.Z,PavingZ(Body)+30.);
 if(!O.On)O.Begin(*this,Body,false,Finale5.Side10().Rotation().Yaw);
 FMinimalViewInfo Fly=V;
 O.View(*this,Fly,Body,RealStep8(*this,Dt));
 if(O.Age>2.72f)O.Settle(*this,Body);
 if(O.Rest){V.Location=O.RestAt;V.Rotation=O.RestTurn;V.FOV=62.f;}
 const double W=FMath::SmoothStep(2.75,4.35,double(O.Age));
 V.Location=FMath::Lerp(Fly.Location,V.Location,W);
 if(O.Rest)O.Unveil(*this,V.Location,Body,RealStep8(*this,Dt));
 V.Rotation=FQuat::Slerp(Fly.Rotation.Quaternion(),V.Rotation.Quaternion(),W).Rotator();
 V.FOV=FMath::Lerp(Fly.FOV,V.FOV,float(W));
 V.PerspectiveNearClipPlane=Fly.PerspectiveNearClipPlane;
 V.AspectRatioAxisConstraint=Fly.AspectRatioAxisConstraint;
 Eye=V.Location;
}
