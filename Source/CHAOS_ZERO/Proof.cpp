#include "Zero.h"
#include "Replay10.h"
#include "NovaContact7.h"
#include "NovaStyle5.h"
#include "PonyFloor5.h"
#include "RunnerBridge5.h"
#include "Duel8.h"
#include "Body12.h"
#include "Echo11.h"
#include "Pages11.h"
#include "Topple10.h"
#include "Pall11.h"
#include "Paint11.h"
#include "Look5.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "NiagaraComponent.h"
#if !UE_BUILD_SHIPPING
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "Components/SplineMeshComponent.h"
#include "Physics38.h"
#include "Collection38.h"
#include "City37.h"
#include "RainTitle.h"
#include "Sound/SoundSubmix.h"
#include "Components/WidgetComponent.h"
#include "NovaTitle.h"
#include "Components/PointLightComponent.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkeletalMeshComponent.h"
#include "AnimationRuntime.h"
#include "NovaTread.h"
#include "SoleProbe7.h"
#include "NovaFace6.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Sound/SoundWave.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"
#include "RHI.h"
#include "RenderTimer.h"
#include "HAL/PlatformProcess.h"
#include "NiagaraSystem.h"
#include "AudioMixerBlueprintLibrary.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "IImageWrapper.h"
#include "PersonaReel40.inl"
#include "NovaDrop40.inl"
#include "Wreck43.inl"

// Drive the real actor, camera, projectiles and physics in a standalone build.
void AZeroRunner::AimAt(FVector Point)
{
 FMinimalViewInfo View;
 Look=(Point-GetActorLocation()).Rotation();
 for(int k=0;k<6;k++){
  CalcCamera(0,View);
  Look=(Point-Eye).Rotation();
 }
}
void AZeroRunner::Auto(float Dt)
{
 auto Check=[&](bool OK,FString What){
  Checks++;if(!OK)Failures++;
  Report+=(OK?FString("PASS "):FString("FAIL "))+What+"\n";
 };
 auto Snap=[&](FString N){if(Demo)FScreenshotRequest::RequestScreenshot(Folder/(N+".png"),false,false);};
 auto Save=[&](){
  if(Life37)Life37->Save38(*this);
  if(Layers5.Ready())Check(Layers5.Save(*this),"Saved Niagara event and layer audit");
  else if(FParse::Param(FCommandLine::Get(),TEXT("ZeroJangaProof5")))
   Check(false,"Requested Janga5 Niagara library was unavailable");
  auto Store38=[&](const FString& Buffer,const TCHAR* LogName){
   if(!Buffer.IsEmpty())Check(FFileHelper::SaveStringToFile(Buffer,*(Folder/LogName),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),FString("Saved ")+LogName);
  };
  Store38(LensTrace38,TEXT("lens38.csv"));
  Store38(FaceTrace38,TEXT("face38.csv"));
  Store38(PoseIndex38,TEXT("posemap38.csv"));
  Store38(NativePoseTrace,TEXT("native41.csv"));
  Store38(NativeSupportTrace,TEXT("support.csv"));
  Store38(SourcePose5,TEXT("source5.csv"));
  FFileHelper::SaveStringToFile(FString("frame,clock_s,clip,pitch,gain,x,y,z,blocked\n")+Onsets38,*(Folder/TEXT("onsets38.csv")));
  FFileHelper::SaveStringToFile(FString("frame,clock_s,pose_ms,street_ms,step_ms,sites,jets,runout,active\n")+CostLog38,*(Folder/TEXT("cost38.csv")));
  Report+=FString::Printf(TEXT("38 spray tests %d unique %d evaluations_without_new_impact %d raised %d max-depth-error-cm %.4f\n"),Probe38,Unique38.Num(),FMath::Max(0,SplashHits37-Unique38.Num()),Raised38,Depth38);
  Report+=FString::Printf(TEXT("37 snapshot transfers %d clamps %d rebounds %d handoff-loss-J %.5f transfer-dv-cmps %.4f peak-step-s %.4f debt-s %.5f overflow-s %.5f prop-spray-probes %d\n"),Handoffs37,SafetyClamps37,Rebounds37,HandoffLossJ37,TransferGap37,PeakStep37,Debt37,Lost37,SplashHits37);
  FFileHelper::SaveStringToFile(FString("frame,world_s,first,cue,x,y,z,wind,gain,pitchBase,started\n")+Events37,*(Folder/"events37.csv"));
  FFileHelper::SaveStringToFile(Report,*(Folder/"checks.txt"));
  FFileHelper::SaveStringToFile(Trace,*(Folder/"frames.csv"));
  FFileHelper::SaveStringToFile(SoundLog,*(Folder/"acoustics.csv"));
  if(Demo||Capture)FFileHelper::SaveStringToFile(JointTrace,*(Folder/"joints.csv"));
  if(Capture)FFileHelper::SaveStringToFile(TurnTrace,*(Folder/"turn.csv"));
 };
 // Fixed simulation steps can run much faster than wall time. Limit the
 // graphics work of unattended captures without altering the live benchmark.
 if((Demo||Capture)&&Reel42!="Echo"&&Reel42!="Pulse"&&Last>0.){
  const double Spare=1./30.-(FPlatformTime::Seconds()-Last);
  if(Spare>0.)FPlatformProcess::SleepNoStats(float(Spare));
 }
 double Now=FPlatformTime::Seconds(),Ms=Last>0?(Now-Last)*1000:0;
 Last=Now;
 if(Clock>1&&Phase<90){
  int Stage=Phase<=1?0:Phase<=2?1:Phase<=5?2:(Phase==16||Phase==19)?4:3;
  Trace+=FString::Printf(TEXT("%.4f,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.4f\n"),Clock,Stage,Ms,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int(GNumDrawCallsRHI[0]),Bits.Num()+Masonry.Num(),Shots.Num(),Score,Voices.Num(),Plumes.Num(),StepGate);
 }
 if((Test||Capture)&&FParse::Param(FCommandLine::Get(),TEXT("ZeroWreck43"))){
  Wreck43::Tick(*this,Check,Save);return;
 }
#include "Review42.inl"
 if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroCollection38"))){
  if(Collection38::Tick(*this,Dt)){Save();FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);}
  return;
 }
 if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroNovaDrop40"))){
  if(NovaDrop40::Tick(*this,Dt)){Save();FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);}
  return;
 }
 if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPhysics38"))){
  if(Physics38::Tick(*this,Dt)){Save();FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);}
  return;
 }
 // Observe only. The hidden CMC owns floor placement.
 auto ObserveMount5=[&](){
  if(!Test||!Source5)return;
  if(!NativeBody||!NativeBody->GetSkeletalMeshAsset()){
   Check(false,"Mount5 missing live body");return;
  }
  const auto* Driver5=Source5->GetMesh();
  // Compare to the capsule-space mount sampled before swapping the mesh.
  const auto Frame5=NativeBody->GetRelativeTransform().GetRelativeTransform(CmcBind7);
  auto Ground6=[this](int Side){
   FVector Point6;
   return SoleProbe7::Lowest(NovaBody6.Get(),Side,Point6)?Point6.Z-PavingZ(Point6):-1.e6;
  };
  const double Left5=Ground6(0),Right5=Ground6(1);
  const double Hip5=PresentedBody()->GetBoneLocation(TEXT("pelvis")).Z;
  const bool Mounted5=Driver5&&Driver5->GetAnimInstance()&&Driver5->IsVisible()&&!Driver5->bHiddenInGame&&
    Driver5==NativeBody.Get()&&NativeBody==NovaBody6&&PresentedBody()==Driver5&&HasNovaMesh()&&
    Driver5->GetAttachParent()==Source5->GetRootComponent()&&
    Driver5->GetAnimInstance()->GetClass()->GetName()==TEXT("SandboxCharacter_CMC_ABP_C")&&
    Frame5.Equals(FTransform::Identity,.001)&&
    NovaActor6&&NovaActor6->GetActorLocation().Equals(Driver5->GetComponentLocation(),.1);
  Check(Mounted5&&Left5>=-.5&&Right5>=-.5&&FMath::IsFinite(Hip5),
    FString::Printf(TEXT("Mount5 phase %d engine %llu offset %s yaw %.2f hip_z %.4f tread_cm %.4f %.4f mounted %d"),
       int(Phase),(unsigned long long)GFrameCounter,*Frame5.GetTranslation().ToString(),
       double(Frame5.Rotator().Yaw),Hip5,Left5,Right5,int(Mounted5)));
 };
 auto Next=[&](int Index){Phase=Index;Wait=0;};
 Wait+=Dt;
 const bool Motion38=Ambient37&&FParse::Param(FCommandLine::Get(),TEXT("ZeroMotion38"));
 const bool Portrait40=Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPortrait40"));
 const bool Cast40=Capture&&!Ambient37&&(Portrait40||FParse::Param(FCommandLine::Get(),TEXT("ZeroPersona40")));
 // Keep Phase below 90 through the final Pose and screenshot callback.
 if(Cast40&&Phase<90&&Frame>=PersonaReel40::Length(Portrait40))Next(90);
 if(Capture&&Clock>2.4f&&Phase<90){
  if(!FilmHandle.IsValid()){
   FilmHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this,Cast40](int32 W,int32 H,const TArray<FColor>& Pixels){
#include "Lens38.inl"
    if(Life37.IsValid())Life37->Expose40(*this);
    if(NativeBody)RecordNativePose();
    if(Cast40)PersonaReel40::Record(*this);
    const bool Jpeg39=FParse::Param(FCommandLine::Get(),TEXT("ZeroJpeg39"));
    const FString Path=Folder/FString::Printf(TEXT("frame_%05d.%s"),Frame-1,Jpeg39?TEXT("jpg"):TEXT("png"));
    if(Pixels.Num()==W*H&&FImageUtils::SaveImageByExtension(*Path,FImageView(Pixels.GetData(),W,H),
       Jpeg39?97:FParse::Param(FCommandLine::Get(),TEXT("ZeroCompact38"))?-1:int32(EImageCompressionQuality::Uncompressed)))++FilmFrames;
   });
  }
  if(!Ambient37||Ticks37++%(Motion38?1:10)==0){
   // Dedicated wide replays retain the source frame number. Record 15 Hz
   // over the fast fracture window and 3 Hz for entry and settling.
   const int Index38=Frame++;
   const int Shot38=Index38%150;
   if(Cast40||!FParse::Param(FCommandLine::Get(),TEXT("ZeroRoomLane38"))||
      Shot38%((Shot38>=34&&Shot38<94)?2:10)==0)
    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("frame_%05d.png"),Index38),false,false);
  }
 }
 if(Cast40){
  PersonaReel40::Tick(*this,Dt,Portrait40,Check,Next,Save);
  return;
 }
 if(Ambient37){
  if(!Ticks37)return;
  if(Phase==91){if(Wait>.58f)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);return;}
  if(Phase==90){
   UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
   FFileHelper::SaveStringToFile(FString("frame,t,camera_x,camera_y,camera_z,wind_x,wind_y,light_x,light_y,light_z,shadows,drops,motes,pages,bags\n")+Breeze37,*(Folder/"breeze.csv"));
   if(Motion38)Check(Frame==FilmFrames&&Frame==270&&FMath::Abs(Clock-11.4f)<.1f,"Native 30 Hz three camera controls");
   else Check(Frame==FilmFrames&&Frame==540&&FMath::Abs(Clock-182.4f)<.1f,"Three stationary 60 s takes sampled at 3 Hz");
   Save();Next(91);return;
  }
  const int Interval38=Motion38?90:1800;
  const int Street=(Ticks37-1)/Interval38;
  if(Ticks37==1){
   Free=true;Start(2099);Next(2);Follow=false;Clean=true;Inspect=false;
  }
  ReviewImpact=true;
  const FVector Eyes[]={{-1870,-62,129},{60,2120,163},{-3240,-2220,148}};
  const FVector Marks[]={{-1320,678,245},{701,2660,230},{-3470,-3100,239}};
  if((Ticks37-1)%Interval38==0)SetActorLocation({-4480.,0.,98.},false,nullptr,ETeleportType::TeleportPhysics);
  ReviewEye=Eyes[Street];ReviewFocus=Marks[Street];
  if(Ticks37==Interval38*3)Next(90);
  return;
 }
 if(Capture&&Reel36){
#include "Review36.inl"
 }
 if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroReel35"))){
