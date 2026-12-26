// R9. Settled rubble keeps asking what holds it up.
//
// A piece used to be frozen for the rest of the round wherever its last contact
// found it. Three things then left it hanging: the front whose ledge carried it
// came down, a throw broke the block underneath, or a transferred slab touched a
// cornice with one corner. Loosen9 is called wherever something solid leaves the
// street, and Support9 looks at what stood there. A piece without support goes
// back to the solver in the pose it already has.
#include "Zero.h"
#include "Rival8.h"
#include "Duel8.h"
#include "Topple10.h"
#include "Rigid13.h"
#include "EngineUtils.h"
#include "Components/SplineMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Misc/CommandLine.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"

struct FSettle9
{
 struct FProbe{TWeakObjectPtr<UInstancedStaticMeshComponent> Batch;FTransform Tx;FVector V;bool Tips=false,Bare=false,Leans=false,Small=false;float Age=0.f;};
 struct FSeat{FVector P;int32 Tries=0;};
 int64 Looked=0;double LookTime=0.;
 TArray<FBox> Loose,Soft;       // Something left here. Soft: only a tilted piece did.
 TArray<FProbe> Queue;
 TArray<FSeat> Seats;           // Where a tipping piece already got its chance.
 int32 Freed=0,Chips=0,Tipped=0,Shoved=0;
 int32 Beat=0,BeatItem=0,Rounds=0; // The steady round over everything at rest.
};

