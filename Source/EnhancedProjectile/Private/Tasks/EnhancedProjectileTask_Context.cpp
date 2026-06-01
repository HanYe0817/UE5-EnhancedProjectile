// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileLibrary.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_ApplyContextFloatToVelocity::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	Linker.LinkExternalData(SpawnContextHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_ApplyContextFloatToVelocity::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const UEnhancedProjectileSpawnContextComponent& SpawnContext = Context.GetExternalData(SpawnContextHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	float Speed = InstanceData.FallbackSpeed;
	SpawnContext.GetFloatParameter(InstanceData.FloatParameterName, Speed);
	Speed = FMath::Max(0.0f, Speed);

	FVector Direction = InstanceData.bUseProjectileForward ? Projectile.GetActorForwardVector() : InstanceData.Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = Projectile.GetActorForwardVector();
	}
	if (Direction.IsNearlyZero())
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.bAlsoSetMaxSpeed)
	{
		Movement.RequestMaxSpeed(Speed);
	}
	Movement.RequestVelocityOverride(Direction.GetSafeNormal() * Speed);
	Movement.SetSimulationEnabled(true);
	return EStateTreeRunStatus::Succeeded;
}

bool FEnhancedProjectileTask_SetTargetFromContext::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(SpawnContextHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SetTargetFromContext::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const UEnhancedProjectileSpawnContextComponent& SpawnContext = Context.GetExternalData(SpawnContextHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	AActor* TargetActor = SpawnContext.Context.TargetActor;
	USceneComponent* TargetComponent = SpawnContext.Context.TargetComponent;
	if (!TargetActor && TargetComponent)
	{
		TargetActor = TargetComponent->GetOwner();
	}

	if (!TargetActor && !TargetComponent)
	{
		return InstanceData.bFailIfNoTarget ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	Projectile.SetCurrentTarget(TargetActor, TargetComponent);
	return EStateTreeRunStatus::Succeeded;
}

bool FEnhancedProjectileTask_WaitContextPayloadTag::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(SpawnContextHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitContextPayloadTag::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const UEnhancedProjectileSpawnContextComponent& SpawnContext = Context.GetExternalData(SpawnContextHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	const bool bHasTag = InstanceData.RequiredTag.IsValid()
		&& SpawnContext.HasPayloadTag(InstanceData.RequiredTag, InstanceData.bExactMatch);
	const bool bShouldSucceed = InstanceData.bInvert ? !bHasTag : bHasTag;
	return bShouldSucceed ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}
