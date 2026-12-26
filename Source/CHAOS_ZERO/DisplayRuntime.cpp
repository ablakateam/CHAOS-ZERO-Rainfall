#include "DisplayRuntime.h"
#include "DisplayScale7.h"
#include "BlackBox13.h"
#include "SceneView.h"
#include "SceneRenderTargetParameters.h"
#include "SceneViewExtension.h"
#include "FXRenderingUtils.h"
#include <atomic>
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "RHIStats.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Zero.h"
#include "ZeroDisplay.h"
#include "Containers/Ticker.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/SlateRenderer.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_4.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace ZeroDisplay
{
static FDelegateHandle CreatedHandle;
static FTSTicker::FDelegateHandle PollHandle;
static FMode CurrentRequest;
static FMonitor ActiveMonitor;
static double WindowCreatedAt = 0;
static double NextPulse = 0;
static bool Presented = false;

static FViewport* Viewport()
{
    return GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
}

static FMode ActualMode()
{
    if (auto* V = Viewport())
    {
        const auto Size = V->GetSizeXY();
        return {{Size.X, Size.Y}, int(V->GetWindowMode()), ActiveMonitor.Identity};
    }
    return {{}, -1, 0};
}

static void UpdateMonitor()
{
    const auto Outputs = Monitors();
    const int Index = Viewport() ? Viewport()->GetCurrentMonitorIndex() : -1;
    ActiveMonitor = Outputs.IsValidIndex(Index) ? Outputs[Index] : FMonitor{};
}

static bool Record(const TCHAR* Event)
{
    const FMode Actual = ActualMode();
    return Journal(Event, CurrentRequest, ActiveMonitor, Actual.Size, Actual.Window,
        GDynamicRHI ? GDynamicRHI->GetName() : TEXT("unknown"), GRHIAdapterName,
        GRHIAdapterUserDriverVersion.IsEmpty() ? GRHIAdapterInternalDriverVersion : GRHIAdapterUserDriverVersion);
}

static bool HasPresented()
{
#if PLATFORM_WINDOWS
    if (!GDynamicRHI || !Viewport() || !FSlateApplication::IsInitialized()) return false;
    const auto Type = GDynamicRHI->GetInterfaceType();
    if (Type != ERHIInterfaceType::D3D11 && Type != ERHIInterfaceType::D3D12) return false;
    const auto Window = GEngine->GameViewport->GetWindow();
    auto* Renderer = FSlateApplication::Get().GetRenderer();
    if (!Window || !Renderer) return false;
    // Query this game window's swap chain. A draw callback or a pre-present
    // event alone does not establish that a Present has actually completed.
    auto* Resource = static_cast<FRHIViewport*>(Renderer->GetViewportResource(*Window));
    auto* SwapChain = Resource ? static_cast<IDXGISwapChain*>(Resource->GetNativeSwapChain()) : nullptr;
    UINT Count = 0;
    return SwapChain && SUCCEEDED(SwapChain->GetLastPresentCount(&Count)) && Count != 0;
#else
    return false;
#endif
}

static bool Poll(float)
{
    const double Now = FPlatformTime::Seconds();
    if (!Presented && HasPresented())
    {
        Presented = true;
        Record(TEXT("first-present-observed"));
        if (Startup().Recovering && CurrentRequest.Identity == Startup().Confirmed.Identity
            && ActualMode().Size == Startup().Confirmed.Size && ActualMode().Window == Startup().Confirmed.Window
            && ActiveMonitor.Identity == Startup().Confirmed.Identity)
            SaveMode(Startup().Confirmed, false);
    }
    if (Now >= NextPulse)
    {
        Record(Presented ? TEXT("heartbeat") : TEXT("present-unverified"));
        NextPulse = Now + 4;
    }
    return Now - WindowCreatedAt < 60;
}

static void WindowCreated()
{
    UpdateMonitor();
    WindowCreatedAt = FPlatformTime::Seconds();
    NextPulse = WindowCreatedAt + 4;
    Presented = false;
    Record(TEXT("window-created"));
    FTSTicker::RemoveTicker(PollHandle);
    PollHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Poll));
}