#include "Reel35.inl"
 }
 // Optional inspection reel. Only the camera and normal player inputs are directed.
 if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroStudy"))){
  if(Frame==0)return;
  if(Phase==91){
   if(Wait>.58f)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
   return;
  }
  if(Phase==90){
   UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
   Check(Frame==FilmFrames,"All review frames written");
   Check(GroundedLayers>0&&MaxFireGap<.05,FString::Printf(TEXT("Ground contacts %d, max gap %.3f cm"),GroundedLayers,MaxFireGap));
   Check(PublishSamples>0&&PublishGap<.05,FString::Printf(TEXT("%d published glove points, max pose lag %.4f cm"),PublishSamples,PublishGap));
   Check(PadCount>0&&PeakPadGap<2.1&&PeakWrist<41.&&PeakFlex<150.,
    FString::Printf(TEXT("Wrist %.2f deg, elbow %.2f deg, %d stone pad samples, proxy error %.3f cm"),PeakWrist,PeakFlex,PadCount,PeakPadGap));
   Save();Next(91);return;
  }
  const int N=Frame-1;
  if(N==0)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,32);
  const int Sequence=N/114,K=N%114;
  const int Props[]={0,1,0,1,2,3};
  const int Variant=FMath::Min(Sequence,5);
  const int Held=Props[Variant];
  if(Sequence<6&&K==0){
   Start(2099); SetActorLocation({-3938.,0.,97.},false,nullptr,ETeleportType::TeleportPhysics);
   Equip(Held);Clean=true;Follow=false;Inspect=false;
  }
  ReviewImpact=false;
  const FVector Points[]={{-1450,-880,925},{-2518,416,112},{-1410,880,642},{-2840,-594,250}};
  if(Sequence<6){
   const FVector Target=Points[Held];
   if(K<14)Look=(Target-GetActorLocation()).Rotation();
   else if(K<=78){
    Charging=true;Power=FMath::Min(1.,(K-13.)/47.);
    AimAt(Target);
    if(K==78)Throw();
   }
   const bool Close=Sequence==2||Sequence==3;
   const double U=K/114.;
   const double Angle=Close?(Held?62.:84.)-29.*U:111.-49.*U;
   const FVector Pivot=GetActorLocation()+FRotator(0,Look.Yaw,0).RotateVector({Held?24.:6.,6.,Close?59.:6.});
   ReviewImpact=true;
   ReviewFocus=Pivot;
   ReviewEye=Pivot+FRotator(0,Look.Yaw+Angle,0).RotateVector({Close?(Held?136.:116.):259.,0,Close?17.:24.});
  }else{
   if(N==684){
    Start(2099);SetActorLocation({-3938.,0.,97.},false,nullptr,ETeleportType::TeleportPhysics);
    Equip(1);Clean=true;Follow=false;
   }
   if(N<716){
    Charging=true;Power=1.;AimAt(Points[1]);
    if(N==715)Throw();
   }
   const double U=(N-684)/209.;
   ReviewImpact=true;
   ReviewFocus={-2520.,414.,83.};
   ReviewEye={-2870.+U*619.,-131.+U*207.,114.-U*57.};
  }
  if(Frame==894){
   UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
   Next(90);
  }
  return;
 }
 if(Crushed&&Phase>=2&&Phase<=10){
  Check(false,FString::Printf(TEXT("Unexpected impact during long-range shot %d at %.2fs"),Phase,Wait));
  Snap("UnexpectedImpact");Next(90);
 }
 if(Clock>135&&Phase<90){Check(false,"Timeout");Next(90);} // 105 before R13: the last phase waits for a whole round of the watch now.
 // WO6-9. The MetaHuman handoff changed. With R5's mark, the first
 // contact can be the separate shop post (section 42), not the facade.
 // Use the next window centre on the same frontage. Keep the R5 input
 // replay available and leave the independent stationary fixture alone.
 // Run the vehicle check in the intact street. In the H609 and H610
 // tests permanent debris stopped the trajectory before it reached the
 // vehicle. The four inputs still share one round, its budget and debris.
 const bool VehicleFirst6=Test&&NovaBody6&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroLegacyCascade6"))&&
   !FParse::Param(FCommandLine::Get(),TEXT("ZeroIndependentCascade5"));
 const auto CascadeMark6=[this](){
  static const bool Legacy6=FParse::Param(FCommandLine::Get(),TEXT("ZeroLegacyCascade6"))||
                            FParse::Param(FCommandLine::Get(),TEXT("ZeroIndependentCascade5"));
  const bool Window6=Test&&NovaBody6&&!Legacy6;
  return FVector(-1450.,-880.,Window6?1044.:925.);
 };
 switch(Phase){
 case 0:
  if(Clock>2.4f){
   FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
   Report=FString::Printf(TEXT("Win64  %dx%d   preset %d  seed %d   attempts %d\n"),Size.X,Size.Y,Quality,Seed,Budget);
   Check(Fade&&Sector&&Glyphs&&NativeBody&&NativeBody->GetSkeletalMeshAsset()&&NativeBody->GetAnimInstance()&&!GetMesh()->GetSkinnedAsset()&&Wear.Num()==20&&Wear[19].IsValid()&&Logo,"Runner rig, animation graph, gear and title texture");
   // Validate the rendered material and mesh independently of the menu label.
   const auto* Skin=NovaOutfit6?NovaOutfit6->GetMaterial(0):PresentedBody()->GetMaterial(0);
   const bool B1=GetNameSafe(PresentedBody()->GetSkinnedAsset())==TEXT("SK_NovaB1");
   const bool Lined12=!FParse::Param(FCommandLine::Get(),TEXT("ZeroOldSkin12"))&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroSleeve7"));
   const auto* Expected=NovaActor6&&Lined12?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MetaHuman6/Cover12/Nova6A/Coat/M_NovaCuff7.M_NovaCuff7")):
       NovaActor6?LoadObject<UMaterialInterface>(nullptr,
       FParse::Param(FCommandLine::Get(),TEXT("ZeroSleeve7"))?
       TEXT("/Game/Face7/Sleeve/M_NovaSleeve7.M_NovaSleeve7"):
       TEXT("/Game/Face7/Sleeve/M_NovaCuff7.M_NovaCuff7")):B1?LoadObject<UMaterialInterface>(nullptr,NovaStyle5::Detail()?
       (NovaStyle5::Umber()?
        TEXT("/Game/Zero/PortraitFix5/M_U5_Nova40Leather.M_U5_Nova40Leather"):
        TEXT("/Game/Zero/B15/M_Hands15.M_Hands15")):TEXT("/Game/Zero/B1/M_HandsB1.M_HandsB1")):Mat("Nova40");
   const bool Matched=Skin&&Expected&&Skin->GetMaterial()==Expected->GetMaterial();
   Report+=FString::Printf(TEXT("Menu expected %s, actual %s, matched %d\n"),
     *GetNameSafe(Expected),*GetNameSafe(Skin?Skin->GetMaterial():nullptr),int(Matched));
   // The CMC character owns the body. The assembly owns face and coat.
   auto Surface6=[this](const USkeletalMeshComponent* C){
    const AActor* ExpectedOwner=C==NovaBody6.Get()?static_cast<AActor*>(Source5.Get()):NovaActor6.Get();
    return IsValid(C)&&C->GetOwner()==ExpectedOwner&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame;
   };
   const bool Visible6=IsValid(NovaActor6.Get())&&!NovaActor6->IsHidden()&&
       Surface6(NovaBody6.Get())&&Surface6(NovaHead6.Get())&&Surface6(NovaOutfit6.Get())&&
       PresentedBody()==NovaBody6.Get()&&NovaHead6->GetAttachParent()==NovaBody6.Get()&&
       NovaOutfit6->LeaderPoseComponent.Get()==NovaBody6.Get()&&HasNovaMesh();
   const bool Single7=NativeBody&&NativeBody==NovaBody6&&NativeBody->IsVisible()&&BodyPose&&!BodyPose->IsVisible()&&
       !BodyPose->GetSkinnedAsset()&&!BodyPose->IsComponentTickEnabled()&&!GetMesh()->GetSkinnedAsset()&&
       Source5&&Source5->GetMesh()==NativeBody.Get()&&!Source5->IsHidden()&&!NativeBody->bHiddenInGame&&
       NativeBody->GetAnimInstance()&&NativeBody->GetAnimInstance()->GetClass()->GetName()==TEXT("SandboxCharacter_CMC_ABP_C");
   const bool Joints6=Visible6&&NovaBody6->GetBoneIndex("foot_l")>=0&&NovaBody6->GetBoneIndex("foot_r")>=0&&
       NovaHead6->GetBoneIndex("FACIAL_L_EyelidUpperA")>=0&&NovaHead6->GetBoneIndex("FACIAL_R_ForeheadIn")>=0&&
       NovaHead6->GetBoneIndex("FACIAL_L_LipCorner")>=0;
   // NovaTitle::Select leaves only the belt pouch visible. It must actually
   // be Pack03 on Nova's pelvis, never a replacement item or an empty slot.
   auto* Pack6=Wear.IsValidIndex(19)?Wear[19].Get():nullptr;
   auto* Belt6=Pack6?Cast<UStaticMeshComponent>(Pack6->GetRootComponent()):nullptr;
   const bool Pouch6=NovaBody6&&Belt6&&Belt6->IsRegistered()&&Belt6->IsVisible()&&!Belt6->bHiddenInGame&&
       !Pack6->IsHidden()&&Belt6->GetStaticMesh()&&Belt6->GetStaticMesh()==MeshFor("Pack03")&&
       Belt6->GetAttachParent()==NovaBody6.Get()&&Belt6->GetAttachSocketName()==TEXT("pelvis");
   bool Empty6=Wear.Num()==20;
   TSet<const AActor*> Actors6;
   for(int32 I=0;I<Wear.Num();++I){
    const auto* Piece6=Wear[I].Get();
    if(!Piece6||Actors6.Contains(Piece6)||(I!=19&&!Piece6->IsHidden())){
     Report+=FString::Printf(TEXT("Title6 invalid, duplicate or exposed Wear[%d]\n"),I);
     Empty6=false;
    }
    if(Piece6)Actors6.Add(Piece6);
   }
   for(const auto& Glow6:GlowStrips)if(!Glow6.IsValid()||!Glow6->IsHidden())Empty6=false;
   // All six actual props must also be present and mounted on the correct
   // visible skeleton, even when stowed. No silent fallback to a mixed set.
   constexpr int32 Slots6[]={3,4,5,6,17,18};
   constexpr const TCHAR* Shapes6[]={TEXT("Rock03"),TEXT("Arc09"),TEXT("Fork09"),TEXT("Orbit03"),TEXT("Comet09"),TEXT("Pulse09")};
   static_assert(UE_ARRAY_COUNT(Slots6)==UE_ARRAY_COUNT(Shapes6));
   const bool Control6=FParse::Param(FCommandLine::Get(),TEXT("ZeroKitControl6"));
   int32 Bound6=0;
   for(int32 I=0;I<int32(UE_ARRAY_COUNT(Slots6));++I){
    const int32 Slot6=Slots6[I];
    auto* Piece6=Wear.IsValidIndex(Slot6)?Wear[Slot6].Get():nullptr;
    auto* Part6=Piece6?Cast<UStaticMeshComponent>(Piece6->GetRootComponent()):nullptr;
    const FName Hand6((Slot6==4||Slot6==5)?TEXT("hand_l"):TEXT("hand_r"));
    const FString Asset6=FString(TEXT("SM_N6_"))+Shapes6[I];
    UStaticMesh* Mesh6=Part6?Part6->GetStaticMesh():nullptr;
    if(Mesh6&&Piece6->IsHidden()&&Part6->IsRegistered()&&NovaBody6&&NovaBody6->GetBoneIndex(Hand6)>=0&&
       Part6->GetAttachParent()==NovaBody6.Get()&&Part6->GetAttachSocketName()==Hand6&&
       (Control6?Mesh6==MeshFor(Shapes6[I]):Mesh6->GetPathName()==
         FString(TEXT("/Game/MetaHuman6/Props/Kit01/"))+Asset6+TEXT(".")+Asset6))++Bound6;
    else Report+=FString::Printf(TEXT("Title6 invalid mount Wear[%d] mesh=%s\n"),Slot6,*GetPathNameSafe(Mesh6));
   }
   Report+=FString::Printf(TEXT("Title6 visible=%d native_single=%d joints=%d pouch=%d stowed=%d props=%d/6 control=%d\n"),
       int(Visible6),int(Single7),int(Joints6),int(Pouch6),int(Empty6),Bound6,int(Control6));
   const bool Ready=Screen==EScreen::Title&&Rows()==StopRow(Stops11)&&MenuActive&&Single7&&Joints6&&Matched&&Pouch6&&Empty6&&Bound6==6;
   Check(Ready,"Title shows Nova alone with empty hands");
   // Count and evaluate framing and animation even if a worn item failed.
   FVector2D Top(0,0),Middle(0,0);
   double Bottom=0.;
   bool Framed=Visible6&&PC&&Size.X>0&&Size.Y>0;
   if(Framed){
    const FVector Crown=NovaHead6->Bounds.GetBox().Max;
    const double Scale=FMath::Min(Size.X/1920.,Size.Y/1080.);
    const FVector2D Offset((Size.X-1920.*Scale)*.5,(Size.Y-1080.*Scale)*.5);
    Framed=PC->ProjectWorldLocationToScreen(Crown,Top)&&PC->ProjectWorldLocationToScreen(GetActorLocation(),Middle);
    Top=(Top-Offset)/Scale;
    Middle=(Middle-Offset)/Scale;
    for(int32 Side6=0;Side6<2;++Side6){
     FVector Boot;
     FVector2D Sole(0,0);
     if(!SoleProbe7::Lowest(NovaBody6.Get(),Side6,Boot)||!PC->ProjectWorldLocationToScreen(Boot,Sole)){
      Framed=false;
      continue;
     }
     Bottom=FMath::Max(Bottom,(Sole.Y-Offset.Y)/Scale);
    }
   }
   Check(Framed&&FMath::Abs(Middle.X-1450.)<32.&&FMath::Abs(Middle.Y-520.)<35.&&Top.Y>0.&&Bottom<1080.&&Bottom-Top.Y>680.,
         FString::Printf(TEXT("Menu framing (1920 x 1080) centre %.1f, %.1f  crown %.1f  soles %.1f"),Middle.X,Middle.Y,Top.Y,Bottom));
   Check(Visible6&&Single7&&Cast<UNovaFace6>(NovaHead6->GetAnimInstance())&&
         NovaHead6->GetPostProcessInstance()&&!NovaHead6->GetDisablePostProcessBlueprint()&&
         NativeBody->IsComponentTickEnabled(),"Title animates directly on Nova skeleton");
   Stamp=float(GetActorRotation().Yaw);
   int Valid=0;for(auto& Pair:Clips)if(Pair.Value)Valid++;
   Check(Brand36&&Font36&&Mark36&&Veil36&&Played36&&Music42.IsValid(),"36 typography and sound identity");
   Check(Mat("Shop360")&&Mat("Blade367")&&Mat("Route360")&&Mat("Terminal36"),"36 street materials");
   Check(Mat("Rain37")&&Mat("Ring37")&&Mat("Sole37")&&Mat("Flame37")&&Mat("Jet37")&&Mat("Spray37")&&Mat("Runoff37"),"Seven street FX materials present");
   Check(Valid==Clips.Num()&&Valid>=225&&Music42.IsValid()&&Music42->IsPlaying()&&Failures42==0,FString::Printf(TEXT("%d sounds loaded and ambience playing"),Valid));
   Check(Inventory.Num()==4&&!Inventory.Contains(nullptr)&&MeshFor("Orbit03")&&MeshFor("Rock03")&&MeshFor("Substation03"),"New equipment previews, kiosk and authored meshes loaded");
   Check(PresentedBody()->GetBoneIndex(NovaBody6?TEXT("middle_03_l"):TEXT("middle_pad_l"))>=0&&PresentedBody()->GetBoneIndex(NovaBody6?TEXT("middle_03_r"):TEXT("middle_pad_r"))>=0,"Both animated hands loaded");
   Check(Mat("Lite32")&&Mat("Cast32")&&Mat("Panel32")&&Mat("Frame32")&&Mat("Skyline32"),"Five facade materials loaded");
   int ShopCount=0;
   for(const auto& Section:City)for(const auto& Ref:Section.Solid)
    if(auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());C&&(C->GetStaticMesh()==MeshFor("Kei03")||C->GetStaticMesh()==MeshFor("Yatai03")||C->GetStaticMesh()==MeshFor("Salvage03")))ShopCount+=C->GetInstanceCount();
   Check(ShopCount==9,FString::Printf(TEXT("Market props attached to breakable sections %d/9"),ShopCount));
   int FurnitureCount=0;
   for(const auto& Section:City)for(const auto& Ref:Section.Solid)
    if(auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());C&&C->ComponentHasTag(TEXT("Furniture"))&&C->IsCollisionEnabled())FurnitureCount+=C->GetInstanceCount();
   StreetTotal=FurnitureCount+ShopCount;
   Check(FurnitureCount>30&&MeshFor("Hydrant03")&&MeshFor("Barrier03")&&MeshFor("Pole03")&&MeshFor("Bin33"),
         FString::Printf(TEXT("%d street fixtures and shop appliances"),FurnitureCount));
   Check(Mat("Blade0")&&Mat("Sign03Hot")&&Mat("Sign03V0")&&Mat("VendFront03A")&&Mat("Fret03"),"Four source sheets bound to shop, street and signage materials");
   int LiveSigns=0;
   for(const auto& C:Circuits)if(C.Face.IsValid())LiveSigns++;
   Check(LiveSigns==TowerCount*2+24+6+Signs9+Signs10&&MistBanks.Num()==6&&Haze.IsValid(),FString::Printf(TEXT("%d independent sign circuits, %d fog banks"),LiveSigns,MistBanks.Num()));
   Check(Signs10==32&&Walls10Painted==212,FString::Printf(TEXT("Alley signs %d, alley paint %d"),Signs10,Walls10Painted));
   Check(Signs9==12&&Walls9Painted==56&&Mat("Tube9")&&Mat("Sheet9")&&MeshFor("Sheet9"),FString::Printf(TEXT("Company signs %d, wall paint %d"),Signs9,Walls9Painted));
   int FXCount=0;for(auto& V:Systems)if(V)FXCount++;
   Check(FXCount==11,"Niagara sources");
   Check(TowerCount==36&&City.Num()>=70,FString::Printf(TEXT("District %d towers %d sections"),TowerCount,City.Num()));
   Check(InitialBags>=36&&BagGroups.Num()==3,FString::Printf(TEXT("%d separate tied bags in %d mesh groups"),InitialBags,BagGroups.Num()));
   Check(FurnishedRooms==2*TowerCount,FString::Printf(TEXT("Physical window rooms %d"),FurnishedRooms));
   if(Native)Check(Size.X==3840&&Size.Y==2160,"4K output");
   if(FlightTest)Follow=true;
   if(Demo||Capture)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,72);
   Snap("01_Menu");Next(1);
  }break;
 case 1:
  if(Wait>1.18f&&Wait-Dt<=1.18f)Snap("01B_MenuTurn");
  if(Wait>1.35f&&Wait-Dt<=1.35f){
   const double Angle=FMath::Abs(FMath::FindDeltaAngleDegrees(double(Stamp),GetActorRotation().Yaw));
   Check(Angle<.01,FString::Printf(TEXT("Menu fixed actor yaw, drift %.3f degrees"),Angle));
   Check(TitlePanel&&TitlePanel->IsVisible()&&TitleBook,"In-world menu visible");
  }
  if(Wait>(Capture?32.f:1.35f)){
   if(Capture)Check(FMath::Abs(FMath::FindDeltaAngleDegrees(double(Stamp),GetActorRotation().Yaw))<1.,"32 second performance keeps a fixed actor yaw");
   if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroMenuMount5"))){
    Check(Source5!=nullptr,"Mount5 live CMC required");
    Start(Seed);Next(31);
   }else{Start(Seed);Equip(1);Follow=false;Next(25);}
  }break;
 case 31:case 33:
  // Dedicated -ZeroTest -ZeroMenuMount5: two real Title to Run transitions.
  if(Wait>.2f)ObserveMount5();
  if(Wait>=1.25f){
   if(Phase==31){ClearRound();Enter(EScreen::Title);Next(32);}
   else{Save();Next(91);}
  }
  break;
 case 32:
  if(Wait>=1.25f){
   Check(Screen==EScreen::Title&&MenuActive&&NativeBody&&
         NativeBody->GetAnimInstance()&&NativeBody->GetAnimInstance()->GetClass()->GetName()==TEXT("SandboxCharacter_CMC_ABP_C")&&
         NativeBody==NovaBody6&&HasNovaMesh(),"Mount5 restored title graph");
   Start(Seed);Next(33);
  }
  break;
 case 25:{
   ReviewImpact=Demo||Capture;
   ReviewFocus={-2300,-808,1790};
   ReviewEye={-2300+52.*Wait,-484.,1800.+18.*Wait};
   if(Wait>1.43f&&Wait-Dt<=1.43f)Snap("17_Room");
   if(Wait>1.85f||Test){ReviewImpact=false;Next(26);}
   break;}
 case 26:{
   if(Wait>.28f&&Wait-Dt<=.28f)ObserveMount5();
   Charging=true;Power=FMath::Min(Wait,1.f);AimAt(BagSample);
   if(Wait>.72f&&Wait-Dt<=.72f)Snap("18_AimBag");
   if(Wait>1.38f){Throw();Next(27);}
   break;}
 case 27:{
   ReviewImpact=Demo||Capture;ReviewFocus=BagSample+FVector(0,0,53);
   ReviewEye=BagSample+FVector(122,205,101);
   if(Wait>.34f&&Wait-Dt<=.34f)Snap("19_Litter");
   if(Wait>1.41f&&Wait-Dt<=1.41f)Snap("20_Settling");
   if(Wait<2.12f)break;
   auto Bags=[&](){int n=0;for(auto G:BagGroups)if(G.IsValid())n+=G->GetInstanceCount();return n;};
   Check(BagsOpened==1&&Bags()==InitialBags-1&&HardBits==0&&RockHits==0&&Towers==0&&Masonry.IsEmpty()&&CanBits==2&&PaperBits==9&&SoftBits==4,
      FString::Printf(TEXT("Bag impact: bags opened %d, paper %d, film %d, cans %d, hard chips %d, stones %d"),BagsOpened,PaperBits,SoftBits,CanBits,HardBits,RockHits));
   ReviewImpact=false;
   Start(Seed);
   Check(Bags()==InitialBags&&Bits.IsEmpty(),"Reset restores all bag instances and clears loose contents");
   TotalShots=Launches[1]=ReleaseSamples[1]=HitMask=0;Follow=FlightTest;
   Check(!MenuActive&&MenuSeconds==0.&&GetActorLocation().Equals(Home,4.)&&GetActorRotation().IsNearlyZero()
         &&GetCharacterMovement()->MovementMode!=MOVE_None,"Start restores gameplay position, orientation and movement");
   Check(Ammo==Budget&&RemovedProps.IsEmpty(),"Initial shared budget and intact district");
   Charging=true;Power=.5f;Equip(0);Throw();Check(!Charging&&Shots.IsEmpty()&&Ammo==Budget,"Clearing charge prevents accidental launch");
   float Low=VelocityFor(.1f).Size();float High=VelocityFor(.95f).Size();
   Check(High>Low*1.75f,FString::Printf(TEXT("Charge velocity %.1f / %.1f"),Low,High));
   Next(2);
   break;}
 case 2:
  if(Portrait){
   Inspect=true;Turn=Capture?175.f-Wait*52.f:(Wait<1.1f?180.f:Wait<2.16f?132.f:34.f);
   if(Wait>.85f&&Wait-Dt<=.85f)Snap("08_Portrait");
   if(Wait>1.93f&&Wait-Dt<=1.93f)Snap("09_Profile");
   if(Wait>2.88f&&Wait-Dt<=2.88f)Snap("10_Back");
   if(Wait>3.08f){Inspect=false;Turn=0;Portrait=false;Next(2);}
   break;
  }
  if(Wait<1.06f)AddMovementInput(-FVector::ForwardVector);
  if(Wait>1.15f&&Wait-Dt<=1.15f)Snap("02_Street");
  if(Wait>1.15f&&Wait<2.72f)Look=FMath::RInterpTo(Look,FRotator(40,-49,0),Dt,3.f);
  if(Wait>2.62f&&Wait-Dt<=2.62f)Snap("02B_Facade");
  if(Wait>2.72f)Look=FMath::RInterpTo(Look,FRotator(12,-20,0),Dt,4.f);
  if(Wait>3.5f){
   Check(FVector::Dist2D(Home,GetActorLocation())>250,FString("Traversal ")+GetActorLocation().ToString());
   if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroIndependentCascade5"))){
    // The movement test ends above. Start an independent stationary
    // fixture at the measured H412 location. Never alter a live flight,
    // damage queue, geometry, or solver state to obtain a tower hit.
    Start(Seed);
    Check(SetActorLocation(FVector(-3947.125,0.,Home.Z),false,nullptr,ETeleportType::TeleportPhysics),
          "Cascade5 initial location set before input");
    ResetSource5();
    Look=FRotator(12.,-20.,0.);
    Next(34);
   }else if(VehicleFirst6){Equip(1);Next(7);}
   else Next(3);
  }break;
 case 34:
  if(Wait>.55f){
   const FVector Expected5(-3947.125,0.,Home.Z);
   const bool Ready5=FVector::Dist2D(Expected5,GetActorLocation())<.5&&GetVelocity().Size2D()<1.&&
    Screen==EScreen::Run&&!Crushed&&!Charging&&Tool==0&&Ammo==Budget&&Shots.IsEmpty()&&
    Score==0&&Towers==0&&Spans==0&&Fixtures==0&&Peak==0&&Ruins.IsEmpty()&&Masonry.IsEmpty()&&
    Drop==0&&FloorContacts==0&&Fires.IsEmpty()&&GroundedLayers==0;
   Check(Ready5,FString::Printf(TEXT("Cascade5 stationary clean district at %s before independent release"),
         *GetActorLocation().ToString()));
   Next(3);
  }
  break;
 case 3:
  Charging=true;Power=FMath::Min(1.f,Wait/1.24f);AimAt(CascadeMark6());
  if(Wait>.93f){Snap("03_Charge");Next(4);}
  break;
 case 4:
  Power=FMath::Min(1.f,.75f+Wait);AimAt(CascadeMark6());
  GripReview=Demo&&Wait<.35f;
  if(Wait>.29f&&Wait-Dt<=.29f)Snap("Grip0");
  if(Wait>.64f){
   Throw();
   Check(Ammo==Budget-(VehicleFirst6?2:1)&&Shots.Num()==1,"Cascade launch debits exactly once");
   if(Test&&Shots.Num()==1)Report+=FString::Printf(TEXT("Cascade6 mark %s camera hit %s\n"),
    *CascadeMark6().ToCompactString(),*Shots[0].AimPoint.ToCompactString());
   Next(5);
  }break;
 case 5:
  // H713 recorded a genuine concrete strike on the stationary player
  // four seconds after release. Exercise evasion by backing away after
  // the same throw. Keep the slab lethal and the original input replay.
  if(VehicleFirst6&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroStationaryCascade7"))){
   if(Wait>.95f&&Wait<2.68f&&GetActorLocation().X>-3920.)
    AddMovementInput(-FVector::ForwardVector);
   if(Wait>2.92f&&Wait-Dt<=2.92f)
    Report+=FString::Printf(TEXT("Cascade7 on-foot retreat at %s, speed %.2f cm/s, budget %d\n"),
     *GetActorLocation().ToCompactString(),GetVelocity().Size2D(),Ammo);
  }
  if(FlightTest&&Wait>.28f&&Wait-Dt<=.28f)Snap("11_Stone");
  if(Wait>1.08f&&Wait<3.72f)Look=FMath::RInterpTo(Look,FRotator(20,-23,0),Dt,3.8f);
  if(Wait>1.45f&&Wait-Dt<=1.45f)Snap("04_Fracture");
  if(Wait>2.17f&&Wait-Dt<=2.17f)Snap("12_Fall");
  if(Wait>3.02f&&Wait-Dt<=3.02f)Snap("13_Cascade");
  if(Wait>3.72f)Look=FMath::RInterpTo(Look,FRotator(-4,-17,0),Dt,4.2f);
  if(Wait>4.51f&&Wait-Dt<=4.51f)Snap("14_Rubble");
  if(Wait>4.65f){
   Check(Score>0&&Towers>0&&Peak>=2&&!Crushed,FString::Printf(TEXT("Distant cascade survived, score %d, towers %d, peak %d"),Score,Towers,Peak));
   int Sim=0;for(auto& B:Bits)if(B.Model.IsValid()&&Cast<UPrimitiveComponent>(B.Model->GetRootComponent())->IsSimulatingPhysics())Sim++;
   Check(Sim>0&&Sim<=128,FString::Printf(TEXT("%d active Chaos chips"),Sim));
   Check(Towers>0&&Drop>400&&FloorContacts>0,FString::Printf(TEXT("%d towers, %d spans, %d physical chunks, max drop %.1f, low contacts %d"),Towers,Spans,Masonry.Num(),Drop,FloorContacts));
   Check(!Fires.IsEmpty()&&Fires[0].FX.Num()>=1&&Fires[0].Layers.Num()==2&&Fires[0].Layers[1].Quad.IsValid()&&Fires[0].Layers[1].Quad->GetStaticMesh()==MeshFor("Cube")&&Fires[0].Sparks.IsValid()&&GroundedLayers>0&&MaxFireGap<.05,
    FString::Printf(TEXT("Volumetric FireRoil contact, ember bed and Niagara smoke, %d surface samples, max air gap %.3f cm"),GroundedLayers,MaxFireGap));
   Check(Ruins.Num()>0&&SettledBlocks>0,"Persistent solid rubble after first cascade");
   Wheel=true;Hover=1;Next(6);
  }break;
 case 6:
  Look=FMath::RInterpTo(Look,FRotator(0,14,0),Dt,3.8f);
  if(Wait>.33f&&Wait-Dt<=.33f)Snap("05_Wheel");
  if(Wait>1.1f){Wheel=false;Equip(VehicleFirst6?2:1);Next(VehicleFirst6?8:7);}break;
 case 7:case 8:case 9:{
   const int Want=Phase-6;
   if(Tool!=Want)Equip(Want);
   const FVector Where=Want==1?FVector(-2518,416,112):Want==2?FVector(-1410,880,642):FVector(-3640,-595,250);
   if(Wait<.75f)Look=FMath::RInterpTo(Look,(Where-GetActorLocation()).Rotation(),Dt,6);
   else if(Wait<2.32f){Charging=true;Power=FMath::Min(1.f,(Wait-.75f)*1.03f);AimAt(Where);}
   else if(Charging){
    AimAt(Where);Throw();
    if(Want==1&&VehicleFirst6)Report+=FString::Printf(TEXT("Van6 first debit %d, shots %d\n"),Budget-Ammo,Shots.Num());
   }
   GripReview=Demo&&Wait>1.23f&&Wait<1.85f;
   if(Wait>1.76f&&Wait-Dt<=1.76f)Snap(FString::Printf(TEXT("Grip%d"),Want));
   if(Wait>2.19f&&Wait-Dt<=2.19f)Snap(FString::Printf(TEXT("Ready%d"),Want));
   if(Wait>2.49f&&Wait-Dt<=2.49f)Snap(FString::Printf(TEXT("Flight%d"),Want));
   if(Want==1&&Wait>2.98f&&Wait-Dt<=2.98f)Snap("15_Van");
   if(Want==1&&Wait>3.28f&&Wait-Dt<=3.28f){
    bool Van=false;
    for(const auto& E:RemovedProps)if(E.Batch.IsValid()&&E.Batch->GetStaticMesh()==MeshFor("Kei03")&&!City[E.Section].Down)Van=true;
    Check(Van&&DirectProps>0&&(!VehicleFirst6||(Ammo==Budget-1&&Towers==0&&Launches[1]==1)),
          "Direct van contact leaves the rest of the street standing");
   }
   if(Wait>4.56f){
    if(Want==1&&VehicleFirst6){Equip(0);Next(3);}
    else Next(Phase+1);
   }
   break;}
 case 10:
  if(Wait>2.2f){
   Check(Ammo==Budget-4&&HitMask==15&&!Crushed,FString::Printf(TEXT("Four tools with contact, returns %d ammo %d mask %d"),Returns,Ammo,HitMask));
   Check(Returns>0&&Ammo==Budget-4,"Boomerang returned with no refund");
   for(int i=0;i<4;++i)Check(Launches[i]==1&&GripSamples[i]>0&&ReleaseSamples[i]==1&&GripGap[i]<.15&&ReleaseGap[i]<.15,
    FString::Printf(TEXT("Tool %d  grip frames %d  socket error %.3f cm  release error %.3f cm"),i,GripSamples[i],GripGap[i],ReleaseGap[i]));
   const bool Contact6=!Test||!NovaBody6||(Report.Contains(TEXT("Contact6 valid "))&&!Report.Contains(TEXT("Contact6 invalid ")));
   Check(Contact6&&PadCount>0&&PeakPadGap<2.1&&PeakWrist<41.&&PeakFlex<150.,
    FString::Printf(TEXT("Nova fitted glove surface proxy, max wrist %.2f elbow %.2f deg, %d stone pad samples, max ellipsoid error %.2f cm"),PeakWrist,PeakFlex,PadCount,PeakPadGap));
   Check(PublishSamples>0&&PublishGap<.05,FString::Printf(TEXT("%d published glove points, max pose lag %.4f cm"),PublishSamples,PublishGap));
   Check(FingerTravel[0]>1.&&FingerTravel[1]>1.,FString::Printf(TEXT("Finger pad travel %.2f / %.2f cm"),FingerTravel[0],FingerTravel[1]));
   if(FlightTest)Check(FlightFrames>8,FString::Printf(TEXT("Projectile camera tracked %d frames"),FlightFrames));
   Follow=false;
   if(Capture||Demo){
    Equip(1);PriorRebreaks=Rebreaks;
    FVector Best=FVector::ZeroVector;
    double Merit=0.;
    for(auto& Piece:Ruins)if(Piece.IsValid()){
     auto* Group=Cast<UInstancedStaticMeshComponent>(Piece->GetRootComponent());
     if(!Group||!Group->ComponentHasTag("PersistentLarge")||Group->ComponentHasTag("StreetWreck")||Group->ComponentHasTag("RoomProxy33"))continue;
     for(int k=0;k<Group->GetInstanceCount();++k){
      FTransform Tx;Group->GetInstanceTransform(k,Tx,true);
      const auto Bounds=Group->GetStaticMesh()->GetBounds().TransformBy(Tx);
      const FVector P=Bounds.Origin;
      const double Distance=FVector::Distance(P,GetActorLocation());
      if(P.Z<38||Distance<580||Distance>3690||P.X<GetActorLocation().X+180)continue;
      FHitResult H;
      if(!GetWorld()->LineTraceSingleByChannel(H,GetActorLocation()+FVector(0,0,67),P,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))||H.GetComponent()!=Group)continue;
      const double Value=Bounds.BoxExtent.GetMin()/Distance;
      if(Value>Merit){
       Merit=Value;Best=P;
       const FVector Lens=GetActorLocation()+FVector(0,0,67);
       ReviewEye=P+(Lens-P).GetSafeNormal()*FMath::Clamp(Bounds.BoxExtent.Size()*2.85,278.,Distance*.90);
      }
     }
    }
    Check(Merit>0.,"Visible large fragment for follow-up");
    ReviewFocus=Best;Next(28);break;
   }
   if(Demo)UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
   Enter(EScreen::Options);Snap("06_Settings");Next(11);
  }break;
 case 11:
  if(Wait>.44f){Enter(EScreen::Run);Equip(2);Next(12);}break;
 case 12:case 14:
  Look=FRotator(-52,120,0);
  if(Ammo>0&&Gate<=0){Charging=true;Power=.4f;Throw();}
  if(Screen==EScreen::Results){
   Check(!Crushed&&Ammo==0&&Shots.Num()==0,FString::Printf(TEXT("Results after misses, score %d"),Score));
   if(Phase==12){Snap("07_Results");Next(13);}
   else Next(15);
  }break;
 case 13:
  if(Wait>.62f){
   Start(Seed);
   int Hidden=0;for(auto& B:City){if(B.Down||B.Delay>=0)Hidden++;for(auto& C:B.Solid)if(!C.IsValid()||!C->IsCollisionEnabled())Hidden++;}
   Check(!Hidden&&!Towers&&Masonry.IsEmpty()&&Ruins.IsEmpty()&&Fires.IsEmpty()&&!SettledBlocks&&!SettledDetails&&Runout.IsEmpty(),"Reset restores structures, lights, collision and clears rubble");
   Check(SignFaults>0,FString::Printf(TEXT("Local sign faults triggered %d"),SignFaults));
   Check(Score==0&&Ammo==Budget&&Shots.IsEmpty()&&Bits.IsEmpty()&&PropsBroken==0,"Round reset and fragment cleanup");Equip(2);Next(14);
  }break;
 case 15:
  Start(Seed+181);Check(Ammo==Budget&&PropsBroken==0&&Shots.IsEmpty()&&Score==0,"Second reset on a fresh seed");
  Check(PeakBits<=128&&TotalShots==Budget*2,"Bounded debris and exact debit for two rounds");
  Free=true;
  {
   // Probe each detachable prop independently through the normal contact
   // handler. No direct fixture strike should start the building queue.
   TSet<FName> Tested;
   int Success=0;
   for(auto& BlockSection:City)for(auto Ref:BlockSection.Solid){
    auto* G=Cast<UInstancedStaticMeshComponent>(Ref.Get());
    if(!G||(!G->ComponentHasTag("Furniture")&&!G->ComponentHasTag("StreetProp")))continue;
    const FName Name=G->ComponentHasTag("Drink33")?FName("Drink33"):G->ComponentHasTag("Utility33")?FName("Utility33"):G->GetStaticMesh()->GetFName();
    if(Tested.Contains(Name))continue;
    Tested.Add(Name);
    FTransform T;
    if(!G->GetInstanceTransform(0,T,true))continue;
    const int Count=G->GetInstanceCount();
    FHitResult H;H.Component=G;H.Item=0;H.ImpactNormal=FVector(0,-1,0);
    H.ImpactPoint=T.TransformPosition(G->GetStaticMesh()->GetBounds().Origin);
    const bool Drinks=Name=="Drink33"||Name=="Vend09";
    const bool Valid=SurfaceOf(H)==1&&Strike(H,FVector(0,1300,0))&&G->GetInstanceCount()==Count-1&&
     PropsBroken==1&&RockHits==0&&MetalHits==1&&(!Drinks||CanBits==4)&&
     !City.ContainsByPredicate([](const auto& Part){return Part.Delay>=0||Part.Down;});
    if(Name=="Hydrant03")Check(Jets.Num()==1&&Jets[0].Jet.IsValid()&&Jets[0].Pool.IsValid()&&Jets[0].Droplets.IsValid(),"Hydrant jet, spray and runoff attached");
    if(Name=="Kei03"||Name=="Pole03")Check(Masonry.Num()==(Name=="Kei03"?11:6),FString::Printf(TEXT("%s releases %d moving assemblies"),*Name.ToString(),Masonry.Num()));
    Start(Seed);
    if(Valid&&G->GetInstanceCount()==Count&&Jets.IsEmpty())++Success;
    else Report+=FString::Printf(TEXT("Invalid prop contact %s\\n"),*Name.ToString());
   }
   Check(Success==Tested.Num()&&Success>=11,FString::Printf(TEXT("Independent street contacts %d/%d families, unbroken facades"),Success,Tested.Num()));
  }
  RebreakProof();
  Debris("Cube","Masonry",GetActorLocation()+FVector(0,0,515),{126,156,63},FRotator::ZeroRotator,{0,0,-580},true);
  Check(InDanger(),"Falling debris warning appears before contact");
  Next(16);break;
 case 16:
  if(Wait>.20f&&Wait-Dt<=.20f)ObserveMount5();
  if(Wait>.66f&&Wait-Dt<=.66f)Snap("21_Impact");
  if(Wait>1.52f&&Wait-Dt<=1.52f)Snap("22_Pinned");
  if(Wait>2.32f){
   Check(ImpactDrop>30&&ImpactMotion>32&&ImpactContacts>=2&&ImpactFloorError<4&&ImpactVisible>0,
    FString::Printf(TEXT("Body settled: hip drop %.1f, travel %.1f, support %d, floor error %.2f, clear lines %d"),ImpactDrop,ImpactMotion,ImpactContacts,ImpactFloorError,ImpactVisible));
   Check(Crushed&&Screen==EScreen::Results&&CrushContacts==1&&PresentedBody()->IsVisible(),"Falling slab ends free roam on physical contact");
   Snap("16_Crush");Next(20);
  }break;
 case 20:
  if(Wait>.44f){
   Start(Seed);Check(!Crushed&&PresentedBody()->IsVisible()&&Screen==EScreen::Run&&GetCharacterMovement()->MovementMode!=MOVE_None,"Retry restores movement and Nova");
   Debris("Cube","Masonry",GetActorLocation()+FVector(161,0,515),{76,129,48},FRotator(0,40,0),{0,0,-580},true);
   Next(21);
  }break;
 case 21:
  if(Wait>1.2f){
   Report+=FString::Printf(TEXT("Seeded tumbling offset, contacts %d, runner %s, point %s\n"),CrushContacts,*GetActorLocation().ToString(),*CrushPoint.ToString());
   Check(CrushContacts<=1&&Crushed==(CrushContacts==1),"Tumbling block contact state is consistent");
   // Separate a deterministic vertical miss from secondary lateral travel.
   Start(Seed);
   Debris("Cube","Masonry",GetActorLocation()+FVector(161,0,515),{76,129,48},FRotator(0,40,0),{0,0,-580},true);
   CastChecked<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent())->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
   Next(39);
  }break;
 case 39:
  if(Wait>1.2f){
   Check(!Crushed&&CrushContacts==0,"Offset slab misses a nearby runner");
   Start(Seed);
   Debris("Cube","Masonry",GetActorLocation()+FVector(0,0,515),{126,156,63},FRotator::ZeroRotator,{0,0,-580},true);
   HandOff(Masonry.Last().Model.Get(),true);Masonry.Pop();
   Next(22);
  }break;
 case 22:
  if(Wait>1.12f){
   Check(Crushed&&Screen==EScreen::Results&&CrushContacts==1&&RunoutContacts==1,"Runout sweeps still report exactly one lethal contact");
   Start(Seed);
   Debris("Shard0","Cast32",GetActorLocation()+FVector(0,17,360),{149,121,37},FRotator(0,0,0),{0,0,-490},true);
   HandOff(Masonry.Last().Model.Get(),true);Masonry.Pop();
   Runout.Last().Spin=FVector::ZeroVector;
   Next(30);
  }break;
 case 30:
  if(Wait>.12f&&Wait-Dt<=.12f)ObserveMount5();
  if(Wait>1.53f&&Wait-Dt<=1.53f)Snap("23_Edge");
  if(Wait>1.8f){
   Check(Crushed&&PresentedBody()->IsVisible()&&CrushContacts==1&&ImpactDrop>28.,
    FString::Printf(TEXT("Reinforced section fall: drop %.1f, support %d, floor error %.2f, visible %d, strut constraints %d"),ImpactDrop,ImpactContacts,ImpactFloorError,ImpactVisible,ImpactRodContacts));
   Start(Seed);Equip(1);Next(17);
  }break;
 case 17:
  AimAt({-1420,-880,742});Charging=true;Power=1;
  if(Wait>.85f){Throw();Next(18);}
  break;
 case 18:
  // R10: a tower leans for 1.6 s before it lets go.
  if(Wait>3.4f){
   Check(Towers>0&&Ammo==Budget&&!Crushed,"Direct facade hit in free roam without debit");
   if(!Test){Next(90);break;}
   Start(Seed);SafetyProbe=true;
   for(int j=0;j<City.Num();j++)QueueSection(j,0);
   Next(19);
  }break;
 case 19:{
  int Down=0,Flying=0;
  for(const auto& B:City)if(B.Down)++Down;
  for(const auto& F:Masonry)if(F.Large&&F.Model.IsValid())++Flying;
  for(const auto& F:Runout)if(F.Large&&F.Model.IsValid())++Flying;
  if(Flying+RetainedLarge!=DetachedLarge-SpentLarge){
   Check(false,"Structural piece lost during handoff");Next(90);break;
  }
  // R9: a piece that hangs free falls a second time, so all 71 sections at once need longer
  // than the 15 s of R8 (24 to 31 s measured). What is checked did not change: nothing lost,
  // everything at rest. -ZeroSettle9=S traces the settling and sets another limit.
  static float Limit9=60.f;
  static const bool Trace9=FParse::Value(FCommandLine::Get(),TEXT("ZeroSettle9="),Limit9);
  if(Trace9&&FMath::FloorToInt(Wait)!=FMath::FloorToInt(Wait-Dt)){
   int32 Free9=0;
   const FString Now9=Hanging9(Free9);
   UE_LOG(LogTemp,Display,TEXT("Settle9 %.1f down %d/%d %s"),Wait,Down,City.Num(),*Now9);
   if(Wait>19.f)for(const auto& F:Masonry)if(auto* A9=F.Model.Get())if(auto* C9=Cast<UStaticMeshComponent>(A9->GetRootComponent()))
    UE_LOG(LogTemp,Display,TEXT("Live9 %.0f %s at %s half %s age %.1f still %.2f speed %.0f spin %.2f large %d again %d"),Wait,*GetNameSafe(C9->GetStaticMesh()),
     *C9->Bounds.Origin.ToCompactString(),*C9->Bounds.BoxExtent.ToCompactString(),F.Age,F.Still,C9->GetPhysicsLinearVelocity().Size(),C9->GetPhysicsAngularVelocityInRadians().Size(),int(F.Large),int(F.Struck));
  }
  // R13: and one whole round of the watch over resting debris after that.
  static int32 Round13=-1;
  const bool Still13=Down==City.Num()&&Masonry.IsEmpty()&&Runout.IsEmpty();
  if(Round13<0&&Still13)Round13=Rounds13();
  if(Wait>Limit9||(Wait>15.f&&Still13&&Rounds13()>=Round13+2)){
   Check(Down==City.Num()&&Towers==TowerCount&&PeakFalls<=Rigid13::Falls(*this),FString::Printf(TEXT("Full district stress %d/%d sections %d/%d buildings, %d peak structural bodies"),Down,City.Num(),Towers,TowerCount,PeakFalls));
   int SolidCount=0,DecorCount=0,WreckCount=0,LargeCount=0;
   for(const auto& Piece:Ruins)if(Piece.IsValid()){
    auto* Batch=Cast<UInstancedStaticMeshComponent>(Piece->GetRootComponent());
    if(!Batch||!Batch->ComponentHasTag(TEXT("Rubble")))continue;
    if(Batch->ComponentHasTag(TEXT("StreetWreck")))WreckCount+=Batch->GetInstanceCount();
    if(Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)DecorCount+=Batch->GetInstanceCount();
    else if(Batch->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&Batch->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block&&!Batch->IsSimulatingPhysics()){
     SolidCount+=Batch->GetInstanceCount();
     if(Batch->ComponentHasTag(TEXT("PersistentLarge"))&&(Batch->IsVisible()||Batch->ComponentHasTag("RoomProxy33")))LargeCount+=Batch->GetInstanceCount();
    }
   }
   int32 Loose9=0;
  Report+=Hanging9(Loose9)+TEXT("\n");
  {int32 Bars11=0;const FString Now11=Rods11(Bars11);Report+=Now11+TEXT("\n");Check(Bars11==0,FString::Printf(TEXT("No bar hangs where a front stood, %d found"),Bars11));}
  {int32 Loose11=0;for(const auto& L:Life37->Lines)for(int32 Side:{0,1})if(!City.IsValidIndex(L.Anchor[Side])||L.Fall[Side]<0.)++Loose11;
   Check(Loose11==0,FString::Printf(TEXT("Every line held on two walls and came down with them, %d ends did not"),Loose11));}
  Check(SolidCount==SettledBlocks&&SolidCount>TowerCount&&DecorCount==SettledDetails&&Runout.IsEmpty()&&Masonry.IsEmpty(),FString::Printf(TEXT("Resting debris %d blocking / %d detail / %d in transit"),SolidCount,DecorCount,Flying));
   Check(Handoffs37>0&&FMath::IsFinite(HandoffLossJ37)&&FMath::IsFinite(TransferGap37),
    FString::Printf(TEXT("37 stress live-clamps %d transfers %d clamps %d rebounds %d handoff-loss-J %.5f transfer-dv-cmps %.4f peak-step-s %.4f debt-s %.5f overflow-s %.5f"),LiveClamps37,Handoffs37,SafetyClamps37,Rebounds37,HandoffLossJ37,TransferGap37,PeakStep37,Debt37,Lost37));
   Check(DetachedLarge==RetainedLarge&&LargeCount==DetachedLarge&&LargeHandoffs>0&&LargeCount>100,FString::Printf(TEXT("Large pieces retained %d/%d after %d handoffs, %.2fs"),LargeCount,DetachedLarge,LargeHandoffs,Wait));
   Check(FurnitureReleased==8*Towers&&FurnitureKept==FurnitureReleased&&FurnitureKept+AdditionalAssemblies35==FurniturePoses.Num()&&FixtureDetails==StoredFittings.Num()&&FixtureDetails>FurnitureKept*4,
    FString::Printf(TEXT("Furnishings retained %d/%d with %d attached details"),FurnitureKept,FurnitureReleased,FixtureDetails));
   Check(WreckCount==StreetTotal,FString::Printf(TEXT("Market and street wrecks retained %d/%d"),WreckCount,StreetTotal));
   bool RemovedAssembly=false;
   for(int k=0;k<Ruins.Num()&&!RemovedAssembly;++k){
    auto* G=Ruins[k].IsValid()?Cast<UInstancedStaticMeshComponent>(Ruins[k]->GetRootComponent()):nullptr;
    if(!G||!G->ComponentHasTag("RoomProxy33")||!G->ComponentHasTag("OfficeDesk33"))continue;
    FTransform T;
    if(!G->GetInstanceTransform(0,T,true))continue;
    const int Before=FurnitureKept,Trim=FixtureDetails,PriorScore=Score;
    FHitResult H;H.Component=G;H.Item=0;H.ImpactNormal=FVector::UpVector;H.ImpactPoint=T.GetLocation();
    RemovedAssembly=Strike(H,FVector(0,0,-1250))&&FurnitureKept==Before-1&&FixtureDetails<Trim&&
     FixtureDetails==StoredFittings.Num()&&Score==PriorScore&&WoodHits>0;
    break;
   }
   Check(RemovedAssembly,"Desk breaks again with its fittings and wood response");
   Start(Seed);
   int Restored=0;
   for(auto& B:City)for(const auto& Ref:B.Solid)
    if(auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());C&&C->IsCollisionEnabled()&&(C->ComponentHasTag(TEXT("StreetProp"))||C->ComponentHasTag(TEXT("Furniture"))))Restored+=C->GetInstanceCount();
   Check(Restored==StreetTotal&&!Towers&&!Masonry.Num()&&!Fires.Num()&&!Ruins.Num()&&!SettledBlocks&&!SettledDetails&&Runout.IsEmpty()&&DustFronts.IsEmpty()&&!SafetyProbe,"Full destruction reset restores all props and all sections");
   Next(90);
  }break;}
 case 28:
  if(Wait<.75f)Look=FMath::RInterpTo(Look,(ReviewFocus-GetActorLocation()).Rotation(),Dt,5.f);
  else{
   AimAt(ReviewFocus);Charging=true;Power=FMath::Min(1.f,(Wait-.75f)/1.15f);
   if(Wait>2.05f){Throw();ReviewImpact=true;Next(29);}
  }
  break;
 case 29:
  if(Wait>.05f&&Wait-Dt<=.05f)Snap("24_Before");
  if(Wait>.96f&&Wait-Dt<=.96f)Snap("25_After");
  if(Wait>2.3f){
   ReviewImpact=false;
   Report+=FString::Printf(TEXT("Gameplay followup before %d after %d children %d\n"),PriorRebreaks,Rebreaks,SplitChildren);
   Check(Rebreaks>PriorRebreaks,"Follow-up throw hits rubble in the street");
   if(Demo){
    UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
    Enter(EScreen::Options);Snap("06_Settings");Next(11);
   }else Next(23);
  }
  break;
 case 23:
  if(Wait<.84f)Look=FMath::RInterpTo(Look,FRotator(29,-112,0),Dt,4.f);
  else{
   AimAt({-4230,-880,891});Charging=true;Power=FMath::Min(1.f,(Wait-.84f)/1.19f);
   if(Wait>2.2f){Throw();Next(24);}
  }
  break;
 case 24:
  if(Wait>6.45f){
   Report+=FString::Printf(TEXT("Near facade outcome: %d direct heavy contacts, crushed %d\n"),CrushContacts,int(Crushed));
   Check(Towers>=2&&Ammo==Budget-6,"Close range facade collapse");
   Report+=FString::Printf(TEXT("Fall time %.2f drop %.1f limbs %.1f visible %d contacts %d struts %d\n"),ImpactAge,ImpactDrop,ImpactMotion,ImpactVisible,ImpactContacts,ImpactRodContacts);
   UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),Folder);
   Next(90);
  }
  break;
 case 90:
  if(Capture){
   UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
   Check(Frame==FilmFrames,"Every movie frame written");
   Check(TurnSamples>=958&&MissedBoots==0,FString::Printf(TEXT("Both feet in frame on %d of %d turn samples"),TurnSamples-MissedBoots,TurnSamples));
  }
  Check(RealContacts>0&&Repeat42==0&&Failures42==0&&Playback[int(EBreakCue::Bedrock)]>0&&Playback[int(EBreakCue::Slab)]>0,
        FString::Printf(TEXT("Structural audio: %d physical impacts, peak %d voices, %d collapses, %d slab starts"),
        RealContacts,PeakSounds,Playback[int(EBreakCue::Bedrock)],Playback[int(EBreakCue::Slab)]));
  Report+=FString::Printf(TEXT("Checks %d   failures %d   shots %d   hit mask %d   peak fragments %d   max chain %d   frames captured %d\n"),Checks,Failures,TotalShots,HitMask,PeakBits,MaxCombo,Frame);
  Save();Next(91);break;
 case 91:if(Wait>.38f)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);break;
 }
}


