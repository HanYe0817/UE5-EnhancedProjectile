// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "Components/SceneComponent.h"

bool FEnhancedProjectileTask_HomingToTarget::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_HomingToTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	USceneComponent* TargetComponent = Projectile.GetCurrentTargetComponent();
	if (!TargetComponent)
	{
		if (AActor* TargetActor = Projectile.GetCurrentTargetActor())
		{
			TargetComponent = TargetActor->GetRootComponent();
		}
	}

	if (!TargetComponent)
	{
		return InstanceData.bFailIfNoTarget ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	Movement.RequestHomingTarget(TargetComponent, InstanceData.Acceleration);
	return EStateTreeRunStatus::Succeeded;
}
