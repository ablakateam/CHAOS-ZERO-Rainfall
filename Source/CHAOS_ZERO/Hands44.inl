// Development movie only. Record at exposure, after the skeletal component
// published its pose, its child attachments and the actual camera lens.
auto* Carrier44=NovaBody6?NovaBody6.Get():NativeBody.Get();
if(!Carrier44||!Carrier44->GetSkeletalMeshAsset()||!Carrier44->GetAnimInstance()){
 ++Failures;Report+=TEXT("FAIL missing Nova on hands exposure\n");return;
}
FString& Rows44=*Buffer44;
for(const FShot& Air7:Shots)if(Air7.Windup<=0.f&&Air7.Model.IsValid()){
 const auto Position7=Air7.Model->GetActorLocation();
 UE_LOG(LogTemp,Display,TEXT("Arc7 sample %d %d %.7f %.6f %.6f %.6f %.6f %.6f %.6f %d"),
   Frame-1,Air7.Tool,double(Air7.Age),Position7.X,Position7.Y,Position7.Z,
   Air7.V.X,Air7.V.Y,Air7.V.Z,int(Air7.Model->IsHidden()));
 if(Air7.Tool==1&&PC&&PC->PlayerCameraManager){
  const auto* Surface7=Cast<UStaticMeshComponent>(Air7.Model->GetRootComponent());
  if(Surface7&&Surface7->GetStaticMesh()){
   const FQuat Attitude7=Surface7->GetComponentQuat();
   const FVector Size7=Surface7->GetComponentScale();
   const auto& View7=PC->PlayerCameraManager->GetCameraCacheView();
   UE_LOG(LogTemp,Display,TEXT("Arc7 orientation %d %llu %s %.9f %.9f %.9f %.9f %.7f %.7f %.7f %d %.6f"),
     int(Frame)-1,(unsigned long long)GFrameCounter,*Surface7->GetStaticMesh()->GetName(),
     Attitude7.X,Attitude7.Y,Attitude7.Z,Attitude7.W,Size7.X,Size7.Y,Size7.Z,
     int(Surface7->IsFirstPersonRelevant()),double(View7.FOV));
  }
 }
}
if(Frame==1){
 Rows44=TEXT("frame,engine,mesh,abp,selected,stowed,swap,charging,power,slot,releases,pending,free,visible,parent,socket,bone,attach_mm,x,y,z,qx,qy,qz,qw,sx,sy,sz,prop,lod");
 if(NovaBody6)Rows44+=TEXT(",outfit_lod,wrist_x,wrist_y,wrist_z,wrist_qx,wrist_qy,wrist_qz,wrist_qw,secondary_visible,secondary_parent,secondary_attach_mm,join_mm");
 Rows44+=TEXT("\n");
}
const FString Prefix44=FString::Printf(TEXT("%d,%llu,%s,%s,%d,%d,%.6f,%d,%.6f,"),
 Frame-1,(unsigned long long)GFrameCounter,*Carrier44->GetSkeletalMeshAsset()->GetName(),
 *Carrier44->GetAnimInstance()->GetClass()->GetName(),Tool,StowedTool,double(Swap),int(Charging),double(Power));
