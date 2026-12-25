// Recording harness. Preserve ordinary camera, pose, equipment, collision and HUD
// until a named close-up segment overrides the view. Only used by -ZeroReel36.
if(Frame==0)return;
const bool PoseBench38=FParse::Param(FCommandLine::Get(),TEXT("ZeroPose38"));
const bool Walk38=FParse::Param(FCommandLine::Get(),TEXT("ZeroWet38"));
const bool Study38=FParse::Param(FCommandLine::Get(),TEXT("ZeroFx38"));
const bool Rooms38=FParse::Param(FCommandLine::Get(),TEXT("ZeroRooms38"));
const bool Lane38=Rooms38&&FParse::Param(FCommandLine::Get(),TEXT("ZeroRoomLane38"));
const bool Alternate37=FParse::Param(FCommandLine::Get(),TEXT("ZeroAlternate37"));
const bool LastShots37=FParse::Param(FCommandLine::Get(),TEXT("ZeroDetail37"));
if(Phase==91){
 if(Wait>.58f)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
 return;
}
if(Phase==90){
 UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
 if(Lane38)Check(Frame==300&&FilmFrames==78,"Two 150-tick lane takes, 78 scheduled exposures");
 else Check(Frame==FilmFrames&&Frame==(PoseBench38?480:Walk38?285:Study38?420:Rooms38?300:LastShots37||Alternate37?330:2370),"All requested review frames written");
 if(!LastShots37&&!Alternate37&&!Rooms38&&!Study38&&!Walk38&&!PoseBench38)
 Check(GroundedLayers>0&&MaxFireGap<.05,FString::Printf(TEXT("Volume contacts %d, max gap %.4f cm"),GroundedLayers,MaxFireGap));
 Save();Next(91);return;
}
#include "Study38.inl"
const int Time36=Frame-1+(Rooms38?1620:LastShots37?2040:Alternate37?1170:0);
if(Rooms38&&Frame==300){Next(90);return;}
if((LastShots37||Alternate37)&&Frame==1)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,14);
if(Alternate37&&Frame==330){
 Check(Systems.IsValidIndex(7)&&Systems[7],"Alternate Niagara loaded");
 UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
 Next(90);return;
}
if(Time36==0){
 MenuSeconds=0.;Next(1);
 UAudioMixerBlueprintLibrary::StartRecordingOutput(this,83);
}
if(Time36<300){
 if(Time36==50)Check(Opening36()&&Played36,"Ident and street dolly");
 if(Time36==235)Check(!Opening36()&&InShowcase()&&MenuIn36==1,"Automatic opening to live menu");
 if(Time36==246){Row=StopRow(StopSettings);Sound("Navigate",{},.45f,4);}
 if(Time36==259){Enter(EScreen::Options);Row=8;Sound("Confirm",{},.56f,4);}
 if(Time36==287){Enter(EScreen::Title);Sound("Back",{},.45f,4);}
 return;
}
if(Time36==300){MenuSeconds=0.;Next(1);}
if(Time36>=450&&Time36<1170){
 const int J=Time36-450;
 ReviewImpact=false;Clean=false;
 if(J==0){
  Next(2);Free=false;FirstPerson=false;Start(2099);Follow=false;
  Sound("Confirm",{},.58f,4);
 }
 if(J<120){
  if(J<91)AddMovementInput(FVector::ForwardVector,.87f);
  Look=FRotator(4.+6.*sin(J*.037),12.*sin(J*.05),0.);
  if(J==52)ToggleView();
  if(J==81)Check(InFirst()&&FVector::Dist2D(GetActorLocation(),Home)>125.,"Walking through perspective handoff");
  if(J==89){Wheel=true;Hover=1;}
  if(J==104)Hover=3;
  return;
 }
 if(J<600){
  const int Index=(J-120)/120, K=(J-120)%120;
  if(K==0){
   Next(3);Wheel=false;FirstPerson=false;Free=false;Start(2099);Follow=false;Equip(Index);
   SetActorLocation({-3938.,0.,97.},false,nullptr,ETeleportType::TeleportPhysics);
  }
  const FVector Aims[]={{-1450,-880,925},{-2518,416,112},{-1410,880,642},{-2840,-594,250}};
  const FVector Point=Aims[Index];
  if(K<20)Look=(Point-GetActorLocation()).Rotation();
  if(K==55)ToggleView();
  if(K>=20&&K<=87){
   Charging=true;Power=FMath::Min(1.,(K-19.)/52.);AimAt(Point);
   if(K==87)Throw();
  }
  if(K==85)Check(InFirst()&&Charging&&Tool==Index&&Ammo==Budget,"Switched with live tool "+FString::FromInt(Index));
  if(K==105)Check(Ammo==Budget-1,"Single debit "+FString::FromInt(Index));
  if(K==111)ToggleView();
  return;
 }
 const int Walk=J-600;
 if(Walk==0){Free=true;Start(2099);FirstPerson=true;Follow=false;Equip(0);}
 Look=FRotator(2.-89.*(FMath::SmoothStep(1.,19.,double(Walk))-FMath::SmoothStep(36.,57.,double(Walk))),-90.*FMath::SmoothStep(30.,61.,double(Walk)),0.);
 if(Walk==36){
  // Approach the left corner of the nearest occupied shopfront.
  SetActorLocation({-3190.,-280.,97.},false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Walk>=36&&Walk<101)AddMovementInput(FVector(0.,-1.,0.),1);
 if(Walk==96)ToggleView();
 if(Walk==100){Inspect=true;Turn=30.;OrbitPitch=17.;}
 if(Walk>100)Turn+=6.;
 return;
}
// Remap the portrait and live street contact sequence onto this timeline.
if(Time36==1920){ClearRound();Enter(EScreen::Title);MenuSeconds=0.;Neutral37=true;Next(1);}
if(Time36>=2250){
#include "Wall37.inl"
 if(Time36==2369){
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
  Next(90);
 }
 return;
}
if(Time36>=2040){
 const int K=Time36-2040;
 if(K==0){Neutral37=false;Next(3);Free=true;Start(2099);Clean=true;Follow=false;Inspect=false;}
 ReviewImpact=true;
 if(K<105){
  const double Drift37=FMath::SmoothStep(25.,96.,double(K));
  ReviewEye={-2440.-129.*Drift37,110.,872.-354.*Drift37};ReviewFocus={-1961.,0.,945.-385.*Drift37};
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroWide38"))){
   ReviewEye={-2975.,-38.,172.};ReviewFocus={-1850.,52.,614.};
  }
  if(K==12){
   int I=City.IndexOfByPredicate([](const FBlockSection& B){return B.Type==EBlockType::Cable&&FMath::Abs(B.P.X+2040.)<120.;});
   Check(I>=0,"Cable section found");
   if(I>=0){
    Check(!TouchLine37({-2090.,-1500.,944.},{-1860.,-1500.,944.},4.),"Off-span path ignored");
    Check(TouchLine37({-2090.,0.,945.},{-1860.,0.,945.},18.),"Swept cable contact");
   }
  }
  if(K==46&&FParse::Param(FCommandLine::Get(),TEXT("ZeroCircuit39"))){
   const int Support39=City.IndexOfByPredicate([](const FBlockSection& B){return B.Type==EBlockType::Tower&&B.P.Equals({-2300.,-880.,0.},2.);});
   Check(Support39>=0,"Circuit39 support located after sweep");
   if(Support39>=0)QueueSection(Support39,0);
  }
  if(K==43){
   Check(Cuts37==1&&Flashes37>0,"Broken cable and light");
   Check(Circuits.ContainsByPredicate([](const FNeonCircuit& C){return C.ReadyAfter>1.e8f&&C.Spill.IsValid()&&C.Spill->Intensity<=.01f;}),"Nearby sign offline");
  }
 }else{
  if(K==105){Start(2099);Clean=true;Follow=false;SetActorLocation({-2500.,-210.,98.},false,nullptr,ETeleportType::TeleportPhysics);Check(Cuts37==0&&Prints37==0&&!Circuits.ContainsByPredicate([](const FNeonCircuit& C){return C.ReadyAfter>1.e8f;}),"Cable and sole reset");}
  AddMovementInput(FVector::ForwardVector,.85f);
  ReviewImpact=true;ReviewEye=GetActorLocation()+FVector(-169.,91.,61.);ReviewFocus=GetActorLocation()+FVector(-60.,0.,-85.);
  if(K==209){
   Check(Prints37>=2,FString::Printf(TEXT("Wet steps %d"),Prints37));

  }
 }
 return;
}
const int N=Time36>=1920?Time36-1920:Time36<450?Time36-300:Time36-1020;
ReviewImpact=true;Clean=true;Inspect=false;FirstPerson=false;
if(N<150){
 const double U=N/149.;
 const FRotator Turn35=GetActorRotation();
 ReviewFocus=GetActorLocation()+Turn35.RotateVector({12.,0.,75.});
 ReviewEye=ReviewFocus+Turn35.RotateVector({42.+32.*U*U,-13.+32.*U,3.+3.*sin(U*PI)});
 if(!Neutral37&&N==9)Check(FaceBlink>.75,"Closed eyelids at blink apex");
 if(!Neutral37&&N==45)Check(FaceSmile>.72,"Smile reaches corners");
}else{
 const int Begin35=N<330?150:N<480?330:N<600?480:N<750?600:750;
 const int K=N-Begin35;
 if(K==0){
  Next(3);Free=true;Start(Rooms38?Seed:2099);Clean=true;Follow=false;Inspect=false;Equip(0);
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
  if(K==35)Next(36);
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
  if(Lane38){
   ReviewEye={-3630.,294.,755.};ReviewFocus={-2300.,-640.,Office35?1260.:690.};
  }
  else if(Rooms38&&K>=92){
   // Keep the released piece in view. The old wide lens at Y=1335
   // looked through the opposite facade for the final 58 exposures.
   const double Pull41=FMath::SmoothStep(92.,146.,double(K));
   ReviewEye+=FVector(Office35?-68.:68.,87.,124.)*Pull41;
   if(!Office35)ReviewEye+=FVector(-168.,-155.,108.)*FMath::SmoothStep(115.,142.,double(K));
  }
 }
}
return;
