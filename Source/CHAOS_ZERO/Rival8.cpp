#include "Rival8.h"
#include "Wardrobe12.h"
#include "Body12.h"
#include "PBDRigidsSolver.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "Duel8.h"
#include "Zero.h"
#include "Replay10.h"
#include "Aim8.h"
#include "NovaPost7.h"
#include "Perspective36.h"
#include "CmcSource5.h"
#include "NovaContact7.h"
#include "NovaFace6.h"
#include "RunnerBridge5.h"
#include "Components/CapsuleComponent.h"
#include "Components/LODSyncComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace Rival8
{
const TCHAR* Actor=TEXT("/Game/MetaHuman6/Rival8A/BP_Rival8A");
const TCHAR* Mesh=TEXT("/Game/MetaHuman6/Rival8/SKM_Rival8");
const TCHAR* Cloth=TEXT("/Game/MetaHuman6/Rival8/SK_RivalOutfit8");
const TCHAR* Skin=TEXT("/Game/MetaHuman6/Rival8/MI_RivalBody8");
const TCHAR* Collar=TEXT("/Game/MetaHuman6/Outfit/Collar01/SM_NovaCollar6");
constexpr int32 Slots[]={3,4,5,6,17,18};

int32 IndexOf(int32 Slot)
{
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Slots));++I)if(Slots[I]==Slot)return I;
 return INDEX_NONE;
}
template<class T> T* Load(const TCHAR* Package)
{
 if(!FPackageName::DoesPackageExist(Package))return nullptr;
 return LoadObject<T>(nullptr,*(FString(Package)+TEXT(".")+FPackageName::GetShortName(Package)));
}
USkeletalMeshComponent* Part(AActor* Owner,FName Name)
{
 TInlineComponentArray<USkeletalMeshComponent*> Parts(Owner);
 for(auto* C:Parts)if(C->GetFName()==Name)return C;
 return nullptr;
}
// Nova's jacket insert covers the cut neckline of the shared garment. AXIOM's
// opening has the same outline, about a fifth wider and set further back
// (Scripts/OutfitRival8.py Fit01, measured at the open edges).
bool Facing(AZeroRunner& Runner,AActor& Owner,USkeletalMeshComponent& Face)
{
 auto* Shape=Load<UStaticMesh>(Collar);
 const auto& Rig=Face.GetSkeletalMeshAsset()->GetRefSkeleton();
 const FName Joint(TEXT("spine_05"));
 int32 Bone=Rig.FindBoneIndex(Joint);
 if(!Shape||Bone==INDEX_NONE)return false;
 FTransform Bind=FTransform::Identity;
 for(;Bone!=INDEX_NONE;Bone=Rig.GetParentIndex(Bone))Bind*=Rig.GetRefBonePose()[Bone];
 const FTransform Seat(FQuat::Identity,FVector(0.,-1.1,155.9),FVector(1.21,1.18,1.08));
 auto* Piece=NewObject<UStaticMeshComponent>(&Owner,TEXT("RivalCollar8"),RF_Transient);
 Piece->SetupAttachment(&Face,Joint);
 Piece->SetMobility(EComponentMobility::Movable);
 Piece->SetStaticMesh(Shape);
 Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Piece->SetGenerateOverlapEvents(false);
 Piece->SetCanEverAffectNavigation(false);
 Piece->SetReceivesDecals(false);
 Piece->SetRelativeTransform(Seat.GetRelativeTransform(Bind));
 const int32 Light=Piece->GetMaterialIndex(TEXT("Amber6")),Stand=Piece->GetMaterialIndex(TEXT("Hide6"));
 if(Light!=INDEX_NONE)Piece->SetMaterial(Light,Runner.Mat(TEXT("Cyan")));
 if(Stand!=INDEX_NONE)if(auto* Shade=Load<UMaterialInterface>(TEXT("/Game/Face7/Wet/Common/M_RainFacing7")))Piece->SetMaterial(Stand,Shade);
 Piece->RegisterComponent();
 return Piece->IsRegistered();
}
UMaterialInterface* Tint(UMaterialInterface* Source)
{
 FString Name=GetNameSafe(Source);
 if(!Name.RemoveFromStart(TEXT("M_N6_")))return Source;
 auto* Cold=Load<UMaterialInterface>(*(TEXT("/Game/MetaHuman6/Rival8/M_R8_")+Name));
 return Cold?Cold:Source;
}
double Reach(const USkeletalMesh& Body)
{
 const auto& Ref=Body.GetRefSkeleton();
 double Length=0.;
 for(const TCHAR* Name:{TEXT("middle_metacarpal_r"),TEXT("middle_01_r"),TEXT("middle_02_r")}){
  const int32 I=Ref.FindBoneIndex(Name);
  if(I!=INDEX_NONE)Length+=Ref.GetRefBonePose()[I].GetTranslation().Size();
 }
 return Length;
}
}

const FTemper8& FTemper8::Get(int32 Level)
{
 static const FTemper8 Table[]={
  // react  rest  spread wander learn
  {1.45f,5.8f,2.8f,.52f,.25f},
  {1.12f,4.1f,1.55f,.38f,.42f},
  {.62f,2.4f,.55f,.13f,.65f}};
 return Table[FMath::Clamp(Level,0,2)];
}

FTemper8 FTemper8::Now(int32 Level,int32 Lead)
{
 FTemper8 T=Get(Level);
 if(Level>=2||Lead<=0)return T; // RUTHLESS never lets up.
 T.React*=1.18f;T.Cooldown*=1.22f;T.Spread*=1.2f;T.Wander=FMath::Min(.62f,T.Wander+.10f);
 return T;
}

