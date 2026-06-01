// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_WaitImpactOrDistance::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitImpactOrDistance::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	if (InstanceData.bCompleteOnImpact && Projectile.HasImpacted())
	{
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::Impact);
		return EStateTreeRunStatus::Succeeded;
	}

	if (InstanceData.bCompleteOnDistance && Projectile.GetDistanceTraveled() >= InstanceData.Distance)
	{
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::DistanceLimit);
		return EStateTreeRunStatus::Succeeded;
	}

	return (InstanceData.bCompleteOnImpact || InstanceData.bCompleteOnDistance) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}
