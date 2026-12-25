// Last camera-only override in CalcCamera. Do not change simulation Eye,
// collision, character transforms, post-process colour, lights or exposure.
if(Capture&&Reel42=="Look5"&&NativeBody&&NativeBody->GetSkeletalMeshAsset()){
 const int32 Index5=FMath::Max(0,int32(Frame)-1);
 const auto& Shot5=CZLook5::At(Index5);
 if(Index5==Shot5.Begin&&Index5!=501&&PC&&PC->PlayerCameraManager)
  PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.bUseFirstPersonParameters=false;
 V.FOV=Shot5.HFov;
 // Solve the pinhole projection for a chosen normalized screen anchor.
 // Horizontal FOV is authored, never read from the generated movie.
 const double Half5=FMath::Tan(FMath::DegreesToRadians(.5*double(Shot5.HFov)));
 const auto Place5=[&](const FVector& Point5,FRotator Facing5,double Depth5,double U5,double Y5){
  V.Rotation=Facing5;
  V.Location=Point5-Facing5.RotateVector(FVector(Depth5,(2.*U5-1.)*Half5*Depth5,
                                                 (1.-2.*Y5)*Half5*Depth5*9./16.));
 };
 const FVector Waist5=GetActorLocation()-FVector(0.,0.,8.);
 if(Index5<240){
  auto* Visible5=PresentedBody();
  const FVector Head5=NovaBody6?NovaBody6->GetBoneLocation(TEXT("head"))+FVector(0.,0.,7.):Visible5&&Visible5->GetBoneIndex(TEXT("hood31"))>=0?
      Visible5->GetBoneLocation(TEXT("hood31"))+FVector(0.,0.,6.):Waist5+FVector(0.,0.,65.);
  // In take zero the body exits on -Y. Keep the lens on that side of
  // the street, clear of the near support and the underside of the slab.
  if(Index5<CZLook5::Shots[1].Begin){
   Place5(Head5,FRotator(10.,142.,0.),302.,.44,.393);
  }else if(Index5<CZLook5::Shots[2].Begin){
   Place5(FVector(Head5.X,Head5.Y,20.),FRotator(8.,141.,0.),257.,.414,.755);
   V.Location.Z=FMath::Max(18.,V.Location.Z);
  }else{
   Place5(Head5,FRotator(6.8,44.,0.),163.,.390,.694);
   V.Location.Z=FMath::Max(16.,V.Location.Z);
  }
 }else if(Index5<320){
  Place5(Waist5,FRotator(-.5,0.,0.),466.,.39,.693);
 }else if(Index5<380){
  // Use the animated B1 bind-space eye reference from FaceLight45. The
  // actual gameplay lighting is retained. Do not attach the portrait rig.
  const auto& Rig5=NativeBody->GetSkeletalMeshAsset()->GetRefSkeleton();
  const int32 FaceIndex5=Rig5.FindBoneIndex(TEXT("head"));
  if(FaceIndex5!=INDEX_NONE){
   const FTransform Skin5=FAnimationRuntime::GetComponentSpaceTransformRefPose(Rig5,FaceIndex5).Inverse()*
        NativeBody->GetBoneTransform(FaceIndex5);
   const FVector FaceAt5=Skin5.TransformPosition(FVector(2.39,.057,162.05));
   const FVector Direction5=Skin5.TransformVectorNoScale(FVector(-1.,.17,-.075));
   Place5(FaceAt5,Direction5.Rotation(),113.,.679,.317);
   P.bOverride_DepthOfFieldFocalDistance=true;P.DepthOfFieldFocalDistance=108.f;
   P.bOverride_DepthOfFieldFstop=true;P.DepthOfFieldFstop=2.65f;
   P.bOverride_DepthOfFieldSensorWidth=true;P.DepthOfFieldSensorWidth=36.f;
  }
 }else if(Index5<440){
  Place5(Waist5,FRotator(-1.,0.,0.),456.,.455,.653);
 }else if(Index5<560){
  Place5(Waist5,FRotator(0.,Look.Yaw,0.),455.,.39,.72);
 }else if(Index5<686){
  Place5(Waist5,FRotator(15.,-24.,0.),357.,.38,.681);
 }else{
  Place5(Waist5,FRotator(10.,-14.,0.),308.,.435,.641);
#include "Sight7.inl"
 }
 ReviewEye=V.Location;
 ReviewFocus=V.Location+V.Rotation.Vector()*500.;
}
