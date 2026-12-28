using UnrealBuildTool;

public class FallouchEditorTarget : TargetRules
{
    public FallouchEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("Fallouch");
    }
}
