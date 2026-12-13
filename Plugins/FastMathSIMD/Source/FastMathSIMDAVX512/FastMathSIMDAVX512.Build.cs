using System.IO;
using UnrealBuildTool;

public class FastMathSIMDAVX512 : ModuleRules
{
    public FastMathSIMDAVX512(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        bUseUnity = false;
        PrivateDefinitions.Add("FASTMATHSIMD_AVX512_EXPORTS=1");
        PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(
            ModuleDirectory, "..", "FastMathSIMD", "Public")));
        PrivateIncludePaths.Add(Path.GetFullPath(Path.Combine(
            ModuleDirectory, "..", "FastMathSIMD", "Private")));
        PrivateDependencyModuleNames.Add("Core");
        AdditionalCompilerArguments += " /arch:AVX512";
    }
}
