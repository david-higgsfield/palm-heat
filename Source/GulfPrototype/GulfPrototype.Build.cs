using UnrealBuildTool;

public class GulfPrototype : ModuleRules
{
    public GulfPrototype(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        RuntimeDependencies.Add("$(ProjectDir)/Resources/PalmDetail/*.png", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(ProjectDir)/Art/PalmDetail/*.png", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(ProjectDir)/docs/palm-heat.png", StagedFileType.NonUFS);
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "AnimGraphRuntime", "AnimationCore", "ImageCore" });

        PrivateDependencyModuleNames.AddRange(new[] { "GeometryCollectionEngine", "Chaos", "ChaosSolverEngine", "FieldSystemEngine" });
        PrivateDependencyModuleNames.Add("Niagara");

        bUseUnity = false;

        PrivateDependencyModuleNames.Add("Landscape");

        PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "StaticMeshDescription", "PhysicsCore" });
    }
}
