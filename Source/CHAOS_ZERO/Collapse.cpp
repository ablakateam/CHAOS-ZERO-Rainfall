#include "Zero.h"
#include "Body12.h"
#include "Paint11.h"
#include "Pall11.h"
#include "Echo11.h"
#include "Replay10.h"
#include "City37.h"
#include "Duel8.h"
#include "Topple10.h"
#include "Rigid13.h"
#include "Recall13.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/World.h"
#include "UObject/ObjectKey.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMeshActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Dynamics37.inl"
#include "Contact41.inl"

// Round-local lookup. FObjectKey retains the serial number without keeping
// the source actor alive. A hash collision still requires full key equality.
struct FRubbleIndex5
{
 struct FKey
 {
  FObjectKey Mesh;
  TArray<FObjectKey,TInlineAllocator<3>> Slots;
  uint32 Flags=0;
  bool operator==(const FKey& Other) const
  {
   return Mesh==Other.Mesh&&Flags==Other.Flags&&Slots==Other.Slots;
  }
  friend uint32 GetTypeHash(const FKey& Key)
  {
   uint32 Hash=HashCombineFast(GetTypeHash(Key.Mesh),Key.Flags);
   for(const auto& Slot:Key.Slots)Hash=HashCombineFast(Hash,GetTypeHash(Slot));
   return Hash;
  }
 };
 TMap<FKey,TWeakObjectPtr<UInstancedStaticMeshComponent>> Batches;
};

namespace {
constexpr int MaxSites=5;
constexpr int MaxRunout=220;
// District.cpp lays a 118 m ground slab. Start a conservative final descent
// while there is still room for the last physics step at the outer edge.
bool NearGroundEdge(const FVector& P){return FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>5650.;}
const FName RubbleTag(TEXT("Rubble"));
const FName PersistentTag(TEXT("PersistentLarge"));
const FName StreetPropTag(TEXT("StreetProp"));
const FName WreckTag(TEXT("StreetWreck"));
// Match the smallest splittable slab in Refracture, regardless of which
// local axis is longest. Authored structural parts (including slender
// masts) are always solid even when they fall below this size.
bool SlabSize43(FVector Size)
{
 const double Long=Size.GetMax(),Short=Size.GetMin();
 return Long>=90.&&Short>=11.&&Size.X+Size.Y+Size.Z-Long-Short>=29.;
}
bool Structural43(UStaticMeshComponent* Body)
{
 return Body->ComponentHasTag(PersistentTag)||Body->ComponentHasTag(WreckTag);
}
void SetWreckChannels43(UStaticMeshComponent* C,bool Solid,bool Transfer5=false)
{
 // Publish the same final channel table once. Avoid rebuilding the query
 // filter after each channel, especially for transferred dynamic bodies.
 FCollisionResponseContainer Responses=C->GetCollisionResponseToChannels();
 if(Transfer5)Responses.SetAllChannels(ECR_Ignore);
 Responses.SetResponse(ECC_Pawn,Solid?ECR_Block:ECR_Ignore);
 Responses.SetResponse(ECC_Visibility,ECR_Block);
 if(Transfer5&&Solid)Responses.SetResponse(ECC_WorldStatic,ECR_Block);
 C->SetCollisionResponseToChannels(Responses);
 // StepUp and ramp-following are separate in CharacterMovement. Suppress
 // both on irregular edges. Still allow landing on a flat deck after a jump.
 C->CanCharacterStepUpOn=ECB_No;
 if(Solid){
  // A cylinder or the thin horizontal flange of a steel girder can
  // register a level floor at the toe of the capsule, even at zero slope.
  const FName Shape=C->GetStaticMesh()?C->GetStaticMesh()->GetFName():NAME_None;
  const bool NoFloor=Shape=="Cylinder"||Shape=="Cell379"||Shape=="Cell3710"||Shape=="Cell3711";
  C->SetWalkableSlopeOverride(FWalkableSlopeOverride(NoFloor?WalkableSlope_Unwalkable:WalkableSlope_Decrease,1.f));
 }
}
// An instance loses its individual component on hand-off. Preserve both
// remaining fracture depth and surface identity in the batch key.
const FName RuinKinds[]={
 TEXT("StreetAssembly35"),TEXT("RoomProxy33"),TEXT("FixtureVisual33"),TEXT("OfficeDesk33"),TEXT("OfficeChair33"),
 TEXT("OfficeShelf33"),TEXT("TaskLamp33"),TEXT("Papers33"),TEXT("Girder33"),TEXT("Wood33"),
 TEXT("Split33"),TEXT("Final33"),TEXT("Kicked33"),TEXT("Lightbox43"),TEXT("ElectricalPanel5")
};
int SiteBudget(int Preset){return Preset==0?2:Preset==1?3:MaxSites;}
float FirePower(int Preset){return Preset==0?.62f:Preset==1?.80f:1.f;}
float FirePulse36(float Age,float Offset)
{
 // The same short flare drives the pool, volume and reflected spill light.
 const float T=Age+Offset;
 const float Eddy=sin(1.87f*T+Offset)*.82f+.35f*cos(3.47f*T);
 return .856f+.073f*sin(11.2f*T+Eddy)+.041f*sin(23.3f*T-Eddy)+.026f*sin(5.7f*T+Offset);
}
EBreakCue DebrisSurface(const FString& Shape,const FString& Finish)
{
 if(Shape.StartsWith("Tear45_"))return EBreakCue::Girder;
 if(Shape.StartsWith("Cr45"))return EBreakCue::Slab;
 if(Shape.StartsWith("Shard45_")||Finish=="Glass"||Finish=="Pane"||Finish=="Window")return EBreakCue::Pane;
 // Multi-material facade sections carry glass inserts on a concrete skeleton.
 if(Shape.StartsWith("Cell38")||Shape.StartsWith("Cell37")||Shape.StartsWith("Rift")||Finish=="Masonry"||Finish=="Pier"||Finish=="Cast32")return EBreakCue::Slab;
 if(Finish=="Panel32"||Finish=="Frame32"||Finish=="Rust"||Finish=="Slate"||Finish=="Trim"||Finish=="Brass"||Finish=="Stripe"||
    Shape=="Hydrant03"||Shape=="Barrier03"||Shape=="Pole03"||Shape=="Bin33"||
    Shape=="Kei03"||Shape=="Yatai03"||Shape=="Salvage03")return EBreakCue::Girder;
 return EBreakCue::Spill;
}
void ClearSite(FFireSite& Site)
{
 for(auto& C:Site.FX)if(C.IsValid())C->DestroyComponent();
 if(Site.Glow.IsValid())Site.Glow->Destroy();
}

// Bring the runner's path into the moving body's final reference frame.
// The broad phase only rejects distant pairs. A crush requires a capsule
// sweep against this mesh's actual simple collision, including during runout.
void CheckHeavyContact(AZeroRunner& Runner,UStaticMeshComponent* Body,const FTransform& Before,
                       double Dt,bool Tail,bool& Struck,bool& Bruised13)
{
 if(Struck||Runner.Crushed||Runner.Screen!=EScreen::Run||Dt<=0.)return;
 const FTransform Now=Body->GetComponentTransform();
 const FVector End=Runner.GetActorLocation();
 const FVector Start=Runner.RuinRunnerSet?Runner.LastRuinRunner:End;
 const FVector Travel=Now.GetLocation()-Before.GetLocation();
 const auto& Bounds=Body->Bounds;
 const auto* Capsule=Runner.GetCapsuleComponent();
 const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
 const FVector Relative=Start+Travel;
 const FBox TravelBox5(Relative.ComponentMin(End),Relative.ComponentMax(End));
 const FVector Padding5(Radius,Radius,Half);
 const double Lever5=Bounds.SphereRadius+FVector::Dist(Now.GetLocation(),Bounds.Origin);
 // AngularDistance is in [0,pi]. Reject only if even a full half-turn
 // cannot overlap the existing swept-relative box. No distance-to-eye cull.
 if(!TravelBox5.Intersect(Bounds.GetBox().ExpandBy(Padding5+FVector(UE_DOUBLE_PI*Lever5))))return;
 const double Angle=Before.GetRotation().AngularDistance(Now.GetRotation());
 const double SpinDistance=Angle*Lever5;
 // Normal walking into a sleeping block is not an impact. A falling or
 // fast-rolling section can make contact from overhead or from the side.
 if(-Travel.Z<110.*Dt&&Travel.Size()+SpinDistance<235.*Dt)return;
 if(!TravelBox5.Intersect(Bounds.GetBox().ExpandBy(Padding5+FVector(SpinDistance))))return;

 const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(Half));
 const bool Box38=Body->GetStaticMesh()==Runner.MeshFor(TEXT("Cube"));
 const int Steps=Box38?1:FMath::Clamp(FMath::CeilToInt32(Angle/.095),1,9);
 const FQuat FinalRotation=Now.GetRotation();
 const auto ToCurrent=[&](double T){
  return FinalRotation*FQuat::Slerp(Before.GetRotation(),FinalRotation,T).Inverse();
 };
 FVector A=Now.TransformPositionNoScale(Before.InverseTransformPositionNoScale(Start));
 for(int j=1;j<=Steps;j++){
  const double T=double(j)/Steps;
  const FVector B=Now.GetLocation()+ToCurrent(T).RotateVector(
   FMath::Lerp(Start,End,T)-FMath::Lerp(Before.GetLocation(),Now.GetLocation(),T));
  FHitResult Hit;
  double BoxTime38=0.;
  FVector BoxPoint38=FVector::ZeroVector,BoxNormal38=FVector::ZeroVector;
  // For a true box solve the continuous relative rotation, avoiding the
  // conservative query margin and midpoint-axis approximation of a sweep.
  if(Box38?Dynamics37::FirstBoxContact(Start,End,Before,Now,
       Body->GetStaticMesh()->GetBounds().BoxExtent*Now.GetScale3D().GetAbs(),
       Radius,Half,BoxTime38,BoxPoint38,BoxNormal38):
       Body->SweepComponent(Hit,A,B,ToCurrent(T-.5/Steps),Shape,false)){
   // Keep the existing continuous pawn sweep for gameplay and for
   // oblique contacts. An overhead face still above the guarding body
   // must continue falling. Do not consume its one-shot flag early.
   if(Box38&&!Runner.Finale5.RefineOverhead(Runner,*Body,Before,Now,BoxTime38,
                                            BoxPoint38,BoxNormal38))return;
   // Each body can report only once, including transfer from Chaos to runout.
   Struck=true;
   ++Runner.CrushContacts;
   if(Tail)++Runner.RunoutContacts;
   const double At=Box38?BoxTime38:(double(j-1)+Hit.Time)/Steps;
   // Undo the sweep's change of frame. Track the same point on the mesh
   // over the time step, so rotating edges impart their own velocity.
   if((Runner.Demo||Runner.Test)&&(Runner.Phase==21||Runner.Phase==39)){
    const auto R=FQuat::Slerp(Before.GetRotation(),FinalRotation,At).Inverse();
    const FVector Ax=FMath::Lerp(Start,End,At)-FMath::Lerp(Before.GetLocation(),Now.GetLocation(),At);
    double Gap=1.e6;
    for(int i=0;i<=128;++i){
     const FVector Q=R.RotateVector(Ax+FVector(0,0,(Half-Radius)*(i/64.-1.)));
     const FVector Dims=(Q.GetAbs()-FVector(38.,64.5,24.)).ComponentMax(FVector::ZeroVector);
     Gap=FMath::Min(Gap,Dims.Size()-Radius);
    }
    Runner.Report+=FString::Printf(TEXT("Independent contact check phase %d, box-axis clearance %.3f cm, lateral %.2f cm, relative height %.2f cm\n"),Runner.Phase,Gap,Ax.Size2D(),-Ax.Z);
    if(Gap>.05){++Runner.Failures;Runner.Report+="FAIL Offset sweep exceeds capsule tolerance\n";}
   }
   const FQuat ToImpact=ToCurrent(At).Inverse();
   const FVector Hub=FMath::Lerp(Before.GetLocation(),Now.GetLocation(),At);
   const FVector Centre=FMath::Lerp(Start,End,At);
   FVector Normal=Box38?BoxNormal38:ToImpact.RotateVector(Hit.ImpactNormal).GetSafeNormal();
   if(Normal.IsNearlyZero())Normal=Travel.GetSafeNormal(UE_SMALL_NUMBER,FVector::DownVector);
   FVector Point=Box38?BoxPoint38:Hub+ToImpact.RotateVector(FVector(Hit.ImpactPoint)-Now.GetLocation());
   if(Hit.bStartPenetrating||Point.ContainsNaN()||FVector::DistSquared(Centre,Point)>FMath::Square(Half+10.))
    Point=Centre-Normal*Radius-FVector(0,0,FMath::Sign(Normal.Z)*(Half-Radius));
   const FVector Local=FQuat::Slerp(Before.GetRotation(),FinalRotation,At).UnrotateVector(Point-Hub);
   const FVector Velocity=(Travel+FinalRotation.RotateVector(Local)-Before.GetRotation().RotateVector(Local))/Dt;
   if(Runner.Versus8&&!Weight8::Lethal(*Body,Velocity,Point.Z-Centre.Z)){
    if(Velocity.Size()>150.&&!Bruised13){
     Runner.Hurt8(Point,Velocity.GetClampedToMaxSize(700.),0);
     Runner.Grit12(0,Point,Velocity);
    }
    // R13. A slab that only brushed them can still come down on them the next moment, as it always could on AXIOM.
    // Until now the first touch used it up, and nine of a hundred who stood under a front lived because of that.
    if(!Rigid13::Old()){
     if(Bruised13){--Runner.CrushContacts;if(Tail)--Runner.RunoutContacts;}
     Bruised13=true;Struck=false;
    }
    return;
   }
   Runner.Finale5.Contact(Runner,Body,Before,Now,At);
   Runner.Crush(Point,Velocity,Normal,Body);
   Contact41::Touch(Runner,Body,Before,Now,At,Dt,Point,Velocity,Tail);
   return;
  }
  A=B;
 }
}

