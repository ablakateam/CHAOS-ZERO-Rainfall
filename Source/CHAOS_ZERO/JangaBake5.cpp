#include "JangaBake5.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshOperations.h"
#include "MeshElementRemappings.h"
#include "PhysicsEngine/BodySetup.h"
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
#include "NiagaraUserRedirectionParameterStore.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

// Reuse the editor-only stack operations implemented in ImplosionBake45.cpp.
namespace Implosion45
{
UNiagaraNodeFunctionCall* Module(UNiagaraScript* Script,FName Name,UPackage* Package);
bool Option(UNiagaraNodeFunctionCall* Call,FName Name,const TCHAR* Label);
bool Input(UNiagaraScript* Script,UNiagaraNodeFunctionCall* Call,const FCompileConstantResolver& Resolver,
           const FString& Emitter,FName Name,float Value);
}

namespace JangaBake5
{
constexpr TCHAR Folder[]=TEXT("/Game/Zero/Janga5/");
constexpr TCHAR Stamp[]=TEXT("RainfallJanga5");

bool Matches(UNiagaraNodeFunctionCall* Call,FName Name,const TCHAR* Label)
{
 for(const auto* Pin:Call->Pins){
  if(!Pin||Pin->Direction!=EGPD_Input||Pin->PinName!=Name||Pin->bOrphanedPin)continue;
  const auto* Enum=Cast<UEnum>(Pin->PinType.PinSubCategoryObject.Get());
  if(!Enum||!Pin->LinkedTo.IsEmpty())return false;
  for(int32 I=0;I<Enum->NumEnums();++I)
   if(Enum->GetNameStringByIndex(I)==Pin->DefaultValue||Enum->GetNameByIndex(I).ToString()==Pin->DefaultValue)
    return Enum->GetDisplayNameTextByIndex(I).ToString()==Label;
  return false;
 }
 return false;
}
}

