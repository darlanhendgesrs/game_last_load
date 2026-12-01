using UnrealBuildTool;

public class UltimaCargaEditorTarget : TargetRules
{
    public UltimaCargaEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("UltimaCarga");
    }
}