// Sweep all convex parts of the detached mesh. Only permanent collision can
// support a resting piece. Other moving pieces cannot hold it in mid-air.
bool FindSupport(const AZeroRunner& Runner,UStaticMeshComponent* Body,const FVector& Start,const FVector& End,
                 const FQuat& Rotation,FHitResult& Contact,const FBox* Local5=nullptr)
{
 FComponentQueryParams Params(NAME_None);
 // The query-only pawn capsule can be returned by a component sweep
 // even with a static mobility filter. It cannot support falling debris.
 // CheckHeavyContact handles pawn contact against the full motion.
 Params.AddIgnoredActor(&Runner);
 Params.MobilityType=EQueryMobilityType::Static;
 if(Local5&&Local5->IsValid){
  // UE5.9 sweeps each simple shape at exactly Rotation, translating
  // Start -> End. The physical implicit already includes the body scale.
  // This union encloses every translated point. Retain the exact query
  // near grade and on ANY candidate, including new static ruin instances.
  const FBox A5=Local5->TransformBy(FTransform(Rotation,Start));
  const FBox Cover5=(A5+A5.ShiftBy(End-Start)).ExpandBy(4.);
  if(Cover5.Min.Z>50.){
   Params.bSkipNarrowPhase=true;
   const bool Possible5=Body->GetWorld()->OverlapAnyTestByChannel(
    Cover5.GetCenter(),FQuat::Identity,ECC_Camera,FCollisionShape::MakeBox(Cover5.GetExtent()),Params);
   if(!Possible5)return false;
   Params.bSkipNarrowPhase=false;
  }
 }
 TArray<FHitResult> Hits;
 if(!Body->GetWorld()->ComponentSweepMultiByChannel(Hits,Body,Start,End,Rotation,ECC_Camera,Params))return false;
 for(const auto& Hit:Hits)if(Hit.bBlockingHit){
  if(Hit.bStartPenetrating&&(End-Start).Dot(Hit.Normal)>0.)continue;
  if(Hit.ImpactNormal.Z<.24&&!Hit.ImpactNormal.IsNearlyZero())continue;
  Contact=Hit;
  return true;
 }
 return false;
}
#include "FragmentContact41.inl"
}

namespace Settle9{bool Released();}

namespace FinaleContact5
{
// Sample the transform just published by Chaos. Without this pass one
// exposure could precede the next PrePhysics contact and show tunnelling.
// The regular sweep still handles player travel and kinematic runout.
void AfterSolver(AZeroRunner& G,float Step)
{
 if(G.Crushed||!G.NativeBody||G.Screen!=EScreen::Run||Step<=0.||G.SafetyProbe)return;
 const FVector P=G.GetActorLocation();
 for(auto& F:G.Masonry)if(F.Large&&!F.Struck&&F.Model.IsValid()){
  auto* C=Cast<UStaticMeshComponent>(F.Model->GetRootComponent());
  if(!C||!C->IsSimulatingPhysics())continue;
  const double Range=C->Bounds.SphereRadius+128.+Step*C->GetPhysicsLinearVelocity().Size();
  if(FVector::DistSquared(P,C->Bounds.Origin)>Range*Range)continue;
  CheckHeavyContact(G,C,F.Previous,Step,false,F.Struck,F.Bruised13);
  F.Previous=C->GetComponentTransform();
  if(G.Crushed)break;
 }
}
}

void AZeroRunner::ImpactSound(FSurfaceHit& Info,FVector P,float Speed,bool Physical,bool GroundFX5)
{
 // The cached speed and the impulse/mass ratio are both cm/s. Convert once
 // to m/s for a soft energy curve, independent of simulation time dilation.
 // Airborne debris may have hit a neighbouring slab before it reached the
 // street. Admit the first confirmed landing separately, never a bounce.
 const bool Stone=Info.Surface==EBreakCue::Slab||Info.Surface==EBreakCue::Spill;
 const bool Confirmed5=GroundFX5&&Stone&&Layers5.Ready();
 if((Info.Heard&&(!Confirmed5||Info.GroundHeard5))||Info.Mass<=0.f||
    !FMath::IsFinite(Speed)||Clock-Info.Birth<.085f)return;
 const bool Glass=Info.Surface==EBreakCue::Pane;
 if(Speed<(Glass?95.f:125.f))return;
 const float Meters=FMath::Min(45.f,Speed*.01f);
 const float Energy=.5f*Info.Mass*Meters*Meters;
 const float Weight=Info.Mass/(Info.Mass+690.f);
 const float Drive=FMath::Sqrt(Energy/(Energy+9200.f));
 const float Strength=Glass?.082f+.056f*Drive:.085f+(.19f+.68f*Weight)*Drive;
 Info.Heard=true;
 if(Physical)RealContacts++;
 if(Confirmed5)Info.GroundHeard5=true;
 BreakCue(Info.Surface,P,Strength,Info.Mass,Info.Mass*Speed,Confirmed5);
 if(Info.Surface==EBreakCue::Slab&&Strength>.58f)
  BreakCue(EBreakCue::Spill,P,.24f*Strength,Info.Mass*.024f);
}
void AZeroRunner::StructureContact(UPrimitiveComponent* Component,AActor* Other,
 UPrimitiveComponent* OtherComponent,FVector NormalImpulse,const FHitResult& Hit)
{
 auto* Info=AudioBodies.Find(Component);
 if(Info)FragmentHit41(*this,Component,OtherComponent,NormalImpulse,Hit);
 if(!Info||Info->Mass<=0.f||Other==this||Screen!=EScreen::Run||
    (Info->Heard&&(!Layers5.Ready()||Info->GroundHeard5)))return;
 const float DeltaSpeed=float(NormalImpulse.Size()/Info->Mass);
 if(const auto* Adjacent=AudioBodies.Find(OtherComponent)){
  // Ignore the initial separation of adjacent sections. For a shared
  // contact only the lighter body reports the knock. The larger body can
  // still deliver its full landing sound when it reaches the street.
  if(Clock-FMath::Max(Info->Birth,Adjacent->Birth)<.18f||Info->Mass>Adjacent->Mass||
     (Info->Mass==Adjacent->Mass&&Component->GetUniqueID()>OtherComponent->GetUniqueID()))return;
 }
 float ContactSpeed=DeltaSpeed;
 if(Hit.ImpactNormal.Z>.52&&OtherComponent&&!OtherComponent->IsSimulatingPhysics())
  ContactSpeed=FMath::Max(ContactSpeed,Info->Speed*float(Hit.ImpactNormal.Z));
 const bool OnStreet=Hit.ImpactNormal.Z>.52&&OtherComponent&&!OtherComponent->IsSimulatingPhysics()&&
  FMath::Abs(Hit.ImpactPoint.Z-PavingZ(Hit.ImpactPoint))<12.;
 ImpactSound(*Info,Hit.ImpactPoint,ContactSpeed,DeltaSpeed>0.f,OnStreet);
}

