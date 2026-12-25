#include "Zero.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Misc/FileHelper.h"
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsProxy/GeometryCollectionPhysicsProxy.h"
#include "Dynamics37.inl"
#include "Contact41.inl"

namespace LiveFracture5 {
// Leave at least 24 body slots for new large sections even if all cells wake.
constexpr int32 LeafLimit=80;
constexpr int32 HistoryLimit=192;
constexpr int32 RodLimit=12;
constexpr int32 RodsPerStrike=3;
const TCHAR* Family(int32 Surface)
{
 switch(Surface){
  case 1:return TEXT("Metal");
  case 2:return TEXT("Glass");
  case 4:return TEXT("Wood");
  case 7:return TEXT("Panel");
  default:return TEXT("Concrete");
 }
}

double Load(int32 ToolIndex,double Speed)
{
 // Dimensionless energy calibrated to Rainfall's four gameplay speed curves.
 constexpr double Weight[]={1.,.32,.92,.46};
 return FMath::Clamp(Speed*Speed*Weight[FMath::Clamp(ToolIndex,0,3)]/3200000.,.0,1.5);
}

struct FLayout
{
 FTransform Placement;
 int32 Variant=0;
 double Span=0.;
};

FLayout Layout(int32 Surface,const FVector& Centre,const FVector& Size,const FQuat& Rotation,
               const FVector& Point,const FVector& Normal,FRandomStream& Random)
{
 // Only permute and reverse pairs of axes. No negative scale or shear.
 const FVector Local=Rotation.UnrotateVector(Normal);
 int32 Z=0;
 for(int32 I=1;I<3;++I)if(FMath::Abs(Local[I])>FMath::Abs(Local[Z]))Z=I;
 int32 X=(Z+1)%3,Y=(Z+2)%3;
 if(Size[Y]>Size[X])::Swap(X,Y);
 FVector Along=FVector::ZeroVector,Out=FVector::ZeroVector;
 Along[X]=1.;Out[Z]=Local[Z]<0.?-1.:1.;
 FQuat Facing=(Rotation*FRotationMatrix::MakeFromXZ(Along,Out).ToQuat()).GetNormalized();
 // All 12 cooked hierarchies share normalized bounds across sizes.
 // A thin panel hit edge-on should not become a thick blue glass brick.
 if(Surface==2&&Size.GetMin()<Size[Z]){
  Z=Size.GetMin()==Size.X?0:Size.GetMin()==Size.Y?1:2;
  X=(Z+1)%3;Y=(Z+2)%3;
  if(Size[Y]>Size[X])::Swap(X,Y);
  Along=Out=FVector::ZeroVector;Along[X]=1.;Out[Z]=Local[Z]<0.?-1.:1.;
  Facing=(Rotation*FRotationMatrix::MakeFromXZ(Along,Out).ToQuat()).GetNormalized();
 }
 const FVector Dimensions(Size[X],Size[Y],Size[Z]);
 const FVector Hit=Facing.UnrotateVector(Point-Centre)/Dimensions;
 // Match the nearest authored concentration on the struck face before
 // picking a seed. A half-turn preserves both winding and the visible side.
 const FVector2D Zones[]={{0,0},{.29,0},{0,.29},{.26,.26},{.26,-.26}};
 int32 Zone=0;bool Flip=false;
 double Best=UE_BIG_NUMBER;
 for(int32 I=0;I<5;++I)for(int32 Sign:{1,-1}){
  const double D=(FVector2D(Hit.X,Hit.Y)-Zones[I]*double(Sign)).SizeSquared();
  if(D<Best){Best=D;Zone=I;Flip=Sign<0;}
 }
 if(!Zone)Flip=Random.RandRange(0,1)!=0;
 if(Flip)Facing=Facing*FQuat(FVector::UpVector,PI);
 const int32 Variant=Zone?2+Zone*2+Random.RandRange(0,1):Random.RandRange(0,3);
 const double Depth=Surface==2?2.5:Surface==4?22.:Surface==0?32.:18.;
 const FVector Scale=Dimensions/FVector(240.,132.,Depth);
 // The front face covers a range of contacts. Reject a reversed falloff
 // at the actual contact, including on nonuniformly scaled props. Prefer
 // the original random variant and lazy-load alternatives only if needed.
 // A paired face reversal mirrors the pattern as seen on the surface
 // while retaining positive scale, face winding and Chaos mass.
 FRandomStream Mirror(Random.GetCurrentSeed()^0x4531a393);
 if(Zone<=1&&Mirror.RandRange(0,1))Facing=Facing*FQuat(FVector::ForwardVector,PI);
 const int Start=Zone?2+Zone*2:0,Count=Zone?2:4;
 const FLayout Original{FTransform(Facing,Centre,Scale),Variant,Dimensions.X};
 for(int Offset=0;Offset<Count;++Offset){
  const int Pick=Start+(Variant-Start+Offset)%Count;
  const FString Name=FString::Printf(TEXT("GC5_%s_%02d"),Family(Surface),Pick);
  const auto* Asset=LoadObject<UGeometryCollection>(nullptr,*FString::Printf(TEXT("/Game/Zero/GC5/%s.%s"),*Name,*Name));
  if(!Asset||!Asset->GetGeometryCollection())continue;
  const auto Tree=Asset->GetGeometryCollection();
  const auto* Centres=Tree->FindAttribute<FVector3f>(TEXT("GC5Center"),FGeometryCollection::TransformGroup);
  const auto* Weights=Tree->FindAttribute<float>(TEXT("GC5Volume"),FGeometryCollection::TransformGroup);
  if(!Centres||!Weights||!Tree->Children.IsValidIndex(Asset->GetRootIndex()))continue;
  for(int Turn=0;Turn<(Zone?1:2);++Turn){
   const FTransform Placement(Turn?Facing*FQuat(FVector::UpVector,PI):Facing,Centre,Scale);
   auto Children=Tree->Children[Asset->GetRootIndex()].Array();
   Children.Sort([&](int A,int B){
    return FVector::DistSquared(Placement.TransformPosition(FVector((*Centres)[A])),Point)<
           FVector::DistSquared(Placement.TransformPosition(FVector((*Centres)[B])),Point);
   });
   const int Mid=Children.Num()/2;
   if(!Mid)continue;
   TArray<float,TInlineAllocator<12>> Near,Far;
   double Difference=0.;
   for(int K=0;K<Mid;++K){
    Near.Add((*Weights)[Children[K]]);
    Far.Add((*Weights)[Children[Children.Num()-1-K]]);
    Difference+=Far.Last()-Near.Last();
   }
   Near.Sort();Far.Sort();
   if(Difference>0.&&Near[Mid/2]+Near[(Mid-1)/2]<Far[Mid/2]+Far[(Mid-1)/2])
    return {Placement,Pick,Dimensions.X};
  }
 }
 return Original;
}

bool Prepare(FCluster5& State,AZeroRunner& Game,const FLayout& Layout5,int32 Surface,double Mass,
             const FVector& Linear,const FVector& Angular,double Energy)
{
 const FString Name=FString::Printf(TEXT("GC5_%s_%02d"),Family(Surface),Layout5.Variant);
 const FString Path=FString::Printf(TEXT("/Game/Zero/GC5/%s.%s"),*Name,*Name);
 const auto* Asset=LoadObject<UGeometryCollection>(nullptr,*Path);
 if(!Asset||!Asset->GetGeometryCollection()||!Game.GetWorld()||!Game.GetWorld()->GetPhysicsScene())return false;
 const auto Data=Asset->GetGeometryCollection();
 const auto* Volumes=Data->FindAttribute<float>(TEXT("GC5Volume"),FGeometryCollection::TransformGroup);
 const auto* Centres=Data->FindAttribute<FVector3f>(TEXT("GC5Center"),FGeometryCollection::TransformGroup);
 const auto* Starts=Data->FindAttribute<FVector3f>(TEXT("GC5RodStart"),FGeometryCollection::TransformGroup);
 const auto* Ends=Data->FindAttribute<FVector3f>(TEXT("GC5RodEnd"),FGeometryCollection::TransformGroup);
 const auto* Seams=Data->FindAttribute<FVector3f>(TEXT("GC5RodExit"),FGeometryCollection::TransformGroup);
 const int32 Root=Asset->GetRootIndex();
 if(!Volumes||!Centres||!Volumes->IsValidIndex(Root)||!Centres->IsValidIndex(Root)
    ||Volumes->Num()!=Data->Parent.Num()||Centres->Num()!=Data->Parent.Num()||
    !FMath::IsFinite(Mass)||Mass<=0.||Linear.ContainsNaN()||Angular.ContainsNaN())return false;
 int32 Leaves=0;
 for(int32 I=0;I<Data->Parent.Num();++I){
  if((*Centres)[I].ContainsNaN()||!FMath::IsFinite((*Volumes)[I])||(*Volumes)[I]<=0.f)return false;
  if(Data->Children[I].IsEmpty())++Leaves;
 }
 if(Leaves<2||Data->Children[Root].Num()<2||Game.ReservedLeaves5+Leaves>LeafLimit)return false;
 if(Surface==0){
  if(!Starts||!Ends||!Seams||Starts->Num()!=Data->Parent.Num()||
     Ends->Num()!=Data->Parent.Num()||Seams->Num()!=Data->Parent.Num())return false;
  if(!Game.GCRebarMesh5)Game.GCRebarMesh5=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Zero/GC5/SM_GC5_Rebar.SM_GC5_Rebar"));
  if(!Game.GCRebarMesh5)return false;
 }
 AActor* Actor=Game.GetWorld()->SpawnActor<AActor>();
 if(!Actor)return false;
 auto* C=NewObject<UGeometryCollectionComponent>(Actor);
 Actor->SetRootComponent(C);
 C->SetMobility(EComponentMobility::Movable);
 C->SetCanEverAffectNavigation(false);
 C->SetWorldTransform(Layout5.Placement);
 C->SetRestCollection(Asset);
 C->EnableClustering=true;
 C->MaxClusterLevel=8;
 C->MaxSimulatedLevel=8;
 C->SetCollisionProfileName(TEXT("PhysicsActor"));
 C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 C->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 C->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 C->SetGenerateOverlapEvents(false);
 C->CanCharacterStepUpOn=ECB_No;
 C->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Decrease,1.f));
 C->SetUseStaticMeshCollisionForTraces(false);
 C->SetEnableDamageFromCollision(false);
 C->InitialLinearVelocity=Linear;
 C->InitialAngularVelocity=Angular;
 const float Strength=float(FMath::Clamp(1.12-.18*Energy,.84,1.12));
 C->SetDamageThreshold({100.f*Strength,225.f*Strength,450.f*Strength});
 C->ComponentTags.Add(TEXT("Rubble"));
 C->ComponentTags.Add(TEXT("PersistentLarge"));
 C->ComponentTags.Add(TEXT("GC5"));
 if(Surface==7)C->ComponentTags.Add(TEXT("ElectricalPanel5"));
 // Per-leaf UV0 follows the rigid transform. A projected material from
 // the old component would swim across independently rotating leaves.
 if(Asset->Materials.Num()!=2||!Asset->Materials[0]||!Asset->Materials[1]||
    C->GetMaterial(0)!=Asset->Materials[0]||C->GetMaterial(1)!=Asset->Materials[1]){
  Actor->Destroy();return false;
 }
 State.Exterior=C->GetMaterial(0)->GetFName();
 State.Interior=C->GetMaterial(1)->GetFName();
 const FString Prefix=FString::Printf(TEXT("M_GC5_%s_"),Family(Surface));
 if(State.Exterior!=FName(*(Prefix+TEXT("Surface")))||State.Interior!=FName(*(Prefix+TEXT("Cut")))){
  Actor->Destroy();return false;
 }
 bool Density=false;
 if(Asset->GetMassOrDensity(Density)>0.f&&Density){
  auto* Material=NewObject<UPhysicalMaterial>(C);
  const double Volume=(*Volumes)[Root]*FMath::Abs(Layout5.Placement.GetDeterminant());
  Material->Density=float(1000.*Mass/Volume); // g/cm³
  C->SetPhysMaterialOverride(Material);
  C->SetDensityFromPhysicsMaterial(true);
 }
 C->SetNotifyBreaks(true);
 if(Game.Layers5.Ready()&&Surface==0)C->SetNotifyRigidBodyCollision(true);
 C->RegisterComponent();
 // A world may defer physics-state creation until end of frame. The GC
 // setter explicitly requests it when the component has no proxy yet.
 if(C->IsRegistered()&&!C->GetPhysicsProxy())C->SetSimulatePhysics(true);
 // The external root is created synchronously by RegisterObject. The
 // solver creates the PT handles before processing strain commands.
 if(!C->IsRegistered()||!C->IsPhysicsStateCreated()||!C->GetPhysicsProxy()||
    !C->IsCollisionEnabled()||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block||
    C->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||
    !C->GetPhysicsProxy()->GetInitialRootParticle_External()||C->GetRootIndex()!=Root){
  Actor->Destroy();return false;
 }
 const auto& Initial=C->GetComponentSpaceTransforms3f();
 if(Initial.Num()!=Centres->Num()){Actor->Destroy();return false;}
 State.Component=C;
 State.Serial=Game.GC5.Num()+1;
 State.Leaves=Leaves;
 State.Surface=Surface;
 State.Variant=Layout5.Variant;
 State.Span=Layout5.Span;
 State.LocalCentres.Reserve(Initial.Num());
 for(int32 I=0;I<Initial.Num();++I){
  const FTransform Bind(Initial[I]);
  State.LocalCentres.Add(Bind.InverseTransformPosition(FVector((*Centres)[I])));
  if(Surface!=0||!Data->Children[I].IsEmpty())continue;
  const FVector A{(*Starts)[I]},B{(*Ends)[I]},Exit{(*Seams)[I]};
  if(A.ContainsNaN()||B.ContainsNaN()||Exit.ContainsNaN()||
     (A-Exit).SizeSquared()<1.||(B-Exit).SizeSquared()<4.)continue;
  // Keep the anchor fixed even when the tip bends: start 1 cm inside
  // the measured seam and do not deform a long buried part of the bar.
  const FVector Anchor=Exit+(A-Exit).GetSafeNormal();
  const double Length=Layout5.Placement.TransformVector(B-Anchor).Size();
  if(Length<1.)continue;
  FRod5& Rod=State.Rods.AddDefaulted_GetRef();
  Rod.Index=I;
  Rod.Length=Length;
  Rod.Start=Bind.InverseTransformPosition(Anchor);
  Rod.End=Bind.InverseTransformPosition(B);
 }
 if(Surface==0&&State.Rods.IsEmpty()){Actor->Destroy();return false;}
 State.Rods.Sort([](const FRod5& A,const FRod5& B){
  return A.Length>B.Length;
 });
 return true;
}

