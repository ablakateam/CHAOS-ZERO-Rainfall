#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RunnerBridge5.generated.h"

class UBlueprint;
class ACharacter;
class AZeroRunner;

// The Blueprint child owns the sample's generated struct, preserving its
// property GUIDs and the original CMC AnimBP's interface message.
UCLASS()
class URunnerBridge5 : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Nova|Bake")
 static bool InstallPawnInterface(UBlueprint* Pawn);
#endif
 static bool Available();
 static void Configure(AZeroRunner& Pawn);
 static void Publish(AZeroRunner& Pawn);
 // Gait and aim intent for a sample driver that has no player behind it.
 static void Intent(ACharacter& Driver,uint8 Gait,bool Aim);
 static void Input(AZeroRunner& Pawn,FVector Direction,uint8 Gait);
};
