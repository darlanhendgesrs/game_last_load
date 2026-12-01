using UnrealBuildTool;

public class UltimaCargaTarget : TargetRules
{
    public UltimaCargaTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("UltimaCarga");
    }
}