FDrive8 FDrive8::Read(const AActor* Driver)
{
 const AActor* Owner=Driver?Driver->GetOwner():nullptr;
 if(const auto* G=Cast<AZeroRunner>(Owner)){
  FDrive8 D;
  D.Valid=true;
  D.Ready=G->Wear.Num()>=19;
  D.Fallen=G->Crushed;
  D.Showcase=G->InShowcase();
  D.First=G->InFirst();
  D.Charging=G->Charging;
  D.HandOff=G->HandOff44;
  D.Falling=G->GetCharacterMovement()->IsFalling();
  D.Item=G->Item44;
  D.GestureTool=G->GestureTool;
  D.TotalShots=G->TotalShots;
  D.PoseTime=G->PoseTime44;
  D.GestureAge=G->GestureAge;
  D.GestureLength=G->GestureLength;
  D.GestureStrength=G->GestureStrength;
  D.Power=G->Power;
  D.Swap=G->Swap;
  D.Speed=G->GetVelocity().Size2D();
  D.Stage=&G->Finale5;
  const auto* Piece=D.Item>0&&G->Wear.IsValidIndex(3+D.Item)?G->Wear[3+D.Item].Get():nullptr;
  if(G->NovaBody6&&G->GripReady7&&Piece&&Piece->GetRootComponent()){
   D.Mounted=true;
   D.Mount=Piece->GetRootComponent()->GetRelativeTransform();
  }else D.Mounted=G->NovaBody6&&G->GripReady7&&D.Item==0;
  D.Target=G->Eye+G->Look.Vector()*4000.;
  D.Pitch=float(FRotator::NormalizeAxis(G->Look.Pitch));
  D.Lens=CourierView::Lens(*G);
  D.Level=G->GetActorLocation()+FRotator(0.,G->Look.Yaw,0.).RotateVector(FVector(G->Item44==3?1.5:10.5,0.,67.6));
  return D;
 }
 if(const auto* R=Cast<AZeroRival>(Owner))return R->Drive();
 return {};
}