void StartJournal()
{
    if (!Startup().Enabled) return;
    CurrentRequest = Startup().Requested;
    for (const FMonitor& M : Monitors())
        if (M.Identity == CurrentRequest.Identity) ActiveMonitor = M;
    Record(TEXT("rhi-ready"));
    CreatedHandle = UGameViewportClient::OnViewportCreated().AddStatic(&WindowCreated);
}

void StopJournal()
{
    if (CreatedHandle.IsValid()) UGameViewportClient::OnViewportCreated().Remove(CreatedHandle);
    FTSTicker::RemoveTicker(PollHandle);
}

static bool Proof13 = false; // The film of the settings has no window that could be in front.

static bool Focused()
{
    if (Proof13) return Viewport() != nullptr;
    if (!Viewport() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive()) return false;
    const auto Window = GEngine->GameViewport->GetWindow();
    return Window && Window->IsActive();
}

}

namespace ZeroDisplay
{
// Read the actual first view after PrepareViewRectsForRendering. A scale
// CVar alone does not prove the dimensions used by the renderer. The game
// thread can lag this callback by a frame, so evaluate settled samples.
class FRendered7 final : public FWorldSceneViewExtension
{
public:
    FRendered7(const FAutoRegister& Registration, UWorld* World7)
        : FWorldSceneViewExtension(Registration, World7) {}

    void PreRenderView_RenderThread(FRDGBuilder&, FSceneView& View) override
    {
        if (!View.bIsViewInfo || View.bIsSceneCapture || View.bIsReflectionCapture || View.bIsPlanarReflection) return;
        const FIntPoint Size = UE::FXRenderingUtils::GetRawViewRectUnsafe(View).Size();
        // bIsViewInfo was checked above. The Renderer header exposes
        // the extent getter while keeping the derived type private.
        const auto Extent = GetSceneTextureExtentFromView(reinterpret_cast<const FViewInfo&>(View));
        Target.store((uint64(Extent.X) << 32) | uint32(Extent.Y), std::memory_order_relaxed);
        AA.store(int(View.AntiAliasingMethod), std::memory_order_relaxed);
        Primary.store(int(View.PrimaryScreenPercentageMethod), std::memory_order_relaxed);
        if (Size.X > 0 && Size.Y > 0)
            Packed.store((uint64(Size.X) << 32) | uint32(Size.Y), std::memory_order_relaxed);
    }
    FIntPoint Size7() const
    {
        const uint64 P = Packed.load(std::memory_order_relaxed);
        return FIntPoint(int32(P >> 32), int32(P & 0xffffffffULL));
    }
    FString Method7() const
    {
        const auto Extent = Target.load(std::memory_order_relaxed);
        const auto Mode = AA.load(std::memory_order_relaxed);
        const auto Type = Primary.load(std::memory_order_relaxed);
        const auto* Policy = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SceneRenderTargetResizeMethod"));
        return FString::Printf(TEXT("rt_w=%d|rt_h=%d|rt_policy=%d|aa=%s|primary=%s"),
            int(Extent >> 32), int(Extent & 0xffffffffULL), Policy ? Policy->GetInt() : -1,
            Mode == int(AAM_TemporalAA) ? TEXT("TAA") : Mode == int(AAM_TSR) ? TEXT("TSR") : TEXT("other"),
            Type == int(EPrimaryScreenPercentageMethod::TemporalUpscale) ? TEXT("Temporal")
            : Type == int(EPrimaryScreenPercentageMethod::SpatialUpscale) ? TEXT("Spatial") : TEXT("RawOrUnknown"));
    }
private:
    std::atomic<uint64> Packed{0};
    std::atomic<uint64> Target{0};
    std::atomic<int> AA{-1}, Primary{-1};
};

struct FSample7
{
    int64 Qpc = 0;
    int64 Usage = -1;
    int64 Budget = -1;
    FTextureMemoryStats RHI;
};

static int64 Counter7()
{
#if PLATFORM_WINDOWS
    LARGE_INTEGER Count{};
    ::QueryPerformanceCounter(&Count);
    return Count.QuadPart;
#else
    return int64(FPlatformTime::Cycles64());
#endif
}

static int64 Frequency7()
{
#if PLATFORM_WINDOWS
    LARGE_INTEGER Value{};
    ::QueryPerformanceFrequency(&Value);
    return Value.QuadPart;
#else
    return int64(1. / FPlatformTime::GetSecondsPerCycle64());
#endif
}

static FSample7 Memory7()
{
    FSample7 S;
    S.Qpc = Counter7();
    if (!GDynamicRHI || GDynamicRHI->GetInterfaceType() != ERHIInterfaceType::D3D11) return S;
    RHIGetTextureMemoryStats(S.RHI);
#if PLATFORM_WINDOWS
    // DXGI reports the current process on the rendering adapter, not all
    // applications sharing the GPU. Keep failure distinct from zero usage.
    auto* NativeDevice = static_cast<IUnknown*>(GDynamicRHI->RHIGetNativeDevice());
    TRefCountPtr<IDXGIDevice> Device;
    TRefCountPtr<IDXGIAdapter> Adapter;
    TRefCountPtr<IDXGIAdapter3> Adapter3;
    DXGI_QUERY_VIDEO_MEMORY_INFO Info{};
    if (NativeDevice
        && SUCCEEDED(NativeDevice->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(Device.GetInitReference())))
        && SUCCEEDED(Device->GetAdapter(Adapter.GetInitReference()))
        && SUCCEEDED(Adapter->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(Adapter3.GetInitReference())))
        && SUCCEEDED(Adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &Info)))
    {
        S.Usage = int64(Info.CurrentUsage);
        S.Budget = int64(Info.Budget);
    }
