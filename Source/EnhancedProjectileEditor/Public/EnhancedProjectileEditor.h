// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "Modules/ModuleManager.h"

class FSlateStyleSet;

class FEnhancedProjectileEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	void OpenSimulatorTab();

private:
	void RegisterStyle();
	void UnregisterStyle();
	void RegisterMenus();
	void UnregisterMenus();

	FDelegateHandle ToolMenusStartupHandle;
	TSharedPtr<FSlateStyleSet> StyleSet;
};
