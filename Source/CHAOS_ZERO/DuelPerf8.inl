// Only included by the Shipping performance harness. A live duel from the title
// row to the results, round after round, with the scripted player of Pilot8.cpp.
// No capture, no fixed step. Menus and the next round go through real key events.
namespace DuelPerf8
{
static bool Tick(AZeroRunner& G,FPerfTitle42& S,float Dt)
{
 if(S.Complete)return true;
 const double Now=FPlatformTime::Seconds();
 const auto Quit=[&](const FString& Why){
  S.Complete=true;
  FFileHelper::SaveStringToFile(TEXT("FAIL Shipping duel ")+Why,*(G.Folder/TEXT("checks.txt")));
  FPlatformMisc::RequestExitWithStatus(false,1);
  return true;
 };
 if(S.Step5==0){
  if(G.Opening36()||G.MenuSeconds<.5)return false;
  if(!G.Rival8)return Quit(TEXT("has no opponent assets"));
  G.Row=FParse::Param(FCommandLine::Get(),TEXT("ZeroPerfEcho11"))?0:1; // ECHO or DUEL.
  GamePerf5::Set(G,S,EKeys::Enter,true);
  S.Step5=1;S.Start=Now;
  return false;
 }
 if(S.Step5==1){
  G.Controls(Dt);
  GamePerf5::Set(G,S,EKeys::Enter,false);
  if(G.Screen==EScreen::Title&&Now-S.Start<2.)return false;
  if(G.Screen!=EScreen::Run||!G.Versus8||!G.Duel8)return Quit(TEXT("did not start from the title"));
  S.Step5=2;S.Start=G.PerfLast=Now;
  S.Span8=90.;
  FParse::Value(FCommandLine::Get(),TEXT("ZeroDuelSeconds="),S.Span8);
  S.Span8=FMath::Clamp(S.Span8,30.,900.);
  S.Frames.Reserve(262144);
  G.Trace=TEXT("time,stage,frame_ms,game_ms,render_ms,gpu_ms,draws,fragments,shots,score,voices,particles,step_ms,screen,duel,round,clock_s,crushed,masonry,runout,ruins,bits,fires,objects,process_mib\n");
  G.Trace.Reserve(16777216);
  return false;
 }
 // Who owns the input this frame.
 const bool Fighting=G.Screen==EScreen::Run&&G.Duel8&&G.Duel8->Stage==EStage8::Fight&&!G.Crushed;
 const bool Over=G.Screen==EScreen::Results;
 if(Fighting)G.Pilot8(Dt,int32((Now-S.Start)*30.));
 else{
  G.Controls(Dt);
  S.Rest8=Over?S.Rest8+Dt:0.f;
  GamePerf5::Set(G,S,EKeys::R,Over&&S.Rest8>3.f&&S.Rest8<3.2f);
  if(S.Rest8>4.f)S.Rest8=0.f;
 }
 if(Over&&!S.Over8){
  ++S.Rounds8;
  if(G.Duel8&&G.Duel8->Winner>=0&&G.Duel8->Winner<2)++S.Won8[G.Duel8->Winner];
 }
 S.Over8=Over;
 S.Throws8=FMath::Max(S.Throws8,G.Rival8->Throws);
 const double Elapsed=Now-S.Start,Ms=(Now-G.PerfLast)*1000.;
 G.PerfLast=Now;
 S.Frames.Add(Ms);
 // Counting objects and memory is slow. Once a second is enough for a leak.
 if(Now-S.Sample8>1.){
  S.Sample8=Now;
  S.Objects8=GUObjectArray.GetObjectArrayNumMinusAvailable();
  S.Memory8=int32(FPlatformMemory::GetStats().UsedPhysical>>20);
 }
 G.Trace+=FString::Printf(TEXT("%.6f,1,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%.4f,%d,%d,%d,%.2f,%d,%d,%d,%d,%d,%d,%d,%d\n"),
  Elapsed,Ms,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
  FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int(GNumDrawCallsRHI[0]),G.Bits.Num()+G.Masonry.Num(),
  G.Shots.Num(),G.Score,G.Voices.Num(),G.Plumes.Num(),G.StepGate,int(G.Screen),G.Duel8?int(G.Duel8->Stage):-1,
  G.Duel8?G.Duel8->Round:0,G.Duel8?G.Duel8->Clock:0.f,int(G.Crushed),G.Masonry.Num(),G.Runout.Num(),G.Ruins.Num(),
  G.Bits.Num(),G.Fires.Num(),S.Objects8,S.Memory8);
 if(G.Screen==EScreen::Title||G.Screen==EScreen::Pause||G.Screen==EScreen::Options)return Quit(TEXT("left the match"));
 if(Elapsed<S.Span8)return false;
 S.Complete=true;
 while(!S.Held5.IsEmpty()){const FKey K=S.Held5.Last();GamePerf5::Set(G,S,K,false);}
 auto* Settings=GEngine->GetGameUserSettings();
 float Scale=0,Normalized=0,Minimum=0,Maximum=0;
 Settings->GetResolutionScaleInformationEx(Normalized,Scale,Minimum,Maximum);
 const FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
 const bool Valid=S.Rounds8>=2&&G.TotalShots>=4&&S.Throws8>=2&&!G.Test&&!G.Demo&&!G.Capture&&!G.SafetyProbe&&
  G.Quality==2&&(Size==FIntPoint(2560,1440)||(Size==FIntPoint(3840,2160)&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPerfEcho11"))))&&!Settings->IsVSyncEnabled()&&
  Settings->GetFrameRateLimit()==0.f&&GEngine->GetMaxFPS()==0.f&&!FApp::UseFixedTimeStep();
 const double P95=S.Percentile(S.Frames,.95);
 FString Verdict=FString::Printf(TEXT("%s Shipping duel %dx%d, %.3f s, %d frames, cap %.2f, vsync %d\n"),
  Valid?TEXT("PASS"):TEXT("FAIL"),Size.X,Size.Y,Elapsed,S.Frames.Num(),Settings->GetFrameRateLimit(),int(Settings->IsVSyncEnabled()));
 Verdict+=FString::Printf(TEXT("D3D11 scale %.2f%% quality %d seed %d level %d, no capture, rounds finished %d (player %d, AXIOM %d), player shots %d, AXIOM shots in one round up to %d\n"),
  Scale,G.Quality,G.Seed,G.RivalLevel8,S.Rounds8,S.Won8[0],S.Won8[1],G.TotalShots,S.Throws8);
 Verdict+=FString::Printf(TEXT("p95 ms frame %.5f, 16.7 ms budget %s\n"),P95,P95<=16.7?TEXT("met"):TEXT("missed"));
 Verdict+=FPerfTitle42::Visual5(G);
 const bool Saved=FFileHelper::SaveStringToFile(G.Trace,*(G.Folder/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
  FFileHelper::SaveStringToFile(Verdict,*(G.Folder/TEXT("checks.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FPlatformMisc::RequestExitWithStatus(false,Saved&&Valid?0:1);
 return true;
}
}