for(int32 I44=0;I44<4;++I44){
 auto* Observed44=Wear.IsValidIndex(3+I44)?Wear[3+I44].Get():nullptr;
 auto* Root44=Observed44?Cast<UStaticMeshComponent>(Observed44->GetRootComponent()):nullptr;
 if(!Root44||!Root44->GetStaticMesh()){
  ++Failures;Report+=TEXT("FAIL missing primary item on hands exposure\n");return;
 }
 const FName Socket44=Root44->GetAttachSocketName();
 const bool Attached44=Root44->GetAttachParent()==Carrier44&&Carrier44->DoesSocketExist(Socket44);
 const FName Bone44=Attached44?Carrier44->GetSocketBoneName(Socket44):NAME_None;
 const FVector At44=Root44->GetComponentLocation();
 const FQuat Q44=Root44->GetComponentQuat();
 const FVector ActualScale44=Root44->GetComponentScale();
 const double Error44=Attached44?10.*FVector::Dist(At44,Carrier44->GetSocketTransform(Socket44)
     .TransformPosition(Root44->GetRelativeLocation())):-1.;
 int32 Pending44=0,Free44=0;
 for(const FShot& Shot44:Shots)if(Shot44.Tool==I44){
  if(Shot44.Windup>0.f)++Pending44;
  else if(Shot44.Model.IsValid()&&!Shot44.Model->IsHidden())++Free44;
 }
 Rows44+=Prefix44+FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%s,%s,%.7f,%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%s,%d"),
  I44,ReleaseSamples[I44],Pending44,Free44,int(!Observed44->IsHidden()&&Root44->IsVisible()&&!Root44->bHiddenInGame),int(Attached44),
  *Socket44.ToString(),*Bone44.ToString(),Error44,At44.X,At44.Y,At44.Z,Q44.X,Q44.Y,Q44.Z,Q44.W,
  ActualScale44.X,ActualScale44.Y,ActualScale44.Z,*Root44->GetStaticMesh()->GetName(),int(Carrier44->GetPredictedLODLevel()));
 if(NovaBody6){
  const bool Pair6=I44==1||I44==2;
  // Match both wrist transforms to the post-tick body6.csv clock.
  const auto Wrist6=Carrier44->GetSocketTransform(Pair6?TEXT("hand_l"):TEXT("hand_r"));
  const auto P6=Wrist6.GetLocation();const auto Q6=Wrist6.GetRotation();
  const auto* Extra6=Pair6?Wear[16+I44].Get():nullptr;
  const auto* C6=Extra6?Extra6->GetRootComponent():nullptr;
  const bool Visible6=C6&&!Extra6->IsHidden()&&C6->IsVisible()&&!C6->bHiddenInGame;
  const bool Parent6=C6&&C6->GetAttachParent()==Carrier44&&C6->GetAttachSocketName()==TEXT("hand_r");
  const auto Gap6=Parent6?10.*FVector::Dist(C6->GetComponentLocation(),Carrier44->GetSocketTransform(TEXT("hand_r"))
   .TransformPosition(C6->GetRelativeLocation())):-1.;
  double Join6=-1.;
  if(Visible6&&GlowStrips[0].IsValid()&&GlowStrips[1].IsValid()){
   const FVector Lower6=GlowStrips[0]->GetActorTransform().TransformPosition(FVector(0.,0.,50.));
   const FVector Upper6=GlowStrips[1]->GetActorTransform().TransformPosition(FVector(0.,0.,50.));
   if(!GlowStrips[0]->IsHidden()&&!GlowStrips[1]->IsHidden()){
    if(I44==1&&NockLines7[0].IsValid()&&NockLines7[1].IsValid()&&NockLines7[2].IsValid()){
     const auto Tie6=[&](int32 Part6,double End6){
      return NockLines7[Part6]->GetComponentTransform().TransformPosition(FVector(0.,0.,End6));
     };
     const FVector Cap6=C6->GetComponentTransform().TransformPositionNoScale(FVector(-43.50,1.2619,-.0087));
     const FVector Knot6=C6->GetComponentTransform().TransformPositionNoScale(FVector(-44.57,1.2619,-.0087));
     const auto Check6=[&](const FVector& A6,const FVector& B6){
      Join6=FMath::Max(Join6,10.*FVector::Dist(A6,B6));
     };
     Check6(Tie6(0,-50.),Cap6);
     Check6(Tie6(0,50.),Knot6);
     Check6(Tie6(1,-50.),Knot6);
     Check6(Tie6(2,-50.),FMath::Lerp(Knot6,Cap6,.70));
     Check6(Lower6,Knot6);
     Check6(Upper6,Tie6(1,50.));
     Check6(Upper6,Tie6(2,50.));
    }else if(I44==2){
     Join6=10.*FMath::Max(FVector::Dist(C6->GetComponentLocation(),Lower6),FVector::Dist(C6->GetComponentLocation(),Upper6));
    }
   }
  }
  Rows44+=FString::Printf(TEXT(",%d,%.5f,%.5f,%.5f,%.7f,%.7f,%.7f,%.7f,%d,%d,%.7f,%.7f"),
    NovaOutfit6?int(NovaOutfit6->GetPredictedLODLevel()):-1,P6.X,P6.Y,P6.Z,Q6.X,Q6.Y,Q6.Z,Q6.W,
    int(Visible6),int(Parent6),Gap6,Join6);
 }
 Rows44+=TEXT("\n");
}
if(Frame==Count&&!FFileHelper::SaveStringToFile(Rows44,*(Folder/TEXT("hands44.csv")),
   FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
 ++Failures;Report+=TEXT("FAIL hands44.csv write\n");
}