void AZeroRunner::InputProof()
{
 auto Key=[&](FKey K,bool Down=true){
  PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 auto Move=[&](FKey K,float Delta){
  PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Delta,.033f,1,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,FString What){
  Checks++;if(!OK)Failures++;
  Report+=(OK?FString("PASS "):FString("FAIL "))+What+"\n";
 };
 // With AXIOM installed the sign reads ECHO, DUEL, SOLO, MAP, HELP, SETTINGS, EXIT.
 const int32 Solo8=StopRow(StopSolo),Settings11=StopRow(StopSettings);
 switch(++Frame){
 case 5:Check(Opening36(),"Opening playing");Key(EKeys::SpaceBar);break;
 case 8:Key(EKeys::SpaceBar,false);Check(!Opening36()&&Screen==EScreen::Title,"Skip does not trigger play");break;
 case 10:Check(Screen==EScreen::Title&&Row==0&&Rows()==5+Solo8&&HasNovaMesh()&&PresentedBody()->IsVisible()&&!GetMesh()->GetSkinnedAsset(),"Nova and Play at startup");Key(EKeys::Tab);break;
 case 12:Key(EKeys::Tab,false);Check(Screen==EScreen::Title&&Row==0&&HasNovaMesh()&&!Wheel,"Title Tab leaves Nova and focus unchanged");Key(EKeys::Down);break;
 case 14:Key(EKeys::Down,false);Check(Row==1&&Screen==EScreen::Title,"Down moves focus once");Row=Settings11;Key(EKeys::Right);break;
 case 15:Key(EKeys::Right,false);Check(Row==Settings11+1&&Screen==EScreen::Title&&HasNovaMesh(),"Title Right walks along the sign");Row=Settings11;Key(EKeys::Enter);break;
 case 16:Key(EKeys::Enter,false);Check(Screen==EScreen::Options&&Parent==EScreen::Title&&HasNovaMesh(),"Enter opens settings from title");Key(EKeys::Escape);break;
 case 18:Key(EKeys::Escape,false);Check(Screen==EScreen::Title&&Row==Settings11&&HasNovaMesh(),"Settings returns to its stop on the sign");break;
 case 19:Stamp=MusicNow10;Key(EKeys::M);break;
 case 20:Row=Solo8;Key(EKeys::Enter);Key(EKeys::M,false);Check(Screen==EScreen::Title&&MusicNow10==(int32(Stamp)+1)%8,"M plays the next track in the menu");break;
 case 22:Key(EKeys::Enter,false);Check(Screen==EScreen::Run&&!Free&&!Versus8&&HasNovaMesh(),"Enter starts scored play with Nova");Key(EKeys::W);Key(EKeys::LeftShift);break;
 case 40:Key(EKeys::W,false);Key(EKeys::LeftShift,false);Check(FVector::Dist2D(GetActorLocation(),Home)>115,"W and shift move runner");Key(EKeys::Two);break;
 case 44:Key(EKeys::Two,false);Check(Tool==1,"2 selects arc bow");Key(EKeys::Three);break;
 case 48:Key(EKeys::Three,false);Check(Tool==2,"3 selects slingshot");Key(EKeys::Four);break;
 case 52:Key(EKeys::Four,false);Check(Tool==3,"4 selects boomerang");Key(EKeys::One);break;
 case 56:Key(EKeys::One,false);Check(Tool==0,"1 selects stone");Key(EKeys::Tab);break;
 case 60:Check(Wheel,"Tab opens wheel");Move(EKeys::MouseX,120);Move(EKeys::MouseY,120);break;
 case 65:FScreenshotRequest::RequestScreenshot(Folder/"Wheel.png",false,false);Key(EKeys::Tab,false);break;
 case 69:Check(!Wheel&&Tool!=0,FString::Printf(TEXT("Mouse selects quadrant on release %d"),Tool));Move(EKeys::MouseX,150);break;
 case 73:Check(FMath::Abs(Look.Yaw)>1,"Mouse rotates camera");Key(EKeys::LeftMouseButton);break;
 case 85:Check(Charging&&Power>.17f&&Power<1,FString::Printf(TEXT("LMB charges %.3f"),Power));Key(EKeys::RightMouseButton);break;
 case 88:Key(EKeys::RightMouseButton,false);Key(EKeys::LeftMouseButton,false);break;
 case 91:Check(!Charging&&Ammo==Budget,"RMB cancels without debit");Key(EKeys::LeftMouseButton);break;
 case 104:Key(EKeys::LeftMouseButton,false);break;
 case 108:Check(Ammo==Budget-1,"LMB release debits once");Key(EKeys::Escape);break;
 case 111:Check(Screen==EScreen::Pause,"Escape pauses");Key(EKeys::Escape,false);FScreenshotRequest::RequestScreenshot(Folder/"Pause.png",false,false);break;
 case 114:Key(EKeys::Escape);break;
 case 117:Key(EKeys::Escape,false);Check(Screen==EScreen::Run,"Escape resumes");Key(EKeys::R);break;
 case 121:Key(EKeys::R,false);Check(Ammo==Budget&&Shots.IsEmpty()&&Score==0,"R restores current seed");Stamp=Seed;Key(EKeys::N);break;
 case 125:Key(EKeys::N,false);Check(Seed!=int(Stamp)&&Ammo==Budget,"N changes seed");break;
 case 130:Key(EKeys::Escape);break;
 case 133:Key(EKeys::Escape,false);Key(EKeys::Down);break;
 case 136:Key(EKeys::Down,false);break;
 case 139:Key(EKeys::Down);break;
 case 142:Key(EKeys::Down,false);break;
 case 145:Key(EKeys::Down);break;
 case 148:Key(EKeys::Down,false);Key(EKeys::Enter);break;
 case 151:Key(EKeys::Enter,false);Check(Screen==EScreen::Options,"Pause settings opened");Key(EKeys::Down);break;
 case 154:Key(EKeys::Down,false);Stamp=Budget;Key(EKeys::Left);break;
 case 157:Key(EKeys::Left,false);Check(Budget!=(int)Stamp,"Decrease attempts");Key(EKeys::Right);break;
 case 160:Key(EKeys::Right,false);Check(Budget==(int)Stamp,"Restore attempts");Key(EKeys::Down);break;
 case 163:Key(EKeys::Down,false);Stamp=Vol[0];Key(EKeys::Left);break;
 case 166:Key(EKeys::Left,false);Check(Vol[0]==FMath::Max(0,int(Stamp)-10),"Independent master decrease");Key(EKeys::Right);break;
 case 169:Key(EKeys::Right,false);Check(Vol[0]==int(Stamp),"Master restore");FScreenshotRequest::RequestScreenshot(Folder/"Settings.png",false,false);break;
 case 173:Key(EKeys::Escape);break;
 case 175:Key(EKeys::Escape,false);Key(EKeys::Up);break;
 case 177:Key(EKeys::Up,false);Key(EKeys::Enter);break;
 case 179:Key(EKeys::Enter,false);Check(Screen==EScreen::Title,"Pause returns to title");Key(EKeys::F);break;
 case 181:Key(EKeys::F,false);Check(Screen==EScreen::Run&&Free&&HasNovaMesh(),"F enters free roam with Nova");Key(EKeys::C);break;
 case 184:Key(EKeys::C,false);Check(Follow,"C enables flight camera");Key(EKeys::LeftAlt);break;
 case 187:Move(EKeys::MouseX,185);break;
 case 190:Check(Inspect&&FMath::Abs(Turn)>1,"Alt orbits character");Key(EKeys::LeftAlt,false);Key(EKeys::H);break;
 case 193:Key(EKeys::H,false);Check(!Inspect&&Clean,"HUD toggles independently");Key(EKeys::SpaceBar);break;
 case 199:Key(EKeys::SpaceBar,false);Check(GetCharacterMovement()->IsFalling()&&GetVelocity().Z>0,"Space lifts runner off pavement");break;
 case 239:Check(GetCharacterMovement()->IsMovingOnGround(),"Runner lands after jump");break;
 // Controls consumes an injected press on the next tick, before InputProof.
 // Check the request then. Nova's 76 ms hand raise needs three completed
 // 30 Hz Pose ticks before we can check the active lens at 244 and 280.
 case 240:Key(EKeys::V);break;
 case 241:Check(FirstPerson&&Free&&FirstFov==95,"V requests eye view on the next input tick");break;
 case 244:Key(EKeys::V,false);Check(InFirst()&&FirstFov==95&&Free,"V enters first-person free roam");Key(EKeys::Escape);break;
 case 247:Key(EKeys::Escape,false);Check(Screen==EScreen::Pause&&InFirst(),"Pause in eye view");Enter(EScreen::Options);Row=8;Key(EKeys::Right);break;
 case 250:Key(EKeys::Right,false);Check(FirstFov==100,"Independent FOV adjusts");Row=9;Key(EKeys::Right);break;
 case 253:Key(EKeys::Right,false);Check(PerspectiveKey()==EKeys::B,"View key remaps to B");Enter(EScreen::Run);Key(EKeys::V);break;
 case 256:Key(EKeys::V,false);Check(InFirst(),"Former key inactive");Key(EKeys::B);break;
 case 259:Key(EKeys::B,false);Check(!InFirst()&&!FirstPerson,"B restores third person");Free=false;Start(2099);Key(EKeys::Two);break;
 case 262:Key(EKeys::Two,false);Key(EKeys::LeftMouseButton);break;
 case 276:Stamp=Power;Key(EKeys::B);break;
 case 277:Check(FirstPerson&&!Free&&Charging&&Tool==1&&Stamp>0&&Power>=Stamp,"B requests eye view without interrupting the live charge");break;
 case 280:{
  Key(EKeys::B,false);
  Check(InFirst()&&Charging&&Tool==1&&Power>=Stamp&&Ammo==Budget&&Shots.IsEmpty()&&Seed==2099&&Score==0,"Scored view switch retains charge and game state");
  FMinimalViewInfo View;CalcCamera(0,View);
  Check(View.bUseFirstPersonParameters&&View.FOV>=87.9f&&View.FOV<=100.f&&View.PerspectiveNearClipPlane>0,"Eye view camera and FOV active");
  FScreenshotRequest::RequestScreenshot(Folder/"First.png",false,false);Key(EKeys::LeftMouseButton,false);break;
 }
 case 287:Check(Ammo==Budget-1,"One release after switching");Key(EKeys::R);break;
 case 290:Key(EKeys::R,false);Check(InFirst()&&Ammo==Budget&&Shots.IsEmpty()&&HasNovaMesh(),"Reset preserves first person and Nova");break;
 // R11: the help from the pause, the map and the help from the sign, and a match of ECHO.
 case 293:Key(EKeys::Escape);break;
 case 296:Key(EKeys::Escape,false);Check(Screen==EScreen::Pause&&Rows()==6,"Pause has six rows");Row=4;Key(EKeys::Enter);break;
 case 299:Key(EKeys::Enter,false);Check(Screen==EScreen::Help&&Parent==EScreen::Pause&&Halted11()&&Row==0,"HELP opens from the pause and the street stands still");Stamp=Pages11->Russian;Key(EKeys::L);break;
 case 302:Key(EKeys::L,false);Check(Pages11->Russian!=(Stamp>.5f),"L changes the language");Key(EKeys::L);break;
 case 305:Key(EKeys::L,false);Check(Pages11->Russian==(Stamp>.5f),"L changes it back");Key(EKeys::D);break;
 case 308:Key(EKeys::D,false);Check(Row==1,"D turns the page once");Key(EKeys::A);break;
 case 311:Key(EKeys::A,false);Check(Row==0,"A turns it back");Key(EKeys::Escape);break;
 case 314:Key(EKeys::Escape,false);Check(Screen==EScreen::Pause,"Escape leaves the help for the pause");Row=5;Key(EKeys::Enter);break;
 case 317:Key(EKeys::Enter,false);Check(Screen==EScreen::Title&&HasNovaMesh(),"MAIN MENU is the last row");Row=StopRow(StopMap);Key(EKeys::Enter);break;
 case 320:Key(EKeys::Enter,false);Check(Screen==EScreen::Map&&Rows()==TowerCount&&HasNovaMesh(),"MAP shows every building");Key(EKeys::S);break;
 case 323:Key(EKeys::S,false);Check(Row==1,"S moves to the next building");Key(EKeys::Escape);break;
 case 326:Key(EKeys::Escape,false);Check(Screen==EScreen::Title&&Row==StopRow(StopMap),"The map returns to its stop");Row=StopRow(StopHelp);Key(EKeys::Enter);break;
 case 329:Key(EKeys::Enter,false);Check(Screen==EScreen::Help&&Parent==EScreen::Title,"HELP opens from the sign");Key(EKeys::Escape);break;
 case 332:Key(EKeys::Escape,false);Check(Screen==EScreen::Title&&Row==StopRow(StopHelp),"The help returns to its stop");Row=0;if(Rival8)Key(EKeys::Enter);break;
 case 335:Key(EKeys::Enter,false);if(Rival8)Check(Screen==EScreen::Run&&Versus8&&Echo11->On&&Echo11->Turn==0,"ECHO starts from the first stop");Enter(EScreen::Pause);Row=5;Key(EKeys::Enter);break;
 case 338:Key(EKeys::Enter,false);Check(Screen==EScreen::Title&&!Versus8,"Back on the sign");if(Rival8){Row=1;Key(EKeys::Enter);}break;
 case 341:Key(EKeys::Enter,false);if(Rival8)Check(Screen==EScreen::Run&&Versus8&&!Echo11->On,"DUEL starts from the second stop without ECHO");break;
 case 344:
  Report+=FString::Printf(TEXT("%d checks, %d failures\n"),Checks,Failures);
  Report+=FString::Printf(TEXT("37 snapshot transfers %d clamps %d rebounds %d handoff-loss-J %.5f transfer-dv-cmps %.4f peak-step-s %.4f debt-s %.5f overflow-s %.5f prop-spray-probes %d\n"),Handoffs37,SafetyClamps37,Rebounds37,HandoffLossJ37,TransferGap37,PeakStep37,Debt37,Lost37,SplashHits37);
  FFileHelper::SaveStringToFile(FString("frame,world_s,first,cue,x,y,z,wind,gain,pitchBase,started\n")+Events37,*(Folder/"events37.csv"));
  FFileHelper::SaveStringToFile(Report,*(Folder/"checks.txt"));
  FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);break;
 }
}
#endif
