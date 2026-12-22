using UnrealBuildTool;

public class GulfPrototypeTarget : TargetRules
{
    public GulfPrototypeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("GulfPrototype");
    }
}
