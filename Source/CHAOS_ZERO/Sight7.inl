// Full Look5 only. The original tripod is still recorded on every frame.
// The gameplay solver has already run before ReviewImpact overrides V. Blend
// to its complete lens after physical contact, with no pose or body override.
if(FParse::Param(FCommandLine::Get(),TEXT("ZeroLookMovie6"))){
 const bool Locked7=FParse::Param(FCommandLine::Get(),TEXT("ZeroLockedLook7"));
 const FVector Tripod7=V.Location;
 const FRotator FixedRot7=V.Rotation;
 const float FixedFov7=V.FOV;
 const bool Live7=Crushed&&Finale5.Active;
 const double Blend7=(!Locked7&&Live7)?FMath::SmoothStep(.0,.285,double(Finale5.Age)):0.;
 if(Blend7>0.){
  V.Location=FMath::Lerp(Tripod7,PlayAt7,Blend7);
  V.Rotation=FQuat::Slerp(FixedRot7.Quaternion(),PlayRot7.Quaternion(),Blend7).Rotator();
  V.FOV=float(FMath::Lerp(double(FixedFov7),double(PlayFov7),Blend7));
 }

 // Record both sightlines at the same simulation time. Physics queries can
 // report an aggregate hull before its visible silhouette, so these are
 // diagnostics alongside the two original films, never a visibility mask.
 FCollisionObjectQueryParams Mask7(ECC_WorldStatic);
 Mask7.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask7.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip7(NAME_None,false,this);
 if(Source5)Skip7.AddIgnoredActor(Source5.Get());
 const FString File7=Folder/TEXT("sight7.csv");
 FString Trace7;
 if(IFileManager::Get().FileSize(*File7)<0)
  Trace7+=TEXT("frame,engine,age,live,locked,blend,fixed_x,fixed_y,fixed_z,fixed_pitch,fixed_yaw,fixed_roll,fixed_hfov,")
          TEXT("play_x,play_y,play_z,play_pitch,play_yaw,play_roll,play_hfov,view_x,view_y,view_z,view_pitch,view_yaw,view_roll,view_hfov,")
          TEXT("fixed_head,fixed_chest,play_head,play_chest,view_head,view_chest,upper_left,centre,upper_tri,centre_tri,steel_path\n");
 Trace7+=FString::Printf(TEXT("%d,%llu,%.7f,%d,%d,%.7f"),Index5,(unsigned long long)GFrameCounter,double(Finale5.Age),int(Live7),int(Locked7),Blend7);
 auto Record7=[&](FVector At7,FRotator Look7,float HFov7){
  Trace7+=FString::Printf(TEXT(",%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f"),At7.X,At7.Y,At7.Z,Look7.Pitch,Look7.Yaw,Look7.Roll,double(HFov7));
 };
 Record7(Tripod7,FixedRot7,FixedFov7);
 Record7(PlayAt7,PlayRot7,PlayFov7);
 Record7(V.Location,V.Rotation,V.FOV);
 TArray<FString> SeenSteel7;
 auto Probe7=[&](FVector At7,FVector End7){
  FHitResult Block7;
  if(!GetWorld()->LineTraceSingleByObjectType(Block7,At7,End7,Mask7,Skip7))return FString(TEXT("clear"));
  const auto* HitPart7=Block7.GetComponent();
  const auto* Static7=Cast<UStaticMeshComponent>(HitPart7);
  const FString Mesh7=Static7?GetNameSafe(Static7->GetStaticMesh()):GetNameSafe(HitPart7);
  if(Skip7.bTraceComplex&&Static7&&Block7.FaceIndex>=0){
   // The original, H710 and folded steel sets share short object names.
   if(Mesh7==TEXT("Cell379")||Mesh7==TEXT("Cell3710")||Mesh7==TEXT("Cell3711"))
    SeenSteel7.AddUnique(GetPathNameSafe(Static7->GetStaticMesh()));
   int32 Section7=INDEX_NONE;
   const auto* Surface7=Static7->GetMaterialFromCollisionFaceIndex(Block7.FaceIndex,Section7);
   return FString::Printf(TEXT("%s:%.1f:%s:%d"),*Mesh7,double(Block7.Distance),*GetNameSafe(Surface7),Block7.FaceIndex);
  }
  return FString::Printf(TEXT("%s:%.1f"),*Mesh7,double(Block7.Distance));
 };
 const FVector Head7=NativeBody->GetBoneLocation(TEXT("head"));
 const FVector Spine7=NativeBody->GetBoneLocation(TEXT("spine_05"));
 for(FVector At7:{Tripod7,PlayAt7,V.Location}){
  Trace7+=TEXT(",")+Probe7(At7,Head7);
  Trace7+=TEXT(",")+Probe7(At7,Spine7);
 }
 const double Extent7=FMath::Tan(FMath::DegreesToRadians(.5*double(FixedFov7)));
 // The first flange crosses the frame roughly two ticks before it is
 // within 5.5 m. Include its approach without changing the camera.
 constexpr double TraceRange7=1350.;
 for(bool Detail7:{false,true}){
  Skip7.bTraceComplex=Detail7;
  Skip7.bReturnFaceIndex=Detail7;
  Trace7+=TEXT(",");
  for(double Y7:{.08,.18,.28,.38})for(double X7:{.06,.18,.30,.42}){
   const FVector Offset7=FixedRot7.RotateVector(FVector(1.,(2.*X7-1.)*Extent7,(1.-2.*Y7)*Extent7*9./16.));
   Trace7+=Probe7(Tripod7,Tripod7+Offset7*TraceRange7)+TEXT("|");
  }
  Trace7+=TEXT(",")+Probe7(Tripod7,Tripod7+FixedRot7.Vector()*TraceRange7);
 }
 Trace7+=TEXT(",")+FString::Join(SeenSteel7,TEXT("|"))+TEXT("\n");
 if(!FFileHelper::SaveStringToFile(Trace7,*File7,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){
  ++Failures;Report+=TEXT("FAIL Look5 sight trace write\n");
 }
}
