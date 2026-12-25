#include "Animation/AnimInstance.h"
#include "Animation/AnimNode_LinkedInputPose.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NovaProps6.h"
#include "NovaPlay.h"
#include "NovaFace6.h"
#include "NovaFace7.h"
#include "Zero.h"
#include "Replay10.h"
#include "AnimationRuntime.h"
#include "Components/LODSyncComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "UObject/UObjectIterator.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "Misc/FileHelper.h"
#include "Materials/MaterialInterface.h"
#include "Wardrobe12.h"
#include "Misc/PackageName.h"

namespace NovaTransfer6
{
double Glance(double Time)
{
 const double Cycle=FMath::Fmod(Time,12.4);
 auto Sweep=[Cycle](double A,double B,double C,double D){
  return FMath::SmoothStep(A,B,Cycle)*(1.-FMath::SmoothStep(C,D,Cycle));
 };
 return .76*Sweep(.80,1.38,2.12,2.97)-Sweep(4.72,5.50,6.44,7.53)+.48*Sweep(9.15,9.66,10.15,10.76);
}

#if UE_BUILD_DEVELOPMENT
// UE saves the live main graph at the post-process Linked Input. Build a
// read-only world-space witness, independent of post IK, overlay and cloth.
// If it is absent, leave gas_* absent instead of comparing a pose to itself.
bool MainJoint(const FAnimNode_LinkedInputPose* Node,const FTransform& Frame,int32 Id,FTransform& World)
{
 if(!Node||!Node->bIsCachedInputPoseInitialized)return false;
 const auto& Cached=Node->CachedInputPose;
 if(!Cached.IsValid())return false;
 auto Bone=Cached.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Id));
 if(Bone.GetInt()==INDEX_NONE)return false;
 World=Cached[Bone];
 for(auto Parent=Cached.GetParentBoneIndex(Bone);Parent.GetInt()!=INDEX_NONE;Parent=Cached.GetParentBoneIndex(Parent))
  World*=Cached[Parent];
 World*=Frame;
 return !World.ContainsNaN();
}