namespace Settle9
{
constexpr int32 Keep=14; // Room for the next section.
constexpr double Gap=14.;
enum class ESeat:uint8{Firm,Tipping,Floating};
const FName Rubble(TEXT("Rubble")),Dressing(TEXT("FixtureVisual33")),Proxy(TEXT("RoomProxy33"));

bool Released()
{
#if !UE_BUILD_SHIPPING
 // The behaviour of R8, for a before and after count.
 static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ZeroHang8"));
 return !Old;
#else
 return true;
#endif
}
bool Blocks(const UPrimitiveComponent* C){return C&&C->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block;}
FBox Part(const UInstancedStaticMeshComponent* B,const FTransform& Tx){return B->GetStaticMesh()->GetBoundingBox().TransformBy(Tx);}
int32 Find(const UInstancedStaticMeshComponent* B,const FTransform& Tx)
{
 for(int32 I=B->GetInstanceCount()-1;I>=0;--I){
  FTransform T;
  if(B->GetInstanceTransform(I,T,true)&&T.GetLocation().Equals(Tx.GetLocation(),.05)&&T.Equals(Tx,.05))return I;
 }
 return INDEX_NONE;
}
// Anything solid that is not the piece itself and is not in flight.
bool Bears(const AZeroRunner& G,const UInstancedStaticMeshComponent* Self,int32 Item,const FVector& From,const FVector& To,const FCollisionQueryParams& Skip)
{
 static const FCollisionObjectQueryParams Kinds=[]{
  FCollisionObjectQueryParams K(ECC_WorldStatic);
  for(auto C:{ECC_WorldDynamic,ECC_PhysicsBody,ECC_Destructible})K.AddObjectTypesToQuery(C);
  return K;}();
 if(To.Z<=0.)return true; // Grade. Behind the gates it carries without a collision body.
 TArray<FHitResult> Raw;
 if(!G.GetWorld()->LineTraceMultiByObjectType(Raw,From,To,Kinds,Skip))return false;
 for(const FHitResult& H:Raw){
  const auto* C=H.GetComponent();
  if(!C||(C==Self&&H.Item==Item))continue;
  if(C->IsA<UGeometryCollectionComponent>())return true;
  if(C->IsSimulatingPhysics()||!Blocks(C))continue;
  if(C->Mobility!=EComponentMobility::Static)continue;
  return true;
 }
 return false;
}
// Corners of the solid hull. A slab may stand on a single one.
void Corners(const UInstancedStaticMeshComponent* B,const FTransform& Tx,TArray<FVector,TInlineAllocator<96>>& Out)
{
 const auto* Setup=B->GetStaticMesh()->GetBodySetup();
 if(!Setup)return;
 for(const auto& Hull:Setup->AggGeom.ConvexElems){
  const FTransform Local=Hull.GetTransform()*Tx;
  for(const FVector& V:Hull.VertexData)Out.Add(Local.TransformPosition(V));
 }
 for(const auto& Box:Setup->AggGeom.BoxElems){
  const FTransform Local=Box.GetTransform()*Tx;
  for(int32 K=0;K<8;++K)Out.Add(Local.TransformPosition(FVector(K&1?Box.X:-Box.X,K&2?Box.Y:-Box.Y,K&4?Box.Z:-Box.Z)*.5));
 }
}
// The hull itself, moved down and up by six centimetres. Whatever it meets only on
// the way down is underneath and holds it. A neighbour at its side is met both times.
bool Held(const AZeroRunner& G,const UInstancedStaticMeshComponent* Self,int32 Item,const FBodyInstance& Own,const FTransform& Tx)
{
 FCollisionObjectQueryParams Kinds(ECC_WorldStatic);
 for(auto C:{ECC_WorldDynamic,ECC_PhysicsBody,ECC_Destructible})Kinds.AddObjectTypesToQuery(C);
 FComponentQueryParams Params(SCENE_QUERY_STAT(Settle9Held),&G);
 const auto Touch=[&](double Z,TArray<TPair<const UPrimitiveComponent*,int32>>& Out){
  TArray<FOverlapResult> Raw;
  Own.OverlapMulti(Raw,G.GetWorld(),nullptr,Tx.GetLocation()+FVector(0.,0.,Z),Tx.GetRotation(),ECC_WorldStatic,Params,FCollisionResponseParams::DefaultResponseParam,Kinds);
  for(const auto& O:Raw){
   const auto* C=O.GetComponent();
   if(!C||(C==Self&&O.ItemIndex==Item))continue;
   if(!C->IsA<UGeometryCollectionComponent>()&&(C->IsSimulatingPhysics()||!Blocks(C)||C->Mobility!=EComponentMobility::Static))continue;
   Out.AddUnique({C,O.ItemIndex});
  }
 };
 TArray<TPair<const UPrimitiveComponent*,int32>> Down,Up;
 Touch(-6.,Down);
 if(Down.IsEmpty())return false;
 Touch(6.,Up);
 return Down.ContainsByPredicate([&](const auto& D){return !Up.Contains(D);});
}
struct FRead{int32 Own=0,Seen=0,Feet=0;double Lean=0.;FVector2D Mean=FVector2D::ZeroVector;};
ESeat Seat(const AZeroRunner& G,UInstancedStaticMeshComponent* B,int32 Item,const FTransform& Tx,const FCollisionQueryParams& Skip,FRead* Read=nullptr)
{
 const FBox Box=Part(B,Tx);
 const FVector Mid=Box.GetCenter(),Half=Box.GetExtent();
 if(!Blocks(B)){
  // R13. A long bar lies askew: the line through its middle used to reach down to its low end and called a slab
  // a metre below it a support. Something has to be right under the bar itself, at one of five places.
  const FBox Own=B->GetStaticMesh()->GetBoundingBox();
  const FVector Size=Own.GetSize()*Tx.GetScale3D().GetAbs();
  if(Size.GetMax()>60.){
   const int32 Long=Size.X>=Size.GetMax()?0:Size.Y>=Size.GetMax()?1:2;
   const double Thin=.5*Size.GetMin();
   for(int32 K=-2;K<=2;++K){
    FVector L=Own.GetCenter();
    L[Long]+=Own.GetExtent()[Long]*.48*K;
    const FVector P=Tx.TransformPosition(L);
    if(Bears(G,B,Item,P+FVector(0.,0.,2.),P-FVector(0.,0.,Thin+Gap),Skip))return ESeat::Firm;
   }
   return ESeat::Floating;
  }
  // Loose chips. One line through the middle is all they are worth.
  return Bears(G,B,Item,Mid+FVector(0.,0.,2.),FVector(Mid.X,Mid.Y,Box.Min.Z-Gap),Skip)?ESeat::Firm:ESeat::Floating;
 }
 // The public InstanceBodies array is empty since 5.8. Reading it made every block firm.
 const auto& Bodies=B->GetInstanceBodies();
 const auto* Own=Bodies.IsValidIndex(Item)?Bodies[Item]:nullptr;
 if(!Own||!Own->IsValidBodyInstance())return ESeat::Firm; // Counted as unread by Hanging9.
 if(Read)Read->Own=1;
 constexpr int32 N=5;
 TArray<FVector2D,TInlineAllocator<N*N>> Feet;
 for(int32 X=0;X<N;++X)for(int32 Y=0;Y<N;++Y){
  const FVector2D P(Mid.X+Half.X*(X-2)*.46,Mid.Y+Half.Y*(Y-2)*.46);
  FHitResult Under;
  if(!Own->LineTrace(Under,FVector(P.X,P.Y,Box.Min.Z-30.),FVector(P.X,P.Y,Box.Max.Z+2.),false))continue;
  if(Read)++Read->Seen;
  // Contacts settle a few centimetres into each other. Start inside.
  if(Bears(G,B,Item,FVector(P.X,P.Y,Under.ImpactPoint.Z+9.),FVector(P.X,P.Y,Under.ImpactPoint.Z-Gap),Skip))Feet.Add(P);
 }
 // The grid is wider than the edge of a tilted slab. Its lowest corners decide there.
 TArray<FVector,TInlineAllocator<96>> Hull;
 Corners(B,Tx,Hull);
 Hull.Sort([](const FVector& X,const FVector& Y){return X.Z<Y.Z;});
 int32 Left=16;
 for(const FVector& V:Hull){
  if(!Left||V.Z>Mid.Z)break;
  const FVector2D P(FMath::Lerp(V.X,Mid.X,.03),FMath::Lerp(V.Y,Mid.Y,.03));
  if(Feet.ContainsByPredicate([&](const FVector2D& F){return FVector2D::DistSquared(F,P)<144.;}))continue;
  --Left;
  if(Bears(G,B,Item,FVector(P.X,P.Y,V.Z+9.),FVector(P.X,P.Y,V.Z-Gap),Skip))Feet.Add(P);
 }
 if(Read){Read->Feet=Feet.Num();for(const auto& F:Feet)Read->Mean+=F/Feet.Num();}
 if(Feet.IsEmpty())return Held(G,B,Item,*Own,Tx)?ESeat::Tipping:ESeat::Floating;
 // The centre has to lie between the feet. One grid step of tolerance.
 const double Slack=.27*FMath::Min(Half.X,Half.Y)+8.;
 for(int32 K=0;K<16;++K){
  const FVector2D D(FMath::Cos(K*UE_DOUBLE_PI/8.),FMath::Sin(K*UE_DOUBLE_PI/8.));
  double Reach=-UE_BIG_NUMBER;
  for(const auto& F:Feet)Reach=FMath::Max(Reach,(F-FVector2D(Mid)).Dot(D));
  if(Read)Read->Lean=FMath::Max(Read->Lean,-Reach-Slack);
  if(Reach<-Slack)return ESeat::Tipping;
 }
 return ESeat::Firm;
}
// R12. A big piece caught on a front, nothing below it for two and a half metres.
// The front has to stand. When a whole district is down its heaps are metres high, and what bridges
// two of them lies there rightly: pushed off again and again, 34 pieces never came to rest.
bool OnFront12(const AZeroRunner& G,const FBox& Box)
{
 return G.City.ContainsByPredicate([&](const FBlockSection& B){
  if(B.Down||B.Type!=EBlockType::Tower)return false;
  const FVector L=B.R.UnrotateVector(Box.GetCenter()-B.P),E=B.R.UnrotateVector(Box.GetExtent()).GetAbs()+FVector(25.);
  return FMath::Abs(L.X)<520.+E.X&&L.Y>-300.-E.Y&&L.Y<1150.+E.Y&&Box.Min.Z<B.P.Z+B.H+100.;
 });
}
bool Perched(const AZeroRunner& G,const UInstancedStaticMeshComponent* B,int32 Item,const FTransform& Tx,const FCollisionQueryParams& Skip)
{
 const FBox Box=Part(B,Tx);
 const FVector Mid=Box.GetCenter();
 if(Box.GetSize().GetMax()<120.||Box.Min.Z-G.PavingZ(Mid)<260.||!OnFront12(G,Box))return false;
 for(const FVector2D Off:{FVector2D(0.,0.),FVector2D(.4,0.),FVector2D(-.4,0.),FVector2D(0.,.4),FVector2D(0.,-.4)}){
  const FVector P(Mid.X+Off.X*Box.GetExtent().X,Mid.Y+Off.Y*Box.GetExtent().Y,Box.Min.Z);
  if(Off.IsZero()&&Bears(G,B,Item,P+FVector(0.,0.,20.),P-FVector(0.,0.,250.),Skip))return false;
 }
 return true;
}
FCollisionQueryParams Skip(const AZeroRunner& G)
{
 FCollisionQueryParams P(SCENE_QUERY_STAT(Settle9),false,&G);
 if(G.Source5)P.AddIgnoredActor(G.Source5.Get());
 if(G.Rival8){P.AddIgnoredActor(G.Rival8.Get());P.AddIgnoredActor(G.Rival8->Driver.Get());}
 return P;
}
}

