using UnrealBuildTool;
public class CHAOS_ZEROTarget : TargetRules {
    public CHAOS_ZEROTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("CHAOS_ZERO");
        WindowsPlatform.ProductName = "CHAOS ZERO"; // Shown in the details of the exe.
    }
}