// Use the leaf pose for both attachment and orientation. A collection
// component alone would leave exposed bars floating at the old root.
FTransform RodPose(const FRod5& Rod,const FTransform& Bone,const FTransform& Parent)
{
 const FVector A=Parent.TransformPosition(Bone.TransformPosition(Rod.Start));
 const FVector B=Parent.TransformPosition(Bone.TransformPosition(Rod.End));
 const FVector Out=Parent.TransformVectorNoScale(Bone.TransformVectorNoScale(Rod.Bend));
 return FTransform(FRotationMatrix::MakeFromXZ(B-A,Out).ToQuat(),A,FVector(Rod.Length/50.));
}

bool ShowRod(FRod5& Rod,UGeometryCollectionComponent& Collection,UStaticMesh& Model,
             const FTransform& Bone,const FStrike5& Hit)
{
 const FTransform Parent=Collection.GetComponentTransform();
 const FVector Anchor=Parent.TransformPosition(Bone.TransformPosition(Rod.Start));
 const FVector Axis=(Parent.TransformPosition(Bone.TransformPosition(Rod.End))-Anchor).GetSafeNormal();
 if(Axis.IsNearlyZero())return false;
 FVector Out=FVector::VectorPlaneProject((Anchor-Hit.Point).GetSafeNormal()-FVector::UpVector*.7,Axis).GetSafeNormal();
 if(Out.IsNearlyZero()){
  FVector Other;
  Axis.FindBestAxisVectors(Out,Other);
 }
 Rod.Bend=Bone.InverseTransformVectorNoScale(Parent.InverseTransformVectorNoScale(Out));
 Rod.Angle=FMath::Clamp(.31f+.00082f*Hit.Strain,.35f,.83f);
 auto* Bar=NewObject<USplineMeshComponent>(Collection.GetOwner());
 Bar->SetMobility(EComponentMobility::Movable);
 Bar->SetupAttachment(&Collection);
 Bar->SetAbsolute(true,true,true);
 Bar->SetCanEverAffectNavigation(false);
 Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Bar->SetCollisionResponseToAllChannels(ECR_Ignore);
 Bar->SetGenerateOverlapEvents(false);
 Bar->SetbNeverNeedsCookedCollisionData(true);
 Bar->SetCastShadow(false);
 Bar->SetStaticMesh(&Model);
 Bar->SetForwardAxis(ESplineMeshAxis::X,false);
 Bar->SetSplineUpDir(FVector::UpVector,false);
 Bar->SetBoundaryMin(0.f,false);
 Bar->SetBoundaryMax(50.f,false);
 // Keep world scale uniform so bending cannot stretch the bar along Z.
 // Only the spline cross sections control diameter.
 const double Thickness=FMath::Clamp(FMath::Sqrt(FMath::Abs(Parent.GetDeterminant())*
    (Rod.End-Rod.Start).Size()/Rod.Length),.45,1.60);
 const double Width=50.*Thickness/Rod.Length;
 Bar->SetStartScale(FVector2D(Width,Width),false);
 Bar->SetEndScale(FVector2D(Width,Width),false);
 const FVector Along(50.,0.,0.);
 Bar->SetStartAndEnd(FVector::ZeroVector,Along,Along,Along,false);
 Bar->SetWorldTransform(RodPose(Rod,Bone,Parent));
 Bar->RegisterComponent();
 if(!Bar->IsRegistered()||Bar->GetStaticMesh()!=&Model||Bar->IsCollisionEnabled()){
  Bar->DestroyComponent();return false;
 }
 Rod.Model=Bar;
 Rod.StrikeFrame=Hit.Frame;
 return true;
}