AZeroRival::AZeroRival()
{
 PrimaryActorTick.bCanEverTick=false; // The runner advances both sides in one order.
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool AZeroRival::Available()
{
 return FPackageName::DoesPackageExist(Rival8::Actor)&&FPackageName::DoesPackageExist(Rival8::Mesh);
}

AZeroRival* AZeroRival::Create(AZeroRunner& Runner)
{
 if(!Available()||!Runner.NovaBody6)return nullptr;
 FActorSpawnParameters Args;
 Args.Owner=&Runner;
 Args.ObjectFlags|=RF_Transient;
 Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* Rival=Runner.GetWorld()->SpawnActor<AZeroRival>(StaticClass(),FTransform::Identity,Args);
 if(!Rival)return nullptr;
 if(!Rival->Build(Runner)){
  UE_LOG(LogTemp,Error,TEXT("Rival8 assembly incomplete. Solo play remains available."));
  Rival->Destroy();
  return nullptr;
 }
 Rival->Stow();
 return Rival;
}

bool AZeroRival::Build(AZeroRunner& Runner)
{
 Game=&Runner;
 auto* World=GetWorld();
 auto* Bundle=LoadObject<ULiveDependencies5>(nullptr,TEXT("/Game/Zero/GAS5/DA_CMCSource5.DA_CMCSource5"));
 UClass* Original=Bundle?Bundle->Driver.Get():nullptr;
 auto* Flesh=Rival8::Load<USkeletalMesh>(Rival8::Mesh);
 if(!Original||!Flesh||!Flesh->GetPhysicsAsset())return false;
 FActorSpawnParameters Args;
 Args.ObjectFlags|=RF_Transient;
 Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 const FTransform At(FVector(0.,0.,-4000.));
 Driver=World->SpawnActor<ACharacter>(Original,At,Args);
 Brain=World->SpawnActor<ACmcSource5>(ACmcSource5::StaticClass(),At,Args);
 if(!Driver||!Brain)return false;
 Brain->Possess(Driver);
 if(Driver->GetController()!=Brain)return false;
 for(UActorComponent* Pre:Driver->GetComponents())if(Pre&&Pre->GetClass()->GetFName()==TEXT("AC_PreCMCTick_C")){
  Pre->PrimaryComponentTick.TickGroup=TG_PrePhysics;
  Pre->PrimaryComponentTick.EndTickGroup=TG_PrePhysics;
 }
 Driver->SetOwner(this);
 Driver->SetCanBeDamaged(false);
 auto* Mesh=Driver->GetMesh();
 auto* Move=Driver->GetCharacterMovement();
 auto* Capsule=Driver->GetCapsuleComponent();
 if(!Mesh||!Move||!Capsule||!Mesh->GetAnimInstance())return false;
 auto* MainClass=Mesh->GetAnimInstance()->GetClass();
 if(MainClass->GetName()!=TEXT("SandboxCharacter_CMC_ABP_C"))return false;
 TInlineComponentArray<USkeletalMeshComponent*> Original8(Driver);
 for(auto* C:Original8)if(C!=Mesh){
  C->SetLeaderPoseComponent(nullptr);
  C->SetAnimInstanceClass(nullptr);
  C->SetSkeletalMesh(nullptr);
  C->SetComponentTickEnabled(false);
  C->SetVisibility(false,false);
 }
 // Same order as Nova: swap the mesh first, then rebind the sample graph and
 // the shared action layer. Both bodies use SK_Nova7.
 Mesh->SetAnimInstanceClass(nullptr);
 Mesh->EmptyOverrideMaterials();
 FBody12::Refit(*Flesh);
 Mesh->SetSkeletalMesh(Flesh);
 Mesh->SetPhysicsAsset(Flesh->GetPhysicsAsset());
 Mesh->SetDisablePostProcessBlueprint(false);
 auto* Layer=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/MetaHuman6/Native7/ABP_Nova7Rise.ABP_Nova7Rise_C"));
 if(!Layer)return false;
 Mesh->SetOverridePostProcessAnimBP(Layer,false);
 Mesh->SetAnimInstanceClass(MainClass);
 if(!Mesh->GetAnimInstance()||!Mesh->GetPostProcessInstance()||!ACmcSource5::ConfigureFeet8(*Mesh->GetAnimInstance()))return false;
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 Mesh->bEnableUpdateRateOptimizations=false;
 Mesh->SetBoundsScale(1.5f);
 Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
 // Movement -> game rules -> pose, exactly like the player's chain.
 Runner.PrimaryActorTick.AddPrerequisite(Move,Move->PrimaryComponentTick);
 Mesh->AddTickPrerequisiteComponent(Move);
 Mesh->AddTickPrerequisiteActor(&Runner);
 Body=Mesh;
 BodyBind=Mesh->GetRelativeTransform();

 // Face and grooms from the Creator assembly.
 auto* Class=LoadClass<AActor>(nullptr,*(FString(Rival8::Actor)+TEXT(".BP_Rival8A_C")));
 if(!Class)return false;
 Args.Owner=this;
 Assembly=World->SpawnActor<AActor>(Class,Mesh->GetComponentTransform(),Args);
 if(!Assembly)return false;
 Assembly->SetActorEnableCollision(false);
 Head=Rival8::Part(Assembly,TEXT("Face"));
 auto* Shell=Rival8::Part(Assembly,TEXT("Body"));
 if(!Head||!Shell||!Shell->GetSkeletalMeshAsset())return false;
 auto* BaseSkeleton=Shell->GetSkeletalMeshAsset()->GetSkeleton();
 if(!Head->AttachToComponent(Body,FAttachmentTransformRules::KeepRelativeTransform))return false;
 TInlineComponentArray<USkeletalMeshComponent*> Copies(Assembly.Get());
 for(auto* C:Copies)if(C!=Head.Get()){
  C->SetLeaderPoseComponent(nullptr);
  C->SetAnimInstanceClass(nullptr);
  C->SetSkeletalMesh(nullptr);
  C->SetComponentTickEnabled(false);
  C->SetVisibility(false,false);
  C->SetHiddenInGame(true,false);
 }
 if(!UNovaFace6::Bind(Head,Body))return false;
 if(auto* Cloth=Rival8::Load<USkeletalMesh>(Rival8::Cloth)){
  if(Cloth->GetSkeleton()!=BaseSkeleton)return false;
  Outfit=NewObject<UWardrobe12>(Assembly,TEXT("RivalWardrobe8"));
  Outfit->SetupAttachment(Body);
  Outfit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Outfit->SetGenerateOverlapEvents(false);
  Outfit->SetSkeletalMesh(Cloth);
  Outfit->RegisterComponent();
  Outfit->SetLeaderPoseComponent(Body);
  Outfit->SetComponentTickEnabled(false);
  Outfit->SetBoundsScale(1.5f);
  if(!Rival8::Facing(Runner,*Assembly,*Head))UE_LOG(LogTemp,Warning,TEXT("Rival8 collar unavailable"));
 }
 if(auto* Covered=Rival8::Load<UMaterialInterface>(Rival8::Skin))Body->SetMaterial(0,Covered);
 if(Outfit)Wardrobe12::Cover(TEXT("Rival8A"),Body,Head,Outfit,TEXT("M_RivalLeather8"));
 if(auto* Sync=Assembly->FindComponentByClass<ULODSyncComponent>())Sync->ForcedLOD=0;
 for(auto* C:{Body.Get(),Head.Get(),Outfit.Get()})if(C){C->SetForcedLOD(1);C->SetReceivesDecals(false);}
 TInlineComponentArray<UGroomComponent*> Grooms(Assembly.Get());
 // R9, P8-1. The face kept its own small bounds, so it could be culled while
 // the coat around it was still drawn. Head and hair now share the body's.
#if !UE_BUILD_SHIPPING
 if(!FParse::Param(FCommandLine::Get(),TEXT("ZeroHead8")))
#endif
 {
  Head->bUseAttachParentBound=true;
  Head->UpdateBounds();
 }
 for(auto* Groom:Grooms){
  // The donor preset brings a curly moustache. It is not part of AXIOM.
  if(Groom->GetFName()==TEXT("Mustache")){Groom->SetGroomAsset(nullptr);Groom->SetVisibility(false,true);}
 }

 // Same six fitted items. Scale only the lever from the wrist to the palm.
 const double Hand=Rival8::Reach(*Flesh)/FMath::Max(1.,Rival8::Reach(*Runner.NovaBody6->GetSkeletalMeshAsset()));
 Palm8=Hand;
 for(const int32 Slot:Rival8::Slots){
  auto* Source=Runner.Wear.IsValidIndex(Slot)?Runner.Wear[Slot].Get():nullptr;
  auto* Prop=Source?Cast<UStaticMeshComponent>(Source->GetRootComponent()):nullptr;
  if(!Prop||!Prop->GetStaticMesh())return false;
  auto* Piece=World->SpawnActor<AStaticMeshActor>();
  auto* C=Piece->GetStaticMeshComponent();
  C->SetMobility(EComponentMobility::Movable);
  C->SetCollisionProfileName(TEXT("NoCollision"));
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetStaticMesh(Prop->GetStaticMesh());
  for(int32 I=0;I<Prop->GetNumMaterials();++I)C->SetMaterial(I,Rival8::Tint(Prop->GetMaterial(I)));
  if(!Piece->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Prop->GetAttachSocketName()))return false;
  FTransform Mount=Prop->GetRelativeTransform();
  if(Slot>=17)Mount=Aim8::Carry(Slot,Mount.GetScale3D(),Hand);
  else Mount.ScaleTranslation(Hand);
  C->SetRelativeTransform(Mount);
  Piece->SetActorHiddenInGame(true);
  Held.Add(Piece);
 }
 for(auto& Strip:Strings){
  Strip=Runner.Part("Cylinder","Hem",FVector(0.,0.,-4000.),{.43,.43,1.});
  Strip->SetActorHiddenInGame(true);
 }
 // His lamp shares the character channel with Nova's rig.
 TArray<AActor*> Lit;
 for(auto& Piece:Held)Lit.Add(Piece.Get());
 Lit.Add(Assembly.Get());Lit.Add(Driver.Get());
 for(AActor* A:Lit){
  TInlineComponentArray<UPrimitiveComponent*> Parts(A);
  for(auto* C:Parts)C->SetLightingChannels(true,true,false);
 }
 Body->RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&AZeroRival::DrawStrings));
 UE_LOG(LogTemp,Display,TEXT("Rival8 ready body %s face %s cloth %s hand %.3f grooms %d"),*Flesh->GetPathName(),
        *GetPathNameSafe(Head->GetSkeletalMeshAsset()),*GetPathNameSafe(Outfit?Outfit->GetSkeletalMeshAsset():nullptr),Hand,Grooms.Num());
 return true;
}

