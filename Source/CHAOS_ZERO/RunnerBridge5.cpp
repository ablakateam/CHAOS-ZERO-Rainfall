#include "RunnerBridge5.h"
#include "Zero.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"

namespace RunnerBridge5
{
const FName StateName(TEXT("MotionInputs5"));
}

#if WITH_EDITOR
#include "EdGraph/EdGraphSchema.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

bool URunnerBridge5::InstallPawnInterface(UBlueprint* Pawn)
{
 using namespace RunnerBridge5;
 if(!IsRunningCommandlet()||!Pawn||Pawn->ParentClass!=AZeroRunner::StaticClass())return false;
 UClass* Interface=LoadClass<UInterface>(nullptr,TEXT("/Game/Blueprints/BPI_SandboxCharacter_Pawn.BPI_SandboxCharacter_Pawn_C"));
 auto* Definition=LoadObject<UScriptStruct>(nullptr,TEXT("/Game/Blueprints/Data/S_CharacterPropertiesForAnimation.S_CharacterPropertiesForAnimation"));
 if(!Interface||!Definition)return false;
 FEdGraphPinType Type;
 Type.PinCategory=UEdGraphSchema_K2::PC_Struct;
 Type.PinSubCategoryObject=Definition;
 if(FBlueprintEditorUtils::FindNewVariableIndex(Pawn,StateName)==INDEX_NONE&&
    !FBlueprintEditorUtils::AddMemberVariable(Pawn,StateName,Type))return false;
 if(!Pawn->GeneratedClass->ImplementsInterface(Interface)&&
    !FBlueprintEditorUtils::ImplementNewInterface(Pawn,Interface->GetClassPathName()))return false;
 TArray<UEdGraph*> Graphs;
 Pawn->GetAllGraphs(Graphs);
 for(auto* Graph:Graphs){
  if(Graph->GetFName()!=TEXT("Get_PropertiesForAnimation"))continue;
  TArray<UK2Node_FunctionResult*> Results;
  Graph->GetNodesOfClass(Results);
  if(Results.Num()!=1)return false;
  auto* Result=Results[0];
  for(auto* Pin:Result->Pins)if(Pin->Direction==EGPD_Input&&Pin->PinType.PinSubCategoryObject==Definition){
   if(Pin->LinkedTo.IsEmpty()){
    FGraphNodeCreator<UK2Node_VariableGet> Creator(*Graph);
    auto* Getter=Creator.CreateNode(false);
    Getter->NodePosX=Result->NodePosX-330;
    Getter->NodePosY=Result->NodePosY+160;
    Getter->VariableReference.SetSelfMember(StateName);
    Creator.Finalize();
    if(!Getter->GetValuePin()||!Graph->GetSchema()->TryCreateConnection(Getter->GetValuePin(),Pin))return false;
   }
   FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Pawn);
   FKismetEditorUtilities::CompileBlueprint(Pawn);
   return Pawn->Status!=BS_Error&&Pawn->GeneratedClass->ImplementsInterface(Interface)
       &&FindFProperty<FStructProperty>(Pawn->GeneratedClass,StateName)!=nullptr;
  }
 }
 return false;
}
#endif

// Class selection happens at spawn. Tools and H415 replays can run without
// the generated Game Animation Sample content installed.
bool URunnerBridge5::Available()
{
 return !FParse::Param(FCommandLine::Get(),TEXT("ZeroLegacyMotion"))&&
   FPackageName::DoesPackageExist(TEXT("/Game/Zero/GAS5/BP_NovaRunner5"))&&
   FPackageName::DoesPackageExist(TEXT("/Game/Zero/GAS5/ABP_NovaCMC"));
}

UClass* AZeroMode::GetDefaultPawnClassForController_Implementation(AController* Player)
{
 if(URunnerBridge5::Available()){
  if(UClass* Pawn=LoadClass<AZeroRunner>(nullptr,TEXT("/Game/Zero/GAS5/BP_NovaRunner5.BP_NovaRunner5_C")))return Pawn;
  UE_LOG(LogTemp,Error,TEXT("Missing CMC pawn class"));
 }
 return Super::GetDefaultPawnClassForController_Implementation(Player);
}

