// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_DestroyProjectile::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_DestroyProjectile::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	Projectile.SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::Manual);
	if (InstanceData.LifeSpanBeforeDestroy > 0.0f)
	{
		Projectile.SetLifeSpan(InstanceData.LifeSpanBeforeDestroy);
	}
	else
	{
		Projectile.RequestDeferredDestroy();
	}
	return EStateTreeRunStatus::Succeeded;
}
