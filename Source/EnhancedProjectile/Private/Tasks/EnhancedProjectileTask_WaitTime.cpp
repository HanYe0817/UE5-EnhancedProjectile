// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_WaitTime::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitTime::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	InstanceData.Elapsed = 0.0f;
	if (InstanceData.Duration <= 0.0f)
	{
		AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::TimeLimit);
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitTime::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	InstanceData.Elapsed += DeltaTime;
	if (InstanceData.Elapsed >= InstanceData.Duration)
	{
		AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::TimeLimit);
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}