void AZeroRunner::Loosen9(const FBox& Where)
{
 if(!Where.IsValid||Where.ContainsNaN())return;
 if(!Settle9)Settle9=MakeShared<FSettle9>();
 Settle9->Loose.Add(Where.ExpandBy(FVector(24.,24.,30.)));
 if(Topples10)Topples10->Scatter.Wake(Where.ExpandBy(FVector(40.,40.,60.)));
}

void AZeroRunner::Frozen9(UInstancedStaticMeshComponent* Batch,const FTransform& Tx,const FVector& V)
{
 if(!Batch)return;
 if(!Settle9)Settle9=MakeShared<FSettle9>();
 Settle9->Queue.Add({Batch,Tx,V,true});
}

void AZeroRunner::Forget9()
{
 for(auto& A:Bags9)if(A.IsValid())A->Destroy();
 Bags9.Reset();
 Settle9.Reset();
}

// Back into the solver, in place, with every finish, tag, weight and fitting it had.
bool AZeroRunner::Release9(UInstancedStaticMeshComponent* Batch,int32 Item,const FVector& V)
{
 FTransform Tx;
 if(!Batch||!Batch->GetStaticMesh()||!Batch->GetInstanceTransform(Item,Tx,true))return false;
 const FString Shape=Batch->GetStaticMesh()->GetName();
 const auto* Known=Shapes.Find(Shape);
 if(!Known||*Known!=Batch->GetStaticMesh())return false;
 const bool Solid=Settle9::Blocks(Batch),Counted=Batch->ComponentHasTag(TEXT("PersistentLarge")),Hull=Batch->ComponentHasTag(Settle9::Proxy);
 const FVector Size=Batch->GetStaticMesh()->GetBounds().BoxExtent*2.*Tx.GetScale3D().GetAbs();
 const float Kg=Batch->NumCustomDataFloats==1&&Batch->PerInstanceSMCustomData.IsValidIndex(Item)?Batch->PerInstanceSMCustomData[Item]:0.f;
 TArray<UMaterialInterface*,TInlineAllocator<8>> Slots;
 for(int32 K=0;K<Batch->GetNumMaterials();++K)Slots.Add(Batch->GetMaterial(K));
 TArray<FName> Kinds;
 for(const FName& T:Batch->ComponentTags)if(T!=Settle9::Rubble&&T!=TEXT("PersistentLarge"))Kinds.Add(T);
 struct FFitting{UStaticMesh* Mesh;UMaterialInterface* Skin;FTransform Tx;};
 TArray<FFitting> Fittings;
 if(Hull){
  // The hull is invisible. What the player sees travels with it.
  const int32 Unit=FurniturePoses.IndexOfByPredicate([&](const FTransform& T){return T.Equals(Tx,.01);});
  if(Unit!=INDEX_NONE)for(const auto& F:StoredFittings)if((F.Section<0?~F.Section:F.Section)==Unit&&F.Batch.IsValid())
   Fittings.Add({F.Batch->GetStaticMesh(),F.Batch->GetMaterial(0),F.Tx});
 }
 if(!Batch->RemoveInstance(Item))return false;
 if(GetMovementBaseObject()==Batch)SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
 if(Solid)--SettledBlocks;else --SettledDetails;
 if(Counted){--RetainedLarge;--DetachedLarge;} // Debris counts it as detached again.
 if(Hull)RemoveFittings(Tx);
 Debris(Shape,"Kit",Tx.GetLocation(),Size,Tx.Rotator(),V,Solid);
 auto& Fall=Masonry.Last();
 Fall.Struck=true; // It came to rest once already. It never ends a round.
 Fall.Previous=Tx;
 auto* A=Fall.Model.Get();
 auto* Body=A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
 if(!Body)return true;
 Body->SetWorldTransform(Tx,false,nullptr,ETeleportType::TeleportPhysics);
 for(int32 K=0;K<Slots.Num();++K)Body->SetMaterial(K,Slots[K]);
 for(const FName& T:Kinds)Body->ComponentTags.AddUnique(T);
 if(Kg>0.f)Body->SetMassOverrideInKg(NAME_None,Kg,true);
 Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
 if(auto* Info=AudioBodies.Find(Body))Info->Mass=Body->GetMass();
 if(Hull){
  Body->SetVisibility(false,false);
  Body->SetCastShadow(false);
  TMap<TPair<UStaticMesh*,UMaterialInterface*>,UInstancedStaticMeshComponent*> Groups;
  for(const auto& F:Fittings){
   auto*& Group=Groups.FindOrAdd({F.Mesh,F.Skin});
   if(!Group){
    Group=NewObject<UInstancedStaticMeshComponent>(A);
    Group->SetupAttachment(Body);
    Group->SetMobility(EComponentMobility::Movable);
    Group->SetAbsolute(false,false,true);
    Group->SetCollisionProfileName(TEXT("NoCollision"));
    Group->SetGenerateOverlapEvents(false);
    Group->SetCanEverAffectNavigation(false);
    Group->SetCastShadow(false);
    Group->ComponentTags.Add(Settle9::Dressing);
    Group->SetStaticMesh(F.Mesh);Group->SetMaterial(0,F.Skin);
    Group->RegisterComponent();
   }
   Group->AddInstance(F.Tx,true);
  }
 }
 return true;
}