void AZeroRival::EndPlay(const EEndPlayReason::Type Reason)
{
 for(auto& Piece:Held)if(IsValid(Piece))Piece->Destroy();
 for(auto& Strip:Strings)if(IsValid(Strip))Strip->Destroy();
 if(IsValid(Assembly))Assembly->Destroy();
 if(IsValid(Driver))Driver->Destroy();
 if(IsValid(Brain))Brain->Destroy();
 Super::EndPlay(Reason);
}

FVector AZeroRival::Centre() const {return Driver?Driver->GetActorLocation():FVector::ZeroVector;}
FVector AZeroRival::Speed() const {return Driver?Driver->GetVelocity():FVector::ZeroVector;}
FVector AZeroRival::Chest() const {return Body?Body->GetBoneLocation(TEXT("spine_04")):Centre();}
UStaticMeshComponent* AZeroRival::Item(int32 Slot) const
{
 const int32 I=Rival8::IndexOf(Slot);
 return Held.IsValidIndex(I)&&IsValid(Held[I])?Cast<UStaticMeshComponent>(Held[I]->GetRootComponent()):nullptr;
}
FVector AZeroRival::HandPoint(int32 Kind) const
{
 const auto* C=Item(Kind==1?17:Kind==2?18:3+Kind);
 return C?C->GetComponentLocation():Centre()+FVector(0.,0.,50.);
}
FQuat AZeroRival::ItemRotation(int32 Kind) const
{
 const auto* C=Item(Kind==1?17:Kind==2?18:3+Kind);
 return C?C->GetComponentQuat():FQuat::Identity;
}
FVector AZeroRival::ReturnPoint() const
{
 return Item8==3&&Body?HandPoint(3):Body?Body->GetBoneLocation(TEXT("pelvis")):Centre();
}

FDrive8 AZeroRival::Drive() const
{
 FDrive8 D;
 D.Valid=D.Ready=Driver!=nullptr;
 D.Fallen=Buried||!Active;
 D.Charging=Charging;
 D.HandOff=HandOff;
 D.Falling=Driver&&Driver->GetCharacterMovement()->IsFalling();
 D.Item=Item8;
 D.GestureTool=GestureTool;
 D.TotalShots=Total;
 D.PoseTime=PoseTime;
 D.GestureAge=GestureAge;
 D.GestureLength=GestureLength;
 D.GestureStrength=GestureStrength;
 D.Power=Power;
 D.Speed=Speed().Size2D();
 const auto* Piece=Item(3+Item8);
 D.Mounted=Body!=nullptr&&(Item8==0||Piece!=nullptr);
 if(Piece)D.Mount=Piece->GetRelativeTransform();
 D.Hand=float(Palm8);
 const FVector Brow=Centre()+FVector(0.,0.,66.);
 // Aim at the solved launch line while a throw is alive, else follow the look.
 D.Target=Charging||HandOff||GestureAge<.62f?AimPoint:Brow+Look.Vector()*4000.;
 D.Lens=D.Level=Brow;
 D.Pitch=float(FRotator::NormalizeAxis(Look.Pitch));
 return D;
}

void AZeroRival::Warm(float Seconds)
{
 for(AActor* A:{static_cast<AActor*>(this),Cast<AActor>(Driver.Get()),Assembly.Get()})if(IsValid(A)){
  TArray<UMeshComponent*> Skins;
  A->GetComponents(Skins);
  for(auto* C:Skins)C->PrestreamTextures(Seconds,true);
 }
}

void AZeroRival::Stow()
{
 Active=Buried=Charging=HandOff=false;
 RestBody(0.f);
 for(auto* A:{Cast<AActor>(Driver),Assembly.Get()})if(IsValid(A))A->SetActorHiddenInGame(true);
 for(auto& Piece:Held)if(IsValid(Piece))Piece->SetActorHiddenInGame(true);
 for(auto& Strip:Strings)if(IsValid(Strip))Strip->SetActorHiddenInGame(true);
 if(!Driver)return;
 auto* Move=Driver->GetCharacterMovement();
 Move->StopMovementImmediately();
 Move->DisableMovement();
 Driver->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Driver->SetActorLocation(FVector(0.,0.,-4000.),false,nullptr,ETeleportType::TeleportPhysics);
 // A solo round must not pay for a hidden second character.
 Body->SetComponentTickEnabled(false);
 Head->SetComponentTickEnabled(false);
 Driver->SetActorTickEnabled(false);
 Move->SetComponentTickEnabled(false);
}

// Return the skeleton to animation after a burial or a flinch.
void AZeroRival::RestBody(float)
{
 if(!Body||!Simulated)return;
 Body->SetAllBodiesPhysicsBlendWeight(0.f);
 Body->SetAllBodiesSimulatePhysics(false);
 Body->SetConstraintProfileForAll(NAME_None,true);
 Body->SetCollisionProfileName(TEXT("NoCollision"));
 Body->PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::SimulationUpatesComponentTransform;
 Head->PrimaryComponentTick.TickGroup=TG_PrePhysics;
 Head->PrimaryComponentTick.EndTickGroup=TG_PrePhysics;
 Simulated=false;
 Flinch=0.f;
}

