// Development portrait only. Measurements from Scripts/CompareFace45.py.
// Transform camera, target and lights through exactly the same skin frame.
// The head keeps its real live animation. Use three cuts, avoiding lens drift.
const auto& Rig45=NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton();
const int Head45=Rig45.FindBoneIndex(TEXT("hood31"));
if(Head45!=INDEX_NONE){
 const FTransform Skin45=FAnimationRuntime::GetComponentSpaceTransformRefPose(Rig45,Head45).Inverse()*
                         NativeBody->GetBoneTransform(Head45);
 const int View45=Frame<=80?0:Frame<=160?1:2;
 const FVector Lens45[]={{121.904041,.835991,151.286988},{91.77521,-79.65636,154.55265},{2.64012,-119.94112,163.0424}};
 const FVector At45=Skin45.TransformPosition(View45==2?FVector(1.77284,.05250,162.11084):
                                          FVector(2.390188,.056521,162.053666));
 V.Location=Skin45.TransformPosition(Lens45[View45]);
 const FVector Up45=Skin45.TransformVectorNoScale(FVector(.09217,.005896,.995725));
 V.Rotation=FRotationMatrix::MakeFromXZ(At45-V.Location,Up45).Rotator();
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.FOV=23.403263f;
 if(PC&&PC->PlayerCameraManager&&(Frame==1||Frame==81||Frame==161))
  PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 struct FEmitter45{FVector Delta;float Watts;FLinearColor Tint;float Width;};
 const FEmitter45 Lights[]={
  {{54.4934,15.4025,3.903},.49f,{1,.91f,.78f},6.1f},
  {{85.5685,51.9175,60.0634},18.f,{1,.83f,.66f},72.f},
  {{54.6776,-71.5069,21.4736},10.f,{.52f,.76f,1},62.f},
  {{-36.0211,-40.9752,52.7874},24.f,{.22f,.76f,1},45.f},
  {{-24.3046,73.9059,13.8637},9.f,{1,.41f,.18f},43.f}};
 NativeBody->SetLightingChannels(false,true,false);
 // The comparison uses a separate light channel after the title initializes.
 for(USceneComponent* Attached5:NativeBody->GetAttachChildren()){
  if(auto* Layer5=Cast<UPrimitiveComponent>(Attached5);Layer5&&
     (Layer5->GetFName()==TEXT("NovaPortraitGroom5")||Layer5->GetFName()==TEXT("NovaTie5")||Layer5->GetFName()==TEXT("NovaGarmentFollower5"))&&
     Layer5->IsRegistered()&&!Layer5->LightingChannels.bChannel1)
   Layer5->SetLightingChannels(false,true,false);
 }
 // Rect emitters have equal area to the Blender disks. Candela scale is
 // kept fixed for both takes. No lumen or exposure equivalence is assumed.
 for(int I45=0;I45<5;++I45){
  const auto& Spec45=Lights[I45];
  const FName Name45(*FString::Printf(TEXT("FaceLight45_%d"),I45));
  auto* Lamp45=FindObjectFast<URectLightComponent>(this,Name45);
  if(!Lamp45){
   Lamp45=NewObject<URectLightComponent>(this,Name45);
   Lamp45->SetMobility(EComponentMobility::Movable);
   Lamp45->SetLightingChannels(false,true,false);
   Lamp45->SetIntensityUnits(ELightUnits::Candelas);
   Lamp45->SetIntensity(Spec45.Watts*.27f);
   Lamp45->SetLightColor(Spec45.Tint,false);
   Lamp45->SetSourceWidth(Spec45.Width*.886227f);
   Lamp45->SetSourceHeight(Spec45.Width*.886227f);
   Lamp45->SetAttenuationRadius(350.f);
   Lamp45->SetVolumetricScatteringIntensity(0.f);
   Lamp45->SetCastShadows(I45==1);
   Lamp45->RegisterComponent();
   UE_LOG(LogTemp,Display,TEXT("B1 comparison lamp %d"),I45);
  }
  const FVector Eye45=At45+Skin45.TransformVectorNoScale(Spec45.Delta);
  Lamp45->SetWorldLocationAndRotation(Eye45,(At45-Eye45).Rotation());
 }
}
