#include "Zero.h"
#include "Body12.h"
#include "Edge13.h"
#include "BlackBox13.h"
#include "Recall13.h"
#include "Paint11.h"
#include "Pages11.h"
#include "Echo11.h"
#include "Pall11.h"
#include "Replay10.h"
#include "Topple10.h"
#include "Duel8.h"
#include "RunnerBridge5.h"
#include "CmcSource5.h"
#include "Look5.h"
#include "Misc/PackageName.h"
#include "ZeroDisplay.h"
#include "NovaPlay.h"
#if UE_BUILD_DEVELOPMENT
#include "AnimationRuntime.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Components/RectLightComponent.h"
#include "Engine/SkeletalMesh.h"
#endif
#include "RainHUD.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Sound/SoundSubmix.h"
#include "City37.h"
#include "Perspective36.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "Animation/AnimInstance.h"

AZeroMode::AZeroMode(){ DefaultPawnClass=AZeroRunner::StaticClass(); HUDClass=AZeroHud::StaticClass(); }
AZeroRunner::AZeroRunner()
{
 PrimaryActorTick.bCanEverTick=true;
 bUseControllerRotationYaw=false;
 GetCapsuleComponent()->InitCapsuleSize(36,94);
 // CharacterMovement sweeps the capsule. Let CheckHeavyContact read the
 // falling hull's path before any deflection or automatic walking push.
 GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 GetCharacterMovement()->bEnablePhysicsInteraction=false;
 GetCharacterMovement()->MaxAcceleration=3400;
 GetCharacterMovement()->BrakingDecelerationWalking=2200;
 GetCharacterMovement()->JumpZVelocity=495.f;
 GetCharacterMovement()->MaxStepHeight=44.f;
 GetCharacterMovement()->AirControl=.34f;
 GetCharacterMovement()->bOrientRotationToMovement=false;
 // The inherited ACharacter mesh stays empty. NativeBody owns animation.
 GetMesh()->SetComponentTickEnabled(false);
 BodyPose=CreateDefaultSubobject<UPoseableMeshComponent>("BodyPose");
 BodyPose->SetupAttachment(GetRootComponent());
 BodyPose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 BodyPose->SetCanEverAffectNavigation(false);
 BodyPose->SetBoundsScale(1.42f);
}

AActor* AZeroRunner::Part(FString Shape,FString Finish,FVector P,FVector Size,FRotator R,bool Solid)
{
 auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(P,R);
 auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionProfileName(Solid?"BlockAllDynamic":"NoCollision");
 C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
 Paint(C,Shape,Finish);
 C->SetWorldScale3D(Size/(2*MeshFor(Shape)->GetBounds().BoxExtent).ComponentMax(FVector(1)));
 return A;
}
void AZeroRunner::SetupRunner()
{
 if(!BindNova()||!SetupNativeComparison()){
  UE_LOG(LogTemp,Error,TEXT("Cannot initialize Nova. Check the cooked mesh, material and requested retargeter."));
  FPlatformMisc::RequestExitWithStatus(false,1);
  return;
 }
 auto Add=[&](FString K,FVector Ext){Wear.Add(Part(K,K=="Rock03"?"Stone09":"Kit",Home,Ext));};
 Add("Mantle03",{40,33,42}); Add("Coat03",{35,49,65}); Add("Pack03",{25,39,52});
 Add("Rock03",{10.8,9.7,9.3});Add("Arc09",{31,8,114});Add("Fork09",{7,32,35});Add("Orbit03",{24,66,6});
 for(int j=0;j<2;j++){
  Add("Sleeve03",{18.8,19,39});Add("Cuff03",{16,16.5,34});Add("Cargo03",{24,24.5,53});
  Add("Shin03",{19,18,52});Add("Boot03",{32,16,29});
 }
 // Exterior pockets, straps and ankle hardware sit on the outboard leg or arm.
 for(int32 Index=12;Index<=16;Index++)if(auto* Left=Wear[Index].Get())
  Left->SetActorScale3D(Left->GetActorScale3D()*FVector(1,-1,1));
 Add("Comet09",{87,9,9});Add("Pulse09",{11,11,11});
 Add("Pack03",{12.5,15.5,18.});
 for(int I=0;I<4;++I)HoldScale43[I]=Wear[3+I]->GetActorScale3D();
 if(!AttachItems44()){
  UE_LOG(LogTemp,Error,TEXT("Nova cannot bind item sockets"));
  FPlatformMisc::RequestExitWithStatus(false,1);
  return;
 }
 if(!UNovaPlay::AttachPouch(*this)){
  UE_LOG(LogTemp,Error,TEXT("Nova missing Pouch_R socket"));
 }else{
  // The pair of folded belt tabs travels with the pouch actor. The parent
  // mesh has a nonuniform scale. Author offsets in cm before inheriting it.
  auto* Pack=Wear[19].Get();
  auto* Root=Pack->GetRootComponent();
  const FVector ParentScale=Pack->GetActorScale3D();
  auto Tab=[&](const FVector& Centre,const FVector& Size,FString Finish){
   auto* Strip=NewObject<UStaticMeshComponent>(Pack);
   Strip->SetMobility(EComponentMobility::Movable);
   Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Strip->SetGenerateOverlapEvents(false);
   Strip->SetCanEverAffectNavigation(false);
   Paint(Strip,"Cube",Finish);
   Strip->SetupAttachment(Root);
   Strip->SetRelativeLocation(Centre/ParentScale);
   Strip->SetRelativeScale3D(Size/(100.*ParentScale));
   Strip->RegisterComponent();
  };
  for(double Y:{-4.,4.}){
   Tab({9.,Y,5.4},{14.,3.1,3.8},"Carry43_Harness");
   Tab({6.4,Y,5.4},{1.6,3.6,4.2},"Carry43_Slate");
  }
 }
 for(auto& Piece:Wear)if(Piece.IsValid())Piece->SetActorHiddenInGame(true);
 for(auto& Glow:GlowStrips){
  // Thin braided cord takes the incident light. Emissive signage here
  // used to turn both the band and string into flares across the sight.
  Glow=Part("Cylinder","Hem",Home,{.43,.43,1.});
  Glow->SetActorHiddenInGame(true);
 }
 auto* L=NewObject<UPointLightComponent>(this);L->SetupAttachment(GetRootComponent());
 L->SetRelativeLocation({-126,65,134});L->SetLightColor({.86f,.91f,1.f});
 L->SetIntensity(1090);L->SetCastShadows(false);L->SetAttenuationRadius(261);L->SetVolumetricScatteringIntensity(0);
 L->RegisterComponent();Fill=L;
 auto* Edge=NewObject<UPointLightComponent>(this);
 Edge->SetupAttachment(GetRootComponent());
 Edge->SetLightColor({.21f,.73f,1.f});
 Edge->SetSourceRadius(24);
 Edge->SetCastShadows(false);
 Edge->SetSpecularScale(.73f);
 Edge->SetAttenuationRadius(207.f);
 Edge->SetVolumetricScatteringIntensity(0);
 Edge->SetIntensity(3750.f);
 Edge->SetVisibility(false);
 Edge->RegisterComponent();Rim=Edge;
 for(auto K:{"Shard0","Shard1","Shard2","Rift0","Rift1","Rift2"})MeshFor(K);
 for(auto K:{"KeiBody35","KeiRoof35","KeiNose35","KeiDoorA35","KeiDoorB35","KeiTyreA035","KeiTyreA135",
             "KeiTyreA235","KeiTyreB035","KeiTyreB135","KeiTyreB235"})MeshFor(K);
 Mat("Masonry");Mat("Pane");Mat("Flame37");Mat("EmberBed34");Mat("Jet37");Mat("Runoff37");Mat("Spray37");Mat("Cinders35");
}

namespace FinaleContact5 { void AfterSolver(AZeroRunner&,float); }