void AZeroRunner::SetSection(FBlockSection& B,bool Visible)
{
 for(auto& C:B.Sources)if(C.IsValid())C->SetVisibility(Visible);
 for(auto& C:B.Solid)if(C.IsValid())C->SetCollisionEnabled(Visible?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 if(!Visible&&!B.Down&&B.Type!=EBlockType::Cable){
  // Its ledges, awnings and signs no longer carry anything.
  FBox Gone(ForceInit);
  for(const auto& C:B.Solid)if(C.IsValid())Gone+=C->Bounds.GetBox();
  Loosen9(Gone);
 }
 B.Down=!Visible;
 for(const auto& Circuit:Circuits)if(City.IsValidIndex(Circuit.Section)&& &City[Circuit.Section]==&B&&Circuit.ReadyAfter<1.e8f){
  Cue42(Visible?"Sign_On":"Sign_Off",Visible?"power_restore":"power_loss",Circuit.Socket,.42f);
  if(!Visible)Cue42("Sign","sign_break",Circuit.Socket,.49f);
 }
}
void AZeroRunner::RestoreCity()
{
 SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
 ClearGC5();
 Forget9();
 if(Topples10)Topples10->Clear(*this);
 if(Tape10)Tape10->Clear(*this);
 if(Body12)Body12->Clear();
 if(Flight10)Flight10->Reset();
 if(Paint11)Paint11->Clear();
 if(Pall11)Pall11->Clear();
 if(PC)PC->HiddenActors.Reset();
 if(Recall13)Recall13->Holds=false;
 Layers5.Clear();
 for(auto& F:Masonry)if(F.Model.IsValid())F.Model->Destroy();
 for(auto& F:Runout)if(F.Model.IsValid())F.Model->Destroy();
 ClearJets();
 for(auto& F:Fires)ClearSite(F);
 for(auto& A:FlashLights)if(A.IsValid())A->Destroy();
 for(auto& A:Ruins)if(A.IsValid())A->Destroy();
 for(auto& B:City){if(B.Down)SetSection(B,true);B.Delay=-1;}
 Masonry.Reset();Fires.Reset();Ruins.Reset();AudioBodies.Reset();
 if(RuinIndex5)RuinIndex5->Batches.Reset();
 TreadBatches5.Reset();
 Masonry.Reserve(Rigid13::Falls(*this));AudioBodies.Reserve(Rigid13::Falls(*this)+128);Runout.Reserve(MaxRunout);
 Runout.Reset();DustFronts.Reset();FlashLights.Reset();
 SettledBlocks=SettledDetails=0;
 DetachedLarge=RetainedLarge=LargeHandoffs=CrushContacts=RunoutContacts=0;
 LiveClamps37=Handoffs37=SafetyClamps37=Rebounds37=0;HandoffLossJ37=TransferGap37=0.;
 Rebreaks=MovingBreaks=ReactivatedWrecks=SpentLarge=ChipsCleared=SplitChildren=0;
 FurnitureReleased=FurnitureKept=FixtureDetails=AdditionalAssemblies35=0;
 FurniturePoses.Reset();StoredFittings.Reset();
 LastRuinRunner=FVector::ZeroVector;RuinRunnerSet=false;
 Towers=Spans=Fixtures=FloorContacts=0;CityGate=Shake=Rumble=Drop=0;
 Debt37=0.;RainDelay37=WindDelay37=0;ResetLife37();
}
// Reuse one non-simulating instance batch per mesh and finish for the whole round.
// Small debris can take a hit but cannot support the runner or another block.
UInstancedStaticMeshComponent* AZeroRunner::RuinBatch5(UStaticMesh* Asset,UMaterialInterface* Finish,bool Solid,UStaticMeshComponent* Source)
{
 const bool Wreck=Source&&Source->ComponentHasTag(WreckTag);
 const bool Proxy=Source&&Source->ComponentHasTag(TEXT("RoomProxy33"));
 const bool Dressing=Source&&Source->ComponentHasTag(TEXT("FixtureVisual33"));
 const bool Retained=Solid&&Source!=nullptr;
 FRubbleIndex5::FKey Key;
 Key.Mesh=FObjectKey(Asset);
 Key.Flags=uint32(Solid)|(uint32(Retained)<<1)|(uint32(Wreck)<<2);
 static_assert(UE_ARRAY_COUNT(RuinKinds)<=29);
 if(Source)for(int32 J=0;J<int32(UE_ARRAY_COUNT(RuinKinds));++J)
  if(Source->ComponentHasTag(RuinKinds[J]))Key.Flags|=1u<<(3+J);
 Key.Slots.Emplace(Finish);
 for(int32 Slot=1;Slot<Asset->GetStaticMaterials().Num();++Slot)
  Key.Slots.Emplace(Source?Source->GetMaterial(Slot):Finish);
 if(!RuinIndex5)RuinIndex5=MakeShared<FRubbleIndex5>();
 auto* Existing=RuinIndex5->Batches.Find(Key);
 UInstancedStaticMeshComponent* Batch=Existing?Existing->Get():nullptr;
 if(!Batch){
  auto* A=GetWorld()->SpawnActor<AActor>();
  Batch=NewObject<UInstancedStaticMeshComponent>(A);A->SetRootComponent(Batch);
  Batch->SetMobility(EComponentMobility::Static);
  Batch->SetCanEverAffectNavigation(false);
  Batch->SetStaticMesh(Asset);
  for(int Slot=0;Slot<Batch->GetNumMaterials();Slot++)Batch->SetMaterial(Slot,Source?Source->GetMaterial(Slot):Finish);
  Batch->SetCollisionProfileName(Solid?"BlockAll":"NoCollision");
  if(!Solid){
   Batch->SetCollisionObjectType(ECC_WorldDynamic);
   Batch->SetCollisionResponseToAllChannels(ECR_Ignore);
   if(!Dressing)Batch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  }
  if(!Dressing)SetWreckChannels43(Batch,Solid);
  Batch->SetGenerateOverlapEvents(false);
  Batch->ComponentTags.Add(RubbleTag);
  Batch->SetPhysMaterialOverride(Material42(2));
  if(Source)for(const FName& Tag:RuinKinds)if(Source->ComponentHasTag(Tag))Batch->ComponentTags.Add(Tag);
  if(Wreck)Batch->ComponentTags.Add(WreckTag);
  if(Retained)Batch->ComponentTags.Add(PersistentTag);
  Batch->SetCastShadow(Solid);
  if(Proxy){Batch->SetVisibility(false);Batch->SetCastShadow(false);}
  if(!Solid&&!Dressing)Batch->SetCullDistances(7200,9400);
  // A custom float travels with the exact ISM index through removals.
  if(Retained)Batch->SetNumCustomDataFloats(1);
  Batch->RegisterComponent();Ruins.Add(A);
  RuinIndex5->Batches.Add(MoveTemp(Key),Batch);
  if(Asset->GetName().StartsWith("Cell37"))TreadBatches5.Add(Batch);
 }
 return Batch;
}

void AZeroRunner::StampRubble(UStaticMesh* Asset,UMaterialInterface* Finish,const FTransform& Transform,bool Solid,UStaticMeshComponent* Source,float TailMass5)
{
 const bool Dressing=Source&&Source->ComponentHasTag(TEXT("FixtureVisual33"));
 // Keep the root hull as the sole blocker, never its many visual fittings.
 Solid=!Dressing&&(Solid||(Source?Structural43(Source):SlabSize43(Asset->GetBounds().BoxExtent*2.*Transform.GetScale3D().GetAbs())));
 // Solo ends on a view of the body. A late piece that would lie across the lens is only counted.
 if(!Versus8&&Crushed&&Flight10&&Flight10->Bars(Asset,Transform)){if(Solid)SettledBlocks++;else SettledDetails++;return;}
 FTransform Laid=Transform;
 if(Body12&&!Body12->Lay(Asset->GetBounds(),Laid,Source)){if(Solid)SettledBlocks++;else SettledDetails++;return;}
 const bool Retained=Solid&&Source!=nullptr;
 auto* Batch=RuinBatch5(Asset,Finish,Solid,Source);
 const int Instance=Batch->AddInstance(Laid,true);
 check(Instance!=INDEX_NONE);
 if(Versus8&&Tape10)Tape10->Rest(Batch,Laid);
 if(Retained&&Instance!=INDEX_NONE){
  float Kg=0.f;
  if(Source->IsSimulatingPhysics())Kg=Source->GetMass();
  else if(TailMass5>=0.f)Kg=TailMass5;
  else if(const auto* Tail=Runout.FindByPredicate([Source](const FRunout& F){return F.Model.Get()==Source->GetOwner();}))
   Kg=Tail->Acoustics.Mass;
  Batch->SetCustomDataValue(Instance,0,Kg,false);
  ++RetainedLarge;
 }
 if(Solid)SettledBlocks++;else SettledDetails++;
}
// Ignore moving bodies and supports which can themselves be removed later.
double AZeroRunner::RubbleSupport(FVector Point) const
{
 FHitResult Hit;
 const FVector End(Point.X,Point.Y,-36);
 Point.Z=FMath::Clamp(Point.Z,18.,2200.);
 if(GetWorld()->LineTraceSingleByObjectType(Hit,Point,End,FCollisionObjectQueryParams(ECC_WorldStatic))&&!Hit.bStartPenetrating){
  if((Hit.GetActor()==Block&&!Owners.Contains(Hit.GetComponent()))||
     (Hit.GetComponent()&&Hit.GetComponent()->ComponentHasTag(RubbleTag)))return Hit.ImpactPoint.Z;
 }
 return 0.;
}
// Extra fragments around the original tower footing. These never replace
// a detached moving part and are independently solid where appropriate.
void AZeroRunner::FractureAtRest(FVector Center,double Yaw,double Radius)
{
 FRandomStream Noise(HashCombineFast(GetTypeHash(Center),GetTypeHash(Seed)));
 const int Count=Radius>167.?4:2;
 for(int k=0;k<Count;k++){
  const bool Plate=k<2;
  const auto Axis=FRotator(0,Yaw+k*137.,0).Vector();
  auto P=Center+Axis*(Radius*Noise.FRandRange(.23f,.84f));
  auto* Asset=MeshFor("Cell37"+FString::FromInt(Noise.RandRange(0,8)));
  const double Length=FMath::Clamp(Radius*(Plate?.90:.40),46.,191.);
  const double Depth=Length*Noise.FRandRange(.54f,.88f);
  const double Height=Plate?Noise.FRandRange(25.f,66.f):Noise.FRandRange(6.f,17.f);
  const FVector Size(Length,Depth,Height);
  const FRotator Rotation(Noise.FRandRange(-4.f,4.f),Yaw+Noise.FRandRange(-83.f,83.f),Noise.FRandRange(-9.f,9.f));
  P.Z=RubbleSupport(FVector(P.X,P.Y,225));
  FTransform T(Rotation,P,Size/(2*Asset->GetBounds().BoxExtent).ComponentMax(FVector(1)));
  const auto Bounds=Asset->GetBounds().TransformBy(T);
  T.AddToTranslation(FVector(0,0,P.Z-Bounds.Origin.Z+Bounds.BoxExtent.Z*.78));
  StampRubble(Asset,Mat(k==3?"Rust":k==1?"Pier":"Masonry"),T,Plate);
 }
}
void AZeroRunner::SettlePiece(AActor* Piece,bool Large,bool AtRest,float TailMass5)
{
 auto* C=CastChecked<UStaticMeshComponent>(Piece->GetRootComponent());
 if(Contact41::Record(*this)){
  FFragmentTrace41 Terminal(*this);
  Terminal.Observe(C,Large,AtRest?TEXT("solver_rest"):TEXT("frozen_transfer"),
   AtRest?C->GetPhysicsLinearVelocity():FVector::ZeroVector,
   AtRest?C->GetPhysicsAngularVelocityInRadians():FVector::ZeroVector);
 }
 if(AudioBodies.Remove(C))C->OnComponentHit.RemoveDynamic(this,&AZeroRunner::StructureContact);
 // Copy the actual transform and all material slots before retiring the
 // dynamic actor. No lane exceptions, flattening or substitute shards.
 for(int j=Settling42.Num()-1;j>=0;--j){
  auto& Group42=Settling42[j];
  float Mass42=0;
  if(!Group42.Pieces.RemoveAndCopyValue(Piece,Mass42))continue;
  Group42.Rest+=Mass42;
  if(!Group42.Hold10&&Group42.Total>0&&Group42.Rest>=Group42.Total*.8){
   Cue42("Dust_Settles","mass_at_rest",Group42.P,.7f);
   Settling42.RemoveAtSwap(j,1,EAllowShrinking::No);
  }
 }
 if(Crushed)CaptureImpactRest(C);
 KeepFittings(C);
 StampRubble(C->GetStaticMesh(),C->GetMaterial(0),C->GetComponentTransform(),Large,C,TailMass5);
 // A transferred slab stops at its first contact, even a corner on a cornice.
 if(!AtRest&&(Large||Structural43(C)))
  Frozen9(RuinBatch5(C->GetStaticMesh(),C->GetMaterial(0),true,C),C->GetComponentTransform(),FVector(0.,0.,-60.));
 if(!AtRest&&C->ComponentHasTag(WreckTag))FX(1,C->Bounds.Origin,.6f);
 Piece->Destroy();
}
void AZeroRunner::HandOff(AActor* Piece,bool Large,const FFalling* KnownFall5)
{
 if(!IsValid(Piece))return;
 auto* C=CastChecked<UStaticMeshComponent>(Piece->GetRootComponent());
 Large|=Structural43(C);
 const auto V=C->GetPhysicsLinearVelocity();
 const auto W=C->GetPhysicsAngularVelocityInRadians();
 const bool Rest=V.SizeSquared()<FMath::Square(33.)&&W.SizeSquared()<.12;
 // A near-stationary body may be at its apex. Verify the real hull even
 // for light objects before recording this as their permanent pose.
 const FVector P=Piece->GetActorLocation();
 FHitResult Ground;
 if(Rest&&FindSupport(*this,C,P+FVector(0,0,1),P-FVector(0,0,Large?5.:2.),Piece->GetActorQuat(),Ground)){
  SettlePiece(Piece,Large,true);return;
 }
 if(!Large&&Runout.Num()>=MaxRunout){
  // Under pressure resolve just this light object's remaining descent
  // against the first solid below it. Never pin it at the eviction height.
  const double DropToGrade=FMath::Max(0.,C->Bounds.Origin.Z-C->Bounds.BoxExtent.Z);
  const FVector End=P-FVector(0,0,DropToGrade);
  const bool Supported=DropToGrade>0.&&FindSupport(*this,C,P,End,Piece->GetActorQuat(),Ground);
  Piece->SetActorLocation(Supported?FMath::Lerp(P,End,double(Ground.Time)):End,false,nullptr,ETeleportType::TeleportPhysics);
  SettlePiece(Piece,false,false);return;
 }
 const double SolverMass37=FMath::Max(0.f,C->GetMass());
 auto& Tail=Runout.AddDefaulted_GetRef();
 Tail.LocalCenter38=C->GetComponentTransform().InverseTransformPositionNoScale(C->GetCenterOfMass());
 if(Tail.LocalCenter38.ContainsNaN())Tail.LocalCenter38=FVector::ZeroVector;
 if(AudioBodies.RemoveAndCopyValue(C,Tail.Acoustics))
  C->OnComponentHit.RemoveDynamic(this,&AZeroRunner::StructureContact);
 if(Large){
  ++LargeHandoffs;
  if(KnownFall5){Tail.Struck=KnownFall5->Struck;Tail.Bruised13=KnownFall5->Bruised13;}
  else for(const auto& F:Masonry)if(F.Model.Get()==Piece){Tail.Struck=F.Struck;Tail.Bruised13=F.Bruised13;break;}
 }
 C->SetNotifyRigidBodyCollision(false);
 C->SetSimulatePhysics(false);
 C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 SetWreckChannels43(C,Large,true);
 // Geometry is fixed for this transfer. A subsequent fracture retires
 // the tail. If no finite physical bound is available, keep full sweeps.
 if(Large){
  if(auto* BI5=C->GetBodyInstance();BI5&&BI5->IsValidBodyInstance()){
   const FBox Hull5=BI5->GetBodyBoundsLocal();
   if(Hull5.IsValid&&!Hull5.Min.ContainsNaN()&&!Hull5.Max.ContainsNaN()&&Hull5.GetExtent().GetMin()>0.)
    Tail.LocalSupport5=Hull5;
  }
 }
 Tail.Model=Piece;Tail.Large=Large;
 Tail.Velocity=Dynamics37::Safe(V,6200.);
 Tail.Spin=Dynamics37::Safe(W,24.);
 ++Handoffs37;
 if(!V.Equals(Tail.Velocity,.001)||!W.Equals(Tail.Spin,.001))++SafetyClamps37;
 if(FMath::IsFinite(V.SizeSquared())){
  TransferGap37=FMath::Max(TransferGap37,(Tail.Velocity-V).Size());
  HandoffLossJ37+=.00005*SolverMass37*FMath::Max(0.,V.SizeSquared()-Tail.Velocity.SizeSquared());
 }
}
// R12. The simple runout knows only the street. A body on it needs the real thing.
bool AZeroRunner::Revive12(AActor* Piece)
{
 const int32 Slot=Runout.IndexOfByPredicate([&](const FRunout& F){return F.Model.Get()==Piece;});
 if(Slot==INDEX_NONE||!IsValid(Piece))return false;
 const FRunout Was=Runout[Slot];
 Runout.RemoveAtSwap(Slot,1,EAllowShrinking::No);
 LimitFalls5(1);
 auto* C=CastChecked<UStaticMeshComponent>(Piece->GetRootComponent());
 C->SetCollisionProfileName(TEXT("PhysicsActor"));
 C->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 SetWreckChannels43(C,Was.Large);
 C->SetSimulatePhysics(true);
 C->SetPhysicsLinearVelocity(Was.Velocity);
 C->SetPhysicsAngularVelocityInRadians(Was.Spin);
 auto& F=Masonry.AddDefaulted_GetRef();
 F.Model=Piece;F.Large=Was.Large;F.Struck=Was.Struck;F.Bruised13=Was.Bruised13;F.Hit=true;
 F.Start=C->GetComponentLocation();F.Previous=C->GetComponentTransform();
 AudioBodies.Add(C,Was.Acoustics);
 C->SetNotifyRigidBodyCollision(true);
 C->OnComponentHit.AddUniqueDynamic(this,&AZeroRunner::StructureContact);
 return true;
}
void AZeroRunner::QueueSection(int I,float Delay)
{
 if(!City.IsValidIndex(I))return;
 auto& B=City[I];
 if(B.Down||B.Delay>=0)return;
 if(Recall13&&Recall13->Spares(*this,I))return;
 B.Delay=Delay;
 B.Cause8=Acting8;
 if(Echo11)Echo11->Fell(*this,I,Acting8);
 if(Recall13)Recall13->Fell(*this,I);
 if(!Topples10)Topples10=MakeShared<FTopples10>();
 Topples10->Queue(*this,I,Delay);
#if UE_BUILD_DEVELOPMENT
 if(Capture&&Versus8&&(B.Type==EBlockType::Tower||B.Type==EBlockType::Span))Front8(I,TEXT("hit"));
#endif
 if(B.Type==EBlockType::Tower||B.Type==EBlockType::Span){
  FVector Q=B.P+B.R.RotateVector({0,-106,B.Type==EBlockType::Tower?425.:0.});
  if(B.Type==EBlockType::Tower)BreakCue(EBreakCue::Torsion,Q,.76f);
  if(!Topples10->Find(I)&&FVector::DistSquared(Eye,Q)<FMath::Square(4600.)){FX(3,Q,1.55f);Flash(Q,false);}
 }
}
double AZeroRunner::PavingZ(FVector P) const
{
 double Z=0;
 for(const FBox& Tile:Paving)if(Tile.IsInsideOrOnXY(P))Z=FMath::Max(Z,Tile.Max.Z);
 return Z;
}

void AZeroRunner::Burn(FVector P,bool Spill)
{
 while(Fires.Num()>=SiteBudget(Quality)){ClearSite(Fires[0]);Fires.RemoveAt(0);}
 // Keep the site's six random draws constant across presets.
 FVector2D Scatter[3];
 for(auto& V:Scatter){V.X=CityRand.FRandRange(-100,100);V.Y=CityRand.FRandRange(-65,65);}
 P.Z=PavingZ(P);
 // A hot spot can start on the narrow kerb. Move the spill onto the
 // adjoining pavement, keeping its edge in contact with the hit location.
 // Avoid picking a moving wreck or slab as the emitter's support.
 if(P.Z>10.5&&FMath::Abs(P.Y)<590.){
  P.Y=FMath::Sign(P.Y)*634.;
  P.Z=PavingZ(P);
 }
 auto& F=Fires.AddDefaulted_GetRef();F.P=P;
 auto* A=GetWorld()->SpawnActor<AActor>(P,FRotator::ZeroRotator);
 auto* L=NewObject<UPointLightComponent>(A);A->SetRootComponent(L);
 L->SetWorldLocation(P+FVector(0,0,Spill?46.:64.));L->SetLightColor({1,.234f,.047f});
 L->SetSourceRadius(22);L->SetIntensity(10800*FirePower(Quality));L->SetAttenuationRadius(Quality<2?645:890);L->SetCastShadows(false);
 L->SetVolumetricScatteringIntensity(Quality<2?0.f:.67f);L->RegisterComponent();F.Glow=A;
 auto AddLayer=[&](bool Bed,FVector Location,float Width,float Height,float BurnSeed){
  auto* Source=Mat(Bed?"EmberBed34":"Flame37");
  if(!Source)return;
  auto* Quad=NewObject<UStaticMeshComponent>(A);
  Quad->SetupAttachment(L); Quad->SetMobility(EComponentMobility::Movable);
  Quad->SetCollisionProfileName("NoCollision");Quad->SetGenerateOverlapEvents(false);
  Quad->SetCanEverAffectNavigation(false); Quad->SetCastShadow(false);
  Quad->SetStaticMesh(MeshFor(Bed?"Plane":"Cube"));
  Quad->SetTranslucentSortPriority(Bed?-1:0);
  auto* Shader=UMaterialInstanceDynamic::Create(Source,Quad);
  Quad->SetMaterial(0,Shader);
  Location.Z=PavingZ(Location);
  Shader->SetVectorParameterValue("Origin34",FLinearColor(Location.X,Location.Y,Location.Z,1));
  Quad->SetWorldScale3D(Bed?FVector(Width*.01,Height*.01,1.):FVector(Width,Width,Height)*.01);
  Quad->SetWorldLocation(Location+FVector(0,0,Bed?.72:Height*.5));
  Quad->RegisterComponent();
  F.Layers.Add(FFlameLayer{Quad,Shader,Location,Width,Height,BurnSeed});
  Shader->SetVectorParameterValue("Frame34",Bed?FLinearColor(2.f/Width,2.f/Height,0,1):FLinearColor(Width,Width,Height,1));
 };
 // Give nearby sites distinct silhouettes without changing the random
 // stream used by the rest of the collapse or lifting the layer origin.
 const float Profile40=float(FMath::Sin(.031*P.X+.053*P.Y+.61*Scatter[0].Y));
 const float Scale=(Spill?.84f:1.f)*(1.f+.115f*Profile40);
 const float BurnSeed=FMath::Abs(Scatter[0].X*.15f)+1.f;
 // Stretch along the lane. Constrain the wet skirt to the raised paving
 // footprint, even when the centre is close to its edge.
 float BedDepth=Scale*(Spill?153.f:169.f);
 if(P.Z>0.){
  for(const FBox& Tile:Paving)if(Tile.IsInsideOrOnXY(P)&&Tile.Max.Z==P.Z){
   BedDepth=FMath::Min(BedDepth,float(FMath::Max(24.,2.*FMath::Min(P.Y-Tile.Min.Y,Tile.Max.Y-P.Y))));
   break;
  }
 }
 AddLayer(true,P,Scale*(Spill?245.f:212.f),BedDepth,BurnSeed);
 const bool Solo37=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroAlternate37"));
 F.Layered5=Layers5.Fire(*this,F,Scale,Spill);
 bool HasFlicker37=false;
 // Two nearby sites may carry the Niagara tongues as well as the wind volume.
 int Extras37=0;
 for(auto& Existing:Fires)for(auto& Effect:Existing.FX)if(auto* Niagara=Cast<UNiagaraComponent>(Effect.Get()))
  if(Systems.IsValidIndex(7)&&Niagara->GetAsset()==Systems[7])++Extras37;
 if(!F.Layered5&&(Solo37||(Quality>=2&&Extras37<2))&&Systems.IsValidIndex(7)&&Systems[7]){
  if(auto* FirePreview=UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),Systems[7],P,FRotator::ZeroRotator,
   FVector(Scale*(Solo37?1.08:1.43),Scale*(Solo37?1.08:1.49),Scale*(Solo37?1.08:2.21)),false,true,ENCPoolMethod::None,false)){
   F.FX.Add(FirePreview);HasFlicker37=true;F.StartScale38=FirePreview->GetComponentScale();
  }
 }
 if(!Solo37){
  // Separate the two sources inside the bed. Reuse the site's original
  // random draws and keep the volume on the same paving as the embers.
  FVector Root=P+FVector(.28*Scatter[1].X,.14*Scatter[1].Y,0.);
  if(PavingZ(Root)!=P.Z)Root=P;
  AddLayer(false,Root,Scale*(HasFlicker37?184:209),(Spill?301.f:338.f)*(1.f-.217f*Profile40),BurnSeed+2.34f*Profile40);
 }
 F.Sparks=MakeStreaks(A,true);
 AnimateFire(F);
 if(Systems.IsValidIndex(8)&&Systems[8]){
  auto* Smoke=UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),Systems[8],P+FVector(0,0,Scale*42.),FRotator::ZeroRotator,
    FVector(Scale*(F.Layered5?.47:Quality<2?1.05:1.38)),false,true,ENCPoolMethod::None,false);
  if(Smoke)F.FX.Add(Smoke);
 }
}

