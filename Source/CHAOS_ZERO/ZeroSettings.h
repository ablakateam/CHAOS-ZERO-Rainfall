#pragma once
#include "GameFramework/GameUserSettings.h"
#include "ZeroSettings.generated.h"

// A separate defaults section prevents the first build's desktop mode from carrying over.
UCLASS(Config=GameUserSettings)
class UZeroRainSettings : public UGameUserSettings
{
 GENERATED_BODY()
};