void AZeroRunner::Support9(float Dt)
{
 if(!Settle9)return;
 auto& S=*Settle9;
 if(!Settle9::Released()){S.Loose.Reset();S.Queue.Reset();return;}
 if(S.Loose.Num()+S.Soft.Num()){
  for(const auto& Ref:Ruins){
   auto* B=Ref.IsValid()?Cast<UInstancedStaticMeshComponent>(Ref->GetRootComponent()):nullptr;
   if(!B||!B->GetStaticMesh()||!B->ComponentHasTag(Settle9::Rubble)||B->ComponentHasTag(Settle9::Dressing))continue;
   for(int32 I=0;I<B->GetInstanceCount();++I){
    FTransform Tx;
    if(!B->GetInstanceTransform(I,Tx,true))continue;
    const FBox Room=Settle9::Part(B,Tx);
    const auto In=[&](const TArray<FBox>& Boxes){return Boxes.ContainsByPredicate([&](const FBox& L){return L.Intersect(Room);});};
    const bool Hard=In(S.Loose);
    if(!Hard&&!In(S.Soft))continue;
    if(!S.Queue.ContainsByPredicate([&](const FSettle9::FProbe& P){return P.Batch.Get()==B&&P.Tx.GetLocation().Equals(Tx.GetLocation(),.05);}))
     S.Queue.Add({B,Tx,FVector(0.,0.,-20.),Hard});
   }
  }
  // Sleeping cluster pieces do not notice a missing ledge on their own.
  for(auto& Group:GC5)if(auto* C=Group.Component.Get();C&&S.Loose.ContainsByPredicate([&](const FBox& L){return L.Intersect(C->Bounds.GetBox());}))
   for(int32 I:Group.Released)C->ApplyLinearVelocity(I,FVector(0.,0.,-6.));
  S.Loose.Reset();S.Soft.Reset();
 }
 // A piece can also settle on something that was still moving. Two a tick, all day long.
 // What the solver brought to rest in a tilt is stable. This round only looks for free air.
 // R13. Bars and boards that hurt nobody belong to the round as well: one that lay down on a slab which was still
 // falling hung there for good. They wait until nothing falls any more, so that
 // they do not meddle with a collapse, and then the round is quicker.
 const bool Calm13=Masonry.IsEmpty()&&Runout.IsEmpty();
 for(int32 Looks=Calm13?6:2,Steps=0;Looks>0&&Steps<(Calm13?64:24)&&Ruins.Num();++Steps){
  if(S.Beat>=Ruins.Num()){S.Beat=0;S.BeatItem=0;++S.Rounds;}
  auto* B=Ruins[S.Beat].IsValid()?Cast<UInstancedStaticMeshComponent>(Ruins[S.Beat]->GetRootComponent()):nullptr;
  FTransform Tx;
  if(!B||!B->GetStaticMesh()||!B->ComponentHasTag(Settle9::Rubble)||B->ComponentHasTag(Settle9::Dressing)||
     S.BeatItem>=B->GetInstanceCount()||!B->GetInstanceTransform(S.BeatItem,Tx,true)){++S.Beat;S.BeatItem=0;continue;}
  ++S.BeatItem;
  if(!Settle9::Blocks(B)&&(!Calm13||Settle9::Part(B,Tx).GetSize().GetMax()<60.))continue;
  --Looks;
  if(!S.Queue.ContainsByPredicate([&](const FSettle9::FProbe& P){return P.Batch.Get()==B&&P.Tx.GetLocation().Equals(Tx.GetLocation(),.05);}))
   S.Queue.Add({B,Tx,FVector(0.,0.,-20.),false});
 }
 if(S.Queue.IsEmpty())return;
 for(auto& P:S.Queue)P.Age+=Dt;
 const auto Skip=Settle9::Skip(*this);
 const int32 Pool13=Rigid13::Falls(*this);
 int32 Heavy=24,Light=14,Falls=6;
 double Spent=0.; // Seconds of this tick. A long queue may use a third of a millisecond.
 // Known to hang free comes first, the highest before the others. After that first in,
 // first looked at. A full solver leaves the rest for later ticks.
 if(S.Queue.ContainsByPredicate([](const FSettle9::FProbe& P){return P.Bare;}))
  S.Queue.StableSort([](const FSettle9::FProbe& X,const FSettle9::FProbe& Y){return X.Bare!=Y.Bare?X.Bare:X.Bare&&X.Tx.GetLocation().Z>Y.Tx.GetLocation().Z;});
 for(int32 I=0;I<S.Queue.Num()&&Heavy>0&&Light>0&&Falls>0&&Spent<.00035;){
  const auto P=S.Queue[I];
  // Known to wait for room in the solver: it must not use up the looks of the others.
  // A tilted block that lay still for three seconds stays. Moving it later would look wrong.
  const int32 Taken=Masonry.Num()+ReservedLeaves5;
  if(P.Leans&&P.Age>3.f){S.Queue.RemoveAt(I,1,EAllowShrinking::No);continue;}
  if(P.Leans&&Taken>=Pool13-5*Settle9::Keep||P.Bare&&Taken>=Pool13-2||P.Small&&Taken>=Pool13-4*Settle9::Keep){++I;continue;}
  auto* B=P.Batch.Get();
  const int32 Item=B&&B->GetStaticMesh()?Settle9::Find(B,P.Tx):INDEX_NONE;
  if(Item==INDEX_NONE){S.Queue.RemoveAt(I,1,EAllowShrinking::No);continue;}
  const bool Solid=Settle9::Blocks(B);
  if(Solid)--Heavy;else --Light;
  const double From=FPlatformTime::Seconds();
  Settle9::FRead Read12;
  auto Verdict=Settle9::Seat(*this,B,Item,P.Tx,Skip,&Read12);
  const bool High12=Solid&&Verdict==Settle9::ESeat::Tipping&&Settle9::Perched(*this,B,Item,P.Tx,Skip);
  Spent+=FPlatformTime::Seconds()-From;
  ++S.Looked;S.LookTime+=FPlatformTime::Seconds()-From;
  const FVector Mid=Settle9::Part(B,P.Tx).GetCenter();
  auto* Known=S.Seats.FindByPredicate([&](const FSettle9::FSeat& T){return FVector::DistSquared(T.P,Mid)<FMath::Square(90.);});
  // A tilted piece gets one more chance after a transfer or when something next to it left.
  // The solver put it back in the same place: it is wedged and may stay.
  const bool Tilted=Verdict==Settle9::ESeat::Tipping;
  // Nobody can tell a tilt from forty metres. What hangs free is let go everywhere.
  if(High12?Known&&Known->Tries>3:
     Tilted&&(!P.Tips||P.Age>3.f||FVector::DistSquared(Mid,Eye)>FMath::Square(4000.))||Known&&Known->Tries>(Tilted?0:2))Verdict=Settle9::ESeat::Firm;
  if(Verdict==Settle9::ESeat::Firm){S.Queue.RemoveAt(I,1,EAllowShrinking::No);continue;}
  const bool Bare=Solid&&Verdict==Settle9::ESeat::Floating;
  if(Masonry.Num()+ReservedLeaves5>=Pool13-(Bare?2:Solid?5*Settle9::Keep:4*Settle9::Keep)){S.Queue[I].Bare=Bare;S.Queue[I].Leans=Solid&&!Bare;S.Queue[I].Small=!Solid;++I;continue;}
  const FBox Was=Settle9::Part(B,P.Tx);
  FVector Push12=P.V;
  if(High12){
   // Away from what it hangs on: the way it would tip, and never into the wall behind it.
   FVector2D Way12=Read12.Feet?FVector2D(Mid)-Read12.Mean:FVector2D::ZeroVector;
   if(FMath::Abs(Mid.Y)>300.&&FMath::Abs(Mid.Y)<1100.)Way12=FVector2D(Way12.X*.3,-FMath::Sign(Mid.Y)*FMath::Max(30.,FMath::Abs(Way12.Y)));
   Push12=FVector(Way12.GetSafeNormal()*(150.+110.*(Known?Known->Tries:0)),-40.);
  }
  if(!Release9(B,Item,Push12)){S.Queue.RemoveAt(I,1,EAllowShrinking::No);continue;}
  S.Queue.RemoveAt(I,1,EAllowShrinking::No);
  if(!Known)Known=&S.Seats.Add_GetRef({Mid,0});
  ++Known->Tries;
  --Falls;
  if(!Solid)++S.Chips;else if(Verdict==Settle9::ESeat::Tipping)++S.Tipped;else ++S.Freed;
  // Whatever lay on this one is next. A tilted piece does not start a chain of its own kind.
  if(Bare)Loosen9(Was);else if(Solid)S.Soft.Add(Was.ExpandBy(FVector(24.,24.,30.)));
 }
}

