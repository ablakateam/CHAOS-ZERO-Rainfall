// Only included by the Shipping performance harness. No frame capture, automation
// actor or alternative movement path. PC->InputKey feeds Controls on the next tick.
namespace GamePerf5
{
static bool Isolated(const TCHAR* Cmd,const FString& Folder)
{
 int32 W=0,H=0,Q=0,Seed=0;
 for(const TCHAR* Flag:{TEXT("ZeroTitlePerf"),TEXT("ZeroAttractPerf5"),TEXT("ZeroStressPerf"),TEXT("ZeroLab"),
   TEXT("ZeroMovie"),TEXT("ZeroDemo"),TEXT("ZeroTest"),TEXT("ZeroKeys"),TEXT("ZeroFirst"),TEXT("ZeroUHD"),
   TEXT("UseFixedTimeStep"),TEXT("benchmark"),TEXT("fullscreen"),TEXT("NoRenderOffscreen"),
   TEXT("dx12"),TEXT("d3d12"),TEXT("vulkan"),TEXT("nullrhi")})
  if(FParse::Param(Cmd,Flag))return false;
 return FParse::Param(Cmd,TEXT("windowed"))&&FParse::Param(Cmd,TEXT("ForceRes"))&&
  !FCString::Stristr(Cmd,TEXT("-FPS="))&&!FCString::Stristr(Cmd,TEXT("-ExecCmds="))&&!FApp::UseFixedTimeStep()&&
  FParse::Value(Cmd,TEXT("ResX="),W)&&FParse::Value(Cmd,TEXT("ResY="),H)&&
  ((W==2560&&H==1440)||(W==3840&&H==2160&&FParse::Param(Cmd,TEXT("ZeroPerfEcho11"))))&& // 4K for ECHO only.
  FParse::Value(Cmd,TEXT("ZeroQuality="),Q)&&Q==2&&FParse::Value(Cmd,TEXT("ZeroSeed="),Seed)&&Seed==2099&&
  GDynamicRHI&&FCString::Stricmp(GDynamicRHI->GetName(),TEXT("D3D11"))==0&&
  FPaths::GetCleanFilename(FPaths::GetPath(Folder))==TEXT("Tests")&&
  IFileManager::Get().FileExists(*(Folder/TEXT("command.json")));
}

static void Set(AZeroRunner& G,FPerfTitle42& S,const FKey& K,bool Down)
{
 if(S.Held5.Contains(K)==Down)return;
 G.PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
  K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 if(Down)S.Held5.Add(K);else S.Held5.RemoveSingleSwap(K);
}

static void Route(AZeroRunner& G,FPerfTitle42& S,double T)
{
 // Two ten-second loops in the live district. Schedule by wall time, not frame number.
 const double P=T<10.?T:T-10.;
 Set(G,S,EKeys::W,P<4.2);
 Set(G,S,EKeys::S,P>=4.5&&P<8.1);
 Set(G,S,EKeys::LeftShift,P<3.|| (P>=4.5&&P<6.));
 Set(G,S,EKeys::D,P>=8.2&&P<8.8);
 Set(G,S,EKeys::A,P>=8.9&&P<9.5);
 Set(G,S,EKeys::SpaceBar,P>=1.1&&P<1.4);
 Set(G,S,EKeys::Two,P>=5.2&&P<5.5);
 Set(G,S,EKeys::One,P>=8.2&&P<8.5);
 Set(G,S,EKeys::LeftMouseButton,(P>=3.1&&P<3.9)||(P>=6.3&&P<7.2));
}

static bool Tick(AZeroRunner& G,FPerfTitle42& S,float Dt)
{
 if(S.Complete)return true;
 const double Now=FPlatformTime::Seconds();
 if(S.Step5==0){
  if(G.Opening36()||G.MenuSeconds<.5)return false;
  Set(G,S,EKeys::F,true);
  S.Step5=1;S.Start=Now;
  return false;
 }
 G.Controls(Dt);
 if(S.Step5==1){
  Set(G,S,EKeys::F,false);
  if(G.Screen==EScreen::Title&&Now-S.Start<2.)return false;
  if(G.Screen!=EScreen::Run||!G.Free){
   S.Complete=true;
   FFileHelper::SaveStringToFile(TEXT("FAIL Shipping gameplay did not enter free play from F"),*(G.Folder/TEXT("checks.txt")));
   FPlatformMisc::RequestExitWithStatus(false,1);
   return true;
  }
  S.Step5=2;S.Start=Now;
  S.Frames.Reserve(16384);
  G.Trace=TEXT("time,stage,frame_ms,game_ms,render_ms,gpu_ms,draws,fragments,shots,score,voices,particles,step_ms,x_cm,y_cm,z_cm,speed_cm_s,air,tool,launches,run\n");
  G.Trace.Reserve(2097152);
  return false;
 }
 const FVector Pos=G.GetActorLocation();
 const bool Running=G.Screen==EScreen::Run&&!G.Crushed;
 S.Stayed5&=Running;
 if(S.Step5==2){
  if(Now-S.Start<3.25)return false;
  S.Step5=3;S.Start=G.PerfLast=Now;S.Prev5=Pos;
  Route(G,S,0.);
  return false;
 }
 const double Elapsed=Now-S.Start;
 const double Ms=(Now-G.PerfLast)*1000.;
 G.PerfLast=Now;
 S.Frames.Add(Ms);
 S.Distance5+=FVector::Dist2D(S.Prev5,Pos);
 S.Prev5=Pos;
 const bool Air=G.GetCharacterMovement()->IsFalling();
 S.Jumped5|=Air&&G.GetVelocity().Z>80.;
 G.Trace+=FString::Printf(TEXT("%.6f,1,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%.4f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d\n"),
  Elapsed,Ms,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
  FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int(GNumDrawCallsRHI[0]),G.Bits.Num()+G.Masonry.Num(),
  G.Shots.Num(),G.Score,G.Voices.Num(),G.Plumes.Num(),G.StepGate,Pos.X,Pos.Y,Pos.Z,G.GetVelocity().Size2D(),
  int(Air),G.Tool,G.TotalShots,int(Running));
 if(Elapsed<20.){
  if(S.Stayed5)Route(G,S,Elapsed);
  return false;
 }
 S.Complete=true;
 while(!S.Held5.IsEmpty()){const FKey K=S.Held5.Last();Set(G,S,K,false);}
 auto* Settings=GEngine->GetGameUserSettings();
 float Scale=0,Normalized=0,Minimum=0,Maximum=0;
 Settings->GetResolutionScaleInformationEx(Normalized,Scale,Minimum,Maximum);
 const FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
 const bool Valid=S.Stayed5&&S.Jumped5&&S.Distance5>2000.&&G.Launches[0]>=2&&G.Launches[1]>=2&&
  !G.Test&&!G.Demo&&!G.Capture&&!G.SafetyProbe&&!G.City.IsEmpty()&&G.Quality==2&&G.Seed==2099&&
  Size==FIntPoint(2560,1440)&&FMath::IsNearlyEqual(Scale,85.f,.1f)&&!Settings->IsVSyncEnabled()&&
  Settings->GetFrameRateLimit()==0.f&&GEngine->GetMaxFPS()==0.f&&!FApp::UseFixedTimeStep();
 const double P95=S.Percentile(S.Frames,.95);
 FString Verdict=FString::Printf(TEXT("%s Shipping gameplay %dx%d after 3.25 s warmup, %.3f s, %d frames, cap %.2f, vsync %d\n"),
  Valid?TEXT("PASS"):TEXT("FAIL"),Size.X,Size.Y,Elapsed,S.Frames.Num(),Settings->GetFrameRateLimit(),int(Settings->IsVSyncEnabled()));
 Verdict+=FString::Printf(TEXT("D3D11 scale %.2f%% quality %d seed %d, no capture, input F, distance %.1f cm, jump %d, releases %d/%d, district %d, stayed %d\n"),
  Scale,G.Quality,G.Seed,S.Distance5,int(S.Jumped5),G.Launches[0],G.Launches[1],G.City.Num(),int(S.Stayed5));
 Verdict+=FString::Printf(TEXT("p95 ms frame %.5f, 16.7 ms budget %s\n"),P95,P95<=16.7?TEXT("met"):TEXT("missed"));
 Verdict+=FPerfTitle42::Visual5(G);
 const bool Saved=FFileHelper::SaveStringToFile(G.Trace,*(G.Folder/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
  FFileHelper::SaveStringToFile(Verdict,*(G.Folder/TEXT("checks.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FPlatformMisc::RequestExitWithStatus(false,Saved&&Valid?0:1);
 return true;
}
}