#endif
    return S;
}

static float ScreenPercent7()
{
    static auto* const CV = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    return CV ? CV->GetFloat() : -1.f;
}

static FRHIViewport* Resource7()
{
    if (!Viewport() || !FSlateApplication::IsInitialized()) return nullptr;
    const auto Window = GEngine->GameViewport->GetWindow();
    auto* Renderer = FSlateApplication::Get().GetRenderer();
    return Window && Renderer ? static_cast<FRHIViewport*>(Renderer->GetViewportResource(*Window)) : nullptr;
}

static bool Offscreen7()
{
    return FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
}

static FString Pixels7(int Height)
{
    return Height == 2160 ? TEXT("4K") : FString::Printf(TEXT("%dp"), Height);
}
}

struct FZeroDisplaySession
{
    ZeroDisplay::FPreview Preview;
    ZeroDisplay::FSize Output;
    int Kept = 0;
    int Applied = 0;
    bool Active = true;
    bool CapturePending = false;
    bool FirstLog = true;
    double SettleTime = 0.;
    double NextSample = 0.;
    double Chosen13 = 0; // When the arrows last moved. The trial starts by itself.
    int64 MaxLocal = -1;
    FRHIViewport* Resource = nullptr;
    void* Swap = nullptr;
    bool Observed = false;
    bool Changed = false;
    int Resizes = 0;
    bool Valid = true;

    // Offscreen-only probe state. Never interpret the probe as a physical
    // fullscreen test, even when its output is native 3840 x 2160.
    bool Gameplay = false;
    const int* Sequence = ZeroDisplay::Scale7::Cycle;
    int Step = -1;
    double LastFrame = 0.;
    double StartAt = 0.;
    double WarmFrom = 0.;
    int Clips = 0;
    int RunFrames = 0;
    int Route = 0;
    bool Ended = false;
    bool Settled = false;
#if UE_BUILD_DEVELOPMENT
    bool ProbedMenu = false;
    bool ProbedPlay = false;
#endif
    FString Events, Frames, MemoryTrace;
    TSharedPtr<ZeroDisplay::FRendered7, ESPMode::ThreadSafe> Rendered;

    void SampleRHI(double Now)
    {
        if (Now < NextSample) return;
        NextSample = Now + .067;
        const auto V = ZeroDisplay::Memory7();
        const FIntPoint Pixels = Rendered->Size7();
        MemoryTrace += FString::Printf(TEXT("%lld,%s,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%d,%d\n"),
            V.Qpc, Gameplay ? TEXT("game") : TEXT("menu"), Step, ZeroDisplay::Scale7::Heights[Applied],
            V.Usage, V.Budget, int64(V.RHI.StreamingMemorySize + V.RHI.NonStreamingMemorySize),
            int64(V.RHI.StreamingMemorySize), int64(V.RHI.NonStreamingMemorySize), V.RHI.TexturePoolSize,
            Pixels.X, Pixels.Y);
    }

