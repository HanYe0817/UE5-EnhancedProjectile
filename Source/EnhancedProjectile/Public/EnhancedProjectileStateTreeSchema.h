// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeComponentSchema.h"
#include "EnhancedProjectileStateTreeSchema.generated.h"

/**
 * Schema for StateTree assets used by AEnhancedProjectileBase.
 */
UCLASS(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileStateTreeSchema : public UStateTreeComponentSchema
{
	GENERATED_BODY()

public:
	UEnhancedProjectileStateTreeSchema();

	/** Context data that will be available to all tasks/evaluators in this StateTree */
	virtual bool IsStructAllowed(const UScriptStruct* InStruct) const override;
	virtual bool IsClassAllowed(const UClass* InClass) const override;
};
