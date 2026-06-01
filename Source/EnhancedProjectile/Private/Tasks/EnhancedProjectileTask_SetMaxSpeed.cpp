// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_SetMaxSpeed::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetMaxSpeed::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	Movement.RequestMaxSpeed(InstanceData.MaxSpeed);
	return EStateTreeRunStatus::Succeeded;
}