bool UJangaBake5::BuildJanga(const FString& Pack,UMaterialInterface* Material,FVector2D Pivot,
                             float Duration,float MaximumSize,bool VerifyOnly)
{
 using namespace JangaBake5;
 const auto Fail=[&](const TCHAR* Why){
  UE_LOG(LogTemp,Error,TEXT("Janga5 %s: %s"),*Pack,Why);
  return false;
 };
 static const TSet<FString> Allowed={
  TEXT("buildingimplosion01"),TEXT("dustshockwave"),TEXT("grenadedustimpact"),
  TEXT("aerialexplosion"),TEXT("midairexplosion01"),TEXT("gasolineexplosion01"),
  TEXT("fireplume"),TEXT("fire01"),TEXT("smallcampfire"),
  TEXT("cloudpack_a"),TEXT("cloudpack_b"),TEXT("tornadolooping")};
 // WO6-5 projections need their own renderer pivot, measured from the
 // optical alpha edge at this angle. Keep the original system immutable.
 FString Base=Pack;
 if(Base.EndsWith(TEXT("_a6"))||Base.EndsWith(TEXT("_b6"))||
    Base.EndsWith(TEXT("_a7"))||Base.EndsWith(TEXT("_b7")))Base.LeftChopInline(3);
 if(!IsRunningCommandlet()||!Allowed.Contains(Base)||!FMath::IsWithinInclusive(Duration,.1f,60.f)||
    !FMath::IsWithinInclusive(MaximumSize,100.f,8000.f)||Pivot.ContainsNaN()||
    Pivot.X<0.||Pivot.X>1.||Pivot.Y<0.||Pivot.Y>1.)return Fail(TEXT("Invalid recipe"));
 const bool Sky=Pack.StartsWith(TEXT("cloudpack_"));
 const TCHAR* Loop=Sky?TEXT("Infinite"):TEXT("Once");
 const FString MatName=TEXT("M_")+Pack;
 if(!IsValid(Material)||Material->GetPathName()!=FString(Folder)+MatName+TEXT(".")+MatName||
    !Material->GetMaterial()||!Material->GetMaterial()->GetUsageByFlag(MATUSAGE_NiagaraSprites))
  return Fail(TEXT("Expected the pack's lit Niagara base material"));

 const FString Name=TEXT("NS_")+Pack;
 const FString Path=FString(Folder)+Name;
 const FString ObjectPath=Path+TEXT(".")+Name;
 const bool Fresh=!FPackageName::DoesPackageExist(Path);
 const FString Recipe=FString::Printf(TEXT("1|%s|%.8f|%.8f|%.5f|%.1f"),*Pack,Pivot.X,Pivot.Y,Duration,MaximumSize);
 UNiagaraSystem* System=nullptr;
 if(Fresh){
  if(VerifyOnly||FindObject<UObject>(nullptr,*ObjectPath))return Fail(TEXT("Missing or occupied path"));
  auto* Template=LoadObject<UNiagaraEmitter>(nullptr,
   TEXT("/Niagara/DefaultAssets/Templates/Emitters/SingleLoopingParticle.SingleLoopingParticle"));
  if(!Template)return Fail(TEXT("SingleLoopingParticle unavailable"));
  auto* NewPackage=CreatePackage(*Path);
  System=NewObject<UNiagaraSystem>(NewPackage,FName(*Name),RF_Public|RF_Standalone|RF_Transactional);
  UNiagaraSystemFactoryNew::InitializeSystem(System,true);
  FNiagaraEditorUtilities::AddEmitterToSystem(*System,*Template,Template->GetExposedVersion().VersionGuid);
 }else{
  System=LoadObject<UNiagaraSystem>(nullptr,*ObjectPath);
  if(!System||System->GetPathName()!=ObjectPath||System->GetOutermost()->GetMetaData().GetValue(System,Stamp)!=Recipe)
   return Fail(TEXT("Unknown asset or outdated recipe"));
 }
 System->WaitForCompilationComplete(false,false);
 if(System->GetEmitterHandles().Num()!=1)return Fail(TEXT("Expected a single independent emitter"));
 auto* Package=System->GetOutermost();
 auto& Handle=System->GetEmitterHandles()[0];
 auto Instance=Handle.GetInstance();
 auto* Data=Handle.GetEmitterData();
 if(!Handle.GetIsEnabled()||!Data||!Instance.Emitter||Instance.Emitter->GetOuter()!=System||
    Data->GetRenderers().Num()!=1)return Fail(TEXT("Expected an owned sprite emitter"));
 auto* Sprite=Cast<UNiagaraSpriteRendererProperties>(Data->GetRenderers()[0]);
 if(!Sprite||Sprite->GetOutermost()!=Package)return Fail(TEXT("Renderer ownership mismatch"));
 auto* Update=System->GetSystemUpdateScript();
 UNiagaraScript* Spawn=Data->SpawnScriptProps.Script;
 auto* State=Implosion45::Module(Update,TEXT("SystemState"),Package);
 auto* EmitterState=Implosion45::Module(Data->EmitterUpdateScriptProps.Script,TEXT("EmitterState"),Package);
 auto* Init=Implosion45::Module(Spawn,TEXT("InitializeParticle"),Package);
 if(!State||!EmitterState||!Init||!Implosion45::Module(Spawn,TEXT("SpawnBurst_Instantaneous"),Package))
  return Fail(TEXT("Template stack mismatch"));
 const FNiagaraVariable Surface(FNiagaraTypeDefinition::GetUMaterialDef(),TEXT("User.Janga5"));
 const FNiagaraVariable Size(FNiagaraTypeDefinition::GetVec2Def(),TEXT("User.Size5"));
 FNiagaraParameterStore& Exposed=System->GetExposedParameters();
 // Renderer-bound size bypasses the CPU particle attribute read by dynamic
 // bounds calculation. Enclose the farthest rotated corner at maximum scale.
 const FVector2D Far(FMath::Max(Pivot.X,1.-Pivot.X),FMath::Max(Pivot.Y,1.-Pivot.Y));
 const double Radius=Far.Size()*MaximumSize+10.;
 const FBox Bounds{FVector(-Radius),FVector(Radius)};
 const float DefaultSize=MaximumSize*.45f;
 if(Fresh){
  System->Modify();
  Instance.Emitter->Modify();
  if(Data->GetParent().Emitter)Data->RemoveParent();
  Data->bLocalSpace=true;
  Data->SimTarget=ENiagaraSimTarget::CPUSim;
  Data->CalculateBoundsMode=ENiagaraEmitterCalculateBoundMode::Fixed;
  Data->FixedBounds=Bounds;
  System->bFixedBounds=true;
  System->SetFixedBounds(Bounds);
  if(!Exposed.AddParameter(Surface)||!Exposed.AddParameter(Size))return Fail(TEXT("Cannot add user parameters"));
  Exposed.SetUObject(Material,Surface);
  if(!Exposed.SetParameterValue(FVector2f(DefaultSize,DefaultSize),Size))return Fail(TEXT("Size default"));
  if(!Implosion45::Option(State,TEXT("Loop Behavior"),Loop)||
     !Implosion45::Option(EmitterState,TEXT("Life Cycle Mode"),TEXT("System"))||
     !Implosion45::Input(Update,State,FCompileConstantResolver(System,Update->GetUsage()),FString(),
                         TEXT("Loop Duration"),Duration)||
     !Implosion45::Input(Spawn,Init,FCompileConstantResolver(Instance,Spawn->GetUsage()),
                         Instance.Emitter->GetUniqueEmitterName(),TEXT("Uniform Sprite Size"),DefaultSize))
    return Fail(TEXT("Cannot set emitter lifecycle or size"));

  Sprite->Modify();
  Sprite->Material=Material;
  Sprite->MaterialUserParamBinding.Parameter=Surface;
  Sprite->SubImageSize=FVector2D(1.,1.);
  Sprite->bSubImageBlend=false;
  Sprite->CutoutMode=ENiagaraSpriteCutoutMode::None;
  Sprite->CutoutTexture=nullptr;
  Sprite->PivotInUVSpace=Pivot;
  Sprite->FacingMode=ENiagaraSpriteFacingMode::FaceCameraPosition;
  Sprite->Alignment=ENiagaraSpriteAlignment::Unaligned;
  const FVersionedNiagaraEmitterBase Owner(Instance.Emitter,Instance.Version);
  Sprite->SpriteSizeBinding.SetValue(Size.GetName(),Owner,Sprite->GetCurrentSourceMode());
  for(auto* Binding:{&Sprite->SpriteRotationBinding,&Sprite->PivotOffsetBinding})
   Binding->SetValue(NAME_None,Owner,Sprite->GetCurrentSourceMode());
  Sprite->PostEditChange();
  System->PostEditChange();
  System->RequestCompile(true);
  System->WaitForCompilationComplete(false,false);
 }
 if(System->HasOutstandingCompilationRequests()||!System->IsValid()||Data->GetParent().Emitter||
    !Data->bLocalSpace||Data->SimTarget!=ENiagaraSimTarget::CPUSim||
    !System->bFixedBounds||!System->GetFixedBounds().Equals(Bounds,.02)||
    Data->CalculateBoundsMode!=ENiagaraEmitterCalculateBoundMode::Fixed||!Data->FixedBounds.Equals(Bounds,.02)||
    Sprite->Material!=Material||Sprite->SubImageSize!=FVector2D(1.,1.)||Sprite->bSubImageBlend||
    !Sprite->PivotInUVSpace.Equals(Pivot,.00001)||Sprite->FacingMode!=ENiagaraSpriteFacingMode::FaceCameraPosition||
    Sprite->MaterialUserParamBinding.Parameter!=Surface||
    Sprite->SpriteSizeBinding.GetParamMapBindableVariable()!=Size||!Sprite->SpriteSizeBinding.CanBindToHostParameterMap()||
    !Exposed.FindParameterOffset(Surface)||!Exposed.FindParameterOffset(Size)||
    Exposed.GetUObject(Surface)!=Material||
    !Exposed.GetParameterValue<FVector2f>(Size).Equals(FVector2f(DefaultSize,DefaultSize),.001f)||
    !Matches(State,TEXT("Loop Behavior"),Loop)||!Matches(EmitterState,TEXT("Life Cycle Mode"),TEXT("System")))
  return Fail(TEXT("Lifecycle, bounds, material, parameter or compile validation failed"));
 if(Fresh){
  Package->GetMetaData().SetValue(System,Stamp,*Recipe);
  FAssetRegistryModule::AssetCreated(System);
  Package->MarkPackageDirty();
  const FString Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
  FSavePackageArgs Save;
  Save.TopLevelFlags=RF_Public|RF_Standalone;
  if(!UPackage::SavePackage(Package,System,*Filename,Save)||!FPackageName::DoesPackageExist(Path))
   return Fail(TEXT("Could not save system"));
 }
 UE_LOG(LogTemp,Display,TEXT("Janga5 %s: %.3fs, %s, %.1fcm max, verify=%d"),
        *Pack,Duration,Loop,MaximumSize,int32(VerifyOnly));
 return true;
}