void FollowRod(FRod5& Rod,const FTransform& Bone,const FTransform& Parent,float Dt)
{
 auto* Bar=Rod.Model.Get();
 if(!Bar)return;
 const FTransform Tx=RodPose(Rod,Bone,Parent);
 if(!Tx.Equals(Bar->GetComponentTransform(),.0001))Bar->SetWorldTransform(Tx);
 if(Rod.Alpha>=1.f||Dt<=0.f)return;
 Rod.Alpha=FMath::Min(1.f,Rod.Alpha+Dt/.21f);
 // Circular-arc endpoints with matched derivatives approximate a constant
 // length bend. The first tangent stays aligned with the embedded bar.
 const double Angle=Rod.Angle*Rod.Alpha*Rod.Alpha*(3.-2.*Rod.Alpha);
 if(Angle<1.e-6)return;
 const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
 Bar->SetStartAndEnd(FVector::ZeroVector,FVector(50.,0.,0.),
    FVector(50.*S/Angle,0.,50.*(1.-C)/Angle),FVector(50.*C,0.,50.*S));
}

// A bent bar may slide on a neighbour while its free end is still well
// above the ground. Use Chaos scene queries, not projected floor height.
static void Scrape(AZeroRunner& G,FRod5& Rod,const FCluster5& Group,UGeometryCollectionComponent& C,
                   const TArray<FTransform3f>& Poses)
{
 auto* Bar=Rod.Model.Get();
 auto* World=C.GetWorld();
 const double Dt=World->GetDeltaSeconds();
 if(!Bar||Dt<=0.)return;
 const FTransform Parent=C.GetComponentTransform(),Tube=Bar->GetComponentTransform();
 constexpr int32 N=FRod5::Intervals;
 FVector Curve[N+1];
 for(int32 K=0;K<=N;++K){
  const double U=double(K)/N;
  Curve[K]=Tube.TransformPosition(FMath::CubicInterp(Bar->GetStartPosition(),Bar->GetStartTangent(),
                            Bar->GetEndPosition(),Bar->GetEndTangent(),U));
 }
 const FVector Tip=Curve[N];
 const auto Emit=[&](const FHitResult& H,int32 Other,double U,const FVector& Previous,
                     const FVector& OtherPrevious,const FVector& Now)->bool{
  const FVector Normal=H.ImpactNormal.GetSafeNormal();
  if(Normal.IsNearlyZero()||H.ImpactPoint.ContainsNaN())return false;
  // The same contact point in both previous material frames. Sliding
  // vanishes under common translation or rotation of the two pieces.
  const double Speed=FVector::VectorPlaneProject(OtherPrevious-Previous,Normal).Size()/Dt;
  if(!FMath::IsFinite(Speed)||Speed<=18.)return false;
  Rod.Scraped=true;
#if !UE_BUILD_SHIPPING
  if(G.Capture&&G.Reel42=="Fracture5"&&!G.Folder.IsEmpty()){
   FString Row=FString::Printf(TEXT("%d,%d,%d,%d,%u,%d,%u,%.9f,%.9f,%.8f"),G.Frame-1,Group.Serial,
     Rod.StrikeFrame,Rod.Index,Bar->GetUniqueID(),Other,H.GetComponent()->GetUniqueID(),U,Dt,Speed);
   Row+=Contact41::XYZ(Now)+Contact41::XYZ(Previous)+Contact41::XYZ(OtherPrevious)+
        Contact41::XYZ(Normal)+Contact41::XYZ(H.ImpactPoint)+TEXT("\n");
   Contact41::Append(G,TEXT("fracture5-scrapes.csv"),
    TEXT("frame,serial,dispatch_frame,index,uid,other,target_uid,u,dt,slip_cm_s,x,y,z,px,py,pz,bx,by,bz,nx,ny,nz,hx,hy,hz\n"),Row);
  }
#endif
  G.Cue42("Metal_Hit","rebar_scrape",H.ImpactPoint,float(FMath::Clamp(.13+.001*Speed,.13,.36)));
  return true;
 };
 if(Rod.SampledTip&&Poses.Num()==Rod.PreviousShards.Num()){
  const FCollisionQueryParams Params(SCENE_QUERY_STAT(ExposedSteel5),false,&G);
  if((Tip-Rod.PreviousTip).SizeSquared2D()>FMath::Square(18.*Dt)){
   FHitResult Hit;
   const double Radius=.8*Tube.GetScale3D().Y*Bar->GetEndScale().X;
   if(World->SweepSingleByObjectType(Hit,Rod.PreviousTip,Tip,FQuat::Identity,
      FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(float(Radius)),Params)&&
      Hit.GetComponent()&&Hit.ImpactNormal.Z>.48&&Emit(Hit,INDEX_NONE,1.,Rod.PreviousTip,Tip,Tip))return;
  }
  bool Moved=false;
  for(int32 K=0;K<=N&&!Moved;++K)Moved=!Curve[K].Equals(Rod.PreviousCurve[K],.0001);
  if(!Moved)for(int32 I:Group.Released)if(Poses.IsValidIndex(I)&&
     !Poses[I].Equals(Rod.PreviousShards[I],.00001f)){Moved=true;break;}
  if(!Moved)return;
  auto& Hits=Rod.ScrapeHits;
  const FCollisionObjectQueryParams Objects(C.GetCollisionObjectType());
  for(int32 K=0;K<N;++K){
   Hits.Reset();
   World->LineTraceMultiByObjectType(Hits,Curve[K],Curve[K+1],Objects,Params);
   for(const FHitResult& H:Hits){
    const int32 I=H.Item;
    if(H.GetComponent()!=&C||I==Rod.Index||!Poses.IsValidIndex(I)||!Group.Released.Contains(I)||
       H.bStartPenetrating||H.Time<=0.f||H.Time>1.f)continue;
    const FVector Prev=FMath::Lerp(Rod.PreviousCurve[K],Rod.PreviousCurve[K+1],double(H.Time));
    const FVector Local=FTransform(Poses[I]).InverseTransformPosition(Parent.InverseTransformPosition(H.ImpactPoint));
    const FVector OtherPrev=Rod.PreviousParent.TransformPosition(FTransform(Rod.PreviousShards[I]).TransformPosition(Local));
    if(Emit(H,I,(K+double(H.Time))/N,Prev,OtherPrev,H.ImpactPoint))return;
   }
  }
 }
 for(int32 K=0;K<=N;++K)Rod.PreviousCurve[K]=Curve[K];
 Rod.PreviousTip=Tip;Rod.SampledTip=true;
 Rod.PreviousParent=Parent;
 Rod.PreviousShards=Poses;
}
}

