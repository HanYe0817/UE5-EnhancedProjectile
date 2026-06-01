// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_WaitImpact::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitImpact::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	if (Projectile.HasImpacted())
	{
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::Impact);
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}
