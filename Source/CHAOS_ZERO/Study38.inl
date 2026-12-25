// Diagnostic playback in a private offscreen profile. Ordinary mode never enters here.
if(PoseBench38){
 const int I38=(Frame-1)/120;
 const int K38=(Frame-1)%120;
 if(K38==0){
  Free=false;FirstPerson=true;Start(2099);Next(3);Follow=false;Inspect=false;ReviewImpact=false;
  SetActorLocation({-3938.,0.,97.},false,nullptr,ETeleportType::TeleportPhysics);
  Equip(I38);FirstPerson=true;Look=FRotator(0,8,0);
 }
 if(K38<32)AddMovementInput(FVector::ForwardVector,.44f);
 if(K38>=5&&K38<25){
  Charging=true;Power=float(K38-4)/27.f;
  Look.Pitch=68.f*FMath::Sin((K38-4)*.155f);
 }
 if(K38==25){Charging=false;Power=0;Sound("Back",{},.4f,4);}
 if(K38==29)Equip((I38+1)%4);
 if(K38==41)Equip(I38);
 if(K38==52){Check(Ammo==Budget&&Shots.IsEmpty(),"Aborted action without debit");ToggleView();}
 if(K38>=53&&K38<=91){
  Charging=true;Power=FMath::Min(1.f,float(K38-52)/37.f);
  Look=FRotator(17.f+7.f*FMath::Sin(K38*.13f),11.f,0.);
  if(K38==91)Throw();
 }
 if(K38==111)Check(!InFirst()&&Ammo==Budget-1,"Third person release with one debit");
 if(Frame==480)Next(90);
 return;
}
if(Walk38){
 const int Step38=Frame-1;
 if(!Step38){
  Free=true;Start(2099);Next(3);Follow=false;Clean=true;Inspect=false;
  SetActorLocation({-2880.,-210.,98.},false,nullptr,ETeleportType::TeleportPhysics);
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,11);
 }
 Look=FRotator(0,Step38<75?0.:90.*FMath::SmoothStep(75.,98.,double(Step38)),0.);
 if(Step38<39)AddMovementInput(FVector::ForwardVector,1.f);
 else if(Step38<74)AddMovementInput(-FVector::ForwardVector,.72f);
 else if(Step38<128)AddMovementInput(FVector::RightVector,.65f);
 else if(Step38<194)AddMovementInput(FVector::ForwardVector,1.f);
 if(Step38==131)Jump();
 if(Step38==137)StopJumping();
 if(Step38==202)SetActorLocation({-1100.,-320.,101.},false,nullptr,ETeleportType::TeleportPhysics);
 if(Step38>202)AddMovementInput(FVector::RightVector,.48f);
 ReviewImpact=true;ReviewEye=GetActorLocation()+FVector(-155.,86.,53.);ReviewFocus=GetActorLocation()+FVector(-12.,0.,-71.);
 if(Frame==285){
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroDry38")))Check(Prints37==0,"Dry control produced zero wet prints");
  else Check(Prints37>=4,FString::Printf(TEXT("Wet control marks %d"),Prints37));
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
  Next(90);
 }
 return;
}
if(Study38){
 const int K38=Frame-1;
 const FVector Here38(-3000.,-160.,0.);
 if(!K38){
  Free=true;Start(2099);Next(3);Follow=false;Clean=true;Inspect=false;
  SetActorLocation({-4160.,0.,98.},false,nullptr,ETeleportType::TeleportPhysics);
  ReviewImpact=true;
  auto* Bench38=GetWorld()->SpawnActor<AActor>(Here38,FRotator::ZeroRotator);
  auto* TestBox=NewObject<UStaticMeshComponent>(Bench38);
  Bench38->SetRootComponent(TestBox);
  TestBox->SetMobility(EComponentMobility::Movable);
  TestBox->SetStaticMesh(MeshFor("Cube"));
  TestBox->SetCollisionProfileName("BlockAllDynamic");TestBox->SetCanEverAffectNavigation(false);
  TestBox->RegisterComponent();TestSurface38=TestBox;
  Burn(Here38+FVector(47.,-87.,0.),true);
  Burn(Here38+FVector(222.,-56.,0.),false);
  Burn(Here38+FVector(442.,0.,0.),false);
  HydrantJet(Here38+FVector(-166.,0.,0.));
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,16);
  Check(Fires.Num()>=3&&Jets.Num()==1,"Concurrent exposure bench started");
  Quiet38=true;
 }
 ReviewImpact=true;ReviewEye=Here38+FVector(-108.,691.,171.);ReviewFocus=Here38+FVector(63.,0.,112.);
 if(TestSurface38.IsValid()){
  auto* Support38=TestSurface38.Get();
  if(K38<193){
   Support38->SetWorldScale3D(FVector(.48,1.8,.44));
   Support38->SetWorldLocation(Here38+FVector(-92.+27.*sin(K38*.048),0.,22.));
  }else{
   Support38->SetWorldScale3D(FVector(1.65,.14,1.7));
   Support38->SetWorldLocation(ReviewEye+FVector(0.,-129.,K38>=282&&K38<358?0.:500.));
  }
 }
 const bool Stem39=FParse::Param(FCommandLine::Get(),TEXT("ZeroStem39"));
 if((Stem39||FParse::Param(FCommandLine::Get(),TEXT("ZeroAudio38")))&&K38>=30&&K38<=366&&(K38-30)%48==0){
  static const TCHAR* Sequence39[]={TEXT("Cable_Snap"),TEXT("Wet"),TEXT("Cloth"),TEXT("Slabs"),TEXT("Paper"),TEXT("Drip"),TEXT("Frame_Fracture"),TEXT("Cable_Snap")};
  Marker39=true;
  auto* Played39=Sound(Sequence39[(K38-30)/48],FVector::ZeroVector,.64f,2,1.f);
  Check(Played39!=nullptr,FString::Printf(TEXT("Reference39 frame %d world %.6f"),K38,Clock));
  Marker39=false;
 }
 if(!Stem39&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroAudio38"))&&K38>=200&&K38<=340&&(K38-200)%35==0){
  Sound("Cable_Snap",ReviewEye+FVector(0.,-258.,0.),.91f,2,1.f);
 }
 if(K38==360){
  Check(Raised38>0&&Depth38<.2,FString::Printf(TEXT("Moving ledge %d distinct contacts, worst %.5f cm"),Raised38,Depth38));
  if(TestSurface38.IsValid())TestSurface38->GetOwner()->Destroy();
 }
 if(Frame==420){
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
  Next(90);
 }
 return;
}