void Inventory(AZeroRunner& Game)
{
 if(Game.Folder.IsEmpty()||!Game.Source5||!Game.NovaActor6)return;
 const bool First=Game.InFirst();
 const int32 Phase=(Game.InShowcase()?0:Game.Screen==EScreen::Run?2:4)+int32(First)+8*int32(Game.Crushed);
 if(Game.InventoryPhase7==Phase)return;
 Game.InventoryPhase7=Phase;
 const TCHAR* State=Game.InShowcase()?TEXT("title"):Game.Screen==EScreen::Run?TEXT("run"):TEXT("other");
 auto& Rows=Game.InventoryRows7;
 if(Rows.IsEmpty())Rows=TEXT("frame,engine,screen,first,actor,component,mesh,visible,tick,graph,post,leader\n");
 // A diagnostic must include unexpected child actors as well. Iterate the
 // game world's registered skeletal components only on a mode boundary.
 for(TObjectIterator<USkeletalMeshComponent> It;It;++It){
   auto* Part=*It;
   if(!Part->IsRegistered()||Part->GetWorld()!=Game.GetWorld())continue;
   auto* Actor=Part->GetOwner();
   const bool Visible=Part->IsVisible()&&(!Actor||!Actor->IsHidden())&&!Part->bHiddenInGame;
   auto* Main=Part->GetAnimInstance();
   auto* Post=Part->GetPostProcessInstance();
   Rows+=FString::Printf(TEXT("%d,%llu,%s,%d,%s,%s,%s,%d,%d,%s,%s,%s\n"),
       Game.Frame,(unsigned long long)GFrameCounter,State,int(First),*GetNameSafe(Actor),
       Part->ComponentHasTag(TEXT("NovaHairGround6"))?TEXT("NovaHairGround6"):*Part->GetName(),
       *GetNameSafe(Part->GetSkeletalMeshAsset()),int(Visible),int(Part->IsComponentTickEnabled()),
       *GetNameSafe(Main?Main->GetClass():nullptr),*GetNameSafe(Post?Post->GetClass():nullptr),
       *GetNameSafe(Part->LeaderPoseComponent.Get()));
 }
 // Flush at mode boundaries, including before any assertion can stop play.
 FFileHelper::SaveStringToFile(Rows,*(Game.Folder/"native7.csv"),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
#endif

USkeletalMeshComponent* Part(AActor* Owner,const FName Name)
{
 TInlineComponentArray<USkeletalMeshComponent*> List(Owner);
 for(auto* Part:List)if(Part->GetFName()==Name)return Part;
 return nullptr;
}
}

bool AZeroRunner::BeginNova6()
{
 if(!Source5||!Source5->GetMesh()||!NativeBody)return false;
 auto* Class6=LoadClass<AActor>(nullptr,TEXT("/Game/MetaHuman6/Nova6A/BP_Nova6A.BP_Nova6A_C"));
 if(!Class6)return false;
 FActorSpawnParameters Args;
 Args.Owner=this;
 Args.ObjectFlags|=RF_Transient;
 Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* Driver=Source5->GetMesh();
 NovaActor6=GetWorld()->SpawnActor<AActor>(Class6,Driver->GetComponentTransform(),Args);
 if(!NovaActor6)return false;
 NovaActor6->SetActorEnableCollision(false);
 auto* AssemblyBody=NovaTransfer6::Part(NovaActor6,TEXT("Body"));
 NovaHead6=NovaTransfer6::Part(NovaActor6,TEXT("Face"));
 if(!AssemblyBody||!NovaHead6||!AssemblyBody->GetSkeletalMeshAsset()||!Driver->GetSkeletalMeshAsset())return false;
 auto* OutfitSkeleton=AssemblyBody->GetSkeletalMeshAsset()->GetSkeleton();
 NovaBody6=Driver;
 for(FName Joint:{FName(TEXT("pelvis")),FName(TEXT("head")),FName(TEXT("foot_l")),FName(TEXT("foot_r")),
                  FName(TEXT("hand_l")),FName(TEXT("hand_r"))})
  if(Driver->GetBoneIndex(Joint)==INDEX_NONE)return false;
 if(!NovaHead6->AttachToComponent(Driver,FAttachmentTransformRules::KeepRelativeTransform))return false;
 // The Creator assembly supplies the face and grooms only. Strip body
 // copies on creation, including their post-process instances and ticks.
 TInlineComponentArray<USkeletalMeshComponent*> AssemblyParts(NovaActor6.Get());
 for(auto* Part:AssemblyParts){
  if(Part==NovaHead6.Get())continue;
  Part->SetLeaderPoseComponent(nullptr);
  Part->SetAnimInstanceClass(nullptr);
  Part->SetSkeletalMesh(nullptr);
  Part->SetComponentTickEnabled(false);
  Part->SetVisibility(false,false);
  Part->SetHiddenInGame(true,false);
 }
 if(!UNovaFace6::Bind(NovaHead6,NovaBody6))return false;
 const FString Outfit6=TEXT("/Game/MetaHuman6/Outfit/Fit01/SK_NovaOutfit6");
 if(FPackageName::DoesPackageExist(Outfit6)){
  USkeletalMesh* Cloth6=LoadObject<USkeletalMesh>(nullptr,*(Outfit6+TEXT(".SK_NovaOutfit6")));
  if(!Cloth6||Cloth6->GetSkeleton()!=OutfitSkeleton)return false;
  NovaOutfit6=NewObject<USkeletalMeshComponent>(NovaActor6,TEXT("NovaWardrobe6"));
  NovaOutfit6->SetupAttachment(NovaBody6);
  NovaOutfit6->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  NovaOutfit6->SetGenerateOverlapEvents(false);
  NovaOutfit6->SetSkeletalMesh(Cloth6);
  NovaOutfit6->RegisterComponent();
  NovaOutfit6->SetLeaderPoseComponent(NovaBody6);
  NovaOutfit6->SetComponentTickEnabled(false);
  const TCHAR* SkinPath6=TEXT("/Game/MetaHuman6/Outfit/Fit01/MI_NovaBody6.MI_NovaBody6");
  auto* Covered6=LoadObject<UMaterialInterface>(nullptr,SkinPath6);
  if(!Covered6||NovaBody6->GetNumMaterials()!=1)return false;
  NovaBody6->SetMaterial(0,Covered6);
  // R9. Wall paint is projected. It must not land on a shoulder at the wall.
  for(auto* Skin9:{NovaBody6.Get(),NovaHead6.Get(),NovaOutfit6.Get()})if(Skin9)Skin9->SetReceivesDecals(false);
  if(NovaBody6->GetMaterial(0)!=Covered6)return false;
  UE_LOG(LogTemp,Display,TEXT("Nova6 body skin %s"),*NovaBody6->GetMaterial(0)->GetPathName());
  // Both cuffs are part of the original follower. Fall back to the
  // unmodified garment whenever a package lacks the optional derivative.
  FString CuffPath7=TEXT("/Game/Face7/Sleeve/M_NovaCuff7");
#if UE_BUILD_DEVELOPMENT
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroSleeve7")))
   CuffPath7=TEXT("/Game/Face7/Sleeve/M_NovaSleeve7");
#endif
  if(FPackageName::DoesPackageExist(CuffPath7)){
   const FString CuffObject7=CuffPath7+TEXT(".")+FPackageName::GetShortName(CuffPath7);
   if(auto* Cuff7=LoadObject<UMaterialInterface>(nullptr,*CuffObject7)){
    NovaOutfit6->SetMaterial(0,Cuff7);
    if(NovaOutfit6->GetMaterial(0)!=Cuff7)return false;
   }
  }
  Wardrobe12::Cover(TEXT("Nova6A"),NovaBody6,NovaHead6,NovaOutfit6,TEXT("M_NovaCuff7"));
  UE_LOG(LogTemp,Display,TEXT("Nova7 sleeve %s"),*GetPathNameSafe(NovaOutfit6->GetMaterial(0)));
  UE_LOG(LogTemp,Display,TEXT("Nova6 wardrobe %s"),*Cloth6->GetPathName());
 }
#if UE_BUILD_DEVELOPMENT
 if(Capture){
  const auto& Skeleton6=NovaBody6->GetSkeletalMeshAsset()->GetRefSkeleton();
  for(int32 I=0;I<Skeleton6.GetNum();++I){
   const auto Bone6=Skeleton6.GetBoneName(I);
   const auto Name6=Bone6.ToString();
   if(Name6.StartsWith(TEXT("foot_"))||Name6.StartsWith(TEXT("ball_"))||
      Name6.StartsWith(TEXT("ankle_"))||Name6.StartsWith(TEXT("calf_"))||Name6.StartsWith(TEXT("thigh_"))||Name6.Contains(TEXT("toe_"))||
      Reel42.StartsWith(TEXT("Hands"))||Reel42==TEXT("Finale5"))
    LowerBones6.Add(Bone6);
  }
 }
#endif
 if(!NovaOutfit6||!NovaProps6::Bind(*this)||!UNovaPlay::AttachPouch(*this))return false;
 NativeBody->DestroyComponent();
 NativeBody=Driver;
 BodyPose->EmptyOverrideMaterials();
 BodyPose->SetSkinnedAssetAndUpdate(nullptr);
 UE_LOG(LogTemp,Display,TEXT("Nova6 visual %s + %s via %s"),
        *NovaBody6->GetSkeletalMeshAsset()->GetPathName(),*NovaHead6->GetSkeletalMeshAsset()->GetPathName(),
        *GetNameSafe(Driver->GetAnimInstance()->GetClass()));
#if UE_BUILD_DEVELOPMENT
 FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this,[this](UWorld* World,ELevelTick,float){
  if(World==GetWorld())NovaTransfer6::Inventory(*this);
 });
#endif
#include "NovaAccents6.inl"
#include "NovaCollar6.inl"
 if(!NovaFace7::Initialize(*this))return false;
 UpdateNova6();
 return true;
}

