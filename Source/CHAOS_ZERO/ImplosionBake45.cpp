#include "ImplosionBake45.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraphPin.h"
#include "Materials/Material.h"
#include "Misc/PackageName.h"
#include "NiagaraEditorUtilities.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraNodeFunctionCall.h"
#include "NiagaraParameterMapHistory.h"
#include "NiagaraScript.h"
#include "NiagaraScriptSource.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraStackFunctionInputBinder.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemFactoryNew.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace Implosion45
{
constexpr float Duration=1.883333f;
constexpr float Size=560.f;
constexpr TCHAR PackagePath[]=TEXT("/Game/Zero/NS_Implosion45");
constexpr TCHAR AssetName[]=TEXT("NS_Implosion45");
constexpr TCHAR Stamp[]=TEXT("RainfallImplosionBake");

bool Fail(const TCHAR* What)
{
 UE_LOG(LogTemp,Error,TEXT("Implosion45: %s"),What);
 return false;
}

// The script assets referenced by function calls belong to the plugin.
// Change only pins and rapid-iteration inputs on this system's own copies.
UNiagaraNodeFunctionCall* Module(UNiagaraScript* Script,FName Name,UPackage* Package)
{
 auto* Source=Script?Cast<UNiagaraScriptSource>(Script->GetLatestSource()):nullptr;
 if(!Source||!Source->NodeGraph||Source->GetOutermost()!=Package)return nullptr;
 UNiagaraNodeFunctionCall* Result=nullptr;
 for(auto& Node:Source->NodeGraph->Nodes){
  auto* Call=Cast<UNiagaraNodeFunctionCall>(Node);
  if(!Call||!Call->FunctionScript||Call->FunctionScript->GetFName()!=Name)continue;
  if(Result||Call->GetOutermost()!=Package)return nullptr;
  Result=Call;
 }
 return Result;
}

bool Option(UNiagaraNodeFunctionCall* Call,FName Name,const TCHAR* Label)
{
 for(auto* Pin:Call->Pins){
  if(!Pin||Pin->Direction!=EGPD_Input||Pin->PinName!=Name||Pin->bOrphanedPin)continue;
  const auto* Enum=Cast<UEnum>(Pin->PinType.PinSubCategoryObject.Get());
  if(!Enum||!Pin->LinkedTo.IsEmpty())return false;
  for(int32 I=0;I<Enum->NumEnums();++I){
   if(Enum->GetDisplayNameTextByIndex(I).ToString()!=Label)continue;
   Pin->Modify();
   Pin->DefaultValue=Enum->GetNameStringByIndex(I);
   Call->MarkNodeRequiresSynchronization(TEXT("Implosion45 lifecycle"),true);
   return true;
  }
 }
 UE_LOG(LogTemp,Error,TEXT("Implosion45: missing %s.%s"),*Call->GetName(),*Name.ToString());
 return false;
}

bool Input(UNiagaraScript* Script,UNiagaraNodeFunctionCall* Call,const FCompileConstantResolver& Resolver,
           const FString& Emitter,FName Name,float Value)
{
 FNiagaraStackFunctionInputBinder Binder;
 FText Error;
 if(!Binder.TryBind(Script,{},Resolver,Emitter,Call,Name,FNiagaraTypeDefinition::GetFloatDef(),true,Error)){
  UE_LOG(LogTemp,Error,TEXT("Implosion45: input %s: %s"),*Name.ToString(),*Error.ToString());
  return false;
 }
 Binder.SetValue<float>(Value);
 return true;
}
}

