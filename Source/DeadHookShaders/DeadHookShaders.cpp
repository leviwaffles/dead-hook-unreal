#include "Modules/ModuleManager.h"
#include "Misc/Paths.h"
#include "ShaderCore.h"

/** Makes <project>/Shaders available to materials as /DeadHook/. Has to load before any material compiles. */
class FDeadHookShaders : public IModuleInterface
{
	virtual void StartupModule() override { AddShaderSourceDirectoryMapping(TEXT("/DeadHook"), FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders"))); }
};
IMPLEMENT_MODULE(FDeadHookShaders, DeadHookShaders)