void AZeroRival::Place(const FVector& Feet,double Yaw,int32 Seed)
{
 if(!Driver)return;
 RestBody(0.f);
 Active=true;Puppet8=Buried=Charging=HandOff=Fleeing=Sensed=false;
 BurialAge=StunTime=0.f;
 Dice.Initialize(Seed^0x5A17);
 Tracks.Reset();
 Tool=Stowed=Item8=GestureTool=Total=0;Section=Pinned=INDEX_NONE;Gait=1;
 Power=Shoulder=Swap=GestureStrength=PoseTime=Decide=Startle=Alarm=Stuck=Hop=Hesitate=Weave=HoldPose=Flinch=0.f;
 GestureAge=2.f;GestureLength=.14f;Rest=1.1f;
 auto* Capsule=Driver->GetCapsuleComponent();
 auto* Move=Driver->GetCharacterMovement();
 Driver->SetActorHiddenInGame(false);
 Assembly->SetActorHiddenInGame(false);
 Driver->SetActorTickEnabled(true);
 Move->SetComponentTickEnabled(true);
 Body->SetComponentTickEnabled(true);
 Head->SetComponentTickEnabled(true);
 Body->SetVisibility(true,false);
 Body->SetHiddenInGame(false,false);
 Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Move->StopMovementImmediately();
 Look=Wanted=FRotator(0.,Yaw,0.);
 Driver->SetActorLocationAndRotation(Feet+FVector(0.,0.,Capsule->GetScaledCapsuleHalfHeight()+2.),Look,false,nullptr,ETeleportType::TeleportPhysics);
 Brain->SetControlRotation(Look);
 Move->SetMovementMode(MOVE_Walking);
 Move->FindFloor(Driver->GetActorLocation(),Move->CurrentFloor,false);
 Body->SetRelativeTransform(BodyBind);
 Body->InitAnim(true);
 if(Body->GetAnimInstance())ACmcSource5::ConfigureFeet8(*Body->GetAnimInstance());
 Hazards.Reset();Noticed.Reset();Open.Reset();
 Clock=GoalAge=Dodge=Settled=0.f;Here=0.;
 Direct=Mercy8=Blocked=false;
 LastSpot=Anchor=Goal=Centre();
 PlayerWas=Game->GetActorLocation();
 Heading=PlayerSpeed=Error=FVector::ZeroVector;
 Publish();
}

void AZeroRival::Publish()
{
 Brain->SetControlRotation(Look);
 const auto* Move=Driver->GetCharacterMovement();
 const bool Still=Move->IsMovingOnGround()&&Move->Velocity.SizeSquared2D()<4.;
 URunnerBridge5::Intent(*Driver,uint8(Gait),Still||Shoulder>.1f||Charging);
 Assembly->SetActorLocationAndRotation(Body->GetComponentLocation(),Body->GetComponentRotation());
 // Close shots need the finger set the glove was skinned to. Beyond a street
 // width the meshes can drop together: leader and followers share one level.
 const double Range=FVector::Dist(Game->Eye,Centre());
 const int32 Level8=Range<1650.?1:Range<3400.?2:3;
 if(Body->GetForcedLOD()!=Level8){
  if(auto* Sync=Assembly->FindComponentByClass<ULODSyncComponent>())Sync->ForcedLOD=Level8-1;
  for(auto* C:{Body.Get(),Head.Get(),Outfit.Get()})if(C)C->SetForcedLOD(Level8);
 }
 const FVector ToPlayer=(Game->GetActorLocation()-Centre()).GetSafeNormal();
 const double Side=FRotator::NormalizeAxis(ToPlayer.Rotation().Yaw-Driver->GetActorRotation().Yaw);
 UNovaFace6::Drive(Head,false,FVector2D(FMath::Clamp(Side/75.,-.6,.6),0.),Buried?(Game->Tape10?Game->Tape10->Lids():1.f):-1.f);
}

// The same key times as AZeroRunner::Pose, from this side's own state.
void AZeroRival::Pose(float D)
{
 const FShot* Pending=Game->Shots.FindByPredicate([](const FShot& S){return S.Side==1&&S.Windup>0.f;});
 const bool Holding=Pending!=nullptr,Preparing=Charging&&!Holding;
 if(!Holding)Swap=FMath::Max(0.f,Swap-D/.36f);
 GestureAge+=D;
 Shoulder=FMath::FInterpTo(Shoulder,(Charging||Holding||HoldPose>0.f)?1.f:0.f,D,10.f);
 HoldPose=FMath::Max(0.f,HoldPose-D);
 const int32 Shown=Holding?Pending->Tool:Swap>.58f&&!Preparing?Stowed:Tool;
 const bool Pair=Shown==1||Shown==2;
 const double Recovery=Pair?.46:Shown==3?.42:.47;
 const double T=Holding?GestureLength-FMath::Max(0.f,Pending->Windup-D):GestureAge;
 const double After=T-GestureLength;
 Item8=Shown;HandOff=Holding;
 if(Holding)PoseTime=.2f+.1f*float(GestureLength>0.f?FMath::Clamp(T/GestureLength,0.,1.):1.);
 else if(Preparing)PoseTime=.1f+.1f*FMath::SmoothStep(0.f,.82f,Power);
 else if(Shown==GestureTool&&After<Recovery)PoseTime=.3f+.2f*float(FMath::Clamp(After/Recovery,0.,1.));
 else PoseTime=.1f*Shoulder;
 const bool Away=Shown==3?Game->Shots.ContainsByPredicate([](const FShot& S){return S.Side==1&&S.Tool==3&&S.Windup<=0.f;}):
   Shown==0&&Total>0&&GestureTool==0&&!Holding&&!Preparing&&After<.56;
 for(int32 I=0;I<Held.Num();++I){
  const int32 Slot=Rival8::Slots[I];
  const bool Hide=Slot<7?Slot!=3+Shown||Away:Slot!=16+Shown||(!Preparing&&!Holding);
  Held[I]->SetActorHiddenInGame(Hide);
 }
 for(auto& Strip:Strings)Strip->SetActorHiddenInGame(!Pair);
}

