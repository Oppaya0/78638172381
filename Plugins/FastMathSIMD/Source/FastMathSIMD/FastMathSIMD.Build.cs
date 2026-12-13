using UnrealBuildTool;

public class FastMathSIMD : ModuleRules
{
    public FastMathSIMD(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        bUseUnity = false;

        PublicDependencyModuleNames.Add("Core");
        // UBT applies compiler arguments per module; SIMD ISAs therefore live
        // in separate modules so this scalar/dispatch module stays baseline.
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "CoreUObject",
            "Engine",
            "FastMathSIMDAVX2",
            "FastMathSIMDAVX512"
        });
    }
}
