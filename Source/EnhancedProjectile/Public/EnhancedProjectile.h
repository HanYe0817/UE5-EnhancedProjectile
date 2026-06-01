// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "Modules/ModuleManager.h"

class FEnhancedProjectileModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
