// Opt-in shipping Movie QA. Inputs run through the actor's normal Tick and Controls.
// No alternate render camera, pose injection, direct Crush call or replay clock.
namespace PersonaReel40
{
constexpr int Spawn=144, First=234, Items=280, SlotFrames=54;
constexpr int Third=Items+4*SlotFrames, InspectStart=520, DropStart=560, Retry=635;
static bool Route41(){return FParse::Param(FCommandLine::Get(),TEXT("ZeroMotion41"));}
static int Length(bool Portrait){return Portrait?Spawn+60:Route41()?360:660;}
#include "Exposure41.inl"

// The label describes the schedule. The other columns record actual state at
// screenshot delivery, indexed exactly like frame_XXXXX and lens38.csv.
static bool Release40(){return FParse::Param(FCommandLine::Get(),TEXT("ZeroReleases40"));}
static const TCHAR* Plan(int N)
{
 if(N<Spawn)return TEXT("nova_turn");
 if(N<168)return TEXT("spawn");
 if(N<184)return TEXT("run");
 if(N<First)return TEXT("jump_land");
 if(N<Items)return TEXT("look_down");
 if(Release40()){
  static const TCHAR* Takes[]={TEXT("release_0"),TEXT("release_1"),TEXT("release_2"),TEXT("release_3")};
  return Takes[FMath::Min((N-Items)/90,3)];
 }
 if(N<Third){
  static const TCHAR* Slots[]={TEXT("fp_0"),TEXT("fp_1"),TEXT("fp_2"),TEXT("fp_3")};
  return Slots[(N-Items)/SlotFrames];
 }
 if(N<InspectStart)return TEXT("third_hold");
 if(N<DropStart)return TEXT("orbit");
 if(N<Retry)return TEXT("slab_fall");
 return TEXT("retry");
}

static void Record(AZeroRunner& G)
{
 const int N=G.Frame-1;
 LogExposure41(G,N);
 const FVector P=G.GetActorLocation(),V=G.GetVelocity();
 const auto* Piece=G.Wear.IsValidIndex(3+G.Tool)?G.Wear[3+G.Tool].Get():nullptr;
 FString Line;
 if(N==0)Line=TEXT("frame,plan,clock_s,screen,row,nova,model,visible,first,inspect,tool,item_visible,charging,power,airborne,x_cm,y_cm,z_cm,speed_xy_cm_s,vz_cm_s,yaw_deg,pitch_deg,crushed,crush_contacts,hip_drop_cm,limb_travel_cm,supports,active_bodies\n");
 Line+=FString::Printf(TEXT("%d,%s,%.5f,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%.4f,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%.3f,%.3f,%d,%d\n"),
  N,Route41()?TEXT("motion41"):Plan(N),G.Clock,int(G.Screen),G.Row,int(G.HasNovaMesh()),*GetNameSafe(G.PresentedBody()->GetSkinnedAsset()),int(G.PresentedBody()->IsVisible()),
  int(G.InFirst()),int(G.Inspect),G.Tool,int(Piece&&!Piece->IsHidden()),int(G.Charging),G.Power,
  int(G.GetCharacterMovement()->IsFalling()),P.X,P.Y,P.Z,V.Size2D(),V.Z,G.GetActorRotation().Yaw,G.Look.Pitch,
  int(G.Crushed),G.CrushContacts,G.ImpactDrop,G.ImpactMotion,G.ImpactContacts,G.Masonry.Num());
 // Publish once after the last exposure. A transient read of the live file
 // used to lose an entire CSV row on platforms with exclusive file handles.
 G.CastLog40+=Line;
 ++G.CastRows40;
}

template<class CheckFn,class NextFn,class SaveFn>
static void Tick(AZeroRunner& G,float Dt,bool Portrait,CheckFn Check,NextFn Next,SaveFn Save)
{
 if(!G.Frame||G.Phase>91)return;
 if(G.Phase==91){
  if(G.Wait>.8f){Next(92);FPlatformMisc::RequestExitWithStatus(false,G.Failures?1:0);}
  return;
 }
 if(G.Phase==90){
  UGameViewportClient::OnScreenshotCaptured().Remove(G.FilmHandle);
  G.FilmHandle.Reset();
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(&G,EAudioRecordingExportType::WavFile,TEXT("LiveMix"),G.Folder);
  for(auto Pair:{TPair<FString,FString*>(TEXT("actions41.csv"),&G.Actions41),TPair<FString,FString*>(TEXT("objects41.csv"),&G.Objects41),TPair<FString,FString*>(TEXT("joints41.csv"),&G.JointStages41)}){
   if(!Pair.Value->IsEmpty())Check(FFileHelper::SaveStringToFile(*Pair.Value,*(G.Folder/Pair.Key),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),FString(TEXT("Wrote "))+Pair.Key);
  }
  Check(G.CastRows40==Length(Portrait)&&FFileHelper::SaveStringToFile(G.CastLog40,*(G.Folder/TEXT("cast40.csv")),
         FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),
        FString::Printf(TEXT("Committed %d persona rows"),G.CastRows40));
  Check(G.Frame==Length(Portrait)&&G.FilmFrames==G.Frame,
        FString::Printf(TEXT("Persona frames %d written of %d scheduled"),G.FilmFrames,Length(Portrait)));
  Check(FMath::Abs(G.Clock-2.4f-(G.Frame+1)/30.f)<.05f&&FMath::Abs(Dt-1.f/30.f)<.0001f,
        FString::Printf(TEXT("Fixed 30 Hz simulation, end %.5f s"),G.Clock));
  if(G.NativeBody){
   Check(!G.NativePoseTrace.IsEmpty()&&!G.BodyPose->IsVisible()&&G.NativeBody->IsVisible(),
         TEXT("Only the native Nova mesh is presented, with exposed bone transforms recorded"));
   G.Report+=TEXT("native41.csv and poses37.csv sample visible Nova. Impact diagnostics use native physics bodies. q_poses37.csv, joints41.csv and grip targets describe hidden Q.\n");
  }
  Check(!G.LensTrace38.IsEmpty()&&!G.PoseIndex38.IsEmpty(),TEXT("Camera and gameplay pose records present"));
  G.Report+=FString::Printf(TEXT("Checks %d   failures %d   frames captured %d\n"),G.Checks,G.Failures,G.FilmFrames);
  Save();Next(91);return;
 }

 const int N=G.Frame-1;
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroMatrix41"))){
  Matrix41(G,Dt,N,Check,Next);
  return;
 }
 if(Route41()){
  Motion41(G,Dt,N,Check,Next);
  return;
 }
 const auto CheckNova=[&](){
  Check(G.HasNovaMesh()&&G.PresentedBody()->IsVisible()&&!G.GetMesh()->GetSkinnedAsset(),
        FString::Printf(TEXT("Frame %d expected SK_Nova40, component %s visible %d"),N,*GetNameSafe(G.PresentedBody()->GetSkinnedAsset()),int(G.PresentedBody()->IsVisible())));
 };
 if(N==0){
  Next(1);
  UAudioMixerBlueprintLibrary::StartRecordingOutput(&G,24);
  G.Report+=FString::Printf(TEXT("Persona40 at 30 Hz, seed %d preset %d, planned frames 0..%d. See cast40.csv for actual states.\n"),
                            G.Seed,G.Quality,Length(Portrait)-1);
  G.Report+=TEXT("Screen codes 0 title, 1 run, 2 pause, 3 options, 4 results. Frame numbers start at 0.\n");
  Check(G.Screen==EScreen::Title&&G.MenuActive&&!G.Opening36()&&G.Rows()==G.StopRow(AZeroRunner::Stops11)&&G.Row==0,TEXT("Live Nova title with Play selected"));
  CheckNova();
 }
 if(N<Spawn){
  if(N==87){
   Check(G.Screen==EScreen::Title&&G.MenuActive&&G.Row==0,TEXT("Title keeps Play selected during turn"));
   CheckNova();
   G.Stamp=float(G.GetActorRotation().Yaw);
  }
  if(N==140){
   const double Angle=FMath::Abs(FMath::FindDeltaAngleDegrees(double(G.Stamp),G.GetActorRotation().Yaw));
   Check(Angle>18.&&Angle<22.,FString::Printf(TEXT("Nova title turn %.2f degrees in 53 ticks"),Angle));
  }
  return;
 }

