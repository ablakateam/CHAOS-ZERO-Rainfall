#include "OwnerAudioFactory.h"
#include "VoiceBudget5.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraphNode.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundNodeModulator.h"
#include "Sound/SoundNodeRandom.h"
#include "Sound/SoundNodeWavePlayer.h"
#include "Sound/SoundSubmix.h"
#include "Sound/SoundWave.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace OwnerAudioBuild
{
static float Gain(float Decibels)
{
    return FMath::Pow(10.f, Decibels * .05f);
}

template<class T>
T* Read(const FString& Path)
{
    return LoadObject<T>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
}

struct FAssets
{
    TArray<UObject*> Dirty;
    TMap<FString, USoundClass*> Classes;
    TMap<FString, USoundSubmix*> Buses;
    TMap<FString, USoundConcurrency*> Limits;
    TMap<FString, USoundAttenuation*> Ranges;
    TMap<FString, TArray<USoundWave*>> Families;

    template<class T>
    T* Asset(const FString& Relative)
    {
        const FString Path = TEXT("/Game/Zero/Audio/Owner/") + Relative;
        T* Object = nullptr;
        if (FPackageName::DoesPackageExist(Path))
        {
            Object = Read<T>(Path);
        }
        else
        {
            Object = NewObject<T>(CreatePackage(*Path), *FPackageName::GetShortName(Path),
                RF_Public | RF_Standalone | RF_Transactional);
            if (Object) FAssetRegistryModule::AssetCreated(Object);
        }
        if (Object) Dirty.Add(Object);
        else UE_LOG(LogTemp, Error, TEXT("Owner audio cannot create or load %s"), *Path);
        return Object;
    }

    bool BuildRouting()
    {
        for (const FString Name : {TEXT("Master"), TEXT("Music"), TEXT("Ambience"), TEXT("SFX"), TEXT("UI")})
        {
            auto* Bus = Asset<USoundSubmix>(TEXT("Mix/Sub_") + Name);
            if (!Bus) return false;
            Bus->ChildSubmixes.Reset();
            Bus->SubmixEffectChain.Reset();
            Bus->ParentSubmix = Buses.FindRef(TEXT("Master"));
            if (Bus->ParentSubmix) Bus->ParentSubmix->ChildSubmixes.AddUnique(Bus);
            Buses.Add(Name, Bus);
        }
        // UE's peak detector operates on samples. Leave inter-sample margin and
        // check the resulting true peak independently on the recorded master.
        auto* Limiter = Asset<USubmixEffectDynamicsProcessorPreset>(TEXT("Mix/FX_Limiter"));
        if (!Limiter) return false;
        auto& DSP = Limiter->Settings;
        DSP.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Limiter;
        DSP.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
        DSP.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak;
        DSP.ThresholdDb = -1.5f;
        DSP.KneeBandwidthDb = 0.f;
        DSP.LookAheadMsec = 3.f;
        DSP.AttackTimeMsec = .1f;
        DSP.ReleaseTimeMsec = 100.f;
        DSP.bAnalogMode = false;
        DSP.bBypass = false;
        Buses[TEXT("Master")]->SubmixEffectChain.Add(Limiter);

        for (const FString Name : {TEXT("Master"), TEXT("Music"), TEXT("Ambience"), TEXT("SFX"), TEXT("UI"),
            TEXT("Character"), TEXT("Impacts"), TEXT("Destruction"), TEXT("Explosions"), TEXT("Electric"), TEXT("Water")})
        {
            auto* Class = Asset<USoundClass>(TEXT("Mix/SC_") + Name);
            if (!Class) return false;
            Class->ChildClasses.Reset();
            Class->ParentClass = Classes.FindRef(Buses.Contains(Name) ? TEXT("Master") : TEXT("SFX"));
            if (Class->ParentClass) Class->ParentClass->ChildClasses.AddUnique(Class);
            Class->Properties.DefaultSubmix = Buses.Contains(Name) ? Buses[Name] : Buses[TEXT("SFX")];
            Class->Properties.bIsUISound = Name == TEXT("UI") || Name == TEXT("Music");
            Classes.Add(Name, Class);
        }
        for (const FString Name : {TEXT("Settings"), TEXT("Pause"), TEXT("Duck"), TEXT("Time")})
        {
            auto* Mix = Asset<USoundMix>(TEXT("Mix/SM_") + Name);
            if (!Mix) return false;
            Mix->Duration = -1.f;
            Mix->FadeInTime = .05f;
            Mix->FadeOutTime = Name == TEXT("Duck") ? 1.5f : Name == TEXT("Time") ? .5f : .25f;
            if (Name == TEXT("Time")) Mix->FadeInTime = .30f;
            Mix->SoundClassEffects.Reset();
            auto Adjust = [&](const TCHAR* Bus, float Db, float Filter = 20000.f)
            {
                FSoundClassAdjuster& Entry = Mix->SoundClassEffects.AddDefaulted_GetRef();
                Entry.SoundClassObject = Classes[Bus];
                Entry.VolumeAdjuster = Gain(Db);
                Entry.bApplyToChildren = true;
                Entry.LowPassFilterFrequency = Filter;
            };
            if (Name == TEXT("Duck"))
            {
                Adjust(TEXT("Music"), -5.f);
                Adjust(TEXT("Ambience"), -3.f);
            }
            else if (Name == TEXT("Pause")) Adjust(TEXT("Music"), -6.f, 800.f);
            else if (Name == TEXT("Time"))
            {
                // R11. The city under water while time stops and runs back. The time sounds are UI and stay clear.
                Adjust(TEXT("SFX"), -13.f, 620.f);
                Adjust(TEXT("Ambience"), -11.f, 480.f);
                Adjust(TEXT("Music"), -8.f, 420.f);
            }
            else for (const auto& Pair : Buses) Adjust(*Pair.Key, 0.f);
        }
        for (const auto& Item : RainfallAudio5::Counts)
        {
            auto* Limit = Asset<USoundConcurrency>(FString(TEXT("Mix/CC_")) + Item.Name);
            if (!Limit || !Limit->Concurrency.SetMaxCount(Item.Count)) return false;
            Limit->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopQuietest;
            Limit->Concurrency.VoiceStealReleaseTime = .015f;
            Limits.Add(Item.Name, Limit);
        }
        struct FRange { const TCHAR* Name; float Radius, Falloff; };
        const FRange Distances[] = {
            {TEXT("Character"),500,1300}, {TEXT("Impact"),500,3900}, {TEXT("Destruction"),800,12000},
            {TEXT("Explosion"),1500,19000}, {TEXT("Emitter"),150,1650}
        };
        for (const auto& Item : Distances)
        {
            auto* Range = Asset<USoundAttenuation>(FString(TEXT("Mix/ATT_")) + Item.Name);
            if (!Range) return false;
            Range->Attenuation.bAttenuate = true;
            Range->Attenuation.bSpatialize = true;
            Range->Attenuation.AttenuationShapeExtents = FVector(Item.Radius, 0., 0.);
            Range->Attenuation.FalloffDistance = Item.Falloff;
            Ranges.Add(Item.Name, Range);
        }
        return true;
    }

    bool ConfigureWaves()
    {
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectDir()/TEXT("Tests/Audio11.csv"))) || Rows.Num() < 2)
            return false;
        // The import script enforces a comma-free schema, including the source paths.
        for (int32 Index = 1; Index < Rows.Num(); ++Index)
        {
            TArray<FString> C;
            Rows[Index].ParseIntoArray(C, TEXT(","), false);
            if (C.Num() != 21 || !C[6].StartsWith(TEXT("/Game/Zero/Audio/Owner/Waves/"))) return false;
            auto* Wave = Read<USoundWave>(C[6]);
            if (!Wave || Wave->NumChannels != FCString::Atoi(*C[7]) ||
                !Classes.Contains(C[14]) || !Buses.Contains(C[17]) ||
                (!C[15].IsEmpty() && !Limits.Contains(C[15])) ||
                (!C[16].IsEmpty() && !Ranges.Contains(C[16])))
            {
                UE_LOG(LogTemp, Error, TEXT("Invalid owner audio row %d: %s"), Index, *Rows[Index]);
                return false;
            }
            Wave->SoundClassObject = Classes[C[14]];
            Wave->SoundSubmixObject = Buses[C[17]];
            Wave->bOverrideConcurrency = false;
            Wave->ConcurrencySet.Reset();
            if (!C[15].IsEmpty()) Wave->ConcurrencySet.Add(Limits[C[15]]);
            Wave->AttenuationSettings = Ranges.FindRef(C[16]);
            Wave->Priority = FCString::Atof(*C[18]);
            Wave->bLooping = C[19] == TEXT("1");
            Wave->Volume = Gain(FCString::Atof(*C[20]));
            Wave->Pitch = 1.f;
            Wave->LoadingBehavior = ESoundWaveLoadingBehavior::ForceInline;
            Wave->SetSoundAssetCompressionType(ESoundAssetCompressionType::PCM);
            Families.FindOrAdd(C[5]).Add(Wave);
            Dirty.Add(Wave);
        }
        return true;
    }

    bool BuildCues()
    {
        FModuleManager::Get().LoadModule(TEXT("AudioEditor"));
        if (!USoundCue::GetSoundCueAudioEditor().IsValid()) return false;
        for (const auto& Family : Families)
        {
            auto* Cue = Asset<USoundCue>(TEXT("Cues/Cue_") + Family.Key);
            if (!Cue || Family.Value.IsEmpty()) return false;
            Cue->CreateGraph();
            Cue->ResetGraph();
            auto* First = Family.Value[0];
            Cue->VolumeMultiplier = Cue->PitchMultiplier = 1.f;
            Cue->SoundClassObject = First->SoundClassObject;
            Cue->SoundSubmixObject = First->SoundSubmixObject;
            Cue->bOverrideConcurrency = false;
            Cue->ConcurrencySet = First->ConcurrencySet;
            Cue->AttenuationSettings = First->AttenuationSettings;
            Cue->Priority = First->Priority;
            // Populate child arrays BEFORE creating graph nodes. Their pins are
            // allocated from the actual family size, including the V1 variants.
            auto Place = [Cue](USoundNode* Node, int32 X, int32 Y)
            {
                Cue->AllNodes.Add(Node);
                Cue->SetupSoundNode(Node, false);
                Node->GetGraphNode()->NodePosX = X;
                Node->GetGraphNode()->NodePosY = Y;
            };
            auto* Selector = NewObject<USoundNodeRandom>(Cue, NAME_None, RF_Transactional);
            Selector->bRandomizeWithoutReplacement = true;
            Selector->ChildNodes.Reset();
            for (auto* Wave : Family.Value)
            {
                auto* Player = NewObject<USoundNodeWavePlayer>(Cue, NAME_None, RF_Transactional);
                Player->SetSoundWave(Wave);
                Player->bLooping = Wave->bLooping;
                Place(Player, -1040, 120 * Selector->ChildNodes.Num());
                Selector->ChildNodes.Add(Player);
            }
            Selector->Weights.Init(1.f, Family.Value.Num());
            Selector->HasBeenUsed.Init(false, Family.Value.Num());
            Selector->NumRandomUsed = 0;
            Place(Selector, -600, 0);
            Cue->FirstNode = Selector;
            if (!First->bLooping && First->SoundClassObject != Classes[TEXT("UI")] &&
                !First->ConcurrencySet.Contains(Limits[TEXT("Score")]) && !Family.Key.StartsWith(TEXT("Blast_03")))
            {
                auto* Variation = NewObject<USoundNodeModulator>(Cue, NAME_None, RF_Transactional);
                Variation->PitchMin = .97f;
                Variation->PitchMax = 1.03f;
                Variation->VolumeMin = Gain(-1.5f);
                Variation->VolumeMax = Gain(1.5f);
                Variation->ChildNodes.Reset();
                Variation->ChildNodes.Add(Selector);
                Place(Variation, -300, 0);
                Cue->FirstNode = Variation;
            }
            Cue->LinkGraphNodesFromSoundNodes();
        }
        return true;
    }

    bool Save()
    {
        for (UObject* AssetToSave : Dirty)
        {
            UPackage* Package = AssetToSave->GetOutermost();
            AssetToSave->MarkPackageDirty();
            const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
            FSavePackageArgs Args;
            Args.TopLevelFlags = RF_Public | RF_Standalone;
            if (!UPackage::SavePackage(Package, AssetToSave, *Filename, Args)) return false;
        }
        UE_LOG(LogTemp, Display, TEXT("Owner audio saved %d assets for %d families"), Dirty.Num(), Families.Num());
        return true;
    }
};
}
#endif

bool UOwnerAudioFactory::BuildOwnerMix()
{
#if WITH_EDITOR
    OwnerAudioBuild::FAssets Assets;
    return Assets.BuildRouting() && Assets.ConfigureWaves() && Assets.BuildCues() && Assets.Save();
#else
    return false;
#endif
}
