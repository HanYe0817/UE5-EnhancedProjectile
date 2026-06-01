// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_SetBouncePolicy::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetBouncePolicy::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	Movement.bShouldBounce = InstanceData.bShouldBounce;
	Movement.Bounciness = FMath::Max(0.0f, InstanceData.Bounciness);
	Movement.Friction = FMath::Max(0.0f, InstanceData.Friction);
	return EStateTreeRunStatus::Succeeded;
}