void AZeroRunner::UpdateGC5(float Dt)
{
 for(FCluster5& Group:GC5){
  if(Group.PendingEffects.IsEmpty()&&!Group.HasRods)continue;
  auto* C=Group.Component.Get();
  if(!C)continue;
  if(Dt==0.f){
   if(!Group.HasRods)continue;
   const auto& Poses=C->GetComponentSpaceTransforms3f();
   for(auto& Rod:Group.Rods)if(Rod.Model.IsValid()&&Poses.IsValidIndex(Rod.Index)){
    LiveFracture5::FollowRod(Rod,FTransform(Poses[Rod.Index]),C->GetComponentTransform(),0.f);
    if(Rod.Scraped||Screen!=EScreen::Run)continue;
    LiveFracture5::Scrape(*this,Rod,Group,*C,Poses);
   }
   continue;
  }
  if(Group.Surface==1||Group.Surface==7){
   for(int32 Entry:Group.PendingEffects){
    if(!GC5Hits.IsValidIndex(Entry))continue;
    auto& Hit=GC5Hits[Entry];
    if(Hit.Serial!=Group.Serial||Hit.SparkFrame!=INDEX_NONE||Hit.Pieces.IsEmpty())continue;
    // FX bounds active emitters and routes its matching sound. Do not
    // count a burst skipped by that budget as an emitted particle system.
    Plumes.RemoveAll([](const auto& P){return !P.IsValid();});
    const int32 PreviousCount=Plumes.Num();
    const bool Panel=Group.Surface==7;
    FX(3,Hit.Point,(Panel?1.1f:.46f)+FMath::Min(.32f,.00049f*Hit.Strain),false,
       Panel?TEXT("panel_grid"):TEXT("metal_spark"));
    if(Plumes.Num()>PreviousCount&&Systems.IsValidIndex(3)){
     auto* Burst=Cast<UNiagaraComponent>(Plumes.Last().Get());
     if(Burst&&Burst->GetAsset()==Systems[3].Get()&&Burst->IsActive()){
      Hit.SparkFrame=Frame;
      if(Panel){
       Flash(Hit.Point,false);
       Layers5.Blast(*this,"Blast_05_Grid",Hit.Point,.68f);
       Cue42("Blast_05_Grid","panel_spark",Hit.Point,.46f);
      }
     }
    }
   }
  }else if(Group.Surface==0&&GCRebarMesh5){
   const auto& Pose=C->GetComponentSpaceTransforms3f();
   if(Pose.Num()!=Group.LocalCentres.Num())continue;
   for(int32 Entry:Group.PendingEffects){
    if(!GC5Hits.IsValidIndex(Entry))continue;
    auto& Hit=GC5Hits[Entry];
    if(Hit.Serial!=Group.Serial)continue;
    for(auto& Rod:Group.Rods){
     if(ActiveRods5>=LiveFracture5::RodLimit||Hit.Rods>=LiveFracture5::RodsPerStrike)break;
     if(Rod.StrikeFrame!=INDEX_NONE||!Pose.IsValidIndex(Rod.Index)||
        !Hit.Pieces.ContainsByPredicate([&](const FShard5& P){return P.bLeaf&&P.Index==Rod.Index;}))continue;
     if(LiveFracture5::ShowRod(Rod,*C,*GCRebarMesh5.Get(),FTransform(Pose[Rod.Index]),Hit)){
      ++Hit.Rods;++ActiveRods5;Group.HasRods=true;
      if(Hit.Rods==1)Cue42("Metal_Hit","rebar_bend",Rod.Model->GetComponentLocation(),.36f);
     }
    }
   }
   for(auto& Rod:Group.Rods)if(Rod.Model.IsValid()&&Pose.IsValidIndex(Rod.Index))
    LiveFracture5::FollowRod(Rod,FTransform(Pose[Rod.Index]),C->GetComponentTransform(),Dt);
  }
  Group.PendingEffects.Reset();
 }
}

void AZeroRunner::ClearGC5()
{
 for(auto& Group:GC5)if(auto* C=Group.Component.Get()){
  C->OnChaosBreakEvent.RemoveDynamic(this,&AZeroRunner::ChaosBreak5);
  C->OnChaosPhysicsCollision.RemoveDynamic(this,&AZeroRunner::LandingGC5);
  if(auto* A=C->GetOwner())A->Destroy();
 }
 GC5.Reset();GC5Hits.Reset();ReservedLeaves5=0;ActiveRods5=0;
}

bool AZeroRunner::GC5RepeatTarget(int32 Serial,FVector& World,int32* Index) const
{
 const auto* Group=GC5.FindByPredicate([Serial](const FCluster5& G){return G.Serial==Serial;});
 auto* C=Group?Group->Component.Get():nullptr;
 if(!C||!C->GetPhysicsProxy()||!C->GetRestCollection())return false;
 const auto Data=C->GetRestCollection()->GetGeometryCollection();
 const auto* Volume=Data->FindAttribute<float>(TEXT("GC5Volume"),FGeometryCollection::TransformGroup);
 const auto& Pose=C->GetComponentSpaceTransforms3f();
 if(!Volume||Pose.Num()!=Group->LocalCentres.Num())return false;
 int32 Best=INDEX_NONE;
 for(int32 I:Group->Released){
  if(Data->Children[I].IsEmpty())continue;
  bool Open=false;
  for(int32 Child:Data->Children[I])if(Group->Released.Contains(Child)){Open=true;break;}
  if(!Open&&(Best==INDEX_NONE||(*Volume)[I]>(*Volume)[Best]))Best=I;
 }
 if(Best==INDEX_NONE)return false;
 if(Index)*Index=Best;
 World=C->GetComponentTransform().TransformPosition(
  FTransform(Pose[Best]).TransformPosition(Group->LocalCentres[Best]));
 return !World.ContainsNaN();
}

void AZeroRunner::LandingGC5(const FChaosPhysicsCollisionInfo& Event)
{
 // The dispatcher may coalesce several leaf contacts. Use its actual
 // point, normal impulse and mass, never a guessed root-centre location.
 if(!Layers5.Ready()||Screen!=EScreen::Run||Crushed||!IsValid(Event.OtherComponent.Get())||
    Event.OtherComponent->IsSimulatingPhysics()||Event.OtherComponent==Event.Component||
    Event.OtherComponent->GetCollisionObjectType()!=ECC_WorldStatic||
    Event.Normal.Z<.52||Event.Location.ContainsNaN()||!FMath::IsFinite(Event.Mass)||Event.Mass<=0.f||
    FMath::Abs(Event.Location.Z-PavingZ(Event.Location))>12.)return;
 const float Speed=float(FMath::Abs(Event.AccumulatedImpulse|Event.Normal)/Event.Mass);
 if(!FMath::IsFinite(Speed)||Speed<125.f)return;
 const auto* Group=GC5.FindByPredicate([&](const FCluster5& Item){return Item.Component.Get()==Event.Component.Get();});
 if(!Group||Group->Surface!=0||Group->Released.IsEmpty())return;
 FSurfaceHit Landing;
 Landing.Birth=float(Group->Time);Landing.Mass=Event.Mass;
 Landing.Surface=Event.Mass>=290.f?EBreakCue::Slab:EBreakCue::Spill;
 ImpactSound(Landing,Event.Location,Speed,true,true);
}

