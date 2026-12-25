#include "NovaFace7.h"
#include "Zero.h"
#include "Components/LODSyncComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#if UE_BUILD_DEVELOPMENT
#include "GroomInstance.h"
#include "RenderingThread.h"
#endif

namespace NovaFace7
{
static int Variant()
{
    // V2 selected after the H708 comparison. Keep V0 and V1 for review.
    constexpr int Selected = 2;
#if UE_BUILD_DEVELOPMENT
    static const int Override = []()
    {
        int Choice = 0;
        return FParse::Value(FCommandLine::Get(), TEXT("ZeroFace7="), Choice)
            && Choice >= 0 && Choice <= 2 ? Choice : -1;
    }();
    if (Override >= 0) return Override;
#endif
    return Selected;
}

static bool BindMaps(USkeletalMeshComponent* Face, int Which, bool Weather)
{
    // Resolve slots by name on the original assembled mesh. Do not change
    // its skeleton, head geometry, animation deltas or eyelids.
    struct FLayer
    {
        const TCHAR* Slot;
        const TCHAR* Prefix;
        bool Iris;
    };
    static constexpr FLayer Layers[] = {
        {TEXT("eyeLeft_shader_shader"), TEXT("T_EyeIrisL"), true},
        {TEXT("eyeRight_shader_shader"), TEXT("T_EyeIrisR"), true},
        {TEXT("head_LOD1_shader_shader"), TEXT("T_Head_LOD1"), false},
        {TEXT("head_LOD3_shader_shader"), TEXT("T_Head_LOD1"), false},
        {TEXT("head_LOD57_shader_shader"), TEXT("T_Head_LOD5to7"), false}
    };
    TSet<UTexture*> Bound;
    for (const FLayer& Layer : Layers)
    {
        const int Index = Face->GetMaterialIndex(FName(Layer.Slot));
        auto* Material = Index < 0 ? nullptr : Face->CreateDynamicMaterialInstance(Index);
        if (!Material)
        {
            UE_LOG(LogTemp, Error, TEXT("Face7 slot missing %s"), Layer.Slot);
            return false;
        }
        const auto Set = [&](const TCHAR* Label, const TCHAR* Suffix)
        {
            const FString Name = FString(Layer.Prefix) + Suffix;
            FString Package = FString::Printf(TEXT("/Game/Face7/V%d/Nova6A/Face/Baked/%s"), Which, *Name);
            if (Weather && !Layer.Iris)
                Package = Name.EndsWith(TEXT("_N")) ? TEXT("/Game/Face7/Wet/Common/")+Name
                    : FString::Printf(TEXT("/Game/Face7/Wet/V%d/%s"), Which, *Name);
            if (Which == 2 && Weather && !Layer.Iris && Name.EndsWith(TEXT("_BC")))
            {
                const FString Crown = TEXT("/Game/Face7/Crown/")+Name;
                if (FPackageName::DoesPackageExist(Crown))
                {
                    Package = Crown;
                    UE_LOG(LogTemp,Display,TEXT("Face7 crown %s"),*Name);
                }
            }
            auto* Map = FPackageName::DoesPackageExist(Package)
                ? LoadObject<UTexture2D>(nullptr, *(Package+TEXT(".")+Name)) : nullptr;
            if (!Map)
            {
                UE_LOG(LogTemp, Error, TEXT("Face7 texture missing %s"), *Package);
                return false;
            }
            const FName Key(Label);
            Material->SetTextureParameterValue(Key, Map);
            if (Material->K2_GetTextureParameterValue(Key) != Map)
            {
                UE_LOG(LogTemp, Error, TEXT("Face7 rejected %s on %s"), Label, Layer.Slot);
                return false;
            }
            Bound.Add(Map);
            return true;
        };
        if (!Set(Layer.Iris ? TEXT("Iris Basecolor Baked") : TEXT("Basecolor Baked"), TEXT("_BC"))) return false;
        if (!Layer.Iris && !Set(TEXT("SRMF Baked"), TEXT("_SRMF"))) return false;
        if (Weather && !Layer.Iris && !Set(TEXT("Normal Baked"), TEXT("_N"))) return false;
    }
    return Bound.Num() == (Weather ? 8 : 6);
}

// Width is stored in centimetres. Match the order used by the renderer:
// component overrides, asset overrides, then the imported strand diameter.
// Preserve the groom binding and animated brow shape. No extra draw calls.
static void ShapeBrows(UGroomComponent* Groom)
{
    const auto* Asset = Groom->GroomAsset.Get();
    if (!Asset || Asset->GetFName() != TEXT("Eyebrows_L_Shaded")) return;
    const auto& Source = Asset->GetHairGroupsRendering();
    const auto& Data = Asset->GetHairGroupsPlatformData();
    bool Changed = false;
    for (int32 I=0; I<Groom->GroomGroupsDesc.Num(); ++I)
    {
        if (!Source.IsValidIndex(I) || !Data.IsValidIndex(I)) continue;
        FHairGroupDesc& D = Groom->GroomGroupsDesc[I];
        const auto& S = Source[I].GeometrySettings;
        const float Width = D.HairWidth_Override ? D.HairWidth :
            S.HairWidth_Override ? S.HairWidth : float(Data[I].Strands.BulkData.Header.MaxRadius)*2.f;
        const float Root = D.HairRootScale_Override ? D.HairRootScale : S.HairRootScale;
        const float Tip = D.HairTipScale_Override ? D.HairTipScale : S.HairTipScale;
        if (!FMath::IsFinite(Width) || Width<=0.f || !FMath::IsFinite(Root) || !FMath::IsFinite(Tip)) continue;
        D.HairWidth = FMath::Max(Width, FMath::Min(Width*1.55f, .015f));
        D.HairWidth_Override = true;
        D.HairRootScale = FMath::Max(Root, FMath::Min(1.16f*Root, 1.75f));
        D.HairRootScale_Override = true;
        // Thicken the base more than the tip, preserving natural asymmetry.
        D.HairTipScale = Tip*FMath::Sqrt(Width/D.HairWidth);
        D.HairTipScale_Override = true;
        Changed = true;
        UE_LOG(LogTemp, Display, TEXT("Face7 brow group=%d width=%.6f->%.6f root=%.5f->%.5f tip=%.5f->%.5f"),
            I, Width, D.HairWidth, Root, D.HairRootScale, Tip, D.HairTipScale);
    }
    if (Changed) Groom->UpdateHairGroupsDescAndInvalidateRenderState();
}

static void ColorHair(UGroomComponent* Groom, bool Brows, int Which)
{
    // Calibrate the groom's actual materials. The card atlas scatters
    // less light than the fine strands on the crown and ponytail.
    const bool DarkBrow = Brows && Which == 2;
    if (DarkBrow) ShapeBrows(Groom);
    const float Melanin = DarkBrow ? .998f : Brows ? .96f : Which == 1 ? .88f : .98f;
    for (int Index = 0; Index < Groom->GetNumMaterials(); ++Index)
    {
        auto* Original = Groom->GetMaterial(Index);
        if (!Original) continue;
        auto* Material = Groom->CreateDynamicMaterialInstance(Index, Original);
        if (!Material) continue;
        const bool Strands7 = Which == 2 && !Brows &&
            Original->GetFName() == TEXT("MI_WI_Hair_S_LowPonytail_Hair");
        const bool Cards7 = Which == 2 && !Brows &&
            Original->GetFName() == TEXT("MI_WI_Hair_S_LowPonytail_Hair_Cards");
        Material->SetScalarParameterValue(TEXT("hairMelanin"), Cards7 ? .94f : Melanin);
        Material->SetScalarParameterValue(TEXT("hairRedness"), .012f);
        const float Roughness = DarkBrow ? .56f : Brows ? .48f : Which == 1 ? .35f : .39f;
        // HairBxDF carries strand reflection in transmission. Adjust
        // the fibre response directly and keep the skin lights unchanged.
        Material->SetScalarParameterValue(TEXT("HairRoughness"), Strands7 ? .50f : Cards7 ? .47f : Roughness);
        if (Strands7 || Cards7 || DarkBrow)
            UE_LOG(LogTemp, Display, TEXT("Face7 response material=%s roughness=%.3f"),
                *Original->GetName(), Material->K2_GetScalarParameterValue(TEXT("HairRoughness")));
        if (DarkBrow)
        {
            Material->SetScalarParameterValue(TEXT("MelaninVariationFine"), .065f);
            Material->SetScalarParameterValue(TEXT("MelaninVariationRough"), .075f);
            // The masked card material has its own coverage response.
            // Never force a card-only groom onto an unavailable strand LOD.
            if (Original->GetFName() == TEXT("MI_WI_Eyebrows_L_Shaded_Facial_Hair"))
            {
                const float Power = Material->K2_GetScalarParameterValue(TEXT("OpacityPowNear"));
                if (Power>.45f)
                    Material->SetScalarParameterValue(TEXT("OpacityPowNear"), FMath::Max(.45f,.76f*Power));
                UE_LOG(LogTemp, Display, TEXT("Face7 brow opacity_near_pow=%.4f->%.4f"),
                    Power, Material->K2_GetScalarParameterValue(TEXT("OpacityPowNear")));
            }
        }
        Material->SetScalarParameterValue(TEXT("WhiteAmount"), 0.f);
        Material->SetScalarParameterValue(TEXT("LightAmount"), 0.f);
        Material->SetScalarParameterValue(TEXT("HighlightsIntensity"), 0.f);
        Material->SetScalarParameterValue(TEXT("OmbreIntensity"), 0.f);
        UE_LOG(LogTemp, Display, TEXT("Face7 hair material=%s index=%d melanin=%.3f"),
            *Original->GetName(), Index, Material->K2_GetScalarParameterValue(TEXT("hairMelanin")));
    }
}

static bool WearRain(AZeroRunner& Game)
{
    const TCHAR* MeshPath = TEXT("/Game/Face7/Wet/Common/SM_WetFringe7.SM_WetFringe7");
    const TCHAR* FabricPath = TEXT("/Game/Face7/Wet/Common/M_RainFacing7.M_RainFacing7");
    auto* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
    auto* Fabric = LoadObject<UMaterialInterface>(nullptr, FabricPath);
    auto* Ink = Game.Mat(TEXT("Ink"));
    auto* Head = Game.NovaHead6.Get();
    if (!Mesh || !Fabric || !Ink || !Head || !Head->GetSkeletalMeshAsset()) return false;
    const auto& Rig = Head->GetSkeletalMeshAsset()->GetRefSkeleton();
    const int Skull = Rig.FindBoneIndex(TEXT("head"));
    if (Skull == INDEX_NONE) return false;
    // Match the same eye midpoint used to project the local Creator mesh.
    // Only the head transform drives the fringe. Eye motion cannot move it.
    FVector Eyes = FVector::ZeroVector;
    for (const FName Eye : {FName(TEXT("FACIAL_L_Eye")), FName(TEXT("FACIAL_R_Eye"))})
    {
        int Bone = Rig.FindBoneIndex(Eye);
        FVector Point = FVector::ZeroVector;
        while (Bone != INDEX_NONE && Bone != Skull)
        {
            Point = Rig.GetRefBonePose()[Bone].TransformPosition(Point);
            Bone = Rig.GetParentIndex(Bone);
        }
        if (Bone != Skull) return false;
        Eyes += Point*.5;
    }
    // Nova6A head space has +X up, +Y forward and -Z anatomical left.
    const FQuat ToSkull(FVector::RightVector, UE_DOUBLE_PI*.5);
    const FVector Offset = Eyes-ToSkull.RotateVector(FVector(0.,9.05,.05));
    auto* Fringe = NewObject<UStaticMeshComponent>(Game.NovaActor6,TEXT("NovaWetFringe7"),RF_Transient);
    Fringe->SetupAttachment(Head,TEXT("head"));
    Fringe->SetMobility(EComponentMobility::Movable);
    Fringe->SetStaticMesh(Mesh);
    Fringe->SetMaterial(0,Ink);
    Fringe->SetGenerateOverlapEvents(false);
    Fringe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fringe->SetCanEverAffectNavigation(false);
    Fringe->SetReceivesDecals(false);
    Fringe->SetCastShadow(false);
    Fringe->bUseAttachParentBound = true;
    Fringe->SetRelativeTransform(FTransform(ToSkull,Offset));
    Fringe->RegisterComponent();
    auto* Collar = FindObjectFast<UStaticMeshComponent>(Game.NovaActor6, FName(TEXT("NovaCollar6")));
    if (!Collar || !Fringe->IsRegistered()) return false;
    // Keep the zipper, illuminated piping and inner knit unchanged.
    const int Stand = Collar->GetMaterialIndex(TEXT("Hide6"));
    if (Stand == INDEX_NONE) return false;
    Collar->SetMaterial(Stand,Fabric);
    UE_LOG(LogTemp,Display,TEXT("Face7 fringe=%s offset=%s collar=%s"),
        *Mesh->GetName(),*Offset.ToString(),*Fabric->GetName());
    return Collar->GetMaterial(Stand)==Fabric;
}

bool Initialize(AZeroRunner& Game)
{
    const int Which = Variant();
    if (Which == 0) return true;
    const bool Weather = FPackageName::DoesPackageExist(TEXT("/Game/Face7/Wet/Common/M_RainFacing7"));
    if (!Game.NovaHead6 || !Game.NovaActor6 || !BindMaps(Game.NovaHead6, Which, Weather)) return false;
    if (Weather && !WearRain(Game)) return false;
    TInlineComponentArray<UGroomComponent*> Grooms(Game.NovaActor6);
    for (auto* Groom : Grooms)
    {
        if (!Groom->GroomAsset) continue;
        const FName Name = Groom->GroomAsset->GetFName();
        if (Name == TEXT("Hair_S_LowPonytail")) ColorHair(Groom, false, Which);
        if (Name == TEXT("Eyebrows_L_Shaded")) ColorHair(Groom, true, Which);
    }
    UE_LOG(LogTemp, Display, TEXT("Face7 variant=V%d maps=6 rig=Nova6A weather=%d"), Which, int(Weather));
    return true;
}

void Glint(UPointLightComponent* Light, bool Broad, bool Title)
{
    const int Which = Variant();
    if (Which == 0) return;
    // Keep both short-range lights in capsule space. The menu and street
    // share the same components, so update their settings on both transitions.
    // There is no dependency on the lens or the recording flags.
    const bool Portrait = Title && Which == 2;
    const FVector Offset = Broad ? FVector(64., -37., 62.)
        : Portrait ? FVector(52., -3., 82.) : FVector(51., 9., 79.);
    const float Intensity = Broad ? (Portrait ? 1.2f : .96f)
        : Portrait ? 1.15f : Which == 1 ? .78f : .98f;
    if (Light->GetRelativeLocation().Equals(Offset) && Light->Intensity == Intensity) return;
    Light->SetSourceRadius(Broad ? (Portrait ? 18.f : 16.f) : (Portrait ? 5.5f : 4.4f));
    Light->SetRelativeLocation(Offset);
    Light->SetIntensity(Intensity);
    Light->SetSpecularScale(Broad ? (Portrait ? .28f : .22f) : 1.f);
    Light->SetDiffuseScale(Broad ? 1.f : (Portrait ? .13f : .15f));
}

bool UseStrands(const AZeroRunner& Game, bool Portrait)
{
#if UE_BUILD_DEVELOPMENT
    // Force two transitions while a single FaceB1 shot holds the same
    // lighting and lens. No QA override in the owner build.
    if (Variant() && Game.Capture && Game.Reel42 == TEXT("FaceB1")
        && FParse::Param(FCommandLine::Get(), TEXT("ZeroFace7Switch")))
    {
        return Game.Frame < 45 || Game.Frame >= 127;
    }
#endif
    return Portrait;
}

bool ChooseHair(AZeroRunner& Game, UGroomComponent* Groom, ULODSyncComponent* Sync, bool Portrait)
{
    if (!Variant()) return false;
    const auto* Asset = Groom->GroomAsset.Get();
    if (!Sync || !Asset || Asset->GetFName() != TEXT("Hair_S_LowPonytail")) return false;
    auto& Mapping = Sync->CustomLODMapping.FindOrAdd(Groom->GetFName()).Mapping;
    if (Mapping.IsEmpty()) Mapping.Add(0);
    if (Game.PonyPortraitLOD6 == INDEX_NONE) Game.PonyPortraitLOD6 = Mapping[0];
    const auto& Data = Asset->GetHairGroupsPlatformData();
    int Desired = Game.PonyPortraitLOD6;
    int FirstCards = INDEX_NONE;
    int NativeCards = INDEX_NONE;
    // The H612 assembly has primary cards for group 0 and a secondary
    // strands-only group. Requiring cards on every group blocks all LODs.
    if (!Data.IsEmpty())
    {
        for (int Level = 0; Level < Groom->GetNumLODs(); ++Level)
        {
            if (!Data[0].Cards.HasValidData(Level) || Data[0].Cards.LODs[Level].bIsCookedOut) continue;
            if (FirstCards == INDEX_NONE) FirstCards = Level;
            if (Asset->GetGeometryType(0,Level) == EGroomGeometryType::Cards)
            {
                NativeCards = Level;
                break;
            }
        }
    }
    bool ForceCards = false;
    if (!Portrait && FirstCards != INDEX_NONE)
    {
        Desired = NativeCards == INDEX_NONE ? FirstCards : NativeCards;
        ForceCards = NativeCards == INDEX_NONE;
    }
    Mapping[0] = Desired;
    if (bool(Groom->bUseCards) != ForceCards) Groom->SetUseCards(ForceCards);
    Groom->SetForcedLOD(Desired);
    UE_LOG(LogTemp, Display, TEXT("Face7 requested=%s lod=%d force=%d first_cards=%d native_cards=%d groups=%d"),
        Portrait ? TEXT("strands") : TEXT("cards"), Desired, int(ForceCards), FirstCards, NativeCards, Data.Num());
    return true;
}

void Observe(AZeroRunner& Game, int Exposure)
{
#if UE_BUILD_DEVELOPMENT
    if (!Variant() || !Game.NovaActor6 || !Game.Capture || Game.Reel42 != TEXT("FaceB1")) return;
    TInlineComponentArray<UGroomComponent*> Grooms(Game.NovaActor6);
    for (auto* Groom : Grooms)
    {
        if (Groom->GroomAsset && Groom->GroomAsset->GetFName() == TEXT("Eyebrows_L_Shaded")
            && (Exposure==44 || Exposure==128 || Exposure==210))
        {
            for (int Group=0; Group<int(Groom->GetGroupCount()); ++Group)
            {
                TRefCountPtr<FHairGroupInstance> Brow(Groom->GetGroupInstance(Group));
                if (!Brow) continue;
                ENQUEUE_RENDER_COMMAND(ObserveFace7Brow)(
                    [Brow, Exposure, Group](FRHICommandListImmediate&)
                    {
                        const auto* Data = Brow->GetHairData();
                        const auto Geometry = Brow->GetHairGeometry();
                        UE_LOG(LogTemp, Display, TEXT("Face7 brow_sample=%d group=%d geometry=%s active=%d"),
                            Exposure, Group, Geometry == EHairGeometryType::Strands ? TEXT("strands")
                                : Geometry == EHairGeometryType::Cards ? TEXT("cards") : TEXT("other"),
                            int(Data && Data->GetLODVisibility()));
                    });
            }
        }
        if (!Groom->GroomAsset || Groom->GroomAsset->GetFName() != TEXT("Hair_S_LowPonytail")) continue;
        const int RequestedLOD = Groom->GetForcedLOD();
        const bool Visible = Groom->IsVisible() && !Groom->bHiddenInGame;
        const int Portrait = Game.PortraitMode6;
        for (int Group = 0; Group < int(Groom->GetGroupCount()); ++Group)
        {
            TRefCountPtr<FHairGroupInstance> Instance(Groom->GetGroupInstance(Group));
            if (!Instance) continue;
            // Capture a strong render-resource reference, never the UObject.
            // GetForceRenderedLOD simply aliases GetForcedLOD in UE 5.9.
            ENQUEUE_RENDER_COMMAND(ObserveFace7Hair)(
                [Instance, Exposure, Group, Portrait, Visible, RequestedLOD](FRHICommandListImmediate&)
                {
                    const FHairGroupPublicData* Rendered = Instance->GetHairData();
                    const EHairGeometryType Type = Instance->GetHairGeometry();
                    const TCHAR* Geometry = Type == EHairGeometryType::Strands ? TEXT("strands")
                        : Type == EHairGeometryType::Cards ? TEXT("cards")
                        : Type == EHairGeometryType::Meshes ? TEXT("meshes") : TEXT("none");
                    UE_LOG(LogTemp, Display, TEXT("Face7 sample=%d group=%d portrait=%d requested_lod=%d geometry=%s lod=%.3f component=%d active=%d"),
                        Exposure, Group, Portrait, RequestedLOD, Geometry, Rendered ? Rendered->GetLODIndex() : -1.f,
                        int(Visible), int(Rendered && Rendered->GetLODVisibility()));
                });
        }
    }
#endif
}
}