// Keep the original simple collision. Only remove the disconnected cosmetic
// tetrahedra emitted by Shape39.py. Never edit the source cell or a GC asset.
bool UJangaBake5::RefineSlab6(UStaticMesh* Source,UStaticMesh* Copy,bool VerifyOnly)
{
 if(!Source||!Copy||Source==Copy||Source->GetName()!=Copy->GetName())return false;
 const FString Cell=Source->GetName();
 if(Cell.Len()!=7||!Cell.StartsWith(TEXT("Cell38"))||Cell[6]<TEXT('0')||Cell[6]>TEXT('5')||
    Source->GetOutermost()->GetName()!=FString(TEXT("/Game/Zero/Kit/"))+Cell||
    Copy->GetOutermost()->GetName()!=FString(TEXT("/Game/Zero/Spall6/"))+Cell)return false;
 auto* Body=Source->GetBodySetup();
 auto* Other=Copy->GetBodySetup();
 if(!Body||!Other||Body==Other||Body->AggGeom.GetElementCount()==0||
    Body->GetCollisionTraceFlag()==CTF_UseComplexAsSimple)return false;
 const FGuid Collision=Body->AggGeom.MakeDDCKey();
 if(Source->GetNumLODs()!=1||Copy->GetNumLODs()!=1||Source->GetStaticMaterials().Num()!=3||
    Copy->GetStaticMaterials().Num()!=3)return false;
 for(int32 I=0;I<3;++I){
  const auto& A=Source->GetStaticMaterials()[I];
  const auto& B=Copy->GetStaticMaterials()[I];
  if(A.MaterialSlotName!=B.MaterialSlotName||A.MaterialInterface!=B.MaterialInterface)return false;
 }
 const FBox Original=Source->GetBoundingBox();
 const FMeshDescription* Input=Source->GetMeshDescription(0);
 FMeshDescription* Mesh=Copy->GetMeshDescription(0);
 if(!Input||!Mesh||Input==Mesh)return false;
 const int32 Expected=990+150*((Cell[6]-TEXT('0'))%3);
 if(Input->Triangles().Num()!=Expected||Mesh->Triangles().Num()!=Expected-(VerifyOnly?184:0))return false;
 TSet<FTriangleID> Visited;
 TArray<FTriangleID> Remove;
 int32 Bars=0,Shells=0;
 for(const FTriangleID Start:Mesh->Triangles().GetElementIDs()){
  if(Visited.Contains(Start))continue;
  TArray<FTriangleID> Connected;
  Connected.Add(Start);Visited.Add(Start);
  for(int32 I=0;I<Connected.Num();++I){
   for(const FTriangleID Face:Mesh->GetTriangleAdjacentTriangles(Connected[I])){
    if(!Visited.Contains(Face)){Connected.Add(Face);Visited.Add(Face);}
   }
  }
  if(Connected.Num()==4){
   TSet<FVertexID> Corners;
   for(const FTriangleID Face:Connected){
    if(Mesh->GetTrianglePolygonGroup(Face).GetValue()!=0)return false;
    for(const FVertexID Point:Mesh->GetTriangleVertices(Face))Corners.Add(Point);
   }
   if(Corners.Num()!=4)return false;
   Remove.Append(Connected);
  }else if(Connected.Num()==20)++Bars;
  else if(Connected.Num()==Expected-244)++Shells;
  else return false;
 }
 if(Bars!=3||Shells!=1||Remove.Num()!=(VerifyOnly?0:184))return false;
 if(!VerifyOnly){
  Mesh->DeleteTriangles(Remove);
  FElementIDRemappings Remap;
  Mesh->Compact(Remap);
  if(Mesh->Triangles().Num()!=Expected-184)return false;
  Copy->CommitMeshDescription(0);
  TArray<FText> Errors;
  Copy->Build(true,&Errors);
  if(!Errors.IsEmpty())return false;
  // Gameplay sizes bodies from their extended bounds. Retain both origin
  // and scale even where a former decorative chip was the outermost point.
  Copy->SetNegativeBoundsExtension(FVector::ZeroVector);
  Copy->SetPositiveBoundsExtension(FVector::ZeroVector);
  Copy->CalculateExtendedBounds();
  const FBox New=Copy->GetBoundingBox();
  const FVector Neg=New.Min-Original.Min,Pos=Original.Max-New.Max;
  if(FMath::Min(Neg.GetMin(),Pos.GetMin())<-.01||FMath::Max(Neg.GetMax(),Pos.GetMax())>5.)return false;
  Copy->SetNegativeBoundsExtension(Neg.ComponentMax(FVector::ZeroVector));
  Copy->SetPositiveBoundsExtension(Pos.ComponentMax(FVector::ZeroVector));
  Copy->CalculateExtendedBounds();
 }
 const FBox Current=Copy->GetBoundingBox();
 Other=Copy->GetBodySetup();
 return Other&&Other!=Body&&Other->GetCollisionTraceFlag()==Body->GetCollisionTraceFlag()&&
        Other->AggGeom.MakeDDCKey()==Collision&&Copy->GetNumTriangles(0)==Source->GetNumTriangles(0)-184&&
        Current.Min.Equals(Original.Min,.01)&&Current.Max.Equals(Original.Max,.01);
}
#include "Flange7.inl"
#endif
