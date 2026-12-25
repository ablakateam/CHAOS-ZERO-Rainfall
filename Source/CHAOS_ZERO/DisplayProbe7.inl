// Shipping measurement of internal resolution changes. No monitor changes,
// synthetic OS events, screenshot readbacks or interactive command channel.
#if UE_BUILD_SHIPPING || UE_BUILD_DEVELOPMENT
static void ReportProbe7(const TCHAR* Status)
{
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Display/Display.log");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    const auto Size = ZeroDisplay::ActualMode().Size;
    const auto Row = FString::Printf(TEXT("%s|ScaleProbe7|%s|output=%dx%d\n"),
        *FDateTime::UtcNow().ToIso8601(), Status, Size.Width, Size.Height);
    FFileHelper::SaveStringToFile(Row, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(), FILEWRITE_Append);
}
#endif

bool AZeroRunner::BeginScaleProbe7()
{
    const TCHAR* Cmd = FCommandLine::Get();
#if UE_BUILD_DEVELOPMENT
    if (!FParse::Param(Cmd, TEXT("ZeroMemoryProbe7"))) return true;
#else
    if (!FParse::Param(Cmd, TEXT("ZeroScaleProbe7"))) return true;
#endif
#if UE_BUILD_SHIPPING || UE_BUILD_DEVELOPMENT
    FString Profile, Set7;
    const bool HasSet = FParse::Value(Cmd, TEXT("ZeroScaleSet7="), Set7);
    int32 W = 0, H = 0, Level7 = 0, FixedSeed = 0;
    ScaleProbe7 = (!HasSet || Set7 == TEXT("Base") || Set7 == TEXT("Full") || Set7 == TEXT("Owner"))
        && !PerfTitle && ZeroDisplay::Offscreen7()
        && FParse::Param(Cmd, TEXT("windowed")) && FParse::Param(Cmd, TEXT("ForceRes"))
        && FParse::Param(Cmd, TEXT("unattended")) && FParse::Param(Cmd, TEXT("d3d11"))
        && !FParse::Param(Cmd, TEXT("fullscreen")) && !FParse::Param(Cmd, TEXT("NoRenderOffscreen"))
        && !FParse::Param(Cmd, TEXT("ZeroBoot")) && !FApp::UseFixedTimeStep()
        && GDynamicRHI && GDynamicRHI->GetInterfaceType() == ERHIInterfaceType::D3D11
        && FParse::Value(Cmd, TEXT("ResX="), W) && FParse::Value(Cmd, TEXT("ResY="), H)
        && ((W == 3840 && H == 2160) || (W == 1600 && H == 900))
        && FParse::Value(Cmd, TEXT("ZeroQuality="), Level7) && Level7 == 2
        && FParse::Value(Cmd, TEXT("ZeroSeed="), FixedSeed) && FixedSeed == 2099
        && FParse::Value(Cmd, TEXT("ZeroDir="), Folder) && !Folder.IsEmpty()
        && FParse::Value(Cmd, TEXT("UserDir="), Profile) && !Profile.IsEmpty()
        && FPaths::IsSamePath(Profile, Folder / TEXT("Profile"))
        && FPaths::GetCleanFilename(FPaths::GetPath(Folder)) == TEXT("Tests")
        && IFileManager::Get().FileExists(*(Folder / TEXT("command.json")))
        && !IFileManager::Get().FileExists(*(Folder / TEXT("checks.txt")))
        && !IFileManager::Get().FileExists(*(Folder / TEXT("display7.csv")))
        && !IFileManager::Get().FileExists(*(Folder / TEXT("rhi7.csv")))
        && !IFileManager::Get().FileExists(*(Folder / TEXT("frames.csv")));
    if (ScaleProbe7)
    {
        ReportProbe7(TEXT("accepted"));
        GEngine->bSmoothFrameRate = false;
        GEngine->SetMaxFPS(0.f);
        return true;
    }
    ReportProbe7(TEXT("invalid-arguments"));
#endif
    FPlatformMisc::RequestExitWithStatus(false, 2);
    return false;
}

