using UnrealBuildTool;
public class CHAOS_ZERO : ModuleRules
{
    public CHAOS_ZERO(ReadOnlyTargetRules Target) : base(Target)
    {
        string versionFile = System.IO.Path.Combine(ModuleDirectory, "..", "..", "RainfallVersion.txt");
        // A version in the making has its own label until it is delivered. The launcher of the delivered one keeps RainfallVersion.txt.
        string nextFile = System.IO.Path.Combine(ModuleDirectory, "..", "..", "RainfallNext.txt");
        if (System.IO.File.Exists(nextFile)) versionFile = nextFile;
        ExternalDependencies.Add(versionFile);
        string release = System.IO.File.ReadAllText(versionFile).Trim();
        if (!System.Text.RegularExpressions.Regex.IsMatch(release, @"^R[0-9]+$")) throw new BuildException("Invalid Rainfall version");
        PrivateDefinitions.Add("RAIN_VERSION=" + release);
        PrivateDependencyModuleNames.AddRange(new[] { "MediaAssets", "MediaUtils", "Media", "UMG", "AudioExtensions", "SignalProcessing" });
        PrivateDependencyModuleNames.AddRange(new[] { "HairStrandsCore", "Renderer" });
        if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry", "AssetTools", "AudioEditor", "AnimGraph", "KismetCompiler", "BlueprintGraph", "Kismet", "AnimationBlueprintLibrary", "AnimationWarpingEditor", "BlendStackEditor", "PoseSearchEditor", "NiagaraEditor", "GraphEditor", "IKRigDeveloper", "RigLogicModule", "RigLogicDeveloper", "MeshConversion", "MeshDescription", "StaticMeshDescription", "FractureEngine", "PlanarCut", "Voronoi" });
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "PoseSearch", "Chooser", "BlendStack", "AnimationWarpingRuntime", "ImageCore", "AnimGraphRuntime", "AnimationCore", "IKRig", "ZeroDisplay", "Slate", "SlateCore", "ApplicationCore" });
        PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","Niagara","RHI","RenderCore","PhysicsCore","Chaos","GeometryCollectionEngine","GeometryCore","ChaosSolverEngine","ImageWrapper","AudioMixer" });
    }
}

