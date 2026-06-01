// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTask_MoveForward.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

FEnhancedProjectileTask_MoveForward::FEnhancedProjectileTask_MoveForward()
{
}

bool FEnhancedProjectileTask_MoveForward::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_MoveForward::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	// Set initial velocity based on projectile forward and speed
	Movement.Velocity = Projectile.GetActorForwardVector() * InstanceData.Speed;

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnhancedProjectileTask_MoveForward::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	// The movement component handles the actual movement logic.
	// We can update the velocity here if needed (e.g. for acceleration)
	return EStateTreeRunStatus::Running;
}
