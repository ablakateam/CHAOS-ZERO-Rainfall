#pragma once

#include "DisplayPolicy.h"
#include <charconv>
#include <set>
#include <vector>

namespace ZeroDisplay
{
// The pending record contains only the previous confirmed tuple. A torn or
// malformed record must never become a request for an arbitrary resolution.
inline std::string EncodeMode(FMode Mode, bool Pending)
{
    return std::string(Pending ? "pending " : "confirmed ")
        + std::to_string(Mode.Identity) + " " + std::to_string(Mode.Window) + " "
        + std::to_string(Mode.Size.Width) + " " + std::to_string(Mode.Size.Height) + "\n";
}

inline bool DecodeMode(std::string_view Text, FMode& Mode, bool& Pending)
{
    FMode Parsed;
    const bool WasPending = Text.substr(0, 8) == "pending ";
    if (!WasPending && Text.substr(0, 10) != "confirmed ") return false;
    Text.remove_prefix(WasPending ? 8 : 10);
    auto Read = [&](auto& Number, char Separator)
    {
        const auto Result = std::from_chars(Text.data(), Text.data()+Text.size(), Number);
        if (Result.ec != std::errc{} || Result.ptr == Text.data()+Text.size() || *Result.ptr != Separator) return false;
        Text.remove_prefix(Result.ptr - Text.data() + 1);
        return true;
    };
    if (!Read(Parsed.Identity, ' ') || !Read(Parsed.Window, ' ') || !Read(Parsed.Size.Width, ' ')
        || !Read(Parsed.Size.Height, '\n') || !Text.empty() || !Parsed.Identity
        || (Parsed.Window != 1 && Parsed.Window != 2) || !Parsed.Size.Fits({65536,65536})) return false;
    Mode = Parsed;
    Pending = WasPending;
    return true;
}

inline std::string FoldKey(std::string_view Input)
{
    const auto Begin = Input.find_first_not_of(" \t\r\n");
    if (Begin == Input.npos) return {};
    std::string Key(Input.substr(Begin, Input.find_last_not_of(" \t\r\n") - Begin + 1));
    for (char& C : Key) if (C >= 'A' && C <= 'Z') C += 'a'-'A';
    return Key;
}

// Preserve unrelated sections and repeated array keys. The active section
// wins, then ZeroSettings, then Engine. Never import old video, rate or sync
// overrides over the current project's defaults, even when omitted on disk.
inline std::string MergeProfile(std::string_view Input)
{
    std::vector<std::string> Sections[3];
    std::string Other;
    bool Legacy = false;
    int Layer = -1;
    while (!Input.empty())
    {
        const auto End = Input.find('\n');
        const auto Line = Input.substr(0, End == Input.npos ? Input.size() : End + 1);
        Input.remove_prefix(Line.size());
        const std::string Name = FoldKey(Line);
        if (!Name.empty() && Name[0] == '[')
        {
            if (Name == "[/script/chaos_zero.zerorainsettings]") Layer = 0;
            else if (Name == "[/script/chaos_zero.zerosettings]") Layer = 1;
            else if (Name == "[/script/engine.gameusersettings]") Layer = 2;
            else Layer = -1;
            if (Layer > 0) Legacy = true;
            if (Layer >= 0) continue;
        }
        if (Layer < 0) Other.append(Line);
        else Sections[Layer].emplace_back(Line);
    }
    if (!Legacy) return {};
    std::set<std::string> Seen = {
        "version","resolutionsizex","resolutionsizey","lastuserconfirmedresolutionsizex",
        "lastuserconfirmedresolutionsizey","fullscreenmode","lastconfirmedfullscreenmode",
        "preferredfullscreenmode","displayid","displayindex","lastuserconfirmeddisplayid",
        "lastuserconfirmeddisplayindex","busedesktopresolution","frameratelimit","busevsync"
    };
    std::string Result = Other + "\n[/Script/CHAOS_ZERO.ZeroRainSettings]\n";
    for (int L = 0; L < 3; ++L)
    {
        std::set<std::string> Keys;
        for (const auto& Line : Sections[L])
        {
            const auto Equals = Line.find('=');
            const auto Key = FoldKey(Line.substr(0, Equals));
            if (L && (Equals == Line.npos || Seen.count(Key))) continue;
            Result += Line;
            if (Line.back() != '\n') Result += '\n';
            Keys.insert(Key);
        }
        Seen.insert(Keys.begin(), Keys.end());
    }
    return Result;
}
}
