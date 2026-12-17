using UnrealBuildTool;

public class BBAEBIUSEditorTarget : TargetRules
{
    public BBAEBIUSEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.Add("BBAEBIUS");
    }
}
