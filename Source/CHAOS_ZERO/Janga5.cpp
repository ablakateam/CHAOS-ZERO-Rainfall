#include "Janga5.h"
#include "Zero.h"
#include "City37.h"
#include "Pall11.h"
#include "Contact41.inl"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraParameterStore.h"
#include "NiagaraSystem.h"
#include "UObject/StrongObjectPtr.h"

namespace Janga5
{
enum EPack : uint8 { Core,Wave,Impact,Aerial,Midair,Fuel,Plume,Fire,Camp,SkyA,SkyB,Twister,Count };
struct FPack {const TCHAR* Stem;float Seconds;float Angle;};
constexpr FPack Packs[]={
 {TEXT("buildingimplosion01"),2.2f,.07f}, {TEXT("dustshockwave"),2.9f,.07f},
 {TEXT("grenadedustimpact"),4.4f,.07f},   {TEXT("aerialexplosion"),4.5f,.24f},
 {TEXT("midairexplosion01"),2.4f,.24f},   {TEXT("gasolineexplosion01"),2.5f,.24f},
 {TEXT("fireplume"),9.8f,.10f},           {TEXT("fire01"),9.8f,.10f},
 {TEXT("smallcampfire"),9.8f,.10f},       {TEXT("cloudpack_a"),0.f,.07f},
 {TEXT("cloudpack_b"),0.f,.07f},          {TEXT("tornadolooping"),4.8f,.07f}
};
static_assert(UE_ARRAY_COUNT(Packs)==Count);
struct FBlast
{
 const TCHAR* Cue;
 EPack Lead,Trail;
 float Width;
};
constexpr FBlast Blasts[]={
 {TEXT("Blast_01_Breach"), Midair,Fuel,426.f}, {TEXT("Blast_02_Vault"), Fuel,Aerial,532.f},
 {TEXT("Blast_03_Double"), Aerial,Midair,678.f},{TEXT("Blast_04_Horizon"), Aerial,Fuel,746.f},
 {TEXT("Blast_05_Grid"), Midair,Aerial,218.f},   {TEXT("Blast_06_Bedrock"), Fuel,Midair,604.f},
 {TEXT("Blast_07_Cascade"), Midair,Aerial,633.f},{TEXT("Blast_08_Zero"), Aerial,Fuel,791.f}
};
struct FLayer
{
 EPack Pack;
 FVector P;
 float Width,Opacity;
};
struct FStyle
{
 float Phase=-1.f,Angle=0.f,Rate=1.f,Scale=1.f,Size=0.f;
 FLinearColor Tint=FLinearColor::White;
 int32 View=INDEX_NONE;
};
struct FActive
{
 TWeakObjectPtr<UNiagaraComponent> System;
 TWeakObjectPtr<AActor> Site;
 // Pooled instance controllers defer user parameters. Keep the new
 // material alive until the component and its binding are released.
 TStrongObjectPtr<UMaterialInstanceDynamic> Material;
 float Age=0.f,Width=0.f,Rate=1.f,Phase=0.f;
 int32 Group=0;
 EPack Pack=Core;
 bool Title=false,Bound=false,Checked=false;
};
struct FProjection
{
 TStrongObjectPtr<UNiagaraSystem> System;
 TStrongObjectPtr<UMaterialInterface> Material;
};
struct FAssets
{
 FProjection Views[3];
 int32 Loaded=0;
 FStyle Last;
};
struct FDrop
{
 FVector P,V;
 float Age=0.f,Radius=1.f;
};

static void Release(UNiagaraComponent* C)
{
 if(!IsValid(C))return;
 const bool Pooled=C->PoolingMethod==ENCPoolMethod::ManualRelease;
 if(C->IsActive())C->DeactivateImmediate();
 if(!IsValid(C))return;
 if(Pooled)C->ReleaseToPool();
 else C->DestroyComponent(); // fx.NiagaraComponentPool.Enabled=0
}
}

#include "Hybrid6.inl"
#include "Pane7.inl"

struct FJangaRuntime5
{
 Janga5::FAssets Library[Janga5::Count];
 Janga5::FHybrid6 Hybrid;
 Janga5::FPane7 Facets;
 bool Cycles=false;
 FRandomStream Dice;
 TArray<Janga5::FActive> Active;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Spray;
 TArray<Janga5::FDrop> Drops;
 TArray<FTransform> Draw;
 FString Trace;
 int32 Serial=0,Retired=0,Reclaimed=0,Skipped=0,Timeouts=0,Checked=0,BadBindings=0;
 bool Title=false,Paused=false;
 double LastGust=-100.,LastDrop=-100.;

 int32 Limit(const AZeroRunner& G) const {return G.Quality==0?20:G.Quality==1?28:40;}

