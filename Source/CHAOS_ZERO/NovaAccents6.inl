// Included once from BeginNova6. NP-06 shows the earpiece and the two
// brushed inserts above the anatomical left eye. All lengths below are cm.
// These rigid details follow Head through the same first-person visibility
// hierarchy as the portrait. Facial solver LODs can prune the small joints.
if(NovaOutfit6&&NovaHead6&&NovaHead6->GetSkeletalMeshAsset()&&
   !FParse::Param(FCommandLine::Get(),TEXT("ZeroNoAccents6"))){
 const auto& Rig6=NovaHead6->GetSkeletalMeshAsset()->GetRefSkeleton();
 const int32 Skull6=Rig6.FindBoneIndex(TEXT("head"));
 auto Landmark6=[&](FName Joint6,FVector& Position6){
  Position6=FVector::ZeroVector;
  int32 Bone6=Rig6.FindBoneIndex(Joint6);
  while(Bone6!=INDEX_NONE&&Bone6!=Skull6){
   Position6=Rig6.GetRefBonePose()[Bone6].TransformPosition(Position6);
   Bone6=Rig6.GetParentIndex(Bone6);
  }
  return Skull6!=INDEX_NONE&&Bone6==Skull6&&!Position6.ContainsNaN();
 };
 FVector Ear6,EarRim6,Brow6,BrowBase6,BrowIn6,BrowOut6;
 if(!Landmark6(TEXT("FACIAL_L_Ear"),Ear6)||!Landmark6(TEXT("FACIAL_L_Ear3"),EarRim6)||
    !Landmark6(TEXT("FACIAL_L_ForeheadMidSkin"),Brow6)||
    !Landmark6(TEXT("FACIAL_L_ForeheadMid1"),BrowBase6)||
    !Landmark6(TEXT("FACIAL_L_ForeheadInSkin"),BrowIn6)||
    !Landmark6(TEXT("FACIAL_L_ForeheadOutSkin"),BrowOut6)){
  UE_LOG(LogTemp,Error,TEXT("Nova6 left facial landmarks absent"));
  return false;
 }
 // Head-space X goes up, Y forward and -Z toward the left ear on Nova6A.
 const FVector BrowNormal6=FVector::CrossProduct(Brow6-BrowBase6,BrowOut6-BrowIn6).GetSafeNormal();
 if(BrowNormal6.Y<.4||EarRim6.Z>=Ear6.Z||Ear6.Z>=0.)return false;
 // Reuse the cooked smooth shapes and four existing finishes. Register only
 // after populating each batch. Nothing is rebuilt or streamed per frame.
 TMap<FString,UInstancedStaticMeshComponent*> Batches6;
 int32 Count6=0;
 bool Complete6=true;
 auto Accent6=[&](const TCHAR* Shape6,const TCHAR* Finish6,const FVector& Center6,
                  const FQuat& Rotation6,const FVector& Dimensions6){
  const FString Key6=FString(TEXT("NovaDetail6_"))+Shape6+TEXT("_")+Finish6;
  auto*& Batch6=Batches6.FindOrAdd(Key6);
  if(!Batch6){
   auto* Geometry6=MeshFor(Shape6);
   auto* FinishMaterial6=Mat(Finish6);
   if(!Geometry6||!FinishMaterial6){Complete6=false;return;}
   Batch6=NewObject<UInstancedStaticMeshComponent>(NovaActor6,FName(*Key6),RF_Transient);
   Batch6->SetupAttachment(NovaHead6,Rig6.GetBoneName(Skull6));
   Batch6->SetMobility(EComponentMobility::Movable);
   Batch6->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Batch6->SetGenerateOverlapEvents(false);
   Batch6->SetCanEverAffectNavigation(false);
   Batch6->SetCastShadow(false);
   Batch6->SetReceivesDecals(false);
   Batch6->bUseAttachParentBound=true;
   Batch6->SetStaticMesh(Geometry6);
   Batch6->SetMaterial(0,FinishMaterial6);
  }
  const auto Bounds6=Batch6->GetStaticMesh()->GetBounds();
  const FVector Scale6=Dimensions6/(Bounds6.BoxExtent*2.);
  const FVector Pivot6=Center6-Rotation6.RotateVector(Bounds6.Origin*Scale6);
  if(Batch6->AddInstance(FTransform(Rotation6,Pivot6,Scale6))==INDEX_NONE)Complete6=false;
  else ++Count6;
 };
 auto Bead6=[&](const TCHAR* Finish6,const FVector& P6,double Size6){
  Accent6(TEXT("Sphere"),Finish6,P6,FQuat::Identity,FVector(Size6));
 };
 auto Pin6=[&](const TCHAR* Finish6,const FVector& A6,const FVector& B6,double Diameter6){
  const FVector Axis6=B6-A6;
  Accent6(TEXT("Cylinder"),Finish6,(A6+B6)*.5,FRotationMatrix::MakeFromZ(Axis6).ToQuat(),
          FVector(Diameter6,Diameter6,Axis6.Size()));
 };
 // A rubber insert nested in the concha, an oblique graphite shell and a
 // short steel inlay. The shell descends forward over the anti-tragus.
 const FVector EarCenter6=FMath::Lerp(Ear6,EarRim6,.48)+FVector(-.22,.62,-.10);
 const FVector EarNormal6=FVector(.045,.285,-1.).GetSafeNormal();
 const FQuat Pod6=FRotationMatrix::MakeFromZX(EarNormal6,FVector(.72,-.69,0.)).ToQuat();
 auto E6=[&](double U6,double V6,double H6){
  return EarCenter6+Pod6.RotateVector(FVector(U6,V6,H6));
 };
 Accent6(TEXT("Sphere"),TEXT("Ink"),E6(.17,.06,-.30),Pod6,FVector(1.54,1.30,1.38));
 Accent6(TEXT("Sphere"),TEXT("Ink"),E6(-.14,0.,.12),Pod6,FVector(2.32,1.23,.99));
 Accent6(TEXT("Sphere"),TEXT("Tar"),E6(-.15,0.,.29),Pod6,FVector(2.12,1.10,.72));
 Pin6(TEXT("Trim"),E6(-.72,.05,.58),E6(.44,.05,.59),.166);
 Bead6(TEXT("Trim"),E6(-.72,.05,.58),.166);
 Bead6(TEXT("Trim"),E6(.44,.05,.59),.166);
 Pin6(TEXT("Ink"),E6(.55,-.02,.39),E6(.55,-.02,.57),.29);
 Bead6(TEXT("Gold"),E6(.55,-.02,.565),.083);
 // Derive the temple tangent plane from Nova's own forehead landmarks.
 // Countersink the rounded graphite backing. Curve the fine side lead into
 // the temple instead of leaving a flat plate standing off the forehead.
 const FQuat Temple6=FRotationMatrix::MakeFromZX(BrowNormal6,FVector::ForwardVector).ToQuat();
 auto T6=[&](double Up6,double Out6,double Lift6){
  const double Drop6=.060*Out6*Out6+.045*Up6*Up6;
  return Brow6+Temple6.RotateVector(FVector(Up6,Out6,Lift6-Drop6));
 };
 Pin6(TEXT("Ink"),T6(-.22,0.,-.16),T6(.66,0.,.07),.35);
 Pin6(TEXT("Trim"),T6(-.22,0.,.075),T6(.63,0.,.12),.257);
 Pin6(TEXT("Ink"),T6(-.26,0.,.03),T6(-.59,.93,.055),.080);
 Pin6(TEXT("Ink"),T6(-.59,.93,.055),T6(-.73,1.41,.008),.080);
 Pin6(TEXT("Ink"),T6(-.53,.77,-.03),T6(-.74,1.36,-.04),.342);
 Pin6(TEXT("Trim"),T6(-.53,.77,.067),T6(-.74,1.36,.058),.243);
 const FVector Port6=T6(-.27,0.,0.);
 auto PortDepth6=[&](double D6){return Port6+D6*BrowNormal6;};
 Pin6(TEXT("Ink"),PortDepth6(-.14),PortDepth6(.194),.586);
 Pin6(TEXT("Trim"),PortDepth6(.188),PortDepth6(.244),.496);
 Pin6(TEXT("Ink"),PortDepth6(.234),PortDepth6(.252),.358);
 Accent6(TEXT("Sphere"),TEXT("Tar"),PortDepth6(.250),Temple6,FVector(.240,.240,.07));
 if(!Complete6)return false;
 for(auto& Entry6:Batches6)Entry6.Value->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("Nova6 left earpiece and implant %d instances in %d batches, ear %s forehead %s"),
        Count6,Batches6.Num(),*EarCenter6.ToString(),*Port6.ToString());
}
