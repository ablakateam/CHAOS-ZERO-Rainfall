using UnrealBuildTool;

public class ZeroDisplay : ModuleRules
{
    public ZeroDisplay(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.Add("Core");
        PrivateDependencyModuleNames.Add("ApplicationCore");
    }
}
