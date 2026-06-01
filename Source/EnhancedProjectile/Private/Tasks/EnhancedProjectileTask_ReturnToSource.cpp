// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "GameFramework/Pawn.h"

bool FEnhancedProjectileTask_ReturnToSource::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	Linker.LinkExternalData(MovementHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_ReturnToSource::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	if (InstanceData.bTrackLiveSource && InstanceData.bUseOwnerAsLiveSourceFallback && !Projectile.GetSourceComponent() && !Projectile.GetSourceActor())
	{
		if (AActor* Owner = Projectile.GetOwner())
		{
			Projectile.SetProjectileSource(Owner, Owner->GetRootComponent());
		}
		else if (APawn* Instigator = Projectile.GetInstigator())
		{
			Projectile.SetProjectileSource(Instigator, Instigator->GetRootComponent());
		}
	}

	FTransform SourceTransform;
	if (!Projectile.GetSourceTransform(SourceTransform, InstanceData.bTrackLiveSource))
	{
		return EStateTreeRunStatus::Failed;
	}

	Movement.bSimulationEnabled = true;
	Movement.bSweepCollision = InstanceData.bSweepCollisionDuringReturn;
	if (InstanceData.bDisableBounceDuringReturn)
	{
		Movement.bShouldBounce = false;
	}
	if (InstanceData.bDisableGravityDuringReturn)
	{
		Movement.RequestGravityScale(0.0f);
	}
	Movement.ClearHomingTarget();

	if (USceneComponent* RootComponent = Projectile.GetRootComponent())
	{
		if (!Movement.UpdatedComponent)
		{
			Movement.SetUpdatedComponent(RootComponent);
		}
	}

	if (InstanceData.ReturnSpeed > 0.0f && (Movement.MaxSpeed <= 0.0f || Movement.MaxSpeed < InstanceData.ReturnSpeed))
	{
		Movement.RequestMaxSpeed(InstanceData.ReturnSpeed);
	}

	return Tick(Context, 0.0f);
}

EStateTreeRunStatus FEnhancedProjectileTask_ReturnToSource::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	UEnhancedProjectileMovementComponent& Movement = Context.GetExternalData(MovementHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	FTransform SourceTransform;
	if (!Projectile.GetSourceTransform(SourceTransform, InstanceData.bTrackLiveSource))
	{
		return EStateTreeRunStatus::Failed;
	}

	const FVector ToSource = SourceTransform.GetLocation() - Projectile.GetActorLocation();
	const float AcceptanceRadius = FMath::Max(0.0f, InstanceData.AcceptanceRadius);
	if (ToSource.SizeSquared() <= FMath::Square(AcceptanceRadius))
	{
		if (InstanceData.bStopOnArrival)
		{
			Movement.RequestVelocityOverride(FVector::ZeroVector);
			Movement.bSimulationEnabled = false;
			Movement.UpdateTickRegistration();
		}
		Projectile.SetDestroyReason(EEnhancedProjectileDestroyReason::ReturnCompleted);
		if (InstanceData.bDestroyOnArrival)
		{
			if (InstanceData.LifeSpanBeforeDestroy > 0.0f)
			{
				Projectile.SetLifeSpan(InstanceData.LifeSpanBeforeDestroy);
			}
			else
			{
				Projectile.RequestDeferredDestroy();
			}
		}
		return EStateTreeRunStatus::Succeeded;
	}

	const float ReturnSpeed = FMath::Max(0.0f, InstanceData.ReturnSpeed);
	if (ReturnSpeed <= 0.0f)
	{
		return EStateTreeRunStatus::Failed;
	}

	Movement.bSimulationEnabled = true;
	Movement.RequestVelocityOverride(ToSource.GetSafeNormal() * ReturnSpeed);
	return EStateTreeRunStatus::Running;
}
