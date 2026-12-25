#include "ZeroDisplay.h"
#include "DisplayProfile.h"
#include "GenericPlatform/GenericApplication.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreMisc.h"
#include "Misc/ConfigContext.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace ZeroDisplay
{
static FStartup State;
static constexpr const TCHAR* Section = TEXT("/Script/CHAOS_ZERO.ZeroRainSettings");
static FString StatePath() { return FPaths::ProjectSavedDir() / TEXT("Display/Mode.txt"); }
const FStartup& Startup() { return State; }

// Keep the previous file intact until all bytes of its replacement have reached disk.
static bool Replace(const FString& Path, std::string_view Bytes, bool Overwrite = true)
{
#if PLATFORM_WINDOWS
    auto& Files = FPlatformFileManager::Get().GetPlatformFile();
    const FString Temp = Path + TEXT(".writing");
    Files.CreateDirectoryTree(*FPaths::GetPath(Path));
    TUniquePtr<IFileHandle> File(Files.OpenWrite(*Temp));
    if (!File || !File->Write(reinterpret_cast<const uint8*>(Bytes.data()), int64(Bytes.size())) || !File->Flush(true)) return false;
    File.Reset();
    auto& Manager = IFileManager::Get();
    return ::MoveFileExW(*Manager.ConvertToAbsolutePathForExternalAppForWrite(*Temp),
        *Manager.ConvertToAbsolutePathForExternalAppForWrite(*Path),
        MOVEFILE_WRITE_THROUGH | (Overwrite ? MOVEFILE_REPLACE_EXISTING : 0)) != 0;
#else
    return false;
#endif
}

static bool Migrate(const FString& Path)
{
    if (!FPaths::FileExists(Path)) return true;
    FString Source;
    if (!FFileHelper::LoadFileToString(Source, *Path)) return false;
    const std::string Merged = MergeProfile(TCHAR_TO_UTF8(*Source));
    if (Merged.empty()) return true;
    const FString Backup = Path + TEXT(".pre-display.bak");
    TArray<uint8> Original, Copy;
    if (!FFileHelper::LoadFileToArray(Original, *Path)) return false;
    if (!FPaths::FileExists(Backup) && !Replace(Backup,
        {reinterpret_cast<const char*>(Original.GetData()), size_t(Original.Num())}, false)) return false;
    if (!FFileHelper::LoadFileToArray(Copy, *Backup) || Original != Copy) return false;
    return Replace(Path, "\xef\xbb\xbf" + Merged);
}

bool SaveMode(FMode Confirmed, bool Pending)
{
    if (!State.Enabled || !Confirmed.Identity || !Replace(StatePath(), EncodeMode(Confirmed, Pending))) return false;
    State.Confirmed = Confirmed;
    State.Recovering = Pending;
    return true;
}

TArray<FMonitor> Monitors()
{
    TArray<FMonitor> Result;
    FDisplayMetrics Metrics;
    FDisplayMetrics::RebuildDisplayMetrics(Metrics);
    for (int32 Index = 0; Index < Metrics.MonitorInfo.Num(); ++Index)
    {
        const FMonitorInfo& Info = Metrics.MonitorInfo[Index];
        FMonitor& M = Result.AddDefaulted_GetRef();
        M.Index = Index;
        M.ID = Info.ID;
        M.Identity = FCrc::StrCrc32(*Info.ID);
        M.Handle = Info.NativeHandle;
        M.Primary = Info.bIsPrimary;
        M.Dpi = Info.DPI;
#if PLATFORM_WINDOWS
        MONITORINFOEXW Native{};
        Native.cbSize = sizeof(Native);
        DEVMODEW Current{};
        Current.dmSize = sizeof(Current);
        if (::GetMonitorInfoW(static_cast<HMONITOR>(M.Handle), &Native)
            && ::EnumDisplaySettingsW(Native.szDevice, ENUM_CURRENT_SETTINGS, &Current))
            M.Pixels = {int(Current.dmPelsWidth), int(Current.dmPelsHeight)};
#endif
    }
    return Result;
}

static FString Field(const FString& Value)
{
    FString Result;
    for (TCHAR C : Value.Left(96))
        Result.AppendChar(C >= 32 && C < 127 && C != '|' ? C : TCHAR('_'));
    return Result.IsEmpty() ? TEXT("unknown") : Result;
}

bool Journal(const TCHAR* Event, FMode Requested, const FMonitor& Monitor,
    FSize Actual, int ActualMode, const FString& RHI, const FString& GPU, const FString& Driver)
{
    if (!State.Enabled) return false;
    FString Version;
    GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
    const FString Line = FString::Printf(
        TEXT("%s|%s|version=%s|rhi=%s|adapter=%s|driver=%s|monitor=%d|dpi=%d|desktop=%dx%d|requested=%dx%d|mode=%d|actual=%dx%d|actual_mode=%d"),
        *FDateTime::UtcNow().ToIso8601(), Event, *Field(Version), *Field(RHI), *Field(GPU), *Field(Driver),
        Monitor.Index, Monitor.Dpi, Monitor.Pixels.Width, Monitor.Pixels.Height, Requested.Size.Width, Requested.Size.Height,
        Requested.Window, Actual.Width, Actual.Height, ActualMode);
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Display/Startup.log");
    TArray<uint8> Old;
    const int64 Length = IFileManager::Get().FileSize(*Path);
    if (Length > 0 && Length <= int64(JournalLimit) && !FFileHelper::LoadFileToArray(Old, *Path)) return false;
    const std::string_view Prior = Old.IsEmpty() ? std::string_view{} :
        std::string_view(reinterpret_cast<const char*>(Old.GetData()), size_t(Old.Num()));
    const std::string Bytes = AppendRecord(Prior, TCHAR_TO_UTF8(*Line));
    return !Bytes.empty() && Replace(Path, Bytes);
}

static void Prepare()
{
    const TCHAR* Cmd = FCommandLine::Get();
    const bool Probe = FParse::Param(Cmd,TEXT("ZeroProbeSaved")) && FParse::Param(Cmd,TEXT("ZeroBoot")) &&
        FParse::Param(Cmd,TEXT("RenderOffScreen")) && FParse::Param(Cmd,TEXT("d3d11")) &&
        FParse::Param(Cmd,TEXT("unattended")) && FCString::Strifind(Cmd,TEXT("UserDir="));
    if (IsRunningCommandlet() || IsRunningDedicatedServer() || FParse::Param(Cmd,TEXT("NullRHI")) ||
        (!Probe && (FParse::Param(Cmd,TEXT("RenderOffScreen")) || FParse::Param(Cmd,TEXT("ZeroBoot"))))) return;
    FString CustomIni;
    if (FParse::Value(Cmd, TEXT("GameUserSettingsINI="), CustomIni)) return;
    State.Enabled = true;
    const FString Path = FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"), nullptr, *FPaths::GeneratedConfigDir());
    const bool Migrated = Migrate(Path);
    FConfigContext::ForceReloadIntoGConfig().Load(TEXT("GameUserSettings"), GGameUserSettingsIni);
    const auto Outputs = Monitors();
    const auto* Primary = Outputs.FindByPredicate([](const FMonitor& M){ return M.Primary; });
    FMonitor Empty;
    if (!Primary) Primary = Outputs.IsEmpty() ? &Empty : &Outputs[0];

    FString ID;
    GConfig->GetString(Section, TEXT("DisplayID"), ID, GGameUserSettingsIni);
    const int32 Index = GConfig->GetIntOrDefault(Section, TEXT("DisplayIndex"), -1, GGameUserSettingsIni);
    FMode& Saved = State.Confirmed;
    Saved.Identity = !ID.IsEmpty() ? FCrc::StrCrc32(*ID) :
        (Outputs.IsValidIndex(Index) ? Outputs[Index].Identity : Primary->Identity);
    Saved.Size.Width = GConfig->GetIntOrDefault(Section, TEXT("ResolutionSizeX"), 1600, GGameUserSettingsIni);
    Saved.Size.Height = GConfig->GetIntOrDefault(Section, TEXT("ResolutionSizeY"), 900, GGameUserSettingsIni);
    Saved.Window = GConfig->GetIntOrDefault(Section, TEXT("FullscreenMode"), 2, GGameUserSettingsIni);
    FString Record;
    const bool Damaged = FPaths::FileExists(StatePath()) && (IFileManager::Get().FileSize(*StatePath()) > 128
        || !FFileHelper::LoadFileToString(Record, *StatePath()) || !DecodeMode(TCHAR_TO_UTF8(*Record), Saved, State.Recovering));
    // Old saved modes are diagnostic only. The two R7 launchers always
    // target the primary, and neither one replays the old physical mode.
    const FMonitor* Target = Primary;
    FMode Mode;
    const bool Native = !Probe && !FParse::Param(Cmd, TEXT("windowed"))
        && !FParse::Param(Cmd, TEXT("ZeroWindow7")) && Primary->Identity
        && Primary->Pixels.Fits({65536,65536});
    Mode = Native ? FMode{Primary->Pixels, 1, Primary->Identity} : SafeWindow(*Primary);
    State.Notice.Reset();
    if (Damaged) State.Notice = TEXT("OLD DISPLAY RECORD UNREADABLE");
    if (!Migrated) State.Notice = TEXT("PROFILE MERGE DEFERRED");
    GConfig->SetInt(Section, TEXT("WindowPosX"), -1, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("WindowPosY"), -1, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("PreferredFullscreenMode"), 1, GGameUserSettingsIni);
    GConfig->SetBool(Section, TEXT("bUseDynamicResolution"), false, GGameUserSettingsIni);
    // Ensure launch never allocates full-scale histories before BeginPlay.
    GConfig->SetFloat(TEXT("ScalabilityGroups"), TEXT("sg.ResolutionQuality"),
        Native && Mode.Size.Height > 1440 ? 144000.f / Mode.Size.Height : 100.f, GGameUserSettingsIni);
    // PreloadResolutionSettings reads this cache before creating the window.
    // Command-line launcher overrides still take precedence.
    GConfig->SetInt(Section, TEXT("ResolutionSizeX"), Mode.Size.Width, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("ResolutionSizeY"), Mode.Size.Height, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("FullscreenMode"), Mode.Window, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("DisplayIndex"), Target->Index, GGameUserSettingsIni);
    GConfig->SetString(Section, TEXT("DisplayID"), *Target->ID, GGameUserSettingsIni);
    State.Requested = Mode;
    FParse::Value(Cmd, TEXT("ResX="), State.Requested.Size.Width);
    FParse::Value(Cmd, TEXT("ResY="), State.Requested.Size.Height);
    if (FParse::Param(Cmd,TEXT("windowed"))) State.Requested.Window = 2;
    if (!(State.Requested.Size == Mode.Size) || State.Requested.Window != Mode.Window)
    {
        if (State.Recovering && Target && Saved.Supported(*Target))
            State.Notice = TEXT("PREVIEW INTERRUPTED  /  LAUNCH OPTIONS ACTIVE");
        else if (State.Notice.IsEmpty())
            State.Notice = TEXT("LAUNCH OPTIONS OVERRIDE THE SAVED DISPLAY MODE");
    }
    Journal(TEXT("before-window"), State.Requested, *Target);
}
}

class FZeroDisplayModule final : public IModuleInterface
{
public:
    void StartupModule() override
    {
#if PLATFORM_WINDOWS && !WITH_EDITOR
        // Acquire the existing packaged-session mutex before touching settings.
        Session = ::CreateMutexW(nullptr, false, L"Local\\CHAOS_ZERO_Rainfall");
        if (!Session || ::GetLastError() == ERROR_ALREADY_EXISTS)
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        ZeroDisplay::Prepare();
#endif
    }
    void ShutdownModule() override
    {
#if PLATFORM_WINDOWS && !WITH_EDITOR
        if (Session) ::CloseHandle(Session);
#endif
    }
private:
#if PLATFORM_WINDOWS && !WITH_EDITOR
    HANDLE Session = nullptr;
#endif
};
IMPLEMENT_MODULE(FZeroDisplayModule, ZeroDisplay)
