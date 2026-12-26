// Included only in the Shipping performance entry point. Keep the production
// renderer and physics tick, never the Development automation or capture routes.
namespace Stress43
{
static bool Isolated(const TCHAR* Cmd,const FString& Folder)
{
 int32 Width=0,Height=0,Quality=0,Seed=0;
 for(const TCHAR* Other:{TEXT("ZeroTitlePerf"),TEXT("ZeroAttractPerf5"),TEXT("ZeroGamePerf"),TEXT("ZeroTest"),TEXT("ZeroDemo"),TEXT("ZeroMovie"),
    TEXT("ZeroKeys"),TEXT("ZeroFirst"),TEXT("ZeroUHD"),TEXT("UseFixedTimeStep"),TEXT("fullscreen"),
    TEXT("NoRenderOffscreen"),TEXT("dx12"),TEXT("d3d12"),TEXT("vulkan"),TEXT("nullrhi")})
  if(FParse::Param(Cmd,Other))return false;
 return FParse::Param(Cmd,TEXT("windowed"))&&FParse::Param(Cmd,TEXT("ForceRes"))&&
  !FCString::Stristr(Cmd,TEXT("-FPS="))&&!FApp::UseFixedTimeStep()&&
  FParse::Value(Cmd,TEXT("ResX="),Width)&&Width==1920&&FParse::Value(Cmd,TEXT("ResY="),Height)&&Height==1080&&
  FParse::Value(Cmd,TEXT("ZeroQuality="),Quality)&&Quality==2&&FParse::Value(Cmd,TEXT("ZeroSeed="),Seed)&&Seed==2099&&
  GDynamicRHI&&FCString::Stricmp(GDynamicRHI->GetName(),TEXT("D3D11"))==0&&
  FPaths::GetCleanFilename(FPaths::GetPath(Folder))==TEXT("Tests")&&
  IFileManager::Get().FileExists(*(Folder/TEXT("command.json")));
}

// Use the same stage number and counters as Proof.cpp phases 16 and 19.
// This isolated probe omits the earlier traversal and fixture exercises.
static bool Tick(AZeroRunner& G,FPerfTitle42& S)
{
 if(S.Complete)return true;
 const double Now=FPlatformTime::Seconds();
 auto* Settings=GEngine->GetGameUserSettings();
 if(!G.Phase){
  // Apply() initially uncaps the title probe. Restore the gameplay cap
  // before warming the actual district or collecting any frame samples.
  Settings->SetFrameRateLimit(60.f);
  GEngine->SetMaxFPS(60.f);
  G.Free=true;
  G.Start(2099);
  G.Trace=TEXT("time,stage,frame_ms,game_ms,render_ms,gpu_ms,draws,fragments,shots,score,voices,particles,step_ms,phase\n");
  G.Trace.Reserve(524288);
  G.Phase=1;
  S.Start=G.Clock;
  return false;
 }
 const double Elapsed=G.Clock-S.Start;
 if(G.Phase==1){
  if(Elapsed<3.25)return false;
  G.Debris("Cube","Masonry",G.GetActorLocation()+FVector(0,0,515),{126,156,63},
           FRotator::ZeroRotator,{0,0,-580},true);
  G.Phase=16;
  S.Start=G.Clock;
  G.PerfLast=Now;
  return false;
 }
 const double Ms=(Now-G.PerfLast)*1000.;
 G.PerfLast=Now;
 const double GameMs=FPlatformTime::ToMilliseconds(GGameThreadTime);
 S.Game.Add(GameMs);
 // The budget has always been the mean of the whole run. A longer quiet tail flatters it, so the heavy
 // part is printed beside it. H912 (R9): 3.41 ms.
 static TArray<double> Heavy;
 if(G.Phase==19&&Elapsed<=24.)Heavy.Add(GameMs);
 G.Trace+=FString::Printf(TEXT("%.4f,4,%.3f,%.5f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.4f,%d\n"),
  G.Clock,Ms,GameMs,FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
  int(GNumDrawCallsRHI[0]),G.Bits.Num()+G.Masonry.Num(),G.Shots.Num(),G.Score,G.Voices.Num(),G.Plumes.Num(),G.StepGate,G.Phase);
 if(G.Phase==16){
  if(Elapsed<=2.32)return false;
  S.ImpactOK=G.Crushed&&G.Screen==EScreen::Results&&G.CrushContacts==1;
  G.Report=FString::Printf(TEXT("%s Single slab impact, %d contacts, %.3f s, %d frames\n"),
    S.ImpactOK?TEXT("PASS"):TEXT("FAIL"),G.CrushContacts,Elapsed,S.Game.Num());
  G.Start(2099);
  G.SafetyProbe=true;
  for(int J=0;J<G.City.Num();++J)G.QueueSection(J,0.f);
  G.Phase=19;
  S.Start=G.Clock;
  return false;
 }
 int Down=0;
 for(const auto& Section:G.City)if(Section.Down)++Down;
 const bool Settled=Down==G.City.Num()&&G.Masonry.IsEmpty()&&G.Runout.IsEmpty();
 // The same limit as in Proof.cpp. All 71 sections at once need 24 to 45 s to come to rest since R13 breaks
 // them into half as many pieces again.
 if(Elapsed<=60.&&(Elapsed<=15.||!Settled))return false;
 S.Complete=true;
 const FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
 float Scale=0,Normalized=0,Minimum=0,Maximum=0;
 Settings->GetResolutionScaleInformationEx(Normalized,Scale,Minimum,Maximum);
 const bool Valid=S.ImpactOK&&Settled&&Down>0&&G.Towers==G.TowerCount&&G.Towers>0&&G.PeakFalls>0&&G.PeakFalls<=Rigid13::Falls(G)&&
  !G.Crushed&&G.Screen==EScreen::Run&&G.Test&&G.SafetyProbe&&!G.Capture&&!G.Demo&&
  G.Quality==2&&G.Seed==2099&&Size==FIntPoint(1920,1080)&&!Settings->IsVSyncEnabled()&&
  FMath::IsNearlyEqual(Scale,85.f,.1f)&&Settings->GetFrameRateLimit()==60.f&&S.Game.Num()>0;
 double Total=0.;
 for(double Value:S.Game)Total+=Value;
 const double Mean=Total/S.Game.Num();
 double Hard=0.;
 for(double Value:Heavy)Hard+=Value;
 Hard/=FMath::Max(1,Heavy.Num());
 G.Report+=FString::Printf(TEXT("%s Shipping district stress, %d/%d sections, %d/%d towers, peak %d, %d in transit, %.3f s\n"),
  Valid?TEXT("PASS"):TEXT("FAIL"),Down,G.City.Num(),G.Towers,G.TowerCount,G.PeakFalls,G.Masonry.Num()+G.Runout.Num(),Elapsed);
 G.Report+=FString::Printf(TEXT("D3D11 %dx%d scale %.2f%% quality %d seed %d cap %.1f vsync %d, no capture\n"),
  Size.X,Size.Y,Scale,G.Quality,G.Seed,Settings->GetFrameRateLimit(),int(Settings->IsVSyncEnabled()));
 G.Report+=FString::Printf(TEXT("Stage 4 game thread %d frames, mean %.5f ms, p95 %.5f ms, budget 3.5 ms %s, first 24 s of the district mean %.5f ms\n"),
  S.Game.Num(),Mean,S.Percentile(S.Game,.95),Mean<=3.5?TEXT("met"):TEXT("exceeded"),Hard);
 G.Report+=TEXT("Isolated impact and district phases after 3.25 s warmup. Q41StressQ used the full preceding route.\n");
 G.Report+=FString::Printf(TEXT("District sound events %d peak requested voices %d asset errors %d immediate repeats %d\n"),
  int(G.Event42),int(G.PeakSounds),int(G.Failures42),int(G.Repeat42));
 G.Report+=FPerfTitle42::Visual5(G);
 const bool Saved=FFileHelper::SaveStringToFile(G.Trace,*(G.Folder/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
  FFileHelper::SaveStringToFile(G.Report,*(G.Folder/TEXT("checks.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FPlatformMisc::RequestExitWithStatus(false,Saved&&Valid?0:1);
 return true;
}
}