void AZeroRunner::BeginPlay()
{
 Super::BeginPlay();
 Motion5=GetClass()!=AZeroRunner::StaticClass()&&URunnerBridge5::Available();
 URunnerBridge5::Configure(*this);
 PC=UGameplayStatics::GetPlayerController(this,0);
 Native=FParse::Param(FCommandLine::Get(),TEXT("ZeroUHD"));
 if(!EnterTitlePerf42()||!BeginScaleProbe7())return;
#if !UE_BUILD_SHIPPING
 FlightTest=FParse::Param(FCommandLine::Get(),TEXT("ZeroFlight"));
 Portrait=FParse::Param(FCommandLine::Get(),TEXT("ZeroPortrait"));
 KeyTest=FParse::Param(FCommandLine::Get(),TEXT("ZeroKeys"));
 Demo=FParse::Param(FCommandLine::Get(),TEXT("ZeroDemo"));
 Test=FParse::Param(FCommandLine::Get(),TEXT("ZeroTest"));
 Capture=FParse::Param(FCommandLine::Get(),TEXT("ZeroMovie"));
 FParse::Value(FCommandLine::Get(),TEXT("ZeroDir="),Folder);
 if(Folder.IsEmpty())Folder=FPaths::ProjectSavedDir()/TEXT("Proof");
 if(Test||Capture||Demo||KeyTest)IFileManager::Get().MakeDirectory(*Folder,true);
#endif
 ReadTrack10();
 if(Capture)FParse::Value(FCommandLine::Get(),TEXT("ZeroWO2="),Reel42);
 GConfig->GetInt(TEXT("Zero"),TEXT("RainfallQuality"),Quality,GGameUserSettingsIni);
 GConfig->GetInt(TEXT("Zero"),TEXT("Attempts"),Budget,GGameUserSettingsIni);
 GConfig->GetInt(TEXT("Zero"),TEXT("FirstFov"),FirstFov,GGameUserSettingsIni);
 GConfig->GetInt(TEXT("Zero"),TEXT("ReticleSize"),ReticleSize,GGameUserSettingsIni);
 GConfig->GetInt(TEXT("Zero"),TEXT("ReticleOpacity"),ReticleOpacity,GGameUserSettingsIni);
 ReticleSize=FMath::Clamp(ReticleSize,RainSettings::MinSize,RainSettings::MaxSize);
 ReticleOpacity=FMath::Clamp(ReticleOpacity,RainSettings::MinOpacity,RainSettings::MaxOpacity);
 GConfig->GetInt(TEXT("Zero"),TEXT("ViewKey"),ViewKey,GGameUserSettingsIni);
 if(Test||Demo||Capture||KeyTest){FirstFov=95;ViewKey=0;}
 FirstPerson=FParse::Param(FCommandLine::Get(),TEXT("ZeroFirst"));
 FParse::Value(FCommandLine::Get(),TEXT("ZeroFov="),FirstFov);
 FirstFov=FMath::Clamp(FirstFov,75,110);
 ViewKey=FMath::Clamp(ViewKey,0,4);
 for(int i=0;i<5;i++)GConfig->GetInt(TEXT("Zero"),*FString::Printf(TEXT("Volume%d"),i),Vol[i],GGameUserSettingsIni);
 if(Test||Demo||Capture){Quality=2;Budget=15;}
 FParse::Value(FCommandLine::Get(),TEXT("ZeroQuality="),Quality);
 FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed="),Seed);
 FParse::Value(FCommandLine::Get(),TEXT("ZeroAttempts="),Budget);
 Budget=FMath::Clamp(Budget,10,15);Quality=FMath::Clamp(Quality,0,3);
 InitDisplay();
 Apply(false);
 BlackBox13::Open(*this);
 // Startup proof is separate from the isolated title performance probe.
 const TCHAR* Cmd=FCommandLine::Get();
 if(FParse::Param(Cmd,TEXT("ZeroBoot"))&&FParse::Param(Cmd,TEXT("RenderOffscreen"))&&
    FParse::Param(Cmd,TEXT("d3d11"))&&FParse::Param(Cmd,TEXT("unattended"))){
#if UE_BUILD_SHIPPING
  Folder=FPaths::ProjectSavedDir()/TEXT("Proof");
#endif
  IFileManager::Get().MakeDirectory(*Folder,true);
  BootProof=true;
 }
 for(FString Path:{ "FX_Weapons/Impacts/NS_Impact_Concrete","FX_Weapons/Impacts/NS_Impact_Metal","FX_Weapons/Impacts/NS_Impact_Glass","FX_Sparks/NS_Spark_Burst","FX_Explosions/NS_Dirt_Explosion_Small","FX_Smoke/NS_Chimney_Smoke","FX_Explosions/NS_Explosion_Medium","FX_Misc/NS_Fire","FX_Smoke/NS_Smoke_Plume","FX_Explosions/NS_Dirt_Explosion_Medium","FX_Weapons/Impacts/NS_Impact_Wood" }){
  Systems.Add(LoadObject<UNiagaraSystem>(nullptr,*(TEXT("/Game/NiagaraExamples/")+Path+"."+FPaths::GetCleanFilename(Path))));
 }
 // Isolate the replacement until it passes the ground-level visual check.
 if(Capture&&FParse::Param(Cmd,TEXT("ZeroDustProof45"))&&!FParse::Param(Cmd,TEXT("ZeroDustControl45")))
  GroundDust45=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Zero/NS_Implosion45.NS_Implosion45"));
 Layers5.Init(*this);
#if UE_BUILD_DEVELOPMENT
 SceneOptics5=!(Capture&&Reel42=="Look5"&&FParse::Param(Cmd,TEXT("ZeroPreviousScene5")));
#endif
 BuildDistrict();
 Edge13=MakeShared<FEdge13>();Edge13->Build(*this);
 Topples10=MakeShared<FTopples10>();Topples10->Warm(*this);
 Flight10=MakeShared<FOrbit10>();Tape10=MakeShared<FReplay10>();
 Paint11=MakeShared<FPaint11>();Pall11=MakeShared<FPall11>();Warden13=MakeShared<Rigid13::FWarden>();Warden13->Open(*this);Recall13=MakeShared<FRecall13>();Echo11=MakeShared<FEcho11>();Pages11=MakeShared<FPages11>();Body12=MakeShared<FBody12>();
 SetupRunner();
 if(Wear.IsEmpty())return; // Setup requested exit before any gear was created.
 // R6 uses the same assembled body, garment and face on every path.
 // A missing cooked dependency must be reported even outside capture.
 if(!BeginNova6()){
  UE_LOG(LogTemp,Error,TEXT("Nova6 requested but assembled actor, GAS driver or live face unavailable"));
  EndNova6();
  FPlatformMisc::RequestExitWithStatus(false,1);
  return;
 }
GConfig->GetInt(TEXT("Zero"),TEXT("RivalLevel"),RivalLevel8,GGameUserSettingsIni);
 if(Test||Demo||Capture||KeyTest)RivalLevel8=1;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroRivalLevel="),RivalLevel8);
 RivalLevel8=FMath::Clamp(RivalLevel8,0,2);
 // The opponent shares this world but costs nothing until a duel starts.
 if(!FParse::Param(FCommandLine::Get(),TEXT("ZeroNoRival8")))Rival8=AZeroRival::Create(*this);
#if UE_BUILD_DEVELOPMENT
 if(!(Capture&&Reel42=="Look5"&&FParse::Param(FCommandLine::Get(),TEXT("ZeroNoLUT5")))&&
    FPackageName::DoesPackageExist(TEXT("/Game/Zero/Art/T_Kling5")))
#endif
  LookLUT5=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Zero/Art/T_Kling5.T_Kling5"));
 Logo=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Zero/Art/T_Title.T_Title"));
 Fade=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Zero/Art/T_Fade.T_Fade"));
 Sector=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Zero/Art/T_Sector.T_Sector"));
 Glyphs=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Zero/Art/T_Glyphs.T_Glyphs"));
 for(int i=0;i<4;i++){
  FString N=FString("T_Inventory03_")+FString::FromInt(i);
  Inventory.Add(LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Zero/Art/")+N+"."+N)));
 }
 InitSign();
 BeginCinema5();
 InitDebrisAudio();
 // The visible character mesh must publish before Chaos, even on a hit.
 FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(this,[this](UWorld* World,ELevelTick,float){
  if(World!=GetWorld()||!IsValid(NativeBody.Get()))return;
  NativeBody->PrimaryComponentTick.EndTickGroup=TG_PrePhysics;
 });
 // Cluster all same-frame physics callbacks before dispatching a single
 // winning sound. The delegate is weak, and restricted to this game world.
 FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this,[this](UWorld* World,ELevelTick,float Step5){
  if(World==GetWorld()&&!Paused42){
   // Chaos has now published this frame's rigid transforms. Keep the visual
   // attachment at the leaf, without advancing its bend clock twice.
   if(ActiveRods5)UpdateGC5(0.f);
   FinaleContact5::AfterSolver(*this,Step5);
   if(Versus8&&Rival8)Rival8->AfterSolver(Step5);
   if(Body12)Body12->AfterSolver(*this,Step5);
   DebrisAudio(0.f);
  }
 });
 Enter(EScreen::Title);
 InitIdentity36();
 if(Reel42=="Title"||Reel42=="Attract5"){Intro36=0;MenuIn36=0;}
 Trace="time,stage,frame_ms,game_ms,render_ms,gpu_ms,draws,fragments,shots,score,voices,particles,step_ms\n";
}
void AZeroRunner::Apply(bool bSave)
{
 auto* S=GEngine->GetGameUserSettings();
 S->SetOverallScalabilityLevel(Quality);
 S->SetResolutionScaleValueEx(ResolutionScale7());
 S->SetVSyncEnabled(!(Test||Demo||Capture||KeyTest||PerfTitle||ScaleProbe7));
 S->SetFrameRateLimit((PerfTitle||ScaleProbe7)?0.f:Native?30.f:60.f);
 S->ApplyNonResolutionSettings();
 ApplyScale7();
 if(bSave&&!KeyTest&&!Test&&!Demo&&!Capture&&!PerfTitle&&!ScaleProbe7){
  GConfig->SetInt(TEXT("Zero"),TEXT("RainfallQuality"),Quality,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("Zero"),TEXT("Attempts"),Budget,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("Zero"),TEXT("FirstFov"),FirstFov,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("Zero"),TEXT("ReticleSize"),ReticleSize,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("Zero"),TEXT("ReticleOpacity"),ReticleOpacity,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("Zero"),TEXT("ViewKey"),ViewKey,GGameUserSettingsIni);
  for(int i=0;i<5;i++)GConfig->SetInt(TEXT("Zero"),*FString::Printf(TEXT("Volume%d"),i),Vol[i],GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
}


int AZeroRunner::Rows() const
{
 switch(Screen){
  case EScreen::Options:return RainSettings::BackRow+1;
  case EScreen::Map:case EScreen::Help:return Pages11->Rows(*this);
  case EScreen::Pause:return 6;
  case EScreen::Title:return StopRow(Stops11);
  default:return Screen==EScreen::Results&&Recall13&&Recall13->Ready(*this)?4:3;
 }
}

void AZeroRunner::Enter(EScreen Page)
{
 if(Screen==EScreen::Options)ExitDisplay();
 if(Sheet11(Page)){
  Parent=Screen;
  if(Screen==EScreen::Title)TitleStop=Row;
 }
 const EScreen OldPage42=Screen;
 const bool Leaf11=Page==EScreen::Title&&Sheet11(Screen); // Back on the sign, on the stop it was left from.
 if(Page==EScreen::Title&&Versus8)LeaveDuel8();
 Screen=Page;Row=Leaf11?TitleStop:0;Wheel=false;Charging=false;Zoom=false;Power=0;
 if(Page==EScreen::Map||Page==EScreen::Help)Pages11->Open(*this);
 else if(Pages11)Pages11->Footage.Close();
 Screen42(OldPage42);
 if(Page==EScreen::Run&&MenuActive&&!Test&&!Demo)Entry36=0;
 if(Page==EScreen::Run){BoomLength36=0;Obstruction36=0;}
 if(InShowcase()!=MenuActive){
  MenuActive=InShowcase();
  MenuSeconds=0.;
  if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  if(MenuActive){
   // Flat asphalt beside the lane markings. Keep the capsule fixed even when
   // the player returns from a paused jump. Start() restores Home and yaw.
   GetCharacterMovement()->DisableMovement();
   SetActorLocationAndRotation(Home+FVector(0,-110,-2),FRotator(0.,-145.,0.),false,nullptr,ETeleportType::TeleportPhysics);
   Look=FRotator::ZeroRotator;
   for(int Slot:{3,4,5,6,17,18})if(Wear[Slot].IsValid())Wear[Slot]->SetActorHiddenInGame(true);
  }else GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  ResetSource5();
  if(Source5&&NativeBody&&NativeBody.Get()==Source5->GetMesh())
   ACmcSource5::ResetShowcase7(*NativeBody,MenuActive);
 }
 if(!PC)return;
 InputMode7();
 if(Page!=EScreen::Run&&!Halted11())GetCharacterMovement()->StopMovementImmediately();
 UGameplayStatics::SetGlobalTimeDilation(this,Halted11()?.0001f:1.f);
}
void AZeroRunner::Change(int Dir)
{
 if(Screen==EScreen::Options){
  if(Row==RainSettings::BackRow){Enter(Parent);return;}
  if(Row==10){
   PickTrack10(Dir,true);return;
  }
  if(Row==7){BrowseDisplay(Dir);return;}
  if(Row==0)Quality=(Quality+4+Dir)%4;
  else if(Row==1)Budget=10+(Budget-10+6+Dir)%6;
  else if(Row==8)FirstFov=FMath::Clamp(FirstFov+5*Dir,75,110);
  else if(Row==9)ViewKey=(ViewKey+5+Dir)%5;
  else if(Row==RainSettings::SizeRow)ReticleSize=FMath::Clamp(ReticleSize+10*Dir,RainSettings::MinSize,RainSettings::MaxSize);
  else if(Row==RainSettings::OpacityRow)ReticleOpacity=FMath::Clamp(ReticleOpacity+5*Dir,RainSettings::MinOpacity,RainSettings::MaxOpacity);
  else Vol[Row-2]=FMath::Clamp(Vol[Row-2]+10*Dir,0,100);
  Apply(true);return;
 }
 if(Screen==EScreen::Title){
  const int32 Entry8=Row-StopRow(0);
  if(Entry8==StopEcho||Entry8==StopDuel){
   Echo11->On=Entry8==StopEcho;
   BeginMatch8(FMath::RandRange(1000,99999));
  }
  else if(Entry8==StopSolo){Free=false;Start(Seed);}
  else if(Entry8==StopMap)Enter(EScreen::Map);
  else if(Entry8==StopHelp)Enter(EScreen::Help);
  else if(Entry8==StopSettings)Enter(EScreen::Options);
  else if(Entry8==StopExit)UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
 }else if(Screen==EScreen::Pause){
  if(Row==0)Enter(EScreen::Run);
  else if(Row<3)Again8(Row==2);
  else if(Row==3)Enter(EScreen::Options);
  else if(Row==4)Enter(EScreen::Help);
  else{ ClearRound();Enter(EScreen::Title); }
 }else if(Screen==EScreen::Results){
  if(Versus8&&Row==1){SetLevel8(RivalLevel8+(Dir<0?-1:1));return;}
  if(Row<2)Again8(Row==1);
  else if(Row==2&&Rows()==4)Recall13->Begin(*this);
  else{ClearRound();Enter(EScreen::Title);}
 }
}
void AZeroRunner::Equip(int Next)
{
 if(Swap<.58f)StowedTool=Tool;
 Charging=false;Power=0;Tool=Next;Swap=1;Sound("Equip_Switch",{},.7f,4);Sound("Grip",Origin(),.55f);
}
void AZeroRunner::Controls(float Dt)
{
 if(DisplayControls())return;
 if(Recall13&&Recall13->On)return; // Any key ends it, see there.
 if(Tape10&&Tape10->Playing){
  // Any key ends the kill cam.
  if(PC->WasInputKeyJustPressed(EKeys::AnyKey))Tape10->Stop(*this);
  return;
 }
 if(Finale5.Active&&(Finale5.Nonlethal||Finale5.Age<3.26f)){
  if(PC->WasInputKeyJustPressed(EKeys::R))Again8(false);
  else if(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)){
   ClearRound();Enter(EScreen::Title);
  }
  return;
 }
 if(Opening36()&&SkipOpening36())return;
 auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
 auto Down=[&](FKey K){return PC->IsInputKeyDown(K);};
 auto Up=[&](FKey K){return PC->WasInputKeyJustReleased(K);};
 if(Screen==EScreen::Title&&Press(EKeys::F)){Free=true;Start(Seed);return;}
 if(Screen==EScreen::Title&&BlackBox13::Broken()){
  if(Press(EKeys::B)){BlackBox13::Show();return;}
  if(Press(EKeys::X)){BlackBox13::Hide();return;}
 }
 if(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)){
  if(Screen==EScreen::Run){Enter(EScreen::Pause);return;}
  else if(Sheet11(Screen))Enter(Parent);
  else if(Screen==EScreen::Pause){Enter(EScreen::Run);return;}
  else if(Screen==EScreen::Results){ClearRound();Enter(EScreen::Title);}
  Sound("Back",{},.6f,4);return;
 }
 if(Screen==EScreen::Run||Screen==EScreen::Results){
  if(Press(EKeys::R)||Press(EKeys::N)){Again8(Press(EKeys::N));return;}
 }
 if(Screen!=EScreen::Run&&(Press(EKeys::M)||Press(EKeys::Gamepad_FaceButton_Top))){
  PickTrack10(1);Sound("Select",{},.5f,4);return;
 }
 if(Screen==EScreen::Map||Screen==EScreen::Help){Pages11->Input(*this);return;}
 if(Screen!=EScreen::Run){
  int Prev=Row,Count=Rows();float MouseX=0,MouseY=0;int SX=0,SY=0;PC->GetViewportSize(SX,SY);
  bool Click=Press(EKeys::LeftMouseButton),Hot=false;
  if(PC->GetMousePosition(MouseX,MouseY)&&SY){
   float Scale=FMath::Min(SX/1920.f,SY/1080.f);
   float X=(MouseX-(SX-1920*Scale)*.5f)/Scale,Y=(MouseY-(SY-1080*Scale)*.5f)/Scale;
   int Cur=FMath::FloorToInt(Screen==EScreen::Options?(Y-RainSettings::Top)/RainSettings::Step:(Y-490)/68);
   if(Screen==EScreen::Title)Cur=HitTitle(MouseX,MouseY);
   Hot=Cur>=0&&Cur<Count&&(Screen==EScreen::Title||(Screen==EScreen::Options?
       X>=RainSettings::Left&&X<RainSettings::Right:X>124&&X<665));
   FVector2D M(X,Y);
   if(Hot&&(Click||FVector2D::Distance(M,Dial)>1))Row=Cur;
   Dial=M;
  }
  const bool PointerMoved=Prev!=Row;
  if(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::W))Row=(Row+Count-1)%Count;
  if(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::S))Row=(Row+1)%Count;
  if(Prev!=Row)Sound(PointerMoved?"Hover":"Navigate",{},.4f,4);
  if(Screen==EScreen::Options&&Row==7&&(Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::SpaceBar)||(Click&&Hot&&FMath::Abs(Dial.X-RainSettings::ValueX)<80))){
   DisplayMode();return;
  }
  const bool Adjustable=Screen==EScreen::Options||(Versus8&&Screen==EScreen::Results&&Row==1);
  const bool Less=Press(EKeys::Left)||Press(EKeys::Gamepad_DPad_Left);
  const bool More=Press(EKeys::Right)||Press(EKeys::Gamepad_DPad_Right);
  if(Screen==EScreen::Title&&(Less||More)){
   // Left and right choose the opponent on the first two stops, elsewhere they walk along the sign.
   if(Rival8&&Row<=StopRow(StopDuel)){SetLevel8(RivalLevel8+(More?1:-1));Sound("Select",{},.6f,4);}
   else{Row=(Row+(More?1:Count-1))%Count;Sound("Navigate",{},.4f,4);}
   return;
  }
  if(Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::SpaceBar)||(Click&&Hot)||(Adjustable&&(Less||More))){
   Sound(Adjustable&&Row!=RainSettings::BackRow?"Select":"Confirm",{},.7f,4);
   Change(Less||(Click&&Screen==EScreen::Options&&Dial.X<RainSettings::ValueX)?-1:1);
  }
  return;
 }
 float DX=0,DY=0;
 if(DuelFrozen8()){
  // The count allows looking around. The burial belongs to the camera.
  PC->GetInputMouseDelta(DX,DY);
  if(Duel8->Presenting()){
   if(Press(EKeys::LeftMouseButton)||Press(EKeys::SpaceBar))Duel8->Age=Duel8->Opening;
  }else if(Duel8->Stage==EStage8::Count){
   Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+DX*.122);
   Look.Pitch=FMath::Clamp(Look.Pitch+DY*.122,-59.,71.);
   if(Press(PerspectiveKey()))ToggleView();
  }
  StopJumping();
  Charging=Zoom=Wheel=Inspect=false;Power=0;
  return;
 }
 const bool Reeling8=Versus8&&Duel8->Stun>0.f;
 if(Up(EKeys::SpaceBar))StopJumping();
 if(Press(EKeys::SpaceBar)&&!Wheel&&!Inspect)Jump();
 PC->GetInputMouseDelta(DX,DY);
 if(Press(EKeys::H))Clean=!Clean;
 if(Press(PerspectiveKey()))ToggleView();
 if(Press(EKeys::C)){Follow=!Follow;Sound("Navigate",{},.5f,4);}
 Inspect=Down(EKeys::LeftAlt);
 if(Inspect){
  Turn=FRotator::NormalizeAxis(Turn+DX*.29f);OrbitPitch=FMath::Clamp(OrbitPitch+DY*.14f,-31.f,37.f);
  Charging=Zoom=Wheel=false;Power=0;return;
 }
 Turn=OrbitPitch=0;
 if(Press(EKeys::Tab)){Wheel=true;Dial=FVector2D::ZeroVector;Hover=Tool;Charging=false;Power=0;Sound("Equip_Open",{},.6f,4);}
 if(Wheel){
  Dial=(Dial+FVector2D(DX,-DY)).GetClampedToMaxSize(100);
  int H=Dial.Size()<7?Tool:((Dial.Y<0?0:2)+(Dial.X>0?1:0));
  if(H!=Hover){Hover=H;Sound("Hover",{},.45f,4);}
  if(!Down(EKeys::Tab)){Wheel=false;Sound("Equip_Close",{},.55f,4);Equip(Hover);}
  return;
 }
 FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
 for(int i=0;i<4;i++)if(Press(Keys[i]))Equip(i);
 if(Press(EKeys::MouseScrollUp))Equip((Tool+1)%4);
 if(Press(EKeys::MouseScrollDown))Equip((Tool+3)%4);
 Zoom=Down(EKeys::RightMouseButton);
 double Sens=Shoulder>.5?.065:.122;
 Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+DX*Sens);
 Look.Pitch=FMath::Clamp(Look.Pitch+DY*Sens,FirstPerson?-87.:-59.,FirstPerson?78.:71.);
 FRotator Y(0,Look.Yaw,0);
 FVector Motion=Y.RotateVector(FVector(int(Down(EKeys::W))-int(Down(EKeys::S)),int(Down(EKeys::D))-int(Down(EKeys::A)),0));
 if(Motion5)URunnerBridge5::Input(*this,Motion,Charging||Reeling8?0:Down(EKeys::LeftShift)?2:1);
 else{
  GetCharacterMovement()->MaxWalkSpeed=Charging?158:Down(EKeys::LeftShift)?605:325;
  AddMovementInput(Motion.GetSafeNormal());
 }
 if(Press(EKeys::RightMouseButton)&&Charging){Charging=false;Power=0;}
 const bool Returning=Tool==3&&Shots.ContainsByPredicate([](const FShot& Shot){return !Shot.Side&&Shot.Tool==3;});
 if(Press(EKeys::LeftMouseButton)&&Ammo>0&&Gate<=0&&!Returning&&!Reeling8&&!Press(EKeys::RightMouseButton)){
  Swap=0;Charging=true;Power=0;
 }
 if(Charging){
  Power=FMath::Min(1.f,Power+Dt/(Tool==2?.63f:Tool==1?1.22f:1.f));
  if(Up(EKeys::LeftMouseButton))Throw();
  else if(!Down(EKeys::LeftMouseButton)){Charging=false;Power=0;}
 }
}
bool AZeroRunner::OldLens11()
{
#if UE_BUILD_DEVELOPMENT
 static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ZeroOldLens11")); // The control of the film Lens11.
 return Old;
#else
 return false;
#endif
}

