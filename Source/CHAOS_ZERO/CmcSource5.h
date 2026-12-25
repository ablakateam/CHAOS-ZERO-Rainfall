#pragma once
#include "GameFramework/Controller.h"
#include "Engine/DataAsset.h"
#include "CmcSource5.generated.h"

// The player's camera, menus and input bindings remain on the game pawn.
// This controller conveys the requested facing to the stock CMC pawn.
UCLASS()
class ACmcSource5 : public AController
{
 GENERATED_BODY()
public:
 static bool Enabled();
 // Hand foot placement to the shared action layer. Used by both characters.
 static bool ConfigureFeet8(class UAnimInstance& Graph);
 static void ResetShowcase7(class USkeletalMeshComponent& Body,bool Entering);
};

// Cook the stock character's actual dependency tree, not every map,
// sample game mode and alternate character in the Fab project.
UCLASS()
class ULiveDependencies5 : public UDataAsset
{
 GENERATED_BODY()
public:
 UPROPERTY(EditAnywhere, Category="Movement") TSubclassOf<ACharacter> Driver;
};