void URunnerBridge5::Configure(AZeroRunner& G)
{
 if(!G.Motion5)return;
 auto* M=G.GetCharacterMovement();
 M->bUseControllerDesiredRotation=true;
 M->bOrientRotationToMovement=false;
 M->RotationRate=FRotator(0,360,0);
 M->JumpZVelocity=500.f;
 M->AirControl=.25f;
 M->GravityScale=1.f;
 M->MinAnalogWalkSpeed=150.f;
 M->MaxWalkSpeed=500.f;
 M->MaxWalkSpeedCrouched=225.f;
 M->bUseSeparateBrakingFriction=false;
 M->BrakingFrictionFactor=0.f;
 M->BrakingFriction=3.f;
 M->BrakingDecelerationWalking=2000.f;
 M->GroundFriction=5.f;
 M->MaxAcceleration=800.f;
}

void URunnerBridge5::Input(AZeroRunner& G,FVector Direction,uint8 Gait)
{
 auto* M=G.GetCharacterMovement();
 const double Angle=FMath::Abs(FRotator::NormalizeAxis(Direction.Rotation().Yaw-G.Look.Yaw));
 const float Side=FMath::Clamp(float(Angle-45.)/35.f,0.f,1.f);
 const float Back=FMath::Clamp(float(Angle-100.)/35.f,0.f,1.f);
 // Sample Curve_StrafeSpeedMap, sampled every five degrees in CmcDefaults5.
 G.Gait5=Gait;
 M->MaxWalkSpeed=Gait==0?200.f-Side*20.f-Back*30.f:Gait==1?500.f-Side*150.f-Back*50.f:700.f;
 M->MaxWalkSpeedCrouched=225.f-Side*25.f-Back*20.f;
 G.AddMovementInput(Direction.GetSafeNormal2D());
}

namespace RunnerBridge5
{
// Keep GUID-suffixed BP names confined to this adapter. Resolve only the
// reflection metadata once per loaded structure. Never alias different types.
struct FState
{
 UScriptStruct* Type;
 void* Address;
 FState(FStructProperty& Prop, void* Container)
  :Type(Prop.Struct),Address(Prop.ContainerPtrToValuePtr<void>(Container)){}
 FProperty* Field(FName Key) const
 {
  check(IsInGameThread());
  static TMap<TWeakObjectPtr<UScriptStruct>,TMap<FName,FProperty*>> Cache;
  auto& Map=Cache.FindOrAdd(Type);
  if(Map.IsEmpty())for(TFieldIterator<FProperty> It(Type);It;++It){
   FString Member=It->GetName(), Prefix, Suffix;
   if(Member.Split(TEXT("_"),&Prefix,&Suffix))Member=MoveTemp(Prefix);
   Map.Add(FName(*Member),*It);
  }
  return Map.FindRef(Key);
 }
 template<typename T> void Set(FName Key,const T& Value) const
 {
  auto* Prop=CastField<FStructProperty>(Field(Key));
  if(Prop&&Prop->Struct==TBaseStructure<T>::Get())
   *Prop->ContainerPtrToValuePtr<T>(Address)=Value;
  else UE_LOG(LogTemp,Warning,TEXT("Unexpected CMC type %s"),*Key.ToString());
 }
 void Flag(FName Key,bool Value) const
 {
  if(auto* Prop=CastField<FBoolProperty>(Field(Key)))Prop->SetPropertyValue_InContainer(Address,Value);
 }
 void Number(FName Key,double Value) const
 {
  if(auto* Prop=CastField<FNumericProperty>(Field(Key))){
   auto* Ptr=Prop->ContainerPtrToValuePtr<void>(Address);
   if(Prop->IsFloatingPoint())Prop->SetFloatingPointPropertyValue(Ptr,Value);
   else Prop->SetIntPropertyValue(Ptr,static_cast<uint64>(Value));
  }
 }
};
}

void URunnerBridge5::Intent(ACharacter& Driver,uint8 Gait,bool Aim)
{
 auto* Prop=FindFProperty<FStructProperty>(Driver.GetClass(),TEXT("CharacterInputState"));
 if(!Prop)return;
 RunnerBridge5::FState Keys(*Prop,&Driver);
 Keys.Flag(TEXT("WantsToSprint"),Gait==2);
 Keys.Flag(TEXT("WantsToWalk"),Gait==0);
 Keys.Flag(TEXT("WantsToAim"),Aim);
 Keys.Flag(TEXT("WantsToStrafe"),true);
}