    void Observe()
    {
        using namespace ZeroDisplay;
        FRHIViewport* Now = Resource7();
        void* Chain = Now ? Now->GetNativeSwapChain() : nullptr;
        if (!Observed)
        {
            Resource = Now;
            Swap = Chain;
            Observed = true;
        }
        Changed |= Resource != Now || Swap != Chain || !(ActualMode().Size == Output);
    }

    bool Mark(AZeroRunner& G, const TCHAR* Event, int Choice)
    {
        using namespace ZeroDisplay;
        Observe();
        const auto S = Memory7();
        const auto Actual = ActualMode();
        const float Scale = ScreenPercent7();
        BlackBox13::Note(TEXT("resolution"), FString::Printf(TEXT("%s choice %d scale %.1f output %dx%d"), Event, Choice, Scale, Actual.Size.Width, Actual.Size.Height));
        const auto Pixels = Rendered->Size7();
        const int Target = G.ScaleProbe7 ? Scale7::Heights[Choice] : FMath::Min(Output.Height, Scale7::Heights[Choice]);
        const int64 Total = int64(S.RHI.StreamingMemorySize + S.RHI.NonStreamingMemorySize);
        const TCHAR* Phase = G.Screen == EScreen::Run ? TEXT("game") : TEXT("menu");
        const FString Path = FPaths::ProjectSavedDir() / TEXT("Display/Display.log");
        const FString Row = FString::Printf(
            TEXT("%s|%s|qpc=%lld|hz=%lld|scene=%s|step=%d|target_h=%d|scale_pct=%.5f|output=%dx%d")
            TEXT("|actual_w=%d|actual_h=%d|mode=%d|offscreen=%d|dpi=%d|swap_observed=%d|swap_changed=%d|resized=%d")
            TEXT("|local_bytes=%lld|budget_bytes=%lld|streaming_bytes=%lld|nonstreaming_bytes=%lld|pool_bytes=%lld|%s\n"),
            *FDateTime::UtcNow().ToIso8601(), Event, S.Qpc, Frequency7(), Phase, Step, Target, Scale,
            Actual.Size.Width, Actual.Size.Height, Pixels.X, Pixels.Y, Actual.Window, int(Offscreen7()), ActiveMonitor.Dpi,
            int(Swap != nullptr), int(Changed), Resizes, S.Usage, S.Budget,
            int64(S.RHI.StreamingMemorySize), int64(S.RHI.NonStreamingMemorySize), S.RHI.TexturePoolSize, *Rendered->Method7());
        const auto Flags = IFileManager::Get().FileSize(*Path) > 2*1024*1024 ? 0 : FILEWRITE_Append;
        const bool Saved = FFileHelper::SaveStringToFile(Row, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(), Flags);
        if (G.ScaleProbe7 && Step >= 0)
        {
            Events += FString::Printf(TEXT("%lld,%s,%d,%d,%d,%d,%s,%.5f,%d,%d,%lld,%lld,%lld,%d,%d,%lld,%lld,%lld,%lld,%d,%d,%d\n"),
                S.Qpc, Phase, Step, Target, Output.Width, Output.Height, Event, Scale, int(Changed), Resizes,
                S.Usage, Total, Frequency7(), G.Quality, int(Swap != nullptr), S.Budget,
                int64(S.RHI.StreamingMemorySize), int64(S.RHI.NonStreamingMemorySize), S.RHI.TexturePoolSize,
                FMath::RoundToInt(Output.Height * Target / 2160.f), Pixels.X, Pixels.Y);
            Valid &= Saved && S.Usage >= 0 && Actual.Size == Output && !Changed && !Resizes;
        }
        return Saved;
    }
};

