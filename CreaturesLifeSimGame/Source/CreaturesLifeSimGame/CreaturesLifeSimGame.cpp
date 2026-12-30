#include "CreaturesLifeSimGame.h"
#include "Modules/ModuleManager.h"
#include "SimWorldKit.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimStart, Log, All);

class FCreaturesLifeSimGameModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
		FWorld World(1);
		SimWorldKit::BuildTestValley(World);
		for (int Step = 0; Step < 100; ++Step)
		{
			World.Step();
		}
		UE_LOG(LogSimStart, Display, TEXT("Simulation core ready: %d areas, %d objects, %lld steps"),
			World.GetAreaCount(), World.GetObjectCount(), static_cast<long long>(World.GetStepCount()));
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FCreaturesLifeSimGameModule, CreaturesLifeSimGame, "CreaturesLifeSimGame");

