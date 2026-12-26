#include "Zero.h"
#if !UE_BUILD_SHIPPING
#include "Duel8.h"
#include "Echo11.h"
#include "Edge13.h"
#include "BlackBox13.h"
#include "Recall13.h"
#include "Topple10.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Rival8.h"
#include "RunnerBridge5.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The films of R13 have a function of their own: AZeroRunner::Auto is as long as the compiler allows.
bool AZeroRunner::Reel13(int32 N,int32 Count,float Dt)
{
 auto Check=[&](bool OK,FString What){
  Checks++;if(!OK)Failures++;
  Report+=(OK?FString("PASS "):FString("FAIL "))+What+"\n";
 };
 if(Reel42=="Edge13")
#include "EdgeReview13.inl"
 else if(Reel42=="Press13")
#include "PressReview13.inl"
 else if(Reel42=="Study13")
#include "StudyReview13.inl"
 else if(Reel42=="Recall13")
#include "RecallReview13.inl"
 else if(Reel42=="Settings13")
#include "SettingsReview13.inl"
 else return false;
 return true;
}
#endif