 if(N==Spawn){
  Next(2);
  // Same free-roam entry used by the title F shortcut.
  G.Free=true;G.Start(G.Seed);
 }
 // AZeroRunner normally skips Controls during automated captures. Dispatch it
 // exactly once, then queue the next controller sample as in InputProof.
 if(G.Screen==EScreen::Run||G.Screen==EScreen::Results)G.Controls(Dt);
 const auto Key=[&](FKey K,bool Down=true){
  G.PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
                K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 if(N==Spawn+14){
  CheckNova();
  Check(G.Screen==EScreen::Run&&G.Free&&!G.InFirst()&&!G.MenuActive,TEXT("Nova third-person free roam"));
 }
 if(N<First){
  G.Look.Pitch=-19.*FMath::SmoothStep(148.,178.,double(N));
  if(N==167){Key(EKeys::W);Key(EKeys::LeftShift);}
  if(N==183){
   Check(G.GetVelocity().Size2D()>410.&&FVector::Dist2D(G.GetActorLocation(),G.Home)>120.,
         FString::Printf(TEXT("Sprint %.1f cm/s"),G.GetVelocity().Size2D()));
   Key(EKeys::SpaceBar);
  }
  if(N==190){
   Key(EKeys::SpaceBar,false);
   Check(G.GetCharacterMovement()->IsFalling()&&G.GetVelocity().Z>0,TEXT("Jump ascending"));
  }
  if(N==211){Key(EKeys::W,false);Key(EKeys::LeftShift,false);}
  if(N==231)Check(G.GetCharacterMovement()->IsMovingOnGround(),TEXT("Runner landed on pavement"));
  if(N==First-1){Key(G.PerspectiveKey());Key(EKeys::H);}
 }else if(N<Items){
  const double T=N-First;
  if(N==First){Next(3);Key(G.PerspectiveKey(),false);Key(EKeys::H,false);}
  G.Look.Pitch=-19.-67.*FMath::SmoothStep(0.,15.,T)+78.*FMath::SmoothStep(25.,45.,T);
  if(N==First+20){
   CheckNova();
   Check(G.InFirst()&&G.Clean&&G.Look.Pitch<-83.,TEXT("First-person downward view with HUD hidden"));
  }
 }else if(Release40()){
  // A separate replay follows four uninterrupted uses, retaining the old
  // cancellation sequence and held-out third-person range for regression.
  const int Slot=FMath::Min((N-Items)/90,3),K=N-Items-90*Slot;
  const FKey Number[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
  if(K==0)Key(Number[Slot]);
  if(K==2)Key(Number[Slot],false);
  if(K==12)Key(EKeys::LeftMouseButton);
  if(K==52){
   Check(G.InFirst()&&G.Tool==Slot&&G.Charging&&G.Power>.9f,
    FString::Printf(TEXT("Frame %d full hold for slot %d"),N,Slot));
   Key(EKeys::LeftMouseButton,false);
  }
  if(K==69){
   CheckNova();
   Check(!G.Charging&&G.TotalShots==Slot+1&&G.Launches[Slot]==1,
         FString::Printf(TEXT("Frame %d release slot %d, event count %d"),N,Slot,G.Launches[Slot]));
  }
  if(N==658)Check(G.TotalShots==4&&!G.Crushed,TEXT("All four releases reached gameplay"));
 }else if(N<Third){
  const int Slot=(N-Items)/SlotFrames,K=(N-Items)%SlotFrames;
  const FKey Number[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
  if(K==0)Key(Number[Slot]);
  if(K==2)Key(Number[Slot],false);
  if(K==12)Key(EKeys::LeftMouseButton);
  if(K==49){
   const auto* Piece=G.Wear[3+Slot].Get();
   Check(G.InFirst()&&G.Tool==Slot&&G.Charging&&G.Power>.9f&&Piece&&!Piece->IsHidden(),
         FString::Printf(TEXT("Frame %d first-person item %d visible, held state %.3f"),N,Slot,G.Power));
   if(Slot<3)Key(EKeys::RightMouseButton);
  }
  if(K==51&&Slot<3){Key(EKeys::LeftMouseButton,false);Key(EKeys::RightMouseButton,false);}
  if(N==Third-1)Key(G.PerspectiveKey());
 }else if(N<DropStart){
  if(N==Third)Key(G.PerspectiveKey(),false);
  if(N==Third+9){
   CheckNova();
   Check(!G.InFirst()&&G.Tool==3&&G.Charging&&G.Power>.9f,TEXT("Third-person handoff preserves held state"));
  }
  if(N==Third+16)Key(EKeys::RightMouseButton);
  if(N==Third+18){Key(EKeys::LeftMouseButton,false);Key(EKeys::RightMouseButton,false);}
  if(N==InspectStart-1)Key(EKeys::LeftAlt);
  if(G.Inspect){
   G.Turn=float(182.*FMath::SmoothStep(0.,32.,double(N-InspectStart)));
   G.OrbitPitch=-5.f;
  }
  if(N==552){
   Check(G.Inspect&&!G.Charging&&G.Shots.IsEmpty()&&G.TotalShots==0,TEXT("Inspect orbit after cancellation, no launches"));
   Key(EKeys::LeftAlt,false);
  }
  if(N==557){Key(EKeys::H);}
  if(N==559)Key(EKeys::H,false);
 }else{
  if(N==DropStart){
   Next(16);
   Check(!G.Inspect&&!G.Clean&&G.Screen==EScreen::Run&&G.GetCharacterMovement()->IsMovingOnGround(),
         TEXT("Third-person gameplay before falling slab"));
   // Reuse the existing physical proof fixture. Only a live collision may end the round.
   const bool Glancing=FParse::Param(FCommandLine::Get(),TEXT("ZeroGlancing41"));
   const bool Mirror=FParse::Param(FCommandLine::Get(),TEXT("ZeroMirror41"));
   const double Sign41=Mirror?-1.:1.;
   G.Debris("Cube","Masonry",G.GetActorLocation()+FVector(0,Glancing?57.*Sign41:0.,515),{126,156,63},
            FRotator(0,Glancing?12.*Sign41:0.,0),{0,Glancing?18.*Sign41:0.,-580},true);
   if(Glancing)G.Debris("Cube","Masonry",G.GetActorLocation()+FVector(60.,110.*Sign41,655.),{86,102,56},
                         FRotator(0,-11.*Sign41,0),{0,-51.*Sign41,-530},true);
  }
  if(N==Retry-1){
   CheckNova();
   Check(G.Crushed&&G.Screen==EScreen::Results&&G.CrushContacts==1,TEXT("Single falling slab contact reached results"));
   Check(G.ImpactDrop>30&&G.ImpactMotion>32&&G.ImpactContacts>=2&&G.ImpactFloorError<4&&G.ImpactVisible>0,
    FString::Printf(TEXT("Fall hip drop %.2f cm, travel %.2f cm, supports %d, floor error %.2f cm, sight lines %d"),
                    G.ImpactDrop,G.ImpactMotion,G.ImpactContacts,G.ImpactFloorError,G.ImpactVisible));
   Check(G.ImpactGuard40&&G.ImpactFace40>=-.5,FString::Printf(TEXT("Settled hip, knee and ankle proxy clearance from slab %.3f cm, guarding %d"),G.ImpactFace40,int(G.ImpactGuard40)));
   Check(G.ImpactSamples40>=20&&G.ImpactMinimum40>=-.5,FString::Printf(TEXT("Folded slab proxy clearance %.3f cm over %d frames"),G.ImpactMinimum40,G.ImpactSamples40));
   Check(G.ImpactSpread40<88.,FString::Printf(TEXT("Settled angle between thighs %.2f deg"),G.ImpactSpread40));
   Key(EKeys::R);
  }
  if(N==Retry){Next(2);Key(EKeys::R,false);}
  if(N==Retry+14){
   CheckNova();
   Check(!G.Crushed&&G.Screen==EScreen::Run&&G.Free&&G.GetCharacterMovement()->IsMovingOnGround()&&
         G.CrushContacts==0&&G.Masonry.IsEmpty()&&G.Ammo==G.Budget&&FVector::Dist2D(G.GetActorLocation(),G.Home)<1.,
         TEXT("Retry restores free roam, spawn, inventory and movement"));
  }
 }
}
}