 bool Load(AZeroRunner& G)
 {
  Dice.Initialize(int32(uint32(G.Seed)^0x92b7c501u));
  Cycles=FPackageName::DoesPackageExist(TEXT("/Game/Zero/Janga5/NS_fire01_a7"));
  const TCHAR* const Suffixes[]={TEXT(""),Cycles?TEXT("_a7"):TEXT("_a6"),Cycles?TEXT("_b7"):TEXT("_b6")};
  for(int32 I=0;I<Janga5::Count;++I){
   auto& Set=Library[I];
   for(const TCHAR* Suffix:Suffixes){
   const FString Stem=FString(Janga5::Packs[I].Stem)+Suffix;
   const FString Prefix=TEXT("/Game/Zero/Janga5/");
   const FString NS=Prefix+TEXT("NS_")+Stem,M=Prefix+TEXT("M_")+Stem;
   const bool HasNS=FPackageName::DoesPackageExist(NS),HasMat=FPackageName::DoesPackageExist(M);
   if(*Suffix&&!HasNS&&!HasMat)continue; // Pre-R6 cook.
   if(!HasNS||!HasMat){
    UE_LOG(LogTemp,Warning,TEXT("Janga5 missing %s or %s"),*NS,*M);return false;
   }
   auto* System=LoadObject<UNiagaraSystem>(nullptr,*(NS+TEXT(".NS_")+Stem));
   auto* Material=LoadObject<UMaterialInterface>(nullptr,*(M+TEXT(".M_")+Stem));
   if(!System||!Material||!System->IsValid()||System->GetNumEmitters()!=1)return false;
   const FNiagaraParameterStore& Params=System->GetExposedParameters();
   const FNiagaraVariable Surface(FNiagaraTypeDefinition::GetUMaterialDef(),TEXT("User.Janga5"));
   const FNiagaraVariable Size(FNiagaraTypeDefinition::GetVec2Def(),TEXT("User.Size5"));
   if(!Params.FindParameterOffset(Surface)||!Params.FindParameterOffset(Size)||Params.GetUObject(Surface)!=Material)
    return false;
   auto& View=Set.Views[Set.Loaded++];
   View.System.Reset(System);
   View.Material.Reset(Material);
   }
   if(Cycles&&Set.Loaded!=(I==Janga5::SkyA||I==Janga5::SkyB?2:3))return false;
  }
  Hybrid.Init(G.Seed);
  Facets.Init(G.Seed);
  Active.Reserve(40);
  Drops.Reserve(48);Draw.Reserve(48);
  if(!G.PerfTitle&&(G.Capture||G.Test||G.Demo||G.KeyTest))
   Trace=TEXT("frame,engine,clock_s,event_id,event,cue,slot,pack,instance,x_cm,y_cm,z_cm,width_cm,phase,angle_rad,rate,scale,r,g,b,alpha,active_layers,spawn_ms,distance_m,anchor_error_cm,status,view\n");
  return true;
 }

 Janga5::FStyle Vary(const Janga5::FLayer& L)
 {
  using namespace Janga5;
  const auto& Last=Library[L.Pack].Last;
  const bool Sky=L.Pack==SkyA||L.Pack==SkyB;
  const bool Heat=L.Pack==Plume||L.Pack==Fire||L.Pack==Camp;
  const float Range=Sky||Heat?1.f:.084f;
  const float Spread=Packs[L.Pack].Angle;
  FStyle V;
  const int32 Loaded=Library[L.Pack].Loaded;
  // Select a genuinely different camera projection on consecutive uses.
  // View 0 is the R5 shot, followed by whichever alternate views shipped.
  V.View=Last.View<0||Loaded<2?Dice.RandRange(0,Loaded-1):(Last.View+Dice.RandRange(1,Loaded-1))%Loaded;
  if(Cycles&&Loaded>1){
   // Lead with a physical Cycles view. Keep dust on the feathered variants
   // throughout its lifetime, including alternating repeat impacts.
   if(Last.View<0)V.View=1+V.View%(Loaded-1);
   if(Loaded==3&&(L.Pack==Core||L.Pack==Wave||L.Pack==Impact)&&Last.View>=1)V.View=3-Last.View;
  }
  V.Phase=Dice.FRandRange(0.f,Range);
  V.Angle=Dice.FRandRange(-Spread,Spread);
  // Require separation from the last successful instance of THIS pack,
  // even when different members of the same bundle are interleaved.
  if(Last.Phase>=0.f){
   if(FMath::Abs(V.Phase-Last.Phase)<Range*.25f)
    V.Phase=FMath::Fmod(Last.Phase+Range*Dice.FRandRange(.35f,.65f),Range);
   if(FMath::Abs(V.Angle-Last.Angle)<.043f)
    V.Angle=Last.Angle>0.f?Dice.FRandRange(-Spread,-.046f):Dice.FRandRange(.046f,Spread);
  }
  V.Rate=Dice.FRandRange(.92f,1.12f);
  V.Scale=Dice.FRandRange(.86f,.92f);
  V.Size=L.Width*Dice.FRandRange(.91f,1.08f);
  const float Warm=Dice.FRandRange(-.078f,.088f);
  V.Tint=FLinearColor(1.f+Warm,1.f+.32f*Warm,1.f-Warm,L.Opacity*Dice.FRandRange(.9f,1.f));
  return V;
 }

