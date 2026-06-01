// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_ArmAfterDelay::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_ArmAfterDelay::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	InstanceData.Elapsed = 0.0f;
	if (InstanceData.Delay <= 0.0f)
	{
		AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
		Projectile.ArmProjectile();
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnhancedProjectileTask_ArmAfterDelay::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	InstanceData.Elapsed += DeltaTime;
	if (InstanceData.Elapsed >= InstanceData.Delay)
	{
		AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
		Projectile.ArmProjectile();
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}