bool UImplosionBake45::BuildDust(UMaterialInterface* Material)
{
 using namespace Implosion45;
 if(!IsValid(Material)||!Material->GetMaterial()||
    !Material->GetMaterial()->GetUsageByFlag(MATUSAGE_NiagaraSprites))return Fail(TEXT("Material requires Niagara sprites"));
 const FString ObjectPath=FString(PackagePath)+TEXT(".")+AssetName;
 const bool Fresh=!FPackageName::DoesPackageExist(PackagePath);
 UNiagaraSystem* System=nullptr;
 if(Fresh){
  auto* TemplateEmitter=LoadObject<UNiagaraEmitter>(nullptr,
   TEXT("/Niagara/DefaultAssets/Templates/Emitters/SingleLoopingParticle.SingleLoopingParticle"));
  if(!TemplateEmitter)return Fail(TEXT("Missing SingleLoopingParticle"));
  auto* Package=CreatePackage(PackagePath);
  if(!Package||FindObjectFast<UObject>(Package,FName(AssetName)))return Fail(TEXT("Target already exists in memory"));
  System=NewObject<UNiagaraSystem>(Package,FName(AssetName),RF_Public|RF_Standalone|RF_Transactional);
  UNiagaraSystemFactoryNew::InitializeSystem(System,true);
  FNiagaraEditorUtilities::AddEmitterToSystem(*System,*TemplateEmitter,TemplateEmitter->GetExposedVersion().VersionGuid);
 }else{
  System=LoadObject<UNiagaraSystem>(nullptr,*ObjectPath);
  if(!System||System->GetPathName()!=ObjectPath||
     System->GetOutermost()->GetMetaData().GetValue(System,Stamp)!=TEXT("1"))
   return Fail(TEXT("Refusing to overwrite an unknown asset"));
 }
 System->WaitForCompilationComplete(false,false);
 if(System->GetEmitterHandles().Num()!=1)return Fail(TEXT("Expected one emitter"));
 auto* Package=System->GetOutermost();
 auto& Handle=System->GetEmitterHandles()[0];
 auto Instance=Handle.GetInstance();
 auto* Data=Handle.GetEmitterData();
 if(!Handle.GetIsEnabled()||!Data||!Instance.Emitter||Instance.Emitter->GetOuter()!=System||
    Data->GetRenderers().Num()!=1)return Fail(TEXT("Expected an owned sprite emitter"));
 auto* Sprite=Cast<UNiagaraSpriteRendererProperties>(Data->GetRenderers()[0]);
 if(!Sprite||Sprite->GetOutermost()!=Package)return Fail(TEXT("Renderer ownership mismatch"));
 System->Modify();
 Instance.Emitter->Modify();
 if(Data->GetParent().Emitter)Data->RemoveParent();
 Data->bLocalSpace=true;
 Data->SimTarget=ENiagaraSimTarget::CPUSim;
 auto* Update=System->GetSystemUpdateScript();
 UNiagaraScript* Spawn=Data->SpawnScriptProps.Script;
 auto* State=Module(Update,TEXT("SystemState"),Package);
 auto* EmitterState=Module(Data->EmitterUpdateScriptProps.Script,TEXT("EmitterState"),Package);
 auto* Init=Module(Spawn,TEXT("InitializeParticle"),Package);
 if(!State||!EmitterState||!Init||!Module(Spawn,TEXT("SpawnBurst_Instantaneous"),Package))
  return Fail(TEXT("Single-particle template graph changed"));

 // The template emits one burst at age zero. Its particle lifetime follows
 // Emitter.CurrentLoopDuration, now inherited from this one-shot system.
 if(!Option(State,TEXT("Loop Behavior"),TEXT("Once"))||
    !Option(EmitterState,TEXT("Life Cycle Mode"),TEXT("System")))return Fail(TEXT("Cannot set one-shot lifecycle"));
 if(!Input(Update,State,FCompileConstantResolver(System,Update->GetUsage()),FString(),TEXT("Loop Duration"),Duration)||
    !Input(Spawn,Init,FCompileConstantResolver(Instance,Spawn->GetUsage()),Instance.Emitter->GetUniqueEmitterName(),
           TEXT("Uniform Sprite Size"),Size))return false;

 Sprite->Modify();
 Sprite->Material=Material;
 Sprite->SubImageSize=FVector2D(1.,1.);
 Sprite->bSubImageBlend=false;
 Sprite->CutoutMode=ENiagaraSpriteCutoutMode::None;
 Sprite->CutoutTexture=nullptr;
 Sprite->PivotInUVSpace=FVector2D(.5,.732877);
 Sprite->FacingMode=ENiagaraSpriteFacingMode::FaceCameraPosition;
 Sprite->Alignment=ENiagaraSpriteAlignment::Unaligned;
 const FVersionedNiagaraEmitterBase Owner(Instance.Emitter,Instance.Version);
 for(auto* Binding:{&Sprite->SpriteRotationBinding,&Sprite->PivotOffsetBinding})
  Binding->SetValue(NAME_None,Owner,Sprite->GetCurrentSourceMode());
 Sprite->PostEditChange();
 System->PostEditChange();
 System->RequestCompile(true);
 System->WaitForCompilationComplete(false,false);
 if(System->HasOutstandingCompilationRequests()||!System->IsValid()||Data->GetParent().Emitter||
    Sprite->Material!=Material||Sprite->SubImageSize!=FVector2D(1.,1.)||
    Sprite->PivotInUVSpace!=FVector2D(.5,.732877))return Fail(TEXT("System validation failed"));
 Package->GetMetaData().SetValue(System,Stamp,TEXT("1"));
 if(Fresh)FAssetRegistryModule::AssetCreated(System);
 Package->MarkPackageDirty();
 const FString Filename=FPackageName::LongPackageNameToFilename(PackagePath,FPackageName::GetAssetPackageExtension());
 FSavePackageArgs Save;
 Save.TopLevelFlags=RF_Public|RF_Standalone;
 Save.SaveFlags=SAVE_NoError;
 if(!UPackage::SavePackage(Package,System,*Filename,Save)||!FPackageName::DoesPackageExist(PackagePath))
  return Fail(TEXT("Could not save NS_Implosion45"));
 UE_LOG(LogTemp,Display,TEXT("Implosion45 saved %s, %.6fs, %.0f cm, %s"),PackagePath,Duration,Size,*Material->GetPathName());
 return true;
}
#endif