bool AZeroRunner::TickScaleProbe7(float Dt)
{
#if UE_BUILD_SHIPPING || UE_BUILD_DEVELOPMENT
    using namespace ZeroDisplay;
    if (!DisplaySession)
    {
        ReportProbe7(TEXT("no-session"));
        FPlatformMisc::RequestExitWithStatus(false, 2);
        return true;
    }
    auto& S = *DisplaySession;
    if (S.Ended) return true;
    const double Now = FPlatformTime::Seconds();
    const int64 Ticks = Counter7();
    const auto Key = [this](FKey K, bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0),
            K, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
    };
    if (S.FirstLog)
    {
        S.FirstLog = false;
        S.Events = TEXT("qpc,phase,step,render_h,output_w,output_h,event,scale_pct,swap_changed,resized,local_bytes,texture_bytes,qpc_hz,quality,swap_observed,budget_bytes,streaming_bytes,nonstreaming_bytes,pool_bytes,internal_h,actual_w,actual_h\n");
        S.Frames = TEXT("qpc,phase,step,render_h,elapsed_s,frame_ms,game_ms,render_ms,gpu_ms,video,running,speed_cm_s\n");
        S.MemoryTrace = TEXT("qpc,phase,step,render_h,local_bytes,budget_bytes,texture_bytes,streaming_bytes,nonstreaming_bytes,pool_bytes,actual_w,actual_h\n");
        S.MemoryTrace.Reserve(240000);
        S.Frames.Reserve(3000000);
        FString Set;
        FParse::Value(FCommandLine::Get(), TEXT("ZeroScaleSet7="), Set);
        if (Set == TEXT("Base")) S.Sequence = Scale7::Base;
        if (Set == TEXT("Full")) S.Sequence = Scale7::Full;
        if (Set == TEXT("Owner")) S.Sequence = Scale7::OwnerSequence;
        ReportProbe7(TEXT("first-tick"));
#if UE_BUILD_DEVELOPMENT
        GEngine->Exec(GetWorld(), TEXT("stat RHI"));
#endif
    }
    S.SampleRHI(Now);
    if (S.Step < 0)
    {
        if (!S.Gameplay && (Opening36() || MenuSeconds < 1.)) return false;
        if (S.WarmFrom <= 0.) S.WarmFrom = Now;
        if (Now - S.WarmFrom < (S.Gameplay ? 5. : 8.)) return false;
        if (!(ActualMode().Size == S.Output))
        {
            ReportProbe7(TEXT("unexpected-size"));
            FFileHelper::SaveStringToFile(TEXT("FAIL ScaleProbe7 output differs from requested size\n"),
                *(Folder / TEXT("checks.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            S.Ended = true;
            FPlatformMisc::RequestExitWithStatus(false, 2);
            return true;
        }
        // Count resize events throughout the test, excluding the initial
        // Slate layout before the two scenes and ten transitions start.
        if (!S.Gameplay) S.Resizes = 0;
        S.Mark(*this, TEXT("baseline"), S.Applied);
        S.Step = 0;
        S.StartAt = 0.;
    }
    const double Age = Now - S.StartAt;
    if (S.StartAt > 0.)
    {
        S.Observe();
        const bool Running = Screen == EScreen::Run && Free && !Crushed;
        S.Valid &= !S.Changed && !S.Resizes && (S.Gameplay ? Running : Screen == EScreen::Title);
        if (ClipDrawn5 && !S.Gameplay) ++S.Clips;
        if (Running) ++S.RunFrames;
        S.Frames += FString::Printf(TEXT("%lld,%s,%d,%d,%.6f,%.5f,%.5f,%.5f,%.5f,%d,%d,%.3f\n"),
            Ticks, S.Gameplay ? TEXT("game") : TEXT("menu"), S.Step, Scale7::Heights[S.Applied],
            Age, (Now-S.LastFrame)*1000., FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
            int(ClipDrawn5), int(Running), GetVelocity().Size2D());
#if UE_BUILD_DEVELOPMENT
        // Development only. Sample the first high-water plateau seen in
        // H709, with a time fallback if the peak shifts on another machine.
        // MemReport itself stalls the frame. Exclude this run from timings.
        bool& Captured7=S.Gameplay?S.ProbedPlay:S.ProbedMenu;
        const int64 High7=(S.Gameplay?2580LL:4050LL)*1024*1024;
        if(!Captured7&&S.Step==1&&S.Applied==3&&Age>=.08&&
            (Age>=(S.Gameplay?1.90:1.04)||Memory7().Usage>=High7)){
            Captured7=true;
            S.Mark(*this,TEXT("memreport"),S.Applied);
            GEngine->Exec(GetWorld(), TEXT("MemReport -full"));
        }
#endif
        S.LastFrame = Now;
        if (!S.Settled && Age >= 2.)
        {
            S.Settled = true;
            S.Mark(*this, TEXT("settled"), S.Applied);
            S.Valid &= FMath::IsNearlyEqual(ScreenPercent7(), ResolutionScale7(), .05f);
        }
        if (S.Gameplay)
        {
            // Real PC input events in the isolated test profile. The timing
            // uses wall time so it remains independent of render speed.
            const int Move = Age < .35 ? 0 : Age < 3.65 ? 1 : Age < 4.1 ? 0 : Age < 7.4 ? -1 : 0;
            if (Move != S.Route)
            {
                if (S.Route) Key(S.Route > 0 ? EKeys::W : EKeys::S, false);
                if (Move) Key(Move > 0 ? EKeys::W : EKeys::S, true);
                S.Route = Move;
            }
            Controls(Dt);
        }
        if (Age < 9.) return false;
        if (++S.Step == UE_ARRAY_COUNT(Scale7::Cycle))
        {
            if (!S.Gameplay)
            {
                S.Gameplay = true;
                S.Step = -1;
                S.WarmFrom = 0.;
                Free = true;
                Start(Seed);
                return false;
            }
            S.Ended = true;
            auto* Settings = GEngine->GetGameUserSettings();
            S.Valid &= S.Clips > 0 && S.RunFrames > 0 && !Settings->IsVSyncEnabled()
                && Settings->GetFrameRateLimit() == 0.f && GEngine->GetMaxFPS() == 0.f && Quality == 2;
            const auto UTF = FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
            const bool Saved = FFileHelper::SaveStringToFile(S.Events, *(Folder/TEXT("display7.csv")), UTF)
                && FFileHelper::SaveStringToFile(S.MemoryTrace, *(Folder/TEXT("rhi7.csv")), UTF)
                && FFileHelper::SaveStringToFile(S.Frames, *(Folder/TEXT("frames.csv")), UTF);
            const FString Check7 = FString::Printf(
#if UE_BUILD_DEVELOPMENT
                TEXT("%s Development MemoryProbe7 D3D11 offscreen %dx%d, 10 internal steps, instrumented, no capture\n")
#else
                TEXT("%s Shipping ScaleProbe7 D3D11 offscreen %dx%d, 10 internal steps, High, uncapped, no capture\n")
#endif
                TEXT("Title video frames %d, free play frames %d, swap observed %d, resource changed %d, viewport resizes %d\n"),
                Saved && S.Valid ? TEXT("PASS") : TEXT("FAIL"), S.Output.Width, S.Output.Height,
                S.Clips, S.RunFrames, int(S.Swap != nullptr), int(S.Changed), S.Resizes);
            const bool Wrote = FFileHelper::SaveStringToFile(Check7, *(Folder/TEXT("checks.txt")), UTF);
            FPlatformMisc::RequestExitWithStatus(false, Wrote && Saved && S.Valid ? 0 : 1);
            return true;
        }
    }
    // Settle the same sequence at both outputs. The small run uses reduced
    // internal pixels, not a larger swapchain or a supersampled window.
    const int Choice = S.Sequence[S.Step];
    S.Mark(*this, TEXT("request"), Choice);
    Display = S.Applied = Choice;
    ApplyScale7();
    S.Mark(*this, TEXT("applied"), Choice);
    S.StartAt = S.LastFrame = Now;
    S.Settled = false;
#endif
    return false;
}