// Everything at rest without support right now. The proof behind the fix.
FString AZeroRunner::Hanging9(int32& Count) const
{
 Count=0;
 int32 Float=0,Tip=0,Chip=0,All=0,Shard=0,Unread=0,High12=0;
 double Worst=0.;FVector Where=FVector::ZeroVector;
 const auto Skip=Settle9::Skip(*this);
 for(const auto& Ref:Ruins){
  auto* B=Ref.IsValid()?Cast<UInstancedStaticMeshComponent>(Ref->GetRootComponent()):nullptr;
  if(!B||!B->GetStaticMesh()||!B->ComponentHasTag(Settle9::Rubble)||B->ComponentHasTag(Settle9::Dressing))continue;
  const bool Solid=Settle9::Blocks(B);
  for(int32 I=0;I<B->GetInstanceCount();++I){
   FTransform Tx;
   if(!B->GetInstanceTransform(I,Tx,true))continue;
   ++All;
   Settle9::FRead Read;
   const auto V=Settle9::Seat(*this,B,I,Tx,Skip,&Read);
   if(Solid&&!Read.Own)++Unread;
   if(V==Settle9::ESeat::Firm)continue;
   if(!Solid){++Chip;continue;}
   if(V==Settle9::ESeat::Tipping){
    ++Tip;
    if(Settle9::Perched(*this,B,I,Tx,Skip)){++High12;if(High12<4)UE_LOG(LogTemp,Display,TEXT("High12 %s at %s half %s feet %d"),*B->GetStaticMesh()->GetName(),*Tx.GetLocation().ToCompactString(),*Settle9::Part(B,Tx).GetExtent().ToCompactString(),Read.Feet);}
    continue;
   }
   ++Float;
   const FBox P=Settle9::Part(B,Tx);
   static const bool List=FParse::Param(FCommandLine::Get(),TEXT("ZeroLedger9"));
   if(List)UE_LOG(LogTemp,Display,TEXT("Free9 %s at %s half %s underside %.0f feet %d seen %d"),*B->GetStaticMesh()->GetName(),*P.GetCenter().ToCompactString(),*P.GetExtent().ToCompactString(),P.Min.Z,Read.Feet,Read.Seen);
   if(P.GetSize().GetMax()>Worst){Worst=P.GetSize().GetMax();Where=P.GetCenter();}
  }
 }
 for(const auto& Group:GC5)if(auto* C=Group.Component.Get()){
  const auto& Pose=C->GetComponentSpaceTransforms3f();
  if(Pose.Num()!=Group.LocalCentres.Num())continue;
  for(int32 I:Group.Released){
   if(!Pose.IsValidIndex(I))continue;
   const FVector P=C->GetComponentTransform().TransformPosition(FTransform(Pose[I]).TransformPosition(Group.LocalCentres[I]));
   if(P.Z<170.)continue;
   if(!Settle9::Bears(*this,nullptr,INDEX_NONE,P-FVector(0.,0.,12.),P-FVector(0.,0.,160.),Skip))++Shard;
  }
 }
 Count=Float;
 return FString::Printf(TEXT("Hang9 rest %d floating %d tipping %d perched %d chips %d shards %d unread %d widest %.0f at %s freed %d tipped %d grit %d queue %d live %d tail %d look-us %.1f"),
  All,Float,Tip,High12,Chip,Shard,Unread,Worst,*Where.ToCompactString(),Settle9?Settle9->Freed:0,Settle9?Settle9->Tipped:0,Settle9?Settle9->Chips:0,
  Settle9?Settle9->Queue.Num():0,Masonry.Num(),Runout.Num(),Settle9&&Settle9->Looked?1e6*Settle9->LookTime/Settle9->Looked:0.);
}