void AZeroRunner::ChaosBreak5(const FChaosBreakEvent& Event)
{
 auto* C=Cast<UGeometryCollectionComponent>(Event.Component.Get());
 auto* Group=C?GC5.FindByPredicate([C](const FCluster5& G){return G.Component.Get()==C;}):nullptr;
 if(!Group||!GC5Hits.IsValidIndex(Group->LastStrike)||!C->GetRestCollection())return;
 auto& Strike5=GC5Hits[Group->LastStrike];
 if(Strike5.Serial!=Group->Serial)return;
 ++Strike5.Events;
 const int32 I=Event.Index;
 const auto Data=C->GetRestCollection()->GetGeometryCollection();
 const auto* Volume=Data->FindAttribute<float>(TEXT("GC5Volume"),FGeometryCollection::TransformGroup);
 if(!Volume||!Group->AtImpact.IsValidIndex(I)||!Volume->IsValidIndex(I)||Data->Parent[I]==INDEX_NONE
   ||Event.Location.ContainsNaN()||!FMath::IsFinite(Event.Mass)||Event.Mass<=0.f||
   Group->Released.Contains(I)||Clock-Group->Time>.5){
  ++Strike5.Unmapped;return;
 }
 FShard5& Child=Strike5.Pieces.AddDefaulted_GetRef();
 Child.Index=I;Child.Parent=Data->Parent[I];Child.bLeaf=Data->Children[I].IsEmpty();
 Child.Volume=(*Volume)[I]*FMath::Abs(C->GetComponentTransform().GetDeterminant());
 Child.Location=Group->AtImpact[I];
 Child.Distance=FVector::Distance(Child.Location,Strike5.Point);
 Child.Mass=Event.Mass;Child.EventLocation=Event.Location;Child.EventFrame=Frame;
 Group->Released.Add(I);++SplitChildren;
 // The old normal velocity translated an entire plate as a single unit.
 // Only a newly unbound rigid receives this once. Keep transport velocity,
 // send a diminishing lateral pulse through the plane and tip it about
 // the fracture edge. Let the solver handle contacts, drag and rest.
 FVector Face=C->GetComponentQuat().GetAxisZ();
 if(Face.Dot(Strike5.Point-C->GetComponentLocation())<0.)Face=-Face;
 const FVector Delta=Child.Location-Strike5.Point;
 const FVector Tangent=FVector::VectorPlaneProject(Delta,Face).GetSafeNormal();
 const double Radius=FMath::Max(1.,double(Strike5.Radius));
 const double Proximity=1./(1.+Child.Distance/Radius);
 // Sheet stock has a lower reference mass than structural chunks.
 const double ReferenceMass=Group->Surface==2?3.1:10.;
 const double Mobility=FMath::Clamp(FMath::Pow(ReferenceMass/FMath::Max(.3,Child.Mass),.29),.55,1.65);
 const double Gain=FMath::Clamp(double(Strike5.Strain)/(Strike5.Item==C->GetRootIndex()?210.:440.),.5,1.5);
 const double Response=FMath::Clamp(Mobility*Proximity*FMath::Sqrt(Gain),.32,1.4);
 const double Across=Group->Surface==2?148.:Group->Surface==4?156.:138.;
 const FVector Tumble=FVector::CrossProduct(Face,Tangent);
 C->ApplyLinearVelocity(I,(Tangent*Across+Face*(64.+48.*Proximity))*Response);
 C->ApplyAngularVelocity(I,Tumble*(Response*(Group->Surface==2?3.6:2.3)));
 // Chaos can deliver more than one batch. Delay scene mutations until
 // AdvanceCity and keep the strike identity across rapid repeat contacts.
 if(Group->Surface==0||Group->Surface==1||Group->Surface==7)
  Group->PendingEffects.AddUnique(Group->LastStrike);
}

bool AZeroRunner::Strain5(FCluster5& Group,int32 Item,FVector Point,FVector Normal,FVector Velocity,int32 ToolIndex)
{
 auto* C=Group.Component.Get();
 if(!C||!C->GetPhysicsProxy()||Item==INDEX_NONE||Point.ContainsNaN()||Normal.ContainsNaN()||
    Velocity.ContainsNaN()||(Item>=0&&!Group.LocalCentres.IsValidIndex(Item)))return false;
 const auto& Pose=C->GetComponentSpaceTransforms3f();
 if(Pose.Num()!=Group.LocalCentres.Num())return false;
 Group.AtImpact.Reset(Pose.Num());
 for(int32 I=0;I<Pose.Num();++I)Group.AtImpact.Add(C->GetComponentTransform().TransformPosition(
  FTransform(Pose[I]).TransformPosition(Group.LocalCentres[I])));
 if(GC5Hits.Num()>=LiveFracture5::HistoryLimit){
  GC5Hits.RemoveAt(0,1,EAllowShrinking::No);
  for(auto& G:GC5){
   if(G.LastStrike!=INDEX_NONE)--G.LastStrike;
   for(int32& Entry:G.PendingEffects)--Entry;
  }
 }
 Group.LastStrike=GC5Hits.AddDefaulted();
 Group.Time=Clock;
 auto& Audit=GC5Hits[Group.LastStrike];
 Audit.Serial=Group.Serial;Audit.Surface=Group.Surface;Audit.Variant=Group.Variant;
 Audit.Frame=Frame;Audit.Item=Item;Audit.Tool=ToolIndex;Audit.Point=Point;
 const double Energy=LiveFracture5::Load(ToolIndex,Velocity.Size());
 const bool First=Group.Hits==0;
 Audit.Strain=float((First?122.:260.)+(First?141.:295.)*Energy);
 // Chaos selects immediate children by centres of mass, not by their
 // nearest face. Include distant large cells at the high end of the curve.
 Audit.Radius=float(FMath::Max(8.,Group.Span*(First?.58:.32)*(1.+.53*Energy)));
 ++Group.Hits;
 // UE encodes temporary internal clusters below -1. Pass the exact Item
 // through instead of remapping a secondary hit to the asset root.
 C->ApplyExternalStrain(Item,Point,Audit.Radius,Energy>.9?1:0,.48f,Audit.Strain);
 C->ApplyBreakingLinearVelocity(Item,Normal*(9.+16.*Energy));
 if(!First)C->ApplyLinearVelocity(Item,Velocity.GetClampedToMaxSize(2600.)*.041);
 return true;
}