void AZeroRunner::CalcCamera(float Dt,FMinimalViewInfo& V)
{
 if(Recall13&&(Recall13->On||Recall13->Holds)&&Recall13->View(*this,V))return;
 constexpr double PortraitDepth=425.;
 CourierView::SyncView(*this,InFirst());
 V.bUseFirstPersonParameters=false;
 V.PerspectiveNearClipPlane=-1.f;
 if(InShowcase()){
  // Use the same centered 1920 x 1080 design area as the HUD. The lens,
  // not character scale, adapts to wide or tall windows.
  int SX=0,SY=0;
  if(PC)PC->GetViewportSize(SX,SY);
  if(SX<=0||SY<=0){SX=1920;SY=1080;}
  constexpr double PixelsPerCm=4.73;
  const double Scale=FMath::Min(SX/1920.,SY/1080.);
  V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
  V.FOV=float(FMath::RadiansToDegrees(2.*FMath::Atan(SX/(2.*Scale*PixelsPerCm*PortraitDepth))));
  V.Rotation=FRotator(-6.6,4.3,0);
  Eye=GetActorLocation()-V.Rotation.RotateVector({PortraitDepth,490./PixelsPerCm,-.5});
 }else if(InFirst()){
  FirstCamera(Dt,V);
 }else{
  V.AspectRatioAxisConstraint.Reset();
  // Let the release stay readable while allowing immediate movement and reselect.
  const double EaseOut41=!Charging&&GestureTool==0&&Tool==0&&TotalShots>0&&GestureAge>=GestureLength?
      1.-FMath::SmoothStep(.10,.49,double(GestureAge-GestureLength)):0.;
  // Preserve the whole low swing before release, including the trailing hand.
  const double CloseView41=FMath::Max(double(Shoulder),EaseOut41)*(Tool==0&&Source5?.46:1.);
  FVector FocusPoint=GetActorLocation()+FVector(0,0,22.+CloseView41*61.);
  FRotator Aim=Look;
  if(Inspect){Aim=FRotator(OrbitPitch,Look.Yaw+Turn,0);FocusPoint=GetActorLocation()+FVector(0,0,62);}
  FVector Back=FocusPoint+Aim.RotateVector(Inspect?FVector(-144,0,0):FVector(-323+136*CloseView41-60.*(1.-CloseView41),(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroLeft41"))?-1.:1.)*(84-8*CloseView41),28-26*CloseView41));
  const FVector Desired6=Back;
  FHitResult Hit;
  const auto ShoulderLens=FCollisionShape::MakeSphere(14);
  const FCollisionQueryParams IgnoreRunner(NAME_None,false,this);
  if(GetWorld()->SweepSingleByChannel(Hit,FocusPoint,Back,FQuat::Identity,ECC_Camera,ShoulderLens,IgnoreRunner)){
   Back=Hit.Location;
   // R11. A slab leans right against the head: there is no way out from here. Look for one past it,
   // over the head or from the other shoulder. If there is none, Tuck8 takes the body out of the picture.
   if(Hit.bStartPenetrating&&!Inspect&&!OldLens11()){
    const FRotator Flat(0.,Aim.Yaw,0.);
    const FVector Arm11=Desired6-FocusPoint;
    double Best11=0.;
    for(const FVector& Off:{FVector(0.,0.,42.),FVector(0.,44.,8.),FVector(0.,-44.,8.),FVector(0.,0.,84.),FVector(0.,52.,58.),FVector(0.,-52.,58.),FVector(38.,0.,40.),FVector(0.,0.,130.)}){
     const FVector From=FocusPoint+Flat.RotateVector(Off);
     FHitResult Open11;
     if(GetWorld()->LineTraceSingleByChannel(Open11,GetActorLocation(),From,ECC_Camera,IgnoreRunner))continue;
     const bool Met=GetWorld()->SweepSingleByChannel(Open11,From,From+Arm11,FQuat::Identity,ECC_Camera,ShoulderLens,IgnoreRunner);
     if(Met&&Open11.bStartPenetrating)continue;
     const FVector At11=Met?FVector(Open11.Location):From+Arm11;
     const double Merit=FVector::Dist(FocusPoint,At11)-.35*Off.Size();
     if(Merit>Best11){Best11=Merit;Back=At11;}
    }
   }
   // A wall behind the runner can push the lens into the hood. Slide
   // along it first, with an opposite shoulder fallback in a corner.
   const double Tight=1.-FMath::SmoothStep(21.,77.,FVector::Dist(FocusPoint,Back));
   if(Tight>0.&&!Hit.bStartPenetrating){
    const FVector Side=FRotator(0,Aim.Yaw,0).RotateVector({0.,1.,0.});
    for(double Sign:{1.,-1.}){
     const FVector Slide=FVector::VectorPlaneProject(Side*(Sign*56.)+FVector(0,0,33.),Hit.Normal);
     FVector Probe=Hit.Location+Slide*Tight+Hit.Normal*2.;
     FHitResult Corner;
     if(GetWorld()->SweepSingleByChannel(Corner,FocusPoint,Probe,FQuat::Identity,ECC_Camera,ShoulderLens,IgnoreRunner))Probe=Corner.Location;
     if(FVector::DistSquared(FocusPoint,Probe)>FVector::DistSquared(FocusPoint,Back))Back=Probe;
     if(FVector::DistSquared(FocusPoint,Back)>48.*48.)break;
    }
    if(Inspect)Aim=(FocusPoint-Back).Rotation();
   }
  }
  // Predict the turn into a post, but always respect this frame's swept arm.
  float ClearLength=float((Back-FocusPoint).Size());
  if(!Inspect&&!Crushed&&Chase<.001f&&ClearLength>86.f&&(Masonry.Num()||Runout.Num())){
   // A falling or settled slab may cross the arm. Small pieces may pass.
   FCollisionObjectQueryParams Loose(ECC_PhysicsBody);
   Loose.AddObjectTypesToQuery(ECC_WorldDynamic);
   TArray<FHitResult> Slabs;
   GetWorld()->SweepMultiByObjectType(Slabs,FocusPoint,Back,FQuat::Identity,Loose,FCollisionShape::MakeSphere(13.f),IgnoreRunner);
   for(const auto& Slab:Slabs){
    const auto* Part=Slab.GetComponent();
    if(!Part||Slab.bStartPenetrating||Part->Bounds.SphereRadius<58.f)continue;
    if(!Runout.ContainsByPredicate([&](const auto& F){return F.Model.Get()==Slab.GetActor();})&&
       !Masonry.ContainsByPredicate([&](const auto& F){return F.Model.Get()==Slab.GetActor();}))continue;
    ClearLength=FMath::Min(ClearLength,FMath::Max(86.f,float(Slab.Distance)-6.f));
   }
  }
  BoomLength36=ShoulderLength6(Dt,FocusPoint,Desired6,ClearLength);
  Back=FocusPoint+(Back-FocusPoint).GetSafeNormal()*BoomLength36;
  const FVector LastLens=Eye;
  Eye=Back;V.Rotation=Aim;V.FOV=Inspect?51:79-CloseView41*21;
  if(Chase>=.001f){
   // The shoulder camera ignores moving rubble. The flight lens needs to
   // see those bodies as well as settled pieces and the street geometry.
   FCollisionObjectQueryParams Obstacles(ECC_WorldStatic);
   Obstacles.AddObjectTypesToQuery(ECC_WorldDynamic);
   Obstacles.AddObjectTypesToQuery(ECC_PhysicsBody);
   const FCollisionQueryParams Skip(NAME_None,false,this);
   const auto Lens=FCollisionShape::MakeSphere(18);
   const bool Orbit=TrackingTool==3;
   const bool Returning=Orbit&&(!Follow||Shots.IsEmpty()||Shots.Last().Age>1.06f);
   const FRotator Level(0,TrackRot.Yaw,0);
   const FVector Arms[]={
    Orbit?Level.RotateVector({-86,45,119}):TrackRot.RotateVector(TrackingTool==1?FVector(-94,118,37):FVector(-87,66,39)),
    Level.RotateVector({-51,-95,118}),Level.RotateVector({-37,92,145}),FVector(0,0,208)};
   const double Damping=1.-FMath::Exp(-24.*FMath::Clamp(double(Dt),0.,.09));
   auto ClearArm=[&](FVector Offset){
    // Start just outside the prop. A contact at the prop itself must not
    // pull the lens to a zero-length boom inside a wall.
    const FVector Direction=Offset.GetSafeNormal();
    FHitResult H;
    if(GetWorld()->SweepSingleByObjectType(H,Track+Direction*23.,Track+Offset,FQuat::Identity,Obstacles,Lens,Skip)){
     if(H.bStartPenetrating)return FVector::ZeroVector;
     Offset=H.Location-Track-Direction*3.;
    }
    return Offset;
   };
   const bool Initial=ChaseArm.IsNearlyZero();
   FVector Wanted=Arms[ChaseView];
   if(!Initial){
    const FVector Smooth=FMath::Lerp(ChaseArm,Wanted,Damping);
    if(Smooth.SizeSquared()>8100.)Wanted=Smooth;
   }
   FVector Best=ClearArm(Wanted);
   // Keep the selected side for the rest of the shot to avoid left/right
   // oscillation. Only a squeezed view pays for up to three alternatives.
   if(Best.SizeSquared()<103.*103.){
    const int First=ChaseView;
    for(int j=1;j<4;j++){
     const int Side=(First+j)%4;
     const FVector Candidate=ClearArm(Arms[Side]);
     if(Candidate.SizeSquared()>Best.SizeSquared()+100.){
      Best=Candidate;ChaseView=Side;
      if(Best.SizeSquared()>145.*145.)break;
     }
    }
    if(!Initial&&ChaseView!=First){
     const FVector Transition=ClearArm(FMath::Lerp(ChaseArm,Best,FMath::Max(.42,Damping)));
     if(Transition.SizeSquared()>96.*96.)Best=Transition;
    }
   }
   const bool Clear=Best.SizeSquared()>81.*81.;
   if(Clear)ChaseArm=Best;
   // A returning prop may briefly pass behind an entire slab. Coast from the
   // last clear lens, never adopt an intersecting camera position.
   const bool Coast=!Clear&&!Initial&&FVector::DistSquared(LastLens,Track)<365.*365.&&
     !GetWorld()->OverlapAnyTestByObjectType(LastLens,FQuat::Identity,Obstacles,Lens,Skip);
   const float Handoff=!Clear?0.f:Returning?float(FMath::SmoothStep(140.,620.,FVector::Dist(Track,FocusPoint))):1.f;
   ChaseVisibility=Initial?Handoff:FMath::FInterpTo(ChaseVisibility,Handoff,Dt,23.f);
   const float Blend=Clear||Coast?Chase*ChaseVisibility:0.f;
   Eye=FMath::Lerp(Back,Coast?LastLens:Track+ChaseArm,double(Blend));
   // On a catch the interpolated camera may pass through a second wall even
   // if both endpoints are clear. Check the blended position from the runner.
   if(Returning&&Blend>.001f&&Blend<.995f&&
      GetWorld()->SweepSingleByObjectType(Hit,FocusPoint,Eye,FQuat::Identity,Obstacles,Lens,Skip)){
    Eye=Hit.bStartPenetrating?Back:Hit.Location;
   }
   const FRotator Facing=(Track+TrackRot.Vector()*16.-Eye).Rotation();
   V.Rotation=FQuat::Slerp(Aim.Quaternion(),Facing.Quaternion(),Blend).Rotator();
   V.FOV=FMath::Lerp(V.FOV,48.f,Blend);
  }else{
   ChaseArm=FVector::ZeroVector;ChaseView=0;ChaseVisibility=0;
  }
  if(Shake>0&&!Inspect){
   V.Rotation+=FRotator(.74*Shake*sin(Clock*51),.41*Shake*cos(Clock*44),.43*Shake*sin(Clock*35));
   if(!Hit.bBlockingHit)Eye.Z+=3.4*Shake*sin(Clock*64);
  }
 }
 V.Location=Eye;V.PostProcessBlendWeight=1;
 const auto LensAxis5=V.AspectRatioAxisConstraint;
 if(Crushed){
  PortraitLights6(false);
  ImpactCamera(Dt,V);
 }
 DuelCamera8(Dt,V);
 SoloFlight10(Dt,V);
 Tuck8();
 if(Edge13)Edge13->Look(V.Location,!InShowcase()&&!ReviewImpact);
#if UE_BUILD_DEVELOPMENT
 // Nobody should ever see a fighter from the inside.
 if(!FirstPerson&&!Inspect&&!Crushed&&!Tucked8&&!ReviewImpact&&Chase<.001f&&Screen==EScreen::Run&&!InShowcase()&&!DuelLens8()&&
   FMath::PointDistToSegment(V.Location,GetActorLocation()-FVector(0.,0.,55.),GetActorLocation()+FVector(0.,0.,66.))<27.)++Inside11;
 // Preserve the resolved game lens before a replay takes control of V.
 const FVector PlayAt7=V.Location;
 const FRotator PlayRot7=V.Rotation;
 const float PlayFov7=V.FOV;
#endif
 if(ReviewImpact&&(Demo||Capture||(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroCollection38"))))){
  V.AspectRatioAxisConstraint=LensAxis5;
  V.Location=ReviewEye;V.Rotation=(ReviewFocus-ReviewEye).Rotation();
  V.FOV=Reel42=="Knees"&&FParse::Param(FCommandLine::Get(),TEXT("ZeroSide43"))?79.f:61.f;
 }
 if(Demo&&GripReview){
  const FVector Pivot=Tool==1||Tool==2?(Wear[Tool+3]->GetActorLocation()+Wear[Tool==1?17:18]->GetActorLocation())*.5:Wear[Tool+3]->GetActorLocation();
  const FVector Offset=Tool==1||Tool==2?FVector(39,135,32):Tool==3?FVector(75,69,86):FVector(43,83,28);
  V.Location=Pivot+FRotator(0.,Look.Yaw,0.).RotateVector(Offset);
  V.Rotation=(Pivot-V.Location).Rotation();V.FOV=Tool==1?76.f:Tool==3?57.f:48.f;
 }
 // Review lenses sample the same inputs and final pose as the player.
 if(Capture && !InShowcase() && FParse::Param(FCommandLine::Get(),TEXT("ZeroPersona40"))){
  const FVector BodyAt41=GetActorLocation();
  const bool Fixed41=FParse::Param(FCommandLine::Get(),TEXT("ZeroSide41"));
  const bool Close41=FParse::Param(FCommandLine::Get(),TEXT("ZeroPalm41"));
  const bool Deck41=FParse::Param(FCommandLine::Get(),TEXT("ZeroFixedContact41"));
  const bool Rail41=FParse::Param(FCommandLine::Get(),TEXT("ZeroTripod41"));
  if((Fixed41||Close41||Deck41||Rail41)&&!InFirst()){
   FVector Target=FVector(BodyAt41.X,BodyAt41.Y,121.);
   FVector At(Target.X,Target.Y+216.,132.);
   if(Close41){
    const FRotator Yaw41(0,GetActorRotation().Yaw,0);
    Target=BodyAt41+Yaw41.RotateVector({11.,8.,28.});
    if(FParse::Param(FCommandLine::Get(),TEXT("ZeroReverse41"))){
     Target=BodyAt41+Yaw41.RotateVector({14.,20.,31.});
    }
    At=Target+Yaw41.RotateVector({93.,155.,18.});
    if(FParse::Param(FCommandLine::Get(),TEXT("ZeroReverse41")))At=Target+Yaw41.RotateVector({96.,102.,31.});
   }
   if(Rail41){
    Target=Home+FVector(2300.,0.,24.);
    At=Target+FVector(0.,513.,38.);
   }
   if(Deck41){
    Target=Home+FVector(907.,0.,-15.);
    At=Target+FVector(-285.,375.,79.);
    if(FParse::Param(FCommandLine::Get(),TEXT("ZeroLowContact41")))At=Target+FVector(165.,-307.,-51.);
   }
   V.bUseFirstPersonParameters=false;
   if(Deck41)V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
   V.Location=At;V.Rotation=(Target-At).Rotation();V.FOV=Close41?61.f:Deck41?78.f:102.f;
  }
 }
 const bool Portrait43=Capture&&Reel42=="FaceB1"&&(InShowcase()||
    (NovaActor6&&Screen==EScreen::Run&&FParse::Param(FCommandLine::Get(),TEXT("ZeroStreet6"))));
 if(Portrait43){
  // Dedicated inspection camera. Retain the live menu pose, DOF and lighting.
  const double Arc=(NovaHead6?-1.:1.)*(37.*FMath::SmoothStep(2.5,3.5,double(Clock))+48.*FMath::SmoothStep(5.,6.,double(Clock)));
  // Aim at the live head, including the forward lean in this idle.
  const FVector Pivot=NovaHead6?.5*(NovaHead6->GetBoneLocation(TEXT("FACIAL_L_Eye"))+
                              NovaHead6->GetBoneLocation(TEXT("FACIAL_R_Eye")))-FVector(0.,0.,3.):
                         NativeBody ? .5*(NativeBody->GetBoneLocation(TEXT("hood31"))+NativeBody->GetBoneLocation(TEXT("crown31"))):
                         GetActorLocation()+FVector(0.,0.,68.);
  const FVector Right6=NovaHead6?NovaHead6->GetBoneLocation(TEXT("FACIAL_R_Eye"))-
                                         NovaHead6->GetBoneLocation(TEXT("FACIAL_L_Eye")):FVector::ZeroVector;
  const double FaceYaw6=Right6.SizeSquared2D()>1.?FVector::CrossProduct(Right6,FVector::UpVector).Rotation().Yaw:GetActorRotation().Yaw;
#if UE_BUILD_DEVELOPMENT
  // Preserve the ordinary view including its 28-second orbit before
  // FaceB1 replaces the lens. DirectTitle36 changes the copy only.
  if(InShowcase()&&!Opening36()&&!ReviewImpact){
   FMinimalViewInfo MenuView7=V;
   DirectTitle36(Dt,MenuView7);
   const FVector Origin7=MenuView7.Location;
   UE_LOG(LogTemp,Display,TEXT("TitleView7 engine=%llu origin=%.4f,%.4f,%.4f yaw=%.4f"),
    (unsigned long long)GFrameCounter,Origin7.X,Origin7.Y,Origin7.Z,GetActorRotation().Yaw);
  }
#endif
  V.Location=Pivot+FRotator(0,FaceYaw6+Arc,0).Vector()*125.;
  V.Rotation=(Pivot-V.Location).Rotation();
  V.FOV=36.f;
#if UE_BUILD_DEVELOPMENT
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroLook45"))&&NativeBody){
#include "FaceLight45.inl"
  }
#endif
 }
 auto& P=V.PostProcessSettings;
 const bool SoftStreet=InShowcase()&&Quality>=2&&!ReviewImpact;
 P.bOverride_ScreenSpaceReflectionIntensity=InShowcase();
 if(InShowcase())P.ScreenSpaceReflectionIntensity=58.f;
 P.bOverride_DepthOfFieldFocalDistance=SoftStreet;
 P.bOverride_DepthOfFieldFstop=SoftStreet;
 P.bOverride_DepthOfFieldSensorWidth=SoftStreet;
 if(SoftStreet){
  P.DepthOfFieldFocalDistance=Portrait43?(NovaHead6?125.f:116.f):float(PortraitDepth*(1.078+.078*cos(MenuSeconds*UE_PI/14.))-6.);
  P.DepthOfFieldFstop=Portrait43&&NovaHead6?4.5f:2.65f;
  P.DepthOfFieldSensorWidth=36.f;
 }
 P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.26f;
 P.bOverride_BloomIntensity=true;P.BloomIntensity=.34f;
 P.bOverride_BloomThreshold=false;P.bOverride_ScreenSpaceReflectionMaxRoughness=false;
 if(SceneOptics5&&!InShowcase()&&Quality>=2){
  P.bOverride_ScreenSpaceReflectionIntensity=true;P.ScreenSpaceReflectionIntensity=100.f;
  P.bOverride_ScreenSpaceReflectionMaxRoughness=true;P.ScreenSpaceReflectionMaxRoughness=.57f;
  P.BloomIntensity=.40f;P.bOverride_BloomThreshold=true;P.BloomThreshold=.62f;
 }
 P.bOverride_ColorContrast=true;P.ColorContrast=FVector4(1.04,1.05,1.06,1);
 P.bOverride_ColorGain=true;P.ColorGain=FVector4(.92,.96,1,1);
 P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(.94,.93,.94,1);
 P.bOverride_SceneFringeIntensity=true;P.SceneFringeIntensity=.09f;
 if(!Portrait43)DirectTitle36(Dt,V);
 if(LookLUT5){
  P.bOverride_ColorGradingLUT=true;P.ColorGradingLUT=LookLUT5.Get();
  P.bOverride_ColorGradingIntensity=true;P.ColorGradingIntensity=1.f;
 }
 DuelGrade8(V);
#if UE_BUILD_DEVELOPMENT
#include "LookLens5.inl"
#endif
}
void AZeroRunner::Tick(float D)
{
 Super::Tick(D);
 FollowSource5();
 TickDisplay();
 BlackBox13::Tick(*this);
 if(!PC)PC=Cast<APlayerController>(GetController());
 if(!PC||Wear.Num()<19)return;
 // Repay pauses in custom simulation time only during play. Never re-tick Chaos.
 if(!FMath::IsFinite(D)||D<0)return;
 if(Screen==EScreen::Run){
  const double Due=double(D)+Debt37;
  D=float(FMath::Min(.09,Due));
  Lost37+=FMath::Max(0.,Due-D-1.25);
  Debt37=FMath::Clamp(Due-D,0.,1.25);
  PeakStep37=FMath::Max(PeakStep37,double(D));
 }else{Debt37=0.;D=FMath::Min(.09f,D);}
 // BeginPlay may precede the first simulation tick by one offline mixer block.
 // Open the evidence buses with frame zero, before any of that frame's events.
 if(Frame==0&&Capture&&!Reel42.IsEmpty()&&Reel42!="Still")RecordMix43(true);
 if(Capture&&!Reel42.IsEmpty()){RecordedTime42+=D;Clock=float(RecordedTime42);}
 else Clock+=D;
 Gate-=D;
 if(BootProof&&Clock>3.75f){
  const auto Size=GEngine->GameViewport->Viewport->GetSizeXY();
  auto* S=GEngine->GetGameUserSettings();
  bool OK=Size.X==1600&&Size.Y==900&&S->GetFullscreenMode()==EWindowMode::Windowed&&S->GetFrameRateLimit()==60;
  FString Message=FString::Printf(TEXT("%s startup %d x %d, requested window mode %d, FPS cap %.1f, vsync %d, driver %s"),OK?TEXT("PASS"):TEXT("FAIL"),Size.X,Size.Y,int(S->GetFullscreenMode()),S->GetFrameRateLimit(),S->IsVSyncEnabled()?1:0,GDynamicRHI?GDynamicRHI->GetName():TEXT("none"));
  const bool RigReady=NativeBody&&PresentedBody()->IsVisible()&&NativeBody->GetAnimInstance()&&
                      (!NovaActor6||(!NovaActor6->IsHidden()&&NativeBody==NovaBody6&&NativeBody->IsVisible()&&NovaHead6&&NovaHead6->IsVisible()&&
                                     NovaOutfit6&&NovaOutfit6->IsVisible()))&&
                      !BodyPose->IsVisible()&&HasNovaMesh()&&NativeBody->GetPhysicsAsset();
  Message+=RigReady?TEXT(", Nova native"):TEXT(", native rig missing");
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroProbeSaved"))){
   const auto& SavedMode=ZeroDisplay::Startup().Confirmed;
   Message+=FString::Printf(TEXT(", saved %dx%d mode %d"),SavedMode.Size.Width,SavedMode.Size.Height,SavedMode.Window);
  }
  if(NovaBody6)Message+=TEXT(", MetaHuman Nova6A");
  OK=FFileHelper::SaveStringToFile(Message,*(Folder/"boot.txt"))&&OK&&RigReady;
  FPlatformMisc::RequestExitWithStatus(false,OK?0:1);return;
 }
 TickIdentity36(D);
 TickSign();
 if(ScaleProbe7){
  if(TickScaleProbe7(D))return;
 }else{
#if UE_BUILD_SHIPPING
  if(PerfTitle){if(MeasureTitle42(D))return;}
  else Controls(D);
#else
  if(PerfTitle){if(MeasureTitle42(D))return;}
  else if(Test||Capture||Demo)Auto(D);else{Controls(D);if(KeyTest)InputProof();}
  if(Test&&FParse::Param(FCommandLine::Get(),TEXT("ZeroCollection38")))return;
#endif
 }
 if(Recall13)Recall13->Tick(*this,D);
 if(Echo11)Echo11->Tick(*this,D); // Before the rules of this frame. It may put the whole street back.
 Layers5.Tick(*this,D);
 if(Screen==EScreen::Run||Screen==EScreen::Results){
  if(Pall11)Pall11->Tick(*this,D);
  if(Paint11)Paint11->Tick(*this,D);
 }
 // Keep only the warm, wet-surface bounce after the initial flash.
 // Reuse the same small pool of unshadowed scene lights.
 if(Layers5.Ready())for(const auto& WeakLight:FlashLights){
  AActor* Glow5=WeakLight.Get();
  if(!Glow5)continue;
  auto* Point5=Cast<UPointLightComponent>(Glow5->GetRootComponent());
  if(!Point5||Point5->AttenuationRadius<600.f)continue;
  const float Tail5=FMath::Clamp(Glow5->GetLifeSpan()/.59f,0.f,1.f);
  Point5->SetIntensity(19000.f*Tail5*Tail5);
 }
 if(MenuActive){
  MenuSeconds+=D;

 }
 if(Screen==EScreen::Map||Screen==EScreen::Help)Pages11->Tick(*this);
 Mix(FMath::Max(D,.005f));
 AdvanceCinema5(D);
 if(NovaActor6)UpdateNova6();
 if(Crushed&&Finale5.Active&&Finale5.Nonlethal){
  AdvanceCity(D);
  if(Versus8){StepShots8(D,true);AdvanceDuel8(D);}
  TickImpactPose(D);
  Finale5.Tick(*this,D);
  UpdateAtmosphere(D);
  return;
 }
 // A premonition leaves the screen of the game on while the player lies under the front.
 const bool Fallen11=Echo11&&Echo11->On&&Crushed&&!Finale5.Nonlethal;
 if(Screen==EScreen::Run&&!Fallen11){
  Shoulder=FMath::FInterpTo(Shoulder,(Charging||Zoom||Release>.13f)?1.f:0.f,D,10);
  if(Motion5)URunnerBridge5::Publish(*this);
  else{
  FVector V=GetVelocity();
  FRotator Face(0,Look.Yaw,0);
  // A side step keeps the chest facing the view. Turning into each
  // lateral key rotated the planted foot through the street on reversal.
  const bool SideStep41=FMath::Abs(V.GetSafeNormal2D().Dot(Face.Vector()))<.35;
  if(!FirstPerson&&!SideStep41&&Shoulder<.15f&&V.Size2D()>35)Face.Yaw=V.Rotation().Yaw;
  FRotator Body41=FirstPerson?Face:FMath::RInterpTo(GetActorRotation(),Face,D,13);
  if(!FirstPerson){
   const double Yaw41=GetActorRotation().Yaw;
   const double Limit41=330.*double(D);
   Body41.Yaw=FRotator::NormalizeAxis(Yaw41+FMath::Clamp(FRotator::NormalizeAxis(Body41.Yaw-Yaw41),-Limit41,Limit41));
  }
  if(auto* Anim=NativeBody?Cast<UNovaPlay>(NativeBody->GetAnimInstance()):nullptr)
   Body41.Yaw=Anim->Facing(*this,Body41.Yaw,D);
  SetActorRotation(Body41);
  }
  const double PoseAt38=FPlatformTime::Seconds();
  Pose(D);
  const double AirAt38=FPlatformTime::Seconds();
  UpdateAtmosphere(D);
  double T=FPlatformTime::Seconds();Step(D);StepGate=float((FPlatformTime::Seconds()-T)*1000);
  AdvanceDuel8(D);
  if(!PerfTitle&&(Test||Demo||Capture))CostLog38+=FString::Printf(TEXT("%d,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d\n"),Frame-1,Clock,
    (AirAt38-PoseAt38)*1000.,(T-AirAt38)*1000.,StepGate,Fires.Num(),Jets.Num(),Runout.Num(),Masonry.Num());
  if(Screen==EScreen::Run){
   bool TrackShot=Follow&&!Versus8&&!(Recall13&&Recall13->On)&&!InDanger()&&!Shots.IsEmpty()&&Shots.Last().Windup<=0;
   if(TrackShot){
    const auto& S=Shots.Last();Track=S.P;TrackingTool=S.Tool;
    TrackRot=S.V.Rotation();TrackRot.Pitch=FMath::Clamp(TrackRot.Pitch,-57.,58.);
    FlightFrames++;
   }
   Chase=FMath::FInterpTo(Chase,TrackShot?1.f:0.f,D,TrackShot?32.f:11.f);
   if(!Test&&!Demo&&!KeyTest){
    const bool RoomReview=Capture&&(Reel36?Phase==36:
      Frame>600&&((Frame-601)%150)>=35&&FParse::Param(FCommandLine::Get(),TEXT("ZeroReel35")));
    UGameplayStatics::SetGlobalTimeDilation(this,(RoomReview?.54f:TrackShot?(Capture?.42f:.28f):1.f)*Pace8());
   }
  }
  return;
 }
 if(Crushed){
  if(ImpactAge<5.f)AdvanceCity(D);
  AdvanceDuel8(D);
  TickImpactPose(D);
  if(Finale5.Active){
   Finale5.Tick(*this,D);
   UpdateAtmosphere(D);
   if(PC&&Finale5.Age>=3.26f)PC->bShowMouseCursor=!(Tape10&&Tape10->Playing);
   if(Cine10()&&!Finale5.Nonlethal&&Screen==EScreen::Results&&!Demo)
    UGameplayStatics::SetGlobalTimeDilation(this,FOrbit10::Pace(Flight10->On?Flight10->Age:0.f));
   else if(Fallen11&&Screen==EScreen::Run)UGameplayStatics::SetGlobalTimeDilation(this,Echo11->Pace(*this));
  }
 }else{
  if(Versus8&&Screen==EScreen::Results){
   // The rest of the street finishes falling behind the result.
   AdvanceCity(D);
   StepShots8(D,true);
   AdvanceDuel8(D);
  }else if(Screen==EScreen::Results&&Recall13&&Recall13->Done)AdvanceCity(D); // Skipped in the middle of a fall.
  Pose(D);
 }
}
