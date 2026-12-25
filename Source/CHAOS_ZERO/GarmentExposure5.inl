// Check the actual Fit01 follower on every exposure. Record failed frames
// too, so the original images and traces remain available for diagnosis.
{
 auto* Model7=NovaBody6.Get();
 auto* Coat7=NovaOutfit6.Get();
 const int32 BodyLod7=Model7?Model7->GetPredictedLODLevel():INDEX_NONE;
 const int32 CoatLod7=Coat7?Coat7->GetPredictedLODLevel():INDEX_NONE;
 const bool Bound7=Model7&&Coat7&&Model7==NativeBody.Get()&&
    Coat7->GetAttachParent()==Model7&&Coat7->LeaderPoseComponent.Get()==Model7&&
    Coat7->IsRegistered()&&!Coat7->IsComponentTickEnabled()&&!Coat7->IsSimulatingPhysics()&&
    Coat7->GetComponentTransform().Equals(Model7->GetComponentTransform(),1.e-4f);
 const bool Visible7=Bound7&&BodyLod7==0&&CoatLod7==0&&
    Coat7->IsVisible()&&Model7->IsVisible()&&!Coat7->bHiddenInGame&&!Model7->bHiddenInGame&&
    Coat7->IsFirstPersonRelevant()==Model7->IsFirstPersonRelevant()&&
    Coat7->LightingChannels.bChannel0==Model7->LightingChannels.bChannel0&&
    Coat7->LightingChannels.bChannel1==Model7->LightingChannels.bChannel1&&
    Coat7->LightingChannels.bChannel2==Model7->LightingChannels.bChannel2;
 const bool Materials7=Visible7&&GetNameSafe(Coat7->GetSkeletalMeshAsset())==TEXT("SK_NovaOutfit6")&&
    GetNameSafe(Model7->GetSkeletalMeshAsset())==TEXT("SKM_Nova7")&&
    (GetNameSafe(Model7->GetMaterial(0))==TEXT("MI_NovaBody6")||GetNameSafe(Model7->GetMaterial(0))==TEXT("MI_Body_Baked"))&&
    GetNameSafe(Coat7->GetMaterial(0))==(FParse::Param(FCommandLine::Get(),TEXT("ZeroSleeve7"))?
        TEXT("M_NovaSleeve7"):TEXT("M_NovaCuff7"))&&
    GetNameSafe(Coat7->GetMaterial(1))==TEXT("M_U5_SealB1")&&
    Coat7->IsMaterialSectionShown(0,CoatLod7)&&Coat7->IsMaterialSectionShown(1,CoatLod7);
 if(!Materials7){
  Report+=FString::Printf(TEXT("FAIL Nova7 Fit01 frame %d bound=%d visible=%d lod=%d/%d materials=%s %s %s\n"),
    int32(Frame)-1,int(Bound7),int(Visible7),BodyLod7,CoatLod7,*GetNameSafe(Model7?Model7->GetMaterial(0):nullptr),
    *GetNameSafe(Coat7?Coat7->GetMaterial(0):nullptr),*GetNameSafe(Coat7?Coat7->GetMaterial(1):nullptr));
  ++Failures;
 }else if(!FilmFrames)Report+=TEXT("PASS Nova7 Fit01 garment exposure checks enabled\n");
}