void AZeroRunner::UpdateNova6()
{
 if(!NovaActor6||!NovaBody6||!NovaHead6||!NativeBody)return;
 const bool AtTitle6=InShowcase();
 const FTransform Anchor=NovaBody6->GetComponentTransform();
 NovaActor6->SetActorLocationAndRotation(Anchor.GetLocation(),Anchor.GetRotation());
 const bool HairPortrait7=NovaFace7::UseStrands(*this,AtTitle6);
 if(PortraitMode6!=int32(HairPortrait7)){
  PortraitMode6=int32(HairPortrait7);
  // Fit01 includes animated finger influences removed on the body at
  // distance. Keep the leader and its follower on the same bone set.
  auto* Sync=NovaActor6->FindComponentByClass<ULODSyncComponent>();
  if(Sync)Sync->ForcedLOD=0;
  NovaBody6->SetForcedLOD(1);
  NovaHead6->SetForcedLOD(1);
  if(NovaOutfit6)NovaOutfit6->SetForcedLOD(1);
  TInlineComponentArray<UGroomComponent*> Grooms(NovaActor6);
  // The ponytail's cards can be cooked at a different LOD than the
  // face. Never force cards on a strands-only level or on brows/lashes.
  // Preserve the original slot when returning from play to the portrait.
  for(auto* Groom:Grooms){
   const UGroomAsset* Asset=Groom->GroomAsset;
   if(!Sync||!Asset||Asset->GetFName()!=TEXT("Hair_S_LowPonytail"))continue;
   if(NovaFace7::ChooseHair(*this,Groom,Sync,HairPortrait7))continue;
   auto& Map=Sync->CustomLODMapping.FindOrAdd(Groom->GetFName()).Mapping;
   if(Map.IsEmpty())Map.Add(0);
   if(PonyPortraitLOD6==INDEX_NONE)PonyPortraitLOD6=Map[0];
   int32 Desired=PonyPortraitLOD6;
   const auto& Data=Asset->GetHairGroupsPlatformData();
   if(!AtTitle6&&!Data.IsEmpty()){
    for(int32 Level=0;Level<Groom->GetNumLODs();++Level){
     bool bReady=Data.Num()==Asset->GetNumHairGroups();
     for(int32 Group=0;Group<Data.Num()&&bReady;++Group){
      bReady=Data[Group].Cards.HasValidData(Level)
       &&!Data[Group].Cards.LODs[Level].bIsCookedOut
       &&Asset->GetGeometryType(Group,Level)==EGroomGeometryType::Cards;
     }
     if(bReady){Desired=Level;break;}
    }
   }
   Map[0]=Desired;
   Groom->SetForcedLOD(Desired);
   UE_LOG(LogTemp,Display,TEXT("Nova6 ponytail %s slot %d groups %d cards override %d"),
    AtTitle6?TEXT("title"):TEXT("game"),Desired,Data.Num(),int32(Groom->bUseCards));
  }
 }
#if UE_BUILD_DEVELOPMENT
 if(KeyTest&&(Frame==111||Frame==169)){
  TInlineComponentArray<UGroomComponent*> Grooms(NovaActor6);
  for(auto* Groom:Grooms)if(Groom->GroomAsset)
   UE_LOG(LogTemp,Display,TEXT("Nova6 hair F%d %s forced %d render %d available %d visible %d"),
    Frame,*Groom->GroomAsset->GetName(),Groom->GetForcedLOD(),Groom->GetForceRenderedLOD(),
    Groom->GetBestAvailableLOD(),int32(Groom->IsVisible()&&!Groom->bHiddenInGame));
 }
#endif
 FVector2D Gaze6=FVector2D::ZeroVector;
 if(AtTitle6)Gaze6=FVector2D(.47*NovaTransfer6::Glance(MenuSeconds+.18),-.075*FMath::Sin(1.65*MenuSeconds));
 else if(!Crushed)Gaze6=FVector2D(FMath::Clamp(FRotator::NormalizeAxis(Look.Yaw-GetActorRotation().Yaw)/75.,-.65,.65),
                                   FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch)/80.,-.55,.55));
 UNovaFace6::Drive(NovaHead6,AtTitle6,Gaze6,Crushed?(Tape10?Tape10->Lids():1.f):-1.f);
}