int32 AZeroRunner::Rounds13() const{return Settle9?Settle9->Rounds:0;}

#if !UE_BUILD_SHIPPING
// R11. Thin long parts of any kind that are drawn over the paving in the plan of a front that is
// gone, with nothing thicker than themselves within reach. It looks at what is drawn, not at tags:
// the bars of the crushed storey hung there for a year because no list knew them.
FString AZeroRunner::Rods11(int32& Count) const
{
 Count=0;
 struct FPiece{const UStaticMeshComponent* C;FTransform Tx;FBox Own;bool Thin;};
 TArray<FPiece> Near;
 TArray<int32> Gone;
 for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&City[I].Down&&!(Topples10&&Topples10->Falling(I)))Gone.Add(I);
 const auto Inside=[&](const FVector& P,double More){
  return Gone.ContainsByPredicate([&](int32 I){
   const auto& B=City[I];
   const FVector L=B.R.UnrotateVector(P-B.P);
   return FMath::Abs(L.X)<500.+More&&L.Y>-260.-More&&L.Y<1150.+More&&P.Z<B.H+500.;
  });
 };
 if(Gone.Num())for(TActorIterator<AActor> It(GetWorld());It;++It){
  if(It->IsHidden())continue;
  TInlineComponentArray<UStaticMeshComponent*> Parts(*It);
  for(const auto* C:Parts){
   if(!C->IsVisible()||C->bHiddenInGame||!C->GetStaticMesh())continue;
   const auto Take=[&](const FTransform& Tx,const FBox& Own){
    if(Tx.GetScale3D().GetAbsMax()<.002||!Inside(Tx.TransformPosition(Own.GetCenter()),700.))return;
    const FVector Size=Own.GetSize()*Tx.GetScale3D().GetAbs();
    const double Long=Size.GetMax(),Least=Size.GetMin(),Middle=Size.X+Size.Y+Size.Z-Long-Least;
    if(Long<14.)return;
    Near.Add({C,Tx,Own,Long>60.&&Middle<14.});
   };
   if(const auto* Many=Cast<UInstancedStaticMeshComponent>(C)){
    const FBox Own=C->GetStaticMesh()->GetBoundingBox();
    for(int32 I=0;I<Many->GetInstanceCount();++I){FTransform Tx;if(Many->GetInstanceTransform(I,Tx,true))Take(Tx,Own);}
   }else Take(C->GetComponentTransform(),C->CalcBounds(FTransform::Identity).GetBox());
  }
 }
 int32 Thin=0;
 FString First;
 for(const auto& A:Near){
  if(!A.Thin||A.C->IsA<USplineMeshComponent>())continue;
  const FVector Mid=A.Tx.TransformPosition(A.Own.GetCenter());
  const FVector Size=A.Own.GetSize()*A.Tx.GetScale3D().GetAbs();
  const FVector Way=A.Tx.GetRotation().RotateVector(Size.X>=Size.GetMax()?FVector::ForwardVector:Size.Y>=Size.GetMax()?FVector::RightVector:FVector::UpVector)*Size.GetMax()*.5;
  if(!Inside(Mid,0.)||FMath::Min(Mid.Z-FMath::Abs(Way.Z),Mid.Z)<PavingZ(Mid)+60.)continue;
  if(Topples10&&Topples10->Scatter.Active.ContainsByPredicate([&](const FScatter10::FBody& F){return FVector::DistSquared(F.P,Mid)<2500.;}))continue;
  ++Thin;
  // Something thick next to it holds it, or another bar right against it.
  double Gap=1.e6;
  const bool Held=Near.ContainsByPredicate([&](const FPiece& B){
   if(&B==&A)return false;
   const FVector Scale=B.Tx.GetScale3D().GetAbs().ComponentMax(FVector(.0001));
   for(int32 J=-8;J<=8;++J){
    const FVector L=B.Tx.InverseTransformPosition(Mid+Way*(J*.125));
    const double Off=((B.Own.GetClosestPointTo(L)-L)*Scale).Size();
    if(!B.Thin||Off<8.)Gap=FMath::Min(Gap,Off);
    if(Off<(B.Thin?6.:14.))return true;
   }
   return false;
  });
  if(Held)continue;
  ++Count;
  if(Count<=6)First+=FString::Printf(TEXT(" [%s/%s at %s long %.0f gap %.0f %s]"),*GetNameSafe(A.C->GetStaticMesh()),*GetNameSafe(A.C->GetMaterial(0)),*Mid.ToCompactString(),Size.GetMax(),Gap,*GetNameSafe(A.C->GetOwner()));
 }
 return FString::Printf(TEXT("Rods11 hanging %d of %d thin, %d drawn parts by %d fallen fronts%s"),Count,Thin,Near.Num(),Gone.Num(),*First);
}
// Every large piece near the lens with its class, pose and verdict.
void AZeroRunner::Ledger9(int32 Tick9) const
{
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("ZeroLedger9"));
 if(!On)return;
 const auto Skip=Settle9::Skip(*this);
 const auto Line=[&](const TCHAR* Kind,const FString& Name,const FBox& Box,const FQuat& Q,double Speed,const FString& Rest){
  if(Box.GetSize().GetMax()<170.||FVector::Dist(Box.GetCenter(),Eye)>4200.)return;
  UE_LOG(LogTemp,Display,TEXT("Ledger9 %d %s %s at %.0f %.0f %.0f half %.0f %.0f %.0f tilt %.0f speed %.0f %s"),Tick9,Kind,*Name,Box.GetCenter().X,Box.GetCenter().Y,Box.GetCenter().Z,
   Box.GetExtent().X,Box.GetExtent().Y,Box.GetExtent().Z,
   FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FMath::Max3(FMath::Abs(Q.GetAxisX().Z),FMath::Abs(Q.GetAxisY().Z),FMath::Abs(Q.GetAxisZ().Z)),0.,1.))),Speed,*Rest);
 };
 for(const auto& Ref:Ruins){
  auto* B=Ref.IsValid()?Cast<UInstancedStaticMeshComponent>(Ref->GetRootComponent()):nullptr;
  if(!B||!B->GetStaticMesh()||!B->ComponentHasTag(Settle9::Rubble)||B->ComponentHasTag(Settle9::Dressing)||!Settle9::Blocks(B))continue;
  for(int32 I=0;I<B->GetInstanceCount();++I){
   FTransform Tx;
   if(!B->GetInstanceTransform(I,Tx,true))continue;
   Settle9::FRead Read;
   const auto V=Settle9::Seat(*this,B,I,Tx,Skip,&Read);
   Line(TEXT("rest"),B->GetStaticMesh()->GetName(),Settle9::Part(B,Tx),Tx.GetRotation(),0.,
    FString::Printf(TEXT("%s own %d seen %d feet %d lean %.0f"),V==Settle9::ESeat::Firm?TEXT("firm"):V==Settle9::ESeat::Tipping?TEXT("tipping"):TEXT("floating"),Read.Own,Read.Seen,Read.Feet,Read.Lean));
  }
 }
 for(const auto& F:Masonry)if(auto* A=F.Model.Get())if(auto* C=Cast<UStaticMeshComponent>(A->GetRootComponent()))
  Line(TEXT("fall"),GetNameSafe(C->GetStaticMesh()),C->Bounds.GetBox(),C->GetComponentQuat(),C->GetPhysicsLinearVelocity().Size(),FString::Printf(TEXT("age %.1f awake %d"),F.Age,int(C->RigidBodyIsAwake())));
 for(const auto& T:Runout)if(auto* A=T.Model.Get())if(auto* C=Cast<UStaticMeshComponent>(A->GetRootComponent()))
  Line(TEXT("tail"),GetNameSafe(C->GetStaticMesh()),C->Bounds.GetBox(),C->GetComponentQuat(),T.Velocity.Size(),TEXT(""));
 for(const auto& Group:GC5)if(auto* C=Group.Component.Get())
  Line(TEXT("cluster"),GetNameSafe(C->GetOwner()),C->Bounds.GetBox(),C->GetComponentQuat(),0.,FString::Printf(TEXT("released %d of %d"),Group.Released.Num(),Group.LocalCentres.Num()));
}
#endif

