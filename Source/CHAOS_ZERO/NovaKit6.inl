#pragma once

// Include at file scope in NovaProps6.cpp. ApplyKit6 runs once during Bind,
// while all six original pieces are hidden and still attached to the driver.
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"

namespace NovaProps6
{
inline bool ApplyKit6(AZeroRunner& Game)
{
 constexpr int32 Slots[]={3,4,5,6,17,18};
 constexpr const TCHAR* Names[]={TEXT("Rock03"),TEXT("Arc09"),TEXT("Fork09"),TEXT("Orbit03"),TEXT("Comet09"),TEXT("Pulse09")};
 constexpr int32 Count=UE_ARRAY_COUNT(Slots);
 static_assert(Count==UE_ARRAY_COUNT(Names));
 const FString Folder=TEXT("/Game/MetaHuman6/Props/Kit01/");
 struct FPiece6
 {
  UStaticMeshComponent* Component=nullptr;
  UStaticMesh* Original=nullptr;
  UStaticMesh* Candidate=nullptr;
  TArray<UMaterialInterface*> Materials;
 };
 FPiece6 Pieces[Count];
 for(int32 I=0;I<Count;++I){
  auto& P=Pieces[I];
  auto* Actor=Game.Wear.IsValidIndex(Slots[I])?Game.Wear[Slots[I]].Get():nullptr;
  P.Component=Actor?Cast<UStaticMeshComponent>(Actor->GetRootComponent()):nullptr;
  if(!P.Component||P.Component->GetAttachParent()!=Game.NativeBody.Get())return false;
  P.Original=P.Component->GetStaticMesh();
  if(!P.Original||P.Original->GetName()!=Names[I])return false;
 }
#if UE_BUILD_DEVELOPMENT
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroKitControl6"))){
  UE_LOG(LogTemp,Display,TEXT("Nova6 kit control /Game/Zero/Kit/"));
  return true;
 }
#endif
 // Check every path, single-slot material and original pivot-space box
 // before changing any component. No second actor or silhouette is added.
 for(int32 I=0;I<Count;++I){
  auto& P=Pieces[I];
  const FString Name=FString(TEXT("SM_N6_"))+Names[I],Package=Folder+Name;
  const FString Finish=FString(TEXT("M_N6_"))+Names[I];
  if(FPackageName::DoesPackageExist(Package)&&FPackageName::DoesPackageExist(Folder+Finish))
   P.Candidate=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+Name));
  const auto* M=P.Candidate;
  const auto* Surface=M&&M->GetStaticMaterials().Num()==1?M->GetMaterial(0):nullptr;
  if(!Surface||Surface->GetPathName()!=Folder+Finish+TEXT(".")+Finish||
     M->GetNumLODs()!=1||!M->GetBounds().Origin.Equals(P.Original->GetBounds().Origin,.002)||
     !M->GetBounds().BoxExtent.Equals(P.Original->GetBounds().BoxExtent,.002)){
   UE_LOG(LogTemp,Warning,TEXT("Nova6 kit fallback /Game/Zero/Kit/ rejected %s"),*Package);
   return true;
  }
  for(int32 J=0;J<P.Component->GetNumMaterials();++J)P.Materials.Add(P.Component->GetMaterial(J));
 }
 for(int32 I=0;I<Count;++I){
  auto& P=Pieces[I];
  P.Component->SetStaticMesh(P.Candidate);
  P.Component->EmptyOverrideMaterials();
  if(P.Component->GetStaticMesh()==P.Candidate&&P.Component->GetNumMaterials()==1&&
     P.Component->GetMaterial(0)==P.Candidate->GetMaterial(0))continue;
  // SetStaticMesh can reject a change. Roll back the complete touched
  // prefix, restoring the exact paint assignments the driver had.
  bool Restored=true;
  for(int32 J=I;J>=0;--J){
   auto& R=Pieces[J];
   R.Component->SetStaticMesh(R.Original);
   R.Component->EmptyOverrideMaterials();
   for(int32 K=0;K<R.Materials.Num();++K){
    R.Component->SetMaterial(K,R.Materials[K]);
    Restored&=R.Component->GetMaterial(K)==R.Materials[K];
   }
   Restored&=R.Component->GetStaticMesh()==R.Original;
  }
  UE_LOG(LogTemp,Warning,TEXT("Nova6 kit rollback /Game/Zero/Kit/ restored %d"),int(Restored));
  return Restored;
 }
 UE_LOG(LogTemp,Display,TEXT("Nova6 kit active %s"),*Folder);
 return true;
}
}