void AZeroRunner::InitDisplay()
{
    using namespace ZeroDisplay;
    const auto Actual = ActualMode();
    Display = Scale7::Default(Actual.Size);
    Proof13 = Capture && Reel42 == TEXT("Settings13");
    if (Test || Demo || KeyTest || (Capture && !Proof13) || BootProof || PerfTitle
        || (!ScaleProbe7 && !Proof13 && (!Startup().Enabled || Offscreen7()))) return;

    DisplaySession = MakeShared<FZeroDisplaySession>();
    auto& S = *DisplaySession;
    // In packaged games BeginPlay can precede the first Slate resize.
    // Seed the quality calculation from the expected size, then bind once
    // to actual physical client pixels after the first valid frame.
    // Reuse the largest scene textures actually needed in this session.
    // This is UE's normal pooled RT policy, not a memory pre-allocation.
    // A lower primary view rect can reuse the same physical textures.
    if (auto* Policy = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SceneRenderTargetResizeMethod")))
        Policy->Set(2, ECVF_SetByCode);
    S.Output = Startup().Requested.Size;
    if (ScaleProbe7)
    {
        FParse::Value(FCommandLine::Get(), TEXT("ResX="), S.Output.Width);
        FParse::Value(FCommandLine::Get(), TEXT("ResY="), S.Output.Height);
    }
    else if (Actual.Size.Fits({65536,65536})) S.Output = Actual.Size;
    S.Rendered = FSceneViewExtensions::NewExtension<FRendered7>(GetWorld());
    int32 Saved = 1440;
    GConfig->GetInt(TEXT("Zero"), TEXT("InternalHeight7"), Saved, GGameUserSettingsIni);
    Display = ScaleProbe7 ? 2 : Scale7::SavedChoice(S.Output, Saved);
    S.Kept = S.Applied = Display;
    DisplayNotice = Startup().Notice;
    FViewport::ViewportResizedEvent.AddWeakLambda(this, [this](FViewport* V, uint32)
    {
        if (DisplaySession && V == ZeroDisplay::Viewport()) ++DisplaySession->Resizes;
    });
    if (ScaleProbe7) return;
    S.Active = Focused();
    FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(this, [this](bool Active)
    {
        if (!DisplaySession) return;
        auto& Session = *DisplaySession;
        Session.Active = Active;
        Session.CapturePending = Active;
        if (!Active)
        {
            if (Session.Preview.Active()) RevertDisplay(TEXT("FOCUS LOST"));
            if (Screen == EScreen::Run && PC) Enter(EScreen::Pause);
            else InputMode7();
            Session.Mark(*this, TEXT("focus-loss"), Session.Applied);
        }
    });
}

void AZeroRunner::InputMode7()
{
    if (!PC) return;
    const bool Running = Screen == EScreen::Run;
    PC->bShowMouseCursor = !Running;
    // Offscreen tests must never take input from the Windows desktop.
    if (ZeroDisplay::Offscreen7()) return;
    const bool Active = !DisplaySession || DisplaySession->Active;
    if (Running && Active)
    {
        FInputModeGameOnly Mode;
        Mode.SetConsumeCaptureMouseDown(false);
        PC->SetInputMode(Mode);
        PC->SetIgnoreLookInput(false);
        if (auto* Client = GetWorld()->GetGameViewport())
        {
            Client->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
            Client->SetMouseLockMode(EMouseLockMode::LockAlways);
        }
    }
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(Active ? EMouseLockMode::LockAlways : EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }
}

float AZeroRunner::ResolutionScale7() const
{
    if (ScaleProbe7 && DisplaySession)
        return ZeroDisplay::Scale7::Percent(DisplaySession->Applied, {3840, 2160});
    if (DisplaySession)
        return ZeroDisplay::Scale7::Percent(DisplaySession->Applied, DisplaySession->Output);
    // Preserve the R6 diagnostic captures and fixed stress profiles.
    return (Native || Quality == 3) ? 100.f : 60.f + Quality * 12.5f;
}

void AZeroRunner::ApplyScale7()
{
    if (!DisplaySession) return;
    const float Percent = ResolutionScale7();
    GEngine->GetGameUserSettings()->SetResolutionScaleValueEx(Percent);
    static auto* const CV = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    if (CV) CV->Set(Percent, ECVF_SetByCode);
}

FString AZeroRunner::DisplayLabel() const
{
    using namespace ZeroDisplay;
    const int Height = DisplaySession ? DisplaySession->Output.Height : ActualMode().Size.Height;
    const int Internal = Scale7::Heights[FMath::Clamp(Display, 0, 3)];
    return Pixels7(FMath::Min(Internal, Height));
}

FString AZeroRunner::OutputLabel7() const
{
    const auto Size = ZeroDisplay::ActualMode().Size;
    if (Size.Width == 3840 && Size.Height == 2160) return TEXT("4K OUTPUT");
    return FString::Printf(TEXT("%d x %d OUT"), Size.Width, Size.Height);
}

int AZeroRunner::DisplaySeconds() const
{
    if (!DisplaySession || !DisplaySession->Preview.Active()) return 0;
    return FMath::Max(1, FMath::CeilToInt(DisplaySession->Preview.Deadline - FPlatformTime::Seconds()));
}

void AZeroRunner::BrowseDisplay(int Dir)
{
    using namespace ZeroDisplay;
    if (!DisplaySession || !DisplaySession->Preview.CanStart(FPlatformTime::Seconds())) return;
    Display = Scale7::CycleChoice(Display, Dir, DisplaySession->Output);
    DisplayNotice = Scale7::MaxChoice(DisplaySession->Output) == 0
        ? TEXT("IN A WINDOW  /  START THE GAME IN FULL SCREEN TO CHANGE THIS")
        : TEXT("APPLIES IN A MOMENT  /  THEN ENTER TO KEEP IT");
    DisplaySession->Chosen13 = FPlatformTime::Seconds();
}

void AZeroRunner::DisplayMode()
{
    using namespace ZeroDisplay;
    if (!DisplaySession || !Focused()) return;
    auto& S = *DisplaySession;
    const double Now = FPlatformTime::Seconds();
    if (!S.Preview.CanStart(Now)) return;
    if (!Scale7::MaxChoice(S.Output) || Display > Scale7::MaxChoice(S.Output))
    {
        DisplayNotice = TEXT("IN A WINDOW  /  START THE GAME IN FULL SCREEN TO CHANGE THIS");
        return;
    }
    if (S.Applied == Display)
    {
        DisplayNotice = TEXT("CURRENT RENDER RESOLUTION  /  LEFT OR RIGHT TO CHANGE");
        return;
    }
    // External activation or a previous desktop change may resize a window.
    // Count events relative to this trial, never across unrelated previews.
    S.Observed = false;
    S.Changed = false;
    S.Resizes = 0;
    if (!S.Mark(*this, TEXT("request"), Display) || !(ActualMode().Size == S.Output))
    {
        DisplayNotice = TEXT("THE SCREEN HAS CHANGED  /  PLEASE RESTART THE GAME");
        return;
    }
    // Never write a trial setting to the confirmed profile. A process restart
    // during preview always reads the previous internal render resolution.
    S.Preview.Start(Now);
    S.Applied = Display;
    S.SettleTime = Now + 2.;
    S.NextSample = Now;
    S.MaxLocal = -1;
    ApplyScale7();
    S.Mark(*this, TEXT("preview"), Display);
}

void AZeroRunner::RevertDisplay(const TCHAR* Reason)
{
    if (!DisplaySession || !DisplaySession->Preview.Active()) return;
    auto& S = *DisplaySession;
    S.Mark(*this, TEXT("before-revert"), S.Kept);
    S.Preview.Stop(FPlatformTime::Seconds());
    Display = S.Applied = S.Kept;
    ApplyScale7();
    S.SettleTime = FPlatformTime::Seconds() + 2.;
    S.Mark(*this, TEXT("reverted"), Display);
    DisplayNotice = FString::Printf(TEXT("REVERTED   /   %s   /   %s"), *DisplayLabel(), Reason);
}

void AZeroRunner::ExitDisplay()
{
    if (DisplaySeconds()) RevertDisplay(TEXT("CANCELLED"));
    if (DisplaySession)
    {
        Display = DisplaySession->Kept;
        DisplaySession->Chosen13 = 0;
    }
    DisplayNotice.Reset();
}

void AZeroRunner::TickDisplay()
{
    using namespace ZeroDisplay;
    if (!DisplaySession || ScaleProbe7) return;
    auto& S = *DisplaySession;
    const double Now = FPlatformTime::Seconds();
    if (S.FirstLog)
    {
        const auto Size = ActualMode().Size;
        if (!Size.Fits({65536,65536})) return;
        if (!(S.Output == Size))
        {
            S.Output = Size;
            int32 Saved = 1440;
            GConfig->GetInt(TEXT("Zero"), TEXT("InternalHeight7"), Saved, GGameUserSettingsIni);
            Display = S.Kept = S.Applied = Scale7::SavedChoice(Size, Saved);
            ApplyScale7();
        }
        S.FirstLog = false;
        S.Resizes = 0;
        S.Mark(*this, TEXT("startup"), S.Applied);
        S.SettleTime = Now + 2.;
    }
    if ((!S.Active || S.CapturePending) && Focused())
    {
        S.Active = true;
        S.CapturePending = false;
        InputMode7();
        S.Mark(*this, TEXT("focus-return"), S.Applied);
    }
    if (S.SettleTime > 0. && Now >= S.SettleTime)
    {
        S.SettleTime = 0.;
        S.Mark(*this, TEXT("settled"), S.Applied);
    }
    // The arrows used to change the label alone, and only ENTER the picture. Nobody could know that.
    if (!S.Preview.Active() && Screen == EScreen::Options && S.Chosen13 > 0 && Now - S.Chosen13 > .9)
    {
        S.Chosen13 = 0;
        if (Display != S.Applied) DisplayMode();
    }
    if (!S.Preview.Active()) return;
    S.Observe();
    const bool Focus = S.Active && Focused();
    const bool Same = !S.Changed && !S.Resizes && ActualMode().Size == S.Output;
    if (S.Preview.MustRevert(Now, Focus, Same))
    {
        RevertDisplay(!Same ? TEXT("OUTPUT CHANGED") : !Focus ? TEXT("FOCUS LOST") : TEXT("TIME EXPIRED"));
        return;
    }
    if (Now >= S.NextSample)
    {
        S.NextSample = Now + .075;
        const auto Sample = Memory7();
        S.MaxLocal = FMath::Max(S.MaxLocal, Sample.Usage);
        if (Sample.Usage < 0 || Sample.Usage > 6000000000LL || Sample.Usage > Sample.Budget)
            RevertDisplay(TEXT("VIDEO MEMORY BUDGET"));
    }
}

bool AZeroRunner::DisplayControls()
{
    using namespace ZeroDisplay;
    if (!DisplaySession) return false;
    auto& S = *DisplaySession;
    if (!S.Active || S.CapturePending) return true;
    if (Screen != EScreen::Options) return false;
    const double Now = FPlatformTime::Seconds();
    if (!S.Preview.Active()) return !S.Preview.CanStart(Now);
    if (PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        RevertDisplay(TEXT("CANCELLED"));
        return true;
    }
    const bool Released = !PC->IsInputKeyDown(EKeys::Enter) && !PC->IsInputKeyDown(EKeys::SpaceBar)
        && !PC->IsInputKeyDown(EKeys::LeftMouseButton) && !PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
    const bool Confirm = PC->WasInputKeyJustPressed(EKeys::Enter)
        || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
    if (!S.Preview.Keep(Now, Released, Confirm)) return true;
    if (!Focused() || !FMath::IsNearlyEqual(ScreenPercent7(), ResolutionScale7(), .05f))
    {
        RevertDisplay(TEXT("RENDER SCALE UNAVAILABLE"));
        return true;
    }
    GConfig->SetInt(TEXT("Zero"), TEXT("InternalHeight7"), Scale7::Heights[S.Applied], GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    // Read the generated profile, not the config cache that was just modified.
    FConfigFile Disk;
    // Since UE 5 the variable holds a name, not a path. Read as a path it was a file that does not exist,
    // so that no resolution was ever kept.
    Disk.Read(FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"), nullptr, *FPaths::GeneratedConfigDir()));
    int32 ActualHeight = 0;
    if (!Disk.GetInt(TEXT("Zero"), TEXT("InternalHeight7"), ActualHeight) || ActualHeight != Scale7::Heights[S.Applied])
    {
        GConfig->SetInt(TEXT("Zero"), TEXT("InternalHeight7"), Scale7::Heights[S.Kept], GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
        RevertDisplay(TEXT("COULD NOT SAVE"));
        return true;
    }
    S.Kept = S.Applied;
    S.Preview.Stop(Now);
    S.Mark(*this, TEXT("kept"), S.Kept);
    DisplayNotice = FString::Printf(TEXT("KEPT   /   %s   /   SAVED FOR NEXT LAUNCH"), *DisplayLabel());
    return true;
}

namespace ZeroDisplay
{
void VideoUse13(int64& Use, int64& Room)
{
    const auto S = Memory7();
    Use = S.Usage;
    Room = S.Budget;
}
}

#include "DisplayProbe7.inl"
