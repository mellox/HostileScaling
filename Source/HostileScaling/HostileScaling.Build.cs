using UnrealBuildTool;

public class HostileScaling : ModuleRules
{
    public HostileScaling(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "FactoryGame",
            "SML"
        });

        // v1.2.0 config carry-over parses the settings file with FJsonSerializer.
        // SML lists Json as a PUBLIC dependency, but name it directly so linking
        // never depends on transitive propagation.
        PrivateDependencyModuleNames.Add("Json");
    }
}
