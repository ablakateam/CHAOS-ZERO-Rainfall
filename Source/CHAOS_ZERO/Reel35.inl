// Movie-only camera and contact harness. Use live prop instances and the
// ordinary hit pipeline. No prerecorded poses or substitute geometry.
if(Frame==0)return;
if(Phase==91){
 if(Wait>.58f)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
 return;
}
if(Phase==90){
 UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
 Check(Frame==FilmFrames&&Frame==900,"All 900 review frames written");
 Check(GroundedLayers>0&&MaxFireGap<.05,FString::Printf(TEXT("Volume contacts %d, max gap %.4f cm"),GroundedLayers,MaxFireGap));
 Save();Next(91);return;
}
const int N=Frame-1;
if(N==0){
 MenuSeconds=0.;Next(1);
 UAudioMixerBlueprintLibrary::StartRecordingOutput(this,32);
}
ReviewImpact=true;Clean=true;
if(N<150){
 const double U=N/149.;
 const FRotator Turn35=GetActorRotation();
 ReviewFocus=GetActorLocation()+Turn35.RotateVector({12.,0.,75.});
 ReviewEye=ReviewFocus+Turn35.RotateVector({42.+32.*U*U,-13.+32.*U,3.+3.*sin(U*PI)});
 if(N==9)Check(FaceBlink>.75,"Closed eyelids at blink apex");
 if(N==45)Check(FaceSmile>.72,"Smile reaches corners");
}else{
 const int Begin35=N<330?150:N<480?330:N<600?480:N<750?600:750;
 const int K=N-Begin35;
 if(K==0){
  Free=true;Start(2099);Clean=true;Follow=false;Inspect=false;Equip(0);
  SetActorLocation({-4470.,0.,98.},false,nullptr,ETeleportType::TeleportPhysics);
 }
 ReviewImpact=true;
 auto Contact35=[&](FName Kind,FVector Target,FVector Out){
  UInstancedStaticMeshComponent* Closest=nullptr;
  FVector Point35=Target;
  int Index35=0;
  double Best35=260.*260.;
  for(auto& Section35:City)for(auto Ref:Section35.Solid){
   auto* G=Cast<UInstancedStaticMeshComponent>(Ref.Get());
   if(!G||!G->GetStaticMesh()||G->GetStaticMesh()->GetFName()!=Kind)continue;
   for(int j=0;j<G->GetInstanceCount();++j){
    FTransform Tx;
    if(!G->GetInstanceTransform(j,Tx,true))continue;
    const FVector P=Tx.TransformPosition(G->GetStaticMesh()->GetBounds().Origin);
    const double Sq=FVector::DistSquared(P,Target);
    if(Sq<Best35){Closest=G;Index35=j;Best35=Sq;Point35=P;}
   }
  }
  FHitResult H;H.Component=Closest;H.Item=Index35;H.ImpactNormal=Out;
  H.ImpactPoint=Point35+Out*(Kind=="Kei03"?70.:12.);
  Check(Closest&&Strike(H,-Out*1330.),FString("Direct contact ")+Kind.ToString());
 };
 if(N<330){
  const double U=K/179.;
  const FVector Car(-2518.,416.,96.);
  if(K==0)SetActorLocation({-2940.,-131.,98.},false,nullptr,ETeleportType::TeleportPhysics);
  if(K<=20){
   Charging=true;Power=1.;
   AimAt(Car+FVector(0.,0.,21.));
   if(K==20)Throw();
  }
  if(K==42)Check(!Fires.IsEmpty()&&RockHits==0&&PropsBroken==1&&MetalHits>0&&ReleaseSamples[0]>0,"Live stone hit on vehicle, spill without concrete");
  ReviewFocus=Car+FVector(0.,-36.,-8.-21.*U);
  ReviewEye=Car+FVector(-340.+621.*U,-494.+104.*U,49.+118.*U);
 }else if(N<480){
  const double U=K/149.;
  const FVector Pipe(-3772.,-603.,10.);
  if(K==25)Contact35("Hydrant03",Pipe+FVector(0,0,47),{0,1,0});
  if(K==68)Check(!Jets.IsEmpty()&&Jets[0].Droplets.IsValid()&&Jets[0].Droplets->GetInstanceCount()>=170,"Hydrant still spraying after impact");
  const double W=FMath::SmoothStep(.09,.33,U);
  ReviewFocus=Pipe+FVector(0.,0.,54.+146.*W);
  ReviewEye=Pipe+FVector(-201.-183.*W+U*314.,239.+501.*W,67.+117.*U);
 }else if(N<600){
  const double U=K/119.;
  const FVector Mast(-3640.,-595.,265.);
  if(K==23)Contact35("Pole03",Mast,{0,1,0});
  const double W=FMath::SmoothStep(.24,.61,U);
  ReviewFocus=Mast+FVector(0.,46.*W,18.-205.*W);
  ReviewEye=Mast+FVector(475.-401.*U,762.-274.*W,98.-192.*W);
 }else{
  const bool Office35=N>=750;
  const double U=K/149.;
  const FVector Room35(-2300.,-805.,Office35?1765.:1016.);
  if(K==36){
   int Found=City.IndexOfByPredicate([](const auto& B){return B.Type==EBlockType::Tower&&B.P.Equals({-2300.,-880.,0.},2.);});
   Check(Found>=0,"Furnished facade found");
   if(Found>=0)QueueSection(Found,0);
  }
  if(K==89)Check(FurnitureReleased>=8,FString::Printf(TEXT("Fixtures released %d"),FurnitureReleased));
  const double Drift=FMath::SmoothStep(.20,.68,U);
  ReviewFocus=Room35;
  if(K>=37){
   for(const auto& Item:Masonry){
    AActor* Actor=Item.Model.Get();
    if(!Actor||FVector::Dist2D(Item.Start,Room35)>245.||FMath::Abs(Item.Start.Z-Room35.Z)>180.)continue;
    if(!Actor->GetRootComponent()->ComponentHasTag(Office35?"OfficeDesk33":"OfficeChair33"))continue;
    ReviewFocus=Actor->GetActorLocation();break;
   }
   if(ReviewFocus.Equals(Room35))ReviewFocus={-2300.,-80.,102.};
  }
  ReviewEye=ReviewFocus+FVector((Office35?-1.:1.)*(73.+Drift*218.),346.+114.*Drift,21.+177.*Drift);
 }
}
if(Frame==900){
 UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
 Next(90);
}
return;
