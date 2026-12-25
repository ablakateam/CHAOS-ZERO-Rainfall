#pragma once

// Engine-independent decisions shared by startup, the settings dialog and offline tests.
#include <string>
#include <string_view>

namespace ZeroDisplay
{
struct FSize
{
    int Width = 0;
    int Height = 0;

    constexpr bool operator==(const FSize& Other) const
    {
        return Width == Other.Width && Height == Other.Height;
    }
    constexpr bool Fits(FSize Output) const
    {
        return Width >= 640 && Height >= 480 && Width <= Output.Width && Height <= Output.Height;
    }
};

inline constexpr FSize Choices[] = {{1600,900}, {1920,1080}, {2560,1440}, {3840,2160}};
inline int ChoiceFor(FSize Size)
{
    for (int I = 0; I < 4; ++I)
        if (Choices[I] == Size) return I;
    return -1; // A manually resized window is not a 900p preset.
}

struct FOutput
{
    unsigned Identity = 0;
    int Index = -1;
    FSize Pixels;
    int Dpi = 0;
};

// EWindowMode::WindowedFullscreen = 1, Windowed = 2. No exclusive mode.
struct FMode
{
    FSize Size;
    int Window = 2;
    unsigned Identity = 0;

    bool Supported(const FOutput& Output) const
    {
        return Identity == Output.Identity && Identity != 0 && Size.Fits(Output.Pixels)
            && (Window == 2 || (Window == 1 && Size == Output.Pixels));
    }
};

inline FMode Preset(int Choice, const FOutput& Output)
{
    // Current physical pixels, independent of logical coordinates and DPI.
    const FSize Size = Choices[Choice];
    return {Size, Size == Output.Pixels ? 1 : 2, Output.Identity};
}

inline FMode SafeWindow(const FOutput& Output)
{
    FSize Size = Choices[0];
    if (Output.Pixels.Width > 0 && Output.Pixels.Height > 0)
    {
        if (Size.Width + 64 > Output.Pixels.Width) Size.Width = Output.Pixels.Width * 4 / 5;
        if (Size.Height + 96 > Output.Pixels.Height) Size.Height = Output.Pixels.Height * 4 / 5;
        if (Size.Width < 640) Size.Width = 640;
        if (Size.Height < 480) Size.Height = 480;
    }
    return {Size, 2, Output.Identity};
}

struct FPreview
{
    double Deadline = 0;
    double AcceptAfter = 0;
    bool Released = false;

    bool Active() const { return Deadline != 0; }
    bool CanStart(double Now) const { return !Active() && Now >= AcceptAfter; }
    void Start(double Now) { Deadline = Now + 15; AcceptAfter = Now + 0.5; Released = false; }
    void Stop(double Now) { Deadline = 0; AcceptAfter = Now + 0.5; }
    bool MustRevert(double Now, bool Focused, bool SameMonitor) const
    {
        return Active() && (!Focused || !SameMonitor || Now >= Deadline);
    }
    bool Keep(double Now, bool AllReleased, bool EnterPressed)
    {
        const bool Accept = Active() && Released && EnterPressed && Now >= AcceptAfter && Now < Deadline;
        Released |= AllReleased;
        return Accept;
    }
};

// Fixed upper bound even for a damaged file. Drop partial records at both ends.
inline constexpr size_t JournalLimit = 32 * 1024;
inline std::string AppendRecord(std::string_view Prior, std::string_view Record)
{
    const auto Tail = Prior.rfind('\n');
    Prior = Tail == Prior.npos ? std::string_view{} : Prior.substr(0, Tail + 1);
    if (Record.size() >= JournalLimit || Record.find_first_of("\r\n") != Record.npos) return {};
    if (Prior.size() + Record.size() + 1 > JournalLimit)
    {
        const auto Start = Prior.size() + Record.size() + 1 - JournalLimit;
        Prior.remove_prefix(Prior.find('\n', Start - 1) + 1);
    }
    std::string Result(Prior);
    Result.append(Record);
    Result.push_back('\n');
    return Result;
}
}
