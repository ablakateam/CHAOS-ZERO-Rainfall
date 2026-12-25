#include "FractureAsset5.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "FractureEngineMaterials.h"
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionClusteringUtility.h"
#include "GeometryCollection/GeometryCollectionEngineConversion.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "Materials/Material.h"
#include "MeshDescriptionBuilder.h"
#include "Misc/PackageName.h"
#include "PlanarCut.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Voronoi/Voronoi.h"
#include "FractureRebar5.inl"

namespace FractureBake5
{
using FGC=FGeometryCollection;
using FTree=TSharedPtr<FGC,ESPMode::ThreadSafe>;
constexpr TCHAR Folder[]=TEXT("/Game/Zero/GC5/");
constexpr TCHAR Stamp[]=TEXT("RainfallFractureAsset5");
constexpr TCHAR Recipe[]=TEXT("RainfallFractureSites5");
constexpr TCHAR Version[]=TEXT("2");
constexpr const TCHAR* Labels[]={TEXT("Concrete"),TEXT("Metal"),TEXT("Glass"),TEXT("Wood"),TEXT("Panel")};
constexpr double Depth[]={32.,18.,2.5,22.,18.};
constexpr float Density[]={2200.f,6750.f,2450.f,650.f,4700.f};
const FName VolumeName(TEXT("GC5Volume")),CenterName(TEXT("GC5Center"));
const FName RodStart(TEXT("GC5RodStart")),RodEnd(TEXT("GC5RodEnd")),RodExit(TEXT("GC5RodExit"));

static FVector Anchor(int32 Variant)
{
 if(Variant<4)return {0.,0.,.5};
 if(Variant<6)return {.29,0.,.5};
 if(Variant<8)return {0.,.29,.5};
 return {.26,Variant<10?.26:-.26,.5};
}

struct FPiece
{
 double Volume=0.;
 FVector Center=FVector::ZeroVector;
 FBox Box=FBox(ForceInit);
 int32 Depth=0,Outer=0,Inner=0;
};

// Signed tetrahedra in collection space. Hidden geometry retained on a
// fractured ancestor is excluded. Its volume is the sum of its children.
static bool Measure(const FGC& G,TArray<FPiece>& Pieces,int32& Root)
{
 const int32 N=G.Transform.Num();
 if(N<1||N>512)return false;
 Root=INDEX_NONE;
 Pieces.Reset(N);
 Pieces.AddDefaulted(N);
 TArray<int32> Order;
 for(int32 I=0;I<N;++I){
  if(G.Parent[I]==INDEX_NONE){
   if(Root!=INDEX_NONE)return false;
   Root=I;
  }else if(G.Parent[I]<0||G.Parent[I]>=N||!G.Children[G.Parent[I]].Contains(I))return false;
 }
 if(Root==INDEX_NONE)return false;
 Order.Add(Root);
 TArray<FTransform> Local;
 Local.SetNum(N);
 for(int32 J=0;J<Order.Num();++J){
  if(Order.Num()>N)return false;
  const int32 I=Order[J];
  FPiece& P=Pieces[I];
  Local[I]=FTransform(G.Transform[I]);
  if(I!=Root){
   P.Depth=1+Pieces[G.Parent[I]].Depth;
   Local[I]=Local[I]*Local[G.Parent[I]];
  }
  if(G.Children[I].Num()){
   if(!G.IsClustered(I)||G.Children[I].Num()<2)return false;
   auto Children=G.Children[I].Array();
   Children.Sort();
   for(const int32 C:Children){
    if(C<0||C>=N||G.Parent[C]!=I)return false;
    Order.Add(C);
   }
   continue;
  }
  const int32 Geo=G.TransformToGeometryIndex[I];
  if(!G.IsRigid(I)||Geo<0||Geo>=G.FaceStart.Num())return false;
  const int32 First=G.FaceStart[Geo],Last=First+G.FaceCount[Geo];
  if(First<0||Last>G.Indices.Num()||Last-First<4)return false;
  double Signed=0.;
  FVector Weighted=FVector::ZeroVector;
  for(int32 F=First;F<Last;++F){
   FVector V[3];
   for(int32 K=0;K<3;++K){
    const int32 Id=G.Indices[F][K];
    if(Id<0||Id>=G.Vertex.Num()||G.BoneMap[Id]!=I)return false;
    V[K]=Local[I].TransformPosition(FVector(G.Vertex[Id]));
    P.Box+=V[K];
   }
   const double Six=V[0].Dot(V[1].Cross(V[2]));
   Signed+=Six;
   Weighted+=(V[0]+V[1]+V[2])*Six;
   if(G.Internal[F])++P.Inner;else ++P.Outer;
  }
  if(!FMath::IsFinite(Signed)||FMath::Abs(Signed)<.06)return false;
  P.Center=Weighted/(4.*Signed);
  P.Volume=FMath::Abs(Signed)/6.;
  if(P.Center.ContainsNaN()||!P.Box.ExpandBy(.05).IsInsideOrOn(P.Center))return false;
 }
 if(Order.Num()!=N)return false;
 for(int32 J=N-1;J>=0;--J){
  const int32 I=Order[J];
  FPiece& P=Pieces[I];
  if(P.Volume<=0.)return false;
  if(G.Children[I].Num())P.Center/=P.Volume;
  if(I!=Root){
   auto& Parent=Pieces[G.Parent[I]];
   Parent.Volume+=P.Volume;
   Parent.Center+=P.Center*P.Volume;
   Parent.Box+=P.Box;
   Parent.Outer+=P.Outer;
   Parent.Inner+=P.Inner;
  }
 }
 return true;
}

// Clustered sites on the front plane. Glass uses a radial fan, timber
// follows the grain and the folded source panels separate along creases.
// The secondary cuts are confined to selected existing rigid children.
static TArray<FVector> Sites(int32 Family,const FPiece& Piece,FVector Point,int32 Seed)
{
 FRandomStream R(Seed);
 auto Jitter=[&](){return double(R.FRandRange(-1.f,1.f));};
 TArray<FVector> Out;
 const FVector Span=Piece.Box.GetSize();
 const bool Nested=Piece.Depth>0;
 const bool Sheet=Family==1||Family==4;
 Point.Z=Piece.Center.Z;
 if(Sheet||Family==3){
  const int32 Across=Family==1?0:1;
  const int32 Along=1-Across;
  const double Length=Span[Across];
  const double Tilt=(Sheet?.052:.011)*Jitter();
  auto Add=[&](double T){
   FVector P=Point;
   P[Across]+=T*Length;
   P[Along]+=T*Length*Tilt+.002*Length*Jitter();
   P.Z+=.005*Span.Z*Jitter();
   Out.Add(P);
  };
  Add(0.);
  for(const double Sign:{-1.,1.}){
   const double Margin=Sign<0.?Point[Across]-Piece.Box.Min[Across]:Piece.Box.Max[Across]-Point[Across];
   const double Range=Margin/FMath::Max(Length,.01);
   Add(Sign*Range*(.093+.032*Jitter()));
   if(!Nested&&Range>.58)Add(Sign*Range*(.29+.055*Jitter()));
   Add(Sign*Range*(.49+.10*Jitter()));
  }
 }else{
  const bool Glass=Family==2;
  const int32 Rays=Nested?4:Glass?7:5;
  const double Phase=Jitter()*UE_DOUBLE_PI;
  const double Radius=FMath::Min(Span.X,Span.Y);
  Out.Add(Point);
  for(int32 I=0;I<Rays;++I){
   const double Angle=Phase+(I+.10*Jitter())*2.*UE_DOUBLE_PI/Rays;
   const FVector Direction(FMath::Cos(Angle),FMath::Sin(Angle),0.);
   FVector Offset=Direction*(Radius*(.12+.036*Jitter()));
   if(!Glass)Offset.Z=.19*Span.Z*Jitter();
   Out.Add(Point+Offset);
  }
  const int32 Far=Nested?2:Glass?5:4;
  for(int32 I=0;I<Far;++I){
   const double Angle=Phase+(I+.31+.14*Jitter())*2.*UE_DOUBLE_PI/Far;
   const FVector Direction(FMath::Cos(Angle),FMath::Sin(Angle),0.);
   const auto Base=Nested?Piece.Center:Piece.Box.GetCenter();
   const FVector Outer=Base+Span*Direction*(.39+.05*Jitter());
   if((Outer-Point).Size2D()>Radius*.23)Out.Add(Outer);
  }
 }
 return Out;
}

// Compare *measured* sibling geometry, not the number of requested sites.
// Prefer a broad, asymmetric distribution with smaller near-side pieces.
static bool Grade(const FGC& G,const TArray<FPiece>& Parts,int32 Parent,const FVector& Focus,
                  double& CV,double& NearFar)
{
 auto Order=G.Children[Parent].Array();
 if(Order.Num()<3||Order.Num()>17)return false;
 Order.Sort([&](int32 A,int32 B){
  return FVector::DistSquared(Focus,Parts[A].Center)<FVector::DistSquared(Focus,Parts[B].Center);
 });
 const double Mean=Parts[Parent].Volume/Order.Num();
 double Variance=0.,Closer=0.,Farther=0.;
 for(int32 J=0;J<Order.Num();++J){
  const double V=Parts[Order[J]].Volume;
  if(V<FMath::Max(.45,Mean*.006)||V>Parts[Parent].Volume*.88)return false;
  Variance+=FMath::Square(V/Mean-1.);
  if(J<Order.Num()/2)Closer+=V;
  if(J>=Order.Num()-Order.Num()/2)Farther+=V;
 }
 CV=FMath::Sqrt(Variance/Order.Num());
 NearFar=Closer/Farther;
 return CV>=.505&&NearFar<.99;
}

static bool Cut(FTree& Tree,int32 Family,int32 Parent,const FVector& Aim,
                int32 Seed,TArray<FPiece>& Pieces,FString& History)
{
 const auto Before=Pieces[Parent];
 const FVector Focus=Before.Depth?Before.Center:Aim;
 // A cut across the folded-sheet ridges can create thin disconnected slivers.
 // If it fails the volume check, try the perpendicular seam on that same mesh.
 for(int32 Trial=0;Trial<(Family==4?36:12);++Trial){
  const int32 Pick=Seed+Trial*7919;
  const int32 Direction=Family==4 && Trial>=12 ? 1 : Family;
  auto Points=Sites(Direction,Before,Focus,Pick);
  FBox Bounds=Before.Box;
  for(const auto& V:Points)Bounds+=V;
  Bounds=Bounds.ExpandBy(2.);
  FVoronoiDiagram Diagram(Points,Bounds,.1f);
  FPlanarCells Cells(Points,Diagram);
  if(Family==1||Family==4){
   // Shared perturbed cutting faces on the two-skin, dented source.
   // Break up the cut line along its length, keeping the thickness
   // continuous. Both sides use the very same remeshed surface.
   FNoiseSettings Noise;
   Noise.PointSpacing=Before.Depth?2.6f:3.5f;
   Noise.Amplitude=Before.Depth?.42f:.72f;
   Noise.Frequency=.12f;
   Noise.Octaves=2;
   Noise.Persistence=.35f;
   const double Phase=double(Pick%7021);
   const bool AlongY=Direction==1;
   Noise.NoiseOverride=[Phase,AlongY,Strength=double(Noise.Amplitude)](const FVector& P){
    const double D=AlongY?P.Y:P.X;
    const double Offset=Strength*(FMath::PerlinNoise1D(float(D*.124+Phase))+
                        .37*FMath::PerlinNoise1D(float(D*.292+Phase*.637)));
    return AlongY?FVector(Offset,0.,0.):FVector(0.,Offset,0.);
   };
   Cells.InternalSurfaceMaterials.NoiseSettings=MoveTemp(Noise);
  }
  FTree Candidate=MakeShareable(Tree->NewCopy<FGC>());
  if(!Candidate)return false;
  const TArray<int32> Selection={Parent};
  const int32 First=CutMultipleWithPlanarCells(Cells,*Candidate,Selection,0.,0.,Pick,
   FTransform::Identity,true,true,nullptr,FVector::ZeroVector,FIslandSplitSettings(true));
  if(First==INDEX_NONE)continue;
  TArray<FPiece> Measured;
  int32 Root;
  double CV=0.,NearFar=0.;
  if(!Measure(*Candidate,Measured,Root)||!Measured.IsValidIndex(Parent)||
     FMath::Abs(Measured[Parent].Volume/Before.Volume-1.)>.005||
     !Grade(*Candidate,Measured,Parent,Focus,CV,NearFar))continue;
  Tree=MoveTemp(Candidate);
  Pieces=MoveTemp(Measured);
  History+=FString::Printf(TEXT("cut\t%d\t%d\t%.8f\t%.8f"),Parent,Pick,CV,NearFar);
  for(const auto& V:Points)History+=FString::Printf(TEXT("\t%.8f,%.8f,%.8f"),V.X,V.Y,V.Z);
  History+=TEXT("\n");
  return true;
 }
 return false;
}

// Find the actual intersection in the rest mesh before publishing a rod.
// A line between siblings' centres stays in their common convex concrete
// parent. No rod is spawned through the intact outside surface of a slab.
static bool CrossesCut(const FGC& G,int32 Leaf,FVector A,FVector B,FVector& Hit)
{
 const int32 Geo=G.TransformToGeometryIndex[Leaf];
 if(Geo==INDEX_NONE)return false;
 FTransform Frame=FTransform::Identity;
 for(int32 N=Leaf;N!=INDEX_NONE;N=G.Parent[N])Frame=Frame*FTransform(G.Transform[N]);
 const auto P=[&](int32 V){return Frame.TransformPosition(FVector(G.Vertex[V]));};
 for(int32 I=G.FaceStart[Geo];I<G.FaceStart[Geo]+G.FaceCount[Geo];++I){
  if(!G.Internal[I])continue;
  const auto Triangle=G.Indices[I];
  FVector Normal;
  if(FMath::SegmentTriangleIntersection(A,B,P(Triangle.X),P(Triangle.Y),P(Triangle.Z),Hit,Normal)&&
     FMath::Abs(Normal.Dot((B-A).GetSafeNormal()))>.48)return true;
 }
 return false;
}

static bool MakeRods(FGC& G,const TArray<FPiece>& Pieces,int32 Root)
{
 struct FLine
 {
  int32 Leaf,Other;
  FVector From,Seam,To;
  double Score;
 };
 auto& Starts=G.AddAttribute<FVector3f>(RodStart,FGC::TransformGroup);
 auto& Ends=G.AddAttribute<FVector3f>(RodEnd,FGC::TransformGroup);
 auto& Exits=G.AddAttribute<FVector3f>(RodExit,FGC::TransformGroup);
 for(int32 I=0;I<Pieces.Num();++I)Starts[I]=Ends[I]=Exits[I]=FVector3f::ZeroVector;
 int32 Count=0;
 for(int32 Parent=0;Parent<Pieces.Num();++Parent){
  auto Children=G.Children[Parent].Array();
  if(Children.IsEmpty())continue;
  Children.Sort();
  TArray<FLine> Candidates;
  for(const int32 I:Children){
   if(!G.IsRigid(I))continue;
   const auto From=Pieces[I].Center;
   for(const int32 J:Children){
    if(I==J)continue;
    const auto Other=Pieces[J].Center;
    const auto Dir=(Other-From).GetSafeNormal();
    FVector Seam;
    if(FMath::Abs(Dir.Z)>.68||!CrossesCut(G,I,From,Other,Seam))continue;
    const double Embedded=FMath::Min(11.,FVector::Dist(From,Seam)*.9);
    const double Exposed=FMath::Min(28.,FVector::Dist(Seam,Other)*.86);
    if(Embedded<3.||Exposed<6.)continue;
    // Prefer wide face crossings and planes parallel to the slab, then
    // select separated rods to avoid a reciprocal pair on the same seam.
    const double Score=Embedded+Exposed-12.*FMath::Abs(Dir.Z)+
                       9.*FMath::Sqrt(Pieces[I].Volume/Pieces[Parent].Volume);
    Candidates.Add(FLine{I,J,Seam-Dir*Embedded,Seam,Seam+Dir*Exposed,Score});
   }
  }
  Candidates.Sort([](const FLine& A,const FLine& B){return A.Score>B.Score;});
  TArray<FLine> Accepted;
  for(const auto& Line:Candidates){
   if(Accepted.ContainsByPredicate([&](const FLine& A){
    return A.Leaf==Line.Leaf||(A.Leaf==Line.Other&&A.Other==Line.Leaf)||
           FVector::Dist(A.Seam,Line.Seam)<12.;
   }))continue;
   Starts[Line.Leaf]=FVector3f(Line.From);
   Exits[Line.Leaf]=FVector3f(Line.Seam);
   Ends[Line.Leaf]=FVector3f(Line.To);
   Accepted.Add(Line);
   ++Count;
   if(Accepted.Num()==2)break;
  }
  if(Accepted.IsEmpty())return false;
 }
 return Count>=2&&G.Children[Root].Num()>0;
}

static bool Author(UGeometryCollection& Asset,UStaticMesh& Source,int32 Family,int32 Variant,
                   UMaterial* Exterior,UMaterial* Interior,FString& History)
{
 const FVector Size(240.,132.,Depth[Family]);
 const FVector Aim=Anchor(Variant)*Size;
 const FBox Box=Source.GetBoundingBox();
 if(!Box.IsValid||Box.GetSize().GetMin()<=0.)return false;
 const FVector Scale=Size/Box.GetSize();
 const FTransform Frame(FQuat::Identity,-Box.GetCenter()*Scale,Scale);
 FTree Tree=MakeShared<FGC,ESPMode::ThreadSafe>();
 // Append real high-resolution source geometry. The direct geometry overload
 // avoids an auto-instance reference to the intact mesh on every child.
 if(!FGeometryCollectionEngineConversion::AppendStaticMesh(&Source,0,Frame,Tree.Get(),true,false,false,false))
  return false;
 using FM=FFractureEngineMaterials;
 FM::SetMaterialOnAllGeometry(*Tree,FM::ETargetFaces::AllFaces,0);
 Tree->ReindexMaterials();
 TArray<FPiece> Pieces;
 int32 Root;
 if(!Measure(*Tree,Pieces,Root)||Pieces.Num()!=1||
    !Pieces[Root].Box.GetSize().Equals(Size,.05)||!Pieces[Root].Box.GetCenter().IsNearlyZero(.05))return false;
 const double InitialVolume=Pieces[Root].Volume;
 const int32 Seed=506741+Family*114031+Variant*19517;
 History=FString::Printf(TEXT("input\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\n"),
  Size.X,Size.Y,Size.Z,Aim.X/Size.X,Aim.Y/Size.Y,Aim.Z/Size.Z,InitialVolume);
 if(!Cut(Tree,Family,Root,Aim,Seed,Pieces,History))return false;
 // Leave two large cluster targets whenever possible. A repeat can hit
 // either after separation. A failed cut never enters the saved collection.
 TArray<int32> Order=Tree->Children[Root].Array();
 Order.Sort([&](int32 A,int32 B){return Pieces[A].Volume>Pieces[B].Volume;});
 int32 Nested=0;
 for(const int32 Parent:Order){
  if(Nested>=2||Pieces[Parent].Volume<InitialVolume*.045)break;
  if(Cut(Tree,Family,Parent,Aim,Seed+Parent*29033,Pieces,History))++Nested;
 }
 if(!Nested||FMath::Abs(Pieces[Root].Volume/InitialVolume-1.)>.005)return false;
 if(Family==0&&!MakeRods(*Tree,Pieces,Root))return false;
 Tree->AddAttribute<int32>(TEXT("Level"),FGC::TransformGroup)[Root]=0;
 FGeometryCollectionClusteringUtility::UpdateHierarchyLevelOfChildren(Tree.Get(),INDEX_NONE);
 FM::SetMaterialOnAllGeometry(*Tree,FM::ETargetFaces::InternalFaces,1);
 Tree->ReindexMaterials();
 auto& Volumes=Tree->AddAttribute<float>(VolumeName,FGC::TransformGroup);
 auto& Centers=Tree->AddAttribute<FVector3f>(CenterName,FGC::TransformGroup);
 for(int32 I=0;I<Pieces.Num();++I){
  Volumes[I]=float(Pieces[I].Volume);
  Centers[I]=FVector3f(Pieces[I].Center);
 }
 Asset.Modify();
 Asset.Reset();
 Asset.SetGeometryCollection(Tree);
 Asset.Materials={Exterior,Interior};
 Asset.GeometrySource.Reset();
 TArray<TObjectPtr<UMaterialInterface>> SourceMaterials;
 for(int32 I=0;I<FMath::Max(1,Source.GetStaticMaterials().Num());++I)SourceMaterials.Add(Exterior);
 Asset.GeometrySource.Emplace(FSoftObjectPath(&Source),Frame,SourceMaterials);
 Asset.InitializeMaterials(false);
 Asset.bImportCollisionFromSource=false;
 Asset.bStripOnCook=false;
 Asset.bStripRenderDataOnCook=false;
 Asset.EnableClustering=true;
 Asset.MaxClusterLevel=3;
 Asset.DamageModel=EDamageModelTypeEnum::Chaos_Damage_Model_UserDefined_Damage_Threshold;
 Asset.DamageThreshold={100.f,225.f,450.f};
 Asset.bUseSizeSpecificDamageThreshold=false;
 Asset.bUseMaterialDamageModifiers=false;
 Asset.PerClusterOnlyDamageThreshold=false;
 Asset.bMassAsDensity=true;
 Asset.bDensityFromPhysicsMaterial=false;
 Asset.Mass=Density[Family];
 Asset.bRemoveOnMaxSleep=false;
 Asset.SizeSpecificData.Reset();
 Asset.SizeSpecificData.AddDefaulted();
 auto& Shape=Asset.SizeSpecificData[0].CollisionShapes[0];
 Shape.CollisionType=ECollisionTypeEnum::Chaos_Volumetric;
 Shape.ImplicitType=EImplicitTypeEnum::Chaos_Implicit_Convex;
 Asset.InvalidateCollection();
 Asset.UpdateGeometryDependentProperties();
 Asset.CreateSimulationData();
 Asset.RebuildRenderData();
 return !Asset.IsSimulationDataDirty();
}

static FString Inspect(const UGeometryCollection& Asset,UStaticMesh* Source,UMaterial* Exterior,UMaterial* Interior,bool Concrete)
{
 if(!Asset.EnableClustering||Asset.MaxClusterLevel<2||Asset.bStripOnCook||
    Asset.bImportCollisionFromSource||!Asset.bMassAsDensity||Asset.bDensityFromPhysicsMaterial||
    Asset.bUseSizeSpecificDamageThreshold||Asset.bRemoveOnMaxSleep||
    Asset.DamageThreshold!=TArray<float>{100.f,225.f,450.f}||
    Asset.SizeSpecificData.Num()!=1||Asset.SizeSpecificData[0].CollisionShapes.IsEmpty()||
    Asset.SizeSpecificData[0].CollisionShapes[0].ImplicitType!=EImplicitTypeEnum::Chaos_Implicit_Convex||
    Asset.Materials.Num()!=2||Asset.Materials[0]!=Exterior||Asset.Materials[1]!=Interior||
    Asset.GeometrySource.Num()!=1||Asset.GeometrySource[0].SourceGeometryObject!=FSoftObjectPath(Source))return {};
 auto G=Asset.GetGeometryCollection();
 int32 Root;
 TArray<FPiece> Parts;
 if(!G||!Measure(*G,Parts,Root)||Root!=Asset.GetRootIndex()||!Parts[Root].Inner||!Parts[Root].Outer)return {};
 const auto* Volume=G->FindAttribute<float>(VolumeName,FGC::TransformGroup);
 const auto* Center=G->FindAttribute<FVector3f>(CenterName,FGC::TransformGroup);
 const auto* Level=G->FindAttribute<int32>(TEXT("Level"),FGC::TransformGroup);
 if(!Volume||!Center||!Level)return {};
 const auto* Starts=G->FindAttribute<FVector3f>(RodStart,FGC::TransformGroup);
 const auto* Ends=G->FindAttribute<FVector3f>(RodEnd,FGC::TransformGroup);
 const auto* Exits=G->FindAttribute<FVector3f>(RodExit,FGC::TransformGroup);
 if(Concrete&&(!Starts||!Ends||!Exits))return {};
 const auto* UV=G->FindUVLayer(0);
 if(!UV||UV->Num()!=G->Vertex.Num())return {};
 int32 Mapped[2]={0,0};
 for(int32 F=0;F<G->MaterialID.Num();++F){
  const int32 Slot=G->Internal[F]?1:0;
  if(G->MaterialID[F]!=Slot)return {};
  const auto T=G->Indices[F];
  const FVector2f U=(*UV)[T.Y]-(*UV)[T.X],V=(*UV)[T.Z]-(*UV)[T.X];
  const double Area=double(U.X)*V.Y-double(U.Y)*V.X;
  if(!FMath::IsFinite(Area))return {};
  if(FMath::Abs(Area)>1.e-12)++Mapped[Slot];
 }
 if(!Mapped[0]||!Mapped[1])return {};
 FString Result=FString::Printf(TEXT("uv\t%d\t%d\t%d\n"),Mapped[0],Mapped[1],G->MaterialID.Num());
 int32 MaxLevel=0;
 for(int32 I=0;I<Parts.Num();++I){
  const auto& Part=Parts[I];
  if((*Level)[I]!=Part.Depth||!FMath::IsNearlyEqual(double((*Volume)[I])/Part.Volume,1.,.0001)||
     !FVector((*Center)[I]).Equals(Part.Center,.002))return {};
  MaxLevel=FMath::Max(MaxLevel,Part.Depth);
  Result+=FString::Printf(TEXT("node\t%d\t%d\t%d\t%.9f\t%.9f\t%.9f\t%.9f\t%.12f\t%d\t%d"),
   I,Part.Depth,G->Parent[I],Part.Center.X,Part.Center.Y,Part.Center.Z,Part.Volume,
   Part.Volume/Parts[Root].Volume,Part.Outer,Part.Inner);
  auto Children=G->Children[I].Array();
  Children.Sort();
  for(const int32 Child:Children)Result+=FString::Printf(TEXT("\t%d"),Child);
  Result+=TEXT("\n");
  if(Concrete&&!(*Starts)[I].Equals((*Ends)[I],.001f)){
   const FVector A{(*Starts)[I]},B{(*Ends)[I]},C{(*Exits)[I]};
   FVector Measured;
   if(!Children.IsEmpty()||!CrossesCut(*G,I,A,B,Measured)||!Measured.Equals(C,.01)||
      FVector::Dist(A,C)<2.99||FVector::Dist(C,B)<5.99)return {};
   Result+=FString::Printf(TEXT("rod\t%d\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\n"),
    I,A.X,A.Y,A.Z,C.X,C.Y,C.Z,B.X,B.Y,B.Z);
  }
 }
 return MaxLevel>=2?Result:FString();
}
}

