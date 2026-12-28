using UnrealBuildTool;

public class FallouchTarget : TargetRules
{
    public FallouchTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("Fallouch");
    }
}
