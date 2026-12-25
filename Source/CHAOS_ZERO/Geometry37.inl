// Test only. Record the published pose and actual model transforms, including
// the actor's non-uniform display scale. The offline sampler skins source FBX
// vertices in double precision without retaining CPU mesh buffers in shipping.
if(WithProps){
 FString Rows37;
 Rows37.Reserve(12500);
 const auto Vector37=[&](const FVector& P){
  Rows37+=FString::Printf(TEXT(",%.7f,%.7f,%.7f"),P.X,P.Y,P.Z);
 };
 const auto Transform37=[&](const FTransform& Tx){
  Vector37(Tx.GetLocation());
  const FQuat Q=Tx.GetRotation();
  Rows37+=FString::Printf(TEXT(",%.9f,%.9f,%.9f,%.9f"),Q.X,Q.Y,Q.Z,Q.W);
  Vector37(Tx.GetScale3D());
  Rows37+=TEXT("\n");
 };
 FMinimalViewInfo View37;
 View37.Location=Eye;
 View37.Rotation=Look;
 View37.FOV=FirstFov-12.f*Shoulder;
 if(PC&&PC->PlayerCameraManager)View37=PC->PlayerCameraManager->GetCameraCacheView();
 Rows37=FString::Printf(TEXT("pose,%d,%.4f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f"),
  int(Frame),double(Clock),int(Item44),int(ArmsRaised44),double(Obstruction36),
  double(Swap),double(PoseTime44),double(Power),double(ArmsRaised44?View37.FirstPersonFOV:View37.FOV));
 Transform37(FTransform(View37.Rotation,View37.Location,FVector(ArmsRaised44?View37.FirstPersonScale:1.f)));
 NativeHeader=Rows37;
}