void AZeroRunner::SampleNova6()
{
#if UE_BUILD_DEVELOPMENT
 const int32 Exposure6=Frame-1;
 if(!Capture||!NovaHead6||!NovaBody6||Exposure6<0||Exposure6==LastNovaFrame6)return;
 LastNovaFrame6=Exposure6;
 NovaFace7::Observe(*this,Exposure6);
 if(!UNovaFace6::Sample(NovaHead6,Exposure6,FaceRows6)&&Frame>2&&Frame<10){
  UE_LOG(LogTemp,Warning,TEXT("Nova6 missing solved face sample %d"),Frame);
 }
 if(BodyRows6.IsEmpty())BodyRows6=TEXT("frame,joint,x,y,z,qx,qy,qz,qw,sx,sy,sz\n");
 auto Append6=[this](const FString& Label6,const FTransform& Pose6){
  const auto P=Pose6.GetLocation();const auto Q=Pose6.GetRotation();const auto S=Pose6.GetScale3D();
  BodyRows6+=FString::Printf(TEXT("%d,%s,%.5f,%.5f,%.5f,%.7f,%.7f,%.7f,%.7f,%.6f,%.6f,%.6f\n"),LastNovaFrame6,
                            *Label6.ToLower(),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
 };
 auto* Post7=NovaBody6->GetPostProcessInstance();
 const auto* Main7=Post7?Post7->GetLinkedInputPoseNode():nullptr;
 const auto Frame7=NovaBody6->GetComponentTransform();
 Append6(TEXT("component"),NovaBody6->GetComponentTransform());
 if(Reel42==TEXT("Finale5")&&NovaHead6->GetBoneIndex(TEXT("head"))!=INDEX_NONE)
  Append6(TEXT("face_head7"),NovaHead6->GetBoneTransform(NovaHead6->GetBoneIndex(TEXT("head"))));
 if(NovaOutfit6)Append6(TEXT("lod6"),FTransform(FVector(NovaBody6->GetPredictedLODLevel(),
  NovaOutfit6->GetPredictedLODLevel(),NovaHead6->GetPredictedLODLevel())));
 if(Main7&&Main7->bIsCachedInputPoseInitialized)Append6(TEXT("gas_component"),Frame7);
 static const FName Bones[]={TEXT("pelvis"),TEXT("spine_05"),TEXT("neck_01"),TEXT("head"),
  TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r"),
  TEXT("ball_l"),TEXT("ball_r"),TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("lowerarm_l"),
  TEXT("lowerarm_r"),TEXT("hand_l"),TEXT("hand_r"),TEXT("ik_foot_root"),TEXT("ik_foot_l"),TEXT("ik_foot_r")};
 for(FName Joint:Bones){
  const int32 Index=NovaBody6->GetBoneIndex(Joint);
  if(Index==INDEX_NONE)continue;
  Append6(Joint.ToString(),NovaBody6->GetBoneTransform(Index));
  FTransform Source7;
  if(NovaTransfer6::MainJoint(Main7,Frame7,Index,Source7))Append6(FString(TEXT("gas_"))+Joint.ToString(),Source7);
 }
 const auto& Skeleton6=NovaBody6->GetSkeletalMeshAsset()->GetRefSkeleton();
 for(const FName Joint:LowerBones6){
  const int32 Id6=NovaBody6->GetBoneIndex(Joint);
  const auto Rest6=FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton6,Id6);
  const FTransform Current=NovaBody6->GetBoneTransform(Id6);
  Append6(FString(TEXT("skin_"))+Joint.ToString(),Rest6.Inverse()*Current);
  if(Reel42.StartsWith(TEXT("Hands"))||Reel42==TEXT("Finale5"))
   Append6(FString(TEXT("raw_"))+Joint.ToString(),Current);
 }
#endif
}

void AZeroRunner::EndNova6()
{
#if UE_BUILD_DEVELOPMENT
 if(!Folder.IsEmpty()&&Capture){
  if(!FaceRows6.IsEmpty())FFileHelper::SaveStringToFile(FaceRows6,*(Folder/"face6.csv"),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  if(!BodyRows6.IsEmpty())FFileHelper::SaveStringToFile(BodyRows6,*(Folder/"body6.csv"),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 }
#endif
 if(IsValid(NovaActor6.Get()))NovaActor6->Destroy();
 NovaActor6=nullptr;
 NovaOutfit6=nullptr;
 NovaHead6=nullptr;
 NovaBody6=nullptr;
}