void AZeroRival::DrawStrings()
{
 if(!Active||Buried||!Body||(Item8!=1&&Item8!=2))return;
 const auto Current=[&](int32 Slot){
  const auto* C=Item(Slot);
  return C->GetRelativeTransform()*Body->GetSocketTransform(C->GetAttachSocketName());
 };
 const bool Arc=Item8==1;
 const auto Model=Current(3+Item8);
 const double Size=Game->ItemScale44(Item8);
 const auto* Second=Item(16+Item8);
 const bool InHand=Second&&!Second->GetOwner()->IsHidden();
 const double After=GestureTool==Item8&&Total>0?double(GestureAge-GestureLength):-1.;
 const FVector Slack8=Model.TransformPositionNoScale((Arc?FVector(12.+Aim8::Twang(After),0.,0.):FVector(-4.+Aim8::Twang(After),0.,10.))*Size);
 FVector Join=Slack8;
 if(InHand){
  const auto Held8=Current(16+Item8);
  // The string meets the fingers when the stance is up.
  Join=FMath::Lerp(Slack8,Held8.TransformPositionNoScale(Arc?FVector(-41.6,.2,0.)*Held8.GetScale3D():FVector::ZeroVector),UNovaPost7::Contact(*Body));
 }
 for(int32 I=0;I<2;++I){
  const double Sign=I?1.:-1.;
  const FVector Edge=Model.TransformPositionNoScale((Arc?FVector(12.,0.,Sign*54.):FVector(0.,Sign*13.,14.))*Size);
  const FVector Axis=Join-Edge;
  Strings[I]->SetActorLocationAndRotation((Edge+Join)*.5,FRotationMatrix::MakeFromZ(Axis).Rotator());
  Strings[I]->SetActorScale3D(FVector(Arc?.0038:.005,Arc?.0038:.005,Axis.Size()*.01));
 }
}

void AZeroRival::Launch()
{
 auto& A=Game->Shots.AddDefaulted_GetRef();
 constexpr float Lower[]={510.f,1460.f,810.f,960.f},Span[]={1720.f,3270.f,2760.f,1900.f};
 A.Side=1;A.Tool=Tool;A.Power=Power;A.P=HandPoint(Tool);A.AimPoint=AimPoint;
 A.V=(Lower[Tool]+Span[Tool]*Power)*(AimPoint-A.P).GetSafeNormal();
 const auto* Prop=Item(Tool==1?17:Tool==2?18:3+Tool);
 A.Attitude=Prop->GetComponentRotation();
 auto* Copy=GetWorld()->SpawnActor<AStaticMeshActor>(A.P,A.Attitude);
 auto* M=Copy->GetStaticMeshComponent();
 M->SetMobility(EComponentMobility::Movable);
 M->SetCollisionProfileName(TEXT("NoCollision"));
 M->SetGenerateOverlapEvents(false);
 M->SetStaticMesh(Prop->GetStaticMesh());
 // The pellet is thumb-sized in the pouch. Keep it readable in flight.
 M->SetWorldScale3D(Prop->GetComponentScale()*(Tool==2?1.9:1.));
 for(int32 I=0;I<Prop->GetNumMaterials();++I)M->SetMaterial(I,Prop->GetMaterial(I));
 Copy->SetActorHiddenInGame(true);
 A.Model=Copy;
 A.Windup=Tool==0?.197f:Tool==3?.158f:.078f;
 GestureAge=0.f;GestureLength=A.Windup;GestureStrength=Power;GestureTool=Tool;
 Swap=0.f;Charging=false;Power=0.f;HoldPose=.45f;
 ++Total;++Throws;
}

// Distance from a projectile step to the capsule axis, less its radius.
double AZeroRival::Clearance(const FVector& A,const FVector& B,FVector* At) const
{
 const auto* Capsule=Driver->GetCapsuleComponent();
 const FVector C=Centre(),Half(0.,0.,Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere());
 FVector P,Q;
 FMath::SegmentDistToSegmentSafe(A,B,C-Half,C+Half,P,Q);
 if(At)*At=P;
 return FVector::Dist(P,Q)-Capsule->GetScaledCapsuleRadius();
}

void AZeroRival::Stagger(const FVector& Point,const FVector& Velocity,int32 Kind)
{
 if(!Alive())return;
 ++Hits;
 const FVector Push=Velocity.GetSafeNormal2D();
 Charging=false;Power=0.f;
 StunTime=Kind==2?.42f:.62f;
 Rest=FMath::Max(Rest,.8f);
 Driver->GetCharacterMovement()->Velocity+=Push*(Kind==1?210.:155.);
 if(!Simulated){
  Body->PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::ComponentTransformIsKinematic;
  Body->SetCollisionProfileName(TEXT("Ragdoll"));
  Body->SetCollisionResponseToAllChannels(ECR_Ignore);
  if(!FBody12::Old()){
   // Nothing on the street stops a flinch, but his own chest stops his arm. This channel is his alone.
   Body->SetCollisionObjectType(ECC_Destructible);
   Body->SetCollisionResponseToChannel(ECC_Destructible,ECR_Block);
  }
  Simulated=true;
 }
 // Only the upper body yields. Legs and pelvis stay with the movement graph.
 Body->SetAllBodiesBelowSimulatePhysics(TEXT("spine_02"),true,true);
 Flinch=.52f;
 Body->SetAllBodiesBelowPhysicsBlendWeight(TEXT("spine_02"),.62f);
 Body->AddImpulseToAllBodiesBelow(Push*(Kind==1?230.:170.)+FVector(0.,0.,35.),TEXT("spine_04"),true);
}