FString UFractureAsset5::BakeCollection(int32 Family,int32 Variant,UStaticMesh* Source,
                                       UMaterial* Exterior,UMaterial* Interior,bool VerifyOnly)
{
 using namespace FractureBake5;
 if(!IsRunningCommandlet()||Family<0||Family>=5||Variant<0||Variant>=12||!Source||
    !Exterior||!Interior||Exterior==Interior)return {};
 for(const UMaterial* Mat:{Exterior,Interior}){
  if(!Mat->GetOutermost()->GetName().StartsWith(Folder)||!Mat->GetUsageByFlag(MATUSAGE_GeometryCollections))return {};
 }
 const FString Name=FString::Printf(TEXT("GC5_%s_%02d"),Labels[Family],Variant);
 const FString Path=FString(Folder)+Name;
 const FString ObjectPath=Path+TEXT(".")+Name;
 const bool NewAsset=!FPackageName::DoesPackageExist(Path);
 UGeometryCollection* Asset=nullptr;
 if(NewAsset){
  if(VerifyOnly||FindObject<UObject>(nullptr,*ObjectPath))return {};
  UPackage* NewPackage=CreatePackage(*Path);
  Asset=NewObject<UGeometryCollection>(NewPackage,*Name,RF_Public|RF_Standalone|RF_Transactional);
 }else{
  Asset=LoadObject<UGeometryCollection>(nullptr,*ObjectPath);
  if(!Asset||Asset->GetPathName()!=ObjectPath||
     Asset->GetOutermost()->GetMetaData().GetValue(Asset,Stamp)!=Version)return {};
 }
 if(!Asset)return {};
 auto* Package=Asset->GetOutermost();
 FString History;
 if(!VerifyOnly){
  if(!Author(*Asset,*Source,Family,Variant,Exterior,Interior,History)){
   UE_LOG(LogTemp,Error,TEXT("GC5 %s could not author a valid hierarchy. %s"),*Name,*History);
   return {};
  }
  Package->GetMetaData().SetValue(Asset,Stamp,Version);
  Package->GetMetaData().SetValue(Asset,Recipe,*History);
 }else History=Package->GetMetaData().GetValue(Asset,Recipe);
 const FString Stats=Inspect(*Asset,Source,Exterior,Interior,Family==0);
 if(Stats.IsEmpty()||History.IsEmpty()){
  UE_LOG(LogTemp,Error,TEXT("GC5 %s failed geometry, material, metric or hierarchy checks"),*Name);
  return {};
 }
 if(!VerifyOnly){
  if(NewAsset)FAssetRegistryModule::AssetCreated(Asset);
  Package->MarkPackageDirty();
  const FString Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
  FSavePackageArgs Save;
  Save.TopLevelFlags=RF_Public|RF_Standalone;
  if(!UPackage::SavePackage(Package,Asset,*Filename,Save)||!FPackageName::DoesPackageExist(Path))return {};
 }
 UE_LOG(LogTemp,Display,TEXT("GC5 %s verify=%d transforms=%d"),*Name,int32(VerifyOnly),Asset->GetGeometryCollection()->Transform.Num());
 return History+Stats;
}
#endif
