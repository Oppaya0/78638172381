using System.IO;
using UnrealBuildTool;

public class FastMathSIMDAVX2 : ModuleRules
{
    public FastMathSIMDAVX2(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        bUseUnity = false;
        PrivateDefinitions.Add("FASTMATHSIMD_AVX2_EXPORTS=1");
        PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(
            ModuleDirectory, "..", "FastMathSIMD", "Public")));
        PrivateIncludePaths.Add(Path.GetFullPath(Path.Combine(
            ModuleDirectory, "..", "FastMathSIMD", "Private")));
        PrivateDependencyModuleNames.Add("Core");
        AdditionalCompilerArguments += " /arch:AVX2";
    }
}