void URunnerBridge5::Publish(AZeroRunner& G)
{
 using namespace RunnerBridge5;
 if(G.Source5&&G.SourceController5){
  G.SourceController5->SetControlRotation(G.Look);
  if(G.PC)G.PC->SetControlRotation(G.Look);
  if(auto* Intent=FindFProperty<FStructProperty>(G.Source5->GetClass(),TEXT("CharacterInputState"))){
   FState Keys(*Intent,G.Source5.Get());
   Keys.Flag(TEXT("WantsToSprint"),G.Gait5==2);
   Keys.Flag(TEXT("WantsToWalk"),G.Gait5==0);
   // In GAS, idle turns require aim intent and >=50 degrees of yaw
   // error. A carried prop keeps the gaze coupled to the camera at rest.
   // Never slow an ordinary run to the sample's aiming gait.
   const auto* M=G.Source5->GetCharacterMovement();
   const bool Tracking=G.Screen==EScreen::Run&&M->IsMovingOnGround()&&
       M->Velocity.SizeSquared2D()<4.&&G.Source5->GetPendingMovementInputVector().IsNearlyZero();
   Keys.Flag(TEXT("WantsToAim"),Tracking||G.Shoulder>.1f||G.Charging||G.Zoom);
   Keys.Flag(TEXT("WantsToStrafe"),true);
  }
  return;
 }
 auto* State=FindFProperty<FStructProperty>(G.GetClass(),StateName);
 if(!State)return;
 auto* M=G.GetCharacterMovement();
 const auto V=G.GetVelocity();
 const auto A=M->GetCurrentAcceleration();
 const auto Speed=V.Size2D();
 const bool Aim=G.Shoulder>.1f||G.Charging||G.Zoom;
 const bool Air=M->IsFalling();
 const bool Sprint=G.Gait5==2;
 M->MaxAcceleration=Sprint?FMath::Clamp(800.-1.25*(Speed-300.),300.,800.):800.;
 M->GroundFriction=Sprint?FMath::Clamp(5.-Speed*.004,3.,5.):5.;
 if(G.PC)G.PC->SetControlRotation(G.Look);
 const FRotator Heading(0.,G.Look.Yaw,0.);
 const double Angle=Speed>3.?FRotator::NormalizeAxis(V.Rotation().Yaw-G.Look.Yaw):0.;
 const auto& Floor=M->CurrentFloor;
 FState S(*State,&G);
 S.Number(TEXT("MovementMode"),Air?1:0);
 S.Number(TEXT("RotationMode"),Aim?2:1);
 S.Number(TEXT("Stance"),0);
 S.Number(TEXT("Gait"),G.Gait5);
 S.Number(TEXT("MovementDirection"),FMath::Abs(Angle)<=60.?0:FMath::Abs(Angle)>=120.?1:Angle<0.?3:5);
 S.Set(TEXT("ActorTransform"),G.GetActorTransform());
 S.Set(TEXT("Velocity"),V);
 S.Set(TEXT("InputAcceleration"),A);
 S.Number(TEXT("CurrentMaxAcceleration"),M->GetMaxAcceleration());
 S.Number(TEXT("CurrentMaxDeceleration"),M->GetMaxBrakingDeceleration());
 S.Set(TEXT("OrientationIntent"),Heading);
 S.Set(TEXT("AimingRotation"),G.Look);
 S.Number(TEXT("SteeringTime"),.2);
 S.Flag(TEXT("JustLanded"),!Air&&G.WasInAir5);
 if(Air)G.LandingSpeed5=V;
 S.Set(TEXT("LandVelocity"),G.LandingSpeed5);
 S.Set(TEXT("GroundNormal"),Floor.IsWalkableFloor()?FVector(Floor.HitResult.ImpactNormal):FVector::UpVector);
 S.Set(TEXT("GroundLocation"),Floor.IsWalkableFloor()?FVector(Floor.HitResult.ImpactPoint):M->GetActorFeetLocation());
 if(auto* InputState=CastField<FStructProperty>(S.Field(TEXT("InputState")))){
  FState Keys(*InputState,S.Address);
  Keys.Flag(TEXT("WantsToSprint"),Sprint);
  Keys.Flag(TEXT("WantsToWalk"),G.Gait5==0);
  Keys.Flag(TEXT("WantsToAim"),Aim);
  Keys.Flag(TEXT("WantsToStrafe"),true);
 }
 G.WasInAir5=Air;
}
