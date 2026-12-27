// The simulation core as an Unreal module. The code in it is plain C++ and
// includes nothing from Unreal, except SimCoreModule.cpp.

using UnrealBuildTool;

public class SimCore : ModuleRules
{
	public SimCore(ReadOnlyTargetRules Target) : base(Target)
	{
		// No shared headers: this code must build the same without Unreal.
		PCHUsage = PCHUsageMode.NoPCHs;

		// Each file has its own small helpers with the same short names.
		bUseUnity = false;

		// Numbers must come out the same here as in the tests, so a world
		// runs the same way for everyone. This needs NoPCHs, above.
		FPSemantics = FPSemanticsMode.Precise;

		// Turns SimCoreModule.cpp on.
		PrivateDefinitions.Add("SIMCORE_IN_UNREAL=1");

		PrivateDependencyModuleNames.Add("Core");
	}
}
