// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "Components/SceneComponent.h"

bool FEnhancedProjectileTask_SetVelocity::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetVelocity::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	FVector Direction = InstanceData.Direction;
	bool bLocalSpace = false;

	switch (InstanceData.Space)
	{
	case EEnhancedProjectileVelocitySpace::ActorForward:
		Direction = Projectile.GetActorForwardVector();
		break;
	case EEnhancedProjectileVelocitySpace::TargetDirection:
		if (const USceneComponent* TargetComponent = Projectile.GetCurrentTargetComponent())
		{
			Direction = TargetComponent->GetComponentLocation() - Projectile.GetActorLocation();
		}
		else if (const AActor* TargetActor = Projectile.GetCurrentTargetActor())
		{
			Direction = TargetActor->GetActorLocation() - Projectile.GetActorLocation();
		}
		else
		{
			Direction = Projectile.GetActorForwardVector();
		}
		break;
	case EEnhancedProjectileVelocitySpace::Local:
		bLocalSpace = true;
		break;
	case EEnhancedProjectileVelocitySpace::World:
	default:
		break;
	}

	Direction = Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		return EStateTreeRunStatus::Failed;
	}

	Movement.RequestVelocityOverride(Direction * InstanceData.Speed, bLocalSpace);
	return EStateTreeRunStatus::Succeeded;
}