 void Log(const AZeroRunner& G,const TCHAR* Kind,const FString& Cue,const Janga5::FLayer& L,
          int32 Slot,const Janga5::FStyle& S,UNiagaraComponent* C,double Ms,const TCHAR* Status)
 {
  if(Trace.IsEmpty())return;
  const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
  Trace+=FString::Printf(TEXT("%d,%llu,%.6f,%d,%s,%s,%d,%s,%u,%.3f,%.3f,%.3f,%.3f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%d,%.6f,%.4f,%.6f,%s,%d\n"),
   G.Frame,(unsigned long long)GFrameCounter,double(G.Clock),Serial,Kind,*Cue,Slot,Janga5::Packs[L.Pack].Stem,
   C?C->GetUniqueID():0u,L.P.X,L.P.Y,L.P.Z,S.Size,S.Phase,S.Angle,S.Rate,S.Scale,
   S.Tint.R,S.Tint.G,S.Tint.B,S.Tint.A,Active.Num(),Ms,FVector::Dist(Lens,L.P)*.01,
   C?FVector::Dist(C->GetComponentLocation(),L.P):-1.,Status,S.View);
 }

 bool Emit(AZeroRunner& G,const TCHAR* Kind,const FString& Cue,TConstArrayView<Janga5::FLayer> Layers,
           AActor* Owner=nullptr,bool Sky=false)
 {
  using namespace Janga5;
  if(Layers.Num()<2||Layers.Num()>4||!G.GetWorld())return false;
  ++Serial;
  const int32 Budget=Limit(G);
  const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
  const bool Remote=FVector::DistSquared(Lens,Layers[0].P)>FMath::Square(3850.);
  // An emitter's authored life outlasts its last visible frame. If a
  // priority contact still cannot fit, retire the fading, farthest group
  // together. Keep attached fires and title clouds out of this pool.
  const bool Pin=FCString::Strcmp(Kind,TEXT("knockout"))==0;
  const bool Heavy=Pin||FCString::Strcmp(Kind,TEXT("slab"))==0||FCString::Strcmp(Kind,TEXT("tower"))==0;
  while(Budget-Active.Num()<2){
   float Best=-1.f;
   int32 Group=0;
   for(const auto& A:Active){
    auto* C=A.System.Get();
    if(A.Bound||A.Title||!C||A.Age<(Pin?.10f:.35f))continue;
    const float Progress=A.Phase+1.13f*A.Rate*A.Age/Packs[A.Pack].Seconds;
    // Spread reclamation across the district. Even a light contact may
    // replace an older plume that has already delivered its first wave.
    if(!Pin&&Progress<(Heavy?.48f:.55f))continue;
    const float Rank=Progress+FMath::Min(.33f,float(FVector::Dist(C->GetComponentLocation(),Lens))*.000065f);
    if(Rank>Best){Best=Rank;Group=A.Group;}
   }
   if(!Group)break;
   for(int32 I=Active.Num()-1;I>=0;--I)if(Active[I].Group==Group){
    Release(Active[I].System.Get());
    Active.RemoveAtSwap(I,1,EAllowShrinking::No);++Reclaimed;
   }
  }
  const bool Crowded=Active.Num()>=Budget/2;
  const int32 N=FMath::Min3(Layers.Num(),Budget-Active.Num(),G.Quality==0||Remote||Crowded?2:4);
  if(N<2){
   ++Skipped;Log(G,Kind,Cue,Layers[0],-1,{},nullptr,0.,TEXT("budget"));return false;
  }
  // Reserve capacity for actual collisions even under sustained smoke.
  while(Hybrid.Parcels.Num()>Budget-Active.Num()-N)Hybrid.Remove(Hybrid.Parcels.Num()-1);
  FStyle Styles[4];
  UNiagaraComponent* Parts[4]={};
  UMaterialInstanceDynamic* Materials[4]={};
  const double Begin=Trace.IsEmpty()?0.:FPlatformTime::Seconds();
  auto Abort=[&](){
   for(auto* C:Parts)Release(C);
   ++Skipped;Log(G,Kind,Cue,Layers[0],-1,{},nullptr,0.,TEXT("failed"));return false;
  };
  for(int32 I=0;I<N;++I){
   const FLayer& L=Layers[I];
   if(L.P.ContainsNaN()||!FMath::IsFinite(L.Width)||L.Width<=0.f)return Abort();
   for(int32 J=0;J<I;++J)if(Layers[J].Pack==L.Pack)return Abort();
   const FStyle& V=(Styles[I]=Vary(L));
   const auto& Set=Library[L.Pack].Views[V.View];
   auto* C=UNiagaraFunctionLibrary::SpawnSystemAtLocation(G.GetWorld(),Set.System.Get(),L.P,
     FRotator::ZeroRotator,FVector::OneVector,false,false,ENCPoolMethod::ManualRelease,false);
   Parts[I]=C;
   if(!C||C->GetAsset()!=Set.System.Get())return Abort();
   auto* MID=UMaterialInstanceDynamic::Create(Set.Material.Get(),C);
   if(!MID)return Abort();
   Materials[I]=MID;
   MID->SetScalarParameterValue(TEXT("Phase5"),V.Phase);
   MID->SetScalarParameterValue(TEXT("Angle5"),V.Angle);
   MID->SetScalarParameterValue(TEXT("Rate5"),V.Rate);
   MID->SetScalarParameterValue(TEXT("Scale5"),V.Scale);
   MID->SetVectorParameterValue(TEXT("Tint5"),V.Tint);
   C->SetVariableMaterial(TEXT("User.Janga5"),MID);
   C->SetVariableVec2(TEXT("User.Size5"),FVector2D(V.Size,V.Size));
  }
  for(int32 I=0;I<N;++I){
   Parts[I]->Activate(true);
   if(!Parts[I]->IsActive())return Abort();
  }
  const double Ms=Trace.IsEmpty()?0.:(FPlatformTime::Seconds()-Begin)*1000.;
  for(int32 I=0;I<N;++I){
   const auto& L=Layers[I];
   Library[L.Pack].Last=Styles[I];
   FActive& Live=Active.AddDefaulted_GetRef();
   Live.Group=Serial;Live.Phase=Styles[I].Phase;Live.Rate=Styles[I].Rate;
   Live.Pack=L.Pack;Live.System=Parts[I];Live.Title=Sky;
   Live.Material.Reset(Materials[I]);Live.Width=Styles[I].Size;
   Live.Bound=Owner!=nullptr;Live.Site=Owner;
   Log(G,Kind,Cue,L,I,Styles[I],Parts[I],Ms,TEXT("spawn"));
  }
  return true;
 }

