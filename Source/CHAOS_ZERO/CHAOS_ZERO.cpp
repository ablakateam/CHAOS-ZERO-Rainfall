#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "DisplayRuntime.h"

class FZeroGameModule final : public FDefaultGameModuleImpl
{
public:
 virtual void StartupModule() override
 {
  FDefaultGameModuleImpl::StartupModule();
  ZeroDisplay::StartJournal();
 }
 virtual void ShutdownModule() override
 {
  ZeroDisplay::StopJournal();
  FDefaultGameModuleImpl::ShutdownModule();
 }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FZeroGameModule, CHAOS_ZERO, "CHAOS_ZERO");
