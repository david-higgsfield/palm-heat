using UnrealBuildTool;

public class GulfPrototypeEditorTarget : TargetRules
{
    public GulfPrototypeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("GulfPrototype");
    }
}
