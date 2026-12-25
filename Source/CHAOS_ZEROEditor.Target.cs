using UnrealBuildTool;
public class CHAOS_ZEROEditorTarget : TargetRules {
    public CHAOS_ZEROEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("CHAOS_ZERO");
    }
}
