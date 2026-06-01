// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectile.h"

#define LOCTEXT_NAMESPACE "FEnhancedProjectileModule"

void FEnhancedProjectileModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FEnhancedProjectileModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FEnhancedProjectileModule, EnhancedProjectile)
