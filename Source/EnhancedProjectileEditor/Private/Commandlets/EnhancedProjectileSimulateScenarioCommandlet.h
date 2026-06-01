// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "Commandlets/Commandlet.h"

#include "EnhancedProjectileSimulateScenarioCommandlet.generated.h"

UCLASS()
class ENHANCEDPROJECTILEEDITOR_API UEnhancedProjectileSimulateScenarioCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UEnhancedProjectileSimulateScenarioCommandlet();

	virtual int32 Main(const FString& Params) override;
};
