// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_AttachToImpactSurface::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_AttachToImpactSurface::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	const FEnhancedProjectileImpactResult Impact = Projectile.GetLastImpactResult();
	if (!Impact.Hit.bBlockingHit)
	{
		return InstanceData.bFailIfNoImpact ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	USceneComponent* AttachComponent = Impact.Hit.GetComponent();
	if (!AttachComponent)
	{
		if (AActor* HitActor = Impact.Hit.GetActor())
		{
			AttachComponent = HitActor->GetRootComponent();
		}
	}
	if (!AttachComponent)
	{
		return InstanceData.bFailIfNoImpact ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	Projectile.AttachToComponent(AttachComponent, FAttachmentTransformRules::KeepWorldTransform, Impact.Hit.BoneName);

	if (InstanceData.bStopMovement)
	{
		Movement.RequestVelocityOverride(FVector::ZeroVector);
		Movement.SetSimulationEnabled(false);
		Movement.UpdateTickRegistration();
	}
	if (InstanceData.bDisableCollision)
	{
		if (UPrimitiveComponent* CollisionPrimitive = Cast<UPrimitiveComponent>(Projectile.GetCollisionComponent()))
		{
			CollisionPrimitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	return EStateTreeRunStatus::Succeeded;
}

bool FEnhancedProjectileTask_SpawnProjectileBurst::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SpawnProjectileBurst::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	if (InstanceData.SpawnKey == NAME_None)
	{
		return InstanceData.bFailIfSpawnKeyMissing ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	FVector BaseDirection = InstanceData.bUseProjectileForward ? Projectile.GetActorForwardVector() : InstanceData.Direction.GetSafeNormal();
	if (BaseDirection.IsNearlyZero())
	{
		BaseDirection = Projectile.GetActorForwardVector();
	}
	if (BaseDirection.IsNearlyZero())
	{
		return EStateTreeRunStatus::Failed;
	}

	const int32 SpawnCount = FMath::Max(1, InstanceData.Count);
	const float Spread = FMath::Max(0.0f, InstanceData.SpreadAngleDegrees);
	int32 SpawnedCount = 0;
	for (int32 Index = 0; Index < SpawnCount; ++Index)
	{
		const float Alpha = SpawnCount > 1 ? static_cast<float>(Index) / static_cast<float>(SpawnCount - 1) : 0.5f;
		const float Angle = FMath::Lerp(-Spread * 0.5f, Spread * 0.5f, Alpha);
		const FVector SpawnDirection = BaseDirection.RotateAngleAxis(Angle, FVector::UpVector).GetSafeNormal();
		SpawnedCount += Projectile.SpawnConfiguredProjectiles(InstanceData.SpawnKey, SpawnDirection);
	}

	return SpawnedCount > 0 || !InstanceData.bFailIfSpawnKeyMissing
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Failed;
}

bool FEnhancedProjectileTask_WaitBounceCount::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_WaitBounceCount::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	return Projectile.GetBounceCount() >= InstanceData.RequiredBounceCount
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Running;
}