// A tied bag weighs a few kilos. A running body sends it rolling and keeps its
// pace. The bag stays a live body for the rest of the round.
void AZeroRunner::Shove9(const FVector& Feet,const FVector& Way,double Speed)
{
 if(Way.IsNearlyZero()||Speed<25.)return;
 const FVector Dir=Way.GetSafeNormal2D();
 const auto Near=[&](const FBox& Box){
  const FVector Mid=Box.GetCenter();
  if(Box.Min.Z>Feet.Z+120.||Box.Max.Z<Feet.Z-20.)return false;
  const double Reach=50.+Speed*.05;
  const FVector To=(Mid-Feet)*FVector(1.,1.,0.);
  return Box.ComputeSquaredDistanceToPoint(FVector(Feet.X,Feet.Y,FMath::Clamp(Feet.Z+30.,Box.Min.Z,Box.Max.Z)))<Reach*Reach&&To.Dot(Dir)>-18.;
 };
 const auto Push=[&](UStaticMeshComponent* C,const FVector& Mid){
  FVector Out=((Mid-Feet)*FVector(1.,1.,0.)).GetSafeNormal();
  // Off to the nearer side, so the same bag is not met again at the next step.
  Out=(Dir*.8+Out*.75).GetSafeNormal();
  const double Pace=FMath::Clamp(Speed*1.25,170.,760.);
  C->SetPhysicsLinearVelocity(Out*Pace+FVector(0.,0.,70.+Pace*.16));
  C->SetPhysicsAngularVelocityInDegrees(FVector::CrossProduct(FVector::UpVector,Out)*Pace*.9);
 };
 for(int32 K=Bags9.Num()-1;K>=0;--K){
  auto* A=Bags9[K].Get();
  if(!A){Bags9.RemoveAtSwap(K);continue;}
  auto* C=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
  if(Near(C->Bounds.GetBox())&&C->GetPhysicsLinearVelocity().Dot(Dir)<Speed)Push(C,C->Bounds.Origin);
 }
 for(const auto& Ref:BagGroups){
  auto* Batch=Ref.Get();
  if(!Batch||!Batch->GetStaticMesh())continue;
  for(int32 I=Batch->GetInstanceCount()-1;I>=0;--I){
   FTransform Tx;
   if(!Batch->GetInstanceTransform(I,Tx,true)||FVector::DistSquared2D(Tx.GetLocation(),Feet)>FMath::Square(260.)||
      !Near(Settle9::Part(Batch,Tx)))continue;
   const FString Shape=Batch->GetStaticMesh()->GetName();
   const FVector Size=Batch->GetStaticMesh()->GetBounds().BoxExtent*2.*Tx.GetScale3D().GetAbs();
   if(!Batch->RemoveInstance(I))continue;
   if(GetMovementBaseObject()==Batch)SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
   auto& Entry=RemovedProps.AddDefaulted_GetRef();Entry.Batch=Batch;Entry.Tx=Tx; // The next round puts it back.
   auto* A=Part(Shape,"Kit",Tx.GetLocation(),Size,Tx.Rotator(),true);
   auto* C=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
   C->ComponentTags.AddUnique(TEXT("RefuseBag"));
   C->SetCollisionProfileName(TEXT("PhysicsActor"));
   for(auto Ch:{ECC_Pawn,ECC_Camera})C->SetCollisionResponseToChannel(Ch,ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
   C->SetSimulatePhysics(true);
   C->SetMassOverrideInKg(NAME_None,6.5f);
   C->SetLinearDamping(.75f);C->SetAngularDamping(1.6f);
   Bags9.Add(A);
   Push(C,Tx.TransformPosition(Batch->GetStaticMesh()->GetBounds().Origin));
   if(Settle9)++Settle9->Shoved;
   Cue42("Bag","body_shove",Tx.GetLocation(),.34f);
  }
 }
}

void AZeroRunner::Bodies9()
{
 if(Screen!=EScreen::Run||Crushed)return;
 const auto One=[&](const ACharacter* Who){
  if(!Who)return;
  const auto* Move=Who->GetCharacterMovement();
  const auto* Hull=Who->GetCapsuleComponent();
  if(!Move||!Hull)return;
  // A bag that already stopped the body leaves no speed, only the wish to move.
  FVector Way=Who->GetVelocity();
  const FVector Wish=Move->GetCurrentAcceleration();
  double Speed=Way.Size2D();
  if(Speed<90.&&!Wish.IsNearlyZero()){Way=Wish;Speed=FMath::Max(Speed,220.);}
  Shove9(Who->GetActorLocation()-FVector(0.,0.,Hull->GetScaledCapsuleHalfHeight()),Way,Speed);
 };
 One(this);
 if(Source5)One(Cast<ACharacter>(Source5.Get()));
 if(Versus8&&Rival8&&Rival8->Alive())One(Cast<ACharacter>(Rival8->Driver.Get()));
}