void AZeroRival::Bury(UPrimitiveComponent* Slab,const FVector& Point,const FVector& Velocity)
{
 if(!Alive())return;
 Buried=true;Charging=HandOff=Fleeing=false;BurialAge=0.f;BurialPoint=Point;
 BurialAxis=Velocity.GetSafeNormal2D();
 if(BurialAxis.IsNearlyZero())BurialAxis=(Centre()-Point).GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector);
 for(auto& Piece:Held)Piece->SetActorHiddenInGame(true);
 for(auto& Strip:Strings)Strip->SetActorHiddenInGame(true);
 const FVector Carried=Speed()*FVector(1.,1.,0.);
 auto* Move=Driver->GetCharacterMovement();
 Move->StopMovementImmediately();
 Move->DisableMovement();
 Driver->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Head->PrimaryComponentTick.TickGroup=TG_PostPhysics;
 Head->PrimaryComponentTick.EndTickGroup=TG_PostPhysics;
 Body->PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::ComponentTransformIsKinematic;
 Body->SetCollisionProfileName(TEXT("Ragdoll"));
 Body->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 Body->UpdateKinematicBonesToAnim(Body->GetComponentSpaceTransforms(),ETeleportType::TeleportPhysics,false,EAllowKinematicDeferral::DisallowDeferral);
 Body->ForEachBodyBelow(NAME_None,true,false,[](FBodyInstance* B){
  B->SetPositionSolverIterationCount(FBody12::Old()?48:96);
  B->SetVelocitySolverIterationCount(FBody12::Old()?8:12);
  B->SetOverrideIterationCounts(true);
 });
 Body->SetConstraintProfileForAll(TEXT("Ragdoll"),false);
 Body->SetAllBodiesSimulatePhysics(true);
 Body->SetAllBodiesPhysicsBlendWeight(1.f);
 Simulated=true;Flinch=0.f;
 if(Game->Body12)Game->Body12->Ease(*Body,1);
 const double Hit=FMath::Min(1050.,Velocity.Size());
 // R12. The slab is solid now and pushes by itself. The old kick on top of it threw him over his own head.
 // A stone or an arrow has nothing behind it, so there the kick is all he gets.
 const double Kick=!Slab?1.5:FBody12::Old()?1.:.45;
 Body->SetAllPhysicsLinearVelocity(Carried*.7+BurialAxis*(.22*Kick*Hit)+FVector(0.,0.,-.18*Hit));
 Body->AddImpulse(BurialAxis*(.20*Kick*Hit),TEXT("spine_04"),true);
 Body->WakeAllRigidBodies();
}

bool AZeroRival::Contact(float Dt)
{
 if(!Alive()||Dt<=0.f)return false;
 const auto* Capsule=Driver->GetCapsuleComponent();
 const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
 const FVector End=Centre(),Start=FVector::Dist(LastSpot,End)<220.?LastSpot:End;
 const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(Half));
 UStaticMeshComponent* Blow12=nullptr;
 FTransform Met12;
 auto Test=[&](AActor* Model)->bool{
  if(!Alive())return false;
  auto* C=Model?Cast<UStaticMeshComponent>(Model->GetRootComponent()):nullptr;
  if(!C||!C->GetStaticMesh())return false;
  const FTransform Now=C->GetComponentTransform();
  const FTransform* Known=Tracks.Find(C);
  const FTransform Before=Known?*Known:Now;
  Tracks.Add(C,Now);
  const FVector Travel=Now.GetLocation()-Before.GetLocation();
  const double Size=C->Bounds.SphereRadius;
  if(FVector::DistSquared(End,C->Bounds.Origin)>FMath::Square(Size+Half+60.+Travel.Size()))return false;
  const double Angle=Before.GetRotation().AngularDistance(Now.GetRotation());
  const double Spin=Angle*(Size+FVector::Dist(Now.GetLocation(),C->Bounds.Origin));
  // Leaning on a sleeping block is not an impact.
  if(-Travel.Z<110.*Dt&&Travel.Size()+Spin<235.*Dt)return false;
  const int32 Steps=FMath::Clamp(FMath::CeilToInt32(Angle/.1),1,6);
  FVector A=Now.TransformPositionNoScale(Before.InverseTransformPositionNoScale(Start));
  for(int32 I=1;I<=Steps;++I){
   const double T=double(I)/Steps;
   const FQuat Turn=Now.GetRotation()*FQuat::Slerp(Before.GetRotation(),Now.GetRotation(),T).Inverse();
   const FVector B=Now.GetLocation()+Turn.RotateVector(FMath::Lerp(Start,End,T)-FMath::Lerp(Before.GetLocation(),Now.GetLocation(),T));
   FHitResult Hit;
   if(C->SweepComponent(Hit,A,B,Turn,Shape,false)){
    const FVector Velocity=Travel/Dt;
    const FVector Extent=C->GetStaticMesh()->GetBounds().BoxExtent*Now.GetScale3D().GetAbs();
    const FVector Point=Hit.bStartPenetrating?End+FVector(0.,0.,Half*.6):FVector(Hit.ImpactPoint);
    // Same limit as Nova's knock-down: small and slow pieces only stagger.
    if(!Weight8::Lethal(*C,Velocity,Point.Z-End.Z)||Extent.GetMax()<=62.5&&8.*Extent.X*Extent.Y*Extent.Z<180000.&&Velocity.Size()<1350.){
     if(StunTime<=0.f&&!Game->Grit12(1,Point,Velocity))Stagger(Point,Velocity,0);
     return false;
    }
    // Where it met him, not where the frame ended.
    const double At12=FMath::Clamp((I-1+double(Hit.Time))/Steps,0.,1.);
    Blow12=C;Met12=FTransform(FQuat::Slerp(Before.GetRotation(),Now.GetRotation(),At12).GetNormalized(),FMath::Lerp(Before.GetLocation(),Now.GetLocation(),At12),Now.GetScale3D());
    Bury(C,Point,Velocity);
    return true;
   }
   A=B;
  }
  return false;
 };
 bool Struck=false;
 for(auto& F:Game->Masonry)if(F.Large&&Test(F.Model.Get())){Struck=true;break;}
 if(!Struck)for(auto& F:Game->Runout)if(F.Large&&Test(F.Model.Get())){Struck=true;break;}
 if(Struck&&Blow12&&!FBody12::Old()){
  // The slab is as solid for him as it is for the player.
  Blow12->SetWorldLocationAndRotation(Met12.GetLocation(),Met12.GetRotation(),false,nullptr,ETeleportType::TeleportPhysics);
  Game->Revive12(Blow12->GetOwner());
  // As over the player: the blow is spent on him, the rest of the way down the slab leans on what is under it.
  if(Blow12->IsSimulatingPhysics()){
   const FVector V=Blow12->GetPhysicsLinearVelocity();
   Blow12->SetUseCCD(true);
   Blow12->SetAngularDamping(8.f);
   Blow12->SetLinearDamping(5.f);
   Blow12->SetPhysicsAngularVelocityInRadians(Blow12->GetPhysicsAngularVelocityInRadians()*.18);
   Blow12->SetPhysicsLinearVelocity(FVector(V.X*.17,V.Y*.17,FMath::Clamp(V.Z*.17,-190.,0.)));
  }
 }
 LastSpot=End;
 if(Tracks.Num()>320)for(auto It=Tracks.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 return Struck;
}

