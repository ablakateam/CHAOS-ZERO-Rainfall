// Offline diagnostic only. Operates on a single explicitly named, freshly
// cloned test asset. The Python editor job saves it after verifying the root.
#if WITH_EDITOR
#include "GeometryCollection/GeometryCollectionObject.h"
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionClusteringUtility.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static FAutoConsoleCommand Author39(TEXT("Zero.BuildCluster39"),
 TEXT("Create a single parent on the six-leaf diagnostic rest asset"),
 FConsoleCommandDelegate::CreateLambda([](){
 if(!FParse::Param(FCommandLine::Get(),TEXT("AuthorCluster39")))return;
 auto* Asset=LoadObject<UGeometryCollection>(nullptr,TEXT("/Game/Zero/Kit/GC39Cluster.GC39Cluster"));
 if(!Asset||!Asset->GetGeometryCollection()||Asset->GetGeometryCollection()->Transform.Num()!=6)return;
 Asset->Modify();
 FGeometryCollectionClusteringUtility::ClusterAllBonesUnderNewRoot(Asset->GetGeometryCollection().Get(),TEXT("Bench39"));
 Asset->InvalidateCollection();
 Asset->PostEditChange();
 Asset->CreateSimulationData();
 Asset->MarkPackageDirty();
 UE_LOG(LogTemp,Display,TEXT("39 cluster transforms %d root %d"),Asset->GetGeometryCollection()->Transform.Num(),Asset->GetRootIndex());
}));
#endif
