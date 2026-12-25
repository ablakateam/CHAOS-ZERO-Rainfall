// Optional Fit01 facing from Scripts/Collar6.py. The Face skeleton includes
// spine_05, follows the same body and propagates first-person visibility.
// Never parent to a jaw joint or a moving cloth vertex.
if(NovaOutfit6&&NovaHead6&&NovaHead6->GetSkeletalMeshAsset()&&
   !FParse::Param(FCommandLine::Get(),TEXT("ZeroNoCollar6"))){
 const FString InsertPackage6=TEXT("/Game/MetaHuman6/Outfit/Collar01/SM_NovaCollar6");
 if(FPackageName::DoesPackageExist(InsertPackage6)){
  auto* InsertMesh6=LoadObject<UStaticMesh>(nullptr,*(InsertPackage6+TEXT(".SM_NovaCollar6")));
  const auto& InsertRig6=NovaHead6->GetSkeletalMeshAsset()->GetRefSkeleton();
  const FName InsertBone6(TEXT("spine_05"));
  const int32 BindIndex6=InsertRig6.FindBoneIndex(InsertBone6);
  if(!InsertMesh6||InsertMesh6->GetStaticMaterials().Num()!=4||BindIndex6==INDEX_NONE)return false;
  FTransform BindSpine6=FTransform::Identity;
  for(int32 J6=BindIndex6;J6!=INDEX_NONE;J6=InsertRig6.GetParentIndex(J6))
   BindSpine6*=InsertRig6.GetRefBonePose()[J6];
  const FTransform InsertOrigin6(FVector(0.,-.5,145.));
  const FTransform LocalInsert6=InsertOrigin6.GetRelativeTransform(BindSpine6);
  auto* Insert6=NewObject<UStaticMeshComponent>(NovaActor6,TEXT("NovaCollar6"),RF_Transient);
  Insert6->SetupAttachment(NovaHead6,InsertBone6);
  Insert6->SetMobility(EComponentMobility::Movable);
  Insert6->SetStaticMesh(InsertMesh6);
  Insert6->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Insert6->SetGenerateOverlapEvents(false);
  Insert6->SetCanEverAffectNavigation(false);
  Insert6->SetReceivesDecals(false);
  Insert6->SetRelativeTransform(LocalInsert6);
  Insert6->RegisterComponent();
  if(!Insert6->IsRegistered()||Insert6->GetAttachSocketName()!=InsertBone6)return false;
  const FVector Offset6=LocalInsert6.GetTranslation();
  const FQuat Orient6=LocalInsert6.GetRotation();
  const FVector Scale6=LocalInsert6.GetScale3D();
  UE_LOG(LogTemp,Display,TEXT("Nova6 collar %s spine_05 %.7f %.7f %.7f %.9f %.9f %.9f %.9f %.7f %.7f %.7f"),
         *InsertMesh6->GetPathName(),Offset6.X,Offset6.Y,Offset6.Z,Orient6.X,Orient6.Y,Orient6.Z,Orient6.W,
         Scale6.X,Scale6.Y,Scale6.Z);
 }
}
