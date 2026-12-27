// Tells Unreal that the simulation core is a module. Empty without Unreal.

#ifdef SIMCORE_IN_UNREAL

#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, SimCore);

#endif
