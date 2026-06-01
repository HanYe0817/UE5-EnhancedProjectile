// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_ClearHomingTarget::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_ClearHomingTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	Movement.ClearHomingTarget();
	return EStateTreeRunStatus::Succeeded;
}