// Follow-up contacts are entirely separate from section destruction. No
// section queue, score or combo update is allowed on this path.
bool AZeroRunner::Refracture(const FHitResult& Hit,FVector Incoming,int ToolIndex)
{
 if(auto* GC=Cast<UGeometryCollectionComponent>(Hit.GetComponent())){
  if(Screen!=EScreen::Run)return false;
  auto* Group=GC5.FindByPredicate([GC](const FCluster5& G){return G.Component.Get()==GC;});
  if(!Group||!Strain5(*Group,Hit.Item,Hit.ImpactPoint,Hit.ImpactNormal,Incoming,ToolIndex))return false;
  ++Rebreaks;
  Loosen9(GC->Bounds.GetBox());
  SurfaceContact(Group->Surface,Hit.ImpactPoint,Hit.ImpactNormal,float(Incoming.Size()));
  if(Group->Surface==0)Layers5.Fracture(*this,Hit.ImpactPoint,.38f,"Resplit");
  Cue42("Resplit","refracture",Hit.ImpactPoint,.8f);
  return true;
 }
 auto* C=Cast<UStaticMeshComponent>(Hit.GetComponent());
 if(Screen!=EScreen::Run||!IsValid(C)||!C->GetStaticMesh()||C->ComponentHasTag(TEXT("FixtureVisual33")))return false;
 auto* Batch=Cast<UInstancedStaticMeshComponent>(C);
 auto* Piece=C->GetOwner();
 if(!IsValid(Piece)||Piece->GetRootComponent()!=C)return false;
 int32 BodyIndex=INDEX_NONE,Tail=INDEX_NONE,Bit=INDEX_NONE;
 FTransform Tx;
 bool Solid=false,Counted=false;
 FVector Carry=FVector::ZeroVector,Spin=FVector::ZeroVector;
 if(Batch){
  // An ISM index is only valid for this trace. Never guess by proximity:
  // a neighbouring fragment can occupy nearly the same space in a pile.
  if(!Batch->ComponentHasTag(TEXT("Rubble"))||Hit.Item<0||
     !Batch->GetInstanceTransform(Hit.Item,Tx,true))return false;
  Solid=Batch->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block;
  Counted=Batch->ComponentHasTag(TEXT("PersistentLarge"));
 }else{
  BodyIndex=Masonry.IndexOfByPredicate([Piece](const FFalling& F){return F.Model.Get()==Piece;});
  if(BodyIndex==INDEX_NONE)
   Tail=Runout.IndexOfByPredicate([Piece](const FRunout& F){return F.Model.Get()==Piece;});
  if(Tail==INDEX_NONE&&BodyIndex==INDEX_NONE){
   Bit=Bits.IndexOfByPredicate([Piece](const FBit& F){return F.Model.Get()==Piece;});
   if(Bit==INDEX_NONE)return false;
  }
  Tx=C->GetComponentTransform();
  if(Tail!=INDEX_NONE){
   Carry=Runout[Tail].Velocity;
   Spin=Runout[Tail].Spin;
   Solid=Runout[Tail].Large;
  }else if(BodyIndex!=INDEX_NONE){
   Carry=C->GetPhysicsLinearVelocity();
   Spin=C->GetPhysicsAngularVelocityInRadians();
   Solid=Masonry[BodyIndex].Large;
  }
  Counted=Solid;
 }

 const auto Bounds=C->GetStaticMesh()->GetBounds();
 const FString Shape=C->GetStaticMesh()->GetName();
 const FVector Size=2.*Bounds.BoxExtent*Tx.GetScale3D().GetAbs();
 const FVector Centre=Tx.TransformPosition(Bounds.Origin);
 const bool Wreck=C->ComponentHasTag(TEXT("StreetWreck"));
 const bool Assembly=C->ComponentHasTag(TEXT("StreetAssembly35"));
 const bool Panel=Shape=="Substation03"||C->ComponentHasTag(TEXT("ElectricalPanel5"));
 const bool Kick=Wreck&&!Assembly&&!Panel&&!C->ComponentHasTag(TEXT("Kicked33"));
 const bool Proxy=C->ComponentHasTag(TEXT("RoomProxy33"));
 int Surface=SurfaceOf(Hit);
 if(Shape.StartsWith(TEXT("Rift"))&&!C->ComponentHasTag(TEXT("Girder33")))Surface=0;
 else if(Bit!=INDEX_NONE)Surface=Bits[Bit].Surface;
 const FVector Point=Hit.ImpactPoint;
 const FVector Normal=FVector(Hit.ImpactNormal).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
 if(Incoming.ContainsNaN()||Point.ContainsNaN()||Normal.ContainsNaN()||Tx.ContainsNaN()||
    Carry.ContainsNaN()||Spin.ContainsNaN()||Size.GetMin()<.001)return false;
 // Live and transferred bodies carry an actual Chaos mass. A settled ISM
 // has no per-instance solver body; estimate effective bulk kg per m³.
 const double Density=Surface==4?390.:Surface==1||Panel?325.:Surface==3?65.:Surface==2?2050.:1480.;
 double Mass=Size.X*Size.Y*Size.Z*1.e-6*Density;
 if(Batch&&Batch->NumCustomDataFloats==1&&Batch->PerInstanceSMCustomData.IsValidIndex(Hit.Item)&&
    Batch->PerInstanceSMCustomData[Hit.Item]>0.f)Mass=Batch->PerInstanceSMCustomData[Hit.Item];
 if(BodyIndex!=INDEX_NONE)Mass=C->GetMass();
 else if(Tail!=INDEX_NONE&&Runout[Tail].Acoustics.Mass>0.)Mass=Runout[Tail].Acoustics.Mass;
 const FVector MassCenter38=BodyIndex!=INDEX_NONE?C->GetCenterOfMass():
   Tail!=INDEX_NONE?Tx.TransformPositionNoScale(Runout[Tail].LocalCenter38):Centre;
 const FVector Lever=Point-MassCenter38;
 const FVector Relative=Incoming-Carry-(Spin^Lever);
 const float Speed=float(Relative.Size());
 FVector Push,SpinImpulse;
 Dynamics37::Contact(Push,SpinImpulse,Size,Tx.GetRotation(),Mass,Lever,Normal,Relative);

 // The first follow-up knocks the original wreck loose. A live body keeps
 // its existing contacts and angular momentum. Only a settled or kinematic
 // copy needs to re-enter Chaos, with the very same finish on each slot.
 if(Kick&&BodyIndex!=INDEX_NONE){
  C->ComponentTags.AddUnique(TEXT("Kicked33"));
  C->SetPhysicsLinearVelocity(Push,true);
  C->SetPhysicsAngularVelocityInRadians(SpinImpulse,true);
  Masonry[BodyIndex].Still=0.f;
  ++ReactivatedWrecks;++MovingBreaks;++Rebreaks;
  SurfaceContact(Surface,Point,Normal,Speed);
  return true;
 }
 TArray<UMaterialInterface*,TInlineAllocator<8>> Slots;
 if(Kick)for(int i=0;i<C->GetNumMaterials();++i)Slots.Add(C->GetMaterial(i));
 const bool AssemblyBreak=Shape=="Kei03"||Shape=="Pole03";
 const int32 Kind=Panel?7:Surface==6?1:Surface==1||Surface==2||Surface==3||Surface==4?Surface:0;
 // Keep the original object completely intact until the replacement has
 // a real Chaos proxy. A full budget or bad asset is a rejected swap.
 const bool UseCollection=!Kick&&!AssemblyBreak&&Kind!=3&&(Solid||Size.GetMax()>=56.);
 FCluster5 Replacement;
 if(UseCollection){
  const auto Layout5=LiveFracture5::Layout(Kind,Centre,Size,Tx.GetRotation(),Point,Normal,CityRand);
  if(!LiveFracture5::Prepare(Replacement,*this,Layout5,Kind,Mass,Carry+Push,
       Dynamics37::Safe(Spin+SpinImpulse,24.),LiveFracture5::Load(ToolIndex,Speed))){
   if(BodyIndex!=INDEX_NONE){
    C->SetPhysicsLinearVelocity(Push,true);
    C->SetPhysicsAngularVelocityInRadians(SpinImpulse,true);
    Masonry[BodyIndex].Still=0.f;
   }
   // Strike's ordinary failed-contact path supplies the one impact sound.
   return false;
  }
 }
 if(Batch){
  if(!Batch->RemoveInstance(Hit.Item)){
   if(auto* Spawned=Replacement.Component.Get())Spawned->GetOwner()->Destroy();
   return false;
  }
  if(GetMovementBaseObject()==Batch)SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
  if(Solid)--SettledBlocks;else --SettledDetails;
  Loosen9(Batch->GetStaticMesh()->GetBoundingBox().TransformBy(Tx));
  if(Counted)--RetainedLarge;
  if(Proxy)RemoveFittings(Tx);
 }else{
  // Retire the exact actor before Debris can recycle a solver slot.
  if(BodyIndex!=INDEX_NONE)Masonry.RemoveAtSwap(BodyIndex,1,EAllowShrinking::No);
  if(Tail!=INDEX_NONE)Runout.RemoveAtSwap(Tail,1,EAllowShrinking::No);
  if(Bit!=INDEX_NONE)Bits.RemoveAtSwap(Bit,1,EAllowShrinking::No);
  if(AudioBodies.Remove(C))C->OnComponentHit.RemoveDynamic(this,&AZeroRunner::StructureContact);
  Piece->Destroy();
  ++MovingBreaks;
 }
 if(Counted)++SpentLarge;
 ++Rebreaks;
 if(Kick)SurfaceContact(Surface,Point,Normal,Speed);
 else Cue42("Resplit","refracture",Point,.8f);
 if(Kick){
  const bool Painted=Shape=="Kei03"||Shape=="Yatai03"||Shape=="Salvage03";
  Debris(Shape,Painted?Shape:FString("Kit"),Tx.GetLocation(),Size,Tx.Rotator(),Carry+Push,true);
  auto* Body=CastChecked<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent());
  Body->SetWorldTransform(Tx,false,nullptr,ETeleportType::TeleportPhysics);
  Masonry.Last().Previous=Tx;
  Body->ComponentTags.AddUnique(TEXT("StreetWreck"));
  Body->ComponentTags.AddUnique(TEXT("Kicked33"));
  for(int i=0;i<Slots.Num();++i)Body->SetMaterial(i,Slots[i]);
  Body->SetMassOverrideInKg(NAME_None,float(Mass),true);
  Body->SetPhysicsAngularVelocityInRadians(Dynamics37::Safe(Spin+SpinImpulse,24.));
  if(auto* Info=AudioBodies.Find(Body)){Info->Surface=EBreakCue::Girder;Info->Mass=float(Mass);}
  ++ReactivatedWrecks;
  return true;
 }
 if(AssemblyBreak){
  BreakStreet35(FName(*Shape),Centre,Tx.GetRotation(),Carry+Push,Spin+SpinImpulse,true);
  return true;
 }

 SurfaceContact(Kind,Point,Normal,Speed);
 if(!UseCollection){
  // Paper, fabric and already loose small chips never become concrete.
  if(Solid&&Kind==3)Litter(Point,Carry+Push,3);
  ++ChipsCleared;
  return true;
 }
 if(Kind==4)FX(10,Point+Normal*2.,FMath::Clamp(Speed/2100.f,.36f,1.2f));
 if(Kind==0)Layers5.Fracture(*this,Point,.43f,"Resplit");
 auto& Group=GC5.Add_GetRef(MoveTemp(Replacement));
 auto* Collection=Group.Component.Get();
 Collection->OnChaosBreakEvent.AddDynamic(this,&AZeroRunner::ChaosBreak5);
 if(Layers5.Ready()&&Kind==0)
  Collection->OnChaosPhysicsCollision.AddDynamic(this,&AZeroRunner::LandingGC5);
 ReservedLeaves5+=Group.Leaves;
 LimitFalls5(0);
 PeakFalls=FMath::Max(PeakFalls,Masonry.Num()+ReservedLeaves5);
 return Strain5(Group,Collection->GetRootIndex(),Point,Normal,Relative,ToolIndex);
}

