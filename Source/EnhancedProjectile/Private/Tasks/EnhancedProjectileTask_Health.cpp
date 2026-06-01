// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_ApplyProjectileDamage::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_ApplyProjectileDamage::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	FEnhancedProjectileDamageEvent DamageEvent;
	DamageEvent.DamageAmount = InstanceData.DamageAmount;
	DamageEvent.ArmorPierce = InstanceData.ArmorPierce;
	DamageEvent.DamageDirection = InstanceData.bUseProjectileForwardAsDirection
		? Projectile.GetActorForwardVector()
		: InstanceData.DamageDirection.GetSafeNormal();
	DamageEvent.DamageInstigator = Projectile.GetOwner();
	DamageEvent.DamageCauser = &Projectile;
	DamageEvent.DamageTags = InstanceData.DamageTags;
	Projectile.ApplyProjectileDamage(DamageEvent);
	return EStateTreeRunStatus::Succeeded;
}

bool FEnhancedProjectileTask_SetProjectileHealth::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetProjectileHealth::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	Projectile.SetProjectileHealth(InstanceData.Health);
	return EStateTreeRunStatus::Succeeded;
}

bool FEnhancedProjectileTask_WaitProjectileHealthBelow::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitProjectileHealthBelow::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	if (!Projectile.IsProjectileHealthEnabled())
	{
		return InstanceData.bSucceedIfHealthDisabled ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
	}

	return Projectile.GetCurrentHealth() <= InstanceData.Threshold
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Running;
}

bool FEnhancedProjectileTask_WaitProjectileHealthDepleted::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitProjectileHealthDepleted::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	if (!Projectile.IsProjectileHealthEnabled())
	{
		return InstanceData.bSucceedIfHealthDisabled ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
	}

	return Projectile.IsProjectileHealthDepleted()
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Running;
}