 // Use the same physical film and M_Spray37 material as the street.
 // Limit simultaneous crowns to 48 droplets in one instanced draw.
 void Splash(AZeroRunner& G,FVector P,float Energy,bool Body=false)
 {
  if(!G.Life37||!G.Block||Drops.Num()>24||G.Clock-LastDrop<.16)return;
  const double Floor=G.PavingZ(P),Film=G.Life37->Film38(G,P,Floor);
  if(Film<1.85||FMath::Abs(P.Z-Floor)>10.)return;
  if(!Spray.IsValid()&&G.Mat("Spray37"))Spray=G.MakeStreaks(G.Block.Get(),false);
  if(!Spray.IsValid())return;
  LastDrop=G.Clock;
  P.Z=Floor+.85;
  G.Cue42("Splash",Body?"body_splash":"slab_splash",P,.27f+.24f*Energy);
  const float Pressure=.65f+.35f*Energy;
  const int32 Count5=FMath::Min(48-Drops.Num(),Film>=2.6?44:26);
  for(int32 I=0;I<Count5;++I){
   Janga5::FDrop& D=Drops.AddDefaulted_GetRef();
   const double A=(I+Dice.FRand())*UE_TWO_PI/Count5;
   const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
   D.P=P+Radial*Dice.FRandRange(8.f,32.f);
   D.V=Pressure*(Radial*Dice.FRandRange(198.f,525.f)+FVector::UpVector*Dice.FRandRange(166.f,366.f))
       +G.Wind37*.085;
   D.Radius=Dice.FRandRange(1.65f,3.45f)*FMath::Clamp(float(Film*.39),.8f,1.35f);
  }
#if !UE_BUILD_SHIPPING
  if(G.Capture&&!G.Folder.IsEmpty()&&G.Phase!=91&&FParse::Param(FCommandLine::Get(),TEXT("ZeroVoice5"))){
   FString Row=Contact41::Stamp(G)+FString::Printf(TEXT(",%d,%d,%.6f,%.6f,%.6f,%.6f\n"),
      int(Body),Count5,Film,P.X,P.Y,P.Z);
   Contact41::Append(G,TEXT("spray5.csv"),TEXT("frame,engine,clock_s,body,drops,film,x,y,z\n"),Row);
  }
#endif
 }

