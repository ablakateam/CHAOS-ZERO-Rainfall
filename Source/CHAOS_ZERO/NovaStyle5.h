#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"

// The H508 B1 is a permanent fallback for local checkouts without the
// private assets. Explicit comparison flags continue to select earlier looks.
namespace NovaStyle5
{
inline bool Automatic()
{
 static const bool Use=!FParse::Param(FCommandLine::Get(),TEXT("ZeroOriginalB1"))&&
  !FParse::Param(FCommandLine::Get(),TEXT("ZeroLegacyFace"))&&
  !FParse::Param(FCommandLine::Get(),TEXT("ZeroSkin45"))&&
  !FParse::Param(FCommandLine::Get(),TEXT("ZeroB15"))&&
  FPackageName::DoesPackageExist(TEXT("/Game/Zero/B15/SK_NovaB1"))&&
  FPackageName::DoesPackageExist(TEXT("/Game/Zero/B15/G_Nova15"))&&
  FPackageName::DoesPackageExist(TEXT("/Game/Zero/PortraitFix5/SM_WrapU5"))&&
  FPackageName::DoesPackageExist(TEXT("/Game/Zero/PortraitFix5/M_U5_Nova40Leather"));
 return Use;
}
inline bool Detail(){return Automatic()||FParse::Param(FCommandLine::Get(),TEXT("ZeroB15"));}
inline bool Garment(){return Automatic()||FParse::Param(FCommandLine::Get(),TEXT("ZeroB15Garment5"));}
inline bool Umber(){return Automatic()||FParse::Param(FCommandLine::Get(),TEXT("ZeroPortraitFix5"));}
}
