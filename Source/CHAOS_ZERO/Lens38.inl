// The camera manager can update after the actor's post-physics tick.
// Align the reconstructed overlay with the view at screenshot delivery.
if(!Ambient37&&PC&&PC->PlayerCameraManager&&Frame>0){
 const FMinimalViewInfo& View38=PC->PlayerCameraManager->GetCameraCacheView();
 const FQuat Att38=View38.Rotation.Quaternion();
 const FVector At38=View38.Location;
 const bool FP38=View38.bUseFirstPersonParameters;
 const FString Trace38=FString::Printf(TEXT("%d,%llu,%d,%d,%d,%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f,%.6f,%.6f\n"),
  int(Frame)-1,(unsigned long long)GFrameCounter,W,H,int(FP38),At38.X,At38.Y,At38.Z,Att38.X,Att38.Y,Att38.Z,Att38.W,
  double(FP38?View38.FirstPersonFOV:View38.FOV),double(FP38?View38.FirstPersonScale:1.f));
 LensTrace38+=Trace38;
}
