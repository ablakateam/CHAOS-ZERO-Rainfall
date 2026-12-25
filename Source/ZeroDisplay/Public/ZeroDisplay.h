#pragma once

#include "CoreMinimal.h"
#include "DisplayPolicy.h"

namespace ZeroDisplay
{
struct FMonitor : FOutput
{
    FString ID;
    void* Handle = nullptr;
    bool Primary = false;
};

struct FStartup
{
    bool Enabled = false;
    bool Recovering = false;
    FMode Confirmed;
    FMode Requested;
    FString Notice;
};

ZERODISPLAY_API const FStartup& Startup();
ZERODISPLAY_API TArray<FMonitor> Monitors();
ZERODISPLAY_API bool SaveMode(FMode Confirmed, bool Pending);
ZERODISPLAY_API bool Journal(const TCHAR* Event, FMode Requested, const FMonitor& Monitor,
    FSize Actual = {}, int ActualMode = -1, const FString& RHI = {}, const FString& GPU = {}, const FString& Driver = {});
}