void AZeroRival::AfterSolver(float Dt)
{
 // Chaos has just moved every slab. Close the gap before this exposure.
 if(Alive()&&Contact(Dt))Game->RivalBuried8();
 Steps(Dt);
}

// His boots on the wet street, from the final pose. The player hears where he
// is and whether he runs. Same surfaces and recordings as Nova, set lower.
void AZeroRival::Steps(float Dt)
{
 StrideAge[0]+=Dt;StrideAge[1]+=Dt;
 if(!Alive()||!Driver||!Body->IsRegistered())return;
 const bool Air=Driver->GetCharacterMovement()->IsFalling();
 if(Air){Aloft=true;Planted[0]=Planted[1]=false;return;}
 const double Pace=Speed().Size2D();
 for(int32 Side=0;Side<2;++Side){
  const FVector P=Body->GetBoneLocation(Side?TEXT("ball_r"):TEXT("ball_l"));
  FHitResult Hit;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(Steps8),false,Driver);
  Query.AddIgnoredActor(Assembly);Query.AddIgnoredActor(Game);
  Query.bReturnPhysicalMaterial=true;
  const bool Traced=GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0.,0.,12.),P-FVector(0.,0.,34.),ECC_Visibility,Query);
  const double Ground=Traced?FMath::Max(Game->PavingZ(P),Hit.ImpactPoint.Z):Game->PavingZ(P);
  const double Gap=P.Z-Ground;
  if(Gap>7.5){Planted[Side]=false;continue;}
  if(Planted[Side]||Gap>5.2)continue;
  Planted[Side]=true;
  const TCHAR* Sync=Side?TEXT("rival_foot_r"):TEXT("rival_foot_l");
  if(Aloft){
   Aloft=false;StrideAge[0]=StrideAge[1]=0.f;
   Game->Cue42("Land",Sync,P,1.f);
   continue;
  }
  if(Pace<35.||StrideAge[Side]<.16f)continue;
  StrideAge[Side]=0.f;
  const int32 Type=Game->Surface42(P,Ground,Hit);
  const TCHAR* Name=Type==SurfaceType2?TEXT("Rubble"):Type==SurfaceType3?TEXT("Grate"):Type==SurfaceType5?TEXT("Deep"):
   Type==SurfaceType4?TEXT("Puddle"):Pace>410.?TEXT("Sprint"):TEXT("Wet");
  Game->Cue42(Name,Sync,P,Pace>410.?1.15f:.95f);
 }
}

void AZeroRival::Advance(float Dt,bool Fight,bool Mercy)
{
 if(!Active||!Driver)return;
 Mercy8=Mercy;
 Body->PrimaryComponentTick.EndTickGroup=TG_PrePhysics;
 if(Buried){
  BurialAge+=Dt;
  // The same fine steps as for the player while slabs and limbs meet.
  if(BurialAge<1.5f&&!FBody12::Old())if(auto* Scene=GetWorld()->GetPhysicsScene())if(auto* Solver=Scene->GetSolver()){
   Solver->SetMaxDeltaTime_External(1.f/240.f);
   Solver->SetMaxSubSteps_External(22);
  }
  Publish();
  return;
 }
 if(Flinch>0.f){
  Flinch=FMath::Max(0.f,Flinch-Dt);
  if(Flinch>0.f)Body->SetAllBodiesBelowPhysicsBlendWeight(TEXT("spine_02"),.62f*FMath::SmoothStep(0.f,.34f,Flinch));
  else RestBody(0.f);
 }
 StunTime=FMath::Max(0.f,StunTime-Dt);
 Observe(Dt);
 if(Puppet8){
  StunTime=0.f;
 }else if(Fight&&StunTime<=0.f){
  Think(Dt);
  Attack(Dt);
  Navigate(Dt);
 }else{
  Charging=false;Power=0.f;Gait=0;
  if(!Fight)Wanted=FRotator(0.,(Game->GetActorLocation()-Centre()).Rotation().Yaw,0.);
 }
 Look=FMath::RInterpConstantTo(Look,Wanted,Dt,Charging?300.f:420.f);
 Look.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch),-55.,68.);
 Pose(Dt);
 Publish();
}
