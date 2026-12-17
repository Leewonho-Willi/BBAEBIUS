using UnrealBuildTool;

public class BBAEBIUSTarget : TargetRules
{
    public BBAEBIUSTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.Add("BBAEBIUS");
    }
}
