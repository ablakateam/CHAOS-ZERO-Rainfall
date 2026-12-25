#include "Collection38.h"
#include "Zero.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GeometryCollection/GeometryCollectionActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace Collection38
{
namespace
{
constexpr int Pieces=6;
struct FPair
{
 TWeakObjectPtr<UGeometryCollectionComponent> Group;
 TWeakObjectPtr<UStaticMeshComponent> Cell[Pieces];
 double Elapsed=0.,PrevDt=0.;
 bool Live=false,Done=false;
 int Sample=0,Snap=0;
 bool Early=false,Sent=false,FractureSeen=false;
 bool Active=true,Cluster=false,RelativeMotion=false,Checkpoint=false;
 int RestSamples=0;
 double MaxSpeed=0.,MaxHeightError=0.,MaxPairOffset=0.,MaxRootMotion=0.,MaxShapeChange=0.;
 FTransform InitialRoot;
 FVector PrevGC[Pieces],PrevCell[Pieces];
 FString Status=TEXT("sample,t,cell,native_valid,body_sim,native_mass_kg,cell_mass_kg,root_motion_cm,native_cm_s,cell_cm_s,shape_change_cm\n");
 double Mass[Pieces]={};
 FString Log=TEXT("sample,t,cell,gx,gy,gz,cx,cy,cz,gdrop,cdrop\n");
 FVector FirstGC[Pieces],FirstCell[Pieces];
};

bool Finish(AZeroRunner& G,FPair& Pair,bool OK,const FString& Reason)
{
 const bool Written=FFileHelper::SaveStringToFile(Pair.Log,*(G.Folder/TEXT("collection38.csv")))&&
   FFileHelper::SaveStringToFile(Pair.Status,*(G.Folder/TEXT("native39.csv")));
 if(!Written||!OK)++G.Failures;
 ++G.Checks;
 G.Report+=(OK&&Written?TEXT("PASS "):TEXT("FAIL "))+Reason+TEXT("\n");
 Pair.Done=true;
 return true;
}
}

bool Tick(AZeroRunner& G,float Dt)
{
 static FPair P;
 if(P.Done)return true;
 if(G.Clock<1.8f)return false;
 if(!P.Live){
  const bool ForceBaseline=FParse::Param(FCommandLine::Get(),TEXT("ZeroGC38Original"));
  P.Cluster=FParse::Param(FCommandLine::Get(),TEXT("ZeroGC39Cluster"));
  P.Early=FParse::Param(FCommandLine::Get(),TEXT("ZeroRelease39"));
  if(P.Early&&!P.Cluster)return Finish(G,P,false,TEXT("Early release needs a cluster"));
  if(P.Cluster&&ForceBaseline)return Finish(G,P,false,TEXT("Conflicting collection assets"));
  const FString Asset=ForceBaseline?TEXT("GC38"):P.Cluster?TEXT("GC39Cluster"):TEXT("GC39Box");
  const FString Path=FString::Printf(TEXT("/Game/Zero/Kit/%s.%s"),*Asset,*Asset);
  auto* Rest=LoadObject<UGeometryCollection>(nullptr,*Path,nullptr,LOAD_NoWarn);
  if(!Rest||Rest->GetPathName()!=Path)return Finish(G,P,false,FString(TEXT("Missing exact asset "))+Path);
  G.Free=true;
  G.Start(G.Seed);
  G.Clean=true;
  G.ReviewImpact=true;
  G.ReviewEye=FVector(0.,1090.,404.);
  G.ReviewFocus=FVector(0.,0.,322.);
  FRandomStream Stream(G.Seed);
  // Both stacks use the same initial height, orientation, unit scale and
  // deck. The collection factory rebases its pivot onto the last selection.
  const double Elevation=447.+Stream.FRandRange(0.f,16.f);
  const FVector Origin(-272.+112.,0.,Elevation+112.);
  G.Part(TEXT("Cube"),TEXT("Masonry"),{0.,0.,27.},{1700.,820.,46.},FRotator::ZeroRotator,true);
  auto* Actor=G.GetWorld()->SpawnActor<AGeometryCollectionActor>(Origin,FRotator::ZeroRotator);
  if(!Actor)return Finish(G,P,false,TEXT("GC38 actor unavailable"));
  auto* Collection=Actor->GetGeometryCollectionComponent();
  P.Group=Collection;
  // The actor class normally registers with an assigned rest asset. Our
  // runtime actor initially registered empty. Install the selected six-leaf
  // asset before registering so the physics proxy sees the same state.
  Collection->UnregisterComponent();
  Collection->SetRestCollection(Rest,true);
  Collection->EnableClustering=P.Cluster;
  Collection->ObjectType=EObjectStateTypeEnum::Chaos_Object_Dynamic;
  Collection->bForceUpdateActiveTransforms=true;
  Collection->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
  Collection->SetEnableGravity(true);
  Collection->RegisterComponent();
  Collection->SetSimulatePhysics(true);
  Collection->Activate(true);
  P.InitialRoot=Collection->GetComponentTransform();
  P.Active=Collection->GetRestCollection()==Rest&&Collection->HasValidPhysicsState()&&
   Collection->EnableClustering==P.Cluster&&(!P.Cluster||Collection->GetRootIndex()==Pieces);
  int Effective=0;
  TSet<const void*> Ids;
  for(int K=0;K<Pieces;++K){
   const auto* Object=Collection->GetPhysicsObjectById(K);
   const bool Valid=Object!=nullptr;
   if(Valid)Ids.Add(static_cast<const void*>(Object));
   Effective+=int(Valid);
   if(Valid)Collection->SetAnchoredByIndex(K,false);
   float Mass=0.f;
   FBox Box(ForceInit);
   Collection->GetMassAndExtents(K,Mass,Box);
   P.Mass[K]=Mass;
   P.Active&=Valid&&Mass>0.f&&FMath::IsFinite(Mass);
   G.Report+=FString::Printf(TEXT("38 leaf %d active object %d mass %.5f kg\n"),K,int(Valid),double(Mass));
  }
  P.Active&=Ids.Num()==Pieces;
  if(Effective>0)Collection->ApplyKinematicField(320.f,Origin);
  G.Report+=FString::Printf(TEXT("38 registered with %s, cluster %d, proxy %d, root %d, objects %d/6, gravity %.3f\n"),
    *Rest->GetName(),int(Collection->EnableClustering),int(Collection->HasValidPhysicsState()),
    Collection->GetRootIndex(),Effective,double(G.GetWorld()->GetGravityZ()));
  FFileHelper::SaveStringToFile(Collection->GetDebugInfo(),*(G.Folder/TEXT("collection38-debug.txt")));
  for(int K=0;K<Pieces;++K){
   const FString Label=FString(TEXT("Cell38"))+FString::FromInt(K);
   auto* Shape=G.MeshFor(Label);
   if(!Shape)return Finish(G,P,false,TEXT("Missing matching static mesh"));
   const FVector Pos(272.+112.*(K%3-1),0.,Elevation+112.*(K/3));
   G.Debris(Label,TEXT("Kit"),Pos,Shape->GetBounds().BoxExtent*2.,FRotator::ZeroRotator,FVector::ZeroVector,true);
   auto* C=CastChecked<UStaticMeshComponent>(G.Masonry.Last().Model->GetRootComponent());
   // Isolate the proxy comparison from gameplay density scaling.
   if(P.Mass[K]>0.)C->SetMassOverrideInKg(NAME_None,float(P.Mass[K]),true);
   C->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
   P.Cell[K]=C;
  }
  G.Report+=FString::Printf(TEXT("38 paired seed %d, elevation %.4f, deck height 50, %s left, individual solver cells right\n"),G.Seed,Elevation,*Rest->GetName());
  G.Report+=FString::Printf(TEXT("39 native asset %s distinct ids %d mass frame GetCurrentTransforms MassToLocal\n"),*Path,Ids.Num());
  P.Live=true;
 }
 if(!P.Group.IsValid())return Finish(G,P,false,TEXT("Lost collection"));
 const double Used=P.PrevDt;
 if(P.Sample&&Used<=0.)return Finish(G,P,false,TEXT("Invalid collection interval"));
 P.Elapsed+=Used;
 P.PrevDt=Dt;
 if(P.Cluster){
  if(!P.FractureSeen&&P.Group->IsRootBroken()){
   P.FractureSeen=true;
   G.Report+=FString::Printf(TEXT("39 root broken at %.7f s\n"),P.Elapsed);
   if(P.Early)P.Active&=P.Sent&&P.Elapsed<.75;
  }
  if(P.Early&&!P.Sent&&P.Elapsed>=.35){
   P.Active&=!P.Group->IsRootBroken()&&P.Group->GetRootIndex()==Pieces;
   P.Group->CrumbleCluster(Pieces);
   P.Sent=true;
   G.Report+=FString::Printf(TEXT("39 release requested at %.7f s on root %d\n"),P.Elapsed,Pieces);
  }
 }
 const auto All=P.Group->GetCurrentTransforms();
 if(All.Num()!=Pieces+int(P.Cluster))return Finish(G,P,false,FString::Printf(TEXT("Unexpected collection transform count %d"),All.Num()));
 const FTransform Root=P.Group->GetComponentTransform();
 const double Drift=FVector::Dist(Root.GetLocation(),P.InitialRoot.GetLocation());
 P.MaxRootMotion=FMath::Max(P.MaxRootMotion,Drift);
 P.Active&=Root.Equals(P.InitialRoot,.001)&&P.Group->HasValidPhysicsState();
 P.RelativeMotion|=P.Group->GetIsObjectDynamic()!=0;
 const bool RestWindow=P.Elapsed>=5.75;
 double FrameSpeed=0.;
 if(RestWindow)++P.RestSamples;
 double MinGC=1.e9,MinCell=1.e9;
 for(int K=0;K<Pieces;++K){
  if(!P.Cell[K].IsValid())return Finish(G,P,false,TEXT("Lost comparison body"));
  const FVector B=P.Cell[K]->GetCenterOfMass();
  // UE 5.9 GetCurrentTransforms applies MassToLocal before returning the
  // component-space transform for each leaf. Both points refer to COM.
  const FVector A=Root.TransformPosition(All[K].GetLocation());
  if(A.ContainsNaN()||B.ContainsNaN())return Finish(G,P,false,TEXT("Invalid collection transform"));
  if(!P.Sample){P.FirstGC[K]=A;P.FirstCell[K]=B;}
  const bool Native=P.Group->GetPhysicsObjectById(K)!=nullptr;
  const bool Sim=P.Cell[K]->IsSimulatingPhysics();
  const double MassB=P.Cell[K]->GetMass();
  P.Active&=Native&&Sim&&MassB>0.&&FMath::IsFinite(MassB)&&FMath::Abs(MassB-P.Mass[K])<.01;
  const double SpeedA=P.Sample?FVector::Dist(P.PrevGC[K],A)/Used:0.;
  const double SpeedB=P.Sample?FVector::Dist(P.PrevCell[K],B)/Used:0.;
  FrameSpeed=FMath::Max(FrameSpeed,FMath::Max(SpeedA,SpeedB));
  P.PrevGC[K]=A;
  P.PrevCell[K]=B;
  // A rigid translation or rotation alone leaves pair distances constant.
  const double Shape=K<3?0.:FMath::Abs(FVector::Dist(A,P.PrevGC[K-3])-FVector::Dist(P.FirstGC[K],P.FirstGC[K-3]));
  P.MaxShapeChange=FMath::Max(P.MaxShapeChange,Shape);
  if(RestWindow){
   const double Height=K<3?100.:200.;
   P.MaxHeightError=FMath::Max(P.MaxHeightError,FMath::Max(FMath::Abs(A.Z-Height),FMath::Abs(B.Z-Height)));
   P.MaxSpeed=FMath::Max(P.MaxSpeed,FMath::Max(SpeedA,SpeedB));
   if(K>=3)P.MaxPairOffset=FMath::Max(P.MaxPairOffset,FMath::Max(
      FVector::Dist2D(A,P.PrevGC[K-3]),FVector::Dist2D(B,P.PrevCell[K-3])));
  }
  P.Status+=FString::Printf(TEXT("%d,%.7f,%d,%d,%d,%.5f,%.5f,%.7f,%.7f,%.7f,%.7f\n"),
    P.Sample,P.Elapsed,K,int(Native),int(Sim),P.Mass[K],MassB,Drift,SpeedA,SpeedB,Shape);
  const double DropA=P.FirstGC[K].Z-A.Z,DropB=P.FirstCell[K].Z-B.Z;
  P.Log+=FString::Printf(TEXT("%d,%.7f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),
   P.Sample,P.Elapsed,K,A.X,A.Y,A.Z,B.X,B.Y,B.Z,DropA,DropB);
  MinGC=FMath::Min(MinGC,DropA);
  MinCell=FMath::Min(MinCell,DropB);
 }
 ++P.Sample;
 constexpr double Times[]={.04,.56,.86,1.19,2.25};
 if(P.Snap<5&&P.Elapsed>=Times[P.Snap]){
  G.Report+=FString::Printf(TEXT("Pair%d sample %d t %.5f dynamic %d component Z %.4f, bounds Z %.4f\n"),
    P.Snap,P.Sample-1,P.Elapsed,int(P.Group->GetIsObjectDynamic()),
    P.Group->GetComponentLocation().Z,P.Group->Bounds.Origin.Z);
  FScreenshotRequest::RequestScreenshot(G.Folder/FString::Printf(TEXT("Pair%d.png"),P.Snap),false,false);
  ++P.Snap;
 }
 if(!P.Checkpoint&&P.Elapsed>=2.6){
  P.Checkpoint=true;
  G.Report+=FString::Printf(TEXT("39 checkpoint t %.6f max COM speed %.6f cm/s min drops %.6f %.6f cm\n"),
    P.Elapsed,FrameSpeed,MinGC,MinCell);
 }
 if(P.Elapsed<6.)return false;
 G.Report+=FString::Printf(TEXT("39 active %d dynamic %d stationary-root drift %.6f cm shape change %.6f cm rest samples %d speed %.6f cm/s height error %.6f cm pair offset %.6f cm\n"),
    int(P.Active),int(P.RelativeMotion),P.MaxRootMotion,P.MaxShapeChange,P.RestSamples,P.MaxSpeed,P.MaxHeightError,P.MaxPairOffset);
 const bool Supported=P.RestSamples>=3&&P.MaxHeightError<=5.&&P.MaxSpeed<=2.&&P.MaxPairOffset<100.;
 return Finish(G,P,(!P.Cluster||P.FractureSeen)&&P.Active&&P.RelativeMotion&&P.MaxShapeChange>1.&&Supported&&
   P.Snap==5&&MinGC>200.&&MinCell>200.&&G.Masonry.Num()==Pieces,
   FString::Printf(TEXT("38 paired descent, transforms %d, bodies %d, min GC drop %.4f cm, cell %.4f cm"),All.Num(),G.Masonry.Num(),MinGC,MinCell));
}
}
