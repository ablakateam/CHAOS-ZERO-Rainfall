// Screenshot dispatch, at the same sample as Lens38 and native41.
// Use the actual visible box transform even after the solver sleeps.
if(NativeBody&&NativeBody->GetSkeletalMeshAsset()){
 RecordNativePose();
 const int Sample5=Frame-1;
 const auto& F5=Finale5;
 // Sample published primitive data, not a prediction from the intended pose.
 if(PonyFloor5::Requested()){
  const auto& D5=NativeBody->GetCustomPrimitiveData().Data;
  const int32 Hair5=NativeBody->GetMaterialIndex(TEXT("HairB1"));
  if(D5.Num()<8||Hair5==INDEX_NONE||
     GetNameSafe(NativeBody->GetMaterial(Hair5))!=TEXT("M_PonyFloor5")){
   Report+=TEXT("FAIL PonyFloor5 missing actual exposure data\n");++Failures;
  }else{
   UE_LOG(LogTemp,Display,TEXT("PonyFloor5 sample %d %llu %.7f %.7f %.6f %.6f %.6f %.6f"),
      Sample5,(unsigned long long)GFrameCounter,D5[0],D5[1],D5[2],D5[4],D5[5],D5[6]);
  }
 }
 auto* Box5=F5.Slab.Get();
 if(!Box5){
  for(const auto& Fall5:Masonry)if(Fall5.Model.IsValid()){
   auto* Candidate5=Cast<UStaticMeshComponent>(Fall5.Model->GetRootComponent());
   if(Candidate5&&Candidate5->ComponentHasTag(TEXT("QA_Finale5"))){Box5=Candidate5;break;}
  }
 }
 FVector At5=FVector::ZeroVector,Half5=FVector::ZeroVector,Vel5=FVector::ZeroVector;
 FQuat Rot5=FQuat::Identity;
 const bool Has5=Box5&&Box5->GetStaticMesh();
 if(Has5){
  const auto& T5=Box5->GetComponentTransform();
  const auto Bounds5=Box5->GetStaticMesh()->GetBounds();
  At5=T5.TransformPosition(Bounds5.Origin);
  Half5=T5.GetScale3D().GetAbs()*Bounds5.BoxExtent;
  Rot5=T5.GetRotation();
  if(Box5->IsSimulatingPhysics())Vel5=Box5->GetPhysicsLinearVelocity();
 }
 const double Lid5=.25*NativeBody->GetMorphTarget(TEXT("B1_blink25"))+
   .5*NativeBody->GetMorphTarget(TEXT("B1_blink50"))+
   .75*NativeBody->GetMorphTarget(TEXT("B1_blink75"))+NativeBody->GetMorphTarget(TEXT("B1_blink"));
 FString Line5;
 if(!Sample5)Line5=TEXT("frame,engine,clock_s,dt,run,results,crushed,contacts,mesh,lod,visible,")
    TEXT("active,light,rest,supported,recovering,recovered,duck,fx,driven,motor,direction,")
    TEXT("guard,lookup,blend,drive,getup,age,pa_gap,lid,actor_x,actor_y,actor_z,vel_x,vel_y,vel_z,")
    TEXT("box_id,fixture,box_visible,box_mesh,x,y,z,qx,qy,qz,qw,hx,hy,hz,vx,vy,vz,")
    TEXT("proxy_x,proxy_y,proxy_z,proxy_hx,proxy_hy,proxy_hz,fires,sprays,sim_hips,sim_chest,")
    TEXT("capsules,feet,side,splash,aftershock,support_gap\n");
 Line5+=FString::Printf(TEXT("%d,%llu,%.6f,%.8f,%d,%d,%d,%d,%s,%d,%d"),
   Sample5,(unsigned long long)GFrameCounter,double(Clock),double(GetWorld()->GetDeltaSeconds()),
   int(Screen==EScreen::Run),int(Screen==EScreen::Results),int(Crushed),int(CrushContacts),
   *GetNameSafe(NativeBody->GetSkeletalMeshAsset()),NativeBody->GetPredictedLODLevel(),int(NativeBody->IsVisible()));
 Line5+=FString::Printf(TEXT(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"),
   int(F5.Active),int(F5.Nonlethal),int(F5.AtRest),int(F5.Supported),int(F5.Recovering),int(F5.Recovered),
   int(F5.Ducked),int(F5.FX),int(F5.Driven),int(F5.Motor.IsValid()),int(F5.Direction));
 Line5+=FString::Printf(TEXT(",%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f"),
   double(F5.Guard),double(F5.LookUp),double(F5.Blend),double(F5.Drive),double(F5.GetUp),
   double(F5.Age),double(F5.Gap),Lid5);
 auto Vec5=[&Line5](const FVector& V5){
  Line5+=FString::Printf(TEXT(",%.8f,%.8f,%.8f"),V5.X,V5.Y,V5.Z);
 };
 Vec5(GetActorLocation());Vec5(GetVelocity());
 Line5+=FString::Printf(TEXT(",%u,%d,%d,%s"),Has5?uint32(Box5->GetUniqueID()):0u,
   int(Has5&&Box5->ComponentHasTag(TEXT("QA_Finale5"))),int(Has5&&Box5->IsVisible()),
   Has5?*GetNameSafe(Box5->GetStaticMesh()):TEXT("None"));
 Vec5(At5);
 Line5+=FString::Printf(TEXT(",%.10f,%.10f,%.10f,%.10f"),Rot5.X,Rot5.Y,Rot5.Z,Rot5.W);
 Vec5(Half5);Vec5(Vel5);
 Vec5(F5.SlabPose.GetLocation());Vec5(F5.Half);
 const auto& SimNames7=NovaContact7::Names(NovaBody6!=nullptr);
 Line5+=FString::Printf(TEXT(",%d,%d,%d,%d"),Fires.Num(),int(SplashHits37),
   int(NativeBody->IsSimulatingPhysics(SimNames7.Pelvis)),int(NativeBody->IsSimulatingPhysics(SimNames7.Chest)));
#if UE_BUILD_DEVELOPMENT
 const FString BearingRows7=F5.BearingEvidence(Sample5,GFrameCounter);
 if(!BearingRows7.IsEmpty()&&!FFileHelper::SaveStringToFile(BearingRows7,*(Folder/TEXT("bearing7.csv")),
     FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),Sample5?uint32(FILEWRITE_Append):0u)){
  Report+=TEXT("FAIL Finale7 bearing write\n");++Failures;
 }
#endif
 Line5+=FString::Printf(TEXT(",%d,%d,%d,%d,%d,%.8g\n"),F5.Capsules,F5.FeetInContact,
   int(ReviewImpact),int(F5.Splashed),int(F5.Aftershock),double(F5.SupportGap));
 if(!FFileHelper::SaveStringToFile(Line5,*(Folder/TEXT("finale5.csv")),
     FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),Sample5?uint32(FILEWRITE_Append):0u)){
  Report+=TEXT("FAIL Finale5 exposure write\n");++Failures;
 }
}else{
 Report+=TEXT("FAIL Finale5 missing body at exposure\n");++Failures;
}
