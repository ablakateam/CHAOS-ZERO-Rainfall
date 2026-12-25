// Optional H508 section fallback. Included inside NovaMotion5, after AddFaceContact.
// B15 is the only evaluation graph, morph owner and rigid body. H508 supplies
// the original garment section, including both gloves and the six palm edits.
static bool AttachGarment(USkeletalMeshComponent& Main)
{
 auto* Current=Main.GetSkeletalMeshAsset();
 if(!Current||Current->GetPathName()!=TEXT("/Game/Zero/B15/SK_NovaB1.SK_NovaB1")||
    !Main.IsRegistered()||!Main.GetOwner())return false;
 auto* Prior=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Zero/B1/SK_NovaB1.SK_NovaB1"));
 if(!Prior||Prior->GetLODNum()!=2||Current->GetLODNum()!=2||
    Prior->GetSkeleton()!=Current->GetSkeleton()||Prior->GetPhysicsAsset()!=Current->GetPhysicsAsset()||
    Prior->GetMaterials().Num()!=11||Current->GetMaterials().Num()!=11)return false;
 const FName Garment(TEXT("Nova40Leather"));
 const int32 Slot=Main.GetMaterialIndex(Garment);
 if(Slot==INDEX_NONE||!Main.GetMaterial(Slot)||Main.GetMaterial(Slot)->GetPathName()!=
    (NovaStyle5::Umber()?
     TEXT("/Game/Zero/PortraitFix5/M_U5_Nova40Leather.M_U5_Nova40Leather"):
     TEXT("/Game/Zero/B15/M_Hands15.M_Hands15")))return false;
 for(int32 K=0;K<11;++K)
  if(Prior->GetMaterials()[K].MaterialSlotName!=Current->GetMaterials()[K].MaterialSlotName)return false;
 const auto& A=Current->GetRefSkeleton();
 const auto& B=Prior->GetRefSkeleton();
 // GetNum includes animation-only ankle goals. FBX stores 67 raw bones.
 UE_LOG(LogTemp,Display,TEXT("Nova15 garment skeleton raw %d/%d with virtual goals %d/%d"),
        A.GetRawBoneNum(),B.GetRawBoneNum(),A.GetNum(),B.GetNum());
 if(A.GetRawBoneNum()!=67||B.GetRawBoneNum()!=67||B.GetNum()!=A.GetNum())return false;
 // Same joint-wise tolerances and quaternion double-cover handling as
 // DetailImport5.compare_pose. This never changes the glove comparisons.
 auto Match=[](const FTransform& X,const FTransform& Y,bool Local){
  if(X.ContainsNaN()||Y.ContainsNaN())return false;
  const FQuat U=X.GetRotation(),V=Y.GetRotation();
  const double D=((U|V)<0. ? U+V : U-V).Size();
  return FMath::Abs(U.Size()-1.)<.00001&&FMath::Abs(V.Size()-1.)<.00001&&
   D<=(Local?.000025:.00008)&&
   FVector::Distance(X.GetTranslation(),Y.GetTranslation())<=(Local?.0005:.003)&&
   FVector::Distance(X.GetScale3D(),Y.GetScale3D())<=(Local?.00002:.00008);
 };
 TArray<FTransform> WorldA,WorldB;
 WorldA.Reserve(A.GetNum());
 WorldB.Reserve(B.GetNum());
 for(int32 K=0;K<A.GetNum();++K){
  const int32 Parent=A.GetParentIndex(K);
  if(A.GetBoneName(K)!=B.GetBoneName(K)||Parent!=B.GetParentIndex(K))return false;
  const auto& X=A.GetRefBonePose()[K];
  const auto& Y=B.GetRefBonePose()[K];
  if(K<A.GetRawBoneNum()&&!Match(X,Y,true)){
   UE_LOG(LogTemp,Error,TEXT("Nova15 garment local bind %d"),K);
   return false;
  }
  WorldA.Add(Parent==INDEX_NONE?X:X*WorldA[Parent]);
  WorldB.Add(Parent==INDEX_NONE?Y:Y*WorldB[Parent]);
  if(!Match(WorldA[K],WorldB[K],false)){
   UE_LOG(LogTemp,Error,TEXT("Nova15 garment component bind %d"),K);
   return false;
  }
 }

 const FName Label(TEXT("NovaGarmentFollower5"));
 auto* Owner=Main.GetOwner();
 if(FindObjectFast<USkeletalMeshComponent>(Owner,Label))return false;
 auto* Layer=NewObject<USkeletalMeshComponent>(Owner,Label,RF_Transient);
 Owner->AddInstanceComponent(Layer);
 Layer->SetupAttachment(&Main);
 Layer->SetRelativeTransform(FTransform::Identity);
 Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Layer->SetGenerateOverlapEvents(false);
 Layer->SetCanEverAffectNavigation(false);
 Layer->bUseBoundsFromLeaderPoseComponent=true;
 Layer->bIgnoreLeaderPoseComponentLOD=false;
 Layer->SetSkeletalMesh(Prior);
 Layer->SetMaterial(Slot,Main.GetMaterial(Slot));
 Layer->SetLightingChannels(Main.LightingChannels.bChannel0,Main.LightingChannels.bChannel1,Main.LightingChannels.bChannel2);
 Layer->SetLeaderPoseComponent(&Main,true,false);
 Layer->RegisterComponent();
 auto Reject=[&](){
  UE_LOG(LogTemp,Error,TEXT("Nova15 garment invalid state registered %d physics %d pose %d slot %d"),
         int(Layer->IsRegistered()),int(Layer->IsPhysicsStateCreated()),int(Layer->LeaderPoseComponent.Get()==&Main),
         Layer->GetMaterialIndex(Garment));
  for(int32 L=0;L<2;++L)Main.ShowMaterialSection(Slot,INDEX_NONE,true,L);
  Layer->DestroyComponent();
  return false;
 };
 if(!Layer->IsRegistered()||Layer->IsPhysicsStateCreated()||Layer->LeaderPoseComponent.Get()!=&Main||
    Layer->GetMaterialIndex(Garment)!=Slot)return Reject();
 for(int32 L=0;L<2;++L){
  // INDEX_NONE bypasses LOD section remapping. ShowMaterialSection then
  // addresses the final material IDs shared by all chunks in that slot.
  for(int32 K=0;K<11;++K)Layer->ShowMaterialSection(K,INDEX_NONE,K==Slot,L);
  Main.ShowMaterialSection(Slot,INDEX_NONE,false,L);
  for(int32 K=0;K<11;++K)
   if(Layer->IsMaterialSectionShown(K,L)!=(K==Slot)||Main.IsMaterialSectionShown(K,L)!=(K!=Slot))return Reject();
 }
 if(Layer->GetMaterial(Slot)!=Main.GetMaterial(Slot))return Reject();
 if(NovaStyle5::Umber()){
  UE_LOG(LogTemp,Display,TEXT("PortraitFix5 follower %s"),*GetNameSafe(Layer->GetMaterial(Slot)));
 }
 UE_LOG(LogTemp,Display,TEXT("Nova15 H508 garment ready %s slot %d"),*Prior->GetPathName(),Slot);
 return true;
}