void AZeroRunner::RebreakProof()
{
 // Isolate the specimens above the district, and exercise the same world
 // sweeps and Strike dispatch as a throw, without advancing a physics tick.
 auto Verify=[this](bool OK,const TCHAR* What){
  ++Checks;if(!OK)++Failures;
  Report+=(OK?FString("PASS "):FString("FAIL "))+What+TEXT("\n");
 };
 for(int Hz:{15,30,60,120,144}){
  FVector Velocity(2000.,0.,0.),Position=FVector::ZeroVector;
  const FVector Omega(0.,0.,1.5);
  FQuat RotationTest=FQuat::Identity;
  for(int Sample37=0;Sample37<2*Hz;Sample37++){
   const double Seconds=1./Hz;
   Position+=Dynamics37::Travel(Velocity,Seconds,-980.,true);
   RotationTest=Dynamics37::Rotate(RotationTest,Omega,Seconds);
  }
  const double Expected=1090.+1455.*(1.-FMath::Exp(-14.))/7.;
  Verify(Position.Equals(FVector(Expected,0.,-1960.),.001)&&RotationTest.IsNormalized()&&
         RotationTest.Equals(FQuat(FVector::UpVector,3.),.00001),
         *FString::Printf(TEXT("37 analytic transfer, free fall and spin at %d Hz"),Hz));
 }
 {
  FVector Pushed,Turned;
  Dynamics37::Contact(Pushed,Turned,FVector(100.),FQuat::Identity,4.,FVector(0.,0.,50.),
   FVector::UpVector,FVector(0.,0.,-100.));
  Verify(Pushed.Equals(FVector(0.,0.,-59.),.001)&&Turned.IsNearlyZero(),
         TEXT("37 equal-mass central contact has no spurious angular impulse"));
  Dynamics37::Contact(Pushed,Turned,FVector(100.),FQuat::Identity,4.,FVector(33.,0.,50.),
   FVector::UpVector,FVector(0.,0.,-700.));
  Verify(FMath::Abs(Pushed.Z+311.298711)<.001&&FMath::Abs(Turned.Y-6.163714)<.001,
         TEXT("37 off-axis impulse agrees with oriented box inertia"));
  Dynamics37::Contact(Pushed,Turned,FVector(100.),FQuat::Identity,4.,FVector(33.,0.,50.),
   FVector::UpVector,FVector(0.,0.,100.));
  Verify(Pushed.IsNearlyZero()&&Turned.IsNearlyZero(),TEXT("37 separating contacts add no impulse"));
 }
 auto StrikeOne=[this](UStaticMeshComponent* Expected,FVector At,double Reach){
  if(!IsValid(Expected))return false;
  for(const FVector& Axis:{FVector::UpVector,FVector::ForwardVector,FVector::RightVector}){
   FHitResult H;
   if(GetWorld()->SweepSingleByChannel(H,At+Axis*Reach,At-Axis*Reach,FQuat::Identity,
      ECC_Visibility,FCollisionShape::MakeSphere(5.f),FCollisionQueryParams(NAME_None,false,this))
      &&H.GetComponent()==Expected)return Strike(H,-Axis*1840.);
  }
  return false;
 };
 auto Latest=[this]()->UStaticMeshComponent*{
  if(Masonry.IsEmpty()||!Masonry.Last().Model.IsValid())return nullptr;
  return Cast<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent());
 };
 auto HitChild=[&](FName ExpectedTag,bool Large){
  auto* Child=Latest();
  if(!Child||Masonry.Last().Large!=Large||(!ExpectedTag.IsNone()&&!Child->ComponentHasTag(ExpectedTag)))return false;
  return StrikeOne(Child,Child->Bounds.Origin,Child->Bounds.SphereRadius+32.);
 };
 const int ScoreBefore=Score;
 const FVector P(0,0,7700.);
 const FTransform Target(FQuat::Identity,P,FVector(2.4,1.14,.54));
 const FTransform Neighbour(FQuat::Identity,P+FVector(600,0,0),Target.GetScale3D());
 StampRubble(MeshFor("Cube"),Mat("Masonry"),Target,true);
 StampRubble(MeshFor("Cube"),Mat("Masonry"),Neighbour,true);
 auto* Pair=CastChecked<UInstancedStaticMeshComponent>(Ruins.Last()->GetRootComponent());
 FTransform Other;
 const bool One=Pair->GetInstanceCount()==2&&StrikeOne(Pair,P,140.)&&Pair->GetInstanceCount()==1&&
  Pair->GetInstanceTransform(0,Other,true)&&Other.Equals(Neighbour,.01)&&SettledBlocks==1&&
  GC5.Num()==1&&GC5Hits.Num()==1&&GC5[0].Surface==0&&GC5[0].Component.IsValid();
 Verify(One,TEXT("One struck instance becomes a concrete collection, adjacent solid stays in place"));
 const int32 Leaves=One?GC5[0].Leaves:0;
 Verify(One&&Leaves>=3&&ReservedLeaves5==Leaves&&GC5[0].Component->GetPhysicsProxy()!=nullptr&&
        GC5[0].Component->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block,
        TEXT("Nested collection has a live Chaos proxy, body reserve and player collision"));
 Verify(One&&GC5Hits[0].Item==GC5[0].Component->GetRootIndex()&&GC5Hits[0].Strain>0.f&&
        GC5Hits[0].Radius>0.f&&GC5Hits[0].Pieces.IsEmpty()&&!SplitChildren,
        TEXT("No invented children before solver tick. Fracture5 measures two real contacts per specimen"));
 const FVector AtChip=P+FVector(0,-1100,0);
 StampRubble(MeshFor("Cube"),Mat("Masonry"),FTransform(FQuat::Identity,AtChip,FVector(.18,.14,.11)),false);
 auto* Chip=CastChecked<UInstancedStaticMeshComponent>(Ruins.Last()->GetRootComponent());
 const bool Cleared=Chip->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore&&
  Chip->GetCollisionEnabled()==ECollisionEnabled::QueryOnly&&StrikeOne(Chip,AtChip,32.)&&
  Chip->GetInstanceCount()==0&&!SettledDetails;
 Verify(Cleared&&ChipsCleared==1&&GC5.Num()==1,TEXT("A settled walkable chip clears without another collection"));

 Debris("Kei03","Kei03",P+FVector(0,1100,0),{374,169,187},FRotator::ZeroRotator,FVector::ZeroVector,true);
 auto* Van=Latest();
 bool Kicked=false;
 if(Van){
  Van->ComponentTags.AddUnique(TEXT("StreetWreck"));
  const FTransform Original=Van->GetComponentTransform();
  const FVector At=Van->Bounds.Origin;
  const auto Saved=Masonry.Pop(EAllowShrinking::No);
  SettlePiece(Saved.Model.Get(),true,true);
  auto* Wreck=CastChecked<UInstancedStaticMeshComponent>(Ruins.Last()->GetRootComponent());
  Kicked=StrikeOne(Wreck,At,310.)&&Wreck->GetInstanceCount()==0&&ReactivatedWrecks==1&&
   Latest()&&Latest()->ComponentHasTag(TEXT("Kicked33"))&&Latest()->GetComponentTransform().Equals(Original,.02)&&
   Latest()->GetStaticMesh()==MeshFor("Kei03")&&Latest()->IsSimulatingPhysics();
 }
 Verify(Kicked,TEXT("Settled street wreck re-enters physics intact at contact"));
 const int Prior=Rebreaks;
 Verify(Kicked&&HitChild(TEXT("Kicked33"),true)&&Rebreaks==Prior+1&&ReactivatedWrecks==1,
        TEXT("Second wreck contact creates debris without reassembling the prop"));
 int Active=0;
 for(const auto& F:Masonry)if(F.Large)++Active;
 for(const auto& F:Runout)if(F.Large)++Active;
 Verify(Score==ScoreBefore&&Rebreaks==4&&DetachedLarge-SpentLarge==RetainedLarge+Active,
        TEXT("All follow-ups conserve tracked bodies and grant no score"));
 // Isolate the last wheel and prove its rim and tyre are removed with
 // the collision proxy. A second contact must emit sheet metal, not chips.
 int VehicleParts=0,Wheels=0;
 TSet<FName> BodyPanels;
 double PanelGap=0.;
 FTransform FirstPanel;
 for(const auto& F:Masonry)if(auto* A=F.Model.Get()){
  auto* C=Cast<UStaticMeshComponent>(A->GetRootComponent());
  if(!C||!C->ComponentHasTag("StreetAssembly35"))continue;
  if(C->ComponentHasTag("Girder33")&&!C->GetAttachChildren().IsEmpty()&&F.Large)++VehicleParts;
  if(C->GetStaticMesh()==MeshFor("Cylinder"))++Wheels;
  for(USceneComponent* Node:C->GetAttachChildren()){
   auto* SkinGroup=Cast<UInstancedStaticMeshComponent>(Node);
   if(!SkinGroup||!SkinGroup->GetStaticMesh()||SkinGroup->GetMaterial(0)!=Mat("Kei03"))continue;
   FTransform Joined;
   if(!SkinGroup->GetInstanceTransform(0,Joined,true))continue;
   if(BodyPanels.IsEmpty())FirstPanel=Joined;
   BodyPanels.Add(SkinGroup->GetStaticMesh()->GetFName());
   PanelGap=FMath::Max(PanelGap,FVector::Dist(FirstPanel.GetLocation(),Joined.GetLocation()));
   if(!Joined.GetRotation().Equals(FirstPanel.GetRotation(),.001)||!Joined.GetScale3D().Equals(FVector::OneVector,.001))PanelGap=999.;
  }
 }
 Verify(VehicleParts==11&&Wheels==6,TEXT("Kei floor, roof, nose, doors and six independent wheels"));
 Verify(BodyPanels.Num()==11&&PanelGap<.05,TEXT("All 11 separate painted skins match at break, including axle pivots"));
 bool MetalOnly=false;
 if(Wheels==6&&Latest()&&Latest()->ComponentHasTag("StreetAssembly35")){
  const auto Saved=Masonry.Pop(EAllowShrinking::No);
  SettlePiece(Saved.Model.Get(),true,true);
  auto* WheelBatch=CastChecked<UInstancedStaticMeshComponent>(Ruins.Last()->GetRootComponent());
  FTransform T;
  if(WheelBatch->ComponentHasTag("StreetAssembly35")&&WheelBatch->GetInstanceTransform(0,T,true)){
   FHitResult H;H.Component=WheelBatch;H.Item=0;H.ImpactPoint=T.GetLocation();H.ImpactNormal=FVector::UpVector;
   const int Before=RockHits,Previous=GC5.Num();
   MetalOnly=AdditionalAssemblies35==1&&FixtureDetails>=6&&Strike(H,FVector(0,0,-1300))&&
    RockHits==Before&&AdditionalAssemblies35==0&&FixtureDetails==0&&WheelBatch->GetInstanceCount()==0&&
    GC5.Num()==Previous+1&&Score==ScoreBefore&&GC5.Last().Surface==1&&
    GC5.Last().Exterior==FName(TEXT("M_GC5_Metal_Surface"))&&GC5.Last().Component.IsValid()&&
    GC5.Last().Hits==1;
  }
 }
 Verify(MetalOnly,TEXT("Wheel handoff preserves fittings, then clears them and releases only bent metal"));
 Active=0;
 for(const auto& F:Masonry)if(F.Large)++Active;
 for(const auto& F:Runout)if(F.Large)++Active;
 Verify(DetachedLarge-SpentLarge==RetainedLarge+Active,TEXT("Wheel break preserves tracked solid count"));
 Report+=FString::Printf(TEXT("Rebreaks %d, moving %d, kicked %d, children %d, cleared %d, detached %d, spent %d, retained %d, active %d\n"),
  Rebreaks,MovingBreaks,ReactivatedWrecks,SplitChildren,ChipsCleared,DetachedLarge,SpentLarge,RetainedLarge,Active);
 // Probe each actual cooked hull away from the district. Sample Chaos
 // values before disabling simulation, then compare the transferred state.
 int Passed37=0,Hits37=0;
 double Gap37=0.,VelocityGap37=0.,SpinGap37=0.;
 FString Transfer38=TEXT("cell,mesh_id,mass_kg,com_offset_cm,com_jump_cm,delta_p_kgms,delta_L_kgm2s,KE_before_J,KE_after_J,angular_speed_before,angular_speed_after\n");
 double CenterJump38=0.;
 constexpr int Samples38=18;
 for(int CellIndex=0;CellIndex<Samples38;CellIndex++){
  const FVector At(430.*(CellIndex-9),0.,9100.);
  const FString Name38=CellIndex<12?FString(TEXT("Cell37"))+FString::FromInt(CellIndex):
    FString(TEXT("Cell38"))+FString::FromInt(CellIndex-12);
  Debris(Name38,"Kit",At,{175.,121.,88.},
    FRotator(8.,29.,-6.),{2000.,0.,-290.},true);
  auto* Hull=Latest();
  if(!Hull||Hull->GetStaticMesh()!=MeshFor(Name38))continue;
  const FTransform Original37=Hull->GetComponentTransform();
  const FVector Arrival37=Hull->GetPhysicsLinearVelocity();
  const FVector Angular37=Hull->GetPhysicsAngularVelocityInRadians();
  const FVector Center38=Hull->GetCenterOfMass();
  const FVector Principal38=Hull->GetInertiaTensor();
  const double Mass38=Hull->GetMass();
  const bool Active37=Hull->IsSimulatingPhysics()&&Hull->GetMass()>0.&&Arrival37.X>1900.;
  FHitResult HullHit;
  if(GetWorld()->SweepSingleByChannel(HullHit,At+FVector(0,0,180),At-FVector(0,0,180),
     FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(3.f),FCollisionQueryParams(NAME_None,false,this))&&
     HullHit.GetComponent()==Hull&&!HullHit.bStartPenetrating)++Hits37;
  const auto Sample=Masonry.Pop(EAllowShrinking::No);
  HandOff(Sample.Model.Get(),true);
  if(Runout.IsEmpty()||Runout.Last().Model!=Sample.Model)continue;
  const auto& Moved37=Runout.Last();
  const FVector NewCenter38=Hull->GetComponentTransform().TransformPositionNoScale(Moved37.LocalCenter38);
  const double Jump38=(NewCenter38-Center38).Size();
  CenterJump38=FMath::Max(CenterJump38,Jump38);
  const auto Momentum38=[&](const FVector& W){
   const FQuat Q=Original37.GetRotation();
   return Q.RotateVector(Q.UnrotateVector(W)*Principal38)*.0001;
  };
  const auto Energy38=[&](const FVector& V,const FVector& W){
   return .00005*Mass38*V.SizeSquared()+.5*W.Dot(Momentum38(W));
  };
  Transfer38+=FString::Printf(TEXT("%d,%s,%.5f,%.7f,%.7f,%.7f,%.7f,%.6f,%.6f,%.6f,%.6f\n"),
    CellIndex,*Name38,Mass38,(Center38-Original37.GetLocation()).Size(),Jump38,
    .01*Mass38*(Moved37.Velocity-Arrival37).Size(),(Momentum38(Angular37)-Momentum38(Moved37.Spin)).Size(),
    Energy38(Arrival37,Angular37),Energy38(Moved37.Velocity,Moved37.Spin),Angular37.Size(),Moved37.Spin.Size());
  Gap37=FMath::Max(Gap37,FVector::Dist(Hull->GetComponentLocation(),Original37.GetLocation()));
  VelocityGap37=FMath::Max(VelocityGap37,FVector::Dist(Moved37.Velocity,Arrival37));
  SpinGap37=FMath::Max(SpinGap37,FVector::Dist(Moved37.Spin,Angular37));
  if(Active37&&Hull->GetComponentTransform().Equals(Original37,.001)&&!Hull->IsSimulatingPhysics())++Passed37;
 }
 Verify(Passed37==Samples38&&Hits37==Samples38&&Gap37<.001&&VelocityGap37<.001&&SpinGap37<.001,
  *FString::Printf(TEXT("38 cooked bodies %d/18, sweeps %d/18, transfer gaps %.5f cm %.5f cm/s %.5f rad/s"),
    Passed37,Hits37,Gap37,VelocityGap37,SpinGap37));
 Verify(FFileHelper::SaveStringToFile(Transfer38,*(Folder/TEXT("transfer38.csv")))&&CenterJump38<.001,
   *FString::Printf(TEXT("38 transfer center gap %.7f cm across cooked fixtures"),CenterJump38));
 Start(Seed);
 Verify(Ruins.IsEmpty()&&Masonry.IsEmpty()&&Runout.IsEmpty()&&GC5.IsEmpty()&&GC5Hits.IsEmpty()&&ReservedLeaves5==0&&!Rebreaks&&!SpentLarge&&!SettledBlocks&&!SettledDetails,
        TEXT("Round reset clears all follow-up pieces and counters"));
}