 void SprayTick(AZeroRunner& G,float Dt)
 {
  auto* C=Spray.Get();
  if(!C||Drops.IsEmpty())return;
  Draw.Reset();
  for(int32 I=Drops.Num()-1;I>=0;--I){
   auto& D=Drops[I];D.Age+=Dt;
   const double T=D.Age;
   const FVector P=D.P+D.V*T-FVector(0.,0.,490.*T*T);
   if(T>.65||P.Z<=G.PavingZ(P)){Drops.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
   const FVector V=D.V-FVector(0.,0.,980.*T);
   const double Width=D.Radius*(1.-.75*T);
   const FVector Eye5=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
   Draw.Emplace(FRotationMatrix::MakeFromYZ(V,(Eye5-P).GetSafeNormal()).ToQuat(),P,
     FVector(Width,Width+V.Size()*.031,1.)*.01);
  }
  if(Draw.IsEmpty()){C->SetVisibility(false);return;}
  // Grow on demand. Do not rebuild the entire ISM buffer each time a
  // drop lands. Retired entries sit below the street at negligible size.
  if(C->GetInstanceCount()<Draw.Num()){
   C->ClearInstances();
   C->AddInstances(Draw,false,true,false);
  }else{
   while(Draw.Num()<C->GetInstanceCount())
    Draw.Emplace(FQuat::Identity,FVector(0.,0.,-300.),FVector(.0001));
   C->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
  }
  if(!C->IsVisible())C->SetVisibility(true);
 }
};

void FJanga5::Init(AZeroRunner& G)
{
 Shutdown();
 const auto* Args=FCommandLine::Get();
 if(FParse::Param(Args,TEXT("ZeroLegacyFX5"))||FParse::Param(Args,TEXT("ZeroDustProof45"))||
    FParse::Param(Args,TEXT("ZeroDustControl45"))||FParse::Param(Args,TEXT("ZeroAlternate37")))return;
 auto Candidate=MakeShared<FJangaRuntime5>();
 if(Candidate->Load(G))State=Candidate;
 else UE_LOG(LogTemp,Warning,TEXT("Janga5 unavailable, retaining legacy effects for this world"));
}

void FJanga5::Clear()
{
 if(!State)return;
 State->Hybrid.Clear();
 State->Facets.Clear();
 for(auto& A:State->Active)Janga5::Release(A.System.Get());
 State->Active.Reset();
 if(auto* C=State->Spray.Get())C->DestroyComponent();
 State->Spray.Reset();State->Draw.Reset();State->Drops.Reset();
 State->LastGust=State->LastDrop=-100.;
 State->Title=State->Paused=false;
}

void FJanga5::Shutdown()
{
 Clear();
 State.Reset();
}

bool FJanga5::Save(const AZeroRunner& G) const
{
 if(!State||State->Trace.IsEmpty())return false;
 const auto& Air=State->Hybrid;
 int32 Loaded=0;
 for(const auto& Set:State->Library)Loaded+=Set.Loaded;
 const FString Stats=FString::Printf(TEXT("requests,skipped,timeouts,active,bindings_checked,bad_bindings,finished_envelopes,reclaimed_layers,views,wake_material,links,soot,dust,mist,collisions,peak_parcels,max_soot_s,cycles7,glass_material,facets,facet_ticks,wake7\n%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%d,%d,%d,%d,%d\n"),
      State->Serial,State->Skipped,State->Timeouts,State->Active.Num(),State->Checked,State->BadBindings,State->Retired,State->Reclaimed,
      Loaded,int32(Air.Wake.IsValid()),Air.Segments,Air.Soot,Air.Dust,Air.Mist,Air.Impacts,Air.Peak,Air.Longest,
      int32(State->Cycles),int32(State->Facets.Glass.IsValid()),State->Facets.Spawned,State->Facets.Shown,
      int32(Air.Wake.IsValid()&&Air.Wake->GetFName()==TEXT("M_Wake7")));
 return FFileHelper::SaveStringToFile(State->Trace,*(G.Folder/TEXT("janga5.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
        FFileHelper::SaveStringToFile(Stats,*(G.Folder/TEXT("janga5-summary.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void FJanga5::Tick(AZeroRunner& G,float Dt)
{
 using namespace Janga5;
 if(!State)return;
 for(int32 I=State->Active.Num()-1;I>=0;--I){
  auto& A=State->Active[I];
  auto* C=A.System.Get();
  if(C&&G.Paused42!=State->Paused)C->SetPaused(G.Paused42);
  if(!G.Paused42)A.Age+=Dt;
  if(C&&!State->Trace.IsEmpty()&&!A.Checked&&A.Age>.085f&&!C->IsComplete()){
   // Re-read the actual override after deferred writes have reached
   // the controller, including when a component has been recycled.
   bool OK=false;
   const FVector2D Size=C->GetVariableVec2(TEXT("User.Size5"),OK);
   const FNiagaraVariable Param(FNiagaraTypeDefinition::GetUMaterialDef(),TEXT("User.Janga5"));
   const FNiagaraParameterStore& Store=C->GetOverrideParameters();
   if(!OK||!Size.Equals(FVector2D(A.Width,A.Width),.01)||Store.GetUObject(Param)!=A.Material.Get())
    ++State->BadBindings;
   A.Checked=true;++State->Checked;
  }
  // Match the material envelope after the final atlas frame. Leave
  // one render frame of slack. Bound fire timelines loop separately.
  const bool Invisible=!A.Title&&!A.Bound&&
     A.Phase+1.13f*A.Rate*FMath::Max(0.f,A.Age-.055f)/Packs[A.Pack].Seconds>=1.f;
  if(Invisible)++State->Retired;
  const bool Expired=!A.Title&&A.Age>Packs[A.Pack].Seconds+.65f;
  if(!C||C->IsComplete()||Invisible||Expired||(A.Title&&!G.MenuActive)||(A.Bound&&!A.Site.IsValid())){
   if(Expired&&C&&!C->IsComplete())++State->Timeouts;
   Release(C);State->Active.RemoveAtSwap(I,1,EAllowShrinking::No);
  }
 }
 if(G.Paused42!=State->Paused)for(auto& A:State->Hybrid.Parcels)
  if(auto* C=A.System.Get())C->SetPaused(G.Paused42);
 State->Paused=G.Paused42;
 if(!G.Paused42){
  State->SprayTick(G,Dt);
  if(!G.MenuActive&&Dt>0.f){
   State->Hybrid.Advect(G,State->Library,State->Limit(G)-State->Active.Num(),Dt);
   State->Hybrid.Trail(G,Dt);
   State->Facets.Tick(G,Dt);
  }
 }
 if(G.MenuActive&&!State->Title){
  // These are two static cloud variants per layer, not adjacent frames
  // of a single animation. Both lie behind the title subject.
  const FLayer Sky[]={{SkyA,G.Home+FVector(4650.,-700.,1150.),3340.f,.34f},
                      {SkyB,G.Home+FVector(5100.,1050.,1420.),3190.f,.28f}};
  const FLayer Fog[]={{SkyB,G.Home+FVector(1820.,-540.,160.),1640.f,.075f},
                      {SkyA,G.Home+FVector(2150.,760.,180.),1760.f,.104f}};
  State->Emit(G,TEXT("title_sky"),TEXT("Wind_Alley_Loop"),Sky,nullptr,true);
  State->Emit(G,TEXT("title_fog"),TEXT("Wind_Alley_Loop"),Fog,nullptr,true);
 }
 State->Title=G.MenuActive;
}

bool FJanga5::Blast(AZeroRunner& G,const FString& Cue,FVector P,float Scale,bool Tower)
{
 using namespace Janga5;
 if(!State)return false;
 for(const FBlast& B:Blasts){
  if(Cue!=B.Cue)continue;
  const float Width=B.Width*FMath::Clamp(Scale,.42f,1.5f);
  const bool Dense=Cue==TEXT("Blast_07_Cascade")||Cue==TEXT("Blast_06_Bedrock");
  const bool Wide=Cue==TEXT("Blast_04_Horizon")||Cue==TEXT("Blast_02_Vault");
  TArray<FLayer,TInlineAllocator<4>> Layers;
  Layers.Add(FLayer{B.Lead,P,Width,.96f});
  const bool Deep=G.Pall11&&FPall11::Deep(G);
  if(Deep){
   if(Tower)G.Pall11->Ring(G,FVector(P.X,P.Y,G.PavingZ(P)),520.,1.f,5+2*G.Quality);
   else G.Pall11->Jet(G,P,FVector::UpVector,Width*.55,.5f,2);
  }else if(Tower){
   const FVector Base(P.X,P.Y,G.PavingZ(P));
   Layers.Add(FLayer{Core,Base,1290.f,.84f});
   State->Hybrid.Column(Base,Width*.68f);
  }
  Layers.Add(FLayer{B.Trail,P,Width*(Wide?1.08f:Dense?.93f:.68f),Dense?.78f:.59f});
  if(!Deep&&!Tower&&Dense)Layers.Add(FLayer{Impact,P,Width*.96f,.64f});
  if(Cue==TEXT("Blast_08_Zero"))Layers.Add(FLayer{Midair,P,Width*.51f,.39f});
  return State->Emit(G,Tower?TEXT("tower"):TEXT("blast"),Cue,Layers);
 }
 return false;
}

bool FJanga5::Wave(AZeroRunner& G,FVector P,float Scale)
{
 using namespace Janga5;
 if(!State)return false;
 P.Z=G.PavingZ(P);
 const float Width=FMath::Clamp(840.f*Scale,245.f,1480.f);
 const bool Gust=State->Library[Twister].Loaded>0&&G.Wind37.SizeSquared2D()>FMath::Square(Scale>=1.45f?60.:145.)&&
   G.Clock-State->LastGust>4.8&&G.Quality>0;
 if(G.Pall11&&FPall11::Deep(G)){
  G.Pall11->Ring(G,P,Width*.42,.62f*FMath::Clamp(Scale,.5f,1.4f),2+G.Quality);
  G.Cue42("Rocks","ground_wave",P,.23f*Scale);
  return true;
 }
 const FLayer Front[]={{Janga5::Wave,P,Width,.85f},{Impact,P,Width*.52f,.48f},{Twister,P,Width*.54f,.29f}};
 const bool Done=State->Emit(G,TEXT("ground_wave"),TEXT("Rocks"),MakeArrayView(Front,Gust?3:2));
 if(Done){
  if(Gust&&State->Active.Last().Pack==Twister)State->LastGust=G.Clock;
  G.Cue42("Rocks","ground_wave",P,.23f*Scale);
 }
 return Done;
}

bool FJanga5::Fracture(AZeroRunner& G,FVector P,float Scale,const FString& Cue)
{
 using namespace Janga5;
 if(!State)return false;
 if(G.Pall11&&FPall11::Deep(G)){
  const FVector Out=(G.Eye-P).GetSafeNormal2D(1.e-4,FVector::ForwardVector);
  G.Pall11->Jet(G,P,Out,560.*Scale,.55f,1+G.Quality);
  return true;
 }
 const FLayer L[]={{Core,P,620.f*Scale,.92f},{Impact,P,499.f*Scale,.80f}};
 return State->Emit(G,TEXT("facade_break"),Cue,L);
}

void FJanga5::Landing(AZeroRunner& G,FVector P,float Mass,float Gain,const FString& Cue)
{
 using namespace Janga5;
 if(!State||G.Crushed||G.Screen!=EScreen::Run)return;
 // A contact may be reported a few cm above the surface by the solver.
 // Match the actual footway, curb or asphalt under the contact.
 P.Z=G.PavingZ(P);
 const bool Heavy=Mass>=290.f;
 const float Drive=FMath::Clamp(Gain,.15f,1.f);
 const float Size=(Heavy?580.f:188.f)*(.58f+.89f*Drive);
 const FLayer Large[]={{Impact,P,Size*.91f,.93f},{Janga5::Wave,P,Size*.59f,.48f}};
 const FLayer Small[]={{Impact,P,Size,.56f},{Janga5::Wave,P,Size*1.12f,.26f}};
 if(Heavy&&G.Pall11&&FPall11::Deep(G)){
  G.Pall11->Thud(G,P+FVector(0.,0.,30.),Size*.62f,Drive);
  if(Drive>.55f)G.Pall11->Ring(G,P,Size*.34f,.42f*Drive,1+G.Quality);
  State->Splash(G,P,Drive);
  return;
 }
 const bool Spawned=Heavy?State->Emit(G,TEXT("slab"),Cue,Large):State->Emit(G,TEXT("chunk"),Cue,Small);
 if(Spawned)State->Splash(G,P,Drive);
}

void FJanga5::Glass(AZeroRunner& G,FVector P,FVector Normal,float Energy)
{
 if(State&&G.Screen==EScreen::Run)State->Facets.Release(G,P,Normal,Energy);
}

void FJanga5::Crack(AZeroRunner& G,FVector P,FVector Normal,float Energy)
{
 if(!State||G.Crushed||G.Screen!=EScreen::Run)return;
 const FVector N=Normal.GetSafeNormal();
 if(G.Pall11&&FPall11::Deep(G)){G.Pall11->Jet(G,P+N*8.,N,90.+110.*Energy,.28f+.3f*Energy,1);return;}
 const FVector Kick=N*(80.+140.*Energy)+FVector(0,0,65);
 State->Hybrid.Puff(G,State->Library,FMath::Min(10,State->Limit(G)-State->Active.Num()),
   Janga5::EAerosol6::Dust,P+N*8.,Kick,68.f+94.f*Energy);
}

bool FJanga5::Fire(AZeroRunner& G,const FFireSite& Site,float Scale,bool Spill)
{
 using namespace Janga5;
 if(!State||!Site.Glow.IsValid())return false;
 const FVector P=Site.P;
 const FLayer L[]={{Spill?Plume:Janga5::Fire,P,Scale*(Spill?438.f:370.f),.91f},
                   {Camp,P,Scale*232.f,.82f},
                   {Spill?Janga5::Fire:Plume,P,Scale*(Spill?291.f:483.f),.43f}};
 return State->Emit(G,Spill?TEXT("vehicle_fire"):TEXT("street_fire"),TEXT("Embers_Loop"),L,Site.Glow.Get());
}

bool FJanga5::Breach10(AZeroRunner& G,AActor* Site,FVector P,float Scale,bool Hot)
{
 using namespace Janga5;
 if(!State||!Site)return false;
 const FLayer Flames[]={{Janga5::Fire,P-FVector(0,0,34),Scale*230.f,.93f},{Plume,P,Scale*390.f,.55f},{Camp,P-FVector(0,0,30),Scale*150.f,.8f}};
 const FLayer Smoke[]={{Plume,P,Scale*330.f,.34f},{Camp,P-FVector(0,0,24),Scale*105.f,.5f}};
 return Hot?State->Emit(G,TEXT("breach_fire"),TEXT("Embers_Loop"),Flames,Site):State->Emit(G,TEXT("breach_smoke"),TEXT("Embers_Loop"),Smoke,Site);
}
bool FJanga5::Storey10(AZeroRunner& G,FVector P,FVector Normal,float Scale,int32 Step)
{
 using namespace Janga5;
 if(!State||G.Screen!=EScreen::Run)return false;
 const FVector N=Normal.GetSafeNormal(),Q=P+N*70.;
 if(G.Pall11&&FPall11::Deep(G)){
  // R13. Out of the seam on all sides, most of it to the front.
  G.Pall11->Jet(G,Q,N,980.*Scale,1.f,3+2*G.Quality);
  const FVector Along=FVector::CrossProduct(FVector::UpVector,N);
  if(G.Quality>0)G.Pall11->Jet(G,P-N*480.+Along*(Step%2?500.:-500.),Along*(Step%2?1.:-1.),700.*Scale,.8f,G.Quality);
  return true;
 }
 // The packs take turns, so that neighbouring storeys do not repeat one plume.
 const FLayer Burst[]={{Core,Q,1720.f*Scale,.95f},{Impact,Q-FVector(0,0,60),1380.f*Scale,.86f}};
 const FLayer Roll10[]={{Impact,Q,1560.f*Scale,.92f},{Janga5::Wave,Q-FVector(0,0,90),1240.f*Scale,.55f}};
 const bool Done=State->Emit(G,TEXT("storey"),TEXT("Rocks"),Step%2?MakeArrayView(Roll10,2):MakeArrayView(Burst,2));
 State->Hybrid.NextHit=0.f;
 State->Hybrid.Puff(G,State->Library,FMath::Min(10,State->Limit(G)-State->Active.Num()),EAerosol6::Dust,Q,N*165.+FVector(0,0,-60),900.f*Scale);
 return Done;
}
void FJanga5::Rise10(AZeroRunner& G,FVector Foot,float Width)
{
 using namespace Janga5;
 if(!State)return;
 Foot.Z=G.PavingZ(Foot);
 if(G.Pall11&&FPall11::Deep(G)){G.Pall11->Ring(G,Foot,620.,1.15f,6+4*G.Quality);return;}
 State->Hybrid.Column(Foot,Width);
 const FLayer Base[]={{Janga5::Wave,Foot,1480.f,.9f},{Core,Foot+FVector(0,0,40),1350.f,.88f},{Impact,Foot,1180.f,.7f}};
 State->Emit(G,TEXT("tower"),TEXT("Rocks"),Base);
}
void FJanga5::Shift10(AActor* Site,FVector Step)
{
 if(State&&Site)for(auto& A:State->Active)if(A.Bound&&A.Site.Get()==Site)if(auto* C=A.System.Get())C->AddWorldOffset(Step);
}
bool FJanga5::Knockout(AZeroRunner& G,FVector P)
{
 using namespace Janga5;
 if(!State)return false;
 for(int32 I=State->Active.Num()-1;I>=0;--I){
  const auto& A=State->Active[I];
  auto* C=A.System.Get();
  if(C&&!A.Title&&!A.Bound&&FVector::DistSquared(C->GetComponentLocation(),P)<FMath::Square(460.)){
   Release(C);State->Active.RemoveAtSwap(I,1,EAllowShrinking::No);
  }
 }
 // Keep the subject readable. Dust is attached to the contact, spray to
 // its footprint on wet paving only.
 const FLayer Dust[]={{Impact,P,224.f,.76f},{Core,P,303.f,.56f}};
 return State->Emit(G,TEXT("knockout"),TEXT("Concrete_Hit"),Dust);
}
bool FJanga5::BodyWater(AZeroRunner& G,FVector Hip)
{
 if(!State)return false;
 Hip.Z=G.PavingZ(Hip);
 const int32 Before=State->Drops.Num();
 State->Splash(G,Hip,.59f,true);
 return State->Drops.Num()>Before;
}
