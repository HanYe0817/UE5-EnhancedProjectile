// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "Components/SphereComponent.h"

bool FEnhancedProjectileTask_SetCollisionProfile::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetCollisionProfile::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	USphereComponent* CollisionComponent = Projectile.GetCollisionComponent();
	if (!CollisionComponent || InstanceData.CollisionProfile.Name == NAME_None)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.PreviousCollisionProfileName = CollisionComponent->GetCollisionProfileName();
	InstanceData.bHasPreviousCollisionProfile = true;

	CollisionComponent->SetCollisionProfileName(InstanceData.CollisionProfile.Name, InstanceData.bUpdateOverlaps);
	return EStateTreeRunStatus::Succeeded;
}

void FEnhancedProjectileTask_SetCollisionProfile::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	if (!InstanceData.bRestoreOnExit || !InstanceData.bHasPreviousCollisionProfile)
	{
		return;
	}

	if (USphereComponent* CollisionComponent = Projectile.GetCollisionComponent())
	{
		CollisionComponent->SetCollisionProfileName(InstanceData.PreviousCollisionProfileName, InstanceData.bUpdateOverlaps);
	}

	InstanceData.PreviousCollisionProfileName = NAME_None;
	InstanceData.bHasPreviousCollisionProfile = false;
}