void AZeroRunner::AnimateFire(FFireSite& Site)
{
 const float T=Site.Age;
 if(Site.Sparks.IsValid())FlowParticles(Site.Sparks.Get(),Site.P,T,Site.P.X*.01,true);
 for(int j=0;j<Site.Layers.Num();++j){
  const auto& Layer=Site.Layers[j];
  auto* Quad=Layer.Quad.Get();
  auto* Shader=Layer.Shader.Get();
  if(!Quad||!Shader)continue;
  const float Strength34=FMath::Clamp((j==0?13.6f-T:10.1f-T-j*.34f)*.45f,0.f,1.f)*
                   FMath::Clamp(.24f+(T-.027f*j)*5.8f,0.f,1.f);
  const bool Visible=Strength34>0&&(Quality>=2||j<3);
  if(Quad->IsVisible()!=Visible)Quad->SetVisibility(Visible);
  if(!Visible)continue;
  const float Pulse36=FirePulse36(T,Layer.Phase);
  const float Roil5=j&&Site.Layered5?.31f:j&&Site.FX.Num()>1?.96f:1.f;
  Shader->SetVectorParameterValue("Phase34",FLinearColor(T,Layer.Phase,Strength34*(.29f+.71f*Pulse36)*Roil5,Wind37.X*.005f));
  if(j){
   const double Shear=.88+.16*sin(3.17*T+Layer.Phase)+.09*cos(7.09*T+Layer.Phase*.63);
   const FVector Draft=Wind37*(.005*Shear*(1.26+.38*sin(Layer.Phase*1.52)));
   Shader->SetVectorParameterValue("Draft37",FLinearColor(Draft.X,Draft.Y,0,1));
  }
  if(j==0){
   const float Spread=.47f+.53f*FMath::SmoothStep(0.f,1.18f,T)-.14f*FMath::SmoothStep(9.8f,13.6f,T);
   Shader->SetVectorParameterValue("Frame34",FLinearColor(2.f/(Layer.Width*Spread),2.f/(Layer.Height*Spread),0,1));
  }
  if(j){
   if((Test||Demo||Capture)&&T<=.13f){
    const double Bottom=Quad->Bounds.Origin.Z-Quad->Bounds.BoxExtent.Z;
    MaxFireGap=FMath::Max(MaxFireGap,Bottom-PavingZ(Quad->GetComponentLocation()));
    ++GroundedLayers;
   }
  }
 }
}
void AZeroRunner::LimitFalls5(int32 Incoming)
{
 // A nested collection may wake every sibling at once. Reserve the complete
 // leaf count even while most children remain clustered or asleep.
 const int32 MaxFalls=Rigid13::Falls(*this);
 while(Masonry.Num() && Masonry.Num()+ReservedLeaves5+Incoming>MaxFalls){
  int Idx=0;double Best=-1.;
  for(int j=0;j<Masonry.Num();j++){
   const auto& F=Masonry[j];
   if(!F.Model.IsValid()){Idx=j;break;}
   auto* Shape12=Cast<UStaticMeshComponent>(F.Model->GetRootComponent());
   if(Finale5.Holds(Shape12))continue;
   double Priority=F.Age+F.Still*4.+(F.Hit?2.:0.)+(F.Large?0.:.5);
   if(Body12&&Shape12&&Body12->Holds(*Shape12,F.Age,0.f))Priority*=.01;
   if(Priority>Best){Best=Priority;Idx=j;}
  }
  HandOff(Masonry[Idx].Model.Get(),Masonry[Idx].Large,&Masonry[Idx]);
  Masonry.RemoveAtSwap(Idx,1,EAllowShrinking::No);
 }
}
void AZeroRunner::Debris(FString Shape,FString Finish,FVector P,FVector Size,FRotator Spin,FVector V,bool Big)
{
 LimitFalls5(1);
 if(Topples10&&Topples10->Tossing)Topples10->Tossing->Apply(P,Spin,V);
 // Only the solver sees the original box. The skin and fittings below use
 // the same handoff and owner-specific removal path as the furnished rooms.
 const bool Spall=Shape=="Spandrel36",Girder=Shape=="Truss36",Mast=Shape=="Post36";
 const bool Riven=Shape=="Split36";
 const bool Sign=Shape=="Lightbox43";
 const bool Dressed=Spall||Girder||Mast||Riven||Sign;
 // Carry the same authored exterior through rigid debris, sleep and
 // collection breakup. Preserve multi-slot authored street assemblies.
 if(Finish=="Glass45"||(Shape=="Flake33"&&Finish=="Glass"))Finish="GC5_Glass_Surface";
 else if(Finish=="Grain45"||Shape.StartsWith("Grain45_"))Finish="GC5_Wood_Surface";
 else if(Finish=="Steel45"||Shape.StartsWith("Tear45_"))Finish="GC5_Metal_Surface";
 else if(Finish=="Panel5")Finish="GC5_Panel_Surface";
 else if(Finish=="Concrete45")Finish="GC5_Concrete_Surface";
 // A native StaticMeshActor normally registers an empty component first.
 // Initialize it once, at final scale with the authored mesh and material,
 // before registration. Physics settings and velocities below remain live.
 const FString BodyShape5=Dressed?FString("Cube"):Shape;
 auto* Asset5=MeshFor(BodyShape5);
 const FVector BodyScale5=Size/(2*Asset5->GetBounds().BoxExtent).ComponentMax(FVector(1));
 Big|=SlabSize43(Size);
 // Only the two families of concrete deck cells. Cell379, Cell3710
 // and Cell3711 are steel beams. Do not perturb their silhouette.
 const bool Edge6=Big&&Size.GetMax()>=245.&&Finish=="Kit"&&Shape.Len()==7&&
   Shape[6]>=TEXT('0')&&((Shape.StartsWith(TEXT("Cell37"))&&Shape[6]<=TEXT('8'))||
                         (Shape.StartsWith(TEXT("Cell38"))&&Shape[6]<=TEXT('5')));
 FActorSpawnParameters Spawn5;
 Spawn5.CustomPreSpawnInitialization=[this,&BodyShape5,&Finish,Big,Edge6](AActor* Actor5){
  auto* Root5=CastChecked<AStaticMeshActor>(Actor5)->GetStaticMeshComponent();
  Root5->SetMobility(EComponentMobility::Movable);
  Root5->SetCanEverAffectNavigation(false);
  Root5->SetGenerateOverlapEvents(false);
  Paint(Root5,BodyShape5,Finish);
  if(Edge6){
   const auto& Slots6=Root5->GetStaticMesh()->GetStaticMaterials();
   for(int32 Slot6=0;Slot6<Slots6.Num();++Slot6){
    const FString Key6=TEXT("Spall6_")+Slots6[Slot6].MaterialSlotName.ToString();
    if(const auto* Skin6=Finishes.Find(Key6))Root5->SetMaterial(Slot6,Skin6->Get());
   }
  }
  Root5->SetCollisionProfileName(TEXT("PhysicsActor"));
  if(Big)Root5->ComponentTags.AddUnique(PersistentTag);
  Root5->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
  SetWreckChannels43(Root5,Big);
 };
 auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),FTransform(Spin,P,BodyScale5),Spawn5);
 auto* C=A->GetStaticMeshComponent();
 C->SetNotifyRigidBodyCollision(true);
 C->OnComponentHit.AddDynamic(this,&AZeroRunner::StructureContact);
 if(Big&&Size.GetMin()<64.)C->SetUseCCD(true);
 C->SetLinearDamping(Big?.115f:.16f);C->SetAngularDamping(Big?1.12f:.69f);C->SetSimulatePhysics(true);
 if(!Rigid13::Old())if(auto* Own13=C->GetBodyInstance())Own13->SetMaxDepenetrationVelocity(260.f); // Eased apart, never shot apart.
 C->SetPhysicsLinearVelocity(V);
 C->SetPhysicsAngularVelocityInDegrees(CityRand.VRand()*(Big?65.:195.));
 auto& Info=AudioBodies.Add(C);
 Info.Surface=DebrisSurface(Shape,Finish);
 Info.Mass=C->GetMass();
 if(Collect42&&Big){
  auto* Group42=Collect10?Settling42.FindByPredicate([this](const FSettling42& S){return S.Id10==Collect10;}):&Settling42.Last();
  if(Group42){Group42->Total+=Info.Mass;Group42->Pieces.Add(A,Info.Mass);}
 }
 Info.Speed=FMath::Max(0.f,float(-V.Z));
 Info.Birth=Clock;
 if(Dressed){
  C->ComponentTags.Add("RoomProxy33");
  C->ComponentTags.Add("StreetAssembly35");
  C->SetVisibility(false,false);
  C->SetCastShadow(false);
  TMap<FString,UInstancedStaticMeshComponent*> Groups;
  auto Skin=[&](FString Asset,FString Face,FVector Centre,FVector Extent,FRotator Rot=FRotator::ZeroRotator){
   auto*& Group=Groups.FindOrAdd(Asset+Face);
   if(!Group){
    Group=NewObject<UInstancedStaticMeshComponent>(A);
    Group->SetupAttachment(C);
    Group->SetMobility(EComponentMobility::Movable);
    Group->SetAbsolute(false,false,true);
    Group->SetCollisionProfileName(TEXT("NoCollision"));
    Group->SetGenerateOverlapEvents(false);
    Group->SetCanEverAffectNavigation(false);
    Group->SetCastShadow(false);
    Group->ComponentTags.Add("FixtureVisual33");
    Paint(Group,Asset,Face);
   }
   const auto B=Group->GetStaticMesh()->GetBounds();
   const auto S=Extent/(2.*B.BoxExtent).ComponentMax(FVector(1.));
   Group->AddInstance(FTransform(Rot,Centre-Rot.RotateVector(B.Origin*S),S));
  };
  if(Sign){
   C->ComponentTags.Add("Lightbox43");
   C->ComponentTags.Add("Girder33");
   Info.Surface=EBreakCue::Girder;
   Skin("Cube","Ink",FVector::ZeroVector,Size);
   for(double Side:{-1.,1.}){
    const FQuat Face=FRotationMatrix::MakeFromXZ({0,Side,0},{Side,0,0}).ToQuat();
    Skin("Plane",Finish,{Side*13,0,0},{70,274,1},(Face*FQuat(FVector::UpVector,PI)).Rotator());
    Skin("Cylinder","Rust",{Side*10,-41,0},{5,5,292});
   }
  }else if(Spall&&Finish=="Cast32"){
   // A ragged core and uneven remnants of the cast facing share the
   // original spandrel body. The same chips follow it through retirement.
   FRandomStream Grain(HashCombineFast(GetTypeHash(P),GetTypeHash(Seed)));
   const int Profile=Grain.RandRange(0,2);
   Skin("Shard"+FString::FromInt(Profile),Finish,{0,0,0},{278,82,30},FRotator(0,0,90));
   for(int E:{-1,1}){
    Skin("Cylinder","Rust",{0,0,E*21.},{4,4,281},FRotator(87+E*2,0,0));
    for(int k=0;k<3;++k){
     const double X=E*(22.+38.*k+Grain.FRandRange(-7.f,7.f));
     const double Z=Grain.FRandRange(-19.f,19.f);
     const double Width=Grain.FRandRange(28.f,49.f);
     Skin("Chip2","Masonry",{X,-8.,Z},{Width,16.,Grain.FRandRange(19.f,32.f)},
          FRotator(Grain.FRandRange(-16.f,16.f),0,0));
    }
   }
  }else if(Spall){
   Skin("Flake33",Finish,{0,0,0},{286,86,26},FRotator(0,0,90));
   for(int E:{-1,1})Skin("Flake33","Rust",{E*6.,0,E*36.},{261,31,10});
  }else if(Girder){
   Skin("Flake33","Rust",{0,0,0},{151,39,12},FRotator(0,90,90));
   for(int E:{-1,1}){
    Skin("Flake33","Frame32",{0,0,E*18.},{67,152,8});
    for(int K:{-1,1})Skin("Cylinder","Rust",{K*19.,E*47.,E*17.},{9,9,11});
   }
  }else if(Mast){
   Skin("Cylinder",Finish,{0,0,0},{19,19,132});
   for(int E:{-1,1}){
    Skin("Cylinder","Rust",{0,0,E*61.},{23,23,8});
    Skin("Flake33","Rust",{5.*E,0,67.*E},{14,12,4},FRotator(59*E,0,0));
   }
  }else{
   int Long=0,Mid=1,Short=2;
   if(Size[Long]<Size[Mid])::Swap(Long,Mid);
   if(Size[Mid]<Size[Short])::Swap(Mid,Short);
   if(Size[Long]<Size[Mid])::Swap(Long,Mid);
   FVector X=FVector::ZeroVector,Y=X;
   X[Long]=1.;Y[Mid]=1.;
   const bool Wood=Finish=="Canvas03"||Finish=="Patina03";
   const FQuat Face=FRotationMatrix::MakeFromXY(X,Y).ToQuat();
   const uint32 Variant=HashCombineFast(GetTypeHash(P),GetTypeHash(Seed));
   // Rotate the tear within the sheet. The long grain of a broken board
   // uses one of three splinter profiles instead of the metal skin.
   const FQuat Flip(FVector::UpVector,Variant&1?PI:0.);
   Skin(Wood?"Shard"+FString::FromInt(Variant%3):FString("Flake33"),Finish,{0,0,0},
        {Size[Long],Size[Mid],Size[Short]},(Face*Flip).Rotator());
  }
  for(auto& Pair:Groups)Pair.Value->RegisterComponent();
 }
 FFalling F;F.Model=A;F.Start=P;F.Large=Big;F.Previous=C->GetComponentTransform();Masonry.Add(F);
 if(Big)++DetachedLarge;
 PeakFalls=FMath::Max(PeakFalls,Masonry.Num()+ReservedLeaves5);
}
int32 AZeroRunner::Courses10(int32 Index) const {return FMath::Clamp(int(City[Index].H/499.),5,9);}
// R13. One course of the house, broken by the dice: two to five piers of unequal width, some of them cracked across,
// and a floor that comes apart into one to four plates. Nobody is born inside a neighbour.
void AZeroRunner::Course13(int32 Index,int32 j,int32 Courses,FRandomStream& Fracture,FRandomStream& Topology)
{
 const FBlockSection& B=City[Index];
 const auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector({X,Y,Z});};
 const auto Any=[&](double A,double Z){return double(Fracture.FRandRange(float(A),float(Z)));};
 const auto Shape13=[&](float Kit,float Torn){
  const float Roll=Topology.FRand();
  return Roll<Kit?"Cell37"+FString::FromInt(Topology.RandRange(0,8)):Roll<Torn?"Cell38"+FString::FromInt(Topology.RandRange(0,5)):"Rift"+FString::FromInt(Topology.RandRange(0,2));
 };
 const double Story=B.H/Courses,Z=(j+.5)*Story;
 static constexpr int32 MostPiers[]={2,3,4,5},MostPlates[]={1,2,3,4};
 const int32 Q=FMath::Clamp(int32(Quality),0,3);
 // The front.
 const int32 Piers=Fracture.RandRange(2,MostPiers[Q]);
 TArray<double,TInlineAllocator<6>> Share;
 double Sum=0.;
 for(int32 K=0;K<Piers;++K){Share.Add(Any(.55,1.55));Sum+=Share.Last();}
 double X=-451.;
 for(int32 K=0;K<Piers;++K){
  const double Wide=902.*Share[K]/Sum,Mid=X+Wide*.5;
  X+=Wide;
  const double Deep=Any(84.,206.),Tall=Story*Any(.52,.95);
  const int32 Parts=Tall>Story*.66&&Fracture.FRand()<.38f?2:1;
  double Low=Z-Tall*.5+(Story-Tall)*Any(-.45,.45);
  const double Cut=Parts==2?Any(.34,.66):1.;
  for(int32 I=0;I<Parts;++I){
   const double Own=Tall*(I?1.-Cut:Cut);
   const FString Shape=Shape13(.36f,.84f);
   // The welded fracture rings of Cell38 look at the street when it lies on its edge.
   const bool Torn=Shape.StartsWith(TEXT("Cell38"))&&Fracture.FRand()<.6f;
   const double Side=Fracture.FRand()<.5f?-1.:1.;
   const FRotator Slant(Any(-4.,4.),Any(-6.,6.),Any(-4.,4.));
   const FQuat Face=B.R.Quaternion()*Slant.Quaternion()*(Torn?FQuat(FVector::ForwardVector,Side*UE_DOUBLE_PI*.5):FQuat::Identity);
   const FVector Size=Torn?FVector(Wide*.93,Own*.93,Deep):FVector(Wide*.93,Deep,Own*.93);
   Debris(Shape,"Kit",At(Mid+Any(-6.,6.),32.+Deep*.5,Low+Own*.5),Size,Face.Rotator(),
     B.R.RotateVector({Mid*.32+Any(-70.,70.),-Any(60.,265.),Any(-190.,190.)}),true);
   Low+=Own;
  }
 }
 // The floor behind it.
 struct FPlate {double X0,X1,Y0,Y1;double Area() const {return (X1-X0)*(Y1-Y0);}};
 TArray<FPlate,TInlineAllocator<4>> Plates;
 const double Room=Any(.72,.97);
 Plates.Add({-440.*Room,440.*Room,262.,262.+812.*Any(.62,1.)});
 const int32 Many=Fracture.RandRange(1,MostPlates[Q]);
 while(Plates.Num()<Many){
  int32 Big=0;
  for(int32 K=1;K<Plates.Num();++K)if(Plates[K].Area()>Plates[Big].Area())Big=K;
  FPlate One=Plates[Big],Two=One;
  const double U=Any(.33,.67);
  if(One.X1-One.X0>(One.Y1-One.Y0)*Any(.7,1.4))One.X1=Two.X0=FMath::Lerp(One.X0,One.X1,U);
  else One.Y1=Two.Y0=FMath::Lerp(One.Y0,One.Y1,U);
  Plates[Big]=One;Plates.Add(Two);
 }
 for(const auto& P:Plates){
  const double Lx=P.X1-P.X0,Ly=P.Y1-P.Y0;
  // A turned plate needs more room than a straight one.
  const double Askew13=Any(-8.,8.),Shrink=.95-.0065*FMath::Abs(Askew13);
  Debris(Shape13(.24f,.97f),"Kit",At((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,Z+Any(-26.,26.)),FVector(Lx*Shrink,Ly*Shrink,Any(40.,112.)),
    (B.R.Quaternion()*FRotator(Any(-3.,3.),Askew13,Any(-3.,3.)).Quaternion()).Rotator(),
    B.R.RotateVector({(P.X0+P.X1)*.12+Any(-90.,90.),Any(-150.,80.),Any(-130.,110.)}),true);
 }
 // Torn sheets and bent steel between them.
 if(j>=1&&Fracture.FRand()<.55f){
  const double Side=Fracture.FRand()<.5f?-1.:1.;
  const bool Pane=Fracture.FRand()<.4f;
  Debris(Pane?"Flake33":"Split36",Pane?"Glass":"Rust",At(Side*Any(180.,340.),-94.,Z+Any(-70.,90.)),
    Pane?FVector(Any(120.,205.),Any(85.,140.),2.5):FVector(Any(160.,275.),Any(40.,68.),31.),B.R+FRotator(0,0,Pane?Side*90.:0.),
    B.R.RotateVector({Side*Any(20.,120.),-Any(170.,390.),Any(-90.,230.)}),true);
 }
}
// Keep the heavy plates behind the furnished bays. Different pier widths
// and alternating apron heights let the contents clear the falling wall.
void AZeroRunner::Course10(int32 Index,int32 j,int32 Courses,FRandomStream& Fracture,FRandomStream& Topology)
{
 if(!Rigid13::Old()){Course13(Index,j,Courses,Fracture,Topology);return;}
 const FBlockSection& B=City[Index];
 auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector({X,Y,Z});};
 auto J=[&](int A,int Z){return CityRand.RandRange(A,Z);};
 const double Story=B.H/Courses;
 double Z=(j+.5)*Story;
 const double Joint=Fracture.RandRange(-94,94);
 for(int side:{-1,1}){
  const double Width=451.-side*Joint;
  const double Depth=Fracture.RandRange(126,202);
  const double Height=Story*Fracture.FRandRange(.65f,.94f);
  const bool Column=(Index+j*2+side+1)%6==0;
  const FVector P=At(side*234+Joint*.5,34.+Depth*.5,Z+side*(Story-Height)*.37);
  // Keep some glazed bays, alternate with split concrete cores. The local
  // topology stream never changes the launch sequence or room inventory.
  const int Face=Column?0:J(0,2);
  const bool Glazed=!Column&&(j+side+Index)%3==0;
  const int Profile=Glazed?Face:Topology.RandRange(0,8);
  // Cell38 has welded fracture rings, mineral aggregate and exposed
  // reinforcement on local Z. Turn selected bays edge-up to show that
  // broken face to the street. Rotate the actual hull with its mesh.
  const bool Torn=!Column&&!Glazed&&(j+Index+(side>0?1:0))%2==0;
  const FString Shape=Glazed?"Rift"+FString::FromInt(Profile):Torn?
   "Cell38"+FString::FromInt((Profile+j)%6):"Cell37"+FString::FromInt(Profile);
  const FRotator Facing=Torn?(B.R.Quaternion()*FQuat(FVector::ForwardVector,side*PI*.5)).Rotator():B.R;
  const FVector Extent=Torn?FVector(Width,Height,Depth):FVector(Column?Width*.46:Width,Depth,Height);
  Debris(Shape,"Kit",P,Extent,Facing,
    B.R.RotateVector({side*double(J(25,190)),-double(J(89,248)),double(J(-175,180))}),true);
 }
 const double Span=Fracture.RandRange(622,816);
 const double SlabDepth=Fracture.RandRange(517,782);
 const double SlabThickness=Fracture.RandRange(61,127);
 const int Plate38=Topology.RandRange(0,8);
 const bool Broken38=(Index+j)%7!=1;
 const FString Deck38=Broken38?("Cell38"+FString::FromInt((Plate38+j)%6)):("Cell37"+FString::FromInt(Plate38));
 // Each floor keeps one budgeted body. Alternate chipped triangular and deep
 // wedge profiles with the intact end courses. Footprints stay inside their bay.
 Debris(Deck38,"Kit",At(J(-45,45),671,Z),{Span*(Broken38?.42+.057*Plate38:.91),SlabDepth*(Broken38?.51+.074*((Index+3*j)%6):.88),SlabThickness*(.65+.075*((Index+j)%5))},B.R,
  B.R.RotateVector({double(J(-96,96)),double(J(-139,90)),double(J(-107,109))}),true);
 // The lower two side bays lose their complete framed sash and steel
 // lintel in SpillRoom. Higher panes and torn cladding fall independently.
 if(j>=4&&j%2==0){
  const int Side=(Index+j/2)%2?1:-1;
  const bool Pane=j%4==0;
  const double Tear=(Plate38-4)*.042;
  Debris(Pane?"Flake33":"Split36",Pane?"Glass":"Rust",At(Side*301.,-88,Z+69),
    Pane?FVector(183*(1.+Tear),119*(1.-Tear),2.5):FVector(245*(1.-Tear),57*(1.+Tear),31),B.R+FRotator(0,0,Pane?Side*90.:0.),
    B.R.RotateVector({Side*double(J(29,92)),-double(J(193,382)),double(J(-87,226))}),true);
 }
}
// Spandrels peel off at their original bay centres. The staggered courses
// and different outward speeds leave gaps and time to move clear. Their
// paths depend only on the facade and seed, never the runner's position.
double AZeroRunner::Spandrel10(int32 Index,int32 Bay,bool Spawn)
{
 const int Level=Bay==0?3:(Bay<0?1:2);
 if(!Spawn)return 823.+370.*Level;
 const FBlockSection& B=City[Index];
 auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector({X,Y,Z});};
 auto J=[&](int A,int Z){return CityRand.RandRange(A,Z);};
 FString Infill=TEXT("Cast32");
 for(const auto& Ref:B.Sources){
  auto* Panel=Cast<UStaticMeshComponent>(Ref.Get());
  if(!Panel||!Panel->ComponentHasTag(TEXT("Spandrel32")))continue;
  if(Panel->GetMaterial(0)==Mat("Panel32"))Infill=TEXT("Panel32");
  break;
 }
 const FVector Where=At(Bay*292.,-14.,823.+370.*Level);
 const FVector Outward(double(J(-36,36)),-double(Bay==0?J(410,470):J(245,385)),double(J(-38,69)));
 Debris("Spandrel36",Infill,Where,{286,32,86},B.R,B.R.RotateVector(Outward),true);
 auto* PanelBody=CastChecked<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent());
 PanelBody->SetPhysicsAngularVelocityInDegrees(B.R.RotateVector({double(J(74,144)),double(J(-26,24)),double(J(-21,20))}));
 return Where.Z;
}
// The low fractured footing is immediately solid and remains through the round.
void AZeroRunner::Footing10(int32 Index)
{
 const FBlockSection& B=City[Index];
 auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector({X,Y,Z});};
 for(int Side:{-1,1})FractureAtRest(At(Side*205,357,0),B.R.Yaw,224);
 BreakCue(EBreakCue::Bedrock,At(0,-117,380),.87f,float(B.H*6.));
}
bool AZeroRunner::Threat10(int32 Index) const
{
 const auto& B=City[Index];
 return (!B.Down&&B.Delay>=0.f)||(B.Down&&Topples10&&Topples10->Falling(Index));
}
void AZeroRunner::Collapse(int Index)
{
 FBlockSection& B=City[Index];
 if(B.Down)return;
 // Neighbours brought down by this front belong to the same side.
 TGuardValue<int32> Author8(Acting8,B.Cause8);
 const int32 Worth8=B.Cause8==0?1:0;
 // Directly broken street props have already been removed from this group.
 // Read the remaining entries backwards because BreakProp removes instances.
 if(B.Type!=EBlockType::Cable){
  for(const auto& Ref:B.Solid){
   auto* Group=Cast<UInstancedStaticMeshComponent>(Ref.Get());
   if(!Group||(!Group->ComponentHasTag(TEXT("Furniture"))&&!Group->ComponentHasTag(StreetPropTag)))continue;
   for(int k=Group->GetInstanceCount()-1;k>=0;--k)BreakProp(Group,k,Index);
  }
 }
 SetSection(B,false);B.Delay=-1;
 if(B.Type==EBlockType::Cable){SnapLine37(Index);return;}
 RegisterBreak();
 const bool Tower=B.Type==EBlockType::Tower,Bridge=B.Type==EBlockType::Span;
 const bool GatePart=B.Type==EBlockType::Gate;
 // A tower that leaned first lets its storeys go one by one. The dust and the
 // crash belong to them. The blast was the hit itself.
 const auto* Lean10=Tower&&Topples10?Topples10->Find(Index):nullptr;
 auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector({X,Y,Z});};
 auto J=[&](int A,int Z){return CityRand.RandRange(A,Z);};
 if(Tower){
  Towers++;Score+=1400*Worth8;
  if(Worth8)ShowTime=2.35f;
  // Each elevation takes its attached street furniture, overhead wires and transit links with it.
  for(int i=0;i<City.Num();i++){
   const auto& Other=City[i];
   if(Other.Type==EBlockType::Span&&FMath::Abs(Other.P.X-B.P.X)<595&&FMath::Abs(B.P.Y)<1100)QueueSection(i,.44f);
   if(Other.Type==EBlockType::Street&&FVector::Dist2D(B.P,Other.P)<840)QueueSection(i,.12f);
  }
  DropLines37(Index);
 }else if(Bridge){Spans++;Score+=650*Worth8;}else{Fixtures++;Score+=(GatePart?450:75)*Worth8;}
 const double Near=FMath::Clamp(1.-FVector::Dist2D(B.P,Eye)/5800.,.1,1.);
 Shake=FMath::Max(Shake,float(Near*(Tower?1.:.55)));
 if(Tower||Bridge||GatePart){
  FVector P=At(0,Tower?-117:0,Tower?380:35);
  if(Lean10)P=Lean10->Move[1].TransformPosition(At(0,Lean10->Rear?1190.:-60.,510.+370.*(Lean10->Hinge-1)));
  if(!Layers5.Ready()){FX(6,P,1.88f);FX(9,P,1.45f);}
  if(!Lean10)Flash(P,true);
  // Offset the initial incandescent flash, falling glass, then the spreading
  // street dust. Staggered onsets keep the breach visible during the collapse.
  bool Double42=false;
  auto Pulse=[&](FVector Q,float When,int Kind,float Scale,bool Ground45=false){
   if(Lean10&&Kind==6)return;
   if(Lean10&&Ground45)When+=.62f;
   if(DustFronts.Num()<40&&FVector::DistSquared(Q,Eye)<FMath::Square(5400.)){
    const bool Paired=Tower&&Kind==6&&B.ElevationStyle==1&&FVector::DistSquared(P,Eye)<=16000000.;
    Double42|=Paired;
    DustFronts.Add(FDustFront{Q,Paired?.405f:When,Scale,Kind,Paired,Ground45});
   }
  };
  for(int Side:{-1,1}){
   if(Tower){
    Pulse(At(Side*287,-173,B.H*.36),.14f+Side*.06f,2,1.38f);
    Pulse(At(Side*210,-133,B.H*(Side<0?.55:.74)),.36f+Side*.10f,Side<0?6:9,1.79f);
   }
   FVector Base=Tower?At(Side*328,-135,18):Bridge?At(0,Side*351,-B.P.Z+18):At(Side*326,0,18);
   const float Onset=Bridge?float(FMath::Sqrt(2.*B.P.Z/980.)):.40f;
   Pulse(Base,Onset+Side*.09f,9,1.51f,true);
   Pulse(Base+(Bridge?FVector(Side*319,0,0):B.R.RotateVector({Side*91.,-277,0})),Onset+.4f+Side*.09f,4,1.06f,true);
  }
  const float Scale=Tower?FMath::Clamp(float(B.H/3600.),.63f,1.f):Bridge?.72f:.48f;
  const float Weight=Tower?21000.f*Scale:Bridge?7900.f:3100.f;
  const bool Remote42=FVector::DistSquared(Eye,P)>16000000.;
  const FString Blast42=Double42?"Blast_03_Double":Remote42?"Blast_04_Horizon":Bridge?"Blast_07_Cascade":GatePart?"Blast_01_Breach":
   Scale>.96f?"Blast_08_Zero":Scale>.73f?"Blast_06_Bedrock":"Blast_02_Vault";
  if(Lean10)Layers5.Fracture(*this,P,1.45f,TEXT("Facade"));
  else{
   Layers5.Blast(*this,Blast42,P,.85f+.52f*Scale,Tower);
   Cue42(Blast42,"vfx_spawn",P,.82f*Scale);
  }
  if(Tower){
   BreakCue(EBreakCue::Rend,P,.79f*Scale,Weight*.27f);
   auto& Heap10=Settling42.AddDefaulted_GetRef();
   Heap10.P=P;Heap10.Id10=++Groups10;
   if(Lean10)Heap10.Hold10=true;else Collect42=true;
  }else Cue42(Bridge?"Bridge_Drop":"Transit_Gate","release",P,.86f);
  if(!Lean10)Burn(Tower?At(J(-298,298),-176,0):FVector(B.P.X,B.P.Y,0));
 }else{
  FX(3,B.P+FVector(0,0,420),1.4f);
 }
 if(Tower){
  if(Lean10&&Topples10->Break(*this,Index,Settling42.Last().Id10))return;
  const int32 Courses=Courses10(Index);
  FRandomStream Fracture(84777+Index*199);
  FRandomStream Topology(HashCombineFast(GetTypeHash(Seed),GetTypeHash(Index)));
  for(int32 j=0;j<Courses;j++)Course10(Index,j,Courses,Fracture,Topology);
  for(int32 Bay=-1;Bay<=1;Bay++)Spandrel10(Index,Bay,true);
  Collect42=false;
  Footing10(Index);
  SpillRoom(Index);
 }else if(Bridge||GatePart){
  // R12. The deck runs into both walls. A section born in there stayed in the wall for good.
  double Reach12[2]={738.,738.};
  if(Bridge)for(int32 Way:{0,1}){
   FCollisionQueryParams Skip12(NAME_None,false,this);
   FCollisionObjectQueryParams Kinds12(ECC_WorldStatic);
   Kinds12.AddObjectTypesToQuery(ECC_WorldDynamic);
   for(;Reach12[Way]>560.;Reach12[Way]-=14.){
    TArray<FOverlapResult> Met12;
    GetWorld()->OverlapMultiByObjectType(Met12,At(0,(Way?1.:-1.)*Reach12[Way],111),B.R.Quaternion(),Kinds12,FCollisionShape::MakeBox(FVector(176.,107.,150.)),Skip12);
    if(!Met12.ContainsByPredicate([&](const FOverlapResult& O){
     const auto* C12=O.GetComponent();
     if(!C12||C12->Mobility!=EComponentMobility::Static||C12->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)return false;
     const auto* Whose12=Owners.Find(C12);
     return !Whose12||*Whose12!=Index;}))break;
   }
  }
  for(int j=-3;j<=3;j++){
   const double Pitch12=Reach12[j>0?1:0]/3.;
   FVector P=Bridge?At(0,j*Pitch12,111):At(j*235,0,369);
   Debris("Cell37"+FString::FromInt(9+(j+3+Index)%3),"Kit",P,Bridge?FVector(366,FMath::Min(218.,Pitch12-4.),323):FVector(207,174,582),
    B.R, {double(J(-300,315)),Bridge&&FMath::Abs(j)==3?-FMath::Sign(double(j))*J(40,150):double(J(-136,136)),double(J(-230,92))},true);
   // Web and flange surfaces retain their metal identity through settlement.
   auto* SectionBody=CastChecked<UPrimitiveComponent>(Masonry.Last().Model->GetRootComponent());
   SectionBody->ComponentTags.AddUnique(TEXT("Girder33"));
   if(auto* Info=AudioBodies.Find(SectionBody))Info->Surface=EBreakCue::Girder;
   Debris("Truss36","Rust",P+FVector(0,0,339),{67,152,42},B.R,CityRand.VRand()*330,true);
  }
 }else{
  // R10. The pole goes over as a whole, away from the wall that took it along.
  FVector Away10(CityRand.FRandRange(-.8f,.8f),-FMath::Sign(B.P.Y),0.);
  const bool Whole10=Topples10&&Topples10->Scatter.Mast(*this,Index,Away10);
  for(int i=Whole10?3:0;i<4;i++)Debris("Post36",i==3?"Window":"Trim",At(0,0,92+156*i),{23,22,145},B.R,CityRand.VRand()*245,true);
  // A standing sign belongs to its street section. Releasing only the
  // streetlight segments used to erase its entire 296 cm cabinet.
  for(const auto& Sign:Circuits)if(Sign.Section==Index&&Sign.bDoubleSided&&Sign.Face.IsValid()){
   const double Side=FMath::Sign(B.P.Y);
   const FString Face=Sign.Face->GetBaseMaterial()->GetName().RightChop(2);
   Debris("Lightbox43",Face,Sign.Centre-FVector(0,17*Side,0),{24,84,296},B.R,{83.,-Side*186.,93.},true);
  }
 }
}
bool AZeroRunner::AdvanceCity(float D)
{
 if(Echo11&&Echo11->Holding())return true; // Time stands still. What hangs in the air is moved by the turn itself.
 Finale5.Predict(*this,D);
 UpdateGC5(D);
 UpdateJets(D);
 Contact41::Before(*this,double(D));
 FFragmentTrace41 Measurements41(*this);
 const bool WasCrushed=Crushed;
 bool Pending=false;CityGate-=D;Rumble-=D;ShowTime-=D;Shake=FMath::Max(0.f,Shake-D*1.58f);
 for(int i=DustFronts.Num()-1;i>=0;i--){
  auto& Pulse=DustFronts[i];Pulse.Delay-=D;
  if(Pulse.Delay>0)continue;
  if(Life37&&(Pulse.Ground45||Pulse.Kind==6))Life37->Gust9(Pulse.P,Pulse.Ground45?620.*Pulse.Scale:380.);
  if(!Layers5.Ready()||Pulse.Kind==2)FX(Pulse.Kind,Pulse.P,Pulse.Scale,Pulse.Ground45);
  else if(Pulse.Ground45)Layers5.Wave(*this,Pulse.P,Pulse.Scale);
  else if(Pulse.Kind==9&&Layers5.Fracture(*this,Pulse.P,.78f*Pulse.Scale,"Rocks"))
   Cue42("Rocks","secondary_break",Pulse.P,.27f);
  if(Pulse.Kind==6){
   Flash(Pulse.P,true);FX(3,Pulse.P,1.16f);
   const FString Cue5=Pulse.Paired42?"Blast_03_Double":FVector::DistSquared(Eye,Pulse.P)>16000000.?"Blast_04_Horizon":"Blast_01_Breach";
   Layers5.Blast(*this,Cue5,Pulse.P,Pulse.Scale*.52f);
   if(!Pulse.Paired42)Cue42(Cue5,"vfx_spawn",Pulse.P,.45f);
  }
  if(Pulse.Kind==2)BreakCue(EBreakCue::Pane,Pulse.P,.095f,1.4f);
  DustFronts.RemoveAtSwap(i,1,EAllowShrinking::No);
 }
 const double GravityZ5=Runout.IsEmpty()?0.:GetWorld()->GetGravityZ();
 // The oldest airborne pieces finish their arc when space is needed in the
 // Chaos pool. They hand over to the same persistent meshes as resting bodies.
 for(int i=Runout.Num()-1;i>=0;i--){
  auto& Tail=Runout[i];Tail.Age+=D;
  auto* A=Tail.Model.Get();
  if(!A){Runout.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
  auto* C=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
  if(Finale5.Holds(C))continue;
  if(Body12&&Body12->Fell()&&!FBody12::Old()&&C->Bounds.SphereRadius>14.&&Masonry.Num()<Rigid13::Falls(*this)+6){
   const FVector Soon=Tail.Velocity*FMath::Min(.09,2.5*double(D));
   const FBox Now12=C->Bounds.GetBox();
   if(Body12->Near(Now12+Now12.ShiftBy(Soon),10.)){Revive12(A);Pending=true;continue;}
  }
  const FTransform Before=C->GetComponentTransform();
  const FVector PreviousPoint=Before.GetLocation();
  const FVector Initial=Tail.Velocity;
  const double GravityZ=GravityZ5;
  FVector CentreTravel38=Dynamics37::Travel(Tail.Velocity,D,GravityZ,Tail.Large);
  FQuat Q=Dynamics37::Rotate(Before.GetRotation(),Tail.Spin,D);
  // Chaos reports linear velocity at its center of mass. Compound hulls
  // need an orbiting pivot through the transfer, including partial steps.
  const FVector StartOffset38=Before.GetRotation().RotateVector(Tail.LocalCenter38);
  FVector Next=PreviousPoint+CentreTravel38+StartOffset38-Q.RotateVector(Tail.LocalCenter38);
  FHitResult Surface;
  bool Landed=Tail.Large&&Next.Z<PreviousPoint.Z&&FindSupport(*this,C,PreviousPoint,Next,Q,Surface,&Tail.LocalSupport5);
  if(!Landed&&Next.Z<PreviousPoint.Z){
   // Track the low point of loose litter against static surfaces. A short
   // ray per descending chip avoids convex sweeps across the whole pool.
   const bool UseBottom=!Tail.Large||NearGroundEdge(Next);
   const auto Future=C->GetStaticMesh()->GetBounds().TransformBy(FTransform(Q,Next,Before.GetScale3D()));
   const double EndZ=Future.Origin.Z-(UseBottom?Future.BoxExtent.Z:0.);
   const double StartZ=C->Bounds.Origin.Z-(UseBottom?C->Bounds.BoxExtent.Z:0.);
   if(!Tail.Large&&EndZ<StartZ){
    FCollisionQueryParams Params(NAME_None,false,A);
    Params.MobilityType=EQueryMobilityType::Static;
    const FVector From(C->Bounds.Origin.X,C->Bounds.Origin.Y,StartZ);
    const FVector To(Future.Origin.X,Future.Origin.Y,EndZ);
    Landed=GetWorld()->LineTraceSingleByChannel(Surface,From,To,ECC_Camera,Params)&&
           !Surface.bStartPenetrating&&Surface.ImpactNormal.Z>=.24;
   }
   if(!Landed&&EndZ<=0.){
    Surface.Time=StartZ<=0.?0.f:float(StartZ/(StartZ-EndZ));
    Surface.ImpactPoint=FMath::Lerp(C->Bounds.Origin,Future.Origin,double(Surface.Time));
    Surface.ImpactPoint.Z=0.;
    Surface.ImpactNormal=FVector::UpVector;
    Surface.Normal=FVector::UpVector;
    Surface.bStartPenetrating=StartZ<0.;
    Landed=true;
   }
  }
  if(Landed){
   Q=FQuat::Slerp(Before.GetRotation(),Q,double(Surface.Time));
   Tail.Velocity=Initial;
   CentreTravel38=Dynamics37::Travel(Tail.Velocity,double(Surface.Time)*D,GravityZ,Tail.Large);
   Next=PreviousPoint+CentreTravel38+StartOffset38-Q.RotateVector(Tail.LocalCenter38);
   if(Surface.bStartPenetrating&&Surface.Normal.Z>.5)
    Next+=Surface.Normal*FMath::Clamp(double(Surface.PenetrationDepth),0.,8.);
  }
  A->SetActorLocationAndRotation(Next,Q,false,nullptr,ETeleportType::TeleportPhysics);
#if !UE_BUILD_SHIPPING
  if(Test&&(Phase==22||Phase==30)&&(Landed||Tail.Age<=D||FMath::Abs(Next.Z-GetActorLocation().Z)<190.))
   Report+=FString::Printf(TEXT("Runout phase %d t %.4f body %s runner %s large %d struck %d landed %d support %s\n"),
    Phase,Tail.Age,*Next.ToString(),*GetActorLocation().ToString(),int(Tail.Large),int(Tail.Struck),int(Landed),
    *GetNameSafe(Surface.GetComponent()));
#endif
  if(Measurements41.Enabled)Measurements41.Observe(C,Tail.Large,Landed?TEXT("transfer_hit"):TEXT("transfer"),
    Tail.Velocity,Tail.Spin,&Tail.Acoustics);
  if(Tail.Large){
   CheckHeavyContact(*this,C,Before,D,true,Tail.Struck,Tail.Bruised13);
   if(!WasCrushed&&Crushed)return true;
  }
  if(Landed){
   const FVector Contact=Surface.ImpactPoint;
   const bool Ground5=Surface.ImpactNormal.Z>.52&&FMath::Abs(Contact.Z-PavingZ(Contact))<12.;
   ImpactSound(Tail.Acoustics,Contact,FMath::Max(0.f,float(-Tail.Velocity.Z)),false,Ground5);
   // A short dissipative skip on hard, near-level ground. Heavy sections
   // embed on contact; chips cannot bounce again from this capped height.
   if(!Tail.Large&&!Surface.bStartPenetrating&&Surface.ImpactNormal.Z>.92&&
      Tail.Acoustics.Surface==EBreakCue::Girder&&Tail.Velocity.Z< -510.){
    Tail.Velocity=FVector(Tail.Velocity.X*.49,Tail.Velocity.Y*.49,FMath::Min(160.,-Tail.Velocity.Z*.18));
    Tail.Spin*=.42;
    ++Rebounds37;
    continue;
   }
   // One corner on a cornice does not carry a slab. It tips over it and falls on.
   if(Tail.Large&&Settle9::Released()&&Tail.Glances9<6&&Contact.Z-PavingZ(Contact)>70.){
    const FBoxSphereBounds Now=C->Bounds;
    const FVector Off=(Now.Origin-Contact)*FVector(1.,1.,0.);
    if(Off.Size()>.34*FMath::Min(Now.BoxExtent.X,Now.BoxExtent.Y)){
     const FVector Way=Off.GetSafeNormal();
     ++Tail.Glances9;
     Tail.Velocity=Way*170.+FVector(0.,0.,FMath::Clamp(Tail.Velocity.Z*.3,-420.,0.));
     Tail.Spin=Tail.Spin*.4+(FVector::UpVector^Way)*.9;
     A->SetActorLocation(Next+Way*8.,false,nullptr,ETeleportType::TeleportPhysics);
     Pending=true;
     continue;
    }
   }
   if(Tail.Large){
    FloorContacts++;
    if(Rumble<=0&&Tail.Acoustics.Surface==EBreakCue::Slab){if(!Layers5.Ready())FX(9,Contact,1.18f);Rumble=.22f;}
   }
   SettlePiece(A,Tail.Large,false,Tail.Acoustics.Mass);Runout.RemoveAtSwap(i,1,EAllowShrinking::No);
  }else if(Tail.Large)Pending=true;
 }
 // While there is room everybody keeps the real solver until the end. What leaves it early falls through the others.
 const float Pull13=Warden13?Warden13->Strain():0.f;
 const float Patience13=!Rigid13::Old()&&Masonry.Num()<Rigid13::Falls(*this)*4/5?FMath::Lerp(13.f,5.4f,Pull13):FMath::Lerp(6.8f,4.6f,Pull13);
 for(int i=Masonry.Num()-1;i>=0;i--){
  auto& F=Masonry[i];F.Age+=D;
  auto* Piece5=F.Model.Get();
  if(!Piece5){Masonry.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
  auto* C=CastChecked<UStaticMeshComponent>(Piece5->GetRootComponent());
  if(Finale5.Holds(C)){F.Previous=C->GetComponentTransform();continue;}
  if(Measurements41.Enabled)Measurements41.Observe(C,F.Large,TEXT("solver"),C->GetPhysicsLinearVelocity(),C->GetPhysicsAngularVelocityInRadians());
  if(F.Large){
   CheckHeavyContact(*this,C,F.Previous,D,false,F.Struck,F.Bruised13);
   if(!WasCrushed&&Crushed)return true;
   F.Previous=C->GetComponentTransform();
  }
  const FVector P=C->Bounds.Origin;
  const double Bottom=P.Z-C->Bounds.BoxExtent.Z;
  FVector Motion=C->GetPhysicsLinearVelocity();
  // A thin panel wedged between two massive chunks can receive a very
  // large separation impulse in a single step. Keep the vertical fall,
  // but bound the horizontal throw and dissipate sliding on the street.
  if(F.Large){
   const double Lateral=Motion.Size2D();
   const double Limit=Bottom<24.?390.:545.;
   if(Lateral>Limit){
    if(Motion.ContainsNaN()||Motion.SizeSquared()>6200.*6200.)++LiveClamps37;
    Motion=Dynamics37::Safe(Motion,6200.);
    Dynamics37::Travel(Motion,D,0.,true,Limit);
    C->SetPhysicsLinearVelocity(Motion);
   }
   if(Bottom<24.&&Motion.Z>-160.&&C->GetLinearDamping()<.8f)C->SetLinearDamping(.95f);
  }
  const double Speed=Motion.Size();
  if(auto* Info=AudioBodies.Find(C);Info&&!Info->Heard){
   const float DownSpeed=FMath::Max(0.f,float(-Motion.Z));
   // A missed Chaos notification can still be recovered on a downward
   // crossing. This guard is independent of the dust and camera-shake flag.
   if(Bottom<=6.&&F.Start.Z-P.Z>28.&&P.Z>=-10.)
    ImpactSound(*Info,FVector(P.X,P.Y,FMath::Max(0.,Bottom)),FMath::Max(Info->Speed,DownSpeed),false);
   Info->Speed=DownSpeed;
  }
  const bool Slow=Speed<32.+34.*Pull13&&C->GetPhysicsAngularVelocityInRadians().SizeSquared()<.12+.5*Pull13;
  F.Still=Slow?F.Still+D:0.f;
  Drop=FMath::Max(Drop,float(F.Start.Z-P.Z));
  if(F.Large||(F.Age<3.9f&&Speed>90))Pending=true;
  if(!F.Hit&&F.Age>.13f&&Bottom<17&&F.Start.Z-P.Z>114){
   F.Hit=true;FloorContacts++;
   const FVector Contact(P.X,P.Y,FMath::Max(8.,Bottom));
   const auto* Landing=AudioBodies.Find(C);
   // Pitched slabs often break into other bodies in mid-air first.
   // Scatter spall only on the first floor contact, independently of audio.
   if(F.Large&&Landing&&Landing->Surface==EBreakCue::Slab&&SettledDetails<480){
    FRandomStream Chips(HashCombineFast(GetTypeHash(F.Start),GetTypeHash(Seed)));
    const auto Ext42=C->Bounds.BoxExtent;
    const float Power42=FMath::Clamp(float((F.Start.Z-P.Z)/1550.),.35f,1.f);
    const float Edge42=FMath::Clamp(float(Ext42.Size2D()),88.f,430.f);
    for(int N=0;N<16;++N){
     const float Az=(N+Chips.FRand())*22.5f;
     const double Spread=Edge42*Chips.FRandRange(.61f,1.13f)+Chips.FRandRange(30,235)*Power42;
     FVector Q=P+FRotator(0,Az,0).Vector()*Spread;
     if(FMath::Abs(Q.Y)>675.)continue;
     const float L=Chips.FRandRange(9,32);
     auto* Asset=MeshFor("Cell37"+FString::FromInt(N%3));
     const FVector Size(L,L*.68,Chips.FRandRange(1.2,4.6));
     FTransform Sliver(FRotator(0,Az+51.,0),Q,Size/(Asset->GetBounds().BoxExtent*2).ComponentMax(FVector(1)));
     const auto ChipBounds=Asset->GetBounds().TransformBy(Sliver);
     Sliver.AddToTranslation(FVector(0.,0.,PavingZ(Q)+ChipBounds.BoxExtent.Z*.76-ChipBounds.Origin.Z));
     StampRubble(Asset,Mat("Masonry"),Sliver,false);
    }
   }
   if(Rumble<=0&&F.Large&&Landing&&Landing->Surface==EBreakCue::Slab){
    const float Weight=FMath::Clamp(float((F.Start.Z-P.Z)/1950.),.18f,1.f);
    Rumble=.19f;
    if(!Layers5.Ready()){FX(9,Contact,.75f+Weight*.74f);FX(3,Contact,.61f+Weight*.32f);}
    Shake=FMath::Max(Shake,float(.34*FMath::Clamp(1.-FVector::Dist(P,Eye)/3880.,0.,1.)));
   }
  }
  if((F.Still>.42f||F.Age>6.8f)&&P.Z>0.&&Body12&&Body12->Holds(*C,F.Age,F.Still)){if(F.Large)Pending=true;continue;}
  // One that only rocks on its heap does not get as long as one that is still on its way.
  if(F.Still>.42f||F.Age>(Speed<95.?FMath::Min(Patience13,8.f):Patience13)||P.Z<=0.||(F.Large&&NearGroundEdge(P)&&Bottom<325.&&Motion.Z<0.)){
   HandOff(Piece5,F.Large,&F);
   Masonry.RemoveAtSwap(i,1,EAllowShrinking::No);
  }
 }
 Support9(D);
 if(Topples10&&Topples10->Tick(*this,D))Pending=true;
 LastRuinRunner=GetActorLocation();RuinRunnerSet=true;
 // Check all existing paths before allowing a newly queued section to
 // displace any of them from the 104-body solver budget. Throttle whole
 // sections during dense cascades, never truncate a large piece's flight.
 for(int i=0;!Crushed&&i<City.Num();i++){
  auto& B=City[i];if(B.Delay<0||B.Down)continue;
  Pending=true;B.Delay=FMath::Max(0.f,B.Delay-D);
  if(B.Delay==0&&CityGate<=0&&Runout.Num()<=MaxRunout-52){
   const int32 First8=Masonry.Num();
#if UE_BUILD_DEVELOPMENT
   if(Capture&&Versus8&&(B.Type==EBlockType::Tower||B.Type==EBlockType::Span))Front8(i,TEXT("falls"));
#endif
   Collapse(i);
   if(Versus8&&(B.Type==EBlockType::Tower||B.Type==EBlockType::Span))Topple8(i,First8);
   CityGate=(B.Type==EBlockType::Tower?.22f:.048f);
  }
 }
 while(Fires.Num()>SiteBudget(Quality)){ClearSite(Fires[0]);Fires.RemoveAt(0);}
 for(int i=Fires.Num()-1;i>=0;i--){
  auto& F=Fires[i];F.Age+=D;
  if(F.Age>14){ClearSite(F);Fires.RemoveAt(i);continue;}
  AnimateFire(F);
  if(F.Glow.IsValid()){
   float T=F.Age;float FadeOut=FMath::Clamp((10.f-T)*.43f,0.f,1.f);
   const float Heat=FirePulse36(T,F.Layers.Num()?F.Layers[0].Phase:0.f);
   const float Coals=.052f*(1.f-FMath::SmoothStep(9.9f,13.6f,T));
   auto* FlameLight=CastChecked<UPointLightComponent>(F.Glow->GetRootComponent());
   // Vary radiant output while keeping the support plane fixed.
   FlameLight->SetIntensity(FirePower(Quality)*FMath::Max(Coals,FadeOut)*Heat*5340.f*(.91f+.09f*FMath::Sin(T*6.8f+F.P.X)));

   FlameLight->SetLightColor({1.f,.092f+.154f*FadeOut*Heat,.017f+.036f*FadeOut*Heat});
   for(auto& C:F.FX)if(C.IsValid()){
    auto* Plume=CastChecked<UNiagaraComponent>(C.Get());
    const float End=Systems.IsValidIndex(8)&&Plume->GetAsset()==Systems[8]?12.f:8.5f;
    if(End<10.f&&T>=6.7f&&T<=End+D)Plume->SetWorldScale3D(F.StartScale38*(1.-.84*FMath::SmoothStep(6.7f,End,T)));
    if(T>=End&&T-D<End)Plume->Deactivate();
   }
  }
 }
 return Pending;
}
