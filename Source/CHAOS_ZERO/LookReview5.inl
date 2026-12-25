// Inside Review42, immediately after N=Frame++. Reuse the full first heavy
// take of WO5-5 verbatim. Its fourth take remains a separate recovery test.
if(N==0)Check(Source5&&Layers5.Ready(),TEXT("Look5 live CMC and loaded JangaFX"));
if(N<240){
#include "FinaleReview5.inl"
}else{
 if(N==240||N==440||N==560){
  Free=true;
  Start(2099);
  Follow=FirstPerson=false;
  Look=FRotator(-6.,0.,0.);
  Check(!Crushed&&Screen==EScreen::Run&&NativeBody&&PresentedBody()->IsVisible()&&HasNovaMesh(),
        FString::Printf(TEXT("Look5 fresh take %d"),N));
 }
 auto RunLook5=[this](const FVector& Direction5){
  if(Motion5)URunnerBridge5::Input(*this,Direction5,1);
  else{
   GetCharacterMovement()->MaxWalkSpeed=550.f;
   AddMovementInput(Direction5);
  }
 };
 if(N>=380&&N<428)RunLook5(FVector::ForwardVector);
 if(N==406)Check(GetVelocity().Size2D()>250.,TEXT("Look5 actual run on crossing"));
 if(N==440||N==501){
  // Find a real, unobstructed instance on either side of the avenue.
  // Prefer +X on the right curb. A 180-degree reverse view preserves screen
  // handedness if that curb is occluded. No spawns, transforms or FX calls.
  FHitResult PanelHit5;
  double Best5=DBL_MAX,Heading5=0.;
  for(const auto& Entry5:Owners){
   auto* Batch5=Cast<UInstancedStaticMeshComponent>(Entry5.Key.Get());
   if(!Batch5||!Batch5->IsVisible()||!Batch5->GetStaticMesh()||
      !Batch5->ComponentHasTag(TEXT("Furniture")))continue;
   const bool IsCabinet5=Batch5->GetStaticMesh()->GetFName()==TEXT("Substation03");
   if(!IsCabinet5&&!Batch5->ComponentHasTag(TEXT("Utility33")))continue;
   for(int32 I5=0;I5<Batch5->GetInstanceCount();++I5){
    FTransform Item5;
    if(!Batch5->GetInstanceTransform(I5,Item5,true))continue;
    const FVector Centre5=Item5.TransformPosition(Batch5->GetStaticMesh()->GetBounds().Origin);
    const FVector Offset5=Centre5-Home;
    if(FMath::Abs(Centre5.Y)>820.||Offset5.X*Centre5.Y<=0.||FMath::Abs(Offset5.X)<210.)continue;
    const double Range5=Offset5.Size2D();
    if(Range5>3200.)continue;
    // Solve for x=.39 on the actor and x=.605 on the cabinet.
    const double Tan5=FMath::Tan(FMath::DegreesToRadians(29.)),S5=.21*Tan5;
    const double Shift5=FMath::Atan(S5)+FMath::Asin(.43*455.*Tan5/(Range5*FMath::Sqrt(1.+S5*S5)));
    const double Yaw5=Offset5.Rotation().Yaw-FMath::RadiansToDegrees(Shift5);
    const FVector View5=Home+FRotator(0.,Yaw5,0.).RotateVector(FVector(-455.,.22*455.*Tan5,54.));
    const double Rank5=FMath::Abs(Range5-1070.)+(Centre5.Y<0.?800.:0.)+(IsCabinet5?0.:200.);
    if(Rank5>=Best5)continue;
    FHitResult Candidate5;
    if(!GetWorld()->SweepSingleByChannel(Candidate5,View5,Centre5,FQuat::Identity,
       ECC_Visibility,FCollisionShape::MakeSphere(2.),FCollisionQueryParams(NAME_None,false,this))||
       Candidate5.GetComponent()!=Batch5||Candidate5.bStartPenetrating||
       (Candidate5.Item!=I5&&(Candidate5.Item!=INDEX_NONE||Batch5->GetInstanceCount()!=1)))continue;
    Best5=Rank5;PanelHit5=Candidate5;Heading5=Yaw5;
   }
  }
  Check(PanelHit5.IsValidBlockingHit(),TEXT("Look5 unobstructed live power cabinet"));
  if(PanelHit5.IsValidBlockingHit()){
   if(N==440){
    Look.Yaw=Heading5;
    Report+=FString::Printf(TEXT("Look5 cabinet %s at %.4f yaw\n"),*PanelHit5.ImpactPoint.ToString(),Heading5);
   }else{
    const bool Same5=FMath::Abs(FMath::FindDeltaAngleDegrees(Heading5,Look.Yaw))<.01;
    const bool Broke5=Same5&&Strike(PanelHit5,(PanelHit5.ImpactPoint-Home).GetSafeNormal()*1400.,0);
    Check(Broke5&&DirectProps>0,TEXT("Look5 controlled strike on visible cabinet"));
   }
  }
 }
 if(N>=560){
  // Existing near facade trajectory from Review42, through normal input and
  // the real throw. Never advance a fragment by hand or trigger a dust cue.
  const int32 LocalLook5=N-560;
  const FVector TowerLook5(-1450.,-880.,925.);
  if(!LocalLook5)ReviewTower44=INDEX_NONE;
  if(LocalLook5<20)Look=FMath::RInterpTo(Look,(TowerLook5-GetActorLocation()).Rotation(),Dt,6.f);
  else if(LocalLook5<=69){
   Charging=true;Power=FMath::Min(1.f,(LocalLook5-19)/42.f);
   AimAt(TowerLook5);
   if(LocalLook5==69)Throw();
  }else{
   Look=FRotator(-4.,-24.,0.);
   // Follow the existing near-facade route to the open curb before
   // approaching the settling debris. Keep the actual capsule collidable.
   if(LocalLook5>=80&&LocalLook5<126&&!Crushed){
    const FVector Safe5(-3490.,407.,97.);
    if(FVector::Dist2D(Safe5,GetActorLocation())>16.)RunLook5((Safe5-GetActorLocation()).GetSafeNormal2D());
   }
   if(LocalLook5>=126&&LocalLook5<168&&!Crushed)RunLook5(FVector(1.,.28,0.).GetSafeNormal());
  }
  if(LocalLook5==160){
   Check(Towers>0&&ReleaseSamples[0]>0,TEXT("Look5 live throw and collapse"));
   Check(!Crushed&&GetVelocity().Size2D()>100.,TEXT("Look5 debris pursuit still moving"));
  }
 }
}
// Suppress gameplay HUD only in this special development replay.
ReviewImpact=true;
